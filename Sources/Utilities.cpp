#include "../Headers/Utilities.h"
#include <iostream>
#include <cstdlib>
#include <cstring>
#include <iomanip>
#include <cstdio>
#include <cctype>

using namespace std;

namespace Utilities {

void safeCopy(char* dest, const char* src, int maxLen) {
    if (dest == NULL || maxLen <= 0) return;
    if (src == NULL) {
        dest[0] = '\0';
        return;
    }
    int i = 0;
    while (i < maxLen - 1 && src[i] != '\0') {
        dest[i] = src[i];
        i++;
    }
    dest[i] = '\0';
}

void safeConcat(char* dest, const char* src, int maxLen) {
    if (dest == NULL || src == NULL || maxLen <= 0) return;
    int dLen = 0;
    while (dLen < maxLen - 1 && dest[dLen] != '\0') dLen++;
    int i = 0;
    while (dLen < maxLen - 1 && src[i] != '\0') {
        dest[dLen] = src[i];
        dLen++;
        i++;
    }
    dest[dLen] = '\0';
}

void trimWhitespace(char* str) {
    if (str == NULL) return;
    int len = (int)strlen(str);
    int start = 0;
    while (start < len && isspace((unsigned char)str[start])) start++;
    int end = len - 1;
    while (end >= start && isspace((unsigned char)str[end])) end--;
    int idx = 0;
    for (int i = start; i <= end; i++) str[idx++] = str[i];
    str[idx] = '\0';
}

void toLowerStr(const char* src, char* dest, int maxLen) {
    if (dest == NULL || maxLen <= 0) return;
    if (src == NULL) {
        dest[0] = '\0';
        return;
    }
    int i = 0;
    while (i < maxLen - 1 && src[i] != '\0') {
        dest[i] = (char)tolower((unsigned char)src[i]);
        i++;
    }
    dest[i] = '\0';
}

bool equalsIgnoreCase(const char* a, const char* b) {
    if (a == NULL || b == NULL) return false;
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i])) return false;
        i++;
    }
    return a[i] == '\0' && b[i] == '\0';
}

bool containsIgnoreCase(const char* haystack, const char* needle) {
    if (haystack == NULL || needle == NULL) return false;
    if (needle[0] == '\0') return true;
    int hLen = (int)strlen(haystack);
    int nLen = (int)strlen(needle);
    if (nLen > hLen) return false;
    for (int i = 0; i <= hLen - nLen; i++) {
        bool match = true;
        for (int j = 0; j < nLen; j++) {
            if (tolower((unsigned char)haystack[i + j]) != tolower((unsigned char)needle[j])) {
                match = false;
                break;
            }
        }
        if (match) return true;
    }
    return false;
}

int compareIgnoreCase(const char* a, const char* b) {
    if (a == NULL && b == NULL) return 0;
    if (a == NULL) return -1;
    if (b == NULL) return 1;
    int i = 0;
    while (a[i] != '\0' && b[i] != '\0') {
        int ca = tolower((unsigned char)a[i]);
        int cb = tolower((unsigned char)b[i]);
        if (ca != cb) return ca - cb;
        i++;
    }
    return tolower((unsigned char)a[i]) - tolower((unsigned char)b[i]);
}

bool isBlankString(const char* str) {
    if (str == NULL) return true;
    for (int i = 0; str[i] != '\0'; i++) {
        if (!isspace((unsigned char)str[i])) return false;
    }
    return true;
}

void stripCommasAndNewlines(char* str) {
    if (str == NULL) return;
    for (int i = 0; str[i] != '\0'; i++) {
        if (str[i] == ',' || str[i] == '\n' || str[i] == '\r') str[i] = ' ';
    }
}

void normalizeIsbn(const char* raw, char* clean, int maxLen) {
    if (clean == NULL || maxLen <= 0) return;
    if (raw == NULL) {
        clean[0] = '\0';
        return;
    }
    int idx = 0;
    for (int i = 0; raw[i] != '\0' && idx < maxLen - 1; i++) {
        char c = raw[i];
        if (isdigit((unsigned char)c) || c == 'X' || c == 'x') {
            clean[idx++] = (char)toupper((unsigned char)c);
        }
    }
    clean[idx] = '\0';
}

bool validateIsbnFormat(const char* raw) {
    char clean[MAX_ISBN_LEN];
    normalizeIsbn(raw, clean, MAX_ISBN_LEN);
    int len = (int)strlen(clean);
    if (len == 10) {
        int sum = 0;
        for (int i = 0; i < 9; i++) {
            if (!isdigit((unsigned char)clean[i])) return false;
            sum += (10 - i) * (clean[i] - '0');
        }
        int last = 0;
        if (clean[9] == 'X') last = 10;
        else if (isdigit((unsigned char)clean[9])) last = clean[9] - '0';
        else return false;
        sum += last;
        return (sum % 11) == 0;
    } else if (len == 13) {
        int sum = 0;
        for (int i = 0; i < 13; i++) {
            if (!isdigit((unsigned char)clean[i])) return false;
            int digit = clean[i] - '0';
            sum += (i % 2 == 0) ? digit : (digit * 3);
        }
        return (sum % 10) == 0;
    }
    return false;
}

bool validateDateString(const char* dateStr) {
    if (dateStr == NULL || (int)strlen(dateStr) != 10) return false;
    if (dateStr[4] != '-' || dateStr[7] != '-') return false;
    for (int i = 0; i < 10; i++) {
        if (i == 4 || i == 7) continue;
        if (!isdigit((unsigned char)dateStr[i])) return false;
    }
    int year = (dateStr[0] - '0') * 1000 + (dateStr[1] - '0') * 100 +
               (dateStr[2] - '0') * 10 + (dateStr[3] - '0');
    int month = (dateStr[5] - '0') * 10 + (dateStr[6] - '0');
    int day = (dateStr[8] - '0') * 10 + (dateStr[9] - '0');
    if (year < 1900 || year > 2100 || month < 1 || month > 12) return false;
    int daysInMonth[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    bool leap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    if (leap && month == 2) return (day >= 1 && day <= 29);
    return (day >= 1 && day <= daysInMonth[month - 1]);
}

void getCurrentDateStr(char* out, int maxLen) {
    time_t now = time(NULL);
    struct tm* t = localtime(&now);
    if (t != NULL && maxLen >= 11) {
        sprintf(out, "%04d-%02d-%02d", t->tm_year + 1900, t->tm_mon + 1, t->tm_mday);
    } else {
        safeCopy(out, "2026-12-16", maxLen);
    }
}

void getCurrentTimestampStr(char* out, int maxLen) {
    time_t now = time(NULL);
    struct tm* t = localtime(&now);
    if (t != NULL && maxLen >= 20) {
        sprintf(out, "%04d-%02d-%02d %02d:%02d:%02d",
                t->tm_year + 1900, t->tm_mon + 1, t->tm_mday,
                t->tm_hour, t->tm_min, t->tm_sec);
    } else {
        safeCopy(out, "2026-12-16 00:00:00", maxLen);
    }
}

void clearInputStream() {
    cin.clear();
    int ch;
    while ((ch = cin.get()) != '\n' && ch != EOF) {}
}

bool readIntSafe(const char* prompt, int& outVal, int minVal, int maxVal) {
    char buffer[64];
    while (true) {
        cout << prompt;
        if (!cin.getline(buffer, 64)) {
            if (cin.eof()) return false;
            clearInputStream();
            cout << "  [Error] Invalid input stream. Try again.\n";
            continue;
        }
        trimWhitespace(buffer);
        if (buffer[0] == '\0') {
            cout << "  [Error] Input cannot be empty.\n";
            continue;
        }
        char* endPtr = NULL;
        long parsed = strtol(buffer, &endPtr, 10);
        if (endPtr == buffer || *endPtr != '\0') {
            cout << "  [Error] Please enter a valid integer.\n";
            continue;
        }
        if (parsed < minVal || parsed > maxVal) {
            cout << "  [Error] Value must be between " << minVal << " and " << maxVal << ".\n";
            continue;
        }
        outVal = (int)parsed;
        return true;
    }
}

bool readDoubleSafe(const char* prompt, double& outVal, double minVal, double maxVal) {
    char buffer[64];
    while (true) {
        cout << prompt;
        if (!cin.getline(buffer, 64)) {
            if (cin.eof()) return false;
            clearInputStream();
            cout << "  [Error] Invalid input stream. Try again.\n";
            continue;
        }
        trimWhitespace(buffer);
        if (buffer[0] == '\0') {
            cout << "  [Error] Input cannot be empty.\n";
            continue;
        }
        char* endPtr = NULL;
        double parsed = strtod(buffer, &endPtr);
        if (endPtr == buffer || *endPtr != '\0') {
            cout << "  [Error] Please enter a valid number.\n";
            continue;
        }
        if (parsed < minVal || parsed > maxVal) {
            cout << "  [Error] Value must be between " << minVal << " and " << maxVal << ".\n";
            continue;
        }
        outVal = parsed;
        return true;
    }
}

bool readLineSafe(const char* prompt, char* outBuf, int maxLen, bool allowEmpty) {
    while (true) {
        cout << prompt;
        if (!cin.getline(outBuf, maxLen)) {
            if (cin.eof()) return false;
            clearInputStream();
            cout << "  [Error] Input too long or invalid. Max " << (maxLen - 1) << " chars.\n";
            continue;
        }
        trimWhitespace(outBuf);
        if (!allowEmpty && isBlankString(outBuf)) {
            cout << "  [Error] Field cannot be empty.\n";
            continue;
        }
        return true;
    }
}

void printHorizontalLine(int width, char ch) {
    for (int i = 0; i < width; i++) cout << ch;
    cout << "\n";
}

void printSectionHeader(const char* title) {
    cout << "\n";
    printHorizontalLine(78, '=');
    cout << "  " << title << "\n";
    printHorizontalLine(78, '=');
}

void printSubHeader(const char* title) {
    cout << "\n";
    printHorizontalLine(78, '-');
    cout << "  " << title << "\n";
    printHorizontalLine(78, '-');
}

unsigned int nextRand(unsigned int& state) {
    state = state * 1664525u + 1013904223u;
    return state;
}

double elapsedMs(clock_t startTick, clock_t endTick) {
    return ((double)(endTick - startTick) * 1000.0) / (double)CLOCKS_PER_SEC;
}

void truncateForDisplay(const char* src, char* dest, int maxDisplay) {
    int len = (int)strlen(src);
    if (len <= maxDisplay) {
        safeCopy(dest, src, maxDisplay + 1);
    } else if (maxDisplay >= 4) {
        for (int i = 0; i < maxDisplay - 3; i++) dest[i] = src[i];
        dest[maxDisplay - 3] = '.';
        dest[maxDisplay - 2] = '.';
        dest[maxDisplay - 1] = '.';
        dest[maxDisplay] = '\0';
    } else {
        safeCopy(dest, src, maxDisplay + 1);
    }
}

void computeIsbn13CheckDigit(const char* twelveDigits, char* outIsbn13) {
    int sum = 0;
    for (int i = 0; i < 12; i++) {
        outIsbn13[i] = twelveDigits[i];
        int d = twelveDigits[i] - '0';
        sum += (i % 2 == 0) ? d : (d * 3);
    }
    int check = (10 - (sum % 10)) % 10;
    outIsbn13[12] = (char)('0' + check);
    outIsbn13[13] = '\0';
}

void reportTestResult(TestStats& stats, const char* testName, bool condition) {
    stats.totalTests++;
    if (condition) {
        stats.passedTests++;
        cout << "  [PASS] " << testName << "\n";
    } else {
        stats.failedTests++;
        cout << "  [FAIL] " << testName << "\n";
    }
}

} // namespace Utilities

AuditLogger::AuditLogger() {
    entries = new AuditEntry[MAX_AUDIT_LOGS];
    count = 0;
    nextId = 1;
}

AuditLogger::~AuditLogger() {
    delete[] entries;
}

void AuditLogger::log(const char* actor, const char* action, const char* details) {
    int idx = count < MAX_AUDIT_LOGS ? count : (MAX_AUDIT_LOGS - 1);
    if (count >= MAX_AUDIT_LOGS) {
        for (int i = 0; i < MAX_AUDIT_LOGS - 1; i++) entries[i] = entries[i + 1];
    } else {
        count++;
    }
    entries[idx].entryId = nextId++;
    Utilities::getCurrentTimestampStr(entries[idx].timestamp, 24);
    Utilities::safeCopy(entries[idx].actor, actor, MAX_USERNAME_LEN);
    Utilities::safeCopy(entries[idx].action, action, 64);
    Utilities::safeCopy(entries[idx].details, details, 128);
}

int AuditLogger::getCount() const {
    return count;
}

void AuditLogger::displayRecent(int maxToShow) const {
    Utilities::printSubHeader("SYSTEM AUDIT LOG");
    if (count == 0) {
        cout << "  No audit events recorded yet.\n";
        return;
    }
    int start = count - maxToShow;
    if (start < 0) start = 0;
    cout << left << setw(6) << "ID"
         << setw(21) << "Timestamp"
         << setw(16) << "Actor"
         << setw(22) << "Action"
         << "Details\n";
    Utilities::printHorizontalLine(95, '-');
    for (int i = start; i < count; i++) {
        cout << left << setw(6) << entries[i].entryId
             << setw(21) << entries[i].timestamp
             << setw(16) << entries[i].actor
             << setw(22) << entries[i].action
             << entries[i].details << "\n";
    }
}
