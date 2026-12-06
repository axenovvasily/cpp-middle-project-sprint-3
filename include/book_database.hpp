#pragma once

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <format>
#include <initializer_list>
#include <ranges>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "book.hpp"
#include "concepts.hpp"
#include "heterogeneous_lookup.hpp"

namespace bookdb {

template <BookContainerLike BookContainer = std::vector<Book>>
class BookDatabase {
public:
    using value_type = Book;
    using reference = Book &;
    using const_reference = const Book &;
    using iterator = typename BookContainer::iterator;
    using const_iterator = typename BookContainer::const_iterator;
    using size_type = typename BookContainer::size_type;
    using difference_type = typename BookContainer::difference_type;

    using AuthorContainer = std::set<std::string, TransparentStringLess>;

    BookDatabase() = default;

    BookDatabase(std::initializer_list<Book> books) {
        if constexpr (requires(BookContainer &container) { container.reserve(books.size()); }) {
            books_.reserve(books.size());
        }
        std::ranges::for_each(books, [this](const Book &book) { PushBack(book); });
    }

    void Clear() {
        books_.clear();
        authors_.clear();
    }

    iterator begin() { return books_.begin(); }
    iterator end() { return books_.end(); }
    const_iterator begin() const { return books_.begin(); }
    const_iterator end() const { return books_.end(); }
    const_iterator cbegin() const { return books_.cbegin(); }
    const_iterator cend() const { return books_.cend(); }

    size_type size() const { return books_.size(); }
    bool empty() const { return books_.empty(); }

    void PushBack(const Book &book) { Add(book); }
    void PushBack(Book &&book) { Add(std::move(book)); }

    template <typename... Args>
        requires std::constructible_from<Book, Args...>
    void EmplaceBack(Args &&...args) {
        PushBack(Book{std::forward<Args>(args)...});
    }

    std::span<const Book> GetBooks() const { return {std::ranges::data(books_), std::ranges::size(books_)}; }
    std::span<Book> GetBooks() { return {std::ranges::data(books_), std::ranges::size(books_)}; }

    const AuthorContainer &GetAuthors() { return authors_; }
    const AuthorContainer &GetAuthors() const { return authors_; }

private:
    template <typename BookT>
    void Add(BookT &&book) {
        const std::string_view author_name = book.author;
        auto author_it = authors_.find(author_name);
        if (author_it == authors_.end()) {
            author_it = authors_.emplace(std::string{author_name}).first;
        }

        Book stored{std::forward<BookT>(book)};
        stored.author = *author_it;
        books_.push_back(std::move(stored));
    }

    BookContainer books_;
    AuthorContainer authors_;
};

}  // namespace bookdb

namespace std {
template <>
struct formatter<bookdb::BookDatabase<std::vector<bookdb::Book>>> {
    template <typename FormatContext>
    auto format(const bookdb::BookDatabase<std::vector<bookdb::Book>> &db, FormatContext &fc) const {
        format_to(fc.out(), "BookDatabase (size = {}): ", db.size());

        format_to(fc.out(), "Books:\n");
        for (const auto &book : db.GetBooks()) {
            format_to(fc.out(), "- {}\n", book);
        }

        format_to(fc.out(), "Authors:\n");
        for (const auto &author : db.GetAuthors()) {
            format_to(fc.out(), "- {}\n", author);
        }
        return fc.out();
    }

    constexpr auto parse(format_parse_context &ctx) {
        return ctx.begin();  // Просто игнорируем пользовательский формат
    }
};
}  // namespace std
