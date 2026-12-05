#pragma once

#include <algorithm>
#include <cstddef>
#include <flat_map>
#include <flat_set>
#include <format>
#include <functional>
#include <iterator>
#include <numeric>
#include <random>
#include <ranges>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "book_database.hpp"

namespace bookdb {

struct GenreLess {
    constexpr bool operator()(Genre lhs, Genre rhs) const { return std::to_underlying(lhs) < std::to_underlying(rhs); }
};

template <BookContainerLike T, typename Comparator = TransparentStringLess>
auto buildAuthorHistogramFlat(const BookDatabase<T> &cont, Comparator comp = {}) {
    std::flat_map<std::string, std::size_t, Comparator> histogram{comp};
    std::ranges::for_each(cont, [&](const Book &book) {
        const auto author = histogram.find(book.author);
        if (author == histogram.end()) {
            histogram.emplace(std::string{book.author}, 1);
            return;
        }
        ++author->second;
    });
    return histogram;
}

template <BookIterator It, BookSentinel<It> Sent>
auto calculateGenreRatings(It first, Sent last) {
    struct RatingAccum {
        double sum = 0.0;
        std::size_t count = 0;
    };

    std::flat_set<Genre, GenreLess> genres;
    std::flat_map<Genre, RatingAccum, GenreLess> grouped;
    std::ranges::for_each(std::ranges::subrange(first, last), [&](const Book &book) {
        genres.insert(book.genre);
        auto slot = grouped.find(book.genre);
        if (slot == grouped.end()) {
            slot = grouped.emplace(book.genre, RatingAccum{}).first;
        }
        slot->second.sum += book.rating;
        ++slot->second.count;
    });

    std::flat_map<Genre, double, GenreLess> ratings;
    std::ranges::for_each(genres, [&](Genre genre) {
        const RatingAccum &slot = grouped.at(genre);
        ratings.emplace(genre, slot.sum / static_cast<double>(slot.count));
    });
    return ratings;
}

template <BookContainerLike T>
double calculateAverageRating(const BookDatabase<T> &books) {
    if (books.empty()) {
        return 0.0;
    }

    const double sum = std::transform_reduce(books.begin(), books.end(), 0.0, std::plus<>{},
                                             [](const Book &book) { return book.rating; });
    return sum / static_cast<double>(books.size());
}

template <BookContainerLike T>
auto sampleRandomBooks(const BookDatabase<T> &cont, std::size_t num) {
    std::vector<std::reference_wrapper<const Book>> result;
    if (num == 0) {
        return result;
    }
    if (num > cont.size()) {
        throw std::invalid_argument{"requested sample is larger than the library"};
    }

    std::vector<std::reference_wrapper<const Book>> population;
    population.reserve(cont.size());
    std::ranges::transform(cont, std::back_inserter(population), [](const Book &book) { return std::cref(book); });

    result.reserve(num);
    std::sample(population.begin(), population.end(), std::back_inserter(result), num,
                std::mt19937{std::random_device{}()});
    return result;
}

template <BookContainerLike T, BookComparator Comparator>
auto getTopNBy(BookDatabase<T> &cont, std::size_t n, Comparator comp) {
    std::vector<std::reference_wrapper<const Book>> result;
    if (n == 0 || cont.empty()) {
        return result;
    }

    const auto count = std::min(n, static_cast<std::size_t>(cont.size()));
    const auto mid =
        std::ranges::next(cont.begin(), static_cast<std::iter_difference_t<decltype(cont.begin())>>(count));
    std::ranges::partial_sort(cont, mid, [comp](const Book &lhs, const Book &rhs) { return comp(rhs, lhs); });

    result.reserve(count);
    std::ranges::transform(std::ranges::subrange(cont.begin(), mid), std::back_inserter(result),
                           [](const Book &book) { return std::cref(book); });
    return result;
}

}  // namespace bookdb

namespace std {
template <typename Key, typename T, typename Compare, typename KeyContainer, typename MappedContainer>
struct formatter<flat_map<Key, T, Compare, KeyContainer, MappedContainer>, char> {
    template <typename FormatContext>
    auto format(const flat_map<Key, T, Compare, KeyContainer, MappedContainer> &histogram, FormatContext &fc) const {
        auto out = fc.out();
        out = format_to(out, "{{");
        bool first = true;
        for (const auto &entry : histogram) {
            if (!first) {
                out = format_to(out, ", ");
            }
            first = false;
            out = format_to(out, "{}: {}", entry.first, entry.second);
        }
        return format_to(out, "}}");
    }

    constexpr auto parse(format_parse_context &ctx) { return ctx.begin(); }
};
}  // namespace std
