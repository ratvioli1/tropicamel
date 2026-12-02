#include "Assets.h"
#include <string.h>

extern "C" {
#define ASSET(name) extern const u8 asset_##name##_start[], asset_##name##_end[];
#include "AssetList.inc"
#undef ASSET
}

namespace {
struct Entry {
    const char* name;
    const u8* begin;
    const u8* end;
};

constexpr Entry entries[] = {
#define ASSET(name) {#name, asset_##name##_start, asset_##name##_end},
#include "AssetList.inc"
#undef ASSET
};

constexpr bool sameName(const char* a, const char* b) {
    while (*a && *a == *b) {
        ++a;
        ++b;
    }
    return *a == *b;
}

constexpr bool uniqueNames() {
    constexpr size_t count = sizeof(entries) / sizeof(entries[0]);
    for (size_t i = 0; i < count; ++i)
        for (size_t j = i + 1; j < count; ++j)
            if (sameName(entries[i].name, entries[j].name))
                return false;
    return true;
}

static_assert(uniqueNames(), "No duplicate image names!!");
}  // namespace

Asset Assets::get(const char* name) {
    for (const auto& entry : entries)
        if (strcmp(name, entry.name) == 0)
            return {entry.begin, static_cast<size_t>(entry.end - entry.begin)};
    return {nullptr, 0};
}
