#include "../Headers/SmartLibraryApp.h"
#include "../Headers/PerformanceLab.h"
#include "../Headers/DiagnosticsAndTests.h"
#include <iostream>
#include <iomanip>
#include <cstdio>
#include <ctime>

using namespace std;

void SmartLibraryApp::rebuildGraph() {
    bookGraph->buildFromBorrowHistory(*catalogue, *borrowHistory, graphThreshold);
}

const User* SmartLibraryApp::getActiveUserConst() const {
    if (currentUserId <= 0) return NULL;
    return userManager->getUserByIdConst(currentUserId);
}

User* SmartLibraryApp::getActiveUser() {
    if (currentUserId <= 0) return NULL;
    return userManager->getUserById(currentUserId);
}

void SmartLibraryApp::printSessionBanner() const {
    const User* u = getActiveUserConst();
    cout << "\n  Session: ";
    if (u == NULL) cout << "Guest (Not Logged In)";
    else cout << u->fullName << " [@" << u->username << "] | Role: " << (u->role == ROLE_LIBRARIAN ? "Librarian/Admin" : "Student");
    cout << " | Books: " << catalogue->getCount() << " | Graph Edges: " << bookGraph->getUndirectedEdgeCount() << "\n";
}

void SmartLibraryApp::handleLogin(UserRole targetRole) {
    Utilities::printSubHeader(targetRole == ROLE_LIBRARIAN ? "LIBRARIAN / ADMIN LOGIN" : "STUDENT / USER LOGIN");
    cout << "  Demo credentials -> Student: student1 / pass123 | Librarian: admin / admin123\n\n";
    char uname[MAX_USERNAME_LEN], pass[MAX_PASS_LEN];
    if (!Utilities::readLineSafe("  Username: ", uname, MAX_USERNAME_LEN, false)) return;
    if (!Utilities::readLineSafe("  Password: ", pass, MAX_PASS_LEN, false)) return;

    User* u = userManager->authenticate(uname, pass, targetRole);
    if (u == NULL) {
        cout << "  [Error] Invalid credentials or role mismatch.\n";
        auditLogger->log(uname, "LOGIN_FAILED", "Invalid credentials");
        return;
    }
    currentUserId = u->userId;
    currentRole = u->role;
    cout << "  [Success] Welcome, " << u->fullName << "!\n";
    auditLogger->log(u->username, "LOGIN_SUCCESS", u->role == ROLE_LIBRARIAN ? "Librarian session started" : "Student session started");
    if (u->role == ROLE_STUDENT) runStudentMenu();
    else if (u->role == ROLE_LIBRARIAN) runLibrarianMenu();
}

void SmartLibraryApp::handleRegisterUser() {
    Utilities::printSubHeader("REGISTER NEW USER");
    char uname[MAX_USERNAME_LEN], pass[MAX_PASS_LEN], fullName[MAX_AUTHOR_LEN], err[128];
    int budget = 600;
    if (!Utilities::readLineSafe("  Choose Username: ", uname, MAX_USERNAME_LEN, false)) return;
    if (!Utilities::readLineSafe("  Choose Password: ", pass, MAX_PASS_LEN, false)) return;
    if (!Utilities::readLineSafe("  Full Name      : ", fullName, MAX_AUTHOR_LEN, false)) return;
    if (!Utilities::readIntSafe("  Weekly Reading Budget (minutes, 60-2400): ", budget, 60, 2400)) return;

    int newId = userManager->registerUser(uname, pass, fullName, ROLE_STUDENT, budget, err, 128);
    if (newId <= 0) { cout << "  [Error] " << err << "\n"; return; }
    User* u = userManager->getUserById(newId);
    if (u != NULL) {
        char genreBuf[MAX_GENRE_LEN], authorBuf[MAX_AUTHOR_LEN];
        cout << "  Enter up to 3 favourite genres (press Enter to skip):\n";
        for (int i = 0; i < 3; i++) {
            char p[48]; sprintf(p, "    Favourite Genre %d: ", i + 1);
            if (!Utilities::readLineSafe(p, genreBuf, MAX_GENRE_LEN, true) || genreBuf[0] == '\0') break;
            UserManager::addFavGenre(*u, genreBuf);
        }
        cout << "  Enter up to 2 favourite authors (press Enter to skip):\n";
        for (int i = 0; i < 2; i++) {
            char p[48]; sprintf(p, "    Favourite Author %d: ", i + 1);
            if (!Utilities::readLineSafe(p, authorBuf, MAX_AUTHOR_LEN, true) || authorBuf[0] == '\0') break;
            UserManager::addFavAuthor(*u, authorBuf);
        }
    }
    currentUserId = newId; currentRole = ROLE_STUDENT;
    cout << "  [Success] Account created (User ID: " << newId << ") and logged in!\n";
    auditLogger->log(uname, "USER_REGISTERED", fullName);
}

void SmartLibraryApp::handleBrowseBooks() {
    Utilities::printSubHeader("BROWSE LIBRARY CATALOGUE");
    cout << "  1. Display All Books (Paginated)\n  2. Display Only Available Books\n  3. Display Unavailable (Checked Out) Books\n"
         << "  4. Sort & Display Books (Merge Sort / Quick Sort)\n  5. Advanced Multi-Criteria Filter\n  0. Back\n";
    int choice = 0;
    if (!Utilities::readIntSafe("  Select option: ", choice, 0, 5) || choice == 0) return;

    if (choice == 1) catalogue->displayAll(20);
    else if (choice == 2) catalogue->displayAvailabilityReport(true);
    else if (choice == 3) catalogue->displayAvailabilityReport(false);
    else if (choice == 4) {
        int n = catalogue->getCount();
        if (n == 0) { cout << "  Catalogue is empty.\n"; return; }
        cout << "  Sort by: 1=Rating Desc, 2=Popularity Desc, 3=Reading Time Asc, 4=Title Asc\n";
        int sc = 1; if (!Utilities::readIntSafe("  Choice: ", sc, 1, 4)) return;
        SortCriterion crit = SORT_BY_RATING_DESC;
        if (sc == 2) crit = SORT_BY_POPULARITY_DESC; else if (sc == 3) crit = SORT_BY_TIME_ASC; else if (sc == 4) crit = SORT_BY_TITLE_ASC;
        RecommendationItem* items = new RecommendationItem[n];
        for (int i = 0; i < n; i++) {
            const Book* b = catalogue->getBookAt(i);
            items[i].bookIndex = i; items[i].bookId = b->bookId; items[i].totalScore = b->rating * 20.0;
            items[i].rating = b->rating; items[i].popularity = b->popularity; items[i].readingTimeMinutes = b->readingTimeMinutes;
            Utilities::safeCopy(items[i].title, b->title, MAX_TITLE_LEN);
            Utilities::safeCopy(items[i].author, b->author, MAX_AUTHOR_LEN);
            Utilities::safeCopy(items[i].genre, b->genre, MAX_GENRE_LEN);
        }
        long long comps = 0, swaps = 0; int depth = 0;
        clock_t t1 = clock(); Sorting::quickSort(items, n, crit, comps, swaps, depth); clock_t t2 = clock();
        cout << "  Sorted " << n << " books via QuickSort in " << fixed << setprecision(3) << Utilities::elapsedMs(t1, t2)
             << " ms (" << comps << " comparisons, depth " << depth << ")\n\n";
        BookModel::printBookRowHeader();
        int limit = n < 40 ? n : 40;
        for (int i = 0; i < limit; i++) {
            const Book* b = catalogue->getBookAt(items[i].bookIndex);
            if (b != NULL) BookModel::printBookRow(*b);
        }
        delete[] items;
    } else if (choice == 5) {
        char genre[MAX_GENRE_LEN]; double minRate = 0.0; int maxTime = 0, availOnly = 1;
        if (!Utilities::readLineSafe("  Genre filter (Enter for any): ", genre, MAX_GENRE_LEN, true)) return;
        if (!Utilities::readDoubleSafe("  Minimum rating (0.0 - 5.0): ", minRate, 0.0, 5.0)) return;
        if (!Utilities::readIntSafe("  Max reading time in minutes (0 = any): ", maxTime, 0, 10000)) return;
        if (!Utilities::readIntSafe("  Available only? (1=Yes, 0=No): ", availOnly, 0, 1)) return;
        ExtendedTools::advancedMultiCriteriaFilter(*catalogue, genre, minRate, maxTime, availOnly == 1, SORT_BY_RATING_DESC);
    }
}

void SmartLibraryApp::handleSearchBooks() {
    Utilities::printSubHeader("INTELLIGENT BOOK SEARCH");
    if (catalogue->getCount() == 0) { cout << "  Catalogue is empty.\n"; return; }
    cout << "  1. Search by ISBN (Hash Table vs Linear Search)\n  2. Search by Book ID (Hash Table vs Linear Search)\n"
         << "  3. Search by Title (Substring)\n  4. Search by Author\n  5. Search by Genre\n  0. Back\n";
    int choice = 0;
    if (!Utilities::readIntSafe("  Select option: ", choice, 0, 5) || choice == 0) return;

    if (choice == 1) {
        char isbn[MAX_ISBN_LEN];
        if (!Utilities::readLineSafe("  Enter ISBN-10 or ISBN-13: ", isbn, MAX_ISBN_LEN, false)) return;
        long long hashProbes = 0, linComps = 0;
        int hIdx = catalogue->findIndexByIsbnHash(isbn, &hashProbes);
        int lIdx = catalogue->findIndexByIsbnLinear(isbn, linComps);
        cout << "\n  Hash Table Probes : " << hashProbes << " | Linear Search Comparisons: " << linComps << "\n";
        if (hIdx != -1 && hIdx == lIdx) BookModel::printBookDetailed(*catalogue->getBookAt(hIdx));
        else cout << "  [Not Found] No book matches ISBN " << isbn << ".\n";
    } else if (choice == 2) {
        int bookId = 0;
        if (!Utilities::readIntSafe("  Enter Book ID: ", bookId, 1, 9999999)) return;
        long long hashProbes = 0, linComps = 0;
        int hIdx = catalogue->findIndexByIdHash(bookId, &hashProbes);
        int lIdx = catalogue->findIndexByIdLinear(bookId, linComps);
        cout << "\n  Hash Table Probes : " << hashProbes << " | Linear Search Comparisons: " << linComps << "\n";
        if (hIdx != -1 && hIdx == lIdx) BookModel::printBookDetailed(*catalogue->getBookAt(hIdx));
        else cout << "  [Not Found] No book matches Book ID " << bookId << ".\n";
    } else {
        char query[MAX_TITLE_LEN];
        if (!Utilities::readLineSafe("  Enter search query: ", query, MAX_TITLE_LEN, false)) return;
        int* outIdx = new int[MAX_SEARCH_RESULTS]; long long comps = 0; int found = 0;
        if (choice == 3) found = LinearSearch::searchByTitle(catalogue->getRawArray(), catalogue->getCount(), query, outIdx, MAX_SEARCH_RESULTS, comps);
        else if (choice == 4) found = LinearSearch::searchByAuthor(catalogue->getRawArray(), catalogue->getCount(), query, outIdx, MAX_SEARCH_RESULTS, comps);
        else found = LinearSearch::searchByGenre(catalogue->getRawArray(), catalogue->getCount(), query, outIdx, MAX_SEARCH_RESULTS, comps);
        cout << "  Found " << found << " matching book(s) (" << comps << " comparisons):\n\n";
        if (found > 0) {
            BookModel::printBookRowHeader();
            for (int i = 0; i < found; i++) { const Book* b = catalogue->getBookAt(outIdx[i]); if (b != NULL) BookModel::printBookRow(*b); }
        }
        delete[] outIdx;
    }
}

void SmartLibraryApp::handleTitleAutocomplete() {
    Utilities::printSubHeader("TITLE AUTOCOMPLETE (TRIE PREFIX SEARCH)");
    if (catalogue->getCount() == 0) { cout << "  Catalogue is empty.\n"; return; }
    char prefix[MAX_TITLE_LEN]; int limit = 10;
    if (!Utilities::readLineSafe("  Enter title prefix: ", prefix, MAX_TITLE_LEN, false)) return;
    if (!Utilities::readIntSafe("  Max suggestions (1-50): ", limit, 1, 50)) return;
    int outIndices[50]; long long charsTraversed = 0;
    clock_t t1 = clock();
    int found = searchEngine->autocompleteTitles(*catalogue, prefix, outIndices, limit, charsTraversed);
    clock_t t2 = clock();
    cout << "  Trie traversed " << charsTraversed << " prefix character(s) in " << fixed << setprecision(3) << Utilities::elapsedMs(t1, t2) << " ms.\n";
    if (found == 0) {
        cout << "  No titles start with \"" << prefix << "\". Trying Word-Level Trie...\n";
        int wOut[50];
        int wFound = wordIndexer->searchWordPrefix(*catalogue, prefix, wOut, limit);
        if (wFound == 0) { cout << "  No title/genre words start with \"" << prefix << "\".\n"; return; }
        cout << "  Word-Trie Suggestions (" << wFound << "):\n\n";
        BookModel::printBookRowHeader();
        for (int i = 0; i < wFound; i++) { const Book* b = catalogue->getBookAt(wOut[i]); if (b != NULL) BookModel::printBookRow(*b); }
        return;
    }
    cout << "  Suggestions (" << found << "):\n\n";
    BookModel::printBookRowHeader();
    for (int i = 0; i < found; i++) { const Book* b = catalogue->getBookAt(outIndices[i]); if (b != NULL) BookModel::printBookRow(*b); }
}

void SmartLibraryApp::handleKeywordSearch() {
    Utilities::printSubHeader("KEYWORD SEARCH (KMP vs BRUTE FORCE)");
    if (catalogue->getCount() == 0) { cout << "  Catalogue is empty.\n"; return; }
    char keyword[64];
    if (!Utilities::readLineSafe("  Enter keyword to search across descriptions/titles: ", keyword, 64, false)) return;
    SearchMatch* kmpMatches = new SearchMatch[MAX_SEARCH_RESULTS];
    SearchMatch* bfMatches = new SearchMatch[MAX_SEARCH_RESULTS];
    long long kmpComps = 0, bfComps = 0;
    clock_t t1 = clock(); int kmpFound = searchEngine->keywordSearchKMP(*catalogue, keyword, kmpMatches, MAX_SEARCH_RESULTS, kmpComps); clock_t t2 = clock();
    int bfFound = searchEngine->keywordSearchBruteForce(*catalogue, keyword, bfMatches, MAX_SEARCH_RESULTS, bfComps); clock_t t3 = clock();
    cout << "\n  KMP         : " << kmpFound << " book(s), " << kmpComps << " comparisons, " << fixed << setprecision(3) << Utilities::elapsedMs(t1, t2) << " ms\n";
    cout << "  Brute Force : " << bfFound << " book(s), " << bfComps << " comparisons, " << fixed << setprecision(3) << Utilities::elapsedMs(t2, t3) << " ms\n\n";
    if (kmpFound > 0) {
        cout << left << setw(7) << "ID" << setw(32) << "Title" << setw(16) << "Genre" << right << setw(8) << "Hits" << setw(10) << "FirstPos\n";
        Utilities::printHorizontalLine(76, '-');
        int show = kmpFound < 30 ? kmpFound : 30;
        for (int i = 0; i < show; i++) {
            const Book* b = catalogue->getBookAt(kmpMatches[i].bookIndex);
            if (b == NULL) continue;
            char tBuf[30]; Utilities::truncateForDisplay(b->title, tBuf, 29);
            cout << left << setw(7) << b->bookId << setw(32) << tBuf << setw(16) << b->genre
                 << right << setw(8) << kmpMatches[i].matchCount << setw(10) << kmpMatches[i].firstPosition << "\n";
        }
        int traceChoice = 0;
        if (Utilities::readIntSafe("\n  Enter Book ID to inspect KMP LPS table (or 0 to skip): ", traceChoice, 0, 9999999) && traceChoice > 0) {
            int bIdx = catalogue->findIndexByIdHash(traceChoice);
            if (bIdx != -1) ExtendedTools::inspectKmpLpsAndMatches(*catalogue->getBookAt(bIdx), keyword);
            else cout << "  Book ID not found.\n";
        }
    }
    delete[] bfMatches; delete[] kmpMatches;
}

void SmartLibraryApp::handleRelatedBookDiscovery() {
    Utilities::printSubHeader("RELATED BOOK DISCOVERY (GRAPH BFS & DFS)");
    if (catalogue->getCount() == 0) { cout << "  Catalogue is empty.\n"; return; }
    int bookId = 0, maxDepth = 2;
    if (!Utilities::readIntSafe("  Enter seed Book ID: ", bookId, 1, 9999999)) return;
    int startIdx = catalogue->findIndexByIdHash(bookId);
    if (startIdx == -1) { cout << "  [Error] Book ID not found.\n"; return; }
    if (!Utilities::readIntSafe("  Discovery depth (1-4): ", maxDepth, 1, 4)) return;

    const Book* seedBook = catalogue->getBookAt(startIdx);
    cout << "\n  Seed Book: [" << seedBook->bookId << "] " << seedBook->title << " (" << seedBook->genre << ")\n";
    const User* activeUser = getActiveUserConst();
    const int* exclIds = (activeUser != NULL) ? activeUser->readBookIds : NULL;
    int exclCount = (activeUser != NULL) ? activeUser->readCount : 0;

    RelatedBookItem* bfsOut = new RelatedBookItem[MAX_RELATED_RESULTS];
    RelatedBookItem* dfsOut = new RelatedBookItem[MAX_RELATED_RESULTS];
    long long bfsOps = 0, dfsOps = 0;
    clock_t t1 = clock(); int bfsCount = GraphTraversal::discoverRelatedBFS(*bookGraph, *catalogue, startIdx, maxDepth, exclIds, exclCount, bfsOut, MAX_RELATED_RESULTS, bfsOps); clock_t t2 = clock();
    int dfsCount = GraphTraversal::traverseDFS(*bookGraph, *catalogue, startIdx, maxDepth, exclIds, exclCount, dfsOut, MAX_RELATED_RESULTS, dfsOps); clock_t t3 = clock();

    cout << "  BFS discovered " << bfsCount << " unread related book(s) (" << bfsOps << " ops, " << fixed << setprecision(3) << Utilities::elapsedMs(t1, t2) << " ms)\n";
    cout << "  DFS explored   " << dfsCount << " unread related book(s) (" << dfsOps << " ops, " << fixed << setprecision(3) << Utilities::elapsedMs(t2, t3) << " ms)\n\n";

    if (bfsCount > 0) {
        cout << left << setw(6) << "Hop" << setw(7) << "ID" << setw(32) << "Title" << setw(16) << "Genre" << right << setw(10) << "Strength" << setw(10) << "Rating\n";
        Utilities::printHorizontalLine(84, '-');
        int show = bfsCount < 25 ? bfsCount : 25;
        for (int i = 0; i < show; i++) {
            const Book* b = catalogue->getBookAt(bfsOut[i].bookIndex);
            if (b == NULL) continue;
            char tBuf[30]; Utilities::truncateForDisplay(b->title, tBuf, 29);
            cout << left << setw(6) << bfsOut[i].depth << setw(7) << b->bookId << setw(32) << tBuf << setw(16) << b->genre
                 << right << setw(10) << bfsOut[i].edgeStrength << fixed << setprecision(1) << setw(10) << b->rating << "\n";
        }
    } else {
        cout << "  No unread related books found via graph within depth " << maxDepth << ".\n";
        int coldIdx[8]; double coldSim[8];
        int coldCount = ContentSimilarityEngine::findSimilarColdStartBooks(*catalogue, startIdx, coldIdx, coldSim, 8);
        if (coldCount > 0) {
            cout << "\n  Content-Based Cold-Start Similar Books (Jaccard Similarity):\n";
            BookModel::printBookRowHeader();
            for (int i = 0; i < coldCount; i++) BookModel::printBookRow(*catalogue->getBookAt(coldIdx[i]));
        }
    }
    int dstId = 0;
    if (Utilities::readIntSafe("\n  Find shortest co-borrowing path to another Book ID (0 to skip): ", dstId, 0, 9999999) && dstId > 0) {
        int dstIdx = catalogue->findIndexByIdHash(dstId);
        if (dstIdx != -1) ExtendedTools::findShortestBookPathBFS(*bookGraph, *catalogue, startIdx, dstIdx);
        else cout << "  Target Book ID not found.\n";
    }
    delete[] dfsOut; delete[] bfsOut;
}

void SmartLibraryApp::handlePersonalizedRecommendations() {
    Utilities::printSubHeader("PERSONALIZED RECOMMENDATION ENGINE");
    User* u = getActiveUser();
    if (u == NULL) {
        cout << "  [Notice] No user logged in. Using Student 1 profile for demonstration.\n";
        u = userManager->getUserById(1);
        if (u == NULL) return;
    }
    int topN = 10;
    if (!Utilities::readIntSafe("  How many Top-N recommendations to display (1-50)? ", topN, 1, 50)) return;
    RecommendationItem* items = new RecommendationItem[MAX_CANDIDATES];
    int count = recEngine.generateRecommendations(*catalogue, *bookGraph, *u, true, items, MAX_CANDIDATES);
    recEngine.printRecommendationsReport(items, count, topN, *u);

    int tune = 0;
    if (Utilities::readIntSafe("\n  Configure scoring weights? (1=Yes, 0=No): ", tune, 0, 1) && tune == 1) {
        double wG, wA, wC, wR, wP;
        cout << "  Weights must sum to 100.0\n";
        if (Utilities::readDoubleSafe("    Genre weight (default 40): ", wG, 0, 100) &&
            Utilities::readDoubleSafe("    Author weight (default 25): ", wA, 0, 100) &&
            Utilities::readDoubleSafe("    Collab weight (default 20): ", wC, 0, 100) &&
            Utilities::readDoubleSafe("    Rating weight (default 10): ", wR, 0, 100) &&
            Utilities::readDoubleSafe("    Popularity weight (default 5): ", wP, 0, 100)) {
            if (recEngine.setWeights(wG, wA, wC, wR, wP)) {
                cout << "  [Success] Weights updated! Recalculating...\n";
                count = recEngine.generateRecommendations(*catalogue, *bookGraph, *u, true, items, MAX_CANDIDATES);
                recEngine.printRecommendationsReport(items, count, topN, *u);
            } else cout << "  [Error] Weights must be non-negative and sum to 100.\n";
        }
    }
    delete[] items;
}

void SmartLibraryApp::handleOptimizedReadingPlanner() {
    Utilities::printSubHeader("OPTIMIZED READING PLANNER (0/1 KNAPSACK DP)");
    User* u = getActiveUser();
    if (u == NULL) {
        cout << "  [Notice] No user logged in. Using Student 1 profile for demonstration.\n";
        u = userManager->getUserById(1);
        if (u == NULL) return;
    }
    int budget = u->availableReadingMinutes;
    cout << "  Current reading time budget: " << budget << " minutes.\n";
    if (!Utilities::readIntSafe("  Enter available reading time in minutes (0-2400): ", budget, 0, 2400)) return;
    RecommendationItem* items = new RecommendationItem[MAX_CANDIDATES];
    int count = recEngine.generateRecommendations(*catalogue, *bookGraph, *u, true, items, MAX_CANDIDATES);
    KnapsackPlan plan = KnapsackDP::solveReadingPlan(items, count, budget);
    KnapsackDP::printKnapsackPlan(plan, items);
    if (count > 0 && budget > 0) ExtendedTools::compareGreedyVsKnapsackDP(items, count, budget);
    delete[] items;
}

void SmartLibraryApp::handleBorrowBook() {
    Utilities::printSubHeader("BORROW A BOOK");
    User* u = getActiveUser();
    if (u == NULL) { cout << "  [Error] Please log in as a Student or Librarian first.\n"; return; }
    int bookId = 0;
    if (!Utilities::readIntSafe("  Enter Book ID to borrow: ", bookId, 1, 9999999)) return;
    int idx = catalogue->findIndexByIdHash(bookId);
    if (idx == -1) { cout << "  [Error] Book ID not found.\n"; return; }
    const Book* b = catalogue->getBookAt(idx);
    if (!b->available) { cout << "  [Error] \"" << b->title << "\" is currently checked out.\n"; return; }
    if (!UserManager::borrowBookToUser(*u, bookId)) { cout << "  [Error] Borrow limit reached (" << MAX_ACTIVE_BORROWS << ") or already borrowed.\n"; return; }
    catalogue->setAvailability(bookId, false);
    catalogue->incrementPopularity(bookId);
    char today[MAX_DATE_LEN]; Utilities::getCurrentDateStr(today, MAX_DATE_LEN);
    borrowHistory->addRecord(u->userId, bookId, today, "-", false, 0);
    rebuildGraph();
    cout << "  [Success] You have borrowed \"" << b->title << "\".\n";
    auditLogger->log(u->username, "BORROW_BOOK", b->title);
}

void SmartLibraryApp::handleReturnBook() {
    Utilities::printSubHeader("RETURN A BOOK");
    User* u = getActiveUser();
    if (u == NULL) { cout << "  [Error] Please log in first.\n"; return; }
    if (u->borrowedCount == 0) { cout << "  You currently have no active borrowed books.\n"; return; }
    cout << "  Your Active Borrows:\n";
    for (int i = 0; i < u->borrowedCount; i++) {
        int bIdx = catalogue->findIndexByIdHash(u->borrowedBookIds[i]);
        const Book* b = (bIdx != -1) ? catalogue->getBookAt(bIdx) : NULL;
        cout << "    - ID " << u->borrowedBookIds[i] << ": " << (b != NULL ? b->title : "Unknown") << "\n";
    }
    int bookId = 0;
    if (!Utilities::readIntSafe("  Enter Book ID to return: ", bookId, 1, 9999999)) return;
    if (!UserManager::returnBookFromUser(*u, bookId)) { cout << "  [Error] You do not have Book ID " << bookId << " checked out.\n"; return; }
    int rating = 0;
    if (!Utilities::readIntSafe("  Rate this book (1-5, or 0 to skip): ", rating, 0, 5)) rating = 0;
    catalogue->setAvailability(bookId, true);
    if (rating >= 1 && rating <= 5) {
        Book* mb = catalogue->getMutableBookAt(catalogue->findIndexByIdHash(bookId));
        if (mb != NULL) mb->rating = (mb->rating * 9.0 + (double)rating) / 10.0;
    }
    char today[MAX_DATE_LEN]; Utilities::getCurrentDateStr(today, MAX_DATE_LEN);
    borrowHistory->markReturned(u->userId, bookId, today, rating);
    renewalTracker->resetOnReturn(u->userId, bookId);
    cout << "  [Success] Book ID " << bookId << " returned. Thank you!\n";
    int nextWaiter = waitlist->dequeueNextUser(bookId);
    if (nextWaiter != -1) {
        const User* nu = userManager->getUserByIdConst(nextWaiter);
        cout << "  [Waitlist Notice] Next queued reader notified: " << (nu != NULL ? nu->fullName : "User") << " (ID " << nextWaiter << ")\n";
    }
    auditLogger->log(u->username, "RETURN_BOOK", "Returned book");
}

void SmartLibraryApp::handleRenewBook() {
    Utilities::printSubHeader("RENEW ACTIVE BOOK LOAN");
    User* u = getActiveUser();
    if (u == NULL) { cout << "  [Error] Please log in first.\n"; return; }
    if (u->borrowedCount == 0) { cout << "  You have no active borrowed books to renew.\n"; return; }
    cout << "  Your Active Borrows:\n";
    for (int i = 0; i < u->borrowedCount; i++) {
        int bIdx = catalogue->findIndexByIdHash(u->borrowedBookIds[i]);
        const Book* b = (bIdx != -1) ? catalogue->getBookAt(bIdx) : NULL;
        cout << "    - ID " << u->borrowedBookIds[i] << ": " << (b != NULL ? b->title : "Unknown") << "\n";
    }
    int bookId = 0;
    if (!Utilities::readIntSafe("  Enter Book ID to renew: ", bookId, 1, 9999999)) return;
    if (!UserManager::hasBorrowedBook(*u, bookId)) { cout << "  [Error] You do not currently have Book ID " << bookId << " borrowed.\n"; return; }
    char msg[128];
    if (renewalTracker->renewLoan(u->userId, bookId, *waitlist, msg, 128)) {
        cout << "  [Success] " << msg << "\n";
        auditLogger->log(u->username, "RENEW_LOAN", msg);
    } else cout << "  [Denied] " << msg << "\n";
}

void SmartLibraryApp::handleViewReadingHistory() {
    const User* u = getActiveUserConst();
    if (u == NULL) { cout << "  [Error] Please log in first.\n"; return; }
    borrowHistory->displayUserRecords(u->userId, *catalogue);
    cout << "\n  Total Distinct Books Read: " << u->readCount << "\n";
}

void SmartLibraryApp::handleEditPreferences() {
    User* u = getActiveUser();
    if (u == NULL) { cout << "  [Error] Please log in first.\n"; return; }
    Utilities::printSubHeader("EDIT READING PREFERENCES");
    cout << "  Current Budget: " << u->availableReadingMinutes << " minutes\n  Favourite Genres : ";
    for (int i = 0; i < u->favGenreCount; i++) cout << (i > 0 ? ", " : "") << u->favGenres[i];
    cout << "\n  Favourite Authors: ";
    for (int i = 0; i < u->favAuthorCount; i++) cout << (i > 0 ? ", " : "") << u->favAuthors[i];
    cout << "\n\n  1. Add Favourite Genre\n  2. Add Favourite Author\n  3. Update Reading Time Budget\n  0. Back\n";
    int ch = 0;
    if (!Utilities::readIntSafe("  Choice: ", ch, 0, 3)) return;
    if (ch == 1) {
        char g[MAX_GENRE_LEN];
        if (Utilities::readLineSafe("  Enter genre name: ", g, MAX_GENRE_LEN, false)) { UserManager::addFavGenre(*u, g); cout << "  [Success] Genre added.\n"; }
    } else if (ch == 2) {
        char a[MAX_AUTHOR_LEN];
        if (Utilities::readLineSafe("  Enter author name: ", a, MAX_AUTHOR_LEN, false)) { UserManager::addFavAuthor(*u, a); cout << "  [Success] Author added.\n"; }
    } else if (ch == 3) {
        int mins = 600;
        if (Utilities::readIntSafe("  New reading budget (60-2400 mins): ", mins, 60, 2400)) { u->availableReadingMinutes = mins; cout << "  [Success] Budget updated.\n"; }
    }
}

void SmartLibraryApp::handleAddBookInteractive() {
    Utilities::printSubHeader("ADD NEW BOOK TO CATALOGUE");
    Book b; BookModel::initEmptyBook(b);
    b.bookId = catalogue->getNextBookId();
    cout << "  Suggested Book ID: " << b.bookId << "\n";
    if (!Utilities::readIntSafe("  Enter Book ID: ", b.bookId, 1, 9999999)) return;
    if (!Utilities::readLineSafe("  Enter ISBN-10 or ISBN-13: ", b.isbn, MAX_ISBN_LEN, false)) return;
    if (!Utilities::readLineSafe("  Enter Title: ", b.title, MAX_TITLE_LEN, false)) return;
    if (!Utilities::readLineSafe("  Enter Author: ", b.author, MAX_AUTHOR_LEN, false)) return;
    if (!Utilities::readLineSafe("  Enter Genre: ", b.genre, MAX_GENRE_LEN, false)) return;
    if (!Utilities::readLineSafe("  Enter Description/Keywords: ", b.description, MAX_DESC_LEN, false)) return;
    if (!Utilities::readDoubleSafe("  Enter Rating (0.0 - 5.0): ", b.rating, 0.0, 5.0)) return;
    if (!Utilities::readIntSafe("  Enter Popularity (borrows >= 0): ", b.popularity, 0, 1000000)) return;
    if (!Utilities::readIntSafe("  Enter Reading Time (minutes, 1-10000): ", b.readingTimeMinutes, 1, 10000)) return;
    b.available = true; b.active = true;
    char err[128];
    if (catalogue->addBook(b, err, 128)) {
        searchEngine->onBookAdded(b); rebuildGraph();
        cout << "  [Success] " << err << "\n"; auditLogger->log("admin", "ADD_BOOK", b.title);
    } else cout << "  [Error] " << err << "\n";
}

void SmartLibraryApp::handleUpdateBookInteractive() {
    Utilities::printSubHeader("UPDATE BOOK DETAILS");
    int bookId = 0;
    if (!Utilities::readIntSafe("  Enter Book ID to update: ", bookId, 1, 9999999)) return;
    int idx = catalogue->findIndexByIdHash(bookId);
    if (idx == -1) { cout << "  [Error] Book ID not found.\n"; return; }
    const Book* existing = catalogue->getBookAt(idx);
    BookModel::printBookDetailed(*existing);
    Book updated = *existing;
    char oldTitle[MAX_TITLE_LEN]; Utilities::safeCopy(oldTitle, existing->title, MAX_TITLE_LEN);
    char buf[MAX_DESC_LEN];
    if (Utilities::readLineSafe("  New Title (Enter to keep current): ", buf, MAX_TITLE_LEN, true) && buf[0] != '\0') Utilities::safeCopy(updated.title, buf, MAX_TITLE_LEN);
    if (Utilities::readLineSafe("  New Author (Enter to keep current): ", buf, MAX_AUTHOR_LEN, true) && buf[0] != '\0') Utilities::safeCopy(updated.author, buf, MAX_AUTHOR_LEN);
    if (Utilities::readLineSafe("  New Genre (Enter to keep current): ", buf, MAX_GENRE_LEN, true) && buf[0] != '\0') Utilities::safeCopy(updated.genre, buf, MAX_GENRE_LEN);
    if (Utilities::readLineSafe("  New Description (Enter to keep current): ", buf, MAX_DESC_LEN, true) && buf[0] != '\0') Utilities::safeCopy(updated.description, buf, MAX_DESC_LEN);
    double newRate = updated.rating; if (Utilities::readDoubleSafe("  New Rating (0.0 - 5.0): ", newRate, 0.0, 5.0)) updated.rating = newRate;
    int newMins = updated.readingTimeMinutes; if (Utilities::readIntSafe("  New Reading Time (1-10000 mins): ", newMins, 1, 10000)) updated.readingTimeMinutes = newMins;
    char err[128];
    if (catalogue->updateBook(bookId, updated, err, 128)) {
        searchEngine->onBookUpdated(oldTitle, updated);
        cout << "  [Success] " << err << "\n"; auditLogger->log("admin", "UPDATE_BOOK", updated.title);
    } else cout << "  [Error] " << err << "\n";
}

void SmartLibraryApp::handleDeleteBookInteractive() {
    Utilities::printSubHeader("DELETE BOOK FROM CATALOGUE");
    int bookId = 0;
    if (!Utilities::readIntSafe("  Enter Book ID to delete: ", bookId, 1, 9999999)) return;
    int idx = catalogue->findIndexByIdHash(bookId);
    if (idx == -1) { cout << "  [Error] Book ID not found.\n"; return; }
    char oldTitle[MAX_TITLE_LEN]; Utilities::safeCopy(oldTitle, catalogue->getBookAt(idx)->title, MAX_TITLE_LEN);
    int confirm = 0;
    cout << "  Confirm deletion of \"" << oldTitle << "\" (1=Yes, 0=No): ";
    if (!Utilities::readIntSafe("", confirm, 0, 1) || confirm == 0) { cout << "  Deletion cancelled.\n"; return; }
    char err[128];
    if (catalogue->deleteBook(bookId, err, 128)) {
        searchEngine->onBookDeleted(oldTitle, bookId); rebuildGraph();
        cout << "  [Success] " << err << "\n"; auditLogger->log("admin", "DELETE_BOOK", oldTitle);
    } else cout << "  [Error] " << err << "\n";
}

void SmartLibraryApp::handleManageAvailability() {
    int bookId = 0, avail = 1;
    if (!Utilities::readIntSafe("  Enter Book ID: ", bookId, 1, 9999999)) return;
    if (!Utilities::readIntSafe("  Set Status (1=Available, 0=Unavailable): ", avail, 0, 1)) return;
    if (catalogue->setAvailability(bookId, avail == 1)) {
        cout << "  [Success] Availability updated.\n";
        auditLogger->log("admin", "SET_AVAILABILITY", avail == 1 ? "Available" : "Unavailable");
    } else cout << "  [Error] Book ID not found.\n";
}

void SmartLibraryApp::handleCataloguePersistence() {
    Utilities::printSubHeader("DATA PERSISTENCE (C-STYLE FILE I/O)");
    cout << "  1. Save Catalogue, Users, History & Config to Disk\n  2. Load Catalogue from CSV File\n  0. Back\n";
    int ch = 0;
    if (!Utilities::readIntSafe("  Choice: ", ch, 0, 2)) return;
    if (ch == 1) {
        bool ok1 = catalogue->saveToFile("catalogue_data.csv");
        bool ok2 = borrowHistory->saveToFile("borrow_history.csv");
        bool ok3 = PersistenceManager::saveUsersToFile("users_data.csv", *userManager);
        bool ok4 = PersistenceManager::saveConfigToFile("library_config.cfg", recEngine.getWeights(), graphThreshold);
        cout << "  Catalogue CSV : " << (ok1 ? "Saved" : "Failed") << "\n  History CSV   : " << (ok2 ? "Saved" : "Failed")
             << "\n  Users CSV     : " << (ok3 ? "Saved" : "Failed") << "\n  Config File   : " << (ok4 ? "Saved" : "Failed") << "\n";
    } else if (ch == 2) {
        char fname[128];
        if (!Utilities::readLineSafe("  Enter CSV filename (e.g., catalogue_data.csv): ", fname, 128, false)) return;
        int invalidRows = 0;
        int loaded = catalogue->loadFromFile(fname, invalidRows);
        if (loaded < 0) cout << "  [Error] Could not open file: " << fname << "\n";
        else {
            searchEngine->syncWithCatalogue(*catalogue); rebuildGraph();
            cout << "  [Success] Loaded " << loaded << " book(s). Skipped " << invalidRows << " invalid/duplicate row(s).\n";
        }
    }
}

void SmartLibraryApp::handleReviewsAndRatings() {
    Utilities::printSubHeader("BOOK REVIEWS & USER RATINGS");
    int bookId = 0;
    if (!Utilities::readIntSafe("  Enter Book ID: ", bookId, 1, 9999999)) return;
    int idx = catalogue->findIndexByIdHash(bookId);
    if (idx == -1) { cout << "  [Error] Book ID not found.\n"; return; }
    reviewManager->displayReviewsForBook(bookId);
    User* u = getActiveUser();
    if (u != NULL) {
        int addChoice = 0;
        if (Utilities::readIntSafe("\n  Submit a review for this book? (1=Yes, 0=No): ", addChoice, 0, 1) && addChoice == 1) {
            int rating = 5; char comment[192];
            if (!Utilities::readIntSafe("  Rating (1-5): ", rating, 1, 5)) return;
            if (!Utilities::readLineSafe("  Review comment: ", comment, 192, false)) return;
            char today[MAX_DATE_LEN]; Utilities::getCurrentDateStr(today, MAX_DATE_LEN);
            if (reviewManager->addReview(bookId, u->userId, u->username, rating, comment, today)) {
                Book* mb = catalogue->getMutableBookAt(idx);
                if (mb != NULL) mb->rating = (mb->rating * 9.0 + (double)rating) / 10.0;
                cout << "  [Success] Review saved!\n";
                auditLogger->log(u->username, "ADD_REVIEW", catalogue->getBookAt(idx)->title);
            }
        }
    }
}

void SmartLibraryApp::handleReadingListBookmarks() {
    User* u = getActiveUser();
    if (u == NULL) { cout << "  [Error] Please log in first.\n"; return; }
    while (true) {
        Utilities::printSubHeader("SAVED READING LIST (BOOKMARKS)");
        cout << "  1. View My Bookmarks\n  2. Add Book to Reading List\n  3. Remove Book from Reading List\n  0. Back\n";
        int ch = 0;
        if (!Utilities::readIntSafe("  Choice: ", ch, 0, 3) || ch == 0) return;
        if (ch == 1) readingListManager->displayBookmarks(u->userId, *catalogue);
        else if (ch == 2) {
            int bid = 0;
            if (Utilities::readIntSafe("  Enter Book ID to bookmark: ", bid, 1, 9999999)) {
                if (catalogue->findIndexByIdHash(bid) == -1) cout << "  [Error] Book ID not found.\n";
                else if (readingListManager->addBookmark(u->userId, bid)) cout << "  [Success] Bookmarked!\n";
                else cout << "  [Error] Bookmark list is full.\n";
            }
        } else if (ch == 3) {
            int bid = 0;
            if (Utilities::readIntSafe("  Enter Book ID to remove: ", bid, 1, 9999999)) {
                if (readingListManager->removeBookmark(u->userId, bid)) cout << "  [Success] Removed from bookmarks.\n";
                else cout << "  [Error] Book ID not in your bookmarks.\n";
            }
        }
    }
}

void SmartLibraryApp::handleWaitlistReservation() {
    Utilities::printSubHeader("BOOK RESERVATION WAITLIST (FIFO QUEUE)");
    int bookId = 0;
    if (!Utilities::readIntSafe("  Enter Book ID: ", bookId, 1, 9999999)) return;
    int idx = catalogue->findIndexByIdHash(bookId);
    if (idx == -1) { cout << "  [Error] Book ID not found.\n"; return; }
    waitlist->displayBookWaitlist(bookId, *userManager);
    User* u = getActiveUser();
    if (u != NULL && !catalogue->getBookAt(idx)->available) {
        int join = 0;
        if (Utilities::readIntSafe("  Book is checked out. Join waitlist? (1=Yes, 0=No): ", join, 0, 1) && join == 1) {
            if (waitlist->enqueueReservation(bookId, u->userId)) {
                cout << "  [Success] Added to waitlist at position #" << waitlist->getWaitlistLength(bookId) << ".\n";
            } else cout << "  [Error] Already in waitlist or queue full.\n";
        }
    }
}

void SmartLibraryApp::handleFuzzyAndMultiKeywordSearch() {
    Utilities::printSubHeader("FUZZY TITLE & MULTI-KEYWORD KMP SEARCH");
    cout << "  1. Fuzzy Title Search ('Did you mean?' via Levenshtein Edit Distance DP)\n"
         << "  2. Multi-Keyword AND/OR Search (KMP)\n  3. KMP Context Snippet Highlighter\n  0. Back\n";
    int ch = 0;
    if (!Utilities::readIntSafe("  Choice: ", ch, 0, 3) || ch == 0) return;
    if (ch == 1) {
        char q[MAX_TITLE_LEN]; int maxDist = 4;
        if (!Utilities::readLineSafe("  Enter approximate title: ", q, MAX_TITLE_LEN, false)) return;
        if (!Utilities::readIntSafe("  Max edit distance (1-10): ", maxDist, 1, 10)) return;
        int idxOut[20], distOut[20];
        int found = FuzzyAndMultiSearch::findClosestTitles(*catalogue, q, maxDist, idxOut, distOut, 20);
        if (found == 0) cout << "  No titles found within edit distance " << maxDist << ".\n";
        else {
            cout << "  Closest Matches:\n\n"; BookModel::printBookRowHeader();
            for (int i = 0; i < found; i++) BookModel::printBookRow(*catalogue->getBookAt(idxOut[i]));
        }
    } else if (ch == 2) {
        char q[256]; int mode = 1;
        if (!Utilities::readLineSafe("  Enter space-separated keywords: ", q, 256, false)) return;
        if (!Utilities::readIntSafe("  Match mode (1=ALL keywords AND, 0=ANY keyword OR): ", mode, 0, 1)) return;
        SearchMatch* mOut = new SearchMatch[MAX_SEARCH_RESULTS]; long long comps = 0;
        int found = FuzzyAndMultiSearch::multiKeywordSearchKMP(*catalogue, q, mode == 1, mOut, MAX_SEARCH_RESULTS, comps);
        cout << "  Found " << found << " book(s) (" << comps << " KMP comparisons):\n\n";
        if (found > 0) {
            BookModel::printBookRowHeader();
            int show = found < 25 ? found : 25;
            for (int i = 0; i < show; i++) BookModel::printBookRow(*catalogue->getBookAt(mOut[i].bookIndex));
        }
        delete[] mOut;
    } else if (ch == 3) {
        char kw[64];
        if (!Utilities::readLineSafe("  Enter keyword to highlight: ", kw, 64, false)) return;
        SnippetHighlighter::displayHighlightedKmpMatches(*catalogue, kw, 15);
    }
}

void SmartLibraryApp::handleBounded2DKnapsackAndSchedule() {
    Utilities::printSubHeader("2D KNAPSACK (TIME + BOOK LIMIT) & MULTI-DAY SCHEDULE");
    User* u = getActiveUser();
    if (u == NULL) { u = userManager->getUserById(1); if (u == NULL) return; }
    int budget = 600, maxBooks = 3, dailyMins = 60;
    if (!Utilities::readIntSafe("  Total time budget (60-600 mins): ", budget, 60, 600)) return;
    if (!Utilities::readIntSafe("  Maximum number of books (1-10): ", maxBooks, 1, 10)) return;
    if (!Utilities::readIntSafe("  Daily reading pace (15-240 mins/day): ", dailyMins, 15, 240)) return;

    RecommendationItem* items = new RecommendationItem[MAX_CANDIDATES];
    int count = recEngine.generateRecommendations(*catalogue, *bookGraph, *u, true, items, MAX_CANDIDATES);
    TwoDimensionalKnapsack::BoundedPlan bp = TwoDimensionalKnapsack::solveWithBookLimit(items, count, budget, maxBooks);
    cout << "\n  2D Knapsack Result: Selected " << bp.selectedCount << " book(s), "
         << bp.totalTime << " mins used, " << bp.unusedTime << " mins unused, "
         << "Score = " << fixed << setprecision(2) << bp.totalScore << " (" << bp.statesEvaluated << " DP states)\n";
    if (bp.selectedCount > 0) {
        KnapsackPlan simPlan; simPlan.selectedCount = bp.selectedCount;
        for (int i = 0; i < bp.selectedCount; i++) simPlan.selectedIndices[i] = bp.selectedIndices[i];
        simPlan.totalReadingTime = bp.totalTime; simPlan.capacityMinutes = budget;
        simPlan.unusedMinutes = bp.unusedTime; simPlan.totalRecommendationValue = bp.totalScore; simPlan.valid = true;
        OptimizationSimulator::simulateMultiDaySchedule(simPlan, items, dailyMins);
    }
    delete[] items;
}

void SmartLibraryApp::runStudentMenu() {
    while (true) {
        Utilities::printSectionHeader("STUDENT PORTAL MENU");
        printSessionBanner();
        cout << "  1. Search Books\n  2. Title Autocomplete (Trie)\n  3. Keyword Search (KMP vs Brute Force)\n"
             << "  4. Fuzzy Title & Multi-Keyword KMP Search\n  5. Discover Related Books (Graph BFS/DFS)\n"
             << "  6. View Personalized Recommendations\n  7. Set Reading Preferences & Budget\n  8. Borrow Book\n"
             << "  9. Return Book\n 10. View Reading History\n 11. Generate Optimized Reading Plan (Knapsack DP)\n"
             << " 12. 2D Bounded Plan & Multi-Day Schedule Simulator\n 13. Saved Reading List (Bookmarks)\n"
             << " 14. Book Reviews & Ratings\n 15. Reservation Waitlist (FIFO Queue)\n"
             << " 16. Reading Goal Progress & Similar Readers\n 17. Renew Active Book Loan\n  0. Return to Main Menu\n";
        int ch = 0;
        if (!Utilities::readIntSafe("  Enter choice: ", ch, 0, 17) || ch == 0) return;
        switch (ch) {
            case 1: handleSearchBooks(); break;
            case 2: handleTitleAutocomplete(); break;
            case 3: handleKeywordSearch(); break;
            case 4: handleFuzzyAndMultiKeywordSearch(); break;
            case 5: handleRelatedBookDiscovery(); break;
            case 6: handlePersonalizedRecommendations(); break;
            case 7: handleEditPreferences(); break;
            case 8: handleBorrowBook(); break;
            case 9: handleReturnBook(); break;
            case 10: handleViewReadingHistory(); break;
            case 11: handleOptimizedReadingPlanner(); break;
            case 12: handleBounded2DKnapsackAndSchedule(); break;
            case 13: handleReadingListBookmarks(); break;
            case 14: handleReviewsAndRatings(); break;
            case 15: handleWaitlistReservation(); break;
            case 16: {
                User* u = getActiveUser();
                if (u != NULL) {
                    ReadingVelocityAnalyzer::analyzeUserReadingProfile(*u, *catalogue, *borrowHistory);
                    CollaborativeUserMatcher::displaySimilarReaders(*u, *userManager, 5);
                }
                break;
            }
            case 17: handleRenewBook(); break;
        }
    }
}

void SmartLibraryApp::runLibrarianMenu() {
    while (true) {
        Utilities::printSectionHeader("LIBRARIAN / ADMIN PORTAL MENU");
        printSessionBanner();
        cout << "  1. Add New Book\n  2. Update Book Details\n  3. Delete Book\n  4. Display Full Catalogue\n"
             << "  5. Manage Book Availability\n  6. View All Borrowing Records\n  7. Overdue & Late-Fee Report\n"
             << "  8. Generate Catalogue, Genre, Author & Graph Reports\n  9. Graph Communities, Cycle Inspector & DOT Export\n"
             << " 10. Save / Load Data Files\n 11. Verify Cross-Module Data Integrity\n 12. View System Audit Log\n  0. Return to Main Menu\n";
        int ch = 0;
        if (!Utilities::readIntSafe("  Enter choice: ", ch, 0, 12) || ch == 0) return;
        switch (ch) {
            case 1: handleAddBookInteractive(); break;
            case 2: handleUpdateBookInteractive(); break;
            case 3: handleDeleteBookInteractive(); break;
            case 4: catalogue->displayAll(25); break;
            case 5: handleManageAvailability(); break;
            case 6: borrowHistory->displayUserRecords(0, *catalogue); break;
            case 7: {
                char refDate[MAX_DATE_LEN]; Utilities::getCurrentDateStr(refDate, MAX_DATE_LEN);
                LoanPolicyManager::generateOverdueReport(*borrowHistory, *catalogue, refDate, 14);
                break;
            }
            case 8:
                catalogue->displayStatistics(); GenreTaxonomy::displayCategoryBreakdown(*catalogue);
                CatalogueDiagnostics::generateGenreReport(*catalogue); CatalogueDiagnostics::generateAuthorLeaderboard(*catalogue, 12);
                bookGraph->printStatistics(); LibraryAnalytics::displayReadingTimeHistogram(*catalogue);
                LibraryAnalytics::displayTopHubBooks(*catalogue, *bookGraph, 10);
                break;
            case 9:
                GraphCommunityAnalyzer::displayConnectedCommunities(*bookGraph, *catalogue);
                GraphCommunityAnalyzer::findAndPrintSampleCycle(*bookGraph, *catalogue);
                GraphCentralityAnalyzer::analyzeTwoHopReachability(*bookGraph, *catalogue, 10);
                if (GraphCommunityAnalyzer::exportGraphDotFile(*bookGraph, *catalogue, "book_graph.dot")) {
                    cout << "  [Saved] Graph exported to book_graph.dot\n";
                }
                break;
            case 10: handleCataloguePersistence(); break;
            case 11:
                HashTableRehasher::performCleanRehash(*catalogue);
                LibraryDataValidator::verifySystemIntegrity(*catalogue, *searchEngine, *bookGraph, *borrowHistory, true);
                break;
            case 12: auditLogger->displayRecent(30); break;
        }
    }
}

void SmartLibraryApp::runPerformanceMenu() {
    while (true) {
        Utilities::printSectionHeader("ALGORITHM PERFORMANCE LABORATORY");
        cout << "  1. Compare Linear Search vs Hash Table (Linear Probing)\n  2. Compare Brute Force vs KMP String Matching\n"
             << "  3. Compare BFS vs DFS Graph Traversal\n  4. Compare Merge Sort vs Quick Sort (Scaling 100..10000)\n"
             << "  5. Compare Merge Sort vs Quick Sort (Input Distributions)\n  6. Run 0/1 Knapsack DP Scalability Experiments\n"
             << "  7. Run Weight Sensitivity Analysis\n  8. Run Complete Benchmark Suite (All + Export CSV)\n"
             << "  9. Run All Unit, Extended & Integration Tests\n 10. Run Stress Tests (10,000 Books, 5,000-Vertex Graph, 5,000 Sort)\n"
             << " 11. Run Guided DAA Viva Demonstration\n 12. Educational Step Tracer (Hash Probe, MergeSort, Knapsack DP)\n"
             << "  0. Return to Main Menu\n";
        int ch = 0;
        if (!Utilities::readIntSafe("  Enter choice: ", ch, 0, 12) || ch == 0) return;
        BenchmarkMetrics buf[16]; int cnt = 0;
        switch (ch) {
            case 1: PerformanceLab::runSearchComparisonExperiment(buf, cnt); break;
            case 2: PerformanceLab::runStringMatchingExperiment(buf, cnt); break;
            case 3: PerformanceLab::runGraphTraversalExperiment(buf, cnt); break;
            case 4: PerformanceLab::runSortingComparisonExperiment(buf, cnt); break;
            case 5: SortingDistributionAnalyzer::compareInputDistributions(2000); break;
            case 6: PerformanceLab::runKnapsackExperiment(); break;
            case 7: {
                User* u = getActiveUser(); if (u == NULL) u = userManager->getUserById(1);
                if (u != NULL) OptimizationSimulator::runWeightSensitivityAnalysis(*catalogue, *bookGraph, *u);
                break;
            }
            case 8: PerformanceLab::runCompleteLaboratorySuite(); break;
            case 9:
                IntegrationTests::runCompleteTestSuite(); FuzzyAndMultiSearch::runExtendedSearchTests();
                LibraryDataValidator::runExtendedModuleTests(); FinalComprehensiveTests::runAllFinalTests();
                AlgorithmicStepTracer::runSection10ITests();
                break;
            case 10:
                CatalogueDiagnostics::runStressTests(); GraphCommunityAnalyzer::runGraphStressTests();
                OptimizationSimulator::runOptimizationStressTests();
                break;
            case 11: GuidedDemoRunner::runCompleteVivaDemo(); break;
            case 12:
                AlgorithmicStepTracer::traceHashProbingSequence(*catalogue, 1032);
                AlgorithmicStepTracer::traceMiniMergeSort(); AlgorithmicStepTracer::traceMiniKnapsackTable();
                break;
        }
    }
}

void SmartLibraryApp::runComplexityMenu() {
    while (true) {
        Utilities::printSectionHeader("ALGORITHM COMPLEXITY & PSEUDOCODE EXPLORER");
        ComplexityReference::displaySummaryMatrix();
        cout << "\n  Enter Algorithm ID (1-10) to view pseudocode & detailed analysis, or 0 to go back: ";
        int id = 0;
        if (!Utilities::readIntSafe("", id, 0, 10) || id == 0) return;
        ComplexityReference::displayDetailedSpec(id);
    }
}

void SmartLibraryApp::handleSystemStatistics() {
    Utilities::printSectionHeader("SYSTEM-WIDE STATISTICS & HEALTH");
    catalogue->displayStatistics();
    HashDiagnostics::analyzeProbingDistribution(*catalogue);
    searchEngine->getTrieConst().printStatistics();
    bookGraph->printStatistics();
    LibraryAnalytics::displayReadingTimeHistogram(*catalogue);
    LibraryAnalytics::displayTopHubBooks(*catalogue, *bookGraph, 8);
    cout << "\n  Registered Users  : " << userManager->getCount() << "\n"
         << "  Borrow Records    : " << borrowHistory->getCount() << "\n"
         << "  Book Reviews      : " << reviewManager->getCount() << "\n"
         << "  Audit Log Entries : " << auditLogger->getCount() << "\n";
}

SmartLibraryApp::SmartLibraryApp() {
    catalogue = new Catalogue(MAX_BOOKS, HASH_TABLE_SIZE);
    searchEngine = new SearchEngine();
    borrowHistory = new BorrowHistory(MAX_BORROW_RECORDS);
    bookGraph = new BookGraph(MAX_GRAPH_VERTICES, MAX_GRAPH_EDGES);
    userManager = new UserManager(MAX_USERS);
    auditLogger = new AuditLogger();
    reviewManager = new ReviewManager(2000);
    readingListManager = new ReadingListManager(MAX_USERS);
    waitlist = new ReservationWaitlist(500);
    wordIndexer = new TrieWordIndexer();
    renewalTracker = new LoanRenewalTracker();
    currentUserId = 0; currentRole = ROLE_GUEST; graphThreshold = 2;

    catalogue->seedDefaultCatalogue();
    searchEngine->syncWithCatalogue(*catalogue);
    wordIndexer->indexCatalogueWords(*catalogue);
    borrowHistory->seedDefaultHistory();
    rebuildGraph();
    userManager->seedDefaultUsers();
    reviewManager->seedDefaultReviews();
    auditLogger->log("system", "STARTUP", "Initialized 60 seed books, graph, reviews, and default users");
}

SmartLibraryApp::~SmartLibraryApp() {
    delete renewalTracker; delete wordIndexer; delete waitlist; delete readingListManager;
    delete reviewManager; delete auditLogger; delete userManager; delete bookGraph;
    delete borrowHistory; delete searchEngine; delete catalogue;
}

void SmartLibraryApp::run() {
    while (true) {
        Utilities::printSectionHeader("SMART LIBRARY BOOK DISCOVERY & RECOMMENDATION ENGINE");
        printSessionBanner();
        cout << "\n   1. Student/User Login            10. Optimized Reading Planner (Knapsack)\n"
             << "   2. Register New User             11. Borrow Book\n"
             << "   3. Librarian/Admin Login         12. Return Book\n"
             << "   4. Browse All Books              13. View Reading History\n"
             << "   5. Search Books                  14. Catalogue Management\n"
             << "   6. Title Autocomplete (Trie)     15. Algorithm Performance Laboratory\n"
             << "   7. Keyword Search (KMP/Brute)    16. Algorithm Complexity Information\n"
             << "   8. Related Book Discovery (BFS)  17. System Statistics\n"
             << "   9. Personalized Recommendations  18. Exit\n\n";

        int choice = 0;
        if (!Utilities::readIntSafe("  Select Main Menu Option (1-18): ", choice, 1, 18)) break;
        if (choice == 18) {
            cout << "\n  Thank you for using Smart Library Book Discovery & Recommendation Engine.\n";
            break;
        }
        switch (choice) {
            case 1: handleLogin(ROLE_STUDENT); break;
            case 2: handleRegisterUser(); break;
            case 3: handleLogin(ROLE_LIBRARIAN); break;
            case 4: handleBrowseBooks(); break;
            case 5: handleSearchBooks(); break;
            case 6: handleTitleAutocomplete(); break;
            case 7: handleKeywordSearch(); break;
            case 8: handleRelatedBookDiscovery(); break;
            case 9: handlePersonalizedRecommendations(); break;
            case 10: handleOptimizedReadingPlanner(); break;
            case 11: handleBorrowBook(); break;
            case 12: handleReturnBook(); break;
            case 13: handleViewReadingHistory(); break;
            case 14:
                if (currentRole == ROLE_LIBRARIAN) runLibrarianMenu();
                else { cout << "  [Access] Librarian login required for full management. Logging in...\n"; handleLogin(ROLE_LIBRARIAN); }
                break;
            case 15: runPerformanceMenu(); break;
            case 16: runComplexityMenu(); break;
            case 17: handleSystemStatistics(); break;
        }
    }
}
