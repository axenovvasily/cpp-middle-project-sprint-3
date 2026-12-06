#include <gtest/gtest.h>

#include <algorithm>
#include <format>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_set>

#include "book_database.hpp"
#include "comparators.hpp"
#include "filters.hpp"
#include "heterogeneous_lookup.hpp"
#include "statsistics.hpp"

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

TEST(Book, UnknownGenreNameBecomesUnknown) {
    const Book book{"Title", "Author", 2001, "not-a-genre", 1.0, 0};
    EXPECT_EQ(book.genre, Genre::Unknown);

    const auto text = std::format("{}", book);
    EXPECT_NE(text.find("Title"), std::string::npos);
    EXPECT_NE(text.find("Unknown"), std::string::npos);
}

TEST(TransparentStringLookup, HashAndEqualAgreeForStringAndView) {
    const std::string owned = "George Orwell";
    const std::string_view view = owned;
    EXPECT_EQ(TransparentStringHash{}(owned), TransparentStringHash{}(view));
    EXPECT_TRUE(TransparentStringEqual{}(owned, view));
    EXPECT_TRUE(TransparentStringLess{}(std::string_view{"A"}, owned));

    std::unordered_set<std::string, TransparentStringHash, TransparentStringEqual> authors;
    authors.emplace(owned);
    EXPECT_NE(authors.find(view), authors.end());
    EXPECT_TRUE(authors.contains("George Orwell"));
}

TEST(Statistics, EmptyLibrary) {
    const BookDatabase db;
    EXPECT_TRUE(buildAuthorHistogramFlat(db).empty());
    EXPECT_TRUE(calculateGenreRatings(db.begin(), db.end()).empty());
    EXPECT_DOUBLE_EQ(calculateAverageRating(db), 0.0);
    EXPECT_TRUE(sampleRandomBooks(db, 0).empty());
    EXPECT_THROW(sampleRandomBooks(db, 1), std::invalid_argument);

    BookDatabase mutable_db;
    EXPECT_TRUE(getTopNBy(mutable_db, 3, comp::LessByRating{}).empty());
}

TEST(Statistics, AveragesHistogramSampleAndTop) {
    BookDatabase db;
    db.EmplaceBack("1984", "George Orwell", 1949, Genre::SciFi, 4.0, 190);
    db.EmplaceBack("Animal Farm", "George Orwell", 1945, Genre::Fiction, 4.4, 143);
    db.EmplaceBack("The Hobbit", "J.R.R. Tolkien", 1937, Genre::Fiction, 4.9, 203);
    db.EmplaceBack("Dune", "Frank Herbert", 1965, "SciFi", 4.6, 50);

    const auto histogram = buildAuthorHistogramFlat(db);
    EXPECT_EQ(histogram.size(), 3U);
    EXPECT_EQ(histogram.find(std::string_view{"George Orwell"})->second, 2U);
    EXPECT_EQ(histogram.find("Frank Herbert")->second, 1U);

    const auto ratings = calculateGenreRatings(db.begin(), db.end());
    EXPECT_DOUBLE_EQ(ratings.find(Genre::Fiction)->second, (4.4 + 4.9) / 2.0);
    EXPECT_DOUBLE_EQ(ratings.find(Genre::SciFi)->second, (4.0 + 4.6) / 2.0);
    EXPECT_EQ(ratings.find(Genre::Mystery), ratings.end());
    EXPECT_DOUBLE_EQ(calculateAverageRating(db), (4.0 + 4.4 + 4.9 + 4.6) / 4.0);

    const auto sample = sampleRandomBooks(db, 3);
    ASSERT_EQ(sample.size(), 3U);
    for (const auto &book : sample) {
        const auto found = std::ranges::find_if(db, [&](const Book &candidate) { return &candidate == &book.get(); });
        EXPECT_NE(found, db.end());
    }
    EXPECT_EQ(sampleRandomBooks(db, db.size()).size(), db.size());
    EXPECT_THROW(sampleRandomBooks(db, db.size() + 1), std::invalid_argument);

    const auto top = getTopNBy(db, 2, comp::LessByRating{});
    ASSERT_EQ(top.size(), 2U);
    EXPECT_EQ(top[0].get().title, "The Hobbit");
    EXPECT_EQ(top[1].get().title, "Dune");
    EXPECT_EQ(db.GetBooks().front().title, "The Hobbit");

    const auto every_year = getTopNBy(db, 100, comp::LessByYear{});
    ASSERT_EQ(every_year.size(), 4U);
    EXPECT_EQ(every_year.front().get().year, 1965);
    EXPECT_TRUE(getTopNBy(db, 0, comp::LessByRating{}).empty());
}

TEST(Filters, CombinationsAndBoundaries) {
    BookDatabase db;
    db.EmplaceBack("1984", "George Orwell", 1949, Genre::SciFi, 4.0, 190);
    db.EmplaceBack("The Great Gatsby", "F. Scott Fitzgerald", 1925, Genre::Fiction, 4.5, 120);
    db.EmplaceBack("Pride and Prejudice", "Jane Austen", 1813, Genre::Fiction, 4.7, 178);
    db.EmplaceBack("The Hobbit", "J.R.R. Tolkien", 1937, Genre::Fiction, 4.9, 203);

    const auto twentieth = filterBooks(db.begin(), db.end(), all_of(YearBetween(1900, 1999), RatingAbove(4.5)));
    ASSERT_EQ(twentieth.size(), 2U);
    EXPECT_EQ(twentieth[0].get().title, "The Great Gatsby");
    EXPECT_EQ(twentieth[1].get().title, "The Hobbit");
    EXPECT_EQ(&twentieth[0].get(), &db.GetBooks()[1]);

    const auto either = filterBooks(db.begin(), db.end(), any_of(GenreIs(Genre::SciFi), YearBetween(1800, 1820)));
    ASSERT_EQ(either.size(), 2U);
    EXPECT_EQ(either[0].get().title, "1984");
    EXPECT_EQ(either[1].get().title, "Pride and Prejudice");

    EXPECT_EQ(filterBooks(db.begin(), db.end(), all_of()).size(), db.size());
    EXPECT_TRUE(filterBooks(db.begin(), db.end(), any_of()).empty());
    EXPECT_TRUE(filterBooks(db.begin(), db.end(), YearBetween(2020, 2010)).empty());
    EXPECT_TRUE(filterBooks(db.end(), db.end(), GenreIs(Genre::Fiction)).empty());
    EXPECT_EQ(filterBooks(db.begin(), db.end(), RatingAbove(4.5)).size(), 3U);
    EXPECT_EQ(filterBooks(db.begin(), db.end(), RatingAbove(4.9)).size(), 1U);
    EXPECT_TRUE(filterBooks(db.begin(), db.end(), RatingAbove(5.0)).empty());
}
