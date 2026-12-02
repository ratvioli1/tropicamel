#include <cstdio>

#include <basis/gooTypes.h>
#include <framework/gooResult.h>

#include "lgfx/v1/platforms/sdl/Panel_sdl.hpp"

goo::Result loadBoard(const char* path);
void setup();
void loop();
void teardown();

static s32 runLoop(bool* running) {
    setup();
    while (*running)
        loop();
    teardown();
    return 0;
}

int main(s32 argc, char** argv) {
    if (argc > 2) {
        std::fprintf(stderr, "Usage: %s [board.csv]\n", argv[0]);
        return 1;
    }
    const char* path = TROPICAMEL_BOARD_CSV;

    if (argc == 2)
        path = argv[1];

    if (goo::hasError(loadBoard(path))) {
        std::fprintf(stderr, "Cannot load board: %s\n", path);
        return 1;
    }
    return lgfx::Panel_sdl::main(runLoop);
}
