#ifndef EXTENDED_MODULES_H
#define EXTENDED_MODULES_H

#include "Models.h"
#include "Catalogue.h"
#include "SearchEngine.h"
#include "BookGraph.h"
#include "Recommendation.h"

namespace PersistenceManager {
bool saveUsersToFile(const char* filename, UserManager& um);
bool saveConfigToFile(const char* filename, const RecommendationWeights& w, int graphThreshold);
bool loadConfigFromFile(const char* filename, RecommendationEngine& rec, int& graphThreshold);
}

namespace UserPersistenceLoader {
int loadUsersFromFile(const char* filename, UserManager& um);
}

struct BookReview {
    int reviewId;
    int bookId;
    int userId;
    int rating;
    char reviewerName[MAX_USERNAME_LEN];
    char date[MAX_DATE_LEN];
    char comment[192];
};

class ReviewManager {
private:
    BookReview* reviews;
    int capacity;
    int count;
    int nextReviewId;

public:
    ReviewManager(int cap = 2000);
    ~ReviewManager();
    int getCount() const;
    bool addReview(int bookId, int userId, const char* reviewerName, int rating, const char* comment, const char* date);
    int displayReviewsForBook(int bookId) const;
    bool saveToFile(const char* filename) const;
    int loadFromFile(const char* filename);
    void seedDefaultReviews();
};

struct BookmarkList {
    int userId;
    int bookIds[32];
    int count;
};

class ReadingListManager {
private:
    BookmarkList* lists;
    int capacity;
    int listCount;
    int findOrCreateUserList(int userId);

public:
    ReadingListManager(int cap = MAX_USERS);
    ~ReadingListManager();
    bool addBookmark(int userId, int bookId);
    bool removeBookmark(int userId, int bookId);
    void displayBookmarks(int userId, Catalogue& cat) const;
};

namespace LoanPolicyManager {
int parseDateToSerialDays(const char* dateStr);
int daysBetweenDates(const char* startDate, const char* endDate);
double calculateLateFee(int daysBorrowed, int allowedDays, double feePerDay);
void generateOverdueReport(const BorrowHistory& history, Catalogue& cat, const char* referenceDate, int loanPeriodDays);
}

struct WaitlistBucket {
    int bookId;
    int userQueue[32];
    int frontIdx;
    int rearIdx;
    int count;
};

class ReservationWaitlist {
private:
    WaitlistBucket* buckets;
    int capacity;
    int bucketCount;
    int findBucket(int bookId) const;
    int findOrCreateBucket(int bookId);

public:
    ReservationWaitlist(int cap = 500);
    ~ReservationWaitlist();
    bool enqueueReservation(int bookId, int userId);
    int dequeueNextUser(int bookId);
    int getWaitlistLength(int bookId) const;
    void displayBookWaitlist(int bookId, const UserManager& um) const;
};

class TrieWordIndexer {
private:
    TitleTrie wordTrie;

public:
    TrieWordIndexer();
    void indexCatalogueWords(const Catalogue& cat);
    void indexWordsFromText(const char* text, int bookId);
    int searchWordPrefix(Catalogue& cat, const char* wordPrefix, int* outBookIndices, int maxOut) const;
    int getNodeCount() const;
};

namespace ContentSimilarityEngine {
double computeBookContentSimilarity(const Book& a, const Book& b);
int findSimilarColdStartBooks(const Catalogue& cat, int targetIdx, int* outIndices, double* outScores, int maxOut);
}

namespace CollaborativeUserMatcher {
double computeUserSimilarity(const User& a, const User& b);
void displaySimilarReaders(const User& target, const UserManager& um, int topN);
}

namespace GenreTaxonomy {
const char* getParentCategory(const char* genre);
void displayCategoryBreakdown(const Catalogue& cat);
}

class LoanRenewalTracker {
private:
    int bookIds[MAX_BORROW_RECORDS];
    int userIds[MAX_BORROW_RECORDS];
    int renewalCounts[MAX_BORROW_RECORDS];
    int entryCount;
    int findEntry(int userId, int bookId) const;

public:
    LoanRenewalTracker();
    bool renewLoan(int userId, int bookId, const ReservationWaitlist& wl, char* msg, int msgMax);
    void resetOnReturn(int userId, int bookId);
};

namespace ReadingVelocityAnalyzer {
void analyzeUserReadingProfile(const User& user, Catalogue& cat, const BorrowHistory& hist);
}

#endif // EXTENDED_MODULES_H
