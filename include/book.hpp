#pragma once

#include <format>
#include <stdexcept>
#include <string>
#include <string_view>

namespace bookdb {

enum class Genre { Fiction, NonFiction, SciFi, Biography, Mystery, Unknown };

constexpr Genre GenreFromString(std::string_view name) noexcept {
    if (name == "Fiction") {
        return Genre::Fiction;
    }
    if (name == "NonFiction") {
        return Genre::NonFiction;
    }
    if (name == "SciFi") {
        return Genre::SciFi;
    }
    if (name == "Biography") {
        return Genre::Biography;
    }
    if (name == "Mystery") {
        return Genre::Mystery;
    }
    if (name == "Unknown") {
        return Genre::Unknown;
    }
    return Genre::Unknown;
}

struct Book {
    // string_view для экономии памяти, чтобы ссылаться на оригинальную строку, хранящуюся в другом контейнере
    std::string_view author;
    std::string title;

    int year;
    Genre genre;
    double rating;
    int read_count;

    constexpr Book(std::string_view book_title, std::string_view book_author, int book_year, Genre book_genre,
                   double book_rating, int book_read_count)
        : author(book_author), title(book_title), year(book_year), genre(book_genre), rating(book_rating),
          read_count(book_read_count) {}

    constexpr Book(std::string_view book_title, std::string_view book_author, int book_year,
                   std::string_view book_genre, double book_rating, int book_read_count)
        : Book(book_title, book_author, book_year, GenreFromString(book_genre), book_rating, book_read_count) {}
};

static_assert(GenreFromString("Mystery") == Genre::Mystery);
static_assert(GenreFromString("no-such-genre") == Genre::Unknown);

namespace {

constexpr bool ConstructorsAreConstexpr() {
    const Book by_enum{"1984", "George Orwell", 1949, Genre::SciFi, 4.0, 190};
    const Book by_name{"Dune", "Frank Herbert", 1965, "SciFi", 4.6, 50};
    return by_enum.title == "1984" && by_enum.author == "George Orwell" && by_enum.year == 1949 &&
           by_enum.genre == Genre::SciFi && by_enum.rating == 4.0 && by_enum.read_count == 190 &&
           by_name.genre == Genre::SciFi && by_name.author == "Frank Herbert";
}

static_assert(ConstructorsAreConstexpr());

}  // namespace

}  // namespace bookdb

namespace std {
template <>
struct formatter<bookdb::Genre, char> {
    template <typename FormatContext>
    auto format(const bookdb::Genre g, FormatContext &fc) const {
        std::string genre_str;

        // clang-format off
        using bookdb::Genre;
        switch (g) {
            case Genre::Fiction:    genre_str = "Fiction"; break;
            case Genre::Mystery:    genre_str = "Mystery"; break;
            case Genre::NonFiction: genre_str = "NonFiction"; break;
            case Genre::SciFi:      genre_str = "SciFi"; break;
            case Genre::Biography:  genre_str = "Biography"; break;
            case Genre::Unknown:    genre_str = "Unknown"; break;
            default:
                throw logic_error{"Unsupported bookdb::Genre"};
            }
        // clang-format on
        return format_to(fc.out(), "{}", genre_str);
    }

    constexpr auto parse(format_parse_context &ctx) {
        return ctx.begin();  // Просто игнорируем пользовательский формат
    }
};

template <>
struct formatter<bookdb::Book, char> {
    template <typename FormatContext>
    auto format(const bookdb::Book &book, FormatContext &fc) const {
        return format_to(fc.out(), "\"{}\" by {} ({}) [{}] rating: {} reads: {}", book.title, book.author, book.year,
                         book.genre, book.rating, book.read_count);
    }

    constexpr auto parse(format_parse_context &ctx) { return ctx.begin(); }
};

}  // namespace std
