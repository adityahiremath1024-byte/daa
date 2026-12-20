#ifndef BOOK_GRAPH_H
#define BOOK_GRAPH_H

#include "Models.h"
#include "Catalogue.h"

class CustomQueue {
private:
    int* data;
    int capacity;
    int frontIdx;
    int rearIdx;
    int count;

public:
    CustomQueue(int cap = MAX_QUEUE_SIZE);
    ~CustomQueue();
    void clear();
    bool isEmpty() const;
    bool isFull() const;
    int size() const;
    bool enqueue(int val);
    bool dequeue(int& outVal);
    bool peek(int& outVal) const;
};

class CustomStack {
private:
    int* data;
    int capacity;
    int topIdx;

public:
    CustomStack(int cap = MAX_STACK_SIZE);
    ~CustomStack();
    void clear();
    bool isEmpty() const;
    bool isFull() const;
    int size() const;
    bool push(int val);
    bool pop(int& outVal);
    bool peek(int& outVal) const;
};

class BorrowHistory {
private:
    BorrowRecord* records;
    int capacity;
    int count;
    int nextRecordId;

public:
    BorrowHistory(int cap = MAX_BORROW_RECORDS);
    ~BorrowHistory();
    void clear();
    int getCount() const;
    int getCapacity() const;
    const BorrowRecord* getRecordAt(int idx) const;

    bool addRecord(int userId, int bookId, const char* borrowDate, const char* returnDate, bool returned, int ratingGiven);
    bool markReturned(int userId, int bookId, const char* returnDate, int ratingGiven);
    int countCommonBorrowers(int bookIdA, int bookIdB) const;
    int getUserBorrowedBookIds(int userId, int* outBookIds, int maxOut, bool onlyActive) const;
    void displayUserRecords(int userId, const Catalogue& cat) const;
    bool saveToFile(const char* filename) const;
    int loadFromFile(const char* filename);
    void seedDefaultHistory();
};

struct AdjEdgeNode {
    int toVertex;
    int weight;
    int nextEdge;
};

class BookGraph {
private:
    int* headEdge;
    AdjEdgeNode* edgePool;
    int vertexCapacity;
    int edgeCapacity;
    int vertexCount;
    int edgeNodeCount;
    int undirectedEdgeCount;
    int minCommonThreshold;

public:
    BookGraph(int vCap = MAX_GRAPH_VERTICES, int eCap = MAX_GRAPH_EDGES);
    ~BookGraph();

    void reset(int numVertices, int threshold = 2);
    int getVertexCount() const;
    int getUndirectedEdgeCount() const;
    int getMinThreshold() const;
    int getHeadEdge(int v) const;
    const AdjEdgeNode& getEdgeNode(int edgeIdx) const;

    bool hasEdge(int u, int v) const;
    int getEdgeWeight(int u, int v) const;
    bool addUndirectedEdge(int u, int v, int weight);
    void buildFromBorrowHistory(Catalogue& cat, const BorrowHistory& history, int threshold = 2);
    int getVertexDegree(int v) const;
    int countConnectedComponents() const;
    bool hasCycle() const;
    void printStatistics() const;
};

namespace GraphTraversal {
int discoverRelatedBFS(const BookGraph& graph, const Catalogue& cat, int startVertex,
                       int maxDepth, const int* excludeBookIds, int excludeCount,
                       RelatedBookItem* outItems, int maxOut, long long& opsCount);
int traverseDFS(const BookGraph& graph, const Catalogue& cat, int startVertex,
                int maxDepth, const int* excludeBookIds, int excludeCount,
                RelatedBookItem* outItems, int maxOut, long long& opsCount);
}

namespace GraphTests {
TestStats runAllTests();
}

#endif // BOOK_GRAPH_H
