Atomic Bomberman V1.1 - Linux (x86-64; also builds on ARM, e.g. Raspberry Pi)
==========================================================================

This package contains the complete game: the restored program as C source with a build script, and the game data
(graphics as PNG, sound as Ogg Vorbis, levels, texts) in source/DATA. Atomic Bomberman is the work of Hudson Soft /
Interplay (1997); the person who made this release claims no credit and no ownership over the original game. He only fixed
the 30-year-old software so that it runs on current systems.

 1. Install a C compiler and SDL2 (Debian / Ubuntu / Raspberry Pi OS):
        sudo apt install gcc libsdl2-2.0-0
 2. Run   ./build.sh   (a few minutes, about 1 GB of free memory). It creates the folder  atomicbomberman/  with
        AtomicBomberman.sh   starts the game
        AtomicBomberman      the program
        DATA/                the game data and, in DATA/lib, the Ogg Vorbis sound libraries (Xiph.Org, see THIRD-PARTY-NOTICES.txt)
 3. Start   atomicbomberman/AtomicBomberman.sh

Options:  -local (no network)   -host <port>   -join <address:port>   -intro / -skipintro
Keys:     F12 = full screen on / off, Esc leaves a network game.
Without a desktop (Linux console) SDL draws straight to the screen (KMS/DRM).

Network play uses TCP only: Start Network Game opens a lobby (port field at the top), Join Network Game asks for
the server address and port. Up to 10 players.
Raspberry Pi 3: the game runs at full speed; use a good power supply (an under-voltage Pi runs at half speed).
