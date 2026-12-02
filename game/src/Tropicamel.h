#pragma once

#include <basis/gooTypes.h>
#include <framework/gooResult.h>

#include <array>
#include <string>
#include <string_view>
#include <vector>

enum class Location { Home, Mall, Ship, City, Factory };

// TODO: Move this to its own file when I actually integrate the hall effect sensors
class IBoardSpaceSensor {
public:

    virtual ~IBoardSpaceSensor()  = default;
    virtual bool occupied() const = 0;
};

class Tropicamel {
public:

    Tropicamel() = default;

    goo::Result loadBoard(const char* path);
    std::string screenPayload() const;
    bool handleScreen(std::string_view line);

    bool pressTurnButton();
    bool setHall(std::string_view id, bool occupied);
    bool pollSensor(std::string_view id, const IBoardSpaceSensor& sensor);
    bool acknowledgeDesync();

    std::string_view playerLocation(u32 player) const;
    std::string_view hallSpace(size_t index) const;

private:

    struct Space {
        std::string id;
        Location location;
        bool hall;
        f32 x;
        f32 y;
        bool occupied = false;
        std::vector<size_t> next;
        std::vector<size_t> checkpoints;
    };

    std::vector<Space> mSpaces;
    std::vector<size_t> mHallSpaces;
    std::array<size_t, 4> mPlayerSpaces{};

    size_t mHome     = 0;
    u32 mDay         = 0;
    u32 mPlayerCount = 0;
    u32 mPlayer      = 0;

    bool mActive = false;
    bool mDesync = false;
};
