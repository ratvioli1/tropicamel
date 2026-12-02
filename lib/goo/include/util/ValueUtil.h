#pragma once

#include "basis/gooTypes.h"
#include "gfx/gooColor.h"

namespace goo {
template <typename T>
T lerp(T a, T b, f32 time) {
    if (time < 0.0f)
        time = 0.0f;
    else if (time > 1.0f)
        time = 1.0f;

    return (1.0f - time) * a + time * b;
}

// I prefer these being here than in goo::Color.
template <typename T>
Color3<T> lerpColor3(Color3<T> from, Color3<T> to, f32 time) {
    return {
        lerp(from.r, to.r, time),
        lerp(from.g, to.g, time),
        lerp(from.b, to.b, time),
    };
}

template <typename T>
Color4<T> lerpColor4(Color4<T> from, Color4<T> to, f32 time) {
    return {
        lerp(from.r, to.r, time),
        lerp(from.g, to.g, time),
        lerp(from.b, to.b, time),
        lerp(from.a, to.a, time),
    };
}

}  // namespace goo
