#include <gtest/gtest.h>

#include <algorithm>
#include <format>
#include <ranges>
#include <string>
#include <string_view>

#include "book_database.hpp"
#include "comparators.hpp"

using namespace bookdb;

TEST(BookDatabase, PushBackAndEmplaceBackShareAuthorStorage) {
    BookDatabase db;
    db.EmplaceBack("1984", "George Orwell", 1949, Genre::SciFi, 4.0, 190);
    db.EmplaceBack("Animal Farm", "George Orwell", 1945, "Fiction", 4.4, 143);
    db.PushBack(Book{"The Hobbit", "J.R.R. Tolkien", 1937, Genre::Fiction, 4.9, 203});

    const auto books = db.GetBooks();
    ASSERT_EQ(books.size(), 3U);
    EXPECT_EQ(books[0].title, "1984");
    EXPECT_EQ(books[1].genre, Genre::Fiction);
    EXPECT_EQ(books[0].author, "George Orwell");
    EXPECT_EQ(books[0].author.data(), books[1].author.data());
    EXPECT_NE(books[0].author.data(), books[2].author.data());

    const auto &authors = db.GetAuthors();
    EXPECT_EQ(authors.size(), 2U);
    const auto orwell = authors.find(std::string_view{"George Orwell"});
    ASSERT_NE(orwell, authors.end());
    EXPECT_EQ(books[0].author.data(), orwell->data());
    EXPECT_TRUE(authors.contains("J.R.R. Tolkien"));
}

TEST(BookDatabase, InitializerListFillsBooksAndAuthors) {
    const BookDatabase db{
        Book{"1984", "George Orwell", 1949, Genre::SciFi, 4.0, 190},
        Book{"Animal Farm", "George Orwell", 1945, Genre::Fiction, 4.4, 143},
    };

    EXPECT_EQ(db.size(), 2U);
    EXPECT_FALSE(db.empty());
    EXPECT_EQ(db.GetBooks().size(), 2U);
    EXPECT_EQ(db.GetAuthors().size(), 1U);
    EXPECT_EQ(std::ranges::distance(db.begin(), db.end()), 2);
    EXPECT_EQ(db.cbegin()->title, "1984");
    EXPECT_EQ(db.GetBooks().front().author.data(), db.GetAuthors().begin()->data());
}

TEST(BookDatabase, EmptyDatabaseAndClear) {
    BookDatabase db;
    EXPECT_TRUE(db.empty());
    EXPECT_EQ(db.size(), 0U);
    EXPECT_EQ(db.begin(), db.end());
    EXPECT_TRUE(db.GetBooks().empty());
    EXPECT_TRUE(db.GetAuthors().empty());

    db.EmplaceBack("1984", "George Orwell", 1949, Genre::SciFi, 4.0, 190);
    db.Clear();
    EXPECT_TRUE(db.empty());
    EXPECT_TRUE(db.GetAuthors().empty());
    EXPECT_EQ(db.cbegin(), db.cend());
}

TEST(BookDatabase, AuthorViewsStayValidAfterManyInserts) {
    BookDatabase db;
    for (int i = 0; i < 200; ++i) {
        db.EmplaceBack("Title " + std::to_string(i), "Author " + std::to_string(i), 2000, Genre::Mystery, 3.5, i);
    }
    db.EmplaceBack("Another", "Author 0", 1999, Genre::Fiction, 5.0, 1);

    ASSERT_EQ(db.size(), 201U);
    EXPECT_EQ(db.GetAuthors().size(), 200U);

    for (const Book &book : db.GetBooks()) {
        const auto author = db.GetAuthors().find(book.author);
        ASSERT_NE(author, db.GetAuthors().end());
        EXPECT_EQ(book.author.data(), author->data());
    }
}

TEST(BookDatabase, SortThroughIteratorsKeepsAuthorViews) {
    BookDatabase db;
    db.EmplaceBack("B", "B Author", 2000, Genre::Fiction, 1.0, 1);
    db.EmplaceBack("A", "A Author", 1990, Genre::Fiction, 2.0, 2);

    std::ranges::sort(db, comp::LessByTitle{});
    EXPECT_EQ(db.GetBooks().front().title, "A");
    EXPECT_EQ(db.GetBooks().back().title, "B");

    for (const Book &book : db) {
        const auto author = db.GetAuthors().find(book.author);
        ASSERT_NE(author, db.GetAuthors().end());
        EXPECT_EQ(book.author.data(), author->data());
    }
}

TEST(BookDatabase, FormatsBooksAndAuthors) {
    BookDatabase db;
    db.EmplaceBack("1984", "George Orwell", 1949, Genre::SciFi, 4.0, 190);

    const auto text = std::format("{}", db);
    EXPECT_NE(text.find("size = 1"), std::string::npos);
    EXPECT_NE(text.find("1984"), std::string::npos);
    EXPECT_NE(text.find("George Orwell"), std::string::npos);
    EXPECT_NE(text.find("SciFi"), std::string::npos);
}
