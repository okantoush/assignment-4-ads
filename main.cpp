// Assignment 4: String Processing
// Implementation of Boyer-Moore and Rabin-Karp String Matching Algorithms
//
// Features:
//   - Interactive menu (Load File / Manual Input / Boyer-Moore / Rabin-Karp /
//     Compare / Exit)
//   - Single and multiple pattern search
//   - Pattern highlighting using [pattern]
//   - Overlapping match detection
//   - Statistics: number of comparisons, number of matches, execution time, algorithm used

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <chrono>
#include <climits>
#include <iomanip>
#include <algorithm>

using namespace std;

// ---------- Global state ----------
static string g_text = "";   // currently loaded text

// ---------- Statistics container ----------
struct SearchResult {
    string algorithm;
    string pattern;
    vector<int> matches;       // starting indices of matches
    long long comparisons = 0; // number of character / hash comparisons
    double elapsedMs = 0.0;    // execution time in milliseconds
};

// ============================================================
// Boyer-Moore Algorithm (Bad Character Heuristic)
// ============================================================
//
// Classical Boyer-Moore using the bad-character rule. We support overlapping
// matches by advancing only one position after a full match (instead of using
// the shift table at the match), which is what the assignment expects for
// patterns like AAA inside AAAAAA.
SearchResult boyerMoore(const string& text, const string& pattern) {
    SearchResult result;
    result.algorithm = "Boyer-Moore";
    result.pattern = pattern;

    auto start = chrono::high_resolution_clock::now();

    int n = (int)text.size();
    int m = (int)pattern.size();
    if (m == 0 || n == 0 || m > n) {
        auto end = chrono::high_resolution_clock::now();
        result.elapsedMs = chrono::duration<double, milli>(end - start).count();
        return result;
    }

    // Build bad character table: last occurrence of each char in pattern
    const int ALPHABET = 256;
    vector<int> badChar(ALPHABET, -1);
    for (int i = 0; i < m; ++i) {
        badChar[(unsigned char)pattern[i]] = i;
    }

    int s = 0; // shift of pattern relative to text
    while (s <= n - m) {
        int j = m - 1;

        // Compare pattern from right to left
        while (j >= 0) {
            result.comparisons++;
            if (pattern[j] != text[s + j]) break;
            j--;
        }

        if (j < 0) {
            // Full match at index s
            result.matches.push_back(s);
            // Advance by 1 to allow overlapping matches
            s += 1;
        } else {
            // Bad character shift
            int bcShift = j - badChar[(unsigned char)text[s + j]];
            s += max(1, bcShift);
        }
    }

    auto end = chrono::high_resolution_clock::now();
    result.elapsedMs = chrono::duration<double, milli>(end - start).count();
    return result;
}

// ============================================================
// Rabin-Karp Algorithm (Rolling Hash)
// ============================================================
SearchResult rabinKarp(const string& text, const string& pattern) {
    SearchResult result;
    result.algorithm = "Rabin-Karp";
    result.pattern = pattern;

    auto start = chrono::high_resolution_clock::now();

    int n = (int)text.size();
    int m = (int)pattern.size();
    if (m == 0 || n == 0 || m > n) {
        auto end = chrono::high_resolution_clock::now();
        result.elapsedMs = chrono::duration<double, milli>(end - start).count();
        return result;
    }

    const long long d = 256;        // alphabet size
    const long long q = 1000000007; // large prime modulus

    long long h = 1; // d^(m-1) % q
    for (int i = 0; i < m - 1; ++i) h = (h * d) % q;

    long long p = 0; // hash of pattern
    long long t = 0; // hash of current text window
    for (int i = 0; i < m; ++i) {
        p = (d * p + (unsigned char)pattern[i]) % q;
        t = (d * t + (unsigned char)text[i]) % q;
    }

    for (int i = 0; i <= n - m; ++i) {
        result.comparisons++; // count each hash comparison
        if (p == t) {
            // Verify character by character (hash collisions possible)
            int j;
            for (j = 0; j < m; ++j) {
                result.comparisons++;
                if (text[i + j] != pattern[j]) break;
            }
            if (j == m) {
                result.matches.push_back(i);
            }
        }

        // Compute rolling hash for next window
        if (i < n - m) {
            t = (d * (t - (unsigned char)text[i] * h) + (unsigned char)text[i + m]) % q;
            if (t < 0) t += q;
        }
    }

    auto end = chrono::high_resolution_clock::now();
    result.elapsedMs = chrono::duration<double, milli>(end - start).count();
    return result;
}

// ============================================================
// Helpers
// ============================================================

// Build a string with matches wrapped as [pattern]. Supports overlapping
// indices by marking every character covered by any match, then emitting
// brackets at run boundaries.
string highlightMatches(const string& text, const string& pattern,
                        const vector<int>& matches) {
    if (matches.empty()) return text;
    int n = (int)text.size();
    int m = (int)pattern.size();
    vector<char> covered(n, 0);
    for (int idx : matches) {
        for (int k = 0; k < m && idx + k < n; ++k) covered[idx + k] = 1;
    }
    string out;
    out.reserve(n + 2 * (int)matches.size());
    bool inMatch = false;
    for (int i = 0; i < n; ++i) {
        if (covered[i] && !inMatch) { out.push_back('['); inMatch = true; }
        if (!covered[i] && inMatch) { out.push_back(']'); inMatch = false; }
        out.push_back(text[i]);
    }
    if (inMatch) out.push_back(']');
    return out;
}

void printStatistics(const SearchResult& r) {
    cout << "------------------------------------------------------------\n";
    cout << "Algorithm used      : " << r.algorithm << "\n";
    cout << "Pattern             : \"" << r.pattern << "\"\n";
    cout << "Number of matches   : " << r.matches.size() << "\n";
    cout << "Number of comparisons: " << r.comparisons << "\n";
    cout << fixed << setprecision(4);
    cout << "Execution time (ms) : " << r.elapsedMs << "\n";
    if (!r.matches.empty()) {
        cout << "Match indices       : ";
        for (size_t i = 0; i < r.matches.size(); ++i) {
            cout << r.matches[i] << (i + 1 < r.matches.size() ? ", " : "\n");
        }
        for (int idx : r.matches) cout << "Match at index: " << idx << "\n";
    }
    cout << "------------------------------------------------------------\n";
}

// Split a line into patterns separated by commas (allows multi-pattern input)
vector<string> splitPatterns(const string& line) {
    vector<string> out;
    string cur;
    for (char c : line) {
        if (c == ',') {
            // trim spaces
            size_t a = cur.find_first_not_of(" \t");
            size_t b = cur.find_last_not_of(" \t");
            if (a != string::npos) out.push_back(cur.substr(a, b - a + 1));
            cur.clear();
        } else {
            cur.push_back(c);
        }
    }
    size_t a = cur.find_first_not_of(" \t");
    size_t b = cur.find_last_not_of(" \t");
    if (a != string::npos) out.push_back(cur.substr(a, b - a + 1));
    return out;
}

void ensureTextLoaded() {
    if (g_text.empty()) {
        cout << "[!] No text loaded. Please load a file (option 1) or enter text (option 2) first.\n";
    }
}

// ============================================================
// Required interface functions
// ============================================================

void loadFile() {
    cout << "Enter file name: ";
    string fname;
    getline(cin, fname);
    if (fname.empty()) {
        cout << "[!] No file name entered.\n";
        return;
    }
    ifstream f(fname);
    if (!f.is_open()) {
        cout << "[!] Could not open file: " << fname << "\n";
        return;
    }
    stringstream ss;
    ss << f.rdbuf();
    g_text = ss.str();
    cout << "[ok] Loaded " << g_text.size() << " characters from " << fname << ".\n";
}

void manualInput() {
    cout << "Enter text (single line): ";
    string line;
    getline(cin, line);
    g_text = line;
    cout << "[ok] Stored " << g_text.size() << " characters.\n";
}

void boyerMooreSearch() {
    if (g_text.empty()) { ensureTextLoaded(); return; }
    cout << "Enter pattern(s) (separate multiple patterns with commas): ";
    string line;
    getline(cin, line);
    vector<string> patterns = splitPatterns(line);
    if (patterns.empty()) { cout << "[!] No pattern provided.\n"; return; }

    for (const string& p : patterns) {
        SearchResult r = boyerMoore(g_text, p);
        printStatistics(r);
        if (!r.matches.empty()) {
            cout << "Highlighted text:\n";
            cout << highlightMatches(g_text, p, r.matches) << "\n";
        } else {
            cout << "No matches found for \"" << p << "\".\n";
        }
    }
}

void rabinKarpSearch() {
    if (g_text.empty()) { ensureTextLoaded(); return; }
    cout << "Enter pattern(s) (separate multiple patterns with commas): ";
    string line;
    getline(cin, line);
    vector<string> patterns = splitPatterns(line);
    if (patterns.empty()) { cout << "[!] No pattern provided.\n"; return; }

    for (const string& p : patterns) {
        SearchResult r = rabinKarp(g_text, p);
        printStatistics(r);
        if (!r.matches.empty()) {
            cout << "Highlighted text:\n";
            cout << highlightMatches(g_text, p, r.matches) << "\n";
        } else {
            cout << "No matches found for \"" << p << "\".\n";
        }
    }
}

void compareAlgorithms() {
    if (g_text.empty()) { ensureTextLoaded(); return; }
    cout << "Enter pattern(s) to compare (separate multiple patterns with commas): ";
    string line;
    getline(cin, line);
    vector<string> patterns = splitPatterns(line);
    if (patterns.empty()) { cout << "[!] No pattern provided.\n"; return; }

    for (const string& p : patterns) {
        cout << "\n>>> Comparing algorithms for pattern: \"" << p << "\"\n";
        SearchResult bm = boyerMoore(g_text, p);
        SearchResult rk = rabinKarp(g_text, p);
        printStatistics(bm);
        printStatistics(rk);

        cout << "Summary:\n";
        cout << "  Boyer-Moore : " << bm.matches.size() << " matches, "
             << bm.comparisons << " comparisons, "
             << fixed << setprecision(4) << bm.elapsedMs << " ms\n";
        cout << "  Rabin-Karp  : " << rk.matches.size() << " matches, "
             << rk.comparisons << " comparisons, "
             << fixed << setprecision(4) << rk.elapsedMs << " ms\n";

        if (bm.comparisons == rk.comparisons) {
            cout << "  -> Both algorithms used the same number of comparisons.\n";
        } else if (bm.comparisons < rk.comparisons) {
            cout << "  -> Boyer-Moore used fewer comparisons.\n";
        } else {
            cout << "  -> Rabin-Karp used fewer comparisons.\n";
        }
        if (bm.elapsedMs < rk.elapsedMs) {
            cout << "  -> Boyer-Moore was faster.\n";
        } else if (rk.elapsedMs < bm.elapsedMs) {
            cout << "  -> Rabin-Karp was faster.\n";
        } else {
            cout << "  -> Both algorithms ran in the same time.\n";
        }
    }
}

// ============================================================
// Menu
// ============================================================

void printMenu() {
    cout << "\n=============================================\n";
    cout << "   String Matching: Boyer-Moore & Rabin-Karp\n";
    cout << "=============================================\n";
    cout << "1. Load Text File\n";
    cout << "2. Enter Text Manually\n";
    cout << "3. Search Using Boyer-Moore\n";
    cout << "4. Search Using Rabin-Karp\n";
    cout << "5. Compare Algorithms\n";
    cout << "6. Exit\n";
    cout << "Choice: ";
}

int main() {
    while (true) {
        printMenu();
        string choiceLine;
        if (!getline(cin, choiceLine)) break;
        // trim
        size_t a = choiceLine.find_first_not_of(" \t");
        if (a == string::npos) continue;
        char c = choiceLine[a];

        switch (c) {
            case '1': loadFile();          break;
            case '2': manualInput();       break;
            case '3': boyerMooreSearch();  break;
            case '4': rabinKarpSearch();   break;
            case '5': compareAlgorithms(); break;
            case '6':
                cout << "Goodbye.\n";
                return 0;
            default:
                cout << "[!] Invalid choice. Please enter 1-6.\n";
        }
    }
    return 0;
}
