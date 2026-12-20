#include "Headers/SmartLibraryApp.h"
#include "Headers/PerformanceLab.h"
#include "Headers/DiagnosticsAndTests.h"
#include <cstring>

int main(int argc, char* argv[]) {
    if (argc > 1 && strcmp(argv[1], "--test") == 0) {
        IntegrationTests::runCompleteTestSuite();
        FuzzyAndMultiSearch::runExtendedSearchTests();
        LibraryDataValidator::runExtendedModuleTests();
        FinalComprehensiveTests::runAllFinalTests();
        AlgorithmicStepTracer::runSection10ITests();
        CatalogueDiagnostics::runStressTests();
        GraphCommunityAnalyzer::runGraphStressTests();
        OptimizationSimulator::runOptimizationStressTests();
        return 0;
    }
    if (argc > 1 && strcmp(argv[1], "--bench") == 0) {
        PerformanceLab::runCompleteLaboratorySuite();
        return 0;
    }
    if (argc > 1 && strcmp(argv[1], "--demo") == 0) {
        GuidedDemoRunner::runCompleteVivaDemo();
        return 0;
    }

    SmartLibraryApp* app = new SmartLibraryApp();
    app->run();
    delete app;
    return 0;
}
