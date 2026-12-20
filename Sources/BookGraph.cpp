#include "../Headers/BookGraph.h"
#include "../Headers/Utilities.h"
#include <iostream>
#include <cstdlib>
#include <cstring>
#include <iomanip>
#include <cstdio>

using namespace std;

CustomQueue::CustomQueue(int cap) {
    capacity = cap > 0 ? cap : MAX_QUEUE_SIZE;
    data = new int[capacity];
    clear();
}
CustomQueue::~CustomQueue() { delete[] data; }
void CustomQueue::clear() { frontIdx = 0; rearIdx = 0; count = 0; }
bool CustomQueue::isEmpty() const { return count == 0; }
bool CustomQueue::isFull() const { return count == capacity; }
int CustomQueue::size() const { return count; }
bool CustomQueue::enqueue(int val) {
    if (isFull()) return false;
    data[rearIdx] = val;
    rearIdx = (rearIdx + 1) % capacity;
    count++;
    return true;
}
bool CustomQueue::dequeue(int& outVal) {
    if (isEmpty()) return false;
    outVal = data[frontIdx];
    frontIdx = (frontIdx + 1) % capacity;
    count--;
    return true;
}
bool CustomQueue::peek(int& outVal) const {
    if (isEmpty()) return false;
    outVal = data[frontIdx];
    return true;
}

CustomStack::CustomStack(int cap) {
    capacity = cap > 0 ? cap : MAX_STACK_SIZE;
    data = new int[capacity];
    topIdx = -1;
}
CustomStack::~CustomStack() { delete[] data; }
void CustomStack::clear() { topIdx = -1; }
bool CustomStack::isEmpty() const { return topIdx < 0; }
bool CustomStack::isFull() const { return topIdx >= capacity - 1; }
int CustomStack::size() const { return topIdx + 1; }
bool CustomStack::push(int val) {
    if (isFull()) return false;
    data[++topIdx] = val;
    return true;
}
bool CustomStack::pop(int& outVal) {
    if (isEmpty()) return false;
    outVal = data[topIdx--];
    return true;
}
bool CustomStack::peek(int& outVal) const {
    if (isEmpty()) return false;
    outVal = data[topIdx];
    return true;
}

BorrowHistory::BorrowHistory(int cap) {
    capacity = cap > 0 ? cap : MAX_BORROW_RECORDS;
    records = new BorrowRecord[capacity];
    count = 0;
    nextRecordId = 1;
}
BorrowHistory::~BorrowHistory() { delete[] records; }
void BorrowHistory::clear() { count = 0; nextRecordId = 1; }
int BorrowHistory::getCount() const { return count; }
int BorrowHistory::getCapacity() const { return capacity; }
const BorrowRecord* BorrowHistory::getRecordAt(int idx) const {
    if (idx < 0 || idx >= count) return NULL;
    return &records[idx];
}

bool BorrowHistory::addRecord(int userId, int bookId, const char* borrowDate, const char* returnDate,
                              bool returned, int ratingGiven) {
    if (count >= capacity || userId <= 0 || bookId <= 0) return false;
    BorrowRecord& r = records[count++];
    r.recordId = nextRecordId++;
    r.userId = userId;
    r.bookId = bookId;
    Utilities::safeCopy(r.borrowDate, borrowDate, MAX_DATE_LEN);
    Utilities::safeCopy(r.returnDate, returnDate, MAX_DATE_LEN);
    r.returned = returned;
    r.ratingGiven = ratingGiven;
    return true;
}

bool BorrowHistory::markReturned(int userId, int bookId, const char* returnDate, int ratingGiven) {
    for (int i = count - 1; i >= 0; i--) {
        if (records[i].userId == userId && records[i].bookId == bookId && !records[i].returned) {
            records[i].returned = true;
            Utilities::safeCopy(records[i].returnDate, returnDate, MAX_DATE_LEN);
            if (ratingGiven >= 1 && ratingGiven <= 5) records[i].ratingGiven = ratingGiven;
            return true;
        }
    }
    return false;
}

int BorrowHistory::countCommonBorrowers(int bookIdA, int bookIdB) const {
    if (bookIdA == bookIdB) return 0;
    int usersA[MAX_USERS], countA = 0;
    for (int i = 0; i < count; i++) {
        if (records[i].bookId == bookIdA) {
            bool seen = false;
            for (int k = 0; k < countA; k++) if (usersA[k] == records[i].userId) { seen = true; break; }
            if (!seen && countA < MAX_USERS) usersA[countA++] = records[i].userId;
        }
    }
    if (countA == 0) return 0;
    int usersB[MAX_USERS], countB = 0;
    for (int i = 0; i < count; i++) {
        if (records[i].bookId == bookIdB) {
            bool seen = false;
            for (int k = 0; k < countB; k++) if (usersB[k] == records[i].userId) { seen = true; break; }
            if (!seen && countB < MAX_USERS) usersB[countB++] = records[i].userId;
        }
    }
    int common = 0;
    for (int a = 0; a < countA; a++) {
        for (int b = 0; b < countB; b++) {
            if (usersA[a] == usersB[b]) { common++; break; }
        }
    }
    return common;
}

int BorrowHistory::getUserBorrowedBookIds(int userId, int* outBookIds, int maxOut, bool onlyActive) const {
    int found = 0;
    for (int i = 0; i < count && found < maxOut; i++) {
        if (records[i].userId == userId) {
            if (onlyActive && records[i].returned) continue;
            bool dup = false;
            for (int k = 0; k < found; k++) if (outBookIds[k] == records[i].bookId) { dup = true; break; }
            if (!dup) outBookIds[found++] = records[i].bookId;
        }
    }
    return found;
}

void BorrowHistory::displayUserRecords(int userId, const Catalogue& cat) const {
    Utilities::printSubHeader("USER BORROWING & READING HISTORY");
    int shown = 0;
    cout << left << setw(7) << "RecID" << setw(8) << "BookID" << setw(30) << "Title"
         << setw(12) << "Borrowed" << setw(12) << "Returned" << "Status\n";
    Utilities::printHorizontalLine(85, '-');
    for (int i = 0; i < count; i++) {
        if (userId > 0 && records[i].userId != userId) continue;
        int bIdx = cat.getHashIndexConst().getOccupiedCount() > 0
                       ? const_cast<Catalogue&>(cat).findIndexByIdHash(records[i].bookId)
                       : -1;
        char tBuf[28];
        if (bIdx != -1 && cat.getBookAt(bIdx) != NULL) {
            Utilities::truncateForDisplay(cat.getBookAt(bIdx)->title, tBuf, 27);
        } else {
            Utilities::safeCopy(tBuf, "[Removed Book]", 28);
        }
        cout << left << setw(7) << records[i].recordId << setw(8) << records[i].bookId
             << setw(30) << tBuf << setw(12) << records[i].borrowDate
             << setw(12) << (records[i].returned ? records[i].returnDate : "-")
             << (records[i].returned ? "Returned" : "Active") << "\n";
        shown++;
    }
    if (shown == 0) cout << "  No borrowing records found.\n";
}

bool BorrowHistory::saveToFile(const char* filename) const {
    FILE* fp = fopen(filename, "w");
    if (fp == NULL) return false;
    fprintf(fp, "recordId,userId,bookId,borrowDate,returnDate,returned,ratingGiven\n");
    for (int i = 0; i < count; i++) {
        fprintf(fp, "%d,%d,%d,%s,%s,%d,%d\n",
                records[i].recordId, records[i].userId, records[i].bookId,
                records[i].borrowDate, records[i].returnDate,
                records[i].returned ? 1 : 0, records[i].ratingGiven);
    }
    fclose(fp);
    return true;
}

int BorrowHistory::loadFromFile(const char* filename) {
    FILE* fp = fopen(filename, "r");
    if (fp == NULL) return -1;
    char line[256];
    int loaded = 0;
    bool first = true;
    while (fgets(line, sizeof(line), fp) != NULL) {
        Utilities::trimWhitespace(line);
        if (line[0] == '\0') continue;
        if (first) {
            first = false;
            if (strncmp(line, "recordId,", 9) == 0) continue;
        }
        char* fields[7];
        int fc = 0;
        char* cur = line;
        fields[fc++] = cur;
        while (*cur != '\0' && fc < 7) {
            if (*cur == ',') { *cur = '\0'; fields[fc++] = cur + 1; }
            cur++;
        }
        if (fc == 7) {
            if (addRecord(atoi(fields[1]), atoi(fields[2]), fields[3], fields[4], atoi(fields[5]) != 0, atoi(fields[6]))) {
                loaded++;
            }
        }
    }
    fclose(fp);
    return loaded;
}

void BorrowHistory::seedDefaultHistory() {
    const char* paths[] = {
        "data/borrow_history.csv",
        "borrow_history.csv",
        "../data/borrow_history.csv",
        "../../data/borrow_history.csv"
    };
    for (int i = 0; i < 4; i++) {
        if (loadFromFile(paths[i]) > 0) return;
    }
    cout << "  [Warning] Could not load data/borrow_history.csv; borrow history starts empty.\n";
}

BookGraph::BookGraph(int vCap, int eCap) {
    vertexCapacity = vCap > 0 ? vCap : MAX_GRAPH_VERTICES;
    edgeCapacity = eCap > 0 ? eCap : MAX_GRAPH_EDGES;
    headEdge = new int[vertexCapacity];
    edgePool = new AdjEdgeNode[edgeCapacity];
    vertexCount = 0;
    edgeNodeCount = 0;
    undirectedEdgeCount = 0;
    minCommonThreshold = 2;
    for (int i = 0; i < vertexCapacity; i++) headEdge[i] = -1;
}

BookGraph::~BookGraph() {
    delete[] headEdge;
    delete[] edgePool;
}

void BookGraph::reset(int numVertices, int threshold) {
    vertexCount = numVertices <= vertexCapacity ? numVertices : vertexCapacity;
    if (vertexCount < 0) vertexCount = 0;
    edgeNodeCount = 0;
    undirectedEdgeCount = 0;
    minCommonThreshold = threshold >= 1 ? threshold : 1;
    for (int i = 0; i < vertexCount; i++) headEdge[i] = -1;
}

int BookGraph::getVertexCount() const { return vertexCount; }
int BookGraph::getUndirectedEdgeCount() const { return undirectedEdgeCount; }
int BookGraph::getMinThreshold() const { return minCommonThreshold; }
int BookGraph::getHeadEdge(int v) const { return (v < 0 || v >= vertexCount) ? -1 : headEdge[v]; }
const AdjEdgeNode& BookGraph::getEdgeNode(int edgeIdx) const { return edgePool[edgeIdx]; }

bool BookGraph::hasEdge(int u, int v) const {
    if (u < 0 || u >= vertexCount || v < 0 || v >= vertexCount) return false;
    int e = headEdge[u];
    while (e != -1) {
        if (edgePool[e].toVertex == v) return true;
        e = edgePool[e].nextEdge;
    }
    return false;
}

int BookGraph::getEdgeWeight(int u, int v) const {
    if (u < 0 || u >= vertexCount || v < 0 || v >= vertexCount) return 0;
    int e = headEdge[u];
    while (e != -1) {
        if (edgePool[e].toVertex == v) return edgePool[e].weight;
        e = edgePool[e].nextEdge;
    }
    return 0;
}

bool BookGraph::addUndirectedEdge(int u, int v, int weight) {
    if (u < 0 || u >= vertexCount || v < 0 || v >= vertexCount || u == v) return false;
    if (weight <= 0 || edgeNodeCount + 2 > edgeCapacity || hasEdge(u, v)) return false;

    int e1 = edgeNodeCount++;
    edgePool[e1].toVertex = v;
    edgePool[e1].weight = weight;
    edgePool[e1].nextEdge = headEdge[u];
    headEdge[u] = e1;

    int e2 = edgeNodeCount++;
    edgePool[e2].toVertex = u;
    edgePool[e2].weight = weight;
    edgePool[e2].nextEdge = headEdge[v];
    headEdge[v] = e2;

    undirectedEdgeCount++;
    return true;
}

void BookGraph::buildFromBorrowHistory(Catalogue& cat, const BorrowHistory& history, int threshold) {
    int n = cat.getCount();
    reset(n, threshold);
    if (n <= 1 || history.getCount() == 0) return;

    int recCount = history.getCount();
    int userIds[MAX_USERS], uniqueUsers = 0;
    for (int i = 0; i < recCount; i++) {
        const BorrowRecord* r = history.getRecordAt(i);
        if (r == NULL) continue;
        bool seen = false;
        for (int u = 0; u < uniqueUsers; u++) if (userIds[u] == r->userId) { seen = true; break; }
        if (!seen && uniqueUsers < MAX_USERS) userIds[uniqueUsers++] = r->userId;
    }

    if (n <= 600) {
        int* coMatrix = new int[n * n];
        for (int i = 0; i < n * n; i++) coMatrix[i] = 0;
        int userBookIndices[MAX_USER_HISTORY];
        for (int u = 0; u < uniqueUsers; u++) {
            int ubCount = 0;
            for (int rIdx = 0; rIdx < recCount && ubCount < MAX_USER_HISTORY; rIdx++) {
                const BorrowRecord* r = history.getRecordAt(rIdx);
                if (r == NULL || r->userId != userIds[u]) continue;
                int bIdx = cat.findIndexByIdHash(r->bookId);
                if (bIdx < 0 || bIdx >= n) continue;
                bool dup = false;
                for (int k = 0; k < ubCount; k++) if (userBookIndices[k] == bIdx) { dup = true; break; }
                if (!dup) userBookIndices[ubCount++] = bIdx;
            }
            for (int a = 0; a < ubCount; a++) {
                for (int b = a + 1; b < ubCount; b++) {
                    int ia = userBookIndices[a], ib = userBookIndices[b];
                    coMatrix[ia * n + ib]++;
                    coMatrix[ib * n + ia]++;
                }
            }
        }
        for (int i = 0; i < n; i++) {
            for (int j = i + 1; j < n; j++) {
                int w = coMatrix[i * n + j];
                if (w >= minCommonThreshold) addUndirectedEdge(i, j, w);
            }
        }
        delete[] coMatrix;
    } else {
        int userBookIndices[MAX_USER_HISTORY];
        for (int u = 0; u < uniqueUsers; u++) {
            int ubCount = 0;
            for (int rIdx = 0; rIdx < recCount && ubCount < MAX_USER_HISTORY; rIdx++) {
                const BorrowRecord* r = history.getRecordAt(rIdx);
                if (r == NULL || r->userId != userIds[u]) continue;
                int bIdx = cat.findIndexByIdHash(r->bookId);
                if (bIdx >= 0 && bIdx < n) userBookIndices[ubCount++] = bIdx;
            }
            for (int a = 0; a < ubCount; a++) {
                for (int b = a + 1; b < ubCount; b++) addUndirectedEdge(userBookIndices[a], userBookIndices[b], 1);
            }
        }
    }
}

int BookGraph::getVertexDegree(int v) const {
    if (v < 0 || v >= vertexCount) return 0;
    int deg = 0, e = headEdge[v];
    while (e != -1) { deg++; e = edgePool[e].nextEdge; }
    return deg;
}

int BookGraph::countConnectedComponents() const {
    if (vertexCount == 0) return 0;
    bool* visited = new bool[vertexCount];
    for (int i = 0; i < vertexCount; i++) visited[i] = false;
    CustomQueue q(vertexCount + 4);
    int components = 0;
    for (int start = 0; start < vertexCount; start++) {
        if (visited[start]) continue;
        components++;
        visited[start] = true;
        q.enqueue(start);
        int cur = 0;
        while (q.dequeue(cur)) {
            int e = headEdge[cur];
            while (e != -1) {
                int nxt = edgePool[e].toVertex;
                if (!visited[nxt]) { visited[nxt] = true; q.enqueue(nxt); }
                e = edgePool[e].nextEdge;
            }
        }
    }
    delete[] visited;
    return components;
}

bool BookGraph::hasCycle() const {
    if (vertexCount <= 2) return false;
    bool* visited = new bool[vertexCount];
    int* parent = new int[vertexCount];
    for (int i = 0; i < vertexCount; i++) { visited[i] = false; parent[i] = -1; }
    CustomQueue q(vertexCount + 4);
    bool cycleFound = false;
    for (int start = 0; start < vertexCount && !cycleFound; start++) {
        if (visited[start]) continue;
        visited[start] = true;
        q.enqueue(start);
        int cur = 0;
        while (q.dequeue(cur) && !cycleFound) {
            int e = headEdge[cur];
            while (e != -1) {
                int nxt = edgePool[e].toVertex;
                if (!visited[nxt]) { visited[nxt] = true; parent[nxt] = cur; q.enqueue(nxt); }
                else if (nxt != parent[cur]) { cycleFound = true; break; }
                e = edgePool[e].nextEdge;
            }
        }
    }
    delete[] parent;
    delete[] visited;
    return cycleFound;
}

void BookGraph::printStatistics() const {
    Utilities::printSubHeader("BOOK RELATIONSHIP GRAPH STATISTICS");
    cout << "  Vertices (Books)      : " << vertexCount << "\n";
    cout << "  Undirected Edges      : " << undirectedEdgeCount << "\n";
    cout << "  Common-Borrower Min   : " << minCommonThreshold << "\n";
    if (vertexCount > 0) {
        int isolated = 0, maxDeg = 0;
        long long degSum = 0;
        for (int v = 0; v < vertexCount; v++) {
            int d = getVertexDegree(v);
            degSum += d;
            if (d == 0) isolated++;
            if (d > maxDeg) maxDeg = d;
        }
        double avgDeg = (double)degSum / (double)vertexCount;
        cout << "  Connected Components  : " << countConnectedComponents() << "\n";
        cout << "  Isolated Vertices     : " << isolated << "\n";
        cout << "  Max Vertex Degree     : " << maxDeg << "\n";
        cout << "  Average Degree        : " << fixed << setprecision(2) << avgDeg << "\n";
        cout << "  Contains Cycle        : " << (hasCycle() ? "Yes" : "No") << "\n";
    }
}

namespace GraphTraversal {

static bool isBookInReadList(int bookId, const int* readBookIds, int readCount) {
    if (readBookIds == NULL || readCount <= 0) return false;
    for (int i = 0; i < readCount; i++) if (readBookIds[i] == bookId) return true;
    return false;
}

int discoverRelatedBFS(const BookGraph& graph, const Catalogue& cat, int startVertex,
                       int maxDepth, const int* excludeBookIds, int excludeCount,
                       RelatedBookItem* outItems, int maxOut, long long& opsCount) {
    opsCount = 0;
    int n = graph.getVertexCount();
    if (startVertex < 0 || startVertex >= n || maxDepth <= 0 || outItems == NULL || maxOut <= 0) return 0;

    bool* visited = new bool[n];
    int* depth = new int[n];
    int* parent = new int[n];
    int* strength = new int[n];
    for (int i = 0; i < n; i++) { visited[i] = false; depth[i] = -1; parent[i] = -1; strength[i] = 0; }

    CustomQueue q(n + 8);
    visited[startVertex] = true;
    depth[startVertex] = 0;
    q.enqueue(startVertex);

    int found = 0, cur = -1;
    while (q.dequeue(cur)) {
        opsCount++;
        if (depth[cur] >= maxDepth) continue;
        int e = graph.getHeadEdge(cur);
        while (e != -1) {
            opsCount++;
            const AdjEdgeNode& edge = graph.getEdgeNode(e);
            int nxt = edge.toVertex;
            if (!visited[nxt]) {
                visited[nxt] = true;
                depth[nxt] = depth[cur] + 1;
                parent[nxt] = cur;
                strength[nxt] = edge.weight;
                q.enqueue(nxt);

                const Book* b = cat.getBookAt(nxt);
                if (b != NULL && !isBookInReadList(b->bookId, excludeBookIds, excludeCount) && found < maxOut) {
                    outItems[found].bookIndex = nxt;
                    outItems[found].bookId = b->bookId;
                    outItems[found].depth = depth[nxt];
                    outItems[found].edgeStrength = edge.weight;
                    outItems[found].pathScore = (maxDepth - depth[nxt] + 1) * 10 + edge.weight * 5;
                    outItems[found].parentBookIndex = cur;
                    found++;
                }
            }
            e = edge.nextEdge;
        }
    }
    delete[] strength; delete[] parent; delete[] depth; delete[] visited;
    return found;
}

int traverseDFS(const BookGraph& graph, const Catalogue& cat, int startVertex,
                int maxDepth, const int* excludeBookIds, int excludeCount,
                RelatedBookItem* outItems, int maxOut, long long& opsCount) {
    opsCount = 0;
    int n = graph.getVertexCount();
    if (startVertex < 0 || startVertex >= n || maxDepth <= 0 || outItems == NULL || maxOut <= 0) return 0;

    bool* visited = new bool[n];
    int* depth = new int[n];
    int* parent = new int[n];
    int* entryWeight = new int[n];
    for (int i = 0; i < n; i++) { visited[i] = false; depth[i] = 0; parent[i] = -1; entryWeight[i] = 0; }

    CustomStack stk(n * 2 + 16);
    stk.push(startVertex);
    depth[startVertex] = 0;

    int found = 0, cur = -1;
    while (stk.pop(cur)) {
        opsCount++;
        if (visited[cur]) continue;
        visited[cur] = true;
        if (cur != startVertex) {
            const Book* b = cat.getBookAt(cur);
            if (b != NULL && !isBookInReadList(b->bookId, excludeBookIds, excludeCount) && found < maxOut) {
                outItems[found].bookIndex = cur;
                outItems[found].bookId = b->bookId;
                outItems[found].depth = depth[cur];
                outItems[found].edgeStrength = entryWeight[cur];
                outItems[found].pathScore = (maxDepth - depth[cur] + 1) * 10 + entryWeight[cur] * 5;
                outItems[found].parentBookIndex = parent[cur];
                found++;
            }
        }
        if (depth[cur] < maxDepth) {
            int e = graph.getHeadEdge(cur);
            while (e != -1) {
                opsCount++;
                const AdjEdgeNode& edge = graph.getEdgeNode(e);
                int nxt = edge.toVertex;
                if (!visited[nxt]) {
                    depth[nxt] = depth[cur] + 1;
                    parent[nxt] = cur;
                    entryWeight[nxt] = edge.weight;
                    stk.push(nxt);
                }
                e = edge.nextEdge;
            }
        }
    }
    delete[] entryWeight; delete[] parent; delete[] depth; delete[] visited;
    return found;
}

} // namespace GraphTraversal

namespace GraphTests {

TestStats runAllTests() {
    TestStats stats = {0, 0, 0};
    Utilities::printSubHeader("MEMBER 3: GRAPH, QUEUE, STACK, BFS & DFS UNIT TESTS");

    CustomQueue q(3);
    int val = 0;
    Utilities::reportTestResult(stats, "Empty queue dequeue fails", !q.dequeue(val));
    q.enqueue(10); q.enqueue(20); q.enqueue(30);
    Utilities::reportTestResult(stats, "Full queue rejects 4th enqueue", !q.enqueue(40));
    q.dequeue(val);
    Utilities::reportTestResult(stats, "Queue FIFO order preserved", val == 10);

    CustomStack stk(2);
    Utilities::reportTestResult(stats, "Empty stack pop fails", !stk.pop(val));
    stk.push(5); stk.push(15);
    Utilities::reportTestResult(stats, "Full stack rejects 3rd push", !stk.push(25));
    stk.pop(val);
    Utilities::reportTestResult(stats, "Stack LIFO order preserved", val == 15);

    BookGraph* g = new BookGraph(20, 100);
    Catalogue* cat = new Catalogue(20, 53);
    RelatedBookItem out[16];
    long long ops = 0;

    g->reset(0, 2);
    Utilities::reportTestResult(stats, "Empty graph has 0 components", g->countConnectedComponents() == 0);
    Utilities::reportTestResult(stats, "BFS on empty graph returns 0",
                                GraphTraversal::discoverRelatedBFS(*g, *cat, 0, 2, NULL, 0, out, 16, ops) == 0);

    char err[128];
    for (int i = 0; i < 5; i++) {
        Book b;
        BookModel::initEmptyBook(b);
        b.bookId = 301 + i;
        char prefix[13];
        sprintf(prefix, "97800000030%d", i);
        Utilities::computeIsbn13CheckDigit(prefix, b.isbn);
        sprintf(b.title, "Book %d", i);
        Utilities::safeCopy(b.author, "Author", MAX_AUTHOR_LEN);
        Utilities::safeCopy(b.genre, "Algorithms", MAX_GENRE_LEN);
        Utilities::safeCopy(b.description, "Test book", MAX_DESC_LEN);
        b.rating = 4.5; b.popularity = 10; b.readingTimeMinutes = 100;
        b.available = true; b.active = true;
        cat->addBook(b, err, 128);
    }

    g->reset(1, 2);
    Utilities::reportTestResult(stats, "Single-vertex graph has 1 component and no cycle",
                                g->countConnectedComponents() == 1 && !g->hasCycle());

    g->reset(5, 1);
    g->addUndirectedEdge(0, 1, 3);
    g->addUndirectedEdge(1, 2, 2);
    g->addUndirectedEdge(2, 0, 2);
    g->addUndirectedEdge(3, 4, 4);

    Utilities::reportTestResult(stats, "Disconnected graph detects 2 components", g->countConnectedComponents() == 2);
    Utilities::reportTestResult(stats, "Graph cycle detected accurately", g->hasCycle());
    Utilities::reportTestResult(stats, "BFS depth=1 discovers 2 direct neighbors",
                                GraphTraversal::discoverRelatedBFS(*g, *cat, 0, 1, NULL, 0, out, 16, ops) == 2);
    int excluded[1] = { 302 };
    Utilities::reportTestResult(stats, "BFS excludes already-read book ID 302",
                                GraphTraversal::discoverRelatedBFS(*g, *cat, 0, 2, excluded, 1, out, 16, ops) == 1);
    Utilities::reportTestResult(stats, "DFS traverses reachable component without infinite loop",
                                GraphTraversal::traverseDFS(*g, *cat, 0, 3, NULL, 0, out, 16, ops) == 2);

    delete cat;
    delete g;
    cout << "  Member 3 Tests: " << stats.passedTests << "/" << stats.totalTests << " passed.\n";
    return stats;
}

} // namespace GraphTests
