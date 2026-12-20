#ifndef PERFORMANCE_LAB_H
#define PERFORMANCE_LAB_H

#include "Models.h"
#include "Catalogue.h"
#include "BookGraph.h"
#include "Recommendation.h"

namespace PerformanceLab {
void generateSyntheticCatalogue(Catalogue& cat, int targetCount, unsigned int seed);
void generateSyntheticGraph(BookGraph& graph, int numVertices, int avgDegree, unsigned int seed);
void generateSyntheticRecommendations(RecommendationItem* items, int count, unsigned int seed);
void runSearchComparisonExperiment(BenchmarkMetrics* results, int& resultCount);
void runStringMatchingExperiment(BenchmarkMetrics* results, int& resultCount);
void runGraphTraversalExperiment(BenchmarkMetrics* results, int& resultCount);
void runSortingComparisonExperiment(BenchmarkMetrics* results, int& resultCount);
void runKnapsackExperiment();
bool exportBenchmarkCsv(const char* filename, const BenchmarkMetrics* allMetrics, int totalRows);
void runCompleteLaboratorySuite();
}

namespace ComplexityReference {
void displaySummaryMatrix();
void displayDetailedSpec(int specId);
}

namespace LibraryAnalytics {
void displayReadingTimeHistogram(const Catalogue& cat);
void displayTopHubBooks(const Catalogue& cat, const BookGraph& graph, int topN);
}

namespace IntegrationTests {
TestStats runIntegrationTests();
void runCompleteTestSuite();
}

#endif // PERFORMANCE_LAB_H
