#include "../Headers/Recommendation.h"
#include "../Headers/Utilities.h"
#include <iostream>
#include <cstring>
#include <iomanip>
#include <cstdio>
#include <cmath>
#include <ctime>

using namespace std;

UserManager::UserManager(int cap) {
    capacity = cap > 0 ? cap : MAX_USERS;
    users = new User[capacity];
    count = 0;
    nextUserId = 1;
    for (int i = 0; i < capacity; i++) initEmptyUser(users[i]);
}
UserManager::~UserManager() { delete[] users; }

void UserManager::initEmptyUser(User& u) {
    u.userId = 0; u.username[0] = '\0'; u.password[0] = '\0'; u.fullName[0] = '\0';
    u.role = ROLE_STUDENT; u.favGenreCount = 0; u.favAuthorCount = 0;
    u.readCount = 0; u.borrowedCount = 0; u.availableReadingMinutes = 600; u.active = false;
}

int UserManager::getCount() const { return count; }

User* UserManager::getUserById(int userId) {
    for (int i = 0; i < count; i++) if (users[i].active && users[i].userId == userId) return &users[i];
    return NULL;
}

const User* UserManager::getUserByIdConst(int userId) const {
    for (int i = 0; i < count; i++) if (users[i].active && users[i].userId == userId) return &users[i];
    return NULL;
}

User* UserManager::authenticate(const char* username, const char* password, UserRole requiredRole) {
    for (int i = 0; i < count; i++) {
        if (!users[i].active) continue;
        if (Utilities::equalsIgnoreCase(users[i].username, username) &&
            strcmp(users[i].password, password) == 0 && users[i].role == requiredRole) {
            return &users[i];
        }
    }
    return NULL;
}

bool UserManager::usernameExists(const char* username) const {
    for (int i = 0; i < count; i++) {
        if (users[i].active && Utilities::equalsIgnoreCase(users[i].username, username)) return true;
    }
    return false;
}

int UserManager::registerUser(const char* username, const char* password, const char* fullName,
                              UserRole role, int readingBudgetMins, char* errMsg, int errMax) {
    if (count >= capacity) { Utilities::safeCopy(errMsg, "User capacity reached.", errMax); return -1; }
    if (Utilities::isBlankString(username) || Utilities::isBlankString(password) || Utilities::isBlankString(fullName)) {
        Utilities::safeCopy(errMsg, "Username, password, and full name are required.", errMax);
        return -1;
    }
    if (usernameExists(username)) { Utilities::safeCopy(errMsg, "Username already exists.", errMax); return -1; }

    User& u = users[count++];
    initEmptyUser(u);
    u.userId = nextUserId++;
    Utilities::safeCopy(u.username, username, MAX_USERNAME_LEN);
    Utilities::safeCopy(u.password, password, MAX_PASS_LEN);
    Utilities::safeCopy(u.fullName, fullName, MAX_AUTHOR_LEN);
    u.role = role;
    u.availableReadingMinutes = readingBudgetMins > 0 ? readingBudgetMins : 600;
    u.active = true;
    Utilities::safeCopy(errMsg, "User registered successfully.", errMax);
    return u.userId;
}

bool UserManager::addFavGenre(User& u, const char* genre) {
    if (Utilities::isBlankString(genre) || u.favGenreCount >= MAX_FAV_GENRES) return false;
    for (int i = 0; i < u.favGenreCount; i++) if (Utilities::equalsIgnoreCase(u.favGenres[i], genre)) return true;
    Utilities::safeCopy(u.favGenres[u.favGenreCount++], genre, MAX_GENRE_LEN);
    return true;
}

bool UserManager::addFavAuthor(User& u, const char* author) {
    if (Utilities::isBlankString(author) || u.favAuthorCount >= MAX_FAV_AUTHORS) return false;
    for (int i = 0; i < u.favAuthorCount; i++) if (Utilities::equalsIgnoreCase(u.favAuthors[i], author)) return true;
    Utilities::safeCopy(u.favAuthors[u.favAuthorCount++], author, MAX_AUTHOR_LEN);
    return true;
}

bool UserManager::hasReadBook(const User& u, int bookId) {
    for (int i = 0; i < u.readCount; i++) if (u.readBookIds[i] == bookId) return true;
    return false;
}

bool UserManager::hasBorrowedBook(const User& u, int bookId) {
    for (int i = 0; i < u.borrowedCount; i++) if (u.borrowedBookIds[i] == bookId) return true;
    return false;
}

bool UserManager::markBookRead(User& u, int bookId) {
    if (hasReadBook(u, bookId)) return true;
    if (u.readCount >= MAX_USER_HISTORY) return false;
    u.readBookIds[u.readCount++] = bookId;
    return true;
}

bool UserManager::borrowBookToUser(User& u, int bookId) {
    if (hasBorrowedBook(u, bookId) || u.borrowedCount >= MAX_ACTIVE_BORROWS) return false;
    u.borrowedBookIds[u.borrowedCount++] = bookId;
    markBookRead(u, bookId);
    return true;
}

bool UserManager::returnBookFromUser(User& u, int bookId) {
    int pos = -1;
    for (int i = 0; i < u.borrowedCount; i++) if (u.borrowedBookIds[i] == bookId) { pos = i; break; }
    if (pos == -1) return false;
    for (int i = pos; i < u.borrowedCount - 1; i++) u.borrowedBookIds[i] = u.borrowedBookIds[i + 1];
    u.borrowedCount--;
    return true;
}

static void splitUserPipeTokens(char* buf, char outTokens[][MAX_AUTHOR_LEN], int& outCount, int maxTokens) {
    outCount = 0;
    if (buf == NULL || buf[0] == '\0') return;
    char* cur = buf;
    while (*cur != '\0' && outCount < maxTokens) {
        char* start = cur;
        while (*cur != '\0' && *cur != '|') cur++;
        if (*cur == '|') { *cur = '\0'; cur++; }
        Utilities::trimWhitespace(start);
        if (start[0] != '\0') Utilities::safeCopy(outTokens[outCount++], start, MAX_AUTHOR_LEN);
    }
}

int UserManager::loadFromFile(const char* filename) {
    FILE* fp = fopen(filename, "r");
    if (fp == NULL) return -1;
    char line[2048];
    int loaded = 0;
    bool first = true;
    while (fgets(line, sizeof(line), fp) != NULL) {
        Utilities::trimWhitespace(line);
        if (line[0] == '\0') continue;
        if (first) { first = false; if (strncmp(line, "userId,", 7) == 0) continue; }
        char* fields[9];
        int fc = 0;
        char* cur = line;
        fields[fc++] = cur;
        while (*cur != '\0' && fc < 9) {
            if (*cur == ',') { *cur = '\0'; fields[fc++] = cur + 1; }
            cur++;
        }
        if (fc < 6) continue;
        UserRole role = (atoi(fields[4]) == (int)ROLE_LIBRARIAN) ? ROLE_LIBRARIAN : ROLE_STUDENT;
        int budget = atoi(fields[5]);
        char err[128];
        int uid = registerUser(fields[1], fields[2], fields[3], role, budget, err, 128);
        if (uid > 0) {
            User* u = getUserById(uid);
            if (u != NULL) {
                if (fc >= 7) {
                    char gToks[MAX_FAV_GENRES][MAX_AUTHOR_LEN]; int gCnt = 0;
                    splitUserPipeTokens(fields[6], gToks, gCnt, MAX_FAV_GENRES);
                    for (int g = 0; g < gCnt; g++) addFavGenre(*u, gToks[g]);
                }
                if (fc >= 8) {
                    char aToks[MAX_FAV_AUTHORS][MAX_AUTHOR_LEN]; int aCnt = 0;
                    splitUserPipeTokens(fields[7], aToks, aCnt, MAX_FAV_AUTHORS);
                    for (int a = 0; a < aCnt; a++) addFavAuthor(*u, aToks[a]);
                }
                if (fc >= 9) {
                    char rToks[MAX_USER_HISTORY][MAX_AUTHOR_LEN]; int rCnt = 0;
                    splitUserPipeTokens(fields[8], rToks, rCnt, MAX_USER_HISTORY);
                    for (int r = 0; r < rCnt; r++) { int bid = atoi(rToks[r]); if (bid > 0) markBookRead(*u, bid); }
                }
            }
            loaded++;
        }
    }
    fclose(fp);
    return loaded;
}

void UserManager::seedDefaultUsers() {
    const char* paths[] = {
        "data/users_data.csv",
        "users_data.csv",
        "../data/users_data.csv",
        "../../data/users_data.csv"
    };
    for (int i = 0; i < 4; i++) {
        if (loadFromFile(paths[i]) > 0) return;
    }
    cout << "  [Warning] Could not load data/users_data.csv; no default users loaded.\n";
}

namespace Sorting {

static int compareRecommendationItems(const RecommendationItem& a, const RecommendationItem& b, SortCriterion criterion) {
    if (criterion == SORT_BY_SCORE_DESC) {
        if (fabs(a.totalScore - b.totalScore) > 1e-6) return (a.totalScore > b.totalScore) ? -1 : 1;
        if (fabs(a.rating - b.rating) > 1e-6) return (a.rating > b.rating) ? -1 : 1;
        if (a.popularity != b.popularity) return (a.popularity > b.popularity) ? -1 : 1;
        return (a.bookId < b.bookId) ? -1 : (a.bookId > b.bookId ? 1 : 0);
    } else if (criterion == SORT_BY_RATING_DESC) {
        if (fabs(a.rating - b.rating) > 1e-6) return (a.rating > b.rating) ? -1 : 1;
        return (a.popularity > b.popularity) ? -1 : (a.popularity < b.popularity ? 1 : 0);
    } else if (criterion == SORT_BY_POPULARITY_DESC) {
        if (a.popularity != b.popularity) return (a.popularity > b.popularity) ? -1 : 1;
        return (a.rating > b.rating) ? -1 : (a.rating < b.rating ? 1 : 0);
    } else if (criterion == SORT_BY_TIME_ASC) {
        if (a.readingTimeMinutes != b.readingTimeMinutes) return (a.readingTimeMinutes < b.readingTimeMinutes) ? -1 : 1;
        return (a.totalScore > b.totalScore) ? -1 : (a.totalScore < b.totalScore ? 1 : 0);
    }
    return Utilities::compareIgnoreCase(a.title, b.title);
}

static void mergeRange(RecommendationItem* arr, RecommendationItem* temp, int left, int mid, int right,
                       SortCriterion criterion, long long& comparisons, long long& moves) {
    int i = left, j = mid + 1, k = left;
    while (i <= mid && j <= right) {
        comparisons++;
        if (compareRecommendationItems(arr[i], arr[j], criterion) <= 0) temp[k++] = arr[i++];
        else temp[k++] = arr[j++];
        moves++;
    }
    while (i <= mid) { temp[k++] = arr[i++]; moves++; }
    while (j <= right) { temp[k++] = arr[j++]; moves++; }
    for (int p = left; p <= right; p++) { arr[p] = temp[p]; moves++; }
}

static void mergeSortRecursive(RecommendationItem* arr, RecommendationItem* temp, int left, int right,
                               SortCriterion criterion, long long& comparisons, long long& moves) {
    if (left >= right) return;
    int mid = left + (right - left) / 2;
    mergeSortRecursive(arr, temp, left, mid, criterion, comparisons, moves);
    mergeSortRecursive(arr, temp, mid + 1, right, criterion, comparisons, moves);
    mergeRange(arr, temp, left, mid, right, criterion, comparisons, moves);
}

void mergeSort(RecommendationItem* arr, int count, SortCriterion criterion, long long& comparisons, long long& moves) {
    comparisons = 0; moves = 0;
    if (arr == NULL || count <= 1) return;
    RecommendationItem* temp = new RecommendationItem[count];
    mergeSortRecursive(arr, temp, 0, count - 1, criterion, comparisons, moves);
    delete[] temp;
}

static void swapItems(RecommendationItem& a, RecommendationItem& b, long long& swaps) {
    RecommendationItem t = a; a = b; b = t; swaps++;
}

static int medianOfThree(RecommendationItem* arr, int low, int high, SortCriterion criterion,
                         long long& comparisons, long long& swaps) {
    int mid = low + (high - low) / 2;
    comparisons++; if (compareRecommendationItems(arr[mid], arr[low], criterion) < 0) swapItems(arr[low], arr[mid], swaps);
    comparisons++; if (compareRecommendationItems(arr[high], arr[low], criterion) < 0) swapItems(arr[low], arr[high], swaps);
    comparisons++; if (compareRecommendationItems(arr[high], arr[mid], criterion) < 0) swapItems(arr[mid], arr[high], swaps);
    swapItems(arr[mid], arr[high], swaps);
    return high;
}

static int partitionQuick(RecommendationItem* arr, int low, int high, SortCriterion criterion,
                          long long& comparisons, long long& swaps) {
    medianOfThree(arr, low, high, criterion, comparisons, swaps);
    RecommendationItem pivot = arr[high];
    int i = low - 1;
    for (int j = low; j < high; j++) {
        comparisons++;
        if (compareRecommendationItems(arr[j], pivot, criterion) <= 0) {
            i++;
            if (i != j) swapItems(arr[i], arr[j], swaps);
        }
    }
    if (i + 1 != high) swapItems(arr[i + 1], arr[high], swaps);
    return i + 1;
}

static void quickSortRecursive(RecommendationItem* arr, int low, int high, SortCriterion criterion,
                               long long& comparisons, long long& swaps, int depth, int& maxDepth) {
    if (depth > maxDepth) maxDepth = depth;
    while (low < high) {
        int p = partitionQuick(arr, low, high, criterion, comparisons, swaps);
        if (p - low < high - p) {
            quickSortRecursive(arr, low, p - 1, criterion, comparisons, swaps, depth + 1, maxDepth);
            low = p + 1;
        } else {
            quickSortRecursive(arr, p + 1, high, criterion, comparisons, swaps, depth + 1, maxDepth);
            high = p - 1;
        }
    }
}

void quickSort(RecommendationItem* arr, int count, SortCriterion criterion,
               long long& comparisons, long long& swaps, int& maxDepth) {
    comparisons = 0; swaps = 0; maxDepth = 0;
    if (arr == NULL || count <= 1) return;
    quickSortRecursive(arr, 0, count - 1, criterion, comparisons, swaps, 1, maxDepth);
}

} // namespace Sorting

RecommendationEngine::RecommendationEngine() {
    weights.weightGenre = 40.0;
    weights.weightAuthor = 25.0;
    weights.weightCollab = 20.0;
    weights.weightRating = 10.0;
    weights.weightPopularity = 5.0;
}

bool RecommendationEngine::matchesFavGenre(const User& u, const char* genre) const {
    for (int i = 0; i < u.favGenreCount; i++) {
        if (Utilities::equalsIgnoreCase(u.favGenres[i], genre) ||
            Utilities::containsIgnoreCase(genre, u.favGenres[i])) return true;
    }
    return false;
}

bool RecommendationEngine::matchesFavAuthor(const User& u, const char* author) const {
    for (int i = 0; i < u.favAuthorCount; i++) {
        if (Utilities::equalsIgnoreCase(u.favAuthors[i], author) ||
            Utilities::containsIgnoreCase(author, u.favAuthors[i])) return true;
    }
    return false;
}

const RecommendationWeights& RecommendationEngine::getWeights() const { return weights; }

bool RecommendationEngine::setWeights(double wG, double wA, double wC, double wR, double wP) {
    double sum = wG + wA + wC + wR + wP;
    if (wG < 0 || wA < 0 || wC < 0 || wR < 0 || wP < 0 || fabs(sum - 100.0) > 0.01) return false;
    weights.weightGenre = wG; weights.weightAuthor = wA; weights.weightCollab = wC;
    weights.weightRating = wR; weights.weightPopularity = wP;
    return true;
}

int RecommendationEngine::generateRecommendations(Catalogue& cat, const BookGraph& graph, const User& user,
                                                  bool onlyAvailable, RecommendationItem* outItems, int maxOut) const {
    if (outItems == NULL || maxOut <= 0) return 0;
    int n = cat.getCount();
    if (n == 0) return 0;

    int maxPopularity = 1;
    for (int i = 0; i < n; i++) {
        const Book* b = cat.getBookAt(i);
        if (b != NULL && b->popularity > maxPopularity) maxPopularity = b->popularity;
    }

    int* collabRaw = new int[n];
    for (int i = 0; i < n; i++) collabRaw[i] = 0;
    int maxCollab = 1;

    for (int r = 0; r < user.readCount; r++) {
        int startIdx = cat.findIndexByIdHash(user.readBookIds[r]);
        if (startIdx < 0 || startIdx >= graph.getVertexCount()) continue;
        int e = graph.getHeadEdge(startIdx);
        while (e != -1) {
            const AdjEdgeNode& edge = graph.getEdgeNode(e);
            int nbr = edge.toVertex;
            if (nbr >= 0 && nbr < n) {
                collabRaw[nbr] += edge.weight;
                if (collabRaw[nbr] > maxCollab) maxCollab = collabRaw[nbr];
            }
            e = edge.nextEdge;
        }
    }

    int count = 0;
    for (int i = 0; i < n && count < maxOut; i++) {
        const Book* b = cat.getBookAt(i);
        if (b == NULL) continue;
        if (onlyAvailable && !b->available) continue;
        if (UserManager::hasReadBook(user, b->bookId) || UserManager::hasBorrowedBook(user, b->bookId)) continue;

        double gNorm = matchesFavGenre(user, b->genre) ? 1.0 : 0.0;
        double aNorm = matchesFavAuthor(user, b->author) ? 1.0 : 0.0;
        double cNorm = (double)collabRaw[i] / (double)maxCollab;
        if (cNorm > 1.0) cNorm = 1.0;
        double rNorm = b->rating / 5.0;
        if (rNorm < 0.0) rNorm = 0.0; else if (rNorm > 1.0) rNorm = 1.0;
        double pNorm = (double)b->popularity / (double)maxPopularity;
        if (pNorm > 1.0) pNorm = 1.0;

        double total = weights.weightGenre * gNorm + weights.weightAuthor * aNorm +
                       weights.weightCollab * cNorm + weights.weightRating * rNorm +
                       weights.weightPopularity * pNorm;

        RecommendationItem& item = outItems[count++];
        item.bookIndex = i; item.bookId = b->bookId;
        item.genreScore = weights.weightGenre * gNorm;
        item.authorScore = weights.weightAuthor * aNorm;
        item.collabScore = weights.weightCollab * cNorm;
        item.ratingScore = weights.weightRating * rNorm;
        item.popularityScore = weights.weightPopularity * pNorm;
        item.totalScore = total;
        item.rating = b->rating; item.popularity = b->popularity;
        item.readingTimeMinutes = b->readingTimeMinutes;
        Utilities::safeCopy(item.title, b->title, MAX_TITLE_LEN);
        Utilities::safeCopy(item.author, b->author, MAX_AUTHOR_LEN);
        Utilities::safeCopy(item.genre, b->genre, MAX_GENRE_LEN);
        sprintf(item.explanation, "G:%.1f A:%.1f C:%.1f R:%.1f P:%.1f",
                item.genreScore, item.authorScore, item.collabScore, item.ratingScore, item.popularityScore);
    }
    delete[] collabRaw;

    long long comps = 0, moves = 0;
    Sorting::mergeSort(outItems, count, SORT_BY_SCORE_DESC, comps, moves);
    return count;
}

void RecommendationEngine::printRecommendationsReport(const RecommendationItem* items, int count, int topN, const User& user) const {
    Utilities::printSubHeader("PERSONALIZED RULE-BASED RECOMMENDATIONS");
    cout << "  User: " << user.fullName << " (@" << user.username << ")\n";
    cout << "  Formula: Score = " << fixed << setprecision(0)
         << weights.weightGenre << "*G + " << weights.weightAuthor << "*A + "
         << weights.weightCollab << "*C + " << weights.weightRating << "*R + "
         << weights.weightPopularity << "*P (Max = 100)\n\n";
    if (count == 0) { cout << "  No eligible unread recommendations found.\n"; return; }

    int limit = count < topN ? count : topN;
    cout << left << setw(5) << "Rank" << setw(7) << "ID" << setw(28) << "Title" << setw(14) << "Genre"
         << right << setw(7) << "Score" << setw(6) << "Min" << "  Score Breakdown\n";
    Utilities::printHorizontalLine(104, '-');
    for (int i = 0; i < limit; i++) {
        char tBuf[26], gBuf[12];
        Utilities::truncateForDisplay(items[i].title, tBuf, 25);
        Utilities::truncateForDisplay(items[i].genre, gBuf, 11);
        cout << left << setw(5) << (i + 1) << setw(7) << items[i].bookId << setw(28) << tBuf << setw(14) << gBuf
             << right << fixed << setprecision(1) << setw(7) << items[i].totalScore
             << setw(6) << items[i].readingTimeMinutes << "  " << items[i].explanation << "\n";
    }
}

namespace KnapsackDP {

KnapsackPlan solveReadingPlan(const RecommendationItem* candidates, int candCount, int capacityMinutes) {
    KnapsackPlan plan;
    plan.selectedCount = 0; plan.totalReadingTime = 0;
    plan.capacityMinutes = capacityMinutes;
    plan.unusedMinutes = capacityMinutes > 0 ? capacityMinutes : 0;
    plan.totalRecommendationValue = 0.0; plan.dpStatesEvaluated = 0;
    plan.executionTimeMs = 0.0; plan.valid = false;
    if (candidates == NULL || candCount <= 0 || capacityMinutes <= 0) return plan;

    int n = candCount <= MAX_KNAPSACK_ITEMS ? candCount : MAX_KNAPSACK_ITEMS;
    int cap = capacityMinutes <= MAX_KNAPSACK_CAP ? capacityMinutes : MAX_KNAPSACK_CAP;
    clock_t tStart = clock();

    int cols = cap + 1;
    double* dp = new double[(n + 1) * cols];
    for (int i = 0; i <= n; i++) for (int w = 0; w <= cap; w++) dp[i * cols + w] = 0.0;

    for (int i = 1; i <= n; i++) {
        int wt = candidates[i - 1].readingTimeMinutes;
        double val = candidates[i - 1].totalScore;
        for (int w = 0; w <= cap; w++) {
            plan.dpStatesEvaluated++;
            double excludeVal = dp[(i - 1) * cols + w];
            if (wt > 0 && wt <= w) {
                double includeVal = val + dp[(i - 1) * cols + (w - wt)];
                dp[i * cols + w] = (includeVal > excludeVal) ? includeVal : excludeVal;
            } else {
                dp[i * cols + w] = excludeVal;
            }
        }
    }

    plan.totalRecommendationValue = dp[n * cols + cap];
    int remW = cap, picked[MAX_KNAPSACK_ITEMS], pickedCount = 0;
    for (int i = n; i >= 1; i--) {
        if (fabs(dp[i * cols + remW] - dp[(i - 1) * cols + remW]) > 1e-6) {
            picked[pickedCount++] = i - 1;
            remW -= candidates[i - 1].readingTimeMinutes;
            plan.totalReadingTime += candidates[i - 1].readingTimeMinutes;
        }
    }
    for (int i = 0; i < pickedCount; i++) plan.selectedIndices[i] = picked[pickedCount - 1 - i];
    plan.selectedCount = pickedCount;
    plan.unusedMinutes = capacityMinutes - plan.totalReadingTime;
    plan.valid = true;

    clock_t tEnd = clock();
    plan.executionTimeMs = Utilities::elapsedMs(tStart, tEnd);
    delete[] dp;
    return plan;
}

void printKnapsackPlan(const KnapsackPlan& plan, const RecommendationItem* candidates) {
    Utilities::printSubHeader("OPTIMIZED READING PLAN (0/1 KNAPSACK DP)");
    cout << "  Available Time Budget : " << plan.capacityMinutes << " minutes\n";
    if (!plan.valid || plan.selectedCount == 0) {
        cout << "  No books could be scheduled within the given reading time budget.\n";
        return;
    }
    cout << "  Books Selected        : " << plan.selectedCount << "\n"
         << "  Total Reading Time    : " << plan.totalReadingTime << " minutes\n"
         << "  Unused Reading Time   : " << plan.unusedMinutes << " minutes\n"
         << "  Total Rec. Value      : " << fixed << setprecision(2) << plan.totalRecommendationValue << "\n"
         << "  DP States Evaluated   : " << plan.dpStatesEvaluated << "\n"
         << "  DP Execution Time     : " << fixed << setprecision(3) << plan.executionTimeMs << " ms\n\n";
    cout << left << setw(7) << "ID" << setw(32) << "Title" << setw(16) << "Genre"
         << right << setw(8) << "Time" << setw(9) << "Score\n";
    Utilities::printHorizontalLine(76, '-');
    for (int i = 0; i < plan.selectedCount; i++) {
        const RecommendationItem& item = candidates[plan.selectedIndices[i]];
        char tBuf[30];
        Utilities::truncateForDisplay(item.title, tBuf, 29);
        cout << left << setw(7) << item.bookId << setw(32) << tBuf << setw(16) << item.genre
             << right << setw(8) << item.readingTimeMinutes << fixed << setprecision(1) << setw(9) << item.totalScore << "\n";
    }
}

} // namespace KnapsackDP

namespace RecommendationTests {

TestStats runAllTests() {
    TestStats stats = {0, 0, 0};
    Utilities::printSubHeader("MEMBER 4: SORTING, RECOMMENDATION & KNAPSACK UNIT TESTS");

    long long comps = 0, moves = 0, swaps = 0;
    int maxDepth = 0;
    RecommendationItem emptyArr[1];
    Sorting::mergeSort(emptyArr, 0, SORT_BY_SCORE_DESC, comps, moves);
    Sorting::quickSort(emptyArr, 0, SORT_BY_SCORE_DESC, comps, swaps, maxDepth);
    Utilities::reportTestResult(stats, "MergeSort and QuickSort handle empty arrays safely", true);

    RecommendationItem items[4];
    memset(items, 0, sizeof(items));
    items[0].bookId = 10; items[0].totalScore = 75.0; items[0].rating = 4.2; items[0].readingTimeMinutes = 120;
    items[1].bookId = 20; items[1].totalScore = 90.0; items[1].rating = 4.8; items[1].readingTimeMinutes = 200;
    items[2].bookId = 30; items[2].totalScore = 75.0; items[2].rating = 4.9; items[2].readingTimeMinutes = 90;
    items[3].bookId = 40; items[3].totalScore = 60.0; items[3].rating = 4.5; items[3].readingTimeMinutes = 60;

    Sorting::mergeSort(items, 4, SORT_BY_SCORE_DESC, comps, moves);
    Utilities::reportTestResult(stats, "MergeSort ranks highest score first and breaks ties by rating",
                                items[0].bookId == 20 && items[1].bookId == 30 && items[2].bookId == 10);

    Sorting::quickSort(items, 4, SORT_BY_TIME_ASC, comps, swaps, maxDepth);
    Utilities::reportTestResult(stats, "QuickSort sorts ascending by reading time", items[0].bookId == 40 && items[3].bookId == 20);

    Utilities::reportTestResult(stats, "Knapsack handles zero capacity", KnapsackDP::solveReadingPlan(items, 4, 0).selectedCount == 0);
    Utilities::reportTestResult(stats, "Knapsack handles zero candidates", KnapsackDP::solveReadingPlan(items, 0, 300).selectedCount == 0);
    Utilities::reportTestResult(stats, "Knapsack selects 0 books when capacity < minimum reading time",
                                KnapsackDP::solveReadingPlan(items, 4, 30).selectedCount == 0);

    RecommendationItem dpItems[3];
    memset(dpItems, 0, sizeof(dpItems));
    dpItems[0].bookId = 1; dpItems[0].readingTimeMinutes = 60; dpItems[0].totalScore = 60.0;
    dpItems[1].bookId = 2; dpItems[1].readingTimeMinutes = 50; dpItems[1].totalScore = 45.0;
    dpItems[2].bookId = 3; dpItems[2].readingTimeMinutes = 50; dpItems[2].totalScore = 45.0;
    KnapsackPlan opt = KnapsackDP::solveReadingPlan(dpItems, 3, 100);
    Utilities::reportTestResult(stats, "Knapsack DP chooses optimal pair (value 90 > greedy 60)",
                                opt.selectedCount == 2 && fabs(opt.totalRecommendationValue - 90.0) < 1e-6 && opt.unusedMinutes == 0);

    Catalogue* cat = new Catalogue(20, 53);
    cat->seedDefaultCatalogue();
    BorrowHistory* hist = new BorrowHistory(1000);
    hist->seedDefaultHistory();
    BookGraph* graph = new BookGraph(200, 2000);
    graph->buildFromBorrowHistory(*cat, *hist, 2);
    UserManager* um = new UserManager(20);
    um->seedDefaultUsers();
    User* stu = um->getUserById(1);
    RecommendationEngine rec;
    RecommendationItem* recOut = new RecommendationItem[100];
    int recCount = rec.generateRecommendations(*cat, *graph, *stu, true, recOut, 100);
    bool containsRead = false;
    for (int i = 0; i < recCount; i++) {
        if (UserManager::hasReadBook(*stu, recOut[i].bookId)) { containsRead = true; break; }
    }
    Utilities::reportTestResult(stats, "RecommendationEngine excludes already-read books", recCount > 0 && !containsRead);

    delete[] recOut; delete um; delete graph; delete hist; delete cat;
    cout << "  Member 4 Tests: " << stats.passedTests << "/" << stats.totalTests << " passed.\n";
    return stats;
}

} // namespace RecommendationTests
