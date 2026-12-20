#include "../Headers/SearchEngine.h"
#include "../Headers/Utilities.h"
#include <iostream>
#include <cstring>
#include <cctype>

using namespace std;

int TitleTrie::charToIndex(char ch) const {
    unsigned char c = (unsigned char)tolower((unsigned char)ch);
    if (c >= 'a' && c <= 'z') return c - 'a';
    if (c >= '0' && c <= '9') return 26 + (c - '0');
    if (c == ' ') return 36;
    return 37;
}

int TitleTrie::allocateNode() {
    if (nodeCount >= poolCapacity) return -1;
    int id = nodeCount++;
    for (int i = 0; i < TRIE_ALPHABET; i++) pool[id].children[i] = -1;
    pool[id].isEndOfTitle = false;
    pool[id].bookIdCount = 0;
    pool[id].subtreeTitleCount = 0;
    return id;
}

void TitleTrie::collectSubtreeIds(int nodeIdx, int* outBookIds, int& outCount, int maxResults) const {
    if (nodeIdx < 0 || outCount >= maxResults) return;
    if (pool[nodeIdx].isEndOfTitle) {
        for (int k = 0; k < pool[nodeIdx].bookIdCount && outCount < maxResults; k++) {
            outBookIds[outCount++] = pool[nodeIdx].bookIds[k];
        }
    }
    for (int c = 0; c < TRIE_ALPHABET && outCount < maxResults; c++) {
        if (pool[nodeIdx].children[c] != -1) {
            collectSubtreeIds(pool[nodeIdx].children[c], outBookIds, outCount, maxResults);
        }
    }
}

TitleTrie::TitleTrie(int maxNodes) {
    poolCapacity = maxNodes > 64 ? maxNodes : MAX_TRIE_NODES;
    pool = new TrieNode[poolCapacity];
    clear();
}

TitleTrie::~TitleTrie() { delete[] pool; }

void TitleTrie::clear() {
    nodeCount = 0;
    totalTitlesInserted = 0;
    allocateNode();
}

int TitleTrie::getNodeCount() const { return nodeCount; }
int TitleTrie::getPoolCapacity() const { return poolCapacity; }
int TitleTrie::getTotalTitlesInserted() const { return totalTitlesInserted; }
size_t TitleTrie::getMemoryUsageBytes() const { return (size_t)nodeCount * sizeof(TrieNode); }

bool TitleTrie::insertTitle(const char* title, int bookId) {
    if (title == NULL || title[0] == '\0' || bookId <= 0) return false;
    int curr = 0;
    int pathNodes[MAX_TITLE_LEN + 2];
    int pathLen = 0;
    pathNodes[pathLen++] = curr;

    for (int i = 0; title[i] != '\0' && i < MAX_TITLE_LEN; i++) {
        int idx = charToIndex(title[i]);
        if (pool[curr].children[idx] == -1) {
            int newNode = allocateNode();
            if (newNode == -1) return false;
            pool[curr].children[idx] = newNode;
        }
        curr = pool[curr].children[idx];
        if (pathLen < MAX_TITLE_LEN + 2) pathNodes[pathLen++] = curr;
    }

    for (int k = 0; k < pool[curr].bookIdCount; k++) {
        if (pool[curr].bookIds[k] == bookId) return true;
    }
    if (pool[curr].bookIdCount >= MAX_TRIE_BOOK_IDS) return false;

    pool[curr].isEndOfTitle = true;
    pool[curr].bookIds[pool[curr].bookIdCount++] = bookId;
    totalTitlesInserted++;
    for (int p = 0; p < pathLen; p++) pool[pathNodes[p]].subtreeTitleCount++;
    return true;
}

bool TitleTrie::removeTitle(const char* title, int bookId) {
    if (title == NULL || title[0] == '\0' || bookId <= 0) return false;
    int curr = 0;
    int pathNodes[MAX_TITLE_LEN + 2];
    int pathLen = 0;
    pathNodes[pathLen++] = curr;

    for (int i = 0; title[i] != '\0' && i < MAX_TITLE_LEN; i++) {
        int idx = charToIndex(title[i]);
        if (pool[curr].children[idx] == -1) return false;
        curr = pool[curr].children[idx];
        if (pathLen < MAX_TITLE_LEN + 2) pathNodes[pathLen++] = curr;
    }
    if (!pool[curr].isEndOfTitle) return false;

    int foundPos = -1;
    for (int k = 0; k < pool[curr].bookIdCount; k++) {
        if (pool[curr].bookIds[k] == bookId) { foundPos = k; break; }
    }
    if (foundPos == -1) return false;

    for (int k = foundPos; k < pool[curr].bookIdCount - 1; k++) {
        pool[curr].bookIds[k] = pool[curr].bookIds[k + 1];
    }
    pool[curr].bookIdCount--;
    if (pool[curr].bookIdCount == 0) pool[curr].isEndOfTitle = false;
    if (totalTitlesInserted > 0) totalTitlesInserted--;
    for (int p = 0; p < pathLen; p++) {
        if (pool[pathNodes[p]].subtreeTitleCount > 0) pool[pathNodes[p]].subtreeTitleCount--;
    }
    return true;
}

int TitleTrie::searchExactTitle(const char* title, int* outBookIds, int maxResults) const {
    if (title == NULL || title[0] == '\0' || outBookIds == NULL || maxResults <= 0) return 0;
    int curr = 0;
    for (int i = 0; title[i] != '\0' && i < MAX_TITLE_LEN; i++) {
        int idx = charToIndex(title[i]);
        if (pool[curr].children[idx] == -1) return 0;
        curr = pool[curr].children[idx];
    }
    if (!pool[curr].isEndOfTitle) return 0;
    int count = 0;
    for (int k = 0; k < pool[curr].bookIdCount && count < maxResults; k++) {
        outBookIds[count++] = pool[curr].bookIds[k];
    }
    return count;
}

int TitleTrie::autocompletePrefix(const char* prefix, int* outBookIds, int maxResults,
                                    long long* outCharsTraversed) const {
    if (outCharsTraversed) *outCharsTraversed = 0;
    if (prefix == NULL || outBookIds == NULL || maxResults <= 0) return 0;
    int curr = 0;
    long long chars = 0;
    for (int i = 0; prefix[i] != '\0' && i < MAX_TITLE_LEN; i++) {
        int idx = charToIndex(prefix[i]);
        chars++;
        if (pool[curr].children[idx] == -1) {
            if (outCharsTraversed) *outCharsTraversed = chars;
            return 0;
        }
        curr = pool[curr].children[idx];
    }
    if (outCharsTraversed) *outCharsTraversed = chars;
    int outCount = 0;
    collectSubtreeIds(curr, outBookIds, outCount, maxResults);
    return outCount;
}

void TitleTrie::rebuildFromCatalogue(const Catalogue& cat) {
    clear();
    int n = cat.getCount();
    for (int i = 0; i < n; i++) {
        const Book* b = cat.getBookAt(i);
        if (b != NULL) insertTitle(b->title, b->bookId);
    }
}

void TitleTrie::printStatistics() const {
    Utilities::printSubHeader("TITLE TRIE STATISTICS");
    cout << "  Allocated Nodes      : " << nodeCount << " / " << poolCapacity << "\n";
    cout << "  Indexed Titles       : " << totalTitlesInserted << "\n";
    cout << "  Memory Footprint     : " << (getMemoryUsageBytes() / 1024.0) << " KB\n";
}

namespace KMP {

void buildLpsArray(const char* pattern, int m, int* lps, bool caseSensitive, long long& comparisons) {
    if (m <= 0 || lps == NULL) return;
    lps[0] = 0;
    int len = 0;
    int i = 1;
    while (i < m) {
        char ci = caseSensitive ? pattern[i] : (char)tolower((unsigned char)pattern[i]);
        char cl = caseSensitive ? pattern[len] : (char)tolower((unsigned char)pattern[len]);
        comparisons++;
        if (ci == cl) {
            len++;
            lps[i] = len;
            i++;
        } else {
            if (len != 0) len = lps[len - 1];
            else { lps[i] = 0; i++; }
        }
    }
}

int searchAll(const char* text, const char* pattern, int* outPositions, int maxOut,
              long long& comparisons, bool caseSensitive) {
    comparisons = 0;
    if (text == NULL || pattern == NULL) return 0;
    int n = (int)strlen(text);
    int m = (int)strlen(pattern);
    if (m == 0 || n == 0 || m > n) return 0;

    int* lps = new int[m];
    buildLpsArray(pattern, m, lps, caseSensitive, comparisons);

    int occurrences = 0;
    int i = 0, j = 0;
    while (i < n) {
        char ct = caseSensitive ? text[i] : (char)tolower((unsigned char)text[i]);
        char cp = caseSensitive ? pattern[j] : (char)tolower((unsigned char)pattern[j]);
        comparisons++;
        if (ct == cp) { i++; j++; }
        if (j == m) {
            if (outPositions != NULL && occurrences < maxOut) outPositions[occurrences] = i - j;
            occurrences++;
            j = lps[j - 1];
        } else if (i < n) {
            char ct2 = caseSensitive ? text[i] : (char)tolower((unsigned char)text[i]);
            char cp2 = caseSensitive ? pattern[j] : (char)tolower((unsigned char)pattern[j]);
            comparisons++;
            if (ct2 != cp2) {
                if (j != 0) j = lps[j - 1];
                else i++;
            }
        }
    }
    delete[] lps;
    return occurrences;
}

} // namespace KMP

namespace BruteForce {

int searchAll(const char* text, const char* pattern, int* outPositions, int maxOut,
              long long& comparisons, bool caseSensitive) {
    comparisons = 0;
    if (text == NULL || pattern == NULL) return 0;
    int n = (int)strlen(text);
    int m = (int)strlen(pattern);
    if (m == 0 || n == 0 || m > n) return 0;

    int occurrences = 0;
    for (int i = 0; i <= n - m; i++) {
        int j = 0;
        while (j < m) {
            char ct = caseSensitive ? text[i + j] : (char)tolower((unsigned char)text[i + j]);
            char cp = caseSensitive ? pattern[j] : (char)tolower((unsigned char)pattern[j]);
            comparisons++;
            if (ct != cp) break;
            j++;
        }
        if (j == m) {
            if (outPositions != NULL && occurrences < maxOut) outPositions[occurrences] = i;
            occurrences++;
        }
    }
    return occurrences;
}

} // namespace BruteForce

void SearchEngine::buildBookCorpus(const Book& b, char* outCorpus, int maxLen) const {
    outCorpus[0] = '\0';
    Utilities::safeConcat(outCorpus, b.title, maxLen);
    Utilities::safeConcat(outCorpus, " ", maxLen);
    Utilities::safeConcat(outCorpus, b.author, maxLen);
    Utilities::safeConcat(outCorpus, " ", maxLen);
    Utilities::safeConcat(outCorpus, b.genre, maxLen);
    Utilities::safeConcat(outCorpus, " ", maxLen);
    Utilities::safeConcat(outCorpus, b.description, maxLen);
}

TitleTrie& SearchEngine::getTrie() { return titleTrie; }
const TitleTrie& SearchEngine::getTrieConst() const { return titleTrie; }
void SearchEngine::syncWithCatalogue(const Catalogue& cat) { titleTrie.rebuildFromCatalogue(cat); }
void SearchEngine::onBookAdded(const Book& b) { titleTrie.insertTitle(b.title, b.bookId); }
void SearchEngine::onBookDeleted(const char* oldTitle, int bookId) { titleTrie.removeTitle(oldTitle, bookId); }

void SearchEngine::onBookUpdated(const char* oldTitle, const Book& updated) {
    if (!Utilities::equalsIgnoreCase(oldTitle, updated.title)) {
        titleTrie.removeTitle(oldTitle, updated.bookId);
        titleTrie.insertTitle(updated.title, updated.bookId);
    }
}

int SearchEngine::autocompleteTitles(Catalogue& cat, const char* prefix, int* outIndices,
                                       int maxResults, long long& charsTraversed) {
    if (maxResults <= 0 || outIndices == NULL) return 0;
    int limit = maxResults < MAX_SEARCH_RESULTS ? maxResults : MAX_SEARCH_RESULTS;
    int bookIds[MAX_SEARCH_RESULTS];
    int idCount = titleTrie.autocompletePrefix(prefix, bookIds, limit, &charsTraversed);
    int validOut = 0;
    for (int i = 0; i < idCount; i++) {
        int idx = cat.findIndexByIdHash(bookIds[i]);
        if (idx != -1) {
            bool dup = false;
            for (int k = 0; k < validOut; k++) {
                if (outIndices[k] == idx) { dup = true; break; }
            }
            if (!dup) outIndices[validOut++] = idx;
        }
    }
    return validOut;
}

int SearchEngine::keywordSearchKMP(const Catalogue& cat, const char* keyword, SearchMatch* outMatches,
                                   int maxMatches, long long& totalComparisons) {
    totalComparisons = 0;
    if (keyword == NULL || keyword[0] == '\0' || outMatches == NULL || maxMatches <= 0) return 0;
    int n = cat.getCount();
    int found = 0;
    char corpus[MAX_TITLE_LEN + MAX_AUTHOR_LEN + MAX_GENRE_LEN + MAX_DESC_LEN + 16];
    int positions[MAX_PATTERN_OCCURRENCES];

    for (int i = 0; i < n && found < maxMatches; i++) {
        const Book* b = cat.getBookAt(i);
        if (b == NULL) continue;
        buildBookCorpus(*b, corpus, (int)sizeof(corpus));
        long long bookComps = 0;
        int occ = KMP::searchAll(corpus, keyword, positions, MAX_PATTERN_OCCURRENCES, bookComps, false);
        totalComparisons += bookComps;
        if (occ > 0) {
            outMatches[found].bookIndex = i;
            outMatches[found].bookId = b->bookId;
            outMatches[found].matchCount = occ;
            outMatches[found].firstPosition = positions[0];
            outMatches[found].comparisons = bookComps;
            outMatches[found].relevanceScore = occ * 10.0 + b->rating;
            found++;
        }
    }
    return found;
}

int SearchEngine::keywordSearchBruteForce(const Catalogue& cat, const char* keyword, SearchMatch* outMatches,
                                          int maxMatches, long long& totalComparisons) {
    totalComparisons = 0;
    if (keyword == NULL || keyword[0] == '\0' || outMatches == NULL || maxMatches <= 0) return 0;
    int n = cat.getCount();
    int found = 0;
    char corpus[MAX_TITLE_LEN + MAX_AUTHOR_LEN + MAX_GENRE_LEN + MAX_DESC_LEN + 16];
    int positions[MAX_PATTERN_OCCURRENCES];

    for (int i = 0; i < n && found < maxMatches; i++) {
        const Book* b = cat.getBookAt(i);
        if (b == NULL) continue;
        buildBookCorpus(*b, corpus, (int)sizeof(corpus));
        long long bookComps = 0;
        int occ = BruteForce::searchAll(corpus, keyword, positions, MAX_PATTERN_OCCURRENCES, bookComps, false);
        totalComparisons += bookComps;
        if (occ > 0) {
            outMatches[found].bookIndex = i;
            outMatches[found].bookId = b->bookId;
            outMatches[found].matchCount = occ;
            outMatches[found].firstPosition = positions[0];
            outMatches[found].comparisons = bookComps;
            outMatches[found].relevanceScore = occ * 10.0 + b->rating;
            found++;
        }
    }
    return found;
}

namespace SearchTests {

TestStats runAllTests() {
    TestStats stats = {0, 0, 0};
    Utilities::printSubHeader("MEMBER 2: TRIE, KMP & BRUTE FORCE UNIT TESTS");

    TitleTrie* trie = new TitleTrie(2048);
    trie->insertTitle("Algorithms", 101);
    trie->insertTitle("Algorithm Design", 102);
    trie->insertTitle("Algorithmic Game Theory", 103);
    trie->insertTitle("Algorithms", 104);
    trie->insertTitle("Clean Code", 105);

    int outIds[16];
    long long chars = 0;
    Utilities::reportTestResult(stats, "Trie stores duplicate titles with distinct Book IDs", trie->searchExactTitle("Algorithms", outIds, 16) == 2);
    Utilities::reportTestResult(stats, "Trie prefix 'Algo' matches all 4 entries", trie->autocompletePrefix("Algo", outIds, 16, &chars) == 4);
    Utilities::reportTestResult(stats, "Trie autocomplete respects maxResults limit", trie->autocompletePrefix("Algo", outIds, 2, &chars) == 2);
    Utilities::reportTestResult(stats, "Trie missing prefix returns 0 matches", trie->autocompletePrefix("Quantum", outIds, 16, &chars) == 0);
    Utilities::reportTestResult(stats, "Trie removes one duplicate title entry", trie->removeTitle("Algorithms", 101));
    int afterRemove = trie->searchExactTitle("Algorithms", outIds, 16);
    Utilities::reportTestResult(stats, "Trie still keeps remaining duplicate after removal", afterRemove == 1 && outIds[0] == 104);

    int pos[16];
    long long kmpComps = 0, bfComps = 0;
    Utilities::reportTestResult(stats, "KMP returns 0 when pattern absent", KMP::searchAll("Dynamic programming and graphs", "quantum", pos, 16, kmpComps) == 0);
    Utilities::reportTestResult(stats, "KMP finds all 4 overlapping matches in ABABABABA", KMP::searchAll("ABABABABA", "ABA", pos, 16, kmpComps, true) == 4);
    Utilities::reportTestResult(stats, "Brute Force finds all 4 overlapping matches in ABABABABA", BruteForce::searchAll("ABABABABA", "ABA", pos, 16, bfComps, true) == 4);

    char worstText[256];
    for (int i = 0; i < 200; i++) worstText[i] = 'A';
    worstText[200] = '\0';
    const char* worstPat = "AAAAAAAAAB";
    long long kmpWorst = 0, bfWorst = 0;
    int kmpW = KMP::searchAll(worstText, worstPat, pos, 16, kmpWorst, true);
    int bfW = BruteForce::searchAll(worstText, worstPat, pos, 16, bfWorst, true);
    Utilities::reportTestResult(stats, "KMP & Brute Force both report 0 on repetitive mismatch", kmpW == 0 && bfW == 0);
    Utilities::reportTestResult(stats, "KMP uses fewer comparisons than Brute Force on repetitive mismatch", kmpWorst < bfWorst);

    Catalogue* cat = new Catalogue(20, 53);
    SearchEngine* se = new SearchEngine();
    char err[128];
    Book b;
    BookModel::initEmptyBook(b);
    b.bookId = 501;
    Utilities::computeIsbn13CheckDigit("978026203384", b.isbn);
    Utilities::safeCopy(b.title, "Graph Algorithms", MAX_TITLE_LEN);
    Utilities::safeCopy(b.author, "Ada Lovelace", MAX_AUTHOR_LEN);
    Utilities::safeCopy(b.genre, "Algorithms", MAX_GENRE_LEN);
    Utilities::safeCopy(b.description, "BFS DFS shortest paths and spanning trees", MAX_DESC_LEN);
    b.rating = 4.9;
    b.popularity = 40;
    b.readingTimeMinutes = 220;
    b.available = true;
    b.active = true;
    cat->addBook(b, err, 128);
    se->onBookAdded(b);

    int acIndices[10];
    Utilities::reportTestResult(stats, "SearchEngine autocomplete finds added book", se->autocompleteTitles(*cat, "Graph", acIndices, 10, chars) == 1);
    Book bUpd = b;
    Utilities::safeCopy(bUpd.title, "Tree Algorithms", MAX_TITLE_LEN);
    cat->updateBook(501, bUpd, err, 128);
    se->onBookUpdated("Graph Algorithms", bUpd);
    Utilities::reportTestResult(stats, "Old title removed from Trie after update", se->autocompleteTitles(*cat, "Graph", acIndices, 10, chars) == 0);
    Utilities::reportTestResult(stats, "New title found in Trie after update", se->autocompleteTitles(*cat, "Tree", acIndices, 10, chars) == 1);

    delete se;
    delete cat;
    delete trie;
    cout << "  Member 2 Tests: " << stats.passedTests << "/" << stats.totalTests << " passed.\n";
    return stats;
}

} // namespace SearchTests
