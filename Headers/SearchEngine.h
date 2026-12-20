#ifndef SEARCH_ENGINE_H
#define SEARCH_ENGINE_H

#include "Models.h"
#include "Catalogue.h"
#include <cstddef>

struct TrieNode {
    int children[TRIE_ALPHABET];
    bool isEndOfTitle;
    int bookIds[MAX_TRIE_BOOK_IDS];
    int bookIdCount;
    int subtreeTitleCount;
};

class TitleTrie {
private:
    TrieNode* pool;
    int poolCapacity;
    int nodeCount;
    int totalTitlesInserted;

    int charToIndex(char ch) const;
    int allocateNode();
    void collectSubtreeIds(int nodeIdx, int* outBookIds, int& outCount, int maxResults) const;

public:
    TitleTrie(int maxNodes = MAX_TRIE_NODES);
    ~TitleTrie();

    void clear();
    int getNodeCount() const;
    int getPoolCapacity() const;
    int getTotalTitlesInserted() const;
    size_t getMemoryUsageBytes() const;

    bool insertTitle(const char* title, int bookId);
    bool removeTitle(const char* title, int bookId);
    int searchExactTitle(const char* title, int* outBookIds, int maxResults) const;
    int autocompletePrefix(const char* prefix, int* outBookIds, int maxResults, long long* outCharsTraversed = NULL) const;
    void rebuildFromCatalogue(const Catalogue& cat);
    void printStatistics() const;
};

namespace KMP {
void buildLpsArray(const char* pattern, int m, int* lps, bool caseSensitive, long long& comparisons);
int searchAll(const char* text, const char* pattern, int* outPositions, int maxOut, long long& comparisons, bool caseSensitive = false);
}

namespace BruteForce {
int searchAll(const char* text, const char* pattern, int* outPositions, int maxOut, long long& comparisons, bool caseSensitive = false);
}

class SearchEngine {
private:
    TitleTrie titleTrie;
    void buildBookCorpus(const Book& b, char* outCorpus, int maxLen) const;

public:
    TitleTrie& getTrie();
    const TitleTrie& getTrieConst() const;

    void syncWithCatalogue(const Catalogue& cat);
    void onBookAdded(const Book& b);
    void onBookDeleted(const char* oldTitle, int bookId);
    void onBookUpdated(const char* oldTitle, const Book& updated);

    int autocompleteTitles(Catalogue& cat, const char* prefix, int* outIndices, int maxResults, long long& charsTraversed);
    int keywordSearchKMP(const Catalogue& cat, const char* keyword, SearchMatch* outMatches, int maxMatches, long long& totalComparisons);
    int keywordSearchBruteForce(const Catalogue& cat, const char* keyword, SearchMatch* outMatches, int maxMatches, long long& totalComparisons);
};

namespace SearchTests {
TestStats runAllTests();
}

#endif // SEARCH_ENGINE_H
