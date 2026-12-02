// Based on
// https://github.com/lovyan03/LovyanGFX/tree/fa1e250bff49e933a5d2eeccd15dab0b8f5dfb02/examples_for_PC

#include <array>
#include <cstdio>
#include <deque>
#include <mutex>

#include <LGFX_AUTODETECT.hpp>
#include <LovyanGFX.hpp>

#include "GameScreen.h"
#include "Tropicamel.h"

static LGFX gDisplay(800, 480);
static GameScreen gScreen(gDisplay);
static Tropicamel gGame;
static std::array<bool, 10> gHall{};
static constexpr const char* PlayerColors[] = {"Red", "Blue", "Green", "Yellow"};
static std::mutex gKeyMutex;
static std::deque<SDL_Keycode> gKeys;
static bool gTouching = false;

static void sendScreenPayload() {
    auto line = gGame.screenPayload();
    if (goo::hasError(gScreen.handlePayload(line.c_str())))
        std::fprintf(stderr, "Invalid screen payload: %s\n", line.c_str());
}

static s32 watchKeyboard(void*, SDL_Event* event) {
    if (event->type != SDL_KEYDOWN || event->key.repeat)
        return 1;

    auto key = event->key.keysym.sym;
    if (key == SDLK_SPACE || key == SDLK_a || (key >= SDLK_1 && key <= SDLK_9) || key == SDLK_0) {
        std::lock_guard<std::mutex> lock(gKeyMutex);
        gKeys.push_back(key);
    }

    return 1;
}

goo::Result loadBoard(const char* path) {
    return gGame.loadBoard(path);
}

void setup() {
    lgfx::Panel_sdl::setShortcutKeymod(KMOD_CTRL);

    SDL_AddEventWatch(watchKeyboard, nullptr);
    static_cast<lgfx::Panel_sdl*>(gDisplay.getPanel())->setWindowTitle("Tropicamel");
    gDisplay.init();
    gScreen.showLobby();
    if (gGame.handleScreen("READY"))
        sendScreenPayload();

    std::puts("Space: turn button, 0-9: Hall effect sensors, A: acknoledges desync");
}

void loop() {
    u16 x, y;
    bool touching = gDisplay.getTouch(&x, &y);
    if (touching && !gTouching) {
        s32 players = gScreen.touch(x, y);
        if (players) {
            char line[8];
            std::snprintf(line, sizeof(line), "START %d", players);
            if (gGame.handleScreen(line))
                sendScreenPayload();
        }
    }
    gTouching = touching;

    for (;;) {
        SDL_Keycode key;
        {
            std::lock_guard<std::mutex> lock(gKeyMutex);
            if (gKeys.empty())
                break;
            key = gKeys.front();
            gKeys.pop_front();
        }
        bool changed;
        if (key == SDLK_SPACE) {
            changed = gGame.pressTurnButton();
        } else if (key == SDLK_a) {
            changed = gGame.acknowledgeDesync();
        } else {
            size_t i = 9;
            if (key != SDLK_0)
                i = static_cast<size_t>(key - SDLK_1);
            auto space = gGame.hallSpace(i);
            if (space.empty())
                continue;
            gHall[i] = !gHall[i];
            changed  = gGame.setHall(space, gHall[i]);

            const char* state = "off";
            if (gHall[i])
                state = "on";

            std::printf("Hall %.*s %s |", static_cast<s32>(space.size()), space.data(), state);
            for (u32 player = 0; player < 4; ++player) {
                auto position = gGame.playerLocation(player);
                if (!position.empty())
                    std::printf(" %s: %.*s", PlayerColors[player],
                                static_cast<s32>(position.size()), position.data());
            }
            std::puts("");
        }
        if (changed)
            sendScreenPayload();
    }
    SDL_Delay(5);
}

void teardown() {
    SDL_DelEventWatch(watchKeyboard, nullptr);
}
