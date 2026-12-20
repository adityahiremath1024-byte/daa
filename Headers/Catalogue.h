#ifndef CATALOGUE_H
#define CATALOGUE_H

#include "Models.h"

namespace BookModel {
void initEmptyBook(Book& b);
bool validateBook(const Book& b, char* errMsg, int errMax);
void printBookRowHeader();
void printBookRow(const Book& b);
void printBookDetailed(const Book& b);
}

struct IsbnHashSlot {
    char isbn[MAX_ISBN_LEN];
    int bookIndex;
    SlotState state;
};

struct IdHashSlot {
    int bookId;
    int bookIndex;
    SlotState state;
};

class HashTable {
private:
    IsbnHashSlot* isbnTable;
    IdHashSlot* idTable;
    int tableSize;
    int occupiedCount;
    int deletedCount;
    long long totalCollisions;
    long long lastOpProbes;

    unsigned long long hashIsbnString(const char* key) const;
    int hashBookId(int bookId) const;
    bool removeIsbnOnly(const char* isbn);
    bool removeIdOnly(int bookId);

public:
    HashTable(int size = HASH_TABLE_SIZE);
    ~HashTable();
    void clear();
    int getTableSize() const;
    int getOccupiedCount() const;
    int getDeletedCount() const;
    long long getTotalCollisions() const;
    long long getLastOpProbes() const;
    double getLoadFactor() const;
    double getEffectiveLoadFactor() const;
    bool insert(const char* isbn, int bookId, int bookIndex);
    int searchByIsbn(const char* isbn, long long* outProbes = NULL);
    int searchByBookId(int bookId, long long* outProbes = NULL);
    bool remove(const char* isbn, int bookId);
    bool updateIndexForKeys(const char* isbn, int bookId, int newBookIndex);
    void printStatistics() const;
};

namespace LinearSearch {
int searchByIsbn(const Book* books, int count, const char* isbn, long long& comparisons);
int searchByBookId(const Book* books, int count, int bookId, long long& comparisons);
int searchByTitle(const Book* books, int count, const char* titleQuery, int* outIndices, int maxOut, long long& comparisons);
int searchByAuthor(const Book* books, int count, const char* authorQuery, int* outIndices, int maxOut, long long& comparisons);
int searchByGenre(const Book* books, int count, const char* genreQuery, int* outIndices, int maxOut, long long& comparisons);
int searchByAvailability(const Book* books, int count, bool wantAvailable, int* outIndices, int maxOut);
int searchByRatingAndTime(const Book* books, int count, double minRating, int maxMinutes, int* outIndices, int maxOut, long long& comparisons);
}

class Catalogue {
private:
    Book* books;
    int capacity;
    int count;
    int nextBookId;
    HashTable hashIndex;

    void rebuildHashIndex();

public:
    Catalogue(int cap = MAX_BOOKS, int hashSize = HASH_TABLE_SIZE);
    ~Catalogue();

    int getCount() const;
    int getCapacity() const;
    int getNextBookId() const;
    const Book* getRawArray() const;
    Book* getMutableArray();
    HashTable& getHashIndex();
    const HashTable& getHashIndexConst() const;

    void clearAll();
    const Book* getBookAt(int index) const;
    Book* getMutableBookAt(int index);

    bool addBook(const Book& inputBook, char* errMsg, int errMax);
    bool updateBook(int bookId, const Book& updatedData, char* errMsg, int errMax);
    bool deleteBook(int bookId, char* errMsg, int errMax);
    bool setAvailability(int bookId, bool avail);
    bool incrementPopularity(int bookId);

    int findIndexByIsbnHash(const char* isbn, long long* probes = NULL);
    int findIndexByIdHash(int bookId, long long* probes = NULL);
    int findIndexByIsbnLinear(const char* isbn, long long& comparisons) const;
    int findIndexByIdLinear(int bookId, long long& comparisons) const;

    void displayAll(int pageSize = 25) const;
    void displayAvailabilityReport(bool onlyAvailable) const;
    void displayStatistics() const;
    bool saveToFile(const char* filename) const;
    int loadFromFile(const char* filename, int& invalidRows);
    void seedDefaultCatalogue();
};

namespace CatalogueTests {
TestStats runAllTests();
}

#endif // CATALOGUE_H
