#ifndef MODELS_H
#define MODELS_H

#include <cstddef>

// ============================================================================
// SYSTEM CONSTANTS & SHARED DATA MODELS
// ============================================================================

const int MAX_BOOKS = 12000;
const int HASH_TABLE_SIZE = 24593;
const int MAX_USERS = 1000;
const int MAX_BORROW_RECORDS = 15000;
const int MAX_FAV_GENRES = 8;
const int MAX_FAV_AUTHORS = 8;
const int MAX_USER_HISTORY = 200;
const int MAX_ACTIVE_BORROWS = 10;

const int MAX_ID_LEN = 24;
const int MAX_ISBN_LEN = 24;
const int MAX_TITLE_LEN = 128;
const int MAX_AUTHOR_LEN = 96;
const int MAX_GENRE_LEN = 48;
const int MAX_DESC_LEN = 320;
const int MAX_DATE_LEN = 16;
const int MAX_USERNAME_LEN = 48;
const int MAX_PASS_LEN = 48;
const int MAX_EXPLAIN_LEN = 256;

const int TRIE_ALPHABET = 38;
const int MAX_TRIE_NODES = 120000;
const int MAX_TRIE_BOOK_IDS = 16;
const int MAX_SEARCH_RESULTS = 200;
const int MAX_PATTERN_OCCURRENCES = 64;

const int MAX_GRAPH_VERTICES = 12000;
const int MAX_GRAPH_EDGES = 80000;
const int MAX_QUEUE_SIZE = 16384;
const int MAX_STACK_SIZE = 16384;
const int MAX_RELATED_RESULTS = 500;

const int MAX_CANDIDATES = 500;
const int MAX_KNAPSACK_ITEMS = 120;
const int MAX_KNAPSACK_CAP = 2400;
const int MAX_AUDIT_LOGS = 500;

enum SlotState {
    SLOT_EMPTY = 0,
    SLOT_OCCUPIED = 1,
    SLOT_DELETED = 2
};

enum UserRole {
    ROLE_GUEST = 0,
    ROLE_STUDENT = 1,
    ROLE_LIBRARIAN = 2
};

enum SortCriterion {
    SORT_BY_SCORE_DESC = 1,
    SORT_BY_RATING_DESC = 2,
    SORT_BY_POPULARITY_DESC = 3,
    SORT_BY_TIME_ASC = 4,
    SORT_BY_TITLE_ASC = 5
};

struct Book {
    int bookId;
    char isbn[MAX_ISBN_LEN];
    char title[MAX_TITLE_LEN];
    char author[MAX_AUTHOR_LEN];
    char genre[MAX_GENRE_LEN];
    char description[MAX_DESC_LEN];
    double rating;
    int popularity;
    int readingTimeMinutes;
    bool available;
    bool active;
};

struct User {
    int userId;
    char username[MAX_USERNAME_LEN];
    char password[MAX_PASS_LEN];
    char fullName[MAX_AUTHOR_LEN];
    UserRole role;
    char favGenres[MAX_FAV_GENRES][MAX_GENRE_LEN];
    int favGenreCount;
    char favAuthors[MAX_FAV_AUTHORS][MAX_AUTHOR_LEN];
    int favAuthorCount;
    int readBookIds[MAX_USER_HISTORY];
    int readCount;
    int borrowedBookIds[MAX_ACTIVE_BORROWS];
    int borrowedCount;
    int availableReadingMinutes;
    bool active;
};

struct BorrowRecord {
    int recordId;
    int userId;
    int bookId;
    char borrowDate[MAX_DATE_LEN];
    char returnDate[MAX_DATE_LEN];
    bool returned;
    int ratingGiven;
};

struct SearchMatch {
    int bookIndex;
    int bookId;
    int matchCount;
    int firstPosition;
    long long comparisons;
    double relevanceScore;
};

struct RelatedBookItem {
    int bookIndex;
    int bookId;
    int depth;
    int edgeStrength;
    int pathScore;
    int parentBookIndex;
};

struct RecommendationWeights {
    double weightGenre;
    double weightAuthor;
    double weightCollab;
    double weightRating;
    double weightPopularity;
};

struct RecommendationItem {
    int bookIndex;
    int bookId;
    double genreScore;
    double authorScore;
    double collabScore;
    double ratingScore;
    double popularityScore;
    double totalScore;
    double rating;
    int popularity;
    int readingTimeMinutes;
    char title[MAX_TITLE_LEN];
    char author[MAX_AUTHOR_LEN];
    char genre[MAX_GENRE_LEN];
    char explanation[MAX_EXPLAIN_LEN];
};

struct KnapsackPlan {
    int selectedIndices[MAX_KNAPSACK_ITEMS];
    int selectedCount;
    int totalReadingTime;
    int capacityMinutes;
    int unusedMinutes;
    double totalRecommendationValue;
    long long dpStatesEvaluated;
    double executionTimeMs;
    bool valid;
};

struct BenchmarkMetrics {
    int inputSize;
    char algorithmA[48];
    char algorithmB[48];
    double timeAMs;
    double timeBMs;
    long long opsA;
    long long opsB;
    int trials;
};

struct AuditEntry {
    int entryId;
    char timestamp[24];
    char actor[MAX_USERNAME_LEN];
    char action[64];
    char details[128];
};

struct TestStats {
    int totalTests;
    int passedTests;
    int failedTests;
};

#endif // MODELS_H
