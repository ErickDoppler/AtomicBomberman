#!/bin/sh
# Atomic Bomberman for the Raspberry Pi: copy this folder to the Pi, run
#
#     sh build.sh
#
# and play:     atomicbomberman/AtomicBomberman.sh      (also in the desktop menu under "Games")
#
# The script installs what is missing (gcc, SDL2 - Raspberry Pi OS with desktop already has them), builds the game
# (about 10 minutes on a Raspberry Pi 3) and puts everything the game needs into the folder atomicbomberman/.
# Raspberry Pi OS 64-bit and 32-bit.  Pi 3 or newer; a good power supply matters (an under-voltage Pi runs at half speed).
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
SRC=$HERE/source
OUT=$HERE/atomicbomberman
BUILD=$HERE/.build

[ -f "$SRC/gen/game.c" ] && [ -d "$SRC/DATA" ] || { echo "The folder is incomplete (source/gen, source/DATA)." >&2; exit 1; }

# --- 1. what the build needs ------------------------------------------------------------------------------------------------
ARCH=$(uname -m)
[ "$(getconf LONG_BIT)" = 32 ] && case "$ARCH" in aarch64) ARCH=armv7l ;; esac        # 32-bit system on a 64-bit kernel
have_lib() { ldconfig -p 2>/dev/null | grep -q "$1" || /sbin/ldconfig -p 2>/dev/null | grep -q "$1"; }
NEED=
command -v gcc >/dev/null 2>&1 || NEED="$NEED gcc libc6-dev"
have_lib 'libSDL2-2.0.so.0' || NEED="$NEED libsdl2-2.0-0"
[ -f "$SRC/libs/$ARCH/libvorbisfile.so.3" ] || have_lib 'libvorbisfile.so.3' || NEED="$NEED libvorbisfile3"
if [ -n "$NEED" ]; then
  echo "Installing:$NEED  (your password may be asked for)"
  sudo apt-get update && sudo apt-get install -y $NEED
fi
libpath() { { ldconfig -p 2>/dev/null || /sbin/ldconfig -p; } | awk -v n="$1" '$1 == n { print $NF; exit }'; }
SDLSO=$(libpath libSDL2-2.0.so.0)
[ -n "$SDLSO" ] || { echo "SDL2 was not found." >&2; exit 1; }

LIBS="-lm -lpthread $SDLSO"
BUNDLED=
if [ -f "$SRC/libs/$ARCH/libvorbisfile.so.3" ]; then
  BUNDLED=$SRC/libs/$ARCH
  LIBS="$LIBS $BUNDLED/libvorbisfile.so.3 -Wl,-rpath-link,$BUNDLED -Wl,--disable-new-dtags -Wl,-rpath,\$ORIGIN/DATA/lib"
else
  LIBS="$LIBS $(libpath libvorbisfile.so.3)"
fi
CF="-w -fno-strict-aliasing -DBM_NATIVE -DHAVE_VORBIS -I$SRC/native -I$SRC/platform -I$SRC/rt -I$SRC/gen"

# --- 2. compile -------------------------------------------------------------------------------------------------------------
# The translated game is one large compilation (about 800 MB of memory at -O2); on a small machine it is optimised less.
MEM=$(awk '/MemTotal|SwapTotal/ { s += $2 } END { print int(s / 1024) }' /proc/meminfo)
OPT=-O2
if [ "$MEM" -lt 1200 ]; then
  OPT=-O1
  echo "Little memory ($MEM MB with swap): building with -O1."
fi
[ "$MEM" -ge 700 ] || echo "Warning: only $MEM MB of memory and swap - the build may fail; add swap if it does."

mkdir -p "$BUILD"
cat > "$BUILD/unity.c" <<UEOF
#define X2C_UNITY
#include "$SRC/gen/game.c"
#include "$SRC/gen/ftab.c"
#include "$SRC/rt/x2c_rt.c"
#include "$SRC/native/host.c"
#include "$SRC/native/w32.c"
UEOF
echo "Compiling the game - about 10 minutes on a Raspberry Pi 3, please wait ..."
gcc -c $CF $OPT -DX2C_UNITY -o "$BUILD/unity.o" "$BUILD/unity.c"
OBJS="$BUILD/unity.o"
for f in gen/imports gen/hostsyms gen/image native/w32user native/ddraw_n native/dsound native/hooks_n native/rt_native native/ogg_n native/back_sdl native/sys \
         platform/startup platform/vfs platform/net platform/ui platform/cursor platform/misc platform/png; do
  o=$BUILD/$(echo "$f" | tr / _).o
  gcc -c $CF -O2 -o "$o" "$SRC/$f.c"
  OBJS="$OBJS $o"
done

# --- 3. the game folder -----------------------------------------------------------------------------------------------------
echo "Creating the game folder ..."
mkdir -p "$OUT"
rm -f "$OUT/AtomicBomberman"
gcc -o "$OUT/AtomicBomberman" $OBJS $LIBS
mkdir -p "$OUT/DATA"
cp -r "$SRC/DATA/." "$OUT/DATA/"      # settings and statistics of an earlier build stay: they are not part of the source data
[ -n "$BUNDLED" ] && { mkdir -p "$OUT/DATA/lib" && cp "$BUNDLED"/*.so* "$OUT/DATA/lib/"; }
cat > "$OUT/AtomicBomberman.sh" <<'LEOF'
#!/bin/sh
# Starts Atomic Bomberman.  Options: -local (no network), -host <port>, -join <address:port>, -intro.
cd "$(dirname "$(readlink -f "$0")")" || exit 1
export LD_LIBRARY_PATH="$PWD/DATA/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"      # the Ogg Vorbis decoder that comes with the game
if [ -z "$SDL_VIDEODRIVER" ]; then
  if [ -n "$DISPLAY" ]; then
    export SDL_VIDEODRIVER=x11            # on the Pi desktop this shows pictures faster than SDL's Wayland path
  elif [ -z "$WAYLAND_DISPLAY" ]; then
    export SDL_VIDEODRIVER=kmsdrm         # the Linux console, without a desktop
  fi
fi
exec ./AtomicBomberman "$@"
LEOF
chmod +x "$OUT/AtomicBomberman.sh" "$OUT/AtomicBomberman"
rm -rf "$BUILD"

# a menu entry on the desktop (Games)
APPS=${XDG_DATA_HOME:-$HOME/.local/share}/applications
if mkdir -p "$APPS" 2>/dev/null; then
  cat > "$APPS/atomicbomberman.desktop" <<DEOF
[Desktop Entry]
Type=Application
Name=Atomic Bomberman
Exec="$OUT/AtomicBomberman.sh"
Icon=applications-games
Terminal=false
Categories=Game;
DEOF
fi

echo
echo "Done. Play:  $OUT/AtomicBomberman.sh"
echo "(F12 switches between the window and the full screen.)"
