#pragma once

#include <basis/gooTypes.h>

namespace goo {

enum class Result : u32 {
    Ok              = 0,
    InvalidArgument = 1u << 0,
    InvalidPayload  = 1u << 1,
    InvalidBoard    = 1u << 2,
    OpenFailed      = 1u << 3,
    ReadFailed      = 1u << 4,
    WriteFailed     = 1u << 5,
    ConfigureFailed = 1u << 6,
};

constexpr Result operator|(Result left, Result right) {
    return static_cast<Result>(static_cast<u32>(left) | static_cast<u32>(right));
}

constexpr Result operator&(Result left, Result right) {
    return static_cast<Result>(static_cast<u32>(left) & static_cast<u32>(right));
}

constexpr Result& operator|=(Result& left, Result right) {
    left = left | right;
    return left;
}

constexpr bool hasError(Result result) {
    return result != Result::Ok;
}

constexpr bool hasFlag(Result result, Result flag) {
    return hasError(flag) && (result & flag) == flag;
}

}  // namespace goo
