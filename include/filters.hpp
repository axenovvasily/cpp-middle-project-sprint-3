#pragma once

#include <algorithm>
#include <cstddef>
#include <functional>
#include <iterator>
#include <ranges>
#include <utility>
#include <vector>

#include "book.hpp"
#include "concepts.hpp"

namespace bookdb {

constexpr auto YearBetween(int start, int end) {
    return [start, end](const Book &book) { return book.year >= start && book.year <= end; };
}

constexpr auto RatingAbove(double min_rating) {
    return [min_rating](const Book &book) { return book.rating >= min_rating; };
}

constexpr auto GenreIs(Genre genre) {
    return [genre](const Book &book) { return book.genre == genre; };
}

template <BookIterator It, BookSentinel<It> Sent, BookPredicate Pred>
auto filterBooks(It first, Sent last, Pred pred) {
    std::vector<std::reference_wrapper<const Book>> result;
    if constexpr (std::sized_sentinel_for<Sent, It>) {
        result.reserve(static_cast<std::size_t>(std::ranges::distance(first, last)));
    }

    std::ranges::for_each(std::ranges::subrange(first, last), [&](const Book &book) {
        if (pred(book)) {
            result.push_back(std::cref(book));
        }
    });
    return result;
}

template <BookPredicate... Preds>
constexpr auto all_of(Preds... preds) {
    return [... preds = std::move(preds)](const Book &book) { return (preds(book) && ...); };
}

template <BookPredicate... Preds>
constexpr auto any_of(Preds... preds) {
    return [... preds = std::move(preds)](const Book &book) { return (preds(book) || ...); };
}

namespace {

constexpr bool FiltersAcceptBooksAtCompileTime() {
    const Book book{"Title", "Author", 1950, Genre::Fiction, 4.5, 1};
    return YearBetween(1900, 1999)(book) && RatingAbove(4.5)(book) && GenreIs(Genre::Fiction)(book) &&
           !YearBetween(2000, 2010)(book) && !RatingAbove(4.6)(book) &&
           all_of(YearBetween(1900, 1999), RatingAbove(4.5), GenreIs(Genre::Fiction))(book) &&
           any_of(GenreIs(Genre::SciFi), GenreIs(Genre::Fiction))(book) && all_of()(book) && !any_of()(book);
}

static_assert(FiltersAcceptBooksAtCompileTime());

}  // namespace

}  // namespace bookdb
