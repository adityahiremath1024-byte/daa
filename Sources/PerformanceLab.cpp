#include "../Headers/PerformanceLab.h"
#include "../Headers/SearchEngine.h"
#include "../Headers/Utilities.h"
#include <iostream>
#include <iomanip>
#include <cstdio>
#include <ctime>

using namespace std;

namespace PerformanceLab {

static const char* BENCH_GENRES[] = {
    "Algorithms", "Systems", "AI", "Databases", "Software Engineering",
    "Networking", "Mathematics", "Science", "History", "Literature"
};

static const char* BENCH_AUTHORS[] = {
    "Thomas Cormen", "Donald Knuth", "Robert Sedgewick", "Martin Kleppmann",
    "Dennis Ritchie", "Bjarne Stroustrup", "Stuart Russell", "Ian Goodfellow",
    "Andrew Hunt", "George Orwell", "Carl Sagan", "Jon Kleinberg"
};

static const char* BENCH_TOPICS[] = {
    "graph traversal dynamic programming sorting hashing trees",
    "distributed systems consensus replication partitioning storage",
    "neural networks backpropagation optimization gradient descent",
    "operating systems concurrency scheduling virtual memory threads",
    "compiler design lexical analysis parsing syntax optimization",
    "relational algebra indexing transactions recovery isolation"
};

void generateSyntheticCatalogue(Catalogue& cat, int targetCount, unsigned int seed) {
    cat.clearAll();
    int limit = targetCount <= cat.getCapacity() ? targetCount : cat.getCapacity();
    unsigned int rng = seed;
    char err[128];

    for (int i = 0; i < limit; i++) {
        Book b;
        BookModel::initEmptyBook(b);
        b.bookId = 10000 + i + 1;
        char prefix12[16];
        sprintf(prefix12, "978%09d", 100000000 + i);
        Utilities::computeIsbn13CheckDigit(prefix12, b.isbn);

        int gIdx = (int)(Utilities::nextRand(rng) % 10);
        int aIdx = (int)(Utilities::nextRand(rng) % 12);
        int tIdx = (int)(Utilities::nextRand(rng) % 6);

        sprintf(b.title, "%s Handbook Vol %d", BENCH_GENRES[gIdx], i + 1);
        Utilities::safeCopy(b.author, BENCH_AUTHORS[aIdx], MAX_AUTHOR_LEN);
        Utilities::safeCopy(b.genre, BENCH_GENRES[gIdx], MAX_GENRE_LEN);
        sprintf(b.description, "Study of %s and advanced %s concepts edition %d",
                BENCH_TOPICS[tIdx], BENCH_GENRES[gIdx], (i % 5) + 1);

        b.rating = 3.0 + (double)(Utilities::nextRand(rng) % 21) * 0.1;
        b.popularity = 10 + (int)(Utilities::nextRand(rng) % 300);
        b.readingTimeMinutes = 90 + (int)(Utilities::nextRand(rng) % 600);
        b.available = (Utilities::nextRand(rng) % 10) != 0;
        b.active = true;
        cat.addBook(b, err, 128);
    }
}

void generateSyntheticGraph(BookGraph& graph, int numVertices, int avgDegree, unsigned int seed) {
    graph.reset(numVertices, 1);
    if (numVertices <= 1 || avgDegree <= 0) return;
    unsigned int rng = seed;
    int targetEdges = (numVertices * avgDegree) / 2;
    int attempts = 0, maxAttempts = targetEdges * 4 + 100;
    while (graph.getUndirectedEdgeCount() < targetEdges && attempts < maxAttempts) {
        attempts++;
        int u = (int)(Utilities::nextRand(rng) % (unsigned int)numVertices);
        int v = (int)(Utilities::nextRand(rng) % (unsigned int)numVertices);
        if (u != v) {
            int w = 1 + (int)(Utilities::nextRand(rng) % 5);
            graph.addUndirectedEdge(u, v, w);
        }
    }
}

void generateSyntheticRecommendations(RecommendationItem* items, int count, unsigned int seed) {
    unsigned int rng = seed;
    for (int i = 0; i < count; i++) {
        items[i].bookIndex = i;
        items[i].bookId = 10000 + i + 1;
        items[i].genreScore = (double)(Utilities::nextRand(rng) % 41);
        items[i].authorScore = (double)(Utilities::nextRand(rng) % 26);
        items[i].collabScore = (double)(Utilities::nextRand(rng) % 21);
        items[i].ratingScore = (double)(Utilities::nextRand(rng) % 11);
        items[i].popularityScore = (double)(Utilities::nextRand(rng) % 6);
        items[i].totalScore = items[i].genreScore + items[i].authorScore +
                              items[i].collabScore + items[i].ratingScore + items[i].popularityScore;
        items[i].rating = 3.0 + (double)(Utilities::nextRand(rng) % 21) * 0.1;
        items[i].popularity = 1 + (int)(Utilities::nextRand(rng) % 500);
        items[i].readingTimeMinutes = 60 + (int)(Utilities::nextRand(rng) % 480);
        sprintf(items[i].title, "Synthetic Book %05d", i + 1);
        Utilities::safeCopy(items[i].author, BENCH_AUTHORS[i % 12], MAX_AUTHOR_LEN);
        Utilities::safeCopy(items[i].genre, BENCH_GENRES[i % 10], MAX_GENRE_LEN);
        items[i].explanation[0] = '\0';
    }
}

void runSearchComparisonExperiment(BenchmarkMetrics* results, int& resultCount) {
    Utilities::printSubHeader("EXPERIMENT 1: LINEAR SEARCH vs HASH TABLE (LINEAR PROBING)");
    const int sizes[] = { 100, 500, 1000, 5000, 10000 };
    const int numSizes = 5, queriesPerTrial = 200, trials = 5;
    resultCount = 0;
    Catalogue* benchCat = new Catalogue(10500, 24593);

    cout << left << setw(9) << "Size(N)" << right << setw(14) << "Linear(ms)"
         << setw(14) << "Hash(ms)" << setw(14) << "Lin Comps"
         << setw(14) << "Hash Probes" << setw(12) << "Speedup\n";
    Utilities::printHorizontalLine(78, '-');

    for (int s = 0; s < numSizes; s++) {
        int n = sizes[s];
        generateSyntheticCatalogue(*benchCat, n, 42u + (unsigned int)s);
        double totalLinMs = 0.0, totalHashMs = 0.0;
        long long totalLinComps = 0, totalHashProbes = 0;

        for (int t = 0; t < trials; t++) {
            unsigned int rng = 1000u + (unsigned int)(t * 37 + s);
            int queryIds[queriesPerTrial];
            for (int q = 0; q < queriesPerTrial; q++) {
                queryIds[q] = (q % 5 == 0) ? (999999 + q) : (10000 + (int)(Utilities::nextRand(rng) % (unsigned int)n) + 1);
            }
            clock_t t1 = clock();
            for (int q = 0; q < queriesPerTrial; q++) { long long c = 0; benchCat->findIndexByIdLinear(queryIds[q], c); totalLinComps += c; }
            clock_t t2 = clock();
            totalLinMs += Utilities::elapsedMs(t1, t2);

            clock_t t3 = clock();
            for (int q = 0; q < queriesPerTrial; q++) { long long p = 0; benchCat->findIndexByIdHash(queryIds[q], &p); totalHashProbes += p; }
            clock_t t4 = clock();
            totalHashMs += Utilities::elapsedMs(t3, t4);
        }

        double avgLinMs = totalLinMs / trials, avgHashMs = totalHashMs / trials;
        long long avgLinComps = totalLinComps / (trials * queriesPerTrial);
        long long avgHashProbes = totalHashProbes / (trials * queriesPerTrial);
        double speedup = avgHashMs > 0.0001 ? (avgLinMs / avgHashMs) : 0.0;

        cout << left << setw(9) << n << right << fixed << setprecision(3) << setw(14) << avgLinMs
             << setw(14) << avgHashMs << setw(14) << avgLinComps << setw(14) << avgHashProbes
             << setprecision(2) << setw(11) << speedup << "x\n";

        if (results != NULL) {
            BenchmarkMetrics& m = results[resultCount++];
            m.inputSize = n;
            Utilities::safeCopy(m.algorithmA, "LinearSearch", 48);
            Utilities::safeCopy(m.algorithmB, "HashTableLP", 48);
            m.timeAMs = avgLinMs; m.timeBMs = avgHashMs;
            m.opsA = avgLinComps; m.opsB = avgHashProbes; m.trials = trials;
        }
    }
    cout << "\n  Analysis: Linear Search scales O(N) while Hash Table achieves O(1) expected lookups.\n";
    delete benchCat;
}

void runStringMatchingExperiment(BenchmarkMetrics* results, int& resultCount) {
    Utilities::printSubHeader("EXPERIMENT 2: BRUTE FORCE vs KMP STRING MATCHING");
    const int sizes[] = { 100, 500, 1000, 5000, 10000 };
    const int numSizes = 5, trials = 3;
    resultCount = 0;

    Catalogue* benchCat = new Catalogue(10500, 24593);
    SearchEngine* engine = new SearchEngine();
    SearchMatch* matches = new SearchMatch[MAX_SEARCH_RESULTS];

    cout << left << setw(9) << "Books" << right << setw(13) << "Brute(ms)"
         << setw(13) << "KMP(ms)" << setw(16) << "Brute Comps"
         << setw(16) << "KMP Comps" << setw(10) << "Hits\n";
    Utilities::printHorizontalLine(78, '-');

    const char* keyword = "optimization";
    for (int s = 0; s < numSizes; s++) {
        int n = sizes[s];
        generateSyntheticCatalogue(*benchCat, n, 77u + (unsigned int)s);
        double totalBfMs = 0.0, totalKmpMs = 0.0;
        long long totalBfComps = 0, totalKmpComps = 0;
        int hits = 0;

        for (int t = 0; t < trials; t++) {
            long long bfC = 0, kmpC = 0;
            clock_t t1 = clock();
            hits = engine->keywordSearchBruteForce(*benchCat, keyword, matches, MAX_SEARCH_RESULTS, bfC);
            clock_t t2 = clock();
            totalBfMs += Utilities::elapsedMs(t1, t2); totalBfComps += bfC;

            clock_t t3 = clock();
            engine->keywordSearchKMP(*benchCat, keyword, matches, MAX_SEARCH_RESULTS, kmpC);
            clock_t t4 = clock();
            totalKmpMs += Utilities::elapsedMs(t3, t4); totalKmpComps += kmpC;
        }

        double avgBfMs = totalBfMs / trials, avgKmpMs = totalKmpMs / trials;
        long long avgBfComps = totalBfComps / trials, avgKmpComps = totalKmpComps / trials;

        cout << left << setw(9) << n << right << fixed << setprecision(3) << setw(13) << avgBfMs
             << setw(13) << avgKmpMs << setw(16) << avgBfComps << setw(16) << avgKmpComps << setw(10) << hits << "\n";

        if (results != NULL) {
            BenchmarkMetrics& m = results[resultCount++];
            m.inputSize = n;
            Utilities::safeCopy(m.algorithmA, "BruteForce", 48);
            Utilities::safeCopy(m.algorithmB, "KMP", 48);
            m.timeAMs = avgBfMs; m.timeBMs = avgKmpMs;
            m.opsA = avgBfComps; m.opsB = avgKmpComps; m.trials = trials;
        }
    }

    char worstText[4096];
    for (int i = 0; i < 4000; i++) worstText[i] = 'A';
    worstText[4000] = '\0';
    const char* worstPat = "AAAAAAAAAAAAAAAAAAAB";
    int pos[16];
    long long bfWorstComps = 0, kmpWorstComps = 0;
    clock_t w1 = clock();
    for (int r = 0; r < 200; r++) BruteForce::searchAll(worstText, worstPat, pos, 16, bfWorstComps, true);
    clock_t w2 = clock();
    for (int r = 0; r < 200; r++) KMP::searchAll(worstText, worstPat, pos, 16, kmpWorstComps, true);
    clock_t w3 = clock();

    cout << "\n  Worst-Case Repetitive Text (4000 'A's, pattern 'A'*19 + 'B', x200 runs):\n"
         << "    Brute Force : " << fixed << setprecision(3) << Utilities::elapsedMs(w1, w2)
         << " ms | Comparisons (last run): " << bfWorstComps << "\n"
         << "    KMP         : " << fixed << setprecision(3) << Utilities::elapsedMs(w2, w3)
         << " ms | Comparisons (last run): " << kmpWorstComps << "\n";

    delete[] matches; delete engine; delete benchCat;
}

void runGraphTraversalExperiment(BenchmarkMetrics* results, int& resultCount) {
    Utilities::printSubHeader("EXPERIMENT 3: BFS vs DFS GRAPH TRAVERSAL");
    const int sizes[] = { 100, 500, 1000, 3000, 5000 };
    const int numSizes = 5, trials = 5;
    resultCount = 0;

    Catalogue* benchCat = new Catalogue(5500, 12007);
    BookGraph* graph = new BookGraph(5500, 60000);
    RelatedBookItem* related = new RelatedBookItem[MAX_RELATED_RESULTS];

    cout << left << setw(10) << "Vertices" << setw(10) << "Edges" << right << setw(12) << "BFS(ms)"
         << setw(12) << "DFS(ms)" << setw(14) << "BFS Ops" << setw(14) << "DFS Ops\n";
    Utilities::printHorizontalLine(78, '-');

    for (int s = 0; s < numSizes; s++) {
        int n = sizes[s];
        generateSyntheticCatalogue(*benchCat, n, 31u + (unsigned int)s);
        generateSyntheticGraph(*graph, n, 8, 99u + (unsigned int)s);

        double totalBfsMs = 0.0, totalDfsMs = 0.0;
        long long totalBfsOps = 0, totalDfsOps = 0;

        for (int t = 0; t < trials; t++) {
            long long bOps = 0, dOps = 0;
            clock_t t1 = clock();
            for (int r = 0; r < 10; r++) {
                long long op = 0;
                GraphTraversal::discoverRelatedBFS(*graph, *benchCat, r % n, 3, NULL, 0, related, MAX_RELATED_RESULTS, op);
                bOps += op;
            }
            clock_t t2 = clock();
            totalBfsMs += Utilities::elapsedMs(t1, t2); totalBfsOps += bOps;

            clock_t t3 = clock();
            for (int r = 0; r < 10; r++) {
                long long op = 0;
                GraphTraversal::traverseDFS(*graph, *benchCat, r % n, 3, NULL, 0, related, MAX_RELATED_RESULTS, op);
                dOps += op;
            }
            clock_t t4 = clock();
            totalDfsMs += Utilities::elapsedMs(t3, t4); totalDfsOps += dOps;
        }

        double avgBfsMs = totalBfsMs / trials, avgDfsMs = totalDfsMs / trials;
        cout << left << setw(10) << n << setw(10) << graph->getUndirectedEdgeCount()
             << right << fixed << setprecision(3) << setw(12) << avgBfsMs << setw(12) << avgDfsMs
             << setw(14) << (totalBfsOps / trials) << setw(14) << (totalDfsOps / trials) << "\n";

        if (results != NULL) {
            BenchmarkMetrics& m = results[resultCount++];
            m.inputSize = n;
            Utilities::safeCopy(m.algorithmA, "BFS", 48);
            Utilities::safeCopy(m.algorithmB, "DFS", 48);
            m.timeAMs = avgBfsMs; m.timeBMs = avgDfsMs;
            m.opsA = totalBfsOps / trials; m.opsB = totalDfsOps / trials; m.trials = trials;
        }
    }
    cout << "\n  Analysis: Both BFS and DFS run in O(V + E) time using adjacency lists.\n";
    delete[] related; delete graph; delete benchCat;
}

void runSortingComparisonExperiment(BenchmarkMetrics* results, int& resultCount) {
    Utilities::printSubHeader("EXPERIMENT 4: MERGE SORT vs QUICK SORT");
    const int sizes[] = { 100, 500, 1000, 5000, 10000 };
    const int numSizes = 5, trials = 5;
    resultCount = 0;

    RecommendationItem* base = new RecommendationItem[10000];
    RecommendationItem* workA = new RecommendationItem[10000];
    RecommendationItem* workB = new RecommendationItem[10000];

    cout << left << setw(9) << "Size(N)" << right << setw(12) << "Merge(ms)" << setw(12) << "Quick(ms)"
         << setw(15) << "Merge Comps" << setw(15) << "Quick Comps" << setw(12) << "Q-Depth\n";
    Utilities::printHorizontalLine(78, '-');

    for (int s = 0; s < numSizes; s++) {
        int n = sizes[s];
        double totalMergeMs = 0.0, totalQuickMs = 0.0;
        long long totalMergeComps = 0, totalQuickComps = 0;
        int lastDepth = 0;

        for (int t = 0; t < trials; t++) {
            generateSyntheticRecommendations(base, n, 500u + (unsigned int)(s * 13 + t));
            for (int i = 0; i < n; i++) { workA[i] = base[i]; workB[i] = base[i]; }

            long long mComps = 0, mMoves = 0;
            clock_t t1 = clock();
            Sorting::mergeSort(workA, n, SORT_BY_SCORE_DESC, mComps, mMoves);
            clock_t t2 = clock();
            totalMergeMs += Utilities::elapsedMs(t1, t2); totalMergeComps += mComps;

            long long qComps = 0, qSwaps = 0; int qDepth = 0;
            clock_t t3 = clock();
            Sorting::quickSort(workB, n, SORT_BY_SCORE_DESC, qComps, qSwaps, qDepth);
            clock_t t4 = clock();
            totalQuickMs += Utilities::elapsedMs(t3, t4); totalQuickComps += qComps; lastDepth = qDepth;
        }

        double avgMergeMs = totalMergeMs / trials, avgQuickMs = totalQuickMs / trials;
        cout << left << setw(9) << n << right << fixed << setprecision(3) << setw(12) << avgMergeMs
             << setw(12) << avgQuickMs << setw(15) << (totalMergeComps / trials)
             << setw(15) << (totalQuickComps / trials) << setw(12) << lastDepth << "\n";

        if (results != NULL) {
            BenchmarkMetrics& m = results[resultCount++];
            m.inputSize = n;
            Utilities::safeCopy(m.algorithmA, "MergeSort", 48);
            Utilities::safeCopy(m.algorithmB, "QuickSort", 48);
            m.timeAMs = avgMergeMs; m.timeBMs = avgQuickMs;
            m.opsA = totalMergeComps / trials; m.opsB = totalQuickComps / trials; m.trials = trials;
        }
    }
    cout << "\n  Analysis: Merge Sort guarantees O(N log N) worst-case & stability; QuickSort runs in-place O(log N) stack.\n";
    delete[] workB; delete[] workA; delete[] base;
}

void runKnapsackExperiment() {
    Utilities::printSubHeader("EXPERIMENT 5: 0/1 KNAPSACK DP SCALABILITY");
    const int itemCounts[] = { 20, 40, 60, 100 };
    const int capacities[] = { 300, 600, 1200, 2400 };
    RecommendationItem* items = new RecommendationItem[120];
    generateSyntheticRecommendations(items, 120, 888u);

    cout << left << setw(10) << "Items(N)" << setw(12) << "Cap(W)" << right << setw(14) << "States(N*W)"
         << setw(12) << "Time(ms)" << setw(12) << "Selected" << setw(14) << "Best Value\n";
    Utilities::printHorizontalLine(76, '-');

    for (int i = 0; i < 4; i++) {
        KnapsackPlan plan = KnapsackDP::solveReadingPlan(items, itemCounts[i], capacities[i]);
        cout << left << setw(10) << itemCounts[i] << setw(12) << capacities[i]
             << right << setw(14) << plan.dpStatesEvaluated
             << fixed << setprecision(3) << setw(12) << plan.executionTimeMs
             << setw(12) << plan.selectedCount
             << setprecision(2) << setw(14) << plan.totalRecommendationValue << "\n";
    }
    delete[] items;
}

bool exportBenchmarkCsv(const char* filename, const BenchmarkMetrics* allMetrics, int totalRows) {
    FILE* fp = fopen(filename, "w");
    if (fp == NULL) return false;
    fprintf(fp, "inputSize,algorithmA,algorithmB,timeAMs,timeBMs,opsA,opsB,trials\n");
    for (int i = 0; i < totalRows; i++) {
        fprintf(fp, "%d,%s,%s,%.4f,%.4f,%lld,%lld,%d\n",
                allMetrics[i].inputSize, allMetrics[i].algorithmA, allMetrics[i].algorithmB,
                allMetrics[i].timeAMs, allMetrics[i].timeBMs,
                allMetrics[i].opsA, allMetrics[i].opsB, allMetrics[i].trials);
    }
    fclose(fp);
    return true;
}

void runCompleteLaboratorySuite() {
    Utilities::printSectionHeader("ALGORITHM PERFORMANCE LABORATORY (FULL SUITE)");
    BenchmarkMetrics all[32];
    int total = 0, c1 = 0, c2 = 0, c3 = 0, c4 = 0;
    runSearchComparisonExperiment(all + total, c1); total += c1;
    runStringMatchingExperiment(all + total, c2); total += c2;
    runGraphTraversalExperiment(all + total, c3); total += c3;
    runSortingComparisonExperiment(all + total, c4); total += c4;
    runKnapsackExperiment();
    if (exportBenchmarkCsv("benchmark_results.csv", all, total)) {
        cout << "\n  [Saved] Experimental results exported to benchmark_results.csv\n";
    }
}

} // namespace PerformanceLab

namespace ComplexityReference {

struct AlgorithmSpec {
    int id;
    const char* name;
    const char* category;
    const char* moduleOwner;
    const char* application;
    const char* bestTime;
    const char* avgTime;
    const char* worstTime;
    const char* spaceComplexity;
    const char* pseudocode;
};

static const AlgorithmSpec SPECS[] = {
    {1, "Hashing with Linear Probing", "Data Structure / Searching", "Member 1 (HashTable)",
     "O(1) expected ISBN and Book ID indexing with tombstone deletion",
     "Omega(1)", "Theta(1 / (1 - alpha))", "O(N) when table is nearly full", "O(M) where M = hash table capacity",
     "function hashInsert(table, key, val):\n  pos = hash(key) mod M\n  for step = 0 to M-1:\n    idx = (pos + step) mod M\n    if table[idx].state == EMPTY or DELETED: place(idx); return true\n    if table[idx].key == key: return false\n  return false"},
    {2, "Linear Search", "Searching", "Member 1 (LinearSearch)",
     "Sequential catalogue scan by author, genre, rating, or baseline comparison",
     "Omega(1)", "Theta(N)", "O(N)", "O(1) auxiliary",
     "function linearSearch(books, N, target):\n  for i = 0 to N-1:\n    if books[i].active and books[i].key == target: return i\n  return -1"},
    {3, "Trie (Prefix Tree)", "Data Structure / String Indexing", "Member 2 (TitleTrie)",
     "Real-time book title autocomplete and duplicate-title ID indexing",
     "Omega(L)", "Theta(L + K)", "O(L + S) where S = subtree size", "O(TotalChars * Alphabet)",
     "function autocomplete(root, prefix, limit):\n  curr = root\n  for ch in prefix:\n    if curr.child[ch] == NULL: return empty\n    curr = curr.child[ch]\n  dfsCollectIds(curr, results, limit)"},
    {4, "Knuth-Morris-Pratt (KMP)", "String Matching", "Member 2 (KMP)",
     "Keyword search across book titles, genres, and descriptions without backtracking",
     "Omega(N + M)", "Theta(N + M)", "O(N + M)", "O(M) for LPS array",
     "function KMP(text, pat):\n  lps = buildLPS(pat)\n  i = 0, j = 0\n  while i < len(text):\n    if text[i] == pat[j]: i++, j++\n    if j == len(pat): record(i - j); j = lps[j - 1]\n    else if i < len(text) and text[i] != pat[j]:\n      if j != 0: j = lps[j - 1] else i++"},
    {5, "Brute Force String Matching", "String Matching", "Member 2 (BruteForce)",
     "Baseline character-by-character keyword matching for comparison with KMP",
     "Omega(N)", "Theta(N * M) worst, Theta(N) typical", "O(N * M)", "O(1) auxiliary",
     "function bruteForce(text, pat):\n  for i = 0 to N - M:\n    j = 0\n    while j < M and text[i+j] == pat[j]: j++\n    if j == M: record(i)"},
    {6, "Breadth-First Search (BFS)", "Graph Traversal", "Member 3 (GraphTraversal)",
     "Level-by-level related book discovery using custom FIFO Queue",
     "Omega(V + E)", "Theta(V + E)", "O(V + E)", "O(V) for visited + queue",
     "function BFS(graph, start, maxDepth):\n  visited[start] = true; depth[start] = 0; queue.enqueue(start)\n  while not queue.empty():\n    u = queue.dequeue()\n    if depth[u] >= maxDepth: continue\n    for v in adj[u]:\n      if not visited[v]: visited[v]=true; depth[v]=depth[u]+1; queue.enqueue(v)"},
    {7, "Depth-First Search (DFS)", "Graph Traversal", "Member 3 (GraphTraversal)",
     "Deep component exploration and cycle analysis using custom LIFO Stack",
     "Omega(V + E)", "Theta(V + E)", "O(V + E)", "O(V) for visited + stack",
     "function DFS(graph, start, maxDepth):\n  stack.push(start)\n  while not stack.empty():\n    u = stack.pop()\n    if visited[u]: continue\n    visited[u] = true\n    for v in adj[u]: if not visited[v]: stack.push(v)"},
    {8, "Merge Sort", "Sorting", "Member 4 (Sorting)",
     "Stable ranking of personalized recommendations by score and tie-breakers",
     "Omega(N log N)", "Theta(N log N)", "O(N log N)", "O(N) auxiliary buffer",
     "function mergeSort(A, l, r):\n  if l >= r: return\n  m = (l + r) / 2\n  mergeSort(A, l, m); mergeSort(A, m+1, r)\n  merge(A, l, m, r)"},
    {9, "Quick Sort (Median-of-Three)", "Sorting", "Member 4 (Sorting)",
     "In-place sorting of books by rating, popularity, or reading time",
     "Omega(N log N)", "Theta(N log N)", "O(N^2) rare adversarial", "O(log N) recursion stack",
     "function quickSort(A, low, high):\n  if low < high:\n    p = partitionMedianOfThree(A, low, high)\n    quickSort(A, low, p-1); quickSort(A, p+1, high)"},
    {10, "0/1 Knapsack (Dynamic Programming)", "Dynamic Programming", "Member 4 (KnapsackDP)",
     "Optimal reading plan maximizing recommendation value within time budget",
     "Omega(N * W)", "Theta(N * W)", "O(N * W)", "O(N * W) DP table",
     "function knapsack(wt, val, N, W):\n  for i = 1 to N:\n    for w = 0 to W:\n      if wt[i] <= w: dp[i][w] = max(dp[i-1][w], val[i] + dp[i-1][w-wt[i]])\n      else: dp[i][w] = dp[i-1][w]\n  reconstructSelectedItems(dp, N, W)"}
};

void displaySummaryMatrix() {
    Utilities::printSubHeader("DAA ALGORITHM & DATA STRUCTURE COMPLEXITY MATRIX");
    int count = (int)(sizeof(SPECS) / sizeof(SPECS[0]));
    cout << left << setw(4) << "#" << setw(34) << "Algorithm / DS" << setw(14) << "Best"
         << setw(22) << "Average" << setw(16) << "Worst" << "Space\n";
    Utilities::printHorizontalLine(108, '-');
    for (int i = 0; i < count; i++) {
        cout << left << setw(4) << SPECS[i].id << setw(34) << SPECS[i].name << setw(14) << SPECS[i].bestTime
             << setw(22) << SPECS[i].avgTime << setw(16) << SPECS[i].worstTime << SPECS[i].spaceComplexity << "\n";
    }
}

void displayDetailedSpec(int specId) {
    int count = (int)(sizeof(SPECS) / sizeof(SPECS[0]));
    for (int i = 0; i < count; i++) {
        if (SPECS[i].id == specId) {
            Utilities::printSubHeader(SPECS[i].name);
            cout << "  Category         : " << SPECS[i].category << "\n"
                 << "  Module Owner     : " << SPECS[i].moduleOwner << "\n"
                 << "  Application      : " << SPECS[i].application << "\n"
                 << "  Best Case        : " << SPECS[i].bestTime << "\n"
                 << "  Average Case     : " << SPECS[i].avgTime << "\n"
                 << "  Worst Case       : " << SPECS[i].worstTime << "\n"
                 << "  Space Complexity : " << SPECS[i].spaceComplexity << "\n\n  Pseudocode:\n"
                 << SPECS[i].pseudocode << "\n";
            return;
        }
    }
    cout << "  Invalid algorithm specification ID.\n";
}

} // namespace ComplexityReference

namespace LibraryAnalytics {

void displayReadingTimeHistogram(const Catalogue& cat) {
    Utilities::printSubHeader("READING TIME DISTRIBUTION HISTOGRAM");
    int n = cat.getCount();
    if (n == 0) { cout << "  Catalogue is empty.\n"; return; }
    int buckets[5] = {0, 0, 0, 0, 0};
    const char* labels[5] = {"<= 180 min (<=3h)", "181 - 300 min    ", "301 - 450 min    ", "451 - 600 min    ", "> 600 min (>10h) "};
    for (int i = 0; i < n; i++) {
        const Book* b = cat.getBookAt(i);
        if (b == NULL) continue;
        int m = b->readingTimeMinutes;
        if (m <= 180) buckets[0]++; else if (m <= 300) buckets[1]++;
        else if (m <= 450) buckets[2]++; else if (m <= 600) buckets[3]++; else buckets[4]++;
    }
    for (int b = 0; b < 5; b++) {
        cout << "  " << labels[b] << " : " << setw(4) << buckets[b] << " | ";
        int bars = buckets[b] > 40 ? 40 : buckets[b];
        for (int k = 0; k < bars; k++) cout << "#";
        cout << "\n";
    }
}

void displayTopHubBooks(const Catalogue& cat, const BookGraph& graph, int topN) {
    Utilities::printSubHeader("TOP CONNECTED HUB BOOKS (CO-BORROWING CENTRALITY)");
    int n = graph.getVertexCount();
    if (n == 0) { cout << "  Graph is empty.\n"; return; }
    RecommendationItem* temp = new RecommendationItem[n];
    int count = 0;
    for (int i = 0; i < n; i++) {
        const Book* b = cat.getBookAt(i);
        if (b == NULL) continue;
        temp[count].bookIndex = i; temp[count].bookId = b->bookId;
        temp[count].totalScore = (double)graph.getVertexDegree(i);
        temp[count].rating = b->rating; temp[count].popularity = b->popularity;
        temp[count].readingTimeMinutes = b->readingTimeMinutes;
        Utilities::safeCopy(temp[count].title, b->title, MAX_TITLE_LEN);
        Utilities::safeCopy(temp[count].author, b->author, MAX_AUTHOR_LEN);
        Utilities::safeCopy(temp[count].genre, b->genre, MAX_GENRE_LEN);
        count++;
    }
    long long comps = 0, moves = 0;
    Sorting::mergeSort(temp, count, SORT_BY_SCORE_DESC, comps, moves);
    int limit = count < topN ? count : topN;
    cout << left << setw(6) << "Rank" << setw(7) << "ID" << setw(32) << "Title" << setw(18) << "Genre" << right << setw(10) << "Neighbors\n";
    Utilities::printHorizontalLine(76, '-');
    for (int i = 0; i < limit; i++) {
        char tBuf[30];
        Utilities::truncateForDisplay(temp[i].title, tBuf, 29);
        cout << left << setw(6) << (i + 1) << setw(7) << temp[i].bookId << setw(32) << tBuf
             << setw(18) << temp[i].genre << right << setw(10) << (int)temp[i].totalScore << "\n";
    }
    delete[] temp;
}

} // namespace LibraryAnalytics

namespace IntegrationTests {

TestStats runIntegrationTests() {
    TestStats stats = {0, 0, 0};
    Utilities::printSubHeader("INTEGRATED END-TO-END SYSTEM TESTS");

    Catalogue* cat = new Catalogue(200, 409);
    SearchEngine* search = new SearchEngine();
    BorrowHistory* history = new BorrowHistory(500);
    BookGraph* graph = new BookGraph(200, 4000);
    UserManager* users = new UserManager(50);
    RecommendationEngine recEngine;

    cat->seedDefaultCatalogue();
    search->syncWithCatalogue(*cat);
    history->seedDefaultHistory();
    graph->buildFromBorrowHistory(*cat, *history, 2);
    users->seedDefaultUsers();

    long long chars = 0;
    int acOut[16];
    Utilities::reportTestResult(stats, "Seeded Trie autocompletes 'Intro' -> Introduction to Algorithms",
                                search->autocompleteTitles(*cat, "Intro", acOut, 16, chars) >= 1);

    Book nb;
    BookModel::initEmptyBook(nb);
    nb.bookId = 2001;
    Utilities::computeIsbn13CheckDigit("978013409267", nb.isbn);
    Utilities::safeCopy(nb.title, "Distributed Algorithms", MAX_TITLE_LEN);
    Utilities::safeCopy(nb.author, "Nancy Lynch", MAX_AUTHOR_LEN);
    Utilities::safeCopy(nb.genre, "Algorithms", MAX_GENRE_LEN);
    Utilities::safeCopy(nb.description, "Consensus Paxos Raft and fault tolerant distributed protocols", MAX_DESC_LEN);
    nb.rating = 4.9; nb.popularity = 85; nb.readingTimeMinutes = 400; nb.available = true; nb.active = true;

    char err[128];
    bool added = cat->addBook(nb, err, 128);
    search->onBookAdded(nb);
    Utilities::reportTestResult(stats, "New book added and indexed in HashTable and Trie",
                                added && cat->findIndexByIdHash(2001) != -1 &&
                                search->autocompleteTitles(*cat, "Distributed", acOut, 16, chars) == 1);

    SearchMatch kmpOut[16];
    long long kmpComps = 0;
    Utilities::reportTestResult(stats, "KMP finds 'Consensus' in newly added book",
                                search->keywordSearchKMP(*cat, "Consensus", kmpOut, 16, kmpComps) >= 1);

    User* stu = users->getUserById(1);
    int targetIdx = cat->findIndexByIdHash(1001);
    RelatedBookItem rel[32];
    long long bfsOps = 0;
    int relCount = GraphTraversal::discoverRelatedBFS(*graph, *cat, targetIdx, 2,
                                                      stu->readBookIds, stu->readCount, rel, 32, bfsOps);
    bool relHasRead = false;
    for (int i = 0; i < relCount; i++) {
        if (UserManager::hasReadBook(*stu, rel[i].bookId)) { relHasRead = true; break; }
    }
    Utilities::reportTestResult(stats, "BFS related discovery finds unread neighbors", relCount > 0 && !relHasRead);

    RecommendationItem* recItems = new RecommendationItem[100];
    int recCount = recEngine.generateRecommendations(*cat, *graph, *stu, true, recItems, 100);
    KnapsackPlan plan = KnapsackDP::solveReadingPlan(recItems, recCount, stu->availableReadingMinutes);
    Utilities::reportTestResult(stats, "Knapsack plan respects user reading time budget",
                                plan.valid && plan.totalReadingTime <= stu->availableReadingMinutes && plan.unusedMinutes >= 0);

    char oldTitle[MAX_TITLE_LEN];
    Utilities::safeCopy(oldTitle, nb.title, MAX_TITLE_LEN);
    bool deleted = cat->deleteBook(2001, err, 128);
    search->onBookDeleted(oldTitle, 2001);
    Utilities::reportTestResult(stats, "Deleted book removed from HashTable and Trie",
                                deleted && cat->findIndexByIdHash(2001) == -1 &&
                                search->autocompleteTitles(*cat, "Distributed", acOut, 16, chars) == 0);

    delete[] recItems; delete users; delete graph; delete history; delete search; delete cat;
    cout << "  Integration Tests: " << stats.passedTests << "/" << stats.totalTests << " passed.\n";
    return stats;
}

void runCompleteTestSuite() {
    Utilities::printSectionHeader("SMART LIBRARY COMPLETE TEST SUITE");
    TestStats t1 = CatalogueTests::runAllTests();
    TestStats t2 = SearchTests::runAllTests();
    TestStats t3 = GraphTests::runAllTests();
    TestStats t4 = RecommendationTests::runAllTests();
    TestStats t5 = runIntegrationTests();

    int total = t1.totalTests + t2.totalTests + t3.totalTests + t4.totalTests + t5.totalTests;
    int passed = t1.passedTests + t2.passedTests + t3.passedTests + t4.passedTests + t5.passedTests;

    Utilities::printSubHeader("CONSOLIDATED TEST SUMMARY");
    cout << "  Member 1 (Catalogue & Hashing)      : " << t1.passedTests << "/" << t1.totalTests << "\n"
         << "  Member 2 (Trie, KMP & Brute Force)  : " << t2.passedTests << "/" << t2.totalTests << "\n"
         << "  Member 3 (Graph, BFS & DFS)         : " << t3.passedTests << "/" << t3.totalTests << "\n"
         << "  Member 4 (Sort, Recs & Knapsack DP) : " << t4.passedTests << "/" << t4.totalTests << "\n"
         << "  Integration Suite                   : " << t5.passedTests << "/" << t5.totalTests << "\n";
    Utilities::printHorizontalLine(50, '-');
    cout << "  TOTAL PASSED                        : " << passed << " / " << total << "\n"
         << "  TOTAL FAILED                        : " << (total - passed) << "\n";
}

} // namespace IntegrationTests
