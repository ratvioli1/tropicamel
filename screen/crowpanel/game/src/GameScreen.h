#pragma once

#include <LovyanGFX.hpp>
#include <basis/gooTypes.h>
#include <framework/gooResult.h>

class GameScreen {
public:
    GameScreen(lgfx::LGFX_Device& display);

    void showLobby();
    goo::Result handlePayload(const char* line);
    s32 touch(s32 x, s32 y);

private:
    void draw();
    void drawBorder();
    void drawText(const char* text, s32 x, s32 y, u32 color);

    lgfx::LGFX_Device& mDisplay;
    u32 mDay     = 0;
    s32 mPlayer  = 0;
    bool mLobby  = true;
    s32 mPlayers = 2;
    bool mDesync = false;
};
