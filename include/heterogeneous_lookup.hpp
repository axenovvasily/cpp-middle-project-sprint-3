#pragma once

#include <cstddef>
#include <functional>
#include <string>
#include <string_view>

namespace bookdb {

struct TransparentStringLess {
    using is_transparent = void;

    template <typename Left, typename Right>
    constexpr bool operator()(const Left &lhs, const Right &rhs) const {
        return std::string_view{lhs} < std::string_view{rhs};
    }
};

struct TransparentStringEqual {
    using is_transparent = void;

    template <typename Left, typename Right>
    constexpr bool operator()(const Left &lhs, const Right &rhs) const {
        return std::string_view{lhs} == std::string_view{rhs};
    }
};

struct TransparentStringHash {
    using is_transparent = void;

    template <typename T>
    std::size_t operator()(const T &value) const noexcept {
        return std::hash<std::string_view>{}(std::string_view{value});
    }
};

static_assert(TransparentStringLess{}(std::string_view{"a"}, std::string{"b"}));
static_assert(!TransparentStringLess{}("b", "a"));
static_assert(TransparentStringEqual{}("same", std::string_view{"same"}));
static_assert(!TransparentStringEqual{}(std::string{"a"}, "b"));

}  // namespace bookdb
