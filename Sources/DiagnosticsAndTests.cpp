#include "../Headers/DiagnosticsAndTests.h"
#include "../Headers/ExtendedModules.h"
#include "../Headers/PerformanceLab.h"
#include "../Headers/Utilities.h"
#include <iostream>
#include <cstring>
#include <iomanip>
#include <cstdio>
#include <cctype>
#include <cmath>
#include <ctime>

using namespace std;

namespace ExtendedTools {

void inspectKmpLpsAndMatches(const Book& book, const char* pattern) {
    Utilities::printSubHeader("KMP LPS TABLE & MATCH TRACE");
    if (pattern == NULL || pattern[0] == '\0') { cout << "  Empty pattern.\n"; return; }
    int m = (int)strlen(pattern);
    int* lps = new int[m];
    long long lpsComps = 0;
    KMP::buildLpsArray(pattern, m, lps, false, lpsComps);

    cout << "  Pattern : \"" << pattern << "\" (length = " << m << ")\n  Index   : ";
    for (int i = 0; i < m; i++) cout << setw(3) << i;
    cout << "\n  Char    : ";
    for (int i = 0; i < m; i++) cout << setw(3) << pattern[i];
    cout << "\n  LPS     : ";
    for (int i = 0; i < m; i++) cout << setw(3) << lps[i];
    cout << "\n  LPS Build Comparisons: " << lpsComps << "\n\n";

    char corpus[MAX_TITLE_LEN + MAX_AUTHOR_LEN + MAX_GENRE_LEN + MAX_DESC_LEN + 16] = "";
    Utilities::safeConcat(corpus, book.title, sizeof(corpus));
    Utilities::safeConcat(corpus, " | ", sizeof(corpus));
    Utilities::safeConcat(corpus, book.genre, sizeof(corpus));
    Utilities::safeConcat(corpus, " | ", sizeof(corpus));
    Utilities::safeConcat(corpus, book.description, sizeof(corpus));

    int positions[MAX_PATTERN_OCCURRENCES];
    long long kmpComps = 0, bfComps = 0;
    int kmpHits = KMP::searchAll(corpus, pattern, positions, MAX_PATTERN_OCCURRENCES, kmpComps, false);
    int bfHits = BruteForce::searchAll(corpus, pattern, positions, MAX_PATTERN_OCCURRENCES, bfComps, false);

    cout << "  Book    : [" << book.bookId << "] " << book.title << "\n"
         << "  Text    : " << corpus << "\n  KMP Matches (" << kmpHits << ")         : ";
    if (kmpHits == 0) cout << "None";
    else {
        int show = kmpHits < MAX_PATTERN_OCCURRENCES ? kmpHits : MAX_PATTERN_OCCURRENCES;
        for (int i = 0; i < show; i++) cout << (i > 0 ? ", " : "") << "@" << positions[i];
    }
    cout << "\n  KMP Comparisons         : " << kmpComps
         << "\n  Brute Force Matches     : " << bfHits
         << "\n  Brute Force Comparisons : " << bfComps << "\n";
    delete[] lps;
}

void findShortestBookPathBFS(const BookGraph& graph, const Catalogue& cat, int srcIdx, int dstIdx) {
    Utilities::printSubHeader("SHORTEST RELATIONSHIP PATH (BFS)");
    int n = graph.getVertexCount();
    if (srcIdx < 0 || srcIdx >= n || dstIdx < 0 || dstIdx >= n) { cout << "  Invalid source or destination book vertex.\n"; return; }
    if (srcIdx == dstIdx) {
        const Book* b = cat.getBookAt(srcIdx);
        cout << "  Source and destination are the same book: " << (b != NULL ? b->title : "Unknown") << "\n";
        return;
    }
    bool* visited = new bool[n]; int* parent = new int[n]; int* edgeWeight = new int[n];
    for (int i = 0; i < n; i++) { visited[i] = false; parent[i] = -1; edgeWeight[i] = 0; }
    CustomQueue q(n + 8);
    visited[srcIdx] = true; q.enqueue(srcIdx);
    bool found = false; int cur = -1;
    while (q.dequeue(cur)) {
        if (cur == dstIdx) { found = true; break; }
        int e = graph.getHeadEdge(cur);
        while (e != -1) {
            const AdjEdgeNode& edge = graph.getEdgeNode(e);
            int nxt = edge.toVertex;
            if (!visited[nxt]) { visited[nxt] = true; parent[nxt] = cur; edgeWeight[nxt] = edge.weight; q.enqueue(nxt); }
            e = edge.nextEdge;
        }
    }
    if (!found) cout << "  No co-borrowing path exists between these two books.\n";
    else {
        int path[MAX_GRAPH_VERTICES], pathLen = 0, trace = dstIdx;
        while (trace != -1 && pathLen < MAX_GRAPH_VERTICES) { path[pathLen++] = trace; trace = parent[trace]; }
        cout << "  Shortest Hop Distance: " << (pathLen - 1) << " step(s)\n\n";
        for (int i = pathLen - 1; i >= 0; i--) {
            int v = path[i];
            const Book* b = cat.getBookAt(v);
            cout << "  [" << (pathLen - 1 - i) << "] Book #" << (b != NULL ? b->bookId : -1) << " - " << (b != NULL ? b->title : "Unknown");
            if (i < pathLen - 1) cout << "  (common borrowers: " << edgeWeight[v] << ")";
            cout << "\n";
        }
    }
    delete[] edgeWeight; delete[] parent; delete[] visited;
}

void compareGreedyVsKnapsackDP(const RecommendationItem* candidates, int candCount, int budgetMinutes) {
    Utilities::printSubHeader("0/1 KNAPSACK DP vs GREEDY VALUE/TIME COMPARISON");
    if (candidates == NULL || candCount <= 0 || budgetMinutes <= 0) { cout << "  Insufficient candidates or zero budget.\n"; return; }
    KnapsackPlan dpPlan = KnapsackDP::solveReadingPlan(candidates, candCount, budgetMinutes);
    int n = candCount <= MAX_KNAPSACK_ITEMS ? candCount : MAX_KNAPSACK_ITEMS;
    int* order = new int[n]; double* ratio = new double[n];
    for (int i = 0; i < n; i++) {
        order[i] = i;
        int wt = candidates[i].readingTimeMinutes > 0 ? candidates[i].readingTimeMinutes : 1;
        ratio[i] = candidates[i].totalScore / (double)wt;
    }
    for (int i = 0; i < n - 1; i++) {
        int best = i;
        for (int j = i + 1; j < n; j++) if (ratio[order[j]] > ratio[order[best]]) best = j;
        if (best != i) { int tmp = order[i]; order[i] = order[best]; order[best] = tmp; }
    }
    int greedyTime = 0, greedyCount = 0; double greedyVal = 0.0;
    for (int i = 0; i < n; i++) {
        int idx = order[i], wt = candidates[idx].readingTimeMinutes;
        if (wt > 0 && greedyTime + wt <= budgetMinutes) { greedyTime += wt; greedyVal += candidates[idx].totalScore; greedyCount++; }
    }
    cout << left << setw(24) << "Algorithm" << right << setw(10) << "Books" << setw(14) << "Used(min)"
         << setw(14) << "Unused(min)" << setw(16) << "Total Score\n";
    Utilities::printHorizontalLine(78, '-');
    cout << left << setw(24) << "0/1 Knapsack (DP)" << right << setw(10) << dpPlan.selectedCount
         << setw(14) << dpPlan.totalReadingTime << setw(14) << dpPlan.unusedMinutes
         << fixed << setprecision(2) << setw(16) << dpPlan.totalRecommendationValue << "\n";
    cout << left << setw(24) << "Greedy (Score/Minute)" << right << setw(10) << greedyCount
         << setw(14) << greedyTime << setw(14) << (budgetMinutes - greedyTime)
         << fixed << setprecision(2) << setw(16) << greedyVal << "\n";
    cout << "\n  DP Advantage over Greedy: +" << fixed << setprecision(2) << (dpPlan.totalRecommendationValue - greedyVal) << " score points.\n";
    delete[] ratio; delete[] order;
}

void advancedMultiCriteriaFilter(const Catalogue& cat, const char* genreFilter,
                                 double minRating, int maxReadingMins, bool onlyAvailable, SortCriterion sortBy) {
    Utilities::printSubHeader("ADVANCED MULTI-CRITERIA BOOK FILTER");
    int n = cat.getCount();
    if (n == 0) { cout << "  Catalogue is empty.\n"; return; }
    RecommendationItem* matched = new RecommendationItem[n];
    int matchCount = 0;
    for (int i = 0; i < n; i++) {
        const Book* b = cat.getBookAt(i);
        if (b == NULL) continue;
        if (onlyAvailable && !b->available) continue;
        if (b->rating < minRating) continue;
        if (maxReadingMins > 0 && b->readingTimeMinutes > maxReadingMins) continue;
        if (!Utilities::isBlankString(genreFilter) && !Utilities::containsIgnoreCase(b->genre, genreFilter)) continue;
        matched[matchCount].bookIndex = i; matched[matchCount].bookId = b->bookId;
        matched[matchCount].totalScore = b->rating * 20.0; matched[matchCount].rating = b->rating;
        matched[matchCount].popularity = b->popularity; matched[matchCount].readingTimeMinutes = b->readingTimeMinutes;
        Utilities::safeCopy(matched[matchCount].title, b->title, MAX_TITLE_LEN);
        Utilities::safeCopy(matched[matchCount].author, b->author, MAX_AUTHOR_LEN);
        Utilities::safeCopy(matched[matchCount].genre, b->genre, MAX_GENRE_LEN);
        matchCount++;
    }
    if (matchCount == 0) { cout << "  No books match all specified filter criteria.\n"; delete[] matched; return; }
    long long comps = 0, swaps = 0; int depth = 0;
    Sorting::quickSort(matched, matchCount, sortBy, comps, swaps, depth);
    cout << "  Found " << matchCount << " matching book(s) (QuickSort comparisons: " << comps << "):\n\n";
    BookModel::printBookRowHeader();
    int limit = matchCount < 50 ? matchCount : 50;
    for (int i = 0; i < limit; i++) {
        const Book* b = cat.getBookAt(matched[i].bookIndex);
        if (b != NULL) BookModel::printBookRow(*b);
    }
    delete[] matched;
}

} // namespace ExtendedTools

namespace CatalogueDiagnostics {

struct GenreSummary {
    char genre[MAX_GENRE_LEN];
    int bookCount, availableCount, topBookId;
    double ratingSum, topRating;
    long long popularitySum, readingMinutesSum;
};

struct AuthorSummary {
    char author[MAX_AUTHOR_LEN];
    int bookCount;
    double ratingSum;
    long long popularitySum;
};

void generateGenreReport(const Catalogue& cat) {
    Utilities::printSubHeader("GENRE-WISE CATALOGUE ANALYTICS REPORT");
    int n = cat.getCount();
    if (n == 0) { cout << "  Catalogue is empty.\n"; return; }
    GenreSummary summaries[64];
    int gCount = 0;
    for (int i = 0; i < n; i++) {
        const Book* b = cat.getBookAt(i);
        if (b == NULL) continue;
        int found = -1;
        for (int g = 0; g < gCount; g++) if (Utilities::equalsIgnoreCase(summaries[g].genre, b->genre)) { found = g; break; }
        if (found == -1) {
            if (gCount >= 64) continue;
            found = gCount++;
            Utilities::safeCopy(summaries[found].genre, b->genre, MAX_GENRE_LEN);
            summaries[found].bookCount = 0; summaries[found].availableCount = 0; summaries[found].ratingSum = 0.0;
            summaries[found].popularitySum = 0; summaries[found].readingMinutesSum = 0;
            summaries[found].topBookId = b->bookId; summaries[found].topRating = b->rating;
        }
        summaries[found].bookCount++;
        if (b->available) summaries[found].availableCount++;
        summaries[found].ratingSum += b->rating;
        summaries[found].popularitySum += b->popularity;
        summaries[found].readingMinutesSum += b->readingTimeMinutes;
        if (b->rating > summaries[found].topRating) { summaries[found].topRating = b->rating; summaries[found].topBookId = b->bookId; }
    }
    for (int i = 0; i < gCount - 1; i++) {
        int best = i;
        for (int j = i + 1; j < gCount; j++) if (summaries[j].bookCount > summaries[best].bookCount) best = j;
        if (best != i) { GenreSummary tmp = summaries[i]; summaries[i] = summaries[best]; summaries[best] = tmp; }
    }
    cout << left << setw(22) << "Genre" << right << setw(7) << "Books" << setw(7) << "Avail"
         << setw(9) << "AvgRate" << setw(10) << "TotalPop" << setw(10) << "AvgMins" << setw(10) << "TopBook\n";
    Utilities::printHorizontalLine(78, '-');
    for (int g = 0; g < gCount; g++) {
        cout << left << setw(22) << summaries[g].genre << right << setw(7) << summaries[g].bookCount
             << setw(7) << summaries[g].availableCount << fixed << setprecision(2) << setw(9) << (summaries[g].ratingSum / summaries[g].bookCount)
             << setw(10) << summaries[g].popularitySum << setw(10) << (summaries[g].readingMinutesSum / summaries[g].bookCount)
             << setw(10) << summaries[g].topBookId << "\n";
    }
}

void generateAuthorLeaderboard(const Catalogue& cat, int topN) {
    Utilities::printSubHeader("AUTHOR PRODUCTIVITY & IMPACT LEADERBOARD");
    int n = cat.getCount();
    if (n == 0) { cout << "  Catalogue is empty.\n"; return; }
    AuthorSummary* authors = new AuthorSummary[500];
    int aCount = 0;
    for (int i = 0; i < n; i++) {
        const Book* b = cat.getBookAt(i);
        if (b == NULL) continue;
        int found = -1;
        for (int a = 0; a < aCount; a++) if (Utilities::equalsIgnoreCase(authors[a].author, b->author)) { found = a; break; }
        if (found == -1) {
            if (aCount >= 500) continue;
            found = aCount++;
            Utilities::safeCopy(authors[found].author, b->author, MAX_AUTHOR_LEN);
            authors[found].bookCount = 0; authors[found].ratingSum = 0.0; authors[found].popularitySum = 0;
        }
        authors[found].bookCount++; authors[found].ratingSum += b->rating; authors[found].popularitySum += b->popularity;
    }
    for (int i = 0; i < aCount - 1; i++) {
        int best = i;
        for (int j = i + 1; j < aCount; j++) if (authors[j].popularitySum > authors[best].popularitySum) best = j;
        if (best != i) { AuthorSummary tmp = authors[i]; authors[i] = authors[best]; authors[best] = tmp; }
    }
    int limit = aCount < topN ? aCount : topN;
    cout << left << setw(6) << "Rank" << setw(26) << "Author" << right << setw(8) << "Books" << setw(10) << "AvgRate" << setw(12) << "TotalBorrows\n";
    Utilities::printHorizontalLine(66, '-');
    for (int i = 0; i < limit; i++) {
        cout << left << setw(6) << (i + 1) << setw(26) << authors[i].author << right << setw(8) << authors[i].bookCount
             << fixed << setprecision(2) << setw(10) << (authors[i].ratingSum / authors[i].bookCount) << setw(12) << authors[i].popularitySum << "\n";
    }
    delete[] authors;
}

bool exportDetailedCatalogueReport(const Catalogue& cat, const char* filename) {
    FILE* fp = fopen(filename, "w");
    if (fp == NULL) return false;
    fprintf(fp, "SMART LIBRARY CATALOGUE REPORT\nTotal Books: %d / %d\nHash Table Load Factor: %.4f\nTotal Hash Collisions: %lld\n\n",
            cat.getCount(), cat.getCapacity(), cat.getHashIndexConst().getLoadFactor(), cat.getHashIndexConst().getTotalCollisions());
    fprintf(fp, "%-7s %-15s %-30s %-20s %-14s %-6s %-6s %-6s\n", "ID", "ISBN", "Title", "Author", "Genre", "Rate", "Pop", "Min");
    for (int i = 0; i < cat.getCount(); i++) {
        const Book* b = cat.getBookAt(i);
        if (b == NULL) continue;
        char tBuf[29], aBuf[19];
        Utilities::truncateForDisplay(b->title, tBuf, 28);
        Utilities::truncateForDisplay(b->author, aBuf, 18);
        fprintf(fp, "%-7d %-15s %-30s %-20s %-14s %-6.1f %-6d %-6d\n",
                b->bookId, b->isbn, tBuf, aBuf, b->genre, b->rating, b->popularity, b->readingTimeMinutes);
    }
    fclose(fp);
    return true;
}

TestStats runStressTests() {
    TestStats stats = {0, 0, 0};
    Utilities::printSubHeader("MEMBER 1: 10,000-BOOK CATALOGUE & HASH STRESS TESTS");
    Catalogue* bigCat = new Catalogue(10500, 24593);
    PerformanceLab::generateSyntheticCatalogue(*bigCat, 10000, 2026u);
    Utilities::reportTestResult(stats, "10,000 books inserted with unique IDs & ISBNs", bigCat->getCount() == 10000);
    int deletedOk = 0; char err[128];
    for (int id = 10001; id <= 12000; id++) if (bigCat->deleteBook(id, err, 128)) deletedOk++;
    Utilities::reportTestResult(stats, "2,000 books deleted cleanly with swap-and-tombstone", deletedOk == 2000 && bigCat->getCount() == 8000);
    int foundAfterDelete = 0, deletedStillAbsent = 0;
    for (int id = 12001; id <= 12500; id++) if (bigCat->findIndexByIdHash(id) != -1) foundAfterDelete++;
    Utilities::reportTestResult(stats, "Remaining 500 sampled books all reachable via HashTable", foundAfterDelete == 500);
    for (int id = 10001; id <= 10500; id++) if (bigCat->findIndexByIdHash(id) == -1) deletedStillAbsent++;
    Utilities::reportTestResult(stats, "Deleted 500 sampled books all absent in HashTable", deletedStillAbsent == 500);
    delete bigCat;
    cout << "  Member 1 Stress Tests: " << stats.passedTests << "/" << stats.totalTests << " passed.\n";
    return stats;
}

} // namespace CatalogueDiagnostics

namespace FuzzyAndMultiSearch {

int computeLevenshteinDistance(const char* s1, const char* s2) {
    if (s1 == NULL || s2 == NULL) return 9999;
    int len1 = (int)strlen(s1), len2 = (int)strlen(s2);
    if (len1 == 0) return len2; if (len2 == 0) return len1;
    if (len1 > 127) len1 = 127; if (len2 > 127) len2 = 127;
    int prevRow[129], currRow[129];
    for (int j = 0; j <= len2; j++) prevRow[j] = j;
    for (int i = 1; i <= len1; i++) {
        currRow[0] = i;
        char c1 = (char)tolower((unsigned char)s1[i - 1]);
        for (int j = 1; j <= len2; j++) {
            char c2 = (char)tolower((unsigned char)s2[j - 1]);
            int cost = (c1 == c2) ? 0 : 1;
            int delOp = prevRow[j] + 1, insOp = currRow[j - 1] + 1, subOp = prevRow[j - 1] + cost;
            int best = delOp < insOp ? delOp : insOp;
            if (subOp < best) best = subOp;
            currRow[j] = best;
        }
        for (int j = 0; j <= len2; j++) prevRow[j] = currRow[j];
    }
    return prevRow[len2];
}

int findClosestTitles(const Catalogue& cat, const char* query, int maxDist, int* outBookIndices, int* outDistances, int maxOut) {
    if (query == NULL || query[0] == '\0' || outBookIndices == NULL || outDistances == NULL || maxOut <= 0) return 0;
    int n = cat.getCount();
    int* candIdx = new int[n + 1]; int* candDist = new int[n + 1]; int candCount = 0;
    for (int i = 0; i < n; i++) {
        const Book* b = cat.getBookAt(i);
        if (b == NULL) continue;
        int d = computeLevenshteinDistance(query, b->title);
        if (d <= maxDist) { candIdx[candCount] = i; candDist[candCount] = d; candCount++; }
    }
    for (int i = 0; i < candCount - 1; i++) {
        int best = i;
        for (int j = i + 1; j < candCount; j++) if (candDist[j] < candDist[best]) best = j;
        if (best != i) {
            int ti = candIdx[i]; candIdx[i] = candIdx[best]; candIdx[best] = ti;
            int td = candDist[i]; candDist[i] = candDist[best]; candDist[best] = td;
        }
    }
    int outCount = candCount < maxOut ? candCount : maxOut;
    for (int i = 0; i < outCount; i++) { outBookIndices[i] = candIdx[i]; outDistances[i] = candDist[i]; }
    delete[] candDist; delete[] candIdx;
    return outCount;
}

int multiKeywordSearchKMP(const Catalogue& cat, const char* queryLine, bool requireAllTokens,
                          SearchMatch* outMatches, int maxMatches, long long& totalComparisons) {
    totalComparisons = 0;
    if (queryLine == NULL || Utilities::isBlankString(queryLine) || outMatches == NULL || maxMatches <= 0) return 0;
    char copy[256];
    Utilities::safeCopy(copy, queryLine, 256);
    char* tokens[12]; int tokenCount = 0; char* cur = copy;
    while (*cur != '\0' && tokenCount < 12) {
        while (*cur != '\0' && isspace((unsigned char)*cur)) cur++;
        if (*cur == '\0') break;
        tokens[tokenCount++] = cur;
        while (*cur != '\0' && !isspace((unsigned char)*cur)) cur++;
        if (*cur != '\0') { *cur = '\0'; cur++; }
    }
    if (tokenCount == 0) return 0;

    int n = cat.getCount(), found = 0;
    char corpus[MAX_TITLE_LEN + MAX_AUTHOR_LEN + MAX_GENRE_LEN + MAX_DESC_LEN + 16];
    int positions[MAX_PATTERN_OCCURRENCES];
    for (int i = 0; i < n && found < maxMatches; i++) {
        const Book* b = cat.getBookAt(i);
        if (b == NULL) continue;
        corpus[0] = '\0';
        Utilities::safeConcat(corpus, b->title, sizeof(corpus)); Utilities::safeConcat(corpus, " ", sizeof(corpus));
        Utilities::safeConcat(corpus, b->author, sizeof(corpus)); Utilities::safeConcat(corpus, " ", sizeof(corpus));
        Utilities::safeConcat(corpus, b->genre, sizeof(corpus)); Utilities::safeConcat(corpus, " ", sizeof(corpus));
        Utilities::safeConcat(corpus, b->description, sizeof(corpus));

        int tokensMatched = 0, totalOcc = 0, firstPos = -1;
        long long bookComps = 0;
        for (int t = 0; t < tokenCount; t++) {
            long long tc = 0;
            int occ = KMP::searchAll(corpus, tokens[t], positions, MAX_PATTERN_OCCURRENCES, tc, false);
            bookComps += tc;
            if (occ > 0) { tokensMatched++; totalOcc += occ; if (firstPos == -1) firstPos = positions[0]; }
        }
        totalComparisons += bookComps;
        if (requireAllTokens ? (tokensMatched == tokenCount) : (tokensMatched > 0)) {
            outMatches[found].bookIndex = i; outMatches[found].bookId = b->bookId;
            outMatches[found].matchCount = totalOcc; outMatches[found].firstPosition = firstPos;
            outMatches[found].comparisons = bookComps;
            outMatches[found].relevanceScore = tokensMatched * 25.0 + totalOcc * 5.0 + b->rating;
            found++;
        }
    }
    for (int i = 0; i < found - 1; i++) {
        int best = i;
        for (int j = i + 1; j < found; j++) if (outMatches[j].relevanceScore > outMatches[best].relevanceScore) best = j;
        if (best != i) { SearchMatch tmp = outMatches[i]; outMatches[i] = outMatches[best]; outMatches[best] = tmp; }
    }
    return found;
}

TestStats runExtendedSearchTests() {
    TestStats stats = {0, 0, 0};
    Utilities::printSubHeader("MEMBER 2: LEVENSHTEIN & MULTI-KEYWORD SEARCH TESTS");
    Utilities::reportTestResult(stats, "Levenshtein distance identical strings is 0", computeLevenshteinDistance("Algorithms", "algorithms") == 0);
    Utilities::reportTestResult(stats, "Levenshtein distance kitten->sitting is 3", computeLevenshteinDistance("kitten", "sitting") == 3);
    Catalogue* cat = new Catalogue(100, 211);
    cat->seedDefaultCatalogue();
    int idxBuf[10], distBuf[10];
    int closeFound = findClosestTitles(*cat, "Clen Cod", 4, idxBuf, distBuf, 10);
    Utilities::reportTestResult(stats, "Fuzzy matcher suggests 'Clean Code' for typo 'Clen Cod'",
                                closeFound >= 1 && Utilities::equalsIgnoreCase(cat->getBookAt(idxBuf[0])->title, "Clean Code"));
    SearchMatch mOut[32]; long long comps = 0;
    int andHits = multiKeywordSearchKMP(*cat, "graphs sorting", true, mOut, 32, comps);
    int orHits = multiKeywordSearchKMP(*cat, "graphs quantum", false, mOut, 32, comps);
    Utilities::reportTestResult(stats, "Multi-keyword AND search finds books with both tokens", andHits >= 1);
    Utilities::reportTestResult(stats, "Multi-keyword OR search finds books with at least one token", orHits >= andHits);
    delete cat;
    cout << "  Member 2 Extended Tests: " << stats.passedTests << "/" << stats.totalTests << " passed.\n";
    return stats;
}

} // namespace FuzzyAndMultiSearch

namespace GraphCommunityAnalyzer {

void displayConnectedCommunities(const BookGraph& graph, const Catalogue& cat) {
    Utilities::printSubHeader("BOOK READING COMMUNITIES (CONNECTED COMPONENTS)");
    int n = graph.getVertexCount();
    if (n == 0) { cout << "  Graph is empty.\n"; return; }
    bool* visited = new bool[n]; int* compVertices = new int[n];
    for (int i = 0; i < n; i++) visited[i] = false;
    CustomQueue q(n + 8);
    int communityId = 0, isolatedCount = 0;
    for (int start = 0; start < n; start++) {
        if (visited[start]) continue;
        int compSize = 0; visited[start] = true; q.enqueue(start);
        int cur = -1;
        while (q.dequeue(cur)) {
            compVertices[compSize++] = cur;
            int e = graph.getHeadEdge(cur);
            while (e != -1) {
                int nxt = graph.getEdgeNode(e).toVertex;
                if (!visited[nxt]) { visited[nxt] = true; q.enqueue(nxt); }
                e = graph.getEdgeNode(e).nextEdge;
            }
        }
        if (compSize == 1) { isolatedCount++; continue; }
        communityId++;
        cout << "  Community #" << communityId << " (" << compSize << " books):\n    ";
        int show = compSize < 6 ? compSize : 6;
        for (int k = 0; k < show; k++) {
            const Book* b = cat.getBookAt(compVertices[k]);
            if (b != NULL) cout << "[" << b->bookId << " " << b->title << "]" << (k + 1 < show ? ", " : "");
        }
        if (compSize > show) cout << " ... (+" << (compSize - show) << " more)";
        cout << "\n";
    }
    cout << "\n  Total Multi-Book Communities : " << communityId << "\n  Isolated Books (No Edges)    : " << isolatedCount << "\n";
    delete[] compVertices; delete[] visited;
}

bool findAndPrintSampleCycle(const BookGraph& graph, const Catalogue& cat) {
    Utilities::printSubHeader("GRAPH CYCLE PATH INSPECTOR (DFS BACK-EDGE TRACE)");
    int n = graph.getVertexCount();
    if (n < 3) { cout << "  Graph has fewer than 3 vertices; no cycle possible.\n"; return false; }
    int* state = new int[n]; int* parent = new int[n];
    for (int i = 0; i < n; i++) { state[i] = 0; parent[i] = -1; }
    CustomStack stk(n * 2 + 16);
    int cycleStart = -1, cycleEnd = -1;
    for (int s = 0; s < n && cycleStart == -1; s++) {
        if (state[s] != 0) continue;
        stk.push(s);
        while (!stk.isEmpty() && cycleStart == -1) {
            int u = -1; stk.pop(u);
            if (state[u] == 2) continue;
            state[u] = 1;
            int e = graph.getHeadEdge(u);
            while (e != -1) {
                int v = graph.getEdgeNode(e).toVertex;
                if (state[v] == 0) { parent[v] = u; stk.push(v); }
                else if (v != parent[u] && state[v] == 1) { cycleStart = v; cycleEnd = u; break; }
                e = graph.getEdgeNode(e).nextEdge;
            }
            state[u] = 2;
        }
    }
    bool found = (cycleStart != -1);
    if (!found) cout << "  No cycle detected in the current book graph (acyclic forest).\n";
    else {
        const Book* bs = cat.getBookAt(cycleStart); const Book* be = cat.getBookAt(cycleEnd);
        cout << "  Cycle detected involving back-edge:\n    [" << (be != NULL ? be->bookId : -1) << "] "
             << (be != NULL ? be->title : "Unknown") << "  <-->  [" << (bs != NULL ? bs->bookId : -1) << "] "
             << (bs != NULL ? bs->title : "Unknown") << "\n";
    }
    delete[] parent; delete[] state;
    return found;
}

bool exportGraphDotFile(const BookGraph& graph, const Catalogue& cat, const char* filename) {
    FILE* fp = fopen(filename, "w");
    if (fp == NULL) return false;
    fprintf(fp, "graph SmartLibraryBooks {\n  node [shape=box];\n");
    int n = graph.getVertexCount();
    for (int u = 0; u < n; u++) {
        const Book* bu = cat.getBookAt(u);
        if (bu == NULL) continue;
        int e = graph.getHeadEdge(u);
        while (e != -1) {
            int v = graph.getEdgeNode(e).toVertex;
            if (u < v) {
                const Book* bv = cat.getBookAt(v);
                if (bv != NULL) fprintf(fp, "  \"%d\" -- \"%d\" [label=\"%d\"];\n", bu->bookId, bv->bookId, graph.getEdgeNode(e).weight);
            }
            e = graph.getEdgeNode(e).nextEdge;
        }
    }
    fprintf(fp, "}\n");
    fclose(fp);
    return true;
}

TestStats runGraphStressTests() {
    TestStats stats = {0, 0, 0};
    Utilities::printSubHeader("MEMBER 3: 5,000-VERTEX GRAPH STRESS TESTS");
    Catalogue* cat = new Catalogue(5200, 12007);
    PerformanceLab::generateSyntheticCatalogue(*cat, 5000, 321u);
    BookGraph* g = new BookGraph(5200, 60000);
    PerformanceLab::generateSyntheticGraph(*g, 5000, 6, 654u);
    Utilities::reportTestResult(stats, "5,000-vertex graph constructed with >10,000 edges", g->getVertexCount() == 5000 && g->getUndirectedEdgeCount() > 10000);
    RelatedBookItem* rel = new RelatedBookItem[500];
    long long bfsOps = 0, dfsOps = 0;
    int bCount = GraphTraversal::discoverRelatedBFS(*g, *cat, 0, 2, NULL, 0, rel, 500, bfsOps);
    int dCount = GraphTraversal::traverseDFS(*g, *cat, 0, 2, NULL, 0, rel, 500, dfsOps);
    Utilities::reportTestResult(stats, "BFS & DFS both discover neighbors on 5,000-vertex graph", bCount > 0 && dCount > 0);
    delete[] rel; delete g; delete cat;
    cout << "  Member 3 Stress Tests: " << stats.passedTests << "/" << stats.totalTests << " passed.\n";
    return stats;
}

} // namespace GraphCommunityAnalyzer

namespace OptimizationSimulator {

void simulateMultiDaySchedule(const KnapsackPlan& plan, const RecommendationItem* candidates, int dailyBudgetMinutes) {
    Utilities::printSubHeader("MULTI-DAY READING SCHEDULE SIMULATOR");
    if (!plan.valid || plan.selectedCount == 0 || dailyBudgetMinutes <= 0) { cout << "  No valid reading plan or invalid daily budget.\n"; return; }
    int day = 1, dayUsed = 0;
    cout << "  Daily Reading Pace: " << dailyBudgetMinutes << " minutes/day\n\n  Day " << day << ":\n";
    for (int i = 0; i < plan.selectedCount; i++) {
        const RecommendationItem& item = candidates[plan.selectedIndices[i]];
        int remainingBookMins = item.readingTimeMinutes;
        while (remainingBookMins > 0) {
            int availToday = dailyBudgetMinutes - dayUsed;
            if (availToday == 0) { day++; dayUsed = 0; cout << "  Day " << day << ":\n"; availToday = dailyBudgetMinutes; }
            int chunk = remainingBookMins <= availToday ? remainingBookMins : availToday;
            cout << "    - Read [" << item.bookId << "] " << item.title << " for " << chunk << " min";
            remainingBookMins -= chunk; dayUsed += chunk;
            if (remainingBookMins == 0) cout << " (COMPLETED)";
            else cout << " (" << remainingBookMins << " min left)";
            cout << "\n";
        }
    }
    cout << "\n  Estimated Completion: " << day << " day(s) for " << plan.selectedCount << " book(s).\n";
}

void runWeightSensitivityAnalysis(Catalogue& cat, const BookGraph& graph, const User& user) {
    Utilities::printSubHeader("RECOMMENDATION WEIGHT SENSITIVITY ANALYSIS");
    struct Preset { const char* name; double wG, wA, wC, wR, wP; };
    const Preset presets[4] = {
        {"Balanced Default", 40.0, 25.0, 20.0, 10.0, 5.0},
        {"Genre-Focused   ", 60.0, 15.0, 10.0, 10.0, 5.0},
        {"Graph-Focused   ", 20.0, 15.0, 45.0, 15.0, 5.0},
        {"Quality-Focused ", 15.0, 10.0, 15.0, 40.0, 20.0}
    };
    RecommendationItem* items = new RecommendationItem[MAX_CANDIDATES];
    RecommendationEngine engine;
    for (int p = 0; p < 4; p++) {
        engine.setWeights(presets[p].wG, presets[p].wA, presets[p].wC, presets[p].wR, presets[p].wP);
        int cnt = engine.generateRecommendations(cat, graph, user, true, items, MAX_CANDIDATES);
        cout << "  Preset: " << presets[p].name << " (G=" << (int)presets[p].wG << ", A=" << (int)presets[p].wA
             << ", C=" << (int)presets[p].wC << ", R=" << (int)presets[p].wR << ", P=" << (int)presets[p].wP << ")\n";
        int show = cnt < 3 ? cnt : 3;
        for (int i = 0; i < show; i++) {
            cout << "    #" << (i + 1) << " [" << items[i].bookId << "] " << left << setw(30) << items[i].title
                 << " Score: " << fixed << setprecision(1) << items[i].totalScore << "\n";
        }
    }
    delete[] items;
}

TestStats runOptimizationStressTests() {
    TestStats stats = {0, 0, 0};
    Utilities::printSubHeader("MEMBER 4: SORTING & KNAPSACK STRESS TESTS");
    const int N = 5000;
    RecommendationItem* arrA = new RecommendationItem[N]; RecommendationItem* arrB = new RecommendationItem[N];
    PerformanceLab::generateSyntheticRecommendations(arrA, N, 777u);
    for (int i = 0; i < N; i++) arrB[i] = arrA[i];
    long long mComps = 0, mMoves = 0, qComps = 0, qSwaps = 0; int qDepth = 0;
    Sorting::mergeSort(arrA, N, SORT_BY_SCORE_DESC, mComps, mMoves);
    Sorting::quickSort(arrB, N, SORT_BY_SCORE_DESC, qComps, qSwaps, qDepth);
    bool sortedOk = true;
    for (int i = 1; i < N; i++) {
        if (arrA[i - 1].totalScore < arrA[i].totalScore - 1e-6 || arrB[i - 1].totalScore < arrB[i].totalScore - 1e-6) { sortedOk = false; break; }
    }
    Utilities::reportTestResult(stats, "MergeSort & QuickSort produce valid descending order on 5,000 items", sortedOk);
    Utilities::reportTestResult(stats, "QuickSort median-of-three keeps recursion depth O(log N) <= 40", qDepth > 0 && qDepth <= 40);
    KnapsackPlan bigPlan = KnapsackDP::solveReadingPlan(arrA, 120, 1800);
    Utilities::reportTestResult(stats, "120-item, 1800-min Knapsack DP completes within budget",
                                bigPlan.valid && bigPlan.totalReadingTime <= 1800 && bigPlan.selectedCount > 0);
    delete[] arrB; delete[] arrA;
    cout << "  Member 4 Stress Tests: " << stats.passedTests << "/" << stats.totalTests << " passed.\n";
    return stats;
}

} // namespace OptimizationSimulator

namespace HashDiagnostics {

void analyzeProbingDistribution(Catalogue& cat) {
    Utilities::printSubHeader("HASH TABLE PROBING & CLUSTER ANALYSIS");
    const HashTable& ht = cat.getHashIndexConst();
    int n = cat.getCount();
    cout << "  Table Size            : " << ht.getTableSize() << "\n"
         << "  Occupied Slots        : " << ht.getOccupiedCount() << "\n"
         << "  Deleted (Tombstones)  : " << ht.getDeletedCount() << "\n"
         << "  Load Factor (alpha)   : " << fixed << setprecision(4) << ht.getLoadFactor() << "\n"
         << "  Effective Load Factor : " << fixed << setprecision(4) << ht.getEffectiveLoadFactor() << "\n"
         << "  Cumulative Collisions : " << ht.getTotalCollisions() << "\n";
    if (n == 0) return;
    long long totalIdProbes = 0, maxIdProbes = 0, totalIsbnProbes = 0, maxIsbnProbes = 0;
    for (int i = 0; i < n; i++) {
        const Book* b = cat.getBookAt(i);
        if (b == NULL) continue;
        long long p1 = 0, p2 = 0;
        cat.findIndexByIdHash(b->bookId, &p1);
        cat.findIndexByIsbnHash(b->isbn, &p2);
        totalIdProbes += p1; totalIsbnProbes += p2;
        if (p1 > maxIdProbes) maxIdProbes = p1;
        if (p2 > maxIsbnProbes) maxIsbnProbes = p2;
    }
    cout << "  Avg BookID Probes     : " << fixed << setprecision(3) << ((double)totalIdProbes / (double)n) << " (max " << maxIdProbes << ")\n"
         << "  Avg ISBN Probes       : " << fixed << setprecision(3) << ((double)totalIsbnProbes / (double)n) << " (max " << maxIsbnProbes << ")\n";
}

} // namespace HashDiagnostics

namespace SnippetHighlighter {

void extractMatchSnippet(const char* text, int matchPos, int patternLen, char* outSnippet, int maxSnippetLen) {
    if (text == NULL || outSnippet == NULL || maxSnippetLen <= 16) return;
    int textLen = (int)strlen(text);
    int start = matchPos - 22; if (start < 0) start = 0;
    int end = matchPos + patternLen + 22; if (end > textLen) end = textLen;
    outSnippet[0] = '\0';
    if (start > 0) Utilities::safeConcat(outSnippet, "...", maxSnippetLen);
    int curLen = (int)strlen(outSnippet);
    for (int i = start; i < end && curLen < maxSnippetLen - 5; i++) {
        if (i == matchPos && curLen < maxSnippetLen - 5) outSnippet[curLen++] = '[';
        outSnippet[curLen++] = text[i];
        if (i == matchPos + patternLen - 1 && curLen < maxSnippetLen - 5) outSnippet[curLen++] = ']';
    }
    outSnippet[curLen] = '\0';
    if (end < textLen) Utilities::safeConcat(outSnippet, "...", maxSnippetLen);
}

void displayHighlightedKmpMatches(const Catalogue& cat, const char* keyword, int maxBooksToShow) {
    Utilities::printSubHeader("KMP CONTEXT SNIPPET HIGHLIGHTER");
    long long comps = 0;
    int found = 0, n = cat.getCount(), patLen = (int)strlen(keyword);
    for (int i = 0; i < n && found < maxBooksToShow; i++) {
        const Book* b = cat.getBookAt(i);
        if (b == NULL) continue;
        char corpus[MAX_TITLE_LEN + MAX_AUTHOR_LEN + MAX_GENRE_LEN + MAX_DESC_LEN + 16] = "";
        Utilities::safeConcat(corpus, b->title, sizeof(corpus));
        Utilities::safeConcat(corpus, " - ", sizeof(corpus));
        Utilities::safeConcat(corpus, b->description, sizeof(corpus));
        int pos[MAX_PATTERN_OCCURRENCES]; long long bc = 0;
        int hits = KMP::searchAll(corpus, keyword, pos, MAX_PATTERN_OCCURRENCES, bc, false);
        comps += bc;
        if (hits > 0) {
            char snippet[128];
            extractMatchSnippet(corpus, pos[0], patLen, snippet, 128);
            cout << "  [" << b->bookId << "] " << b->title << " (" << hits << " hit(s))\n      " << snippet << "\n";
            found++;
        }
    }
    if (found == 0) cout << "  No books matched keyword \"" << keyword << "\".\n";
    else cout << "\n  Total KMP comparisons across scanned books: " << comps << "\n";
}

} // namespace SnippetHighlighter

namespace TwoDimensionalKnapsack {

BoundedPlan solveWithBookLimit(const RecommendationItem* candidates, int candCount, int maxMinutes, int maxBooks) {
    BoundedPlan plan;
    plan.selectedCount = 0; plan.totalTime = 0; plan.unusedTime = maxMinutes > 0 ? maxMinutes : 0;
    plan.totalScore = 0.0; plan.statesEvaluated = 0; plan.valid = false;
    if (candidates == NULL || candCount <= 0 || maxMinutes <= 0 || maxBooks <= 0) return plan;

    int n = candCount <= 40 ? candCount : 40;
    int W = maxMinutes <= 600 ? maxMinutes : 600;
    int K = maxBooks <= 10 ? maxBooks : 10;
    int strideK = K + 1, strideW = (W + 1) * strideK;
    double* dp = new double[(n + 1) * strideW];
    for (int idx = 0; idx < (n + 1) * strideW; idx++) dp[idx] = 0.0;

    for (int i = 1; i <= n; i++) {
        int wt = candidates[i - 1].readingTimeMinutes;
        double val = candidates[i - 1].totalScore;
        for (int w = 0; w <= W; w++) {
            for (int k = 1; k <= K; k++) {
                plan.statesEvaluated++;
                double best = dp[(i - 1) * strideW + w * strideK + k];
                if (wt > 0 && wt <= w) {
                    double inc = val + dp[(i - 1) * strideW + (w - wt) * strideK + (k - 1)];
                    if (inc > best) best = inc;
                }
                dp[i * strideW + w * strideK + k] = best;
            }
        }
    }
    plan.totalScore = dp[n * strideW + W * strideK + K];
    int remW = W, remK = K, picked[16], pCount = 0;
    for (int i = n; i >= 1 && remK > 0; i--) {
        if (fabs(dp[i * strideW + remW * strideK + remK] - dp[(i - 1) * strideW + remW * strideK + remK]) > 1e-6) {
            picked[pCount++] = i - 1; remW -= candidates[i - 1].readingTimeMinutes; remK--;
            plan.totalTime += candidates[i - 1].readingTimeMinutes;
        }
    }
    for (int i = 0; i < pCount; i++) plan.selectedIndices[i] = picked[pCount - 1 - i];
    plan.selectedCount = pCount; plan.unusedTime = W - plan.totalTime; plan.valid = true;
    delete[] dp;
    return plan;
}

} // namespace TwoDimensionalKnapsack

namespace GraphCentralityAnalyzer {

void analyzeTwoHopReachability(const BookGraph& graph, const Catalogue& cat, int topN) {
    Utilities::printSubHeader("2-HOP GRAPH REACHABILITY & CLUSTERING REPORT");
    int n = graph.getVertexCount();
    if (n == 0) { cout << "  Graph is empty.\n"; return; }
    int* reach2Hop = new int[n]; bool* seen = new bool[n];
    for (int u = 0; u < n; u++) {
        for (int i = 0; i < n; i++) seen[i] = false;
        seen[u] = true; int cnt = 0;
        int e1 = graph.getHeadEdge(u);
        while (e1 != -1) {
            int v = graph.getEdgeNode(e1).toVertex;
            if (!seen[v]) { seen[v] = true; cnt++; }
            int e2 = graph.getHeadEdge(v);
            while (e2 != -1) {
                int w = graph.getEdgeNode(e2).toVertex;
                if (!seen[w]) { seen[w] = true; cnt++; }
                e2 = graph.getEdgeNode(e2).nextEdge;
            }
            e1 = graph.getEdgeNode(e1).nextEdge;
        }
        reach2Hop[u] = cnt;
    }
    int* order = new int[n];
    for (int i = 0; i < n; i++) order[i] = i;
    for (int i = 0; i < n - 1; i++) {
        int best = i;
        for (int j = i + 1; j < n; j++) if (reach2Hop[order[j]] > reach2Hop[order[best]]) best = j;
        if (best != i) { int tmp = order[i]; order[i] = order[best]; order[best] = tmp; }
    }
    int show = n < topN ? n : topN;
    cout << left << setw(6) << "Rank" << setw(7) << "ID" << setw(32) << "Title" << right << setw(10) << "1-Hop" << setw(12) << "2-HopReach\n";
    Utilities::printHorizontalLine(70, '-');
    for (int i = 0; i < show; i++) {
        int v = order[i];
        const Book* b = cat.getBookAt(v);
        if (b == NULL) continue;
        char tBuf[30]; Utilities::truncateForDisplay(b->title, tBuf, 29);
        cout << left << setw(6) << (i + 1) << setw(7) << b->bookId << setw(32) << tBuf
             << right << setw(10) << graph.getVertexDegree(v) << setw(12) << reach2Hop[v] << "\n";
    }
    delete[] order; delete[] seen; delete[] reach2Hop;
}

} // namespace GraphCentralityAnalyzer

namespace SortingDistributionAnalyzer {

void compareInputDistributions(int n) {
    Utilities::printSubHeader("MERGE SORT vs QUICK SORT ACROSS INPUT DISTRIBUTIONS");
    if (n <= 0 || n > 10000) n = 2000;
    RecommendationItem* base = new RecommendationItem[n];
    RecommendationItem* workM = new RecommendationItem[n];
    RecommendationItem* workQ = new RecommendationItem[n];
    const char* distNames[4] = {"Random Scores    ", "Already Sorted   ", "Reverse Sorted   ", "All Equal Scores "};
    cout << "  Input Size N = " << n << "\n\n";
    cout << left << setw(20) << "Distribution" << right << setw(12) << "Merge(ms)" << setw(12) << "Quick(ms)"
         << setw(14) << "MergeComps" << setw(14) << "QuickComps" << setw(9) << "QDepth\n";
    Utilities::printHorizontalLine(82, '-');
    for (int d = 0; d < 4; d++) {
        PerformanceLab::generateSyntheticRecommendations(base, n, 404u + (unsigned int)d);
        if (d == 1 || d == 2) {
            long long tc = 0, tm = 0;
            Sorting::mergeSort(base, n, SORT_BY_SCORE_DESC, tc, tm);
            if (d == 2) for (int i = 0; i < n / 2; i++) { RecommendationItem tmp = base[i]; base[i] = base[n - 1 - i]; base[n - 1 - i] = tmp; }
        } else if (d == 3) {
            for (int i = 0; i < n; i++) { base[i].totalScore = 80.0; base[i].rating = 4.5; base[i].popularity = 100; }
        }
        for (int i = 0; i < n; i++) { workM[i] = base[i]; workQ[i] = base[i]; }
        long long mComps = 0, mMoves = 0, qComps = 0, qSwaps = 0; int qDepth = 0;
        clock_t t1 = clock(); Sorting::mergeSort(workM, n, SORT_BY_SCORE_DESC, mComps, mMoves); clock_t t2 = clock();
        clock_t t3 = clock(); Sorting::quickSort(workQ, n, SORT_BY_SCORE_DESC, qComps, qSwaps, qDepth); clock_t t4 = clock();
        cout << left << setw(20) << distNames[d] << right << fixed << setprecision(3) << setw(12) << Utilities::elapsedMs(t1, t2)
             << setw(12) << Utilities::elapsedMs(t3, t4) << setw(14) << mComps << setw(14) << qComps << setw(9) << qDepth << "\n";
    }
    delete[] workQ; delete[] workM; delete[] base;
}

} // namespace SortingDistributionAnalyzer

namespace LibraryDataValidator {

bool verifySystemIntegrity(Catalogue& cat, const SearchEngine& se, const BookGraph& graph, const BorrowHistory& history, bool verbose) {
    int n = cat.getCount(), issues = 0;
    for (int i = 0; i < n; i++) {
        const Book* b = cat.getBookAt(i);
        if (b == NULL) { issues++; continue; }
        if (cat.findIndexByIdHash(b->bookId) != i) { issues++; if (verbose) cout << "  [Integrity Error] BookID hash mismatch at index " << i << "\n"; }
        if (cat.findIndexByIsbnHash(b->isbn) != i) { issues++; if (verbose) cout << "  [Integrity Error] ISBN hash mismatch at index " << i << "\n"; }
        int trieIds[MAX_TRIE_BOOK_IDS];
        int tCnt = se.getTrieConst().searchExactTitle(b->title, trieIds, MAX_TRIE_BOOK_IDS);
        bool inTrie = false;
        for (int k = 0; k < tCnt; k++) if (trieIds[k] == b->bookId) { inTrie = true; break; }
        if (!inTrie) { issues++; if (verbose) cout << "  [Integrity Error] Title missing from Trie: " << b->title << "\n"; }
    }
    if (graph.getVertexCount() != n) {
        issues++;
        if (verbose) cout << "  [Integrity Error] Graph vertex count (" << graph.getVertexCount() << ") != Catalogue count (" << n << ")\n";
    }
    int hCount = history.getCount(), orphanRecords = 0;
    for (int i = 0; i < hCount; i++) {
        const BorrowRecord* r = history.getRecordAt(i);
        if (r != NULL && cat.findIndexByIdHash(r->bookId) == -1) orphanRecords++;
    }
    if (verbose) {
        Utilities::printSubHeader("CROSS-MODULE INTEGRITY VERIFICATION");
        cout << "  Catalogue Books Checked : " << n << "\n  Hash & Trie Sync Issues : " << issues
             << "\n  Historical Orphan Refs  : " << orphanRecords << "\n  Overall Integrity       : " << (issues == 0 ? "VERIFIED OK" : "ISSUES FOUND") << "\n";
    }
    return issues == 0;
}

TestStats runExtendedModuleTests() {
    TestStats stats = {0, 0, 0};
    Utilities::printSubHeader("EXTENDED MODULES UNIT TESTS (LOAN, WAITLIST, SNIPPET, 2D KNAPSACK)");
    Utilities::reportTestResult(stats, "Date serial difference 2026-11-01 to 2026-11-20 is 19 days", LoanPolicyManager::daysBetweenDates("2026-11-01", "2026-11-20") == 19);
    Utilities::reportTestResult(stats, "Late fee for 5 overdue days at 2.5/day is 12.5", fabs(LoanPolicyManager::calculateLateFee(19, 14, 2.5) - 12.5) < 1e-6);
    ReservationWaitlist* wl = new ReservationWaitlist(20);
    wl->enqueueReservation(1001, 10); wl->enqueueReservation(1001, 20); wl->enqueueReservation(1001, 10);
    Utilities::reportTestResult(stats, "Waitlist prevents duplicate user reservation", wl->getWaitlistLength(1001) == 2);
    Utilities::reportTestResult(stats, "Waitlist dequeues in FIFO order", wl->dequeueNextUser(1001) == 10);
    delete wl;
    char snippet[128];
    SnippetHighlighter::extractMatchSnippet("Introduction to Dynamic Programming and Graphs", 16, 7, snippet, 128);
    Utilities::reportTestResult(stats, "Snippet highlighter brackets matched term", strstr(snippet, "[Dynamic]") != NULL);
    RecommendationItem cands[3]; memset(cands, 0, sizeof(cands));
    cands[0].bookId = 1; cands[0].readingTimeMinutes = 100; cands[0].totalScore = 50.0;
    cands[1].bookId = 2; cands[1].readingTimeMinutes = 100; cands[1].totalScore = 45.0;
    cands[2].bookId = 3; cands[2].readingTimeMinutes = 100; cands[2].totalScore = 40.0;
    TwoDimensionalKnapsack::BoundedPlan bp = TwoDimensionalKnapsack::solveWithBookLimit(cands, 3, 500, 2);
    Utilities::reportTestResult(stats, "2D Knapsack respects maxBooks=2 even when time allows 3", bp.valid && bp.selectedCount == 2 && fabs(bp.totalScore - 95.0) < 1e-6);
    cout << "  Extended Module Tests: " << stats.passedTests << "/" << stats.totalTests << " passed.\n";
    return stats;
}

} // namespace LibraryDataValidator

namespace GuidedDemoRunner {

void runCompleteVivaDemo() {
    Utilities::printSectionHeader("GUIDED DAA VIVA DEMONSTRATION (ALL 7 DS & 9 ALGORITHMS)");
    Catalogue* cat = new Catalogue(200, 409); SearchEngine* se = new SearchEngine();
    BorrowHistory* hist = new BorrowHistory(1000); BookGraph* graph = new BookGraph(200, 4000);
    UserManager* um = new UserManager(50); RecommendationEngine rec;
    cat->seedDefaultCatalogue(); se->syncWithCatalogue(*cat); hist->seedDefaultHistory();
    graph->buildFromBorrowHistory(*cat, *hist, 2); um->seedDefaultUsers();

    cout << "  [1/6] Hash Table (Linear Probing) vs Linear Search on Book ID 1032:\n";
    long long hProbes = 0, lComps = 0;
    int hIdx = cat->findIndexByIdHash(1032, &hProbes);
    cat->findIndexByIdLinear(1032, lComps);
    cout << "        Found \"" << cat->getBookAt(hIdx)->title << "\" | Hash Probes = " << hProbes << " vs Linear Comps = " << lComps << "\n\n";

    cout << "  [2/6] Trie Autocomplete for prefix \"Algo\":\n";
    int acIdx[10]; long long chars = 0;
    int acCount = se->autocompleteTitles(*cat, "Algo", acIdx, 5, chars);
    cout << "        Traversed " << chars << " chars, found " << acCount << " suggestions.\n\n";

    cout << "  [3/6] KMP vs Brute Force for keyword \"dynamic\":\n";
    SearchMatch sm[20]; long long kComps = 0, bComps = 0;
    int kHits = se->keywordSearchKMP(*cat, "dynamic", sm, 20, kComps);
    se->keywordSearchBruteForce(*cat, "dynamic", sm, 20, bComps);
    cout << "        Matched " << kHits << " books | KMP Comps = " << kComps << " vs Brute Force Comps = " << bComps << "\n\n";

    cout << "  [4/6] Graph BFS & DFS from Book ID 1001 (depth 2):\n";
    User* stu = um->getUserById(1);
    RelatedBookItem rel[32]; long long bfsOps = 0, dfsOps = 0;
    int bCnt = GraphTraversal::discoverRelatedBFS(*graph, *cat, 0, 2, stu->readBookIds, stu->readCount, rel, 32, bfsOps);
    int dCnt = GraphTraversal::traverseDFS(*graph, *cat, 0, 2, stu->readBookIds, stu->readCount, rel, 32, dfsOps);
    cout << "        BFS unread neighbors = " << bCnt << " (" << bfsOps << " ops) | DFS = " << dCnt << " (" << dfsOps << " ops)\n\n";

    cout << "  [5/6] Personalized Recommendations + Merge Sort vs Quick Sort:\n";
    RecommendationItem* rItems = new RecommendationItem[100];
    int rCnt = rec.generateRecommendations(*cat, *graph, *stu, true, rItems, 100);
    rec.printRecommendationsReport(rItems, rCnt, 5, *stu);

    cout << "\n  [6/6] 0/1 Knapsack DP Reading Plan (Budget = " << stu->availableReadingMinutes << " mins):\n";
    KnapsackPlan plan = KnapsackDP::solveReadingPlan(rItems, rCnt, stu->availableReadingMinutes);
    KnapsackDP::printKnapsackPlan(plan, rItems);
    LibraryDataValidator::verifySystemIntegrity(*cat, *se, *graph, *hist, true);
    delete[] rItems; delete um; delete graph; delete hist; delete se; delete cat;
}

} // namespace GuidedDemoRunner

namespace HashTableRehasher {

void performCleanRehash(Catalogue& cat) {
    Utilities::printSubHeader("HASH TABLE CLEAN REHASH & TOMBSTONE COMPACTION");
    HashTable& ht = cat.getHashIndex();
    int beforeDeleted = ht.getDeletedCount();
    double beforeEff = ht.getEffectiveLoadFactor();
    long long beforeCollisions = ht.getTotalCollisions();
    ht.clear();
    int n = cat.getCount(), reinserted = 0;
    for (int i = 0; i < n; i++) {
        const Book* b = cat.getBookAt(i);
        if (b != NULL && ht.insert(b->isbn, b->bookId, i)) reinserted++;
    }
    cout << "  Tombstones Cleared    : " << beforeDeleted << " -> " << ht.getDeletedCount() << "\n"
         << "  Effective Load Factor : " << fixed << setprecision(4) << beforeEff << " -> " << ht.getEffectiveLoadFactor() << "\n"
         << "  Collisions            : " << beforeCollisions << " -> " << ht.getTotalCollisions() << "\n"
         << "  Reindexed Books       : " << reinserted << " / " << n << "\n";
}

} // namespace HashTableRehasher

namespace FinalComprehensiveTests {

TestStats runAllFinalTests() {
    TestStats stats = {0, 0, 0};
    Utilities::printSubHeader("FINAL COMPREHENSIVE MODULE TESTS");
    Catalogue* cat = new Catalogue(100, 211); cat->seedDefaultCatalogue();
    TrieWordIndexer* wordTrie = new TrieWordIndexer(); wordTrie->indexCatalogueWords(*cat);
    int wordHits[20];
    Utilities::reportTestResult(stats, "TrieWordIndexer matches 'Alg' across non-initial title words",
                                wordTrie->searchWordPrefix(*cat, "Alg", wordHits, 20) >= 4);
    int simIdx[5]; double simScores[5];
    Utilities::reportTestResult(stats, "ContentSimilarityEngine finds cold-start similar books",
                                ContentSimilarityEngine::findSimilarColdStartBooks(*cat, 0, simIdx, simScores, 5) >= 3 && simScores[0] > 0.15);
    UserManager* um = new UserManager(20); um->seedDefaultUsers();
    const char* tmpUsersFile = "test_users_roundtrip.tmp";
    bool saved = PersistenceManager::saveUsersToFile(tmpUsersFile, *um);
    UserManager* um2 = new UserManager(20);
    int loaded = UserPersistenceLoader::loadUsersFromFile(tmpUsersFile, *um2);
    Utilities::reportTestResult(stats, "UserManager CSV save and reload round-trip succeeds",
                                saved && loaded == 3 && um2->getUserByIdConst(1)->readCount == 3);
    remove(tmpUsersFile);
    delete um2; delete um; delete wordTrie; delete cat;
    cout << "  Final Module Tests: " << stats.passedTests << "/" << stats.totalTests << " passed.\n";
    return stats;
}

} // namespace FinalComprehensiveTests

namespace AlgorithmicStepTracer {

void traceHashProbingSequence(Catalogue& cat, int bookId) {
    Utilities::printSubHeader("EDUCATIONAL TRACE: HASH TABLE LINEAR PROBING");
    const HashTable& ht = cat.getHashIndexConst();
    int m = ht.getTableSize();
    unsigned long long x = (unsigned long long)(bookId >= 0 ? bookId : -bookId);
    x = ((x >> 16) ^ x) * 0x45d9f3bULL; x = ((x >> 16) ^ x) * 0x45d9f3bULL; x = (x >> 16) ^ x;
    int homeSlot = (int)(x % (unsigned long long)m);
    long long probes = 0;
    int idx = cat.findIndexByIdHash(bookId, &probes);
    cout << "  Target Key (Book ID) : " << bookId << "\n  Hash Table Size (M)  : " << m
         << "\n  Home Slot h(key)     : " << homeSlot << "\n  Probes Executed      : " << probes << "\n  Probe Sequence       : ";
    long long show = probes < 10 ? probes : 10;
    for (long long step = 0; step < show; step++) cout << ((homeSlot + step) % m) << (step + 1 < show ? " -> " : "");
    if (probes > 10) cout << " -> ...";
    cout << "\n  Lookup Outcome       : ";
    if (idx != -1) cout << "HIT at catalogue index " << idx << " (" << cat.getBookAt(idx)->title << ")\n";
    else cout << "MISS (terminated at EMPTY slot)\n";
}

void traceMiniKnapsackTable() {
    Utilities::printSubHeader("EDUCATIONAL TRACE: 0/1 KNAPSACK DP TABLE (MINI INSTANCE)");
    const int n = 4, W = 6;
    const int wt[5] = {0, 2, 3, 4, 5}, val[5] = {0, 3, 4, 5, 6};
    const char* names[5] = {"-", "BookA(t=2,v=3)", "BookB(t=3,v=4)", "BookC(t=4,v=5)", "BookD(t=5,v=6)"};
    int dp[5][7];
    for (int i = 0; i <= n; i++) for (int w = 0; w <= W; w++) dp[i][w] = 0;
    for (int i = 1; i <= n; i++) for (int w = 0; w <= W; w++) {
        if (wt[i] <= w) { int inc = val[i] + dp[i - 1][w - wt[i]], exc = dp[i - 1][w]; dp[i][w] = (inc > exc) ? inc : exc; }
        else dp[i][w] = dp[i - 1][w];
    }
    cout << "  Capacity W = 6 units | Items = 4\n\n" << left << setw(18) << "Item \\ Cap";
    for (int w = 0; w <= W; w++) cout << right << setw(5) << w;
    cout << "\n"; Utilities::printHorizontalLine(54, '-');
    for (int i = 0; i <= n; i++) {
        cout << left << setw(18) << names[i];
        for (int w = 0; w <= W; w++) cout << right << setw(5) << dp[i][w];
        cout << "\n";
    }
    cout << "\n  Optimal Value dp[4][6] = " << dp[n][W] << "\n  Backtrack Selected     : ";
    int remW = W;
    for (int i = n; i >= 1; i--) if (dp[i][remW] != dp[i - 1][remW]) { cout << names[i] << " "; remW -= wt[i]; }
    cout << "\n";
}

void traceMiniMergeSort() {
    Utilities::printSubHeader("EDUCATIONAL TRACE: MERGE SORT DIVIDE & CONQUER");
    int arr[8] = {42, 85, 61, 93, 74, 58, 93, 30};
    cout << "  Initial Scores: "; for (int i = 0; i < 8; i++) cout << arr[i] << " "; cout << "\n\n";
    int temp[8];
    for (int width = 1; width < 8; width *= 2) {
        for (int left = 0; left < 8; left += 2 * width) {
            int mid = left + width - 1; if (mid >= 7) continue;
            int right = left + 2 * width - 1; if (right >= 8) right = 7;
            int i = left, j = mid + 1, k = left;
            while (i <= mid && j <= right) temp[k++] = (arr[i] >= arr[j]) ? arr[i++] : arr[j++];
            while (i <= mid) temp[k++] = arr[i++];
            while (j <= right) temp[k++] = arr[j++];
            for (int p = left; p <= right; p++) arr[p] = temp[p];
        }
        cout << "  After pass (subarray size=" << (width * 2) << "): ";
        for (int i = 0; i < 8; i++) cout << arr[i] << " "; cout << "\n";
    }
}

TestStats runSection10ITests() {
    TestStats stats = {0, 0, 0};
    Utilities::printSubHeader("SECTION 10I: TAXONOMY, RENEWAL & VELOCITY TESTS");
    Utilities::reportTestResult(stats, "GenreTaxonomy maps Algorithms to Computer Science & Engineering",
                                strcmp(GenreTaxonomy::getParentCategory("Algorithms"), "Computer Science & Engineering") == 0);
    Utilities::reportTestResult(stats, "GenreTaxonomy maps Unknown to General",
                                strcmp(GenreTaxonomy::getParentCategory("Cooking"), "General") == 0);
    ReservationWaitlist* wl = new ReservationWaitlist(20);
    LoanRenewalTracker* lrt = new LoanRenewalTracker();
    char msg[128];
    Utilities::reportTestResult(stats, "First loan renewal succeeds when waitlist empty", lrt->renewLoan(1, 1001, *wl, msg, 128));
    Utilities::reportTestResult(stats, "Second loan renewal succeeds", lrt->renewLoan(1, 1001, *wl, msg, 128));
    Utilities::reportTestResult(stats, "Third loan renewal rejected (max 2)", !lrt->renewLoan(1, 1001, *wl, msg, 128));
    wl->enqueueReservation(1002, 5);
    Utilities::reportTestResult(stats, "Loan renewal blocked when another user is in waitlist", !lrt->renewLoan(1, 1002, *wl, msg, 128));
    delete lrt; delete wl;
    cout << "  Section 10I Tests: " << stats.passedTests << "/" << stats.totalTests << " passed.\n";
    return stats;
}

} // namespace AlgorithmicStepTracer
