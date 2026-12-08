#!/bin/sh
# Compila Freon Machine.
# Mac: necesita las herramientas de Xcode (xcode-select --install).
# Linux / Raspberry Pi: necesita g++ y libasound2-dev.
# Windows: ./build.sh windows (desde el Mac, con brew install mingw-w64).
set -e
cd "$(dirname "$0")"
mkdir -p bin
CXX="${CXX:-c++}"
FLAGS="-std=c++17 -O3 -fno-math-errno -g -Wall -Isrc -Ithird_party"
# Raspberry Pi: instrucciones de su procesador (Pi 5: Cortex-A76; Pi 4: A72; Pi 3: A53)
MODEL="$(tr -d '\0' < /proc/device-tree/model 2>/dev/null || true)"
case "$MODEL" in
  *"Raspberry Pi 5"*) FLAGS="$FLAGS -mcpu=cortex-a76" ;;
  *"Raspberry Pi 4"*) FLAGS="$FLAGS -mcpu=cortex-a72 -DJUNO_OS=1" ;;   # Pi 3 y 4: Juno sin sobremuestreo (menos CPU)
  *"Raspberry Pi 3"*) FLAGS="$FLAGS -mcpu=cortex-a53 -DJUNO_OS=1 -DJUNO_VOICES=4" ;;   # Pi 3: además, 4 voces
esac
# con poca memoria (Pi 3: 1 GB) se compila sin información de depuración, que es lo que más memoria gasta
MEM_KB="$(awk '/MemTotal/ {print $2}' /proc/meminfo 2>/dev/null || echo 0)"
if [ "$MEM_KB" -gt 0 ] && [ "$MEM_KB" -lt 2000000 ]; then FLAGS="$(echo "$FLAGS" | sed 's/ -g / /')"; echo "Poca memoria: compilo sin depuración (tarda unos minutos)."; fi
# ./build.sh debug → versión con comprobaciones de memoria (más lenta, para buscar fallos)
OUT=bin/freon-machine
if [ "$1" = "debug" ]; then FLAGS="-std=c++17 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -Wall -Isrc -Ithird_party"; OUT=bin/freon-machine-debug; fi
if [ "$1" = "tsan" ]; then FLAGS="-std=c++17 -O1 -g -fsanitize=thread -Wall -Isrc -Ithird_party"; OUT=bin/freon-machine-tsan; fi
# ./build.sh windows → bin/freon-machine.exe para Windows 10/11, compilado desde el Mac (brew install mingw-w64)
# o en el propio Windows con MSYS2 (MinGW). Sonido por WASAPI y MIDI por WinMM, que vienen con Windows.
SYS="$(uname)"; RES=""
if [ "$1" = "windows" ]; then SYS=Windows; CXX="${WINCXX:-x86_64-w64-mingw32-g++}"; WINDRES="${WINDRES:-x86_64-w64-mingw32-windres}"; OUT=bin/freon-machine.exe; fi
case "$SYS" in MINGW*|MSYS*) SYS=Windows; WINDRES="${WINDRES:-windres}"; OUT=bin/freon-machine.exe ;; esac
case "$SYS" in
  Darwin) DEFS="-D__MACOSX_CORE__"; LIBS="-framework CoreAudio -framework CoreMIDI -framework CoreFoundation -framework AudioToolbox -lpthread" ;;
  Linux)  DEFS="-D__LINUX_ALSA__"; LIBS="-lasound -lpthread" ;;
  Windows)
    # -g fuera (el .exe pasaría de 20 a 150 MB); dos avisos falsos del GCC nuevo, solo aquí (índices que sí están en rango)
    FLAGS="$(echo "$FLAGS" | sed 's/ -g / /') -Wno-array-bounds -Wno-maybe-uninitialized"
    DEFS="-D_USE_MATH_DEFINES -DWIN32_LEAN_AND_MEAN -DNOMINMAX -D_WIN32_WINNT=0x0A00 -D__WINDOWS_WASAPI__ -D__WINDOWS_MM__"
    LIBS="-static -s -lole32 -lwinmm -lksuser -lmfplat -lmfuuid -lwmcodecdspuuid -lws2_32 -luuid"
    # manifiesto (rutas y textos en UTF-8, aunque el usuario de Windows lleve tildes) e icono
    RES=bin/freon-machine-res.o; $WINDRES -I deploy/windows deploy/windows/freon-machine.rc -O coff -o $RES ;;
  *) echo "Sistema no soportado todavía: $(uname)"; exit 1 ;;
esac
echo "Compilando Freon Machine (tarda un minuto)..."
$CXX $FLAGS -fno-strict-aliasing -fwrapv -DTEST -Ithird_party/mi $DEFS src/freon-machine.cpp third_party/RtAudio.cpp third_party/RtMidi.cpp src/open303_glue.cpp third_party/open303/*.cpp src/plaits_glue.cpp src/dx7_glue.cpp third_party/msfa/*.cc third_party/mi/stmlib/dsp/units.cc third_party/mi/stmlib/utils/random.cc $RES -o $OUT $LIBS
echo "Listo: ./$OUT"
