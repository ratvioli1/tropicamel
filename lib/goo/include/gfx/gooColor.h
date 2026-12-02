#pragma once

#include <basis/gooTypes.h>

#include <algorithm>

namespace goo {

template <typename T>
class Color3 {
public:
    Color3() = delete;

    // Expected to be in "A"RGB
    constexpr Color3(u32 color)
        : r((color >> 16) & 0xFF), g((color >> 8) & 0xFF), b(color & 0xFF) {}

    constexpr Color3(T red, T green, T blue) : r(red), g(green), b(blue) {}

    // 255, red, green, blue. Why 255 instead of 0? Incase you cast to Color4.
    constexpr operator u32() const { return (255 << 24) | (r << 16) | (g << 8) | b; }

    constexpr Color3 operator*=(Color3 other) {
        return {std::min(r * other.r / 255, 255), std::min(g * other.g / 255, 255),
                std::min(b * other.b / 255, 255)};
    }

    T r;  // Color red value
    T g;  // Color green value
    T b;  // Color blue value
};

template <typename T>
class Color4 {
public:
    Color4() = delete;

    constexpr Color4(T red, T green, T blue, T alpha) : r(red), g(green), b(blue), a(alpha) {}

    constexpr operator u32() const { return (r << 24) | (g << 16) | (b << 8) | a; }

    constexpr Color4 operator*=(Color4 other) {
        return {std::min(r * other.r / 255, 255), std::min(g * other.g / 255, 255),
                std::min(b * other.b / 255, 255), std::min(a * other.a / 255, 255)};
    }

    T r;  // Color red value
    T g;  // Color green value
    T b;  // Color blue value
    T a;  // Color alpha value
};

typedef Color4<u8> Color4u8;
}  // namespace goo
