#include "../Headers/ExtendedModules.h"
#include "../Headers/Utilities.h"
#include <iostream>
#include <cstdlib>
#include <cstring>
#include <iomanip>
#include <cstdio>
#include <cctype>

using namespace std;

namespace PersistenceManager {

bool saveUsersToFile(const char* filename, UserManager& um) {
    FILE* fp = fopen(filename, "w");
    if (fp == NULL) return false;
    fprintf(fp, "userId,username,password,fullName,role,budgetMins,favGenres,favAuthors,readIds\n");
    int maxScan = um.getCount() + 50;
    for (int id = 1; id <= maxScan; id++) {
        const User* u = um.getUserByIdConst(id);
        if (u == NULL) continue;
        char gBuf[512] = "", aBuf[512] = "", rBuf[1024] = "";
        for (int g = 0; g < u->favGenreCount; g++) {
            if (g > 0) Utilities::safeConcat(gBuf, "|", 512);
            Utilities::safeConcat(gBuf, u->favGenres[g], 512);
        }
        for (int a = 0; a < u->favAuthorCount; a++) {
            if (a > 0) Utilities::safeConcat(aBuf, "|", 512);
            Utilities::safeConcat(aBuf, u->favAuthors[a], 512);
        }
        for (int r = 0; r < u->readCount; r++) {
            char num[16];
            sprintf(num, "%s%d", (r > 0 ? "|" : ""), u->readBookIds[r]);
            Utilities::safeConcat(rBuf, num, 1024);
        }
        fprintf(fp, "%d,%s,%s,%s,%d,%d,%s,%s,%s\n",
                u->userId, u->username, u->password, u->fullName,
                (int)u->role, u->availableReadingMinutes, gBuf, aBuf, rBuf);
    }
    fclose(fp);
    return true;
}

bool saveConfigToFile(const char* filename, const RecommendationWeights& w, int graphThreshold) {
    FILE* fp = fopen(filename, "w");
    if (fp == NULL) return false;
    fprintf(fp, "weightGenre=%.2f\nweightAuthor=%.2f\nweightCollab=%.2f\nweightRating=%.2f\nweightPopularity=%.2f\ngraphThreshold=%d\n",
            w.weightGenre, w.weightAuthor, w.weightCollab, w.weightRating, w.weightPopularity, graphThreshold);
    fclose(fp);
    return true;
}

bool loadConfigFromFile(const char* filename, RecommendationEngine& rec, int& graphThreshold) {
    FILE* fp = fopen(filename, "r");
    if (fp == NULL) return false;
    double wG = 40.0, wA = 25.0, wC = 20.0, wR = 10.0, wP = 5.0;
    int thresh = 2;
    char line[128];
    while (fgets(line, sizeof(line), fp) != NULL) {
        Utilities::trimWhitespace(line);
        if (strncmp(line, "weightGenre=", 12) == 0) wG = atof(line + 12);
        else if (strncmp(line, "weightAuthor=", 13) == 0) wA = atof(line + 13);
        else if (strncmp(line, "weightCollab=", 13) == 0) wC = atof(line + 13);
        else if (strncmp(line, "weightRating=", 13) == 0) wR = atof(line + 13);
        else if (strncmp(line, "weightPopularity=", 17) == 0) wP = atof(line + 17);
        else if (strncmp(line, "graphThreshold=", 15) == 0) thresh = atoi(line + 15);
    }
    fclose(fp);
    rec.setWeights(wG, wA, wC, wR, wP);
    if (thresh >= 1 && thresh <= 20) graphThreshold = thresh;
    return true;
}

} // namespace PersistenceManager

namespace UserPersistenceLoader {

int loadUsersFromFile(const char* filename, UserManager& um) {
    return um.loadFromFile(filename);
}

} // namespace UserPersistenceLoader

ReviewManager::ReviewManager(int cap) {
    capacity = cap > 0 ? cap : 2000;
    reviews = new BookReview[capacity];
    count = 0;
    nextReviewId = 1;
}
ReviewManager::~ReviewManager() { delete[] reviews; }
int ReviewManager::getCount() const { return count; }

bool ReviewManager::addReview(int bookId, int userId, const char* reviewerName, int rating,
                              const char* comment, const char* date) {
    if (count >= capacity || bookId <= 0 || userId <= 0 || rating < 1 || rating > 5) return false;
    BookReview& r = reviews[count++];
    r.reviewId = nextReviewId++; r.bookId = bookId; r.userId = userId; r.rating = rating;
    Utilities::safeCopy(r.reviewerName, reviewerName, MAX_USERNAME_LEN);
    Utilities::safeCopy(r.date, date, MAX_DATE_LEN);
    Utilities::safeCopy(r.comment, comment, 192);
    Utilities::stripCommasAndNewlines(r.comment);
    return true;
}

int ReviewManager::displayReviewsForBook(int bookId) const {
    Utilities::printSubHeader("BOOK REVIEWS & RATINGS");
    int shown = 0;
    double sum = 0.0;
    for (int i = 0; i < count; i++) {
        if (reviews[i].bookId != bookId) continue;
        shown++; sum += reviews[i].rating;
        cout << "  [" << reviews[i].date << "] @" << reviews[i].reviewerName
             << " (" << reviews[i].rating << "/5): " << reviews[i].comment << "\n";
    }
    if (shown == 0) cout << "  No user reviews recorded for Book ID " << bookId << " yet.\n";
    else cout << "\n  Total Reviews: " << shown << " | Average User Rating: " << fixed << setprecision(2) << (sum / shown) << "/5.00\n";
    return shown;
}

bool ReviewManager::saveToFile(const char* filename) const {
    FILE* fp = fopen(filename, "w");
    if (fp == NULL) return false;
    fprintf(fp, "reviewId,bookId,userId,rating,reviewerName,date,comment\n");
    for (int i = 0; i < count; i++) {
        fprintf(fp, "%d,%d,%d,%d,%s,%s,%s\n", reviews[i].reviewId, reviews[i].bookId, reviews[i].userId,
                reviews[i].rating, reviews[i].reviewerName, reviews[i].date, reviews[i].comment);
    }
    fclose(fp);
    return true;
}

int ReviewManager::loadFromFile(const char* filename) {
    FILE* fp = fopen(filename, "r");
    if (fp == NULL) return -1;
    char line[512];
    int loaded = 0;
    bool first = true;
    while (fgets(line, sizeof(line), fp) != NULL) {
        Utilities::trimWhitespace(line);
        if (line[0] == '\0') continue;
        if (first) { first = false; if (strncmp(line, "reviewId,", 9) == 0) continue; }
        char* fields[7];
        int fc = 0;
        char* cur = line;
        fields[fc++] = cur;
        while (*cur != '\0' && fc < 7) {
            if (*cur == ',') { *cur = '\0'; fields[fc++] = cur + 1; }
            cur++;
        }
        if (fc == 7) {
            if (addReview(atoi(fields[1]), atoi(fields[2]), fields[4], atoi(fields[3]), fields[6], fields[5])) {
                loaded++;
            }
        }
    }
    fclose(fp);
    return loaded;
}

void ReviewManager::seedDefaultReviews() {
    const char* paths[] = {
        "data/reviews_data.csv",
        "reviews_data.csv",
        "../data/reviews_data.csv",
        "../../data/reviews_data.csv"
    };
    for (int i = 0; i < 4; i++) {
        if (loadFromFile(paths[i]) > 0) return;
    }
    cout << "  [Warning] Could not load data/reviews_data.csv; reviews start empty.\n";
}

int ReadingListManager::findOrCreateUserList(int userId) {
    for (int i = 0; i < listCount; i++) if (lists[i].userId == userId) return i;
    if (listCount >= capacity) return -1;
    int idx = listCount++;
    lists[idx].userId = userId; lists[idx].count = 0;
    return idx;
}

ReadingListManager::ReadingListManager(int cap) {
    capacity = cap > 0 ? cap : MAX_USERS;
    lists = new BookmarkList[capacity];
    listCount = 0;
}
ReadingListManager::~ReadingListManager() { delete[] lists; }

bool ReadingListManager::addBookmark(int userId, int bookId) {
    if (userId <= 0 || bookId <= 0) return false;
    int idx = findOrCreateUserList(userId);
    if (idx == -1) return false;
    for (int i = 0; i < lists[idx].count; i++) if (lists[idx].bookIds[i] == bookId) return true;
    if (lists[idx].count >= 32) return false;
    lists[idx].bookIds[lists[idx].count++] = bookId;
    return true;
}

bool ReadingListManager::removeBookmark(int userId, int bookId) {
    for (int i = 0; i < listCount; i++) {
        if (lists[i].userId == userId) {
            for (int k = 0; k < lists[i].count; k++) {
                if (lists[i].bookIds[k] == bookId) {
                    for (int m = k; m < lists[i].count - 1; m++) lists[i].bookIds[m] = lists[i].bookIds[m + 1];
                    lists[i].count--;
                    return true;
                }
            }
            return false;
        }
    }
    return false;
}

void ReadingListManager::displayBookmarks(int userId, Catalogue& cat) const {
    Utilities::printSubHeader("MY SAVED READING LIST (BOOKMARKS)");
    int foundIdx = -1;
    for (int i = 0; i < listCount; i++) if (lists[i].userId == userId) { foundIdx = i; break; }
    if (foundIdx == -1 || lists[foundIdx].count == 0) {
        cout << "  Your reading list is currently empty.\n";
        return;
    }
    BookModel::printBookRowHeader();
    int totalMinutes = 0;
    for (int k = 0; k < lists[foundIdx].count; k++) {
        int bIdx = cat.findIndexByIdHash(lists[foundIdx].bookIds[k]);
        if (bIdx != -1) {
            const Book* b = cat.getBookAt(bIdx);
            if (b != NULL) { BookModel::printBookRow(*b); totalMinutes += b->readingTimeMinutes; }
        }
    }
    cout << "\n  Total Bookmarked Books: " << lists[foundIdx].count << " | Total Reading Time: " << totalMinutes << " minutes\n";
}

namespace LoanPolicyManager {

static bool isLeapYear(int y) { return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0); }

static int daysInMonth(int m, int y) {
    static const int dim[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (m < 1 || m > 12) return 30;
    if (m == 2 && isLeapYear(y)) return 29;
    return dim[m - 1];
}

int parseDateToSerialDays(const char* dateStr) {
    if (!Utilities::validateDateString(dateStr)) return -1;
    int y = (dateStr[0] - '0') * 1000 + (dateStr[1] - '0') * 100 + (dateStr[2] - '0') * 10 + (dateStr[3] - '0');
    int m = (dateStr[5] - '0') * 10 + (dateStr[6] - '0');
    int d = (dateStr[8] - '0') * 10 + (dateStr[9] - '0');
    int total = 0;
    for (int yr = 1970; yr < y; yr++) total += isLeapYear(yr) ? 366 : 365;
    for (int mo = 1; mo < m; mo++) total += daysInMonth(mo, y);
    return total + (d - 1);
}

int daysBetweenDates(const char* startDate, const char* endDate) {
    int s = parseDateToSerialDays(startDate), e = parseDateToSerialDays(endDate);
    if (s < 0 || e < 0) return 0;
    return e - s;
}

double calculateLateFee(int daysBorrowed, int allowedDays, double feePerDay) {
    if (daysBorrowed <= allowedDays) return 0.0;
    return (double)(daysBorrowed - allowedDays) * feePerDay;
}

void generateOverdueReport(const BorrowHistory& history, Catalogue& cat, const char* referenceDate, int loanPeriodDays) {
    Utilities::printSubHeader("ACTIVE LOANS & OVERDUE REPORT");
    if (!Utilities::validateDateString(referenceDate)) {
        cout << "  Invalid reference date format (expected YYYY-MM-DD).\n";
        return;
    }
    int total = history.getCount(), activeLoans = 0, overdueCount = 0;
    double totalFines = 0.0;
    cout << left << setw(7) << "RecID" << setw(8) << "UserID" << setw(8) << "BookID"
         << setw(26) << "Title" << setw(12) << "Borrowed" << right << setw(7) << "Days" << setw(10) << "Status\n";
    Utilities::printHorizontalLine(82, '-');
    for (int i = 0; i < total; i++) {
        const BorrowRecord* r = history.getRecordAt(i);
        if (r == NULL || r->returned) continue;
        activeLoans++;
        int days = daysBetweenDates(r->borrowDate, referenceDate);
        if (days < 0) days = 0;
        double fine = calculateLateFee(days, loanPeriodDays, 2.5);
        if (days > loanPeriodDays) { overdueCount++; totalFines += fine; }
        int bIdx = cat.findIndexByIdHash(r->bookId);
        char tBuf[24];
        if (bIdx != -1 && cat.getBookAt(bIdx) != NULL) Utilities::truncateForDisplay(cat.getBookAt(bIdx)->title, tBuf, 23);
        else Utilities::safeCopy(tBuf, "[Unknown]", 24);
        cout << left << setw(7) << r->recordId << setw(8) << r->userId << setw(8) << r->bookId
             << setw(26) << tBuf << setw(12) << r->borrowDate << right << setw(7) << days
             << setw(10) << (days > loanPeriodDays ? "OVERDUE" : "On Time") << "\n";
    }
    cout << "\n  Active Loans: " << activeLoans << " | Overdue: " << overdueCount
         << " | Accrued Late Fees: " << fixed << setprecision(2) << totalFines << "\n";
}

} // namespace LoanPolicyManager

int ReservationWaitlist::findBucket(int bookId) const {
    for (int i = 0; i < bucketCount; i++) if (buckets[i].bookId == bookId) return i;
    return -1;
}

int ReservationWaitlist::findOrCreateBucket(int bookId) {
    int idx = findBucket(bookId);
    if (idx != -1) return idx;
    if (bucketCount >= capacity) return -1;
    idx = bucketCount++;
    buckets[idx].bookId = bookId; buckets[idx].frontIdx = 0; buckets[idx].rearIdx = 0; buckets[idx].count = 0;
    return idx;
}

ReservationWaitlist::ReservationWaitlist(int cap) {
    capacity = cap > 0 ? cap : 500;
    buckets = new WaitlistBucket[capacity];
    bucketCount = 0;
}
ReservationWaitlist::~ReservationWaitlist() { delete[] buckets; }

bool ReservationWaitlist::enqueueReservation(int bookId, int userId) {
    if (bookId <= 0 || userId <= 0) return false;
    int idx = findOrCreateBucket(bookId);
    if (idx == -1) return false;
    WaitlistBucket& b = buckets[idx];
    if (b.count >= 32) return false;
    for (int k = 0; k < b.count; k++) if (b.userQueue[(b.frontIdx + k) % 32] == userId) return false;
    b.userQueue[b.rearIdx] = userId;
    b.rearIdx = (b.rearIdx + 1) % 32;
    b.count++;
    return true;
}

int ReservationWaitlist::dequeueNextUser(int bookId) {
    int idx = findBucket(bookId);
    if (idx == -1 || buckets[idx].count == 0) return -1;
    WaitlistBucket& b = buckets[idx];
    int uid = b.userQueue[b.frontIdx];
    b.frontIdx = (b.frontIdx + 1) % 32;
    b.count--;
    return uid;
}

int ReservationWaitlist::getWaitlistLength(int bookId) const {
    int idx = findBucket(bookId);
    return (idx == -1) ? 0 : buckets[idx].count;
}

void ReservationWaitlist::displayBookWaitlist(int bookId, const UserManager& um) const {
    int idx = findBucket(bookId);
    if (idx == -1 || buckets[idx].count == 0) {
        cout << "  No reservations in waitlist for Book ID " << bookId << ".\n";
        return;
    }
    const WaitlistBucket& b = buckets[idx];
    cout << "  Reservation Waitlist for Book ID " << bookId << " (" << b.count << " waiting):\n";
    for (int k = 0; k < b.count; k++) {
        int uid = b.userQueue[(b.frontIdx + k) % 32];
        const User* u = um.getUserByIdConst(uid);
        cout << "    #" << (k + 1) << " User ID " << uid << " (" << (u != NULL ? u->fullName : "Unknown") << ")\n";
    }
}

TrieWordIndexer::TrieWordIndexer() : wordTrie(MAX_TRIE_NODES) {}

void TrieWordIndexer::indexCatalogueWords(const Catalogue& cat) {
    wordTrie.clear();
    int n = cat.getCount();
    for (int i = 0; i < n; i++) {
        const Book* b = cat.getBookAt(i);
        if (b == NULL) continue;
        indexWordsFromText(b->title, b->bookId);
        indexWordsFromText(b->genre, b->bookId);
    }
}

void TrieWordIndexer::indexWordsFromText(const char* text, int bookId) {
    if (text == NULL || bookId <= 0) return;
    char buf[MAX_TITLE_LEN];
    Utilities::safeCopy(buf, text, MAX_TITLE_LEN);
    char* cur = buf;
    while (*cur != '\0') {
        while (*cur != '\0' && !isalnum((unsigned char)*cur)) cur++;
        if (*cur == '\0') break;
        char* wordStart = cur;
        while (*cur != '\0' && isalnum((unsigned char)*cur)) cur++;
        if (*cur != '\0') { *cur = '\0'; cur++; }
        if ((int)strlen(wordStart) >= 2) wordTrie.insertTitle(wordStart, bookId);
    }
}

int TrieWordIndexer::searchWordPrefix(Catalogue& cat, const char* wordPrefix, int* outBookIndices, int maxOut) const {
    if (wordPrefix == NULL || outBookIndices == NULL || maxOut <= 0) return 0;
    int rawIds[MAX_SEARCH_RESULTS];
    int limit = maxOut < MAX_SEARCH_RESULTS ? maxOut : MAX_SEARCH_RESULTS;
    long long chars = 0;
    int cnt = wordTrie.autocompletePrefix(wordPrefix, rawIds, limit, &chars);
    int valid = 0;
    for (int i = 0; i < cnt && valid < maxOut; i++) {
        int bIdx = cat.findIndexByIdHash(rawIds[i]);
        if (bIdx == -1) continue;
        bool dup = false;
        for (int k = 0; k < valid; k++) if (outBookIndices[k] == bIdx) { dup = true; break; }
        if (!dup) outBookIndices[valid++] = bIdx;
    }
    return valid;
}

int TrieWordIndexer::getNodeCount() const { return wordTrie.getNodeCount(); }

namespace ContentSimilarityEngine {

static int extractTokens(const char* text, char tokens[][32], int maxTokens) {
    if (text == NULL) return 0;
    char copy[MAX_DESC_LEN + MAX_TITLE_LEN];
    Utilities::safeCopy(copy, text, sizeof(copy));
    int count = 0;
    char* cur = copy;
    while (*cur != '\0' && count < maxTokens) {
        while (*cur != '\0' && !isalnum((unsigned char)*cur)) cur++;
        if (*cur == '\0') break;
        char* start = cur;
        while (*cur != '\0' && isalnum((unsigned char)*cur)) cur++;
        if (*cur != '\0') { *cur = '\0'; cur++; }
        if ((int)strlen(start) >= 3) {
            char low[32];
            Utilities::toLowerStr(start, low, 32);
            bool dup = false;
            for (int k = 0; k < count; k++) if (strcmp(tokens[k], low) == 0) { dup = true; break; }
            if (!dup) Utilities::safeCopy(tokens[count++], low, 32);
        }
    }
    return count;
}

double computeBookContentSimilarity(const Book& a, const Book& b) {
    char corpusA[MAX_TITLE_LEN + MAX_GENRE_LEN + MAX_DESC_LEN + 16] = "";
    char corpusB[MAX_TITLE_LEN + MAX_GENRE_LEN + MAX_DESC_LEN + 16] = "";
    Utilities::safeConcat(corpusA, a.title, sizeof(corpusA));
    Utilities::safeConcat(corpusA, " ", sizeof(corpusA));
    Utilities::safeConcat(corpusA, a.genre, sizeof(corpusA));
    Utilities::safeConcat(corpusA, " ", sizeof(corpusA));
    Utilities::safeConcat(corpusA, a.description, sizeof(corpusA));

    Utilities::safeConcat(corpusB, b.title, sizeof(corpusB));
    Utilities::safeConcat(corpusB, " ", sizeof(corpusB));
    Utilities::safeConcat(corpusB, b.genre, sizeof(corpusB));
    Utilities::safeConcat(corpusB, " ", sizeof(corpusB));
    Utilities::safeConcat(corpusB, b.description, sizeof(corpusB));

    char tokA[48][32], tokB[48][32];
    int nA = extractTokens(corpusA, tokA, 48), nB = extractTokens(corpusB, tokB, 48);
    if (nA == 0 || nB == 0) return 0.0;

    int intersect = 0;
    for (int i = 0; i < nA; i++) for (int j = 0; j < nB; j++) if (strcmp(tokA[i], tokB[j]) == 0) { intersect++; break; }
    int unionSize = nA + nB - intersect;
    if (unionSize <= 0) return 0.0;
    double jaccard = (double)intersect / (double)unionSize;
    if (Utilities::equalsIgnoreCase(a.genre, b.genre)) jaccard += 0.15;
    if (Utilities::equalsIgnoreCase(a.author, b.author)) jaccard += 0.15;
    if (jaccard > 1.0) jaccard = 1.0;
    return jaccard;
}

int findSimilarColdStartBooks(const Catalogue& cat, int targetIdx, int* outIndices, double* outScores, int maxOut) {
    const Book* target = cat.getBookAt(targetIdx);
    if (target == NULL || outIndices == NULL || outScores == NULL || maxOut <= 0) return 0;
    int n = cat.getCount();
    int* cIdx = new int[n];
    double* cSim = new double[n];
    int cnt = 0;
    for (int i = 0; i < n; i++) {
        if (i == targetIdx) continue;
        const Book* other = cat.getBookAt(i);
        if (other == NULL) continue;
        double sim = computeBookContentSimilarity(*target, *other);
        if (sim > 0.05) { cIdx[cnt] = i; cSim[cnt] = sim; cnt++; }
    }
    for (int i = 0; i < cnt - 1; i++) {
        int best = i;
        for (int j = i + 1; j < cnt; j++) if (cSim[j] > cSim[best]) best = j;
        if (best != i) {
            int ti = cIdx[i]; cIdx[i] = cIdx[best]; cIdx[best] = ti;
            double ts = cSim[i]; cSim[i] = cSim[best]; cSim[best] = ts;
        }
    }
    int out = cnt < maxOut ? cnt : maxOut;
    for (int i = 0; i < out; i++) { outIndices[i] = cIdx[i]; outScores[i] = cSim[i]; }
    delete[] cSim; delete[] cIdx;
    return out;
}

} // namespace ContentSimilarityEngine

namespace CollaborativeUserMatcher {

double computeUserSimilarity(const User& a, const User& b) {
    int sharedBooks = 0;
    for (int i = 0; i < a.readCount; i++) if (UserManager::hasReadBook(b, a.readBookIds[i])) sharedBooks++;
    int unionBooks = a.readCount + b.readCount - sharedBooks;
    double bookSim = unionBooks > 0 ? ((double)sharedBooks / (double)unionBooks) : 0.0;

    int sharedGenres = 0;
    for (int i = 0; i < a.favGenreCount; i++) {
        for (int j = 0; j < b.favGenreCount; j++) {
            if (Utilities::equalsIgnoreCase(a.favGenres[i], b.favGenres[j])) { sharedGenres++; break; }
        }
    }
    int unionGenres = a.favGenreCount + b.favGenreCount - sharedGenres;
    double genreSim = unionGenres > 0 ? ((double)sharedGenres / (double)unionGenres) : 0.0;
    return 0.65 * bookSim + 0.35 * genreSim;
}

void displaySimilarReaders(const User& target, const UserManager& um, int topN) {
    Utilities::printSubHeader("SIMILAR READERS (COLLABORATIVE READING BUDDIES)");
    int total = um.getCount(), ids[MAX_USERS], cnt = 0;
    double sims[MAX_USERS];
    for (int id = 1; id <= total + 20; id++) {
        if (id == target.userId) continue;
        const User* other = um.getUserByIdConst(id);
        if (other == NULL || other->role != ROLE_STUDENT) continue;
        double s = computeUserSimilarity(target, *other);
        if (s > 0.0) { ids[cnt] = id; sims[cnt] = s; cnt++; }
    }
    if (cnt == 0) { cout << "  No similar readers found yet.\n"; return; }
    for (int i = 0; i < cnt - 1; i++) {
        int best = i;
        for (int j = i + 1; j < cnt; j++) if (sims[j] > sims[best]) best = j;
        if (best != i) {
            int ti = ids[i]; ids[i] = ids[best]; ids[best] = ti;
            double ts = sims[i]; sims[i] = sims[best]; sims[best] = ts;
        }
    }
    int show = cnt < topN ? cnt : topN;
    for (int i = 0; i < show; i++) {
        const User* u = um.getUserByIdConst(ids[i]);
        if (u != NULL) {
            cout << "  #" << (i + 1) << " " << u->fullName << " (@" << u->username << ")"
                 << " | Similarity: " << fixed << setprecision(1) << (sims[i] * 100.0) << "%\n";
        }
    }
}

} // namespace CollaborativeUserMatcher

namespace GenreTaxonomy {

struct CategoryGroup {
    const char* parentCategory;
    const char* subGenres[8];
    int subCount;
};

static const CategoryGroup TAXONOMY[4] = {
    {"Computer Science & Engineering", {"Algorithms", "Systems", "Software Engineering", "AI", "Databases", "Networking", "Computer Science"}, 7},
    {"Mathematics & Sciences", {"Mathematics", "Science"}, 2},
    {"Humanities & Social Sciences", {"Literature", "History", "Psychology"}, 3},
    {"Creative & Speculative", {"Science Fiction", "Design"}, 2}
};

const char* getParentCategory(const char* genre) {
    if (genre == NULL) return "General";
    for (int c = 0; c < 4; c++) {
        for (int s = 0; s < TAXONOMY[c].subCount; s++) {
            if (Utilities::equalsIgnoreCase(TAXONOMY[c].subGenres[s], genre)) return TAXONOMY[c].parentCategory;
        }
    }
    return "General";
}

void displayCategoryBreakdown(const Catalogue& cat) {
    Utilities::printSubHeader("HIERARCHICAL CATEGORY TAXONOMY REPORT");
    int counts[5] = {0, 0, 0, 0, 0}, avail[5] = {0, 0, 0, 0, 0};
    double rateSum[5] = {0.0, 0.0, 0.0, 0.0, 0.0};
    int n = cat.getCount();
    for (int i = 0; i < n; i++) {
        const Book* b = cat.getBookAt(i);
        if (b == NULL) continue;
        int matchedCat = 4;
        for (int c = 0; c < 4; c++) {
            for (int s = 0; s < TAXONOMY[c].subCount; s++) {
                if (Utilities::equalsIgnoreCase(TAXONOMY[c].subGenres[s], b->genre)) { matchedCat = c; break; }
            }
            if (matchedCat != 4) break;
        }
        counts[matchedCat]++;
        if (b->available) avail[matchedCat]++;
        rateSum[matchedCat] += b->rating;
    }
    cout << left << setw(34) << "Parent Category" << right << setw(8) << "Books" << setw(10) << "Avail" << setw(12) << "AvgRating\n";
    Utilities::printHorizontalLine(66, '-');
    for (int c = 0; c < 5; c++) {
        const char* name = (c < 4) ? TAXONOMY[c].parentCategory : "General / Other";
        double avgR = counts[c] > 0 ? (rateSum[c] / (double)counts[c]) : 0.0;
        cout << left << setw(34) << name << right << setw(8) << counts[c] << setw(10) << avail[c]
             << fixed << setprecision(2) << setw(12) << avgR << "\n";
    }
}

} // namespace GenreTaxonomy

int LoanRenewalTracker::findEntry(int userId, int bookId) const {
    for (int i = 0; i < entryCount; i++) if (userIds[i] == userId && bookIds[i] == bookId) return i;
    return -1;
}

LoanRenewalTracker::LoanRenewalTracker() { entryCount = 0; }

bool LoanRenewalTracker::renewLoan(int userId, int bookId, const ReservationWaitlist& wl, char* msg, int msgMax) {
    if (wl.getWaitlistLength(bookId) > 0) {
        Utilities::safeCopy(msg, "Cannot renew: another student is waiting in the reservation queue.", msgMax);
        return false;
    }
    int idx = findEntry(userId, bookId);
    if (idx == -1) {
        if (entryCount >= MAX_BORROW_RECORDS) { Utilities::safeCopy(msg, "Renewal tracker capacity reached.", msgMax); return false; }
        userIds[entryCount] = userId; bookIds[entryCount] = bookId; renewalCounts[entryCount] = 1; entryCount++;
        Utilities::safeCopy(msg, "Loan renewed (Renewal 1 of 2).", msgMax);
        return true;
    }
    if (renewalCounts[idx] >= 2) { Utilities::safeCopy(msg, "Maximum renewal limit (2) reached for this book.", msgMax); return false; }
    renewalCounts[idx]++;
    sprintf(msg, "Loan renewed (Renewal %d of 2).", renewalCounts[idx]);
    return true;
}

void LoanRenewalTracker::resetOnReturn(int userId, int bookId) {
    int idx = findEntry(userId, bookId);
    if (idx != -1) renewalCounts[idx] = 0;
}

namespace ReadingVelocityAnalyzer {

void analyzeUserReadingProfile(const User& user, Catalogue& cat, const BorrowHistory& hist) {
    Utilities::printSubHeader("PERSONALIZED READING VELOCITY & PROFILE");
    int shortBooks = 0, medBooks = 0, longBooks = 0, ratedCount = 0;
    long long totalMins = 0;
    double ratingSum = 0.0;
    for (int i = 0; i < user.readCount; i++) {
        int bIdx = cat.findIndexByIdHash(user.readBookIds[i]);
        if (bIdx == -1) continue;
        const Book* b = cat.getBookAt(bIdx);
        if (b == NULL) continue;
        totalMins += b->readingTimeMinutes;
        if (b->readingTimeMinutes < 250) shortBooks++;
        else if (b->readingTimeMinutes <= 500) medBooks++;
        else longBooks++;
        ratingSum += b->rating; ratedCount++;
    }
    int userBorrows = 0, userReturns = 0;
    for (int i = 0; i < hist.getCount(); i++) {
        const BorrowRecord* r = hist.getRecordAt(i);
        if (r != NULL && r->userId == user.userId) { userBorrows++; if (r->returned) userReturns++; }
    }
    double avgMins = ratedCount > 0 ? ((double)totalMins / (double)ratedCount) : 0.0;
    double avgRating = ratedCount > 0 ? (ratingSum / (double)ratedCount) : 0.0;
    cout << "  Reader                : " << user.fullName << " (@" << user.username << ")\n"
         << "  Books Completed       : " << user.readCount << "\n"
         << "  Total Reading Volume  : " << totalMins << " minutes (" << fixed << setprecision(1) << ((double)totalMins / 60.0) << " hours)\n"
         << "  Avg Book Length       : " << fixed << setprecision(1) << avgMins << " minutes\n"
         << "  Avg Quality Read      : " << fixed << setprecision(2) << avgRating << " / 5.00\n"
         << "  Length Breakdown      : Short(<250m)=" << shortBooks << ", Medium(250-500m)=" << medBooks << ", Deep(>500m)=" << longBooks << "\n"
         << "  Borrow/Return Ratio   : " << userReturns << " returned / " << userBorrows << " total\n";
}

} // namespace ReadingVelocityAnalyzer
