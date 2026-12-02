# Status

I spent a lot of this week on the game code itself. It does more than just loop now. I also made a logo, created an icon for each location, and started working on the images for the screen in the middle of the board.

### Logo

![Tropicamel logo](images/logo.png)

### Location icons

![Icons for home, mall, ship, city, and factory](images/icons.png)

### WIP center screen images

![Art for the center screen](images/screen-images-wip.png)

## What's left

I have separate sketches for reading a Hall effect sensor and the turn button, but neither is integrated into the physical game yet. I'm hoping to have both wired up and feeding the game by December 8th.

I've only run the game code on my host so far. I haven't tested it on the Oz64 or run the new game screen on the actual CrowPanel. The serial and touchscreen demos were run on the CrowPanel, at least.

## Ownership

Oz64: The main core owns the game loop and the tiny core will own everything interfacing with GPIO pins. Main core code is in `game/` and builds to an executable.

The CrowPanel's ESP32-S3: Owns what it displays. The Oz64 main core sends it the game state over USB serial, and the touchscreen sends back the player count when you hit Start. Screen code goes in `screen/crowpanel/`.

Turn button: The ESP32-C3 sketch prints `Pressed` over serial, and the game knows how to read that. I haven't hooked the physical button up to the game or gotten the wireless part working yet.

## Code

`game/` loads a map from `board.csv`, including which spaces connect and which ones have Hall effect sensors. The game tracks where each player is, starts and ends turns, and advances the day once everyone has gone. If you skip a sensed space or land somewhere you shouldn't, it (hopefully) warns you by saying `DESYNC`.

`screen/crowpanel/game` has the actual game screen now. The lobby shows the logo and lets you pick 2–4 players. Once you start playing, it shows the day art with the day number and uses the border color to tell you whose turn it is. The game sends the screen updates over serial so the display doesn't have to know the rules.

`screen/simulator` runs the same game and screen code on my desktop. I can click through the lobby, hit Space instead of the big red button, and use the number keys to simulate players being on spaces instead of moving a magnet around the board. The game executable also has a `--sim` mode that I was using before I found [LGFX_Simulator_SDL](https://github.com/Forairaaaaa/LGFX_Simulator_SDL).

The older serial and touchscreen demos are still in `screen/crowpanel/`. I'm using PlatformIO, which plays nicer with VSCode compared to any sort of Arduino IDE integration.

For my own reference, in a folder with `platformio.ini`, these commands are useful:

```
pio run                 # build
pio run -t upload       # build and flash, can also specify port like --upload-port /dev/ttyUSB0
pio device monitor      # open the serial monitor
pio run -t clean        # remove build outputs
```

## Controlling the screen through USB

The Oz64 has a USB-A host port and the CrowPanel has a USB-C port.

My dev board can supply power over its USB port, and that's controlled by GPIO `XGPIOB[5]`. The original image sets its function to GPIO, but nothing was turning it on. Manually setting it high made my powered USB hub and CrowPanel show up.

```
> cat /proc/cviusb/otg_role
    host

> lsusb
    Bus 001 Device 001: ID 1d6b:0002 Linux Foundation 2.0 root hub

# GPIO bank B starts at GPIO number 448, B5 = 453.
# run these as root or sudo them
> cat /sys/class/gpio/gpiochip448/label
> cat /sys/class/gpio/gpiochip448/base
    3021000.gpio
    448

> echo 453 > /sys/class/gpio/export
> echo high > /sys/class/gpio/gpio453/direction

> cat /sys/kernel/debug/gpio
    gpio-453 (                    |sysfs               ) out hi
    gpio-454 (                    |cviusb-otg          ) in  hi IRQ

> lsusb
> ls -l /dev/ttyUSB0
    Bus 001 Device 001: ID 1d6b:0002 Linux Foundation 2.0 root hub
    Bus 001 Device 002: ID 05e3:0610 Genesys Logic, Inc. Hub
    Bus 001 Device 003: ID 0b95:1790 ASIX Electronics Corp. AX88179 Gigabit Ethernet
    Bus 001 Device 004: ID 1a86:7523 QinHeng Electronics CH340 serial converter
    crw-rw---- 1 root dialout 188, 0 Nov  6 15:21 /dev/ttyUSB0
```

Flashing the CrowPanel:

```
> ls -l /dev/serial/by-id/
lrwxrwxrwx 1 root root 13 Nov  6 18:34 usb-1a86_USB_Serial-if00-port0 -> ../../ttyUSB0

# I didn't originally have permissions and had to run
> sudo chmod a+rw /dev/ttyUSB0

> pio run -t upload --upload-port /dev/ttyUSB0
```

Reading serial from it:

```
pio device monitor -p /dev/ttyUSB0 -b 115200
```
