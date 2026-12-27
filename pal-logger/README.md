# Native+ PAL Menu Logger

A test tool for porting Native+ to the PAL disc (SCES_516.07). It only reads
game memory: it writes nothing to the game and draws nothing. While a pause
menu page is open it records the page, its widgets, the menu objects and the
texts the game asks for, then the words that change as the cursor moves.

The log is `mod-data/native-plus-pal-logger/pal-menu-log.txt` in OpenRAC's data
folder (`%LOCALAPPDATA%\openrac` on Windows). Each start of the game begins a
new log and keeps the last one as `pal-menu-log-previous.txt`.

The log holds menu text and memory from the player's own copy: do not commit it.

Object offsets come from rac2-decomp `src/pal/game/ui/menus/menu_system_init.c`.
Build it as Native+, with this folder as the CMake source. The test is
`tests/logger_test.cpp`: `g++ -std=c++17 -I<sdk>/include tests/logger_test.cpp`.
