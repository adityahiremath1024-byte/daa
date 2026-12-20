#ifndef UTILITIES_H
#define UTILITIES_H

#include "Models.h"
#include <ctime>

namespace Utilities {

void safeCopy(char* dest, const char* src, int maxLen);
void safeConcat(char* dest, const char* src, int maxLen);
void trimWhitespace(char* str);
void toLowerStr(const char* src, char* dest, int maxLen);
bool equalsIgnoreCase(const char* a, const char* b);
bool containsIgnoreCase(const char* haystack, const char* needle);
int compareIgnoreCase(const char* a, const char* b);
bool isBlankString(const char* str);
void stripCommasAndNewlines(char* str);
void normalizeIsbn(const char* raw, char* clean, int maxLen);
bool validateIsbnFormat(const char* raw);
bool validateDateString(const char* dateStr);
void getCurrentDateStr(char* out, int maxLen);
void getCurrentTimestampStr(char* out, int maxLen);
void clearInputStream();
bool readIntSafe(const char* prompt, int& outVal, int minVal, int maxVal);
bool readDoubleSafe(const char* prompt, double& outVal, double minVal, double maxVal);
bool readLineSafe(const char* prompt, char* outBuf, int maxLen, bool allowEmpty);
void printHorizontalLine(int width, char ch);
void printSectionHeader(const char* title);
void printSubHeader(const char* title);
unsigned int nextRand(unsigned int& state);
double elapsedMs(clock_t startTick, clock_t endTick);
void truncateForDisplay(const char* src, char* dest, int maxDisplay);
void computeIsbn13CheckDigit(const char* twelveDigits, char* outIsbn13);
void reportTestResult(TestStats& stats, const char* testName, bool condition);

} // namespace Utilities

class AuditLogger {
private:
    AuditEntry* entries;
    int count;
    int nextId;

public:
    AuditLogger();
    ~AuditLogger();
    void log(const char* actor, const char* action, const char* details);
    int getCount() const;
    void displayRecent(int maxToShow) const;
};

#endif // UTILITIES_H
