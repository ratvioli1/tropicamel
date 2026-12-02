#include "GameScreen.h"
#include <inttypes.h>
#include <limits>
#include <stdio.h>
#include <string.h>
#include "Assets.h"
#include "FontBitmap.h"

#include <gfx/gooColor.h>

// TODO: Move to goo::Color definitions
static constexpr u32 White    = goo::Color3<u8>{255, 255, 255};
static constexpr u32 Black    = goo::Color3<u8>{0, 0, 0};
static constexpr u32 colors[] = {goo::Color3<u8>{224, 0, 0}, goo::Color3<u8>{0, 97, 224},
                                 goo::Color3<u8>{0, 160, 64}, goo::Color3<u8>{240, 208, 0}};

// TODO: Intend for more than two days
static constexpr const char* dayImages[] = {"day_1", "day_2"};

static constexpr s32 width  = 800;
static constexpr s32 height = 480;
static constexpr s32 border = 10;

static constexpr s32 startX       = 265;
static constexpr s32 startY       = 287;
static constexpr s32 countY       = 379;
static constexpr s32 startWidth   = 270;
static constexpr s32 buttonHeight = 76;
static constexpr s32 arrowWidth   = 82;
static constexpr s32 leftX        = 253;
static constexpr s32 rightX       = width - leftX - arrowWidth;

// TODO: Move to goo
static bool contains(s32 x, s32 y, s32 left, s32 top, s32 w, s32 h) {
    return x >= left && x < left + w && y >= top && y < top + h;
}

GameScreen::GameScreen(lgfx::LGFX_Device& display) : mDisplay(display) {}

void GameScreen::showLobby() {
    mLobby = true;
    draw();
}

goo::Result GameScreen::handlePayload(const char* line) {
    if (!line)
        return goo::Result::InvalidPayload;

    if (strcmp(line, "LOBBY") == 0) {
        showLobby();
        return goo::Result::Ok;
    }

    if (strncmp(line, "STATE ", 6) != 0)
        return goo::Result::InvalidPayload;

    const char* p = line + 6;
    // 1-9 and 0
    if (*p < '0' || *p > '9')
        return goo::Result::InvalidPayload;

    u32 day = 0;
    while (*p >= '0' && *p <= '9') {
        u32 digit = static_cast<u32>(*p - '0');
        // TODO: I should copy sead's math helpers into goo since std is ugly
        if (day > (std::numeric_limits<u32>::max() - digit) / 10)
            return goo::Result::InvalidPayload;
        day = day * 10 + digit;
        ++p;
    }

    if (*p != ' ')
        return goo::Result::InvalidPayload;
    ++p;
    if (p[0] < '0' || p[0] > '3' || p[1] != ' ')
        return goo::Result::InvalidPayload;

    s32 player = p[0] - '0';

    p += 2;
    if ((p[0] != '0' && p[0] != '1') || p[1] != ' ')
        return goo::Result::InvalidPayload;

    p += 2;
    if ((p[0] != '0' && p[0] != '1') || p[1] != '\0')
        return goo::Result::InvalidPayload;

    // Desync occurs when your game's awesome and great players aren't being careful enough.
    // This goes off when you skip a sensed space.
    bool desync = p[0] == '1';

    // If nothing changed.
    if (!mLobby && mDay == day && mPlayer == player && mDesync == desync)
        return goo::Result::Ok;

    mLobby  = false;
    mDay    = day;
    mPlayer = player;
    mDesync = desync;
    draw();
    return goo::Result::Ok;
}

s32 GameScreen::touch(s32 x, s32 y) {
    if (!mLobby)
        return 0;

    if (contains(x, y, startX, startY, startWidth, buttonHeight))
        return mPlayers;

    if (mPlayers > 2 && contains(x, y, leftX, countY, arrowWidth, buttonHeight))
        --mPlayers;
    else if (mPlayers < 4 && contains(x, y, rightX, countY, arrowWidth, buttonHeight))
        ++mPlayers;
    else
        return 0;

    draw();
    return 0;
}

void GameScreen::drawText(const char* text, s32 x, s32 y, u32 color) {
    for (const u8* c = reinterpret_cast<const u8*>(text); *c; ++c) {
        const u8* glyph = FontBitmap[*c];
        for (s32 row = 0; row < FontHeight; ++row) {
            s32 start = -1;
            for (s32 col = 0; col <= FontWidth; ++col) {
                bool pixel =
                    col < FontWidth && (glyph[row * FontStride + col / 8] & (0x80 >> (col % 8)));
                if (pixel && start < 0)
                    start = col;
                if (!pixel && start >= 0) {
                    mDisplay.drawFastHLine(x + start, y + row, col - start, color);
                    start = -1;
                }
            }
        }
        x += FontWidth;
    }
}

void GameScreen::drawBorder() {
    u32 color = colors[mPlayer];
    mDisplay.fillRect(0, 0, width, border, color);
    mDisplay.fillRect(0, height - border, width, border, color);
    mDisplay.fillRect(0, border, border, height - 2 * border, color);
    mDisplay.fillRect(width - border, border, border, height - 2 * border, color);
}

void GameScreen::draw() {
    mDisplay.startWrite();

    const char* name = "logo_white";
    if (!mLobby && mDay != 0)
        name = dayImages[(mDay - 1) % (sizeof(dayImages) / sizeof(dayImages[0]))];

    Asset image = Assets::get(name);
    if (!image.data || !mDisplay.drawPng(image.data, image.size, 0, 0))
        mDisplay.fillScreen(White);

    if (mLobby) {
        mDisplay.fillRect(startX, startY, startWidth, buttonHeight, Black);

        drawText("START", (width - 5 * FontWidth) / 2, startY - 4, White);
        mDisplay.fillRect(leftX, countY, arrowWidth, buttonHeight, Black);
        mDisplay.fillRect(rightX, countY, arrowWidth, buttonHeight, Black);

        drawText("<", leftX + (arrowWidth - FontWidth) / 2, countY - 8, White);
        drawText(">", rightX + (arrowWidth - FontWidth) / 2, countY - 8, White);

        const char count[] = {static_cast<char>('0' + mPlayers), '\0'};
        drawText(count, (width - FontWidth) / 2, countY - 4, Black);
    } else {
        if (mDay > 0) {
            char text[24];
            snprintf(text, sizeof(text), "DAY %" PRIu32, mDay);
            s32 textWidth = static_cast<s32>(strlen(text)) * FontWidth;
            s32 boxWidth  = textWidth + 74;
            if (boxWidth < 297)
                boxWidth = 297;

            mDisplay.fillRect((width - boxWidth) / 2, 302, boxWidth, 95, Black);
            drawText(text, (width - textWidth) / 2, 309, White);
        }
        if (mDesync) {
            mDisplay.fillRect(246, 400, 308, 69, Black);
            drawText("DESYNC", (width - 6 * FontWidth) / 2, 392, White);
        }
        drawBorder();
    }
    mDisplay.endWrite();
}
