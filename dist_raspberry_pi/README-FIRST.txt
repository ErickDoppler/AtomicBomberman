Atomic Bomberman V1.1 - Raspberry Pi
====================================

Copy, build, play:

    1. Copy this folder (dist_raspberry_pi) to the Raspberry Pi.
    2. In a terminal, inside the folder:      sh build.sh
    3. Play:                                  atomicbomberman/AtomicBomberman.sh
       (or the desktop menu: Games -> Atomic Bomberman)

The build takes about 10 minutes on a Raspberry Pi 3. The script installs gcc and SDL2 if they are missing (it then
asks for your password); everything else - the game data and the sound libraries - is in this folder.

Needs: Raspberry Pi 3 or newer with Raspberry Pi OS. Use a good power supply: an under-voltage Pi runs at half speed
(check with  vcgencmd get_throttled  - anything but 0x0 means trouble).
Tested on a Raspberry Pi 3 Model B, 64-bit (Debian 13), with desktop. Not tested: 32-bit systems, the console without
a desktop, other Pi models.

Options:  -local (no network)   -host <port>   -join <address:port>   -intro / -skipintro
Keys:     F12 = full screen on / off, Esc leaves a network game. On a small screen the game starts full screen.
Network:  Start Network Game opens a lobby (TCP port at the top), Join Network Game asks for the server address and port.

Atomic Bomberman is the work of Hudson Soft / Interplay (1997); the person who made this release claims no credit and no
ownership over the original game. He only fixed the 30-year-old software so that it runs on current systems.
Third-party libraries: see THIRD-PARTY-NOTICES.txt. Project: https://github.com/ErickDoppler/AtomicBomberman
