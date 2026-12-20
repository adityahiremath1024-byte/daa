#ifndef DIAGNOSTICS_AND_TESTS_H
#define DIAGNOSTICS_AND_TESTS_H

#include "Models.h"
#include "Catalogue.h"
#include "SearchEngine.h"
#include "BookGraph.h"
#include "Recommendation.h"

namespace ExtendedTools {
void inspectKmpLpsAndMatches(const Book& book, const char* pattern);
void findShortestBookPathBFS(const BookGraph& graph, const Catalogue& cat, int srcIdx, int dstIdx);
void compareGreedyVsKnapsackDP(const RecommendationItem* candidates, int candCount, int budgetMinutes);
void advancedMultiCriteriaFilter(const Catalogue& cat, const char* genreFilter,
                                 double minRating, int maxReadingMins, bool onlyAvailable, SortCriterion sortBy);
}

namespace CatalogueDiagnostics {
void generateGenreReport(const Catalogue& cat);
void generateAuthorLeaderboard(const Catalogue& cat, int topN);
bool exportDetailedCatalogueReport(const Catalogue& cat, const char* filename);
TestStats runStressTests();
}

namespace FuzzyAndMultiSearch {
int computeLevenshteinDistance(const char* s1, const char* s2);
int findClosestTitles(const Catalogue& cat, const char* query, int maxDist, int* outBookIndices, int* outDistances, int maxOut);
int multiKeywordSearchKMP(const Catalogue& cat, const char* queryLine, bool requireAllTokens,
                          SearchMatch* outMatches, int maxMatches, long long& totalComparisons);
TestStats runExtendedSearchTests();
}

namespace GraphCommunityAnalyzer {
void displayConnectedCommunities(const BookGraph& graph, const Catalogue& cat);
bool findAndPrintSampleCycle(const BookGraph& graph, const Catalogue& cat);
bool exportGraphDotFile(const BookGraph& graph, const Catalogue& cat, const char* filename);
TestStats runGraphStressTests();
}

namespace OptimizationSimulator {
void simulateMultiDaySchedule(const KnapsackPlan& plan, const RecommendationItem* candidates, int dailyBudgetMinutes);
void runWeightSensitivityAnalysis(Catalogue& cat, const BookGraph& graph, const User& user);
TestStats runOptimizationStressTests();
}

namespace HashDiagnostics {
void analyzeProbingDistribution(Catalogue& cat);
}

namespace SnippetHighlighter {
void extractMatchSnippet(const char* text, int matchPos, int patternLen, char* outSnippet, int maxSnippetLen);
void displayHighlightedKmpMatches(const Catalogue& cat, const char* keyword, int maxBooksToShow);
}

namespace TwoDimensionalKnapsack {
struct BoundedPlan {
    int selectedIndices[MAX_KNAPSACK_ITEMS];
    int selectedCount;
    int totalTime;
    int unusedTime;
    double totalScore;
    long long statesEvaluated;
    bool valid;
};
BoundedPlan solveWithBookLimit(const RecommendationItem* candidates, int candCount, int maxMinutes, int maxBooks);
}

namespace GraphCentralityAnalyzer {
void analyzeTwoHopReachability(const BookGraph& graph, const Catalogue& cat, int topN);
}

namespace SortingDistributionAnalyzer {
void compareInputDistributions(int n);
}

namespace LibraryDataValidator {
bool verifySystemIntegrity(Catalogue& cat, const SearchEngine& se, const BookGraph& graph, const BorrowHistory& history, bool verbose);
TestStats runExtendedModuleTests();
}

namespace GuidedDemoRunner {
void runCompleteVivaDemo();
}

namespace HashTableRehasher {
void performCleanRehash(Catalogue& cat);
}

namespace FinalComprehensiveTests {
TestStats runAllFinalTests();
}

namespace AlgorithmicStepTracer {
void traceHashProbingSequence(Catalogue& cat, int bookId);
void traceMiniKnapsackTable();
void traceMiniMergeSort();
TestStats runSection10ITests();
}

#endif // DIAGNOSTICS_AND_TESTS_H
