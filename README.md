# Tropicamel

![Logo](images/logo_white.png)

A living board game. This README is also a living document if that's interesting to you. Expect this file to change a lot per-submission, I'm even about to continue working on it after submitting right now.

The game runs on the Oz64 and the game UI runs on the 7-inch CrowPanel. I've started 3D printing, but there isn't a playable physical board yet, not even a paper one. See [STATUS.md](STATUS.md) for this week's progress.

## Running the game

The [game loop](#game-loop) describes the rules I'm aiming for. The code tracks players, spaces, turns, and days; there's still more gameplay to implement.

### Requirements

- Linux
- For uploading to the board, your user must be in the `dialout` group.

```sh
sudo apt install build-essential cmake git libsdl2-dev pipx
pipx install platformio
pipx ensurepath # maybe restart your shell just in case
```

### Simulator

To build from the repository root:

```sh
make -C screen/simulator
```

The resulting simulator executable will be at:

```sh
screen/simulator/build/tropicamel-simulator
```

The SDL launcher is adapted from [Forairaaaaa/LGFX_Simulator_SDL](https://github.com/Forairaaaaa/LGFX_Simulator_SDL).

Controls:
- Click the buttons on the screen
- Press space to simulate the turn button
- 1-9 and 0 toggle the Hall effect spaces in map order
- A to acknowledge a desync

### CrowPanel and Oz64

```sh
pio run -d screen/crowpanel/game -t upload
make -C game
game/build/tropicamel --panel /dev/ttyUSB0
```

The screen plugged into the Oz64 is probably on `/dev/ttyUSB0`, but the device name can vary. With no `--button`, type `press` in the terminal to simulate a turn-button press.

Arguments:
- `--panel <device>`: Specify screen device
- `--button <device>`: Optional; read `Pressed` events from a wired serial device. This doesn't connect the wireless button.
- `--sim`: Simulate the game in the terminal
- `--board`: Change map from the included one for testing

Execution examples:
- `hall mall 1`: toggle something on this space on
- `hall mall 0`: toggle something on this space off
- `ack`: clears desync warning
- `start 2`: starts the second player

### Board and turns

[`game/board.csv`](game/board.csv) is the exported game board from my spreadsheet. No you cannot see it. Muahahaha. It's in Google Spreadsheets, just ask.

## Game Loop

Players go around the board buying and selling items.

The board has a home, mall, ship, and city, and factory section. Buy items, sell them across seas, and produce your own to sell more. Certain board spaces are designated sale/auction spaces, and interactive board spaces update your balance.

Like Monopoly, there's a Free Parking-esc space where you have the chance to snatch community funds. But in this game, community funds help build projects on the board, so taking them for yourself is a strategy.

### Home

Where all players start.

### Mall

A free market. Players sell items to other players here, and the game starts with several items already at the mall for sale. Companies on the screen can sell items too.

### Ship

Only one player can be on the ship at once. This creates an intentional bottleneck.

The ship takes two turns to cross.

While you're on the ship, you can sell items that are requested by companies, listed on the display.

### City

The city is meant to develop over the course of the game, from empty to full. I'm cutting the motorized lift from this build to save time; the city is still a location in the game.

### Factory

Where you passively gain income. Some cards are factory cards, it means that they slowly increase your balance over time. You get to collect your factory money every time you pass the factory.

## Physical design and parts

The Oz64 runs Linux on the main core and Arduino sketches on the small core. The center screen is the CrowPanel; I'm not using the two small I²C OLEDs on the board.

[`prints-and-cuts.blend`](prints-and-cuts.blend) has the parts for both 3D printing and laser cutting. The [STL exports](prints/) and [parts photos](images/parts/) are also in the repo. I've started 3D printing. I am also mostly ready to laser cut. [`city-lift.blend`](city-lift.blend) is the prototype for the lift (that I've taken out of the current build).

- **Display:** A [7-inch Elecrow CrowPanel ESP32 display](https://www.amazon.com/dp/B0F8NFFH29): the center display, it has an 800×480 capacitive touchscreen, a built-in ESP32-S3, USB-C serial, a USB cable and acrylic case.

- **Ship:** I'm getting a 5 V geared stepper to drive a string loop under the board, with a guided carriage piece and magnets coupling it to the ship above a thin surface. That avoids an exposed slot/rail, but the magnet's strength and fraction will need to be tested. I can do a slotted carriage though if that doesn't work out. I'll be using a home switch to find an endpoint and move to the midpoint and opposite endpoint for the two-turn crossing.

- **Day/night lighting:** I bought individually addressable RGB pixels and I'm going to put them under translucent 3D-printed diffusers in each section. Since they're RGB, the day can be warm and bright, sunset dusk orange, and night can be a dim blue. They come on a strip and are prewired to avoid soldering. I might need to use a 3.3 V-to-5 V data buffer for them, IDK yet.

- **Player detection:** Magnets in printed player bases and Hall sensor modules beneath special spaces. I've tested a sensor on its own, but it isn't wired into the game yet.

- **Control and power:** The Arduino side can drive the motor driver inputs and read switches while the Linux side can manage game state and send commands between cores using the existing working setup. Motors and display will use a separate 5 V supply.

- **Turn button:** The big red momentary button works on its own. I ordered the battery pack I'd forgotten, and it's on the way. I still need to finish the ESP32-C3 code that sends presses to the game wirelessly.

Parts:

- 1 × [Elecrow CrowPanel 7-inch ESP32 touch display](https://www.amazon.com/dp/B0F8NFFH29), $54.99, including a USB cable and acrylic case.
- 1 × [five 5 V 28BYJ-48 steppers and ULN2003 drivers](https://www.amazon.com/dp/B01CP18J4A), $14.99, for motion prototypes.
- 1 × [ten Hall sensor modules](https://www.amazon.com/dp/B0CFLNZK9M), $8.59, and [50 6 × 3 mm magnets](https://www.amazon.com/dp/B08TQMV921), $6.98, for reactive spaces and player pieces.
- 1 × [50 prewired 5 V WS2811 pixels](https://www.amazon.com/dp/B01AG923GI), $17.99, with 10 cm between lights.
- 1 × [5 V 10 A power adapter](https://www.amazon.com/dp/B0G4KXT4BL), $27.99, with screw-terminal adapter.
- 1 × [breadboard-compatible 74AHCT125 buffers](https://www.amazon.com/dp/B0GHN5GY56), $7.59, to shift the LED data signal from 3.3 V to 5 V.
- 1 × [six prewired endstops](https://www.amazon.com/dp/B08CDF3Q6T), $9.99, for motor motion homing.
- 1 × [lever connector assortment](https://www.amazon.com/dp/B0CJ5QF4Z2), $12.45, for solderless connections.
- 1 × [Mayouko foam-lined carrying case](https://www.amazon.com/dp/B091BXDX7G), $26.97, approximately 11.6 x 8.3 x 3.9 inches outside and 10.6 x 6.2 x 2.4 inches inside for my loose components.
- 1 × [100 mm red arcade button](https://www.amazon.com/dp/B01LZMANZ7), $12.99, [pre-soldered Seeed XIAO ESP32-C3](https://www.amazon.com/dp/B0DRNSV5CS), $10.99, and a 4.8 mm arcade switch wire harness, $9.99, for the wireless turn button.
- 1 × pack of 24 multicolored board-game pawns, $4.99.
- 1 × [three full-size 830-point solderless breadboards](https://www.amazon.com/dp/B01EV6LJ7G), $8.99, for assembling several prototypes at once.
- Existing breadboard, jumper wires, resistors and Makerspace 3D printer

## Timeline

- [x] **Oct 30:** Order prototype parts.
- [x] **Nov 6:** Get the 7-inch display working with USB serial from the Oz64, read touchscreen input, and start the C++ game loop.
- [x] **By Dec 8:** Run the game on the Oz64 and the game screen on the CrowPanel. Test a Hall sensor on its own, get the red button working on its own, and start 3D printing.
- [ ] **Next:** Finish the prints and laser-cut the parts. Put together a playable physical board; I haven't made the paper or canvas version yet.
- [ ] **Next:** Integrate the Hall sensors, finish the turn-button code and test with the battery pack when it arrives, and implement enough gameplay for a playtest.
- [ ] **Dec 13 target:** Playtest, fix the most disruptive problems, and prepare my presentation.
