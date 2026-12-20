#ifndef RECOMMENDATION_H
#define RECOMMENDATION_H

#include "Models.h"
#include "Catalogue.h"
#include "BookGraph.h"

class UserManager {
private:
    User* users;
    int capacity;
    int count;
    int nextUserId;

public:
    UserManager(int cap = MAX_USERS);
    ~UserManager();

    static void initEmptyUser(User& u);
    int getCount() const;
    User* getUserById(int userId);
    const User* getUserByIdConst(int userId) const;
    User* authenticate(const char* username, const char* password, UserRole requiredRole);
    bool usernameExists(const char* username) const;
    int registerUser(const char* username, const char* password, const char* fullName,
                     UserRole role, int readingBudgetMins, char* errMsg, int errMax);

    static bool addFavGenre(User& u, const char* genre);
    static bool addFavAuthor(User& u, const char* author);
    static bool hasReadBook(const User& u, int bookId);
    static bool hasBorrowedBook(const User& u, int bookId);
    static bool markBookRead(User& u, int bookId);
    static bool borrowBookToUser(User& u, int bookId);
    static bool returnBookFromUser(User& u, int bookId);
    int loadFromFile(const char* filename);
    void seedDefaultUsers();
};

namespace Sorting {
void mergeSort(RecommendationItem* arr, int count, SortCriterion criterion, long long& comparisons, long long& moves);
void quickSort(RecommendationItem* arr, int count, SortCriterion criterion, long long& comparisons, long long& swaps, int& maxDepth);
}

class RecommendationEngine {
private:
    RecommendationWeights weights;
    bool matchesFavGenre(const User& u, const char* genre) const;
    bool matchesFavAuthor(const User& u, const char* author) const;

public:
    RecommendationEngine();
    const RecommendationWeights& getWeights() const;
    bool setWeights(double wG, double wA, double wC, double wR, double wP);
    int generateRecommendations(Catalogue& cat, const BookGraph& graph, const User& user,
                                bool onlyAvailable, RecommendationItem* outItems, int maxOut) const;
    void printRecommendationsReport(const RecommendationItem* items, int count, int topN, const User& user) const;
};

namespace KnapsackDP {
KnapsackPlan solveReadingPlan(const RecommendationItem* candidates, int candCount, int capacityMinutes);
void printKnapsackPlan(const KnapsackPlan& plan, const RecommendationItem* candidates);
}

namespace RecommendationTests {
TestStats runAllTests();
}

#endif // RECOMMENDATION_H
