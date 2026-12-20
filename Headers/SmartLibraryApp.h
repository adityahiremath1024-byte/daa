#ifndef SMART_LIBRARY_APP_H
#define SMART_LIBRARY_APP_H

#include "Models.h"
#include "Utilities.h"
#include "Catalogue.h"
#include "SearchEngine.h"
#include "BookGraph.h"
#include "Recommendation.h"
#include "ExtendedModules.h"

class SmartLibraryApp {
private:
    Catalogue* catalogue;
    SearchEngine* searchEngine;
    BorrowHistory* borrowHistory;
    BookGraph* bookGraph;
    UserManager* userManager;
    RecommendationEngine recEngine;
    AuditLogger* auditLogger;
    ReviewManager* reviewManager;
    ReadingListManager* readingListManager;
    ReservationWaitlist* waitlist;
    TrieWordIndexer* wordIndexer;
    LoanRenewalTracker* renewalTracker;

    int currentUserId;
    UserRole currentRole;
    int graphThreshold;

    void rebuildGraph();
    const User* getActiveUserConst() const;
    User* getActiveUser();
    void printSessionBanner() const;

    void handleLogin(UserRole targetRole);
    void handleRegisterUser();
    void handleBrowseBooks();
    void handleSearchBooks();
    void handleTitleAutocomplete();
    void handleKeywordSearch();
    void handleRelatedBookDiscovery();
    void handlePersonalizedRecommendations();
    void handleOptimizedReadingPlanner();
    void handleBorrowBook();
    void handleReturnBook();
    void handleRenewBook();
    void handleViewReadingHistory();
    void handleEditPreferences();
    void handleAddBookInteractive();
    void handleUpdateBookInteractive();
    void handleDeleteBookInteractive();
    void handleManageAvailability();
    void handleCataloguePersistence();
    void handleReviewsAndRatings();
    void handleReadingListBookmarks();
    void handleWaitlistReservation();
    void handleFuzzyAndMultiKeywordSearch();
    void handleBounded2DKnapsackAndSchedule();

    void runStudentMenu();
    void runLibrarianMenu();
    void runPerformanceMenu();
    void runComplexityMenu();
    void handleSystemStatistics();

public:
    SmartLibraryApp();
    ~SmartLibraryApp();
    void run();
};

#endif // SMART_LIBRARY_APP_H
