#pragma once

#include <concepts>
#include <cstddef>
#include <iterator>
#include <ranges>
#include <utility>
#include <vector>

#include "book.hpp"

namespace bookdb {

template <typename T>
concept BookContainerLike =
    std::ranges::contiguous_range<T> && std::ranges::sized_range<T> &&
    std::same_as<std::ranges::range_value_t<T>, Book> && requires(T &container, const Book &book, Book &&moved) {
        container.push_back(book);
        container.push_back(std::move(moved));
        container.clear();
        { container.size() } -> std::convertible_to<std::size_t>;
    };

template <typename T>
concept BookIterator = std::input_iterator<T> && std::same_as<std::iter_value_t<T>, Book>;

template <typename Iterator, typename Sentinel>
concept BookSentinel = std::sentinel_for<Sentinel, Iterator>;

template <typename P>
concept BookPredicate = std::predicate<P, const Book &>;

template <typename C>
concept BookComparator = std::strict_weak_order<C, const Book &, const Book &>;

static_assert(BookContainerLike<std::vector<Book>>);
static_assert(!BookContainerLike<std::vector<int>>);
static_assert(BookIterator<std::vector<Book>::iterator>);
static_assert(BookIterator<std::vector<Book>::const_iterator>);
static_assert(BookSentinel<std::vector<Book>::iterator, std::vector<Book>::iterator>);
static_assert(BookPredicate<decltype([](const Book &) { return true; })>);
static_assert(BookComparator<decltype([](const Book &lhs, const Book &rhs) { return lhs.year < rhs.year; })>);

}  // namespace bookdb
