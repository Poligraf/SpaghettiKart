SPAGHETTIKART (Mario Kart 64) for the Pandory DX - TEST BUILD 3
Upstream: https://github.com/HarbourMasters/SpaghettiKart
OpenGL ES 2.0 renderer: https://github.com/laclaro/spaghettikart-vero4k

YOU MUST ADD
  <card>/pandory/spaghettikart/mk64.o2r
  The game data, made on a PC from your own US ROM. It is not in the zip and must not be shared.

SCREEN
  640x480 (the cabinet's own), and 1280x720.

CONTROLS (both players; Select does nothing)
  Joystick    steer, move in menus
  1 (A / K)   accelerate, choose in menus
  2 (B / L)   brake, go back in menus
  3 (C / M)   hop and drift
  4 (D / N)   use item
  5 (E / O)   camera
  6 (F / P)   map / speed display
  Start       start, pause
  Start + 4   hold Start and press button 4: quit

THE TEST
  A two-player race on Toad's Turnpike (2P GAME, Flower Cup, first track), then
  quit with Start + 4 and send back spaghettikart.log from the game folder.

FILES IT MAKES in the game folder
  spaghettikart.log       the log (an empty file named "nolog" turns it off)
  spaghettify.cfg.json    settings (delete to reset)
  *.sav, logs/, mods/     saves, the engine's own log, an empty folder

SWITCHES (in roms_pandory/scripts/spaghettikart.sh)
  SPAGHETTIKART_FRAMESKIP=1   pictures left out in a row when late (0 = none, up to 4)
  SPAGHETTIKART_SCREENS=1     live picture on the big screens beside Luigi Raceway and Wario Stadium
                              (off by default: slow)
  SPAGHETTIKART_SPRITES_MB=12  memory for kart pictures; the longest unused are let go
  SPAGHETTIKART_PROFILE=1     timing lines in the log

Built with GCC 13.3 against SDL 2.0.7. Licences: licenses/ folder.
