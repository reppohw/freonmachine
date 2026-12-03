#!/bin/sh
# Crea «Freon Machine.dmg»: la Freon como app de Mac para otra persona (p. ej. Kaks, para el ensayo en red).
#   ./deploy/paquete-mac.sh [carpeta de salida]
# - Un solo programa para Intel y Apple Silicon, desde macOS 10.15 (Catalina).
# - La app guarda todo (estado, memorias, ajustes) en ~/Library/Application Support/Freon Machine; al instalar una
#   versión nueva solo se cambian el programa y la web, nunca lo suyo.
# - Lleva los samples y breaks de esta máquina (en la sala tienen que ser los mismos en las dos).
# - Sin firma de Apple: la primera vez hay que abrirla con clic derecho › Abrir (lo explica LEEME).
set -e
cd "$(dirname "$0")/.."
OUTDIR="${1:-..}"
W="$(mktemp -d)"; trap 'rm -rf "$W"' EXIT
APP="$W/dmg/Freon Machine.app"; R="$APP/Contents/Resources"
mkdir -p "$W/dmg"

echo "1/4 Compilando para Intel y Apple Silicon (macOS 10.15 o posterior)..."
mkdir -p "$W/freon/bin"
c++ -std=c++17 -O3 -fno-math-errno -Wall -Isrc -Ithird_party -arch x86_64 -arch arm64 -mmacosx-version-min=10.15 \
  -fno-strict-aliasing -fwrapv -DTEST -Ithird_party/mi -D__MACOSX_CORE__ \
  src/freon-machine.cpp third_party/RtAudio.cpp third_party/RtMidi.cpp src/open303_glue.cpp third_party/open303/*.cpp \
  src/plaits_glue.cpp src/dx7_glue.cpp third_party/msfa/*.cc third_party/mi/stmlib/dsp/units.cc third_party/mi/stmlib/utils/random.cc \
  -o "$W/freon/bin/freon-machine" -framework CoreAudio -framework CoreMIDI -framework CoreFoundation -framework AudioToolbox -lpthread
mkdir -p "$W/freon/ui" "$W/freon/samples" "$W/freon/breaks"
cp ui/index.html ui/nevera.html ui/logo.svg "$W/freon/ui/"
cp -R samples/. "$W/freon/samples/" 2>/dev/null || true
cp -R breaks/. "$W/freon/breaks/" 2>/dev/null || true
rm -f "$W/freon/samples/.keep" "$W/freon/breaks/.keep"

echo "2/4 Montando la app..."
cat > "$W/app.applescript" <<'EOF'
-- Freon Machine: app que se queda abierta (icono en el Dock) mientras suena el motor.
-- Abrirla arranca el motor y abre su pantalla en el navegador; clic en el icono del Dock = abrir la pantalla otra vez;
-- Salir (Cmd+Q o clic derecho en el Dock › Salir) apaga el motor guardando antes.
on run
	try
		do shell script "/bin/sh " & quoted form of (resDir() & "arrancar.sh") & " " & quoted form of resDir() & " " & quoted form of supDir()
	on error msg
		display dialog "Freon Machine no ha podido arrancar:" & return & return & msg buttons {"OK"} default button 1 with icon stop with title "Freon Machine"
		quit
		return
	end try
	pantalla()
end run
on reopen
	pantalla()
end reopen
on idle
	return 3600
end idle
on quit
	try
		do shell script "/bin/sh " & quoted form of (resDir() & "parar.sh") & " " & quoted form of supDir()
	end try
	continue quit
end quit
on pantalla()
	open location "http://127.0.0.1:8080"
end pantalla
on resDir()
	return POSIX path of ((path to me as text) & "Contents:Resources:")
end resDir
on supDir()
	return (POSIX path of (path to application support folder from user domain)) & "Freon Machine"
end supDir
EOF
osacompile -s -o "$APP" "$W/app.applescript"   # -s: se queda abierta (para reopen y quit)
# icono: el logo en rojo (deploy/icono-app.png, 1024 px)
mkdir -p "$W/icono.iconset"
for z in 16 32 128 256 512; do
  sips -z $z $z deploy/icono-app.png --out "$W/icono.iconset/icon_${z}x${z}.png" >/dev/null
  sips -z $((z*2)) $((z*2)) deploy/icono-app.png --out "$W/icono.iconset/icon_${z}x${z}@2x.png" >/dev/null
done
iconutil -c icns "$W/icono.iconset" -o "$APP/Contents/Resources/applet.icns"
cp -R "$W/freon" "$R/freon"
cat > "$R/arrancar.sh" <<'EOF'
#!/bin/sh
# $1 = Resources de la app, $2 = carpeta de la usuaria (Application Support/Freon Machine)
set -e
RES="$1"; SUP="$2"
mkdir -p "$SUP/bin" "$SUP/ui" "$SUP/samples" "$SUP/breaks"
# ya en marcha: nada que hacer
if [ -f "$SUP/freon.pid" ] && kill -0 "$(cat "$SUP/freon.pid")" 2>/dev/null; then exit 0; fi
# programa y web: siempre los de esta versión; samples y breaks: solo los que falten (los suyos no se tocan)
cp -f "$RES/freon/bin/freon-machine" "$SUP/bin/freon-machine"
cp -f "$RES/freon/ui/"* "$SUP/ui/"
for d in samples breaks; do
  for f in "$RES/freon/$d/"*; do [ -e "$f" ] || continue; b="$(basename "$f")"; [ -e "$SUP/$d/$b" ] || cp -R "$f" "$SUP/$d/$b"; done
done
xattr -dr com.apple.quarantine "$SUP" 2>/dev/null || true
chmod +x "$SUP/bin/freon-machine"
cd "$SUP"
nohup "$SUP/bin/freon-machine" --entrada none > "$SUP/freon.log" 2>&1 &
echo $! > "$SUP/freon.pid"
# espera a que la pantalla responda (hasta 20 s)
i=0; while [ $i -lt 40 ]; do
  if curl -s -m 1 -o /dev/null http://127.0.0.1:8080/; then exit 0; fi
  if ! kill -0 "$(cat "$SUP/freon.pid")" 2>/dev/null; then tail -5 "$SUP/freon.log" >&2; exit 1; fi
  sleep 0.5; i=$((i+1))
done
echo "La Freon no responde. Mira $SUP/freon.log" >&2; exit 1
EOF
cat > "$R/parar.sh" <<'EOF'
#!/bin/sh
# apaga la Freon con calma (Ctrl+C: guarda el estado antes de salir)
SUP="$1"; P="$SUP/freon.pid"
[ -f "$P" ] || exit 0
PID="$(cat "$P")"
if kill -0 "$PID" 2>/dev/null; then
  kill -INT "$PID" 2>/dev/null
  i=0; while kill -0 "$PID" 2>/dev/null && [ $i -lt 20 ]; do sleep 0.25; i=$((i+1)); done
  kill -0 "$PID" 2>/dev/null && kill -9 "$PID" 2>/dev/null
fi
rm -f "$P"
EOF
chmod +x "$R/arrancar.sh" "$R/parar.sh"
/usr/libexec/PlistBuddy -c "Set :CFBundleName Freon Machine" "$APP/Contents/Info.plist" 2>/dev/null || true
/usr/libexec/PlistBuddy -c "Add :CFBundleIdentifier string es.fugadefreon.freon-machine" "$APP/Contents/Info.plist" 2>/dev/null || /usr/libexec/PlistBuddy -c "Set :CFBundleIdentifier es.fugadefreon.freon-machine" "$APP/Contents/Info.plist"
/usr/libexec/PlistBuddy -c "Add :LSMinimumSystemVersion string 10.15" "$APP/Contents/Info.plist" 2>/dev/null || true
codesign --force --deep -s - "$APP" >/dev/null 2>&1   # firma local (sin Apple): lo mínimo para que arranque en Apple Silicon

echo "3/4 Instrucciones..."
cp deploy/LEEME-paquete-mac.txt "$W/dmg/LEEME.txt"
ln -s /Applications "$W/dmg/Aplicaciones"

echo "4/4 Creando el DMG..."
OUT="$OUTDIR/Freon Machine.dmg"
rm -f "$OUT"
hdiutil create -quiet -volname "Freon Machine" -srcfolder "$W/dmg" -ov -format UDZO "$OUT"
echo "Listo: $OUT ($(du -h "$OUT" | cut -f1))"
