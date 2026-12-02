#include <Arduino.h>
#include <Wire.h>
#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <lgfx/v1/platforms/esp32s3/Bus_RGB.hpp>
#include <lgfx/v1/platforms/esp32s3/Panel_RGB.hpp>
#include "GameScreen.h"

class Panel : public lgfx::LGFX_Device {
public:
    Panel() {
        auto b  = mBus.config();
        b.panel = &mPanel;

        b.pin_d0  = 15;
        b.pin_d1  = 7;
        b.pin_d2  = 6;
        b.pin_d3  = 5;
        b.pin_d4  = 4;
        b.pin_d5  = 9;
        b.pin_d6  = 46;
        b.pin_d7  = 3;
        b.pin_d8  = 8;
        b.pin_d9  = 16;
        b.pin_d10 = 1;
        b.pin_d11 = 14;
        b.pin_d12 = 21;
        b.pin_d13 = 47;
        b.pin_d14 = 48;
        b.pin_d15 = 45;

        b.pin_henable = 41;
        b.pin_vsync   = 40;
        b.pin_hsync   = 39;
        b.pin_pclk    = 0;
        b.freq_write  = 15000000;

        b.hsync_polarity    = 0;
        b.hsync_front_porch = 40;
        b.hsync_pulse_width = 48;
        b.hsync_back_porch  = 40;
        b.vsync_polarity    = 0;
        b.vsync_front_porch = 1;
        b.vsync_pulse_width = 31;
        b.vsync_back_porch  = 13;
        b.pclk_active_neg   = 1;
        b.de_idle_high      = 0;
        b.pclk_idle_high    = 0;
        mBus.config(b);

        auto p         = mPanel.config();
        p.memory_width = p.panel_width = 800;
        p.memory_height = p.panel_height = 480;
        p.offset_x = p.offset_y = 0;
        mPanel.config(p);
        mPanel.setBus(&mBus);

        auto t  = mTouch.config();
        t.x_min = 0;
        t.x_max = 799;
        t.y_min = 0;
        t.y_max = 479;

        t.pin_int    = -1;
        t.pin_rst    = -1;
        t.bus_shared = false;

        t.i2c_port = 1;
        t.pin_sda  = 19;
        t.pin_scl  = 20;
        t.freq     = 400000;
        t.i2c_addr = 0x5D;
        mTouch.config(t);
        mPanel.setTouch(&mTouch);
        setPanel(&mPanel);
    }

private:
    lgfx::Bus_RGB mBus;
    lgfx::Panel_RGB mPanel;
    lgfx::Touch_GT911 mTouch;
};

static Panel panel;
static GameScreen game(panel);

static char line[96];
static size_t length = 0;
static bool overflow = false;
static bool touching = false;

static goo::Result readRegister(u8 reg, u8& value) {
    Wire.beginTransmission(0x18);
    Wire.write(reg);

    if (Wire.endTransmission(false) != 0 || Wire.requestFrom(0x18, 1) != 1)
        return goo::Result::ReadFailed;

    value = static_cast<u8>(Wire.read());
    return goo::Result::Ok;
}

static void writeRegister(u8 reg, u8 value) {
    Wire.beginTransmission(0x18);
    Wire.write(reg);
    Wire.write(value);
    Wire.endTransmission();
}

static void resetTouchIfPresent() {
    Wire.begin(19, 20);
    Wire.setTimeOut(30);
    Wire.beginTransmission(0x18);
    bool present = Wire.endTransmission() == 0;

    if (present) {
        u8 output;
        u8 config;
        auto result = readRegister(1, output) | readRegister(3, config);
        if (!goo::hasError(result)) {
            writeRegister(1, output & ~3);
            writeRegister(3, config & ~3);
            delay(20);
            writeRegister(1, (output & ~3) | 1);
            delay(100);
            writeRegister(3, (config & ~3) | 2);
        }
    }
    Wire.end();
}

void setup() {
    Serial.begin(115200);
    pinMode(2, OUTPUT);
    digitalWrite(2, HIGH);

    resetTouchIfPresent();
    panel.init();
    panel.getPanel()->initTouch();
    game.showLobby();
    Serial.println("READY");
}

void loop() {
    while (Serial.available()) {
        char c = Serial.read();
        if (c == '\r')
            continue;

        if (c == '\n') {
            if (!overflow) {
                line[length] = '\0';
                if (goo::hasError(game.handlePayload(line)))
                    Serial.println("ERR invalid payload");
            }
            length   = 0;
            overflow = false;
        } else if (!overflow && length < sizeof(line) - 1) {
            line[length++] = c;
        } else {
            overflow = true;
        }
    }

    u16 x, y;
    bool down = panel.getTouch(&x, &y);
    if (down && !touching) {
        s32 count = game.touch(x, y);
        if (count)
            Serial.printf("START %d\n", count);
    }
    touching = down;
}
