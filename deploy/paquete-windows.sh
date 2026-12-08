#!/bin/sh
# Crea «Freon Machine Windows.zip»: la Freon para un PC con Windows 10/11 (p. ej. Kaks, para el ensayo en red).
#   ./deploy/paquete-windows.sh [carpeta de salida]
# - Se compila desde el Mac (brew install mingw-w64). Un solo .exe, sin nada más que instalar.
# - Lleva los samples y breaks de esta carpeta (en la sala tienen que ser los mismos en las dos máquinas);
#   FREON_SONIDOS=/otra/carpeta para cogerlos de otra copia de la Freon.
# - El lanzador (Freon-Machine.bat) copia el programa a %APPDATA%\Freon Machine y lo arranca desde allí;
#   al poner una versión nueva solo cambian el programa y la web, nunca lo suyo. Ver LEEME-paquete-windows.txt.
set -e
cd "$(dirname "$0")/.."
OUTDIR="$(cd "${1:-..}" && pwd)"; SON="${FREON_SONIDOS:-.}"
W="$(mktemp -d)"; trap 'rm -rf "$W"' EXIT
P="$W/Freon Machine"; R="$P/programa"

echo "1/3 Compilando para Windows..."
./build.sh windows >/dev/null
mkdir -p "$R/bin" "$R/ui" "$R/samples" "$R/breaks"
cp bin/freon-machine.exe "$R/bin/"
cp ui/index.html ui/nevera.html ui/logo.svg "$R/ui/"
cp -R "$SON/samples/." "$R/samples/" 2>/dev/null || true
cp -R "$SON/breaks/." "$R/breaks/" 2>/dev/null || true
rm -f "$R/samples/.keep" "$R/breaks/.keep"
find "$R" -name .DS_Store -delete

echo "2/3 Lanzador e instrucciones..."
# Windows quiere los .bat y .txt con saltos de línea CRLF
sed 's/$/\r/' deploy/windows/Freon-Machine.bat > "$P/Freon-Machine.bat"
sed 's/$/\r/' deploy/LEEME-paquete-windows.txt > "$P/LEEME.txt"

echo "3/3 Creando el zip..."
OUT="$OUTDIR/Freon Machine Windows.zip"
rm -f "$OUT"
(cd "$W" && zip -qr -X "$OUT" "Freon Machine")
echo "Listo: $OUT ($(du -h "$OUT" | cut -f1))"
