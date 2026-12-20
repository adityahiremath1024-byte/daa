#include "../Headers/Catalogue.h"
#include "../Headers/Utilities.h"
#include <iostream>
#include <cstdlib>
#include <cstring>
#include <iomanip>
#include <cstdio>
#include <cmath>

using namespace std;

namespace BookModel {

void initEmptyBook(Book& b) {
    b.bookId = 0;
    b.isbn[0] = '\0';
    b.title[0] = '\0';
    b.author[0] = '\0';
    b.genre[0] = '\0';
    b.description[0] = '\0';
    b.rating = 0.0;
    b.popularity = 0;
    b.readingTimeMinutes = 0;
    b.available = true;
    b.active = false;
}

bool validateBook(const Book& b, char* errMsg, int errMax) {
    if (b.bookId <= 0) {
        Utilities::safeCopy(errMsg, "Book ID must be a positive integer.", errMax);
        return false;
    }
    if (!Utilities::validateIsbnFormat(b.isbn)) {
        Utilities::safeCopy(errMsg, "Invalid ISBN-10 or ISBN-13 checksum/format.", errMax);
        return false;
    }
    if (Utilities::isBlankString(b.title)) {
        Utilities::safeCopy(errMsg, "Book title cannot be empty.", errMax);
        return false;
    }
    if (Utilities::isBlankString(b.author)) {
        Utilities::safeCopy(errMsg, "Author name cannot be empty.", errMax);
        return false;
    }
    if (Utilities::isBlankString(b.genre)) {
        Utilities::safeCopy(errMsg, "Genre cannot be empty.", errMax);
        return false;
    }
    if (b.rating < 0.0 || b.rating > 5.0) {
        Utilities::safeCopy(errMsg, "Rating must be between 0.0 and 5.0.", errMax);
        return false;
    }
    if (b.popularity < 0) {
        Utilities::safeCopy(errMsg, "Popularity cannot be negative.", errMax);
        return false;
    }
    if (b.readingTimeMinutes <= 0 || b.readingTimeMinutes > 10000) {
        Utilities::safeCopy(errMsg, "Reading time must be between 1 and 10000 minutes.", errMax);
        return false;
    }
    return true;
}

void printBookRowHeader() {
    cout << left << setw(7) << "ID"
         << setw(15) << "ISBN"
         << setw(28) << "Title"
         << setw(20) << "Author"
         << setw(14) << "Genre"
         << right << setw(6) << "Rate"
         << setw(6) << "Pop"
         << setw(7) << "Min"
         << "  Status\n";
    Utilities::printHorizontalLine(112, '-');
}

void printBookRow(const Book& b) {
    char tDisp[26], aDisp[18], gDisp[12];
    Utilities::truncateForDisplay(b.title, tDisp, 25);
    Utilities::truncateForDisplay(b.author, aDisp, 17);
    Utilities::truncateForDisplay(b.genre, gDisp, 11);
    cout << left << setw(7) << b.bookId
         << setw(15) << b.isbn
         << setw(28) << tDisp
         << setw(20) << aDisp
         << setw(14) << gDisp
         << right << fixed << setprecision(1) << setw(6) << b.rating
         << setw(6) << b.popularity
         << setw(7) << b.readingTimeMinutes
         << "  " << (b.available ? "Available" : "Checked Out") << "\n";
}

void printBookDetailed(const Book& b) {
    Utilities::printHorizontalLine(70, '-');
    cout << "  Book ID      : " << b.bookId << "\n";
    cout << "  ISBN         : " << b.isbn << "\n";
    cout << "  Title        : " << b.title << "\n";
    cout << "  Author       : " << b.author << "\n";
    cout << "  Genre        : " << b.genre << "\n";
    cout << "  Rating       : " << fixed << setprecision(2) << b.rating << " / 5.00\n";
    cout << "  Popularity   : " << b.popularity << " borrows\n";
    cout << "  Reading Time : " << b.readingTimeMinutes << " minutes ("
         << fixed << setprecision(1) << (b.readingTimeMinutes / 60.0) << " hrs)\n";
    cout << "  Availability : " << (b.available ? "Available" : "Unavailable (Checked Out)") << "\n";
    cout << "  Description  : " << b.description << "\n";
    Utilities::printHorizontalLine(70, '-');
}

} // namespace BookModel

unsigned long long HashTable::hashIsbnString(const char* key) const {
    unsigned long long h = 5381ULL;
    for (int i = 0; key[i] != '\0'; i++) {
        h = ((h << 5) + h) + (unsigned char)key[i];
    }
    return h % (unsigned long long)tableSize;
}

int HashTable::hashBookId(int bookId) const {
    unsigned long long x = (unsigned long long)(bookId >= 0 ? bookId : -bookId);
    x = ((x >> 16) ^ x) * 0x45d9f3bULL;
    x = ((x >> 16) ^ x) * 0x45d9f3bULL;
    x = (x >> 16) ^ x;
    return (int)(x % (unsigned long long)tableSize);
}

HashTable::HashTable(int size) {
    tableSize = size > 17 ? size : HASH_TABLE_SIZE;
    isbnTable = new IsbnHashSlot[tableSize];
    idTable = new IdHashSlot[tableSize];
    clear();
}

HashTable::~HashTable() {
    delete[] isbnTable;
    delete[] idTable;
}

void HashTable::clear() {
    for (int i = 0; i < tableSize; i++) {
        isbnTable[i].isbn[0] = '\0';
        isbnTable[i].bookIndex = -1;
        isbnTable[i].state = SLOT_EMPTY;
        idTable[i].bookId = 0;
        idTable[i].bookIndex = -1;
        idTable[i].state = SLOT_EMPTY;
    }
    occupiedCount = 0;
    deletedCount = 0;
    totalCollisions = 0;
    lastOpProbes = 0;
}

int HashTable::getTableSize() const { return tableSize; }
int HashTable::getOccupiedCount() const { return occupiedCount; }
int HashTable::getDeletedCount() const { return deletedCount; }
long long HashTable::getTotalCollisions() const { return totalCollisions; }
long long HashTable::getLastOpProbes() const { return lastOpProbes; }
double HashTable::getLoadFactor() const { return (double)occupiedCount / (double)tableSize; }
double HashTable::getEffectiveLoadFactor() const { return (double)(occupiedCount + deletedCount) / (double)tableSize; }

bool HashTable::insert(const char* isbn, int bookId, int bookIndex) {
    if (occupiedCount >= tableSize - 1) return false;
    char cleanIsbn[MAX_ISBN_LEN];
    Utilities::normalizeIsbn(isbn, cleanIsbn, MAX_ISBN_LEN);
    if (cleanIsbn[0] == '\0' || bookId <= 0 || bookIndex < 0) return false;

    int pos = (int)hashIsbnString(cleanIsbn);
    int firstDeleted = -1;
    long long probes = 0;

    for (int step = 0; step < tableSize; step++) {
        int idx = (pos + step) % tableSize;
        probes++;
        if (isbnTable[idx].state == SLOT_EMPTY) {
            int target = (firstDeleted != -1) ? firstDeleted : idx;
            if (firstDeleted != -1) deletedCount--;
            Utilities::safeCopy(isbnTable[target].isbn, cleanIsbn, MAX_ISBN_LEN);
            isbnTable[target].bookIndex = bookIndex;
            isbnTable[target].state = SLOT_OCCUPIED;
            break;
        } else if (isbnTable[idx].state == SLOT_DELETED) {
            if (firstDeleted == -1) firstDeleted = idx;
            totalCollisions++;
        } else if (strcmp(isbnTable[idx].isbn, cleanIsbn) == 0) {
            lastOpProbes = probes;
            return false;
        } else {
            totalCollisions++;
        }
    }

    int idPos = hashBookId(bookId);
    int firstIdDeleted = -1;
    for (int step = 0; step < tableSize; step++) {
        int idx = (idPos + step) % tableSize;
        if (idTable[idx].state == SLOT_EMPTY) {
            int target = (firstIdDeleted != -1) ? firstIdDeleted : idx;
            idTable[target].bookId = bookId;
            idTable[target].bookIndex = bookIndex;
            idTable[target].state = SLOT_OCCUPIED;
            occupiedCount++;
            lastOpProbes = probes;
            return true;
        } else if (idTable[idx].state == SLOT_DELETED) {
            if (firstIdDeleted == -1) firstIdDeleted = idx;
        } else if (idTable[idx].bookId == bookId) {
            removeIsbnOnly(cleanIsbn);
            lastOpProbes = probes;
            return false;
        }
    }
    lastOpProbes = probes;
    return false;
}

int HashTable::searchByIsbn(const char* isbn, long long* outProbes) {
    char cleanIsbn[MAX_ISBN_LEN];
    Utilities::normalizeIsbn(isbn, cleanIsbn, MAX_ISBN_LEN);
    if (cleanIsbn[0] == '\0') {
        if (outProbes) *outProbes = 0;
        lastOpProbes = 0;
        return -1;
    }
    int pos = (int)hashIsbnString(cleanIsbn);
    long long probes = 0;
    for (int step = 0; step < tableSize; step++) {
        int idx = (pos + step) % tableSize;
        probes++;
        if (isbnTable[idx].state == SLOT_EMPTY) {
            lastOpProbes = probes;
            if (outProbes) *outProbes = probes;
            return -1;
        }
        if (isbnTable[idx].state == SLOT_OCCUPIED && strcmp(isbnTable[idx].isbn, cleanIsbn) == 0) {
            lastOpProbes = probes;
            if (outProbes) *outProbes = probes;
            return isbnTable[idx].bookIndex;
        }
    }
    lastOpProbes = probes;
    if (outProbes) *outProbes = probes;
    return -1;
}

int HashTable::searchByBookId(int bookId, long long* outProbes) {
    if (bookId <= 0) {
        if (outProbes) *outProbes = 0;
        lastOpProbes = 0;
        return -1;
    }
    int pos = hashBookId(bookId);
    long long probes = 0;
    for (int step = 0; step < tableSize; step++) {
        int idx = (pos + step) % tableSize;
        probes++;
        if (idTable[idx].state == SLOT_EMPTY) {
            lastOpProbes = probes;
            if (outProbes) *outProbes = probes;
            return -1;
        }
        if (idTable[idx].state == SLOT_OCCUPIED && idTable[idx].bookId == bookId) {
            lastOpProbes = probes;
            if (outProbes) *outProbes = probes;
            return idTable[idx].bookIndex;
        }
    }
    lastOpProbes = probes;
    if (outProbes) *outProbes = probes;
    return -1;
}

bool HashTable::remove(const char* isbn, int bookId) {
    bool removedIsbn = removeIsbnOnly(isbn);
    bool removedId = removeIdOnly(bookId);
    if (removedIsbn && removedId) {
        occupiedCount--;
        deletedCount++;
        return true;
    }
    return false;
}

bool HashTable::updateIndexForKeys(const char* isbn, int bookId, int newBookIndex) {
    char cleanIsbn[MAX_ISBN_LEN];
    Utilities::normalizeIsbn(isbn, cleanIsbn, MAX_ISBN_LEN);
    bool ok1 = false, ok2 = false;

    int pos = (int)hashIsbnString(cleanIsbn);
    for (int step = 0; step < tableSize; step++) {
        int idx = (pos + step) % tableSize;
        if (isbnTable[idx].state == SLOT_EMPTY) break;
        if (isbnTable[idx].state == SLOT_OCCUPIED && strcmp(isbnTable[idx].isbn, cleanIsbn) == 0) {
            isbnTable[idx].bookIndex = newBookIndex;
            ok1 = true;
            break;
        }
    }

    int idPos = hashBookId(bookId);
    for (int step = 0; step < tableSize; step++) {
        int idx = (idPos + step) % tableSize;
        if (idTable[idx].state == SLOT_EMPTY) break;
        if (idTable[idx].state == SLOT_OCCUPIED && idTable[idx].bookId == bookId) {
            idTable[idx].bookIndex = newBookIndex;
            ok2 = true;
            break;
        }
    }
    return ok1 && ok2;
}

void HashTable::printStatistics() const {
    Utilities::printSubHeader("HASH TABLE (LINEAR PROBING) STATISTICS");
    cout << "  Table Capacity        : " << tableSize << " slots\n";
    cout << "  Occupied Entries      : " << occupiedCount << "\n";
    cout << "  Deleted (Tombstones)  : " << deletedCount << "\n";
    cout << "  Load Factor (alpha)   : " << fixed << setprecision(4) << getLoadFactor() << "\n";
    cout << "  Effective Load Factor : " << fixed << setprecision(4) << getEffectiveLoadFactor() << "\n";
    cout << "  Total Collisions      : " << totalCollisions << "\n";
    cout << "  Last Operation Probes : " << lastOpProbes << "\n";
}

bool HashTable::removeIsbnOnly(const char* isbn) {
    char cleanIsbn[MAX_ISBN_LEN];
    Utilities::normalizeIsbn(isbn, cleanIsbn, MAX_ISBN_LEN);
    int pos = (int)hashIsbnString(cleanIsbn);
    for (int step = 0; step < tableSize; step++) {
        int idx = (pos + step) % tableSize;
        if (isbnTable[idx].state == SLOT_EMPTY) return false;
        if (isbnTable[idx].state == SLOT_OCCUPIED && strcmp(isbnTable[idx].isbn, cleanIsbn) == 0) {
            isbnTable[idx].state = SLOT_DELETED;
            isbnTable[idx].bookIndex = -1;
            isbnTable[idx].isbn[0] = '\0';
            return true;
        }
    }
    return false;
}

bool HashTable::removeIdOnly(int bookId) {
    int pos = hashBookId(bookId);
    for (int step = 0; step < tableSize; step++) {
        int idx = (pos + step) % tableSize;
        if (idTable[idx].state == SLOT_EMPTY) return false;
        if (idTable[idx].state == SLOT_OCCUPIED && idTable[idx].bookId == bookId) {
            idTable[idx].state = SLOT_DELETED;
            idTable[idx].bookIndex = -1;
            idTable[idx].bookId = 0;
            return true;
        }
    }
    return false;
}

namespace LinearSearch {

int searchByIsbn(const Book* books, int count, const char* isbn, long long& comparisons) {
    comparisons = 0;
    if (books == NULL || count <= 0 || isbn == NULL) return -1;
    char cleanTarget[MAX_ISBN_LEN];
    Utilities::normalizeIsbn(isbn, cleanTarget, MAX_ISBN_LEN);
    for (int i = 0; i < count; i++) {
        if (!books[i].active) continue;
        comparisons++;
        if (strcmp(books[i].isbn, cleanTarget) == 0) return i;
    }
    return -1;
}

int searchByBookId(const Book* books, int count, int bookId, long long& comparisons) {
    comparisons = 0;
    if (books == NULL || count <= 0 || bookId <= 0) return -1;
    for (int i = 0; i < count; i++) {
        if (!books[i].active) continue;
        comparisons++;
        if (books[i].bookId == bookId) return i;
    }
    return -1;
}

int searchByTitle(const Book* books, int count, const char* titleQuery,
                  int* outIndices, int maxOut, long long& comparisons) {
    comparisons = 0;
    int found = 0;
    if (books == NULL || count <= 0 || titleQuery == NULL || outIndices == NULL) return 0;
    for (int i = 0; i < count && found < maxOut; i++) {
        if (!books[i].active) continue;
        comparisons++;
        if (Utilities::containsIgnoreCase(books[i].title, titleQuery)) outIndices[found++] = i;
    }
    return found;
}

int searchByAuthor(const Book* books, int count, const char* authorQuery,
                   int* outIndices, int maxOut, long long& comparisons) {
    comparisons = 0;
    int found = 0;
    if (books == NULL || count <= 0 || authorQuery == NULL || outIndices == NULL) return 0;
    for (int i = 0; i < count && found < maxOut; i++) {
        if (!books[i].active) continue;
        comparisons++;
        if (Utilities::containsIgnoreCase(books[i].author, authorQuery)) outIndices[found++] = i;
    }
    return found;
}

int searchByGenre(const Book* books, int count, const char* genreQuery,
                  int* outIndices, int maxOut, long long& comparisons) {
    comparisons = 0;
    int found = 0;
    if (books == NULL || count <= 0 || genreQuery == NULL || outIndices == NULL) return 0;
    for (int i = 0; i < count && found < maxOut; i++) {
        if (!books[i].active) continue;
        comparisons++;
        if (Utilities::equalsIgnoreCase(books[i].genre, genreQuery) ||
            Utilities::containsIgnoreCase(books[i].genre, genreQuery)) {
            outIndices[found++] = i;
        }
    }
    return found;
}

int searchByAvailability(const Book* books, int count, bool wantAvailable,
                         int* outIndices, int maxOut) {
    int found = 0;
    if (books == NULL || count <= 0 || outIndices == NULL) return 0;
    for (int i = 0; i < count && found < maxOut; i++) {
        if (!books[i].active) continue;
        if (books[i].available == wantAvailable) outIndices[found++] = i;
    }
    return found;
}

int searchByRatingAndTime(const Book* books, int count, double minRating, int maxMinutes,
                          int* outIndices, int maxOut, long long& comparisons) {
    comparisons = 0;
    int found = 0;
    if (books == NULL || count <= 0 || outIndices == NULL) return 0;
    for (int i = 0; i < count && found < maxOut; i++) {
        if (!books[i].active) continue;
        comparisons++;
        if (books[i].rating >= minRating && books[i].readingTimeMinutes <= maxMinutes) {
            outIndices[found++] = i;
        }
    }
    return found;
}

} // namespace LinearSearch

void Catalogue::rebuildHashIndex() {
    hashIndex.clear();
    for (int i = 0; i < count; i++) {
        if (books[i].active) hashIndex.insert(books[i].isbn, books[i].bookId, i);
    }
}

Catalogue::Catalogue(int cap, int hashSize) : hashIndex(hashSize) {
    capacity = cap > 0 ? cap : MAX_BOOKS;
    books = new Book[capacity];
    count = 0;
    nextBookId = 1001;
    for (int i = 0; i < capacity; i++) BookModel::initEmptyBook(books[i]);
}

Catalogue::~Catalogue() { delete[] books; }

int Catalogue::getCount() const { return count; }
int Catalogue::getCapacity() const { return capacity; }
int Catalogue::getNextBookId() const { return nextBookId; }
const Book* Catalogue::getRawArray() const { return books; }
Book* Catalogue::getMutableArray() { return books; }
HashTable& Catalogue::getHashIndex() { return hashIndex; }
const HashTable& Catalogue::getHashIndexConst() const { return hashIndex; }

void Catalogue::clearAll() {
    for (int i = 0; i < count; i++) BookModel::initEmptyBook(books[i]);
    count = 0;
    nextBookId = 1001;
    hashIndex.clear();
}

const Book* Catalogue::getBookAt(int index) const {
    if (index < 0 || index >= count || !books[index].active) return NULL;
    return &books[index];
}

Book* Catalogue::getMutableBookAt(int index) {
    if (index < 0 || index >= count || !books[index].active) return NULL;
    return &books[index];
}

bool Catalogue::addBook(const Book& inputBook, char* errMsg, int errMax) {
    if (count >= capacity) {
        Utilities::safeCopy(errMsg, "Catalogue capacity reached. Cannot add more books.", errMax);
        return false;
    }
    Book normalized = inputBook;
    Utilities::normalizeIsbn(inputBook.isbn, normalized.isbn, MAX_ISBN_LEN);
    Utilities::trimWhitespace(normalized.title);
    Utilities::trimWhitespace(normalized.author);
    Utilities::trimWhitespace(normalized.genre);
    Utilities::trimWhitespace(normalized.description);
    Utilities::stripCommasAndNewlines(normalized.title);
    Utilities::stripCommasAndNewlines(normalized.author);
    Utilities::stripCommasAndNewlines(normalized.genre);
    Utilities::stripCommasAndNewlines(normalized.description);
    normalized.active = true;

    if (!BookModel::validateBook(normalized, errMsg, errMax)) return false;
    if (hashIndex.searchByIsbn(normalized.isbn) != -1) {
        Utilities::safeCopy(errMsg, "Duplicate ISBN detected. Book already exists.", errMax);
        return false;
    }
    if (hashIndex.searchByBookId(normalized.bookId) != -1) {
        Utilities::safeCopy(errMsg, "Duplicate Book ID detected. Book ID must be unique.", errMax);
        return false;
    }
    if (!hashIndex.insert(normalized.isbn, normalized.bookId, count)) {
        Utilities::safeCopy(errMsg, "Hash table insertion failed (table full or collision error).", errMax);
        return false;
    }
    books[count] = normalized;
    count++;
    if (normalized.bookId >= nextBookId) nextBookId = normalized.bookId + 1;
    Utilities::safeCopy(errMsg, "Book added successfully.", errMax);
    return true;
}

bool Catalogue::updateBook(int bookId, const Book& updatedData, char* errMsg, int errMax) {
    int idx = hashIndex.searchByBookId(bookId);
    if (idx < 0 || idx >= count || !books[idx].active) {
        Utilities::safeCopy(errMsg, "Book ID not found in catalogue.", errMax);
        return false;
    }
    Book candidate = updatedData;
    candidate.bookId = bookId;
    Utilities::normalizeIsbn(updatedData.isbn, candidate.isbn, MAX_ISBN_LEN);
    Utilities::trimWhitespace(candidate.title);
    Utilities::trimWhitespace(candidate.author);
    Utilities::trimWhitespace(candidate.genre);
    Utilities::trimWhitespace(candidate.description);
    Utilities::stripCommasAndNewlines(candidate.title);
    Utilities::stripCommasAndNewlines(candidate.author);
    Utilities::stripCommasAndNewlines(candidate.genre);
    Utilities::stripCommasAndNewlines(candidate.description);
    candidate.active = true;

    if (!BookModel::validateBook(candidate, errMsg, errMax)) return false;
    if (strcmp(books[idx].isbn, candidate.isbn) != 0) {
        int existingIsbnIdx = hashIndex.searchByIsbn(candidate.isbn);
        if (existingIsbnIdx != -1 && existingIsbnIdx != idx) {
            Utilities::safeCopy(errMsg, "Updated ISBN conflicts with another book.", errMax);
            return false;
        }
        hashIndex.remove(books[idx].isbn, bookId);
        if (!hashIndex.insert(candidate.isbn, bookId, idx)) {
            hashIndex.insert(books[idx].isbn, bookId, idx);
            Utilities::safeCopy(errMsg, "Failed to update hash index.", errMax);
            return false;
        }
    }
    books[idx] = candidate;
    Utilities::safeCopy(errMsg, "Book updated successfully.", errMax);
    return true;
}

bool Catalogue::deleteBook(int bookId, char* errMsg, int errMax) {
    int idx = hashIndex.searchByBookId(bookId);
    if (idx < 0 || idx >= count || !books[idx].active) {
        Utilities::safeCopy(errMsg, "Book ID not found in catalogue.", errMax);
        return false;
    }
    hashIndex.remove(books[idx].isbn, books[idx].bookId);
    int lastIdx = count - 1;
    if (idx != lastIdx) {
        books[idx] = books[lastIdx];
        hashIndex.updateIndexForKeys(books[idx].isbn, books[idx].bookId, idx);
    }
    BookModel::initEmptyBook(books[lastIdx]);
    count--;
    Utilities::safeCopy(errMsg, "Book deleted successfully.", errMax);
    return true;
}

bool Catalogue::setAvailability(int bookId, bool avail) {
    int idx = hashIndex.searchByBookId(bookId);
    if (idx < 0 || idx >= count || !books[idx].active) return false;
    books[idx].available = avail;
    return true;
}

bool Catalogue::incrementPopularity(int bookId) {
    int idx = hashIndex.searchByBookId(bookId);
    if (idx < 0 || idx >= count || !books[idx].active) return false;
    books[idx].popularity++;
    return true;
}

int Catalogue::findIndexByIsbnHash(const char* isbn, long long* probes) { return hashIndex.searchByIsbn(isbn, probes); }
int Catalogue::findIndexByIdHash(int bookId, long long* probes) { return hashIndex.searchByBookId(bookId, probes); }
int Catalogue::findIndexByIsbnLinear(const char* isbn, long long& comparisons) const { return LinearSearch::searchByIsbn(books, count, isbn, comparisons); }
int Catalogue::findIndexByIdLinear(int bookId, long long& comparisons) const { return LinearSearch::searchByBookId(books, count, bookId, comparisons); }

void Catalogue::displayAll(int pageSize) const {
    Utilities::printSubHeader("LIBRARY BOOK CATALOGUE");
    if (count == 0) {
        cout << "  The catalogue is currently empty.\n";
        return;
    }
    cout << "  Total Books: " << count << "\n\n";
    BookModel::printBookRowHeader();
    for (int i = 0; i < count; i++) {
        if (!books[i].active) continue;
        BookModel::printBookRow(books[i]);
        if (pageSize > 0 && (i + 1) % pageSize == 0 && i + 1 < count) {
            cout << "  -- Showing " << (i + 1) << " of " << count
                 << " (press Enter to continue, or 'q' + Enter to stop): ";
            char line[16];
            if (!cin.getline(line, 16) || line[0] == 'q' || line[0] == 'Q') break;
            BookModel::printBookRowHeader();
        }
    }
}

void Catalogue::displayAvailabilityReport(bool onlyAvailable) const {
    Utilities::printSubHeader(onlyAvailable ? "AVAILABLE BOOKS" : "UNAVAILABLE (CHECKED OUT) BOOKS");
    if (count == 0) {
        cout << "  Catalogue is empty.\n";
        return;
    }
    int* matches = new int[count];
    int found = LinearSearch::searchByAvailability(books, count, onlyAvailable, matches, count);
    if (found == 0) {
        cout << "  No books match this availability status.\n";
    } else {
        BookModel::printBookRowHeader();
        for (int i = 0; i < found; i++) BookModel::printBookRow(books[matches[i]]);
        cout << "\n  Total matching books: " << found << "\n";
    }
    delete[] matches;
}

void Catalogue::displayStatistics() const {
    Utilities::printSubHeader("CATALOGUE STATISTICS");
    if (count == 0) {
        cout << "  Catalogue is empty. No statistics available.\n";
        return;
    }
    int availCount = 0;
    double ratingSum = 0.0;
    long long popSum = 0, timeSum = 0;
    int maxPopIdx = 0, maxRateIdx = 0;
    char genres[64][MAX_GENRE_LEN];
    int genreCounts[64];
    int uniqueGenres = 0;

    for (int i = 0; i < count; i++) {
        if (!books[i].active) continue;
        if (books[i].available) availCount++;
        ratingSum += books[i].rating;
        popSum += books[i].popularity;
        timeSum += books[i].readingTimeMinutes;
        if (books[i].popularity > books[maxPopIdx].popularity) maxPopIdx = i;
        if (books[i].rating > books[maxRateIdx].rating) maxRateIdx = i;

        int gIdx = -1;
        for (int g = 0; g < uniqueGenres; g++) {
            if (Utilities::equalsIgnoreCase(genres[g], books[i].genre)) { gIdx = g; break; }
        }
        if (gIdx == -1 && uniqueGenres < 64) {
            Utilities::safeCopy(genres[uniqueGenres], books[i].genre, MAX_GENRE_LEN);
            genreCounts[uniqueGenres] = 1;
            uniqueGenres++;
        } else if (gIdx != -1) {
            genreCounts[gIdx]++;
        }
    }

    cout << "  Total Books           : " << count << " / " << capacity << "\n";
    cout << "  Available Books       : " << availCount << "\n";
    cout << "  Checked Out Books     : " << (count - availCount) << "\n";
    cout << "  Average Rating        : " << fixed << setprecision(2) << (ratingSum / count) << " / 5.00\n";
    cout << "  Total Borrows Logged  : " << popSum << "\n";
    cout << "  Avg Reading Time      : " << (timeSum / count) << " minutes\n";
    cout << "  Most Popular Book     : " << books[maxPopIdx].title << " (" << books[maxPopIdx].popularity << " borrows)\n";
    cout << "  Highest Rated Book    : " << books[maxRateIdx].title << " (" << fixed << setprecision(2) << books[maxRateIdx].rating << ")\n";
    cout << "\n  Genre Distribution:\n";
    for (int g = 0; g < uniqueGenres; g++) {
        cout << "    - " << left << setw(22) << genres[g] << ": " << genreCounts[g] << " books\n";
    }
    hashIndex.printStatistics();
}

bool Catalogue::saveToFile(const char* filename) const {
    FILE* fp = fopen(filename, "w");
    if (fp == NULL) return false;
    fprintf(fp, "bookId,isbn,title,author,genre,description,rating,popularity,readingTimeMinutes,available\n");
    for (int i = 0; i < count; i++) {
        if (!books[i].active) continue;
        fprintf(fp, "%d,%s,%s,%s,%s,%s,%.2f,%d,%d,%d\n",
                books[i].bookId, books[i].isbn, books[i].title, books[i].author,
                books[i].genre, books[i].description, books[i].rating,
                books[i].popularity, books[i].readingTimeMinutes, books[i].available ? 1 : 0);
    }
    fclose(fp);
    return true;
}

int Catalogue::loadFromFile(const char* filename, int& invalidRows) {
    invalidRows = 0;
    FILE* fp = fopen(filename, "r");
    if (fp == NULL) return -1;
    char line[1024];
    int loaded = 0;
    bool firstLine = true;
    while (fgets(line, sizeof(line), fp) != NULL) {
        Utilities::trimWhitespace(line);
        if (line[0] == '\0') continue;
        if (firstLine) {
            firstLine = false;
            if (strncmp(line, "bookId,", 7) == 0) continue;
        }
        char* fields[10];
        int fieldCount = 0;
        char* cursor = line;
        fields[fieldCount++] = cursor;
        while (*cursor != '\0' && fieldCount < 10) {
            if (*cursor == ',') {
                *cursor = '\0';
                fields[fieldCount++] = cursor + 1;
            }
            cursor++;
        }
        if (fieldCount != 10) {
            invalidRows++;
            continue;
        }
        Book b;
        BookModel::initEmptyBook(b);
        b.bookId = atoi(fields[0]);
        Utilities::safeCopy(b.isbn, fields[1], MAX_ISBN_LEN);
        Utilities::safeCopy(b.title, fields[2], MAX_TITLE_LEN);
        Utilities::safeCopy(b.author, fields[3], MAX_AUTHOR_LEN);
        Utilities::safeCopy(b.genre, fields[4], MAX_GENRE_LEN);
        Utilities::safeCopy(b.description, fields[5], MAX_DESC_LEN);
        b.rating = atof(fields[6]);
        b.popularity = atoi(fields[7]);
        b.readingTimeMinutes = atoi(fields[8]);
        b.available = (atoi(fields[9]) != 0);
        b.active = true;
        char err[128];
        if (addBook(b, err, 128)) loaded++;
        else invalidRows++;
    }
    fclose(fp);
    return loaded;
}

void Catalogue::seedDefaultCatalogue() {
    const char* paths[] = {
        "data/catalogue_data.csv",
        "catalogue_data.csv",
        "../data/catalogue_data.csv",
        "../../data/catalogue_data.csv"
    };
    for (int i = 0; i < 4; i++) {
        int invalidRows = 0;
        int loaded = loadFromFile(paths[i], invalidRows);
        if (loaded > 0) return;
    }
    cout << "  [Warning] Could not load data/catalogue_data.csv; catalogue starts empty.\n";
}

namespace CatalogueTests {

TestStats runAllTests() {
    TestStats stats = {0, 0, 0};
    Utilities::printSubHeader("MEMBER 1: CATALOGUE & HASHING UNIT TESTS");

    Catalogue* cat = new Catalogue(50, 101);
    char err[128];
    long long comps = 0, probes = 0;

    Utilities::reportTestResult(stats, "Empty catalogue has 0 books", cat->getCount() == 0);
    Utilities::reportTestResult(stats, "Empty catalogue linear search returns -1", cat->findIndexByIdLinear(1001, comps) == -1);
    Utilities::reportTestResult(stats, "Empty catalogue hash search returns -1", cat->findIndexByIdHash(1001, &probes) == -1);
    Utilities::reportTestResult(stats, "Delete from empty catalogue fails gracefully", !cat->deleteBook(1001, err, 128));

    Book b1;
    BookModel::initEmptyBook(b1);
    b1.bookId = 101;
    Utilities::computeIsbn13CheckDigit("978013110362", b1.isbn);
    Utilities::safeCopy(b1.title, "The C Programming Language", MAX_TITLE_LEN);
    Utilities::safeCopy(b1.author, "Dennis Ritchie", MAX_AUTHOR_LEN);
    Utilities::safeCopy(b1.genre, "Systems", MAX_GENRE_LEN);
    Utilities::safeCopy(b1.description, "C pointers and systems", MAX_DESC_LEN);
    b1.rating = 4.8;
    b1.popularity = 50;
    b1.readingTimeMinutes = 300;
    b1.available = true;
    b1.active = true;

    Utilities::reportTestResult(stats, "Add valid single book succeeds", cat->addBook(b1, err, 128));
    Utilities::reportTestResult(stats, "Catalogue count is 1", cat->getCount() == 1);
    Utilities::reportTestResult(stats, "Hash lookup by ISBN finds index 0", cat->findIndexByIsbnHash(b1.isbn, &probes) == 0);
    Utilities::reportTestResult(stats, "Hash lookup by Book ID finds index 0", cat->findIndexByIdHash(101, &probes) == 0);

    Book dupIsbn = b1; dupIsbn.bookId = 102;
    Utilities::reportTestResult(stats, "Duplicate ISBN rejected", !cat->addBook(dupIsbn, err, 128));

    Book dupId = b1;
    Utilities::computeIsbn13CheckDigit("978026203384", dupId.isbn);
    Utilities::reportTestResult(stats, "Duplicate Book ID rejected", !cat->addBook(dupId, err, 128));

    Book badIsbn = b1; badIsbn.bookId = 103;
    Utilities::safeCopy(badIsbn.isbn, "1234567890123", MAX_ISBN_LEN);
    Utilities::reportTestResult(stats, "Invalid ISBN checksum rejected", !cat->addBook(badIsbn, err, 128));

    HashTable smallHash(11);
    int insertedCount = 0;
    for (int i = 1; i <= 10; i++) {
        char isbnBuf[16], prefix[13];
        sprintf(prefix, "9780000000%02d", i);
        Utilities::computeIsbn13CheckDigit(prefix, isbnBuf);
        if (smallHash.insert(isbnBuf, i * 11 + 3, i - 1)) insertedCount++;
    }
    Utilities::reportTestResult(stats, "Small hash table handles multiple collisions", insertedCount == 10);
    Utilities::reportTestResult(stats, "Small hash table records collisions > 0", smallHash.getTotalCollisions() > 0);
    char extraIsbn[16];
    Utilities::computeIsbn13CheckDigit("978000000099", extraIsbn);
    Utilities::reportTestResult(stats, "Hash table overflow prevented at capacity-1", !smallHash.insert(extraIsbn, 999, 99));

    Book b2 = b1; b2.bookId = 104;
    Utilities::computeIsbn13CheckDigit("978032157351", b2.isbn);
    Utilities::safeCopy(b2.title, "Algorithms", MAX_TITLE_LEN);
    cat->addBook(b2, err, 128);

    Book b2Updated = b2; b2Updated.rating = 4.95;
    Utilities::safeCopy(b2Updated.title, "Algorithms Updated", MAX_TITLE_LEN);
    Utilities::reportTestResult(stats, "Update existing book succeeds", cat->updateBook(104, b2Updated, err, 128));
    int uIdx = cat->findIndexByIdHash(104);
    Utilities::reportTestResult(stats, "Updated book reflects new rating", uIdx >= 0 && fabs(cat->getBookAt(uIdx)->rating - 4.95) < 0.001);

    Utilities::reportTestResult(stats, "Delete first book succeeds", cat->deleteBook(101, err, 128));
    Utilities::reportTestResult(stats, "Deleted book no longer found via hash", cat->findIndexByIdHash(101) == -1);
    Utilities::reportTestResult(stats, "Remaining book still found after swap-delete", cat->findIndexByIdHash(104) == 0);
    Utilities::reportTestResult(stats, "Missing book lookup returns -1", cat->findIndexByIdHash(9999) == -1);

    Catalogue* tinyCat = new Catalogue(2, 17);
    tinyCat->addBook(b1, err, 128);
    tinyCat->addBook(b2, err, 128);
    Book b3 = b1; b3.bookId = 105;
    Utilities::computeIsbn13CheckDigit("978013235088", b3.isbn);
    Utilities::reportTestResult(stats, "Catalogue capacity limit enforced", !tinyCat->addBook(b3, err, 128));

    FILE* badFile = fopen("test_bad_catalogue.tmp", "w");
    if (badFile != NULL) {
        fprintf(badFile, "bookId,isbn,title,author,genre,description,rating,popularity,readingTimeMinutes,available\n");
        fprintf(badFile, "corrupt_line_without_enough_fields\n");
        fprintf(badFile, "201,9780131103624,Valid Book,Author,Genre,Desc,4.5,10,120,1\n");
        fclose(badFile);
        int invalidRows = 0;
        Catalogue* csvCat = new Catalogue(20, 53);
        int loaded = csvCat->loadFromFile("test_bad_catalogue.tmp", invalidRows);
        Utilities::reportTestResult(stats, "CSV loader skips invalid rows and loads valid ones", loaded == 1 && invalidRows == 1);
        delete csvCat;
        remove("test_bad_catalogue.tmp");
    }

    delete tinyCat;
    delete cat;
    cout << "  Member 1 Tests: " << stats.passedTests << "/" << stats.totalTests << " passed.\n";
    return stats;
}

} // namespace CatalogueTests
