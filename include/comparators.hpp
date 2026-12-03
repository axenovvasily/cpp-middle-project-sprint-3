#pragma once

#include <utility>

#include "book.hpp"

namespace bookdb::comp {

struct LessByAuthor {
    constexpr bool operator()(const Book &lhs, const Book &rhs) const { return lhs.author < rhs.author; }
};

struct LessByTitle {
    constexpr bool operator()(const Book &lhs, const Book &rhs) const { return lhs.title < rhs.title; }
};

struct LessByYear {
    constexpr bool operator()(const Book &lhs, const Book &rhs) const { return lhs.year < rhs.year; }
};

struct LessByGenre {
    constexpr bool operator()(const Book &lhs, const Book &rhs) const {
        return std::to_underlying(lhs.genre) < std::to_underlying(rhs.genre);
    }
};

struct LessByRating {
    constexpr bool operator()(const Book &lhs, const Book &rhs) const { return lhs.rating < rhs.rating; }
};

struct LessByReadCount {
    constexpr bool operator()(const Book &lhs, const Book &rhs) const { return lhs.read_count < rhs.read_count; }
};

// В демонстрации популярность книги — это число прочтений.
using LessByPopularity = LessByReadCount;

namespace {

constexpr bool ComparatorsOrderEveryField() {
    const Book low{"A", "A", 1900, Genre::Fiction, 1.0, 1};
    const Book high{"B", "B", 2000, Genre::Mystery, 5.0, 10};
    return LessByAuthor{}(low, high) && LessByTitle{}(low, high) && LessByYear{}(low, high) &&
           LessByGenre{}(low, high) && LessByRating{}(low, high) && LessByPopularity{}(low, high) &&
           !LessByAuthor{}(high, low) && !LessByTitle{}(low, low);
}

static_assert(ComparatorsOrderEveryField());

}  // namespace

}  // namespace bookdb::comp
