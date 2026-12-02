#pragma once

#include <basis/gooTypes.h>

struct Asset {
    const u8* data;
    size_t size;
};

class Assets {
public:
    static Asset get(const char* name);
};
