#include "Tropicamel.h"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <unordered_set>

namespace {
constexpr std::string_view locations[] = {"home", "mall", "ship", "city", "factory"};
}

// Kill me and then replace me with a rabbit.
goo::Result Tropicamel::loadBoard(const char* path) {
    if (!path || !*path)
        return goo::Result::InvalidArgument;

    std::ifstream file(path);
    if (!file.is_open())
        return goo::Result::OpenFailed;

    std::string line;
    if (!std::getline(file, line)) {
        if (file.bad())
            return goo::Result::ReadFailed;
        return goo::Result::InvalidBoard;
    }

    if (!line.empty() && line.back() == '\r')
        line.pop_back();

    if (line != "id,location,sensor,next,x,y")
        return goo::Result::InvalidBoard;

    std::vector<Space> spaces;
    std::vector<size_t> hallSpaces;
    std::vector<std::vector<std::string>> edges;
    std::unordered_map<std::string, size_t> ids;

    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();

        std::istringstream row(line);
        std::string id, location, sensor, next, x, y;
        if (!std::getline(row, id, ',') || !std::getline(row, location, ',') ||
            !std::getline(row, sensor, ',') || !std::getline(row, next, ',') ||
            !std::getline(row, x, ',') || !std::getline(row, y) || id.empty() ||
            (sensor != "Hall" && !sensor.empty()) || next.empty() ||
            y.find(',') != std::string::npos || ids.count(id)) {
            return goo::Result::InvalidBoard;
        }

        f32 xCoord;
        f32 yCoord;
        char extra;
        std::istringstream xStream(x);
        std::istringstream yStream(y);
        if (!(xStream >> xCoord) || (xStream >> extra) || !(yStream >> yCoord) ||
            (yStream >> extra) || xCoord < 0 || xCoord > 16 || yCoord < 0 || yCoord > 20) {
            return goo::Result::InvalidBoard;
        }

        auto locationIt = std::find(std::begin(locations), std::end(locations), location);
        if (locationIt == std::end(locations))
            return goo::Result::InvalidBoard;

        ids.emplace(id, spaces.size());
        bool hall = sensor == "Hall";
        if (hall)
            hallSpaces.push_back(spaces.size());
        Location region = static_cast<Location>(locationIt - std::begin(locations));
        spaces.push_back({std::move(id), region, hall, xCoord, yCoord, false, {}, {}});
        edges.emplace_back();

        size_t start = 0;
        while (true) {
            size_t end         = next.find('|', start);
            std::string target = next.substr(start, end - start);
            if (target.empty())
                return goo::Result::InvalidBoard;
            edges.back().push_back(std::move(target));
            if (end == std::string::npos)
                break;
            start = end + 1;
        }
    }

    if (file.bad())
        return goo::Result::ReadFailed;

    auto homeIt = ids.find("home");
    if (homeIt == ids.end())
        return goo::Result::InvalidBoard;

    for (size_t i = 0; i < spaces.size(); ++i) {
        std::unordered_set<size_t> seen;
        for (const auto& target : edges[i]) {
            auto it = ids.find(target);
            if (it == ids.end() || it->second == i || !seen.insert(it->second).second)
                return goo::Result::InvalidBoard;
            spaces[i].next.push_back(it->second);
        }
    }

    size_t home = homeIt->second;
    if (spaces[home].location != Location::Home || !spaces[home].hall)
        return goo::Result::InvalidBoard;

    std::vector<bool> reached(spaces.size());
    std::vector<size_t> pending{home};
    reached[home] = true;

    for (size_t i = 0; i < pending.size(); ++i) {
        for (size_t target : spaces[pending[i]].next) {
            if (!reached[target]) {
                reached[target] = true;
                pending.push_back(target);
            }
        }
    }

    if (pending.size() != spaces.size())
        return goo::Result::InvalidBoard;

    for (size_t source : hallSpaces) {
        std::vector<bool> visited(spaces.size());
        std::vector<size_t> queue = spaces[source].next;
        visited[source]           = true;
        for (size_t i = 0; i < queue.size(); ++i) {
            size_t target = queue[i];
            if (visited[target])
                continue;
            visited[target] = true;
            if (spaces[target].hall)
                spaces[source].checkpoints.push_back(target);
            else
                for (size_t next : spaces[target].next)
                    queue.push_back(next);
        }
    }

    mSpaces     = std::move(spaces);
    mHallSpaces = std::move(hallSpaces);
    mHome       = home;
    mPlayerSpaces.fill(home);
    mDay         = 0;
    mPlayerCount = 0;
    mPlayer      = 0;
    mActive      = false;
    mDesync      = false;
    return goo::Result::Ok;
}

std::string Tropicamel::screenPayload() const {
    if (!mPlayerCount)
        return "LOBBY";

    // TODO: make these bools I'm lazy
    std::string active = "0";
    std::string desync = "0";
    if (mActive)
        active = "1";
    if (mDesync)
        desync = "1";

    return "STATE " + std::to_string(mDay) + " " + std::to_string(mPlayer) + " " + active + " " +
           desync;
}

bool Tropicamel::handleScreen(std::string_view line) {
    if (!line.empty() && line.back() == '\r')
        line.remove_suffix(1);

    if (line == "READY")
        return true;

    // "START 2", "START 3", "START 4". Minimum player count is 2.
    if (mPlayerCount || mSpaces.empty() || line.size() != 7 || line.substr(0, 6) != "START " ||
        line[6] < '2' || line[6] > '4') {
        return false;
    }

    mPlayerCount = static_cast<u32>(line[6] - '0');
    mPlayerSpaces.fill(mHome);
    return true;
}

bool Tropicamel::pressTurnButton() {
    if (!mPlayerCount)
        return false;

    if (!mActive) {
        mActive = true;
        if (mDay == 0)
            mDay = 1;
    } else {
        mActive = false;
        ++mPlayer;
        if (mPlayer == mPlayerCount) {
            mPlayer = 0;
            ++mDay;
        }
    }
    return true;
}

bool Tropicamel::setHall(std::string_view id, bool occupied) {
    size_t target = 0;
    while (target < mSpaces.size() && mSpaces[target].id != id)
        ++target;

    if (target == mSpaces.size() || !mSpaces[target].hall || mSpaces[target].occupied == occupied)
        return false;

    mSpaces[target].occupied = occupied;
    if (!occupied || !mPlayerCount)
        return false;
    if (target == mPlayerSpaces[mPlayer])
        return false;

    if (mActive) {
        const auto& next = mSpaces[mPlayerSpaces[mPlayer]].checkpoints;
        if (std::find(next.begin(), next.end(), target) != next.end()) {
            mPlayerSpaces[mPlayer] = target;
            return false;
        }
    }

    if (mDesync)
        return false;
    mDesync = true;
    return true;
}

bool Tropicamel::pollSensor(std::string_view id, const IBoardSpaceSensor& sensor) {
    return setHall(id, sensor.occupied());
}

bool Tropicamel::acknowledgeDesync() {
    if (!mDesync)
        return false;
    mDesync = false;
    return true;
}

std::string_view Tropicamel::playerLocation(u32 player) const {
    if (player >= mPlayerCount)
        return {};
    return mSpaces[mPlayerSpaces[player]].id;
}

std::string_view Tropicamel::hallSpace(size_t index) const {
    if (index >= mHallSpaces.size())
        return {};
    return mSpaces[mHallSpaces[index]].id;
}
