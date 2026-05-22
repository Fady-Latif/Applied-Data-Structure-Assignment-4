#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <unordered_map>
#include <chrono>
#include <algorithm>
#include <iomanip>
#include <sstream>

using namespace std;


string globalText = "";


string highlightMatches(const string& text, const string& pattern,
                        const vector<int>& positions) {
    if (positions.empty()) return text;

    int m = pattern.size();
    // Mark which indices are the start of a match
    vector<bool> isStart(text.size(), false);
    for (int pos : positions) {
        if (pos >= 0 && pos + m <= (int)text.size())
            isStart[pos] = true;
    }

    string result;
    int i = 0;
    while (i < (int)text.size()) {
        if (isStart[i]) {
            result += "[" + text.substr(i, m) + "]";
            i += m;
        } else {
            result += text[i++];
        }
    }
    return result;
}

 
//  Print 
void printStatistics(const string& algorithm,
                     int comparisons,
                     int matches,
                     double elapsedMs) {
    cout << "\n────────────────────────────────\n";
    cout << "  STATISTICS\n";
    cout << "────────────────────────────────\n";
    cout << "  Algorithm    : " << algorithm << "\n";
    cout << "  Comparisons  : " << comparisons << "\n";
    cout << "  Matches found: " << matches << "\n";
    cout << fixed << setprecision(4);
    cout << "  Execution time: " << elapsedMs << " ms\n";
    cout << "────────────────────────────────\n";
}

// Bad Character Table
unordered_map<char, int> buildBadCharTable(const string& pattern) {
    unordered_map<char, int> table;
    int m = pattern.size();
    for (int i = 0; i < m - 1; i++)
        table[pattern[i]] = i;
    return table;
}


//  Boyer-Moore Search
vector<int> boyerMoore(const string& text, const string& pattern,
                       int& comparisons) {
    vector<int> matches;
    comparisons = 0;

    int n = text.size();
    int m = pattern.size();
    if (m == 0 || m > n) return matches;

    auto badChar = buildBadCharTable(pattern);

    int s = 0; 
    while (s <= n - m) {
        int j = m - 1;
        while (j >= 0) {
            comparisons++;
            if (pattern[j] == text[s + j])
                j--;
            else
                break;
        }

        if (j < 0) {
            matches.push_back(s);   
            s += 1;
        } else {
            auto it = badChar.find(text[s + j]);
            int bcShift = (it != badChar.end()) ? j - it->second : j + 1;
            s += max(1, bcShift);
        }
    }
    return matches;
}

//  Rabin-Karp Search
vector<int> rabinKarp(const string& text, const string& pattern,
                      int& comparisons) {
    vector<int> matches;
    comparisons = 0;

    int n = text.size();
    int m = pattern.size();
    if (m == 0 || m > n) return matches;

    const long long BASE  = 31;
    const long long MOD   = 1e9 + 9;

    long long basePow = 1;
    for (int i = 0; i < m - 1; i++)
        basePow = (basePow * BASE) % MOD;

    long long patHash  = 0;
    long long winHash  = 0;
    for (int i = 0; i < m; i++) {
        patHash = (patHash * BASE + pattern[i]) % MOD;
        winHash = (winHash * BASE + text[i])    % MOD;
    }

    for (int i = 0; i <= n - m; i++) {
        comparisons++;
        if (winHash == patHash) {
            bool match = true;
            for (int k = 0; k < m; k++) {
                comparisons++;
                if (text[i + k] != pattern[k]) { match = false; break; }
            }
            if (match) matches.push_back(i);
        }
        if (i < n - m) {
            winHash = (BASE * (winHash - text[i] * basePow % MOD + MOD) + text[i + m]) % MOD;
        }
    }
    return matches;
}

//  1. Load Text File
void loadFile() {
    string filename;
    cout << "\nEnter file name: ";
    cin >> filename;

    ifstream file(filename);
    if (!file.is_open()) {
        cout << "  [Error] Cannot open file: " << filename << "\n";
        return;
    }

    globalText = string((istreambuf_iterator<char>(file)),
                         istreambuf_iterator<char>());
    file.close();
    cout << "  File loaded successfully. (" << globalText.size() << " characters)\n";
}

//  2. Manual Text Input
void manualInput() {
    cout << "\nEnter text (press Enter twice to finish):\n> ";
    cin.ignore();
    string line, fullText;
    while (getline(cin, line)) {
        if (line.empty()) break;
        fullText += line + "\n";
    }
    globalText = fullText;
    cout << "  Text saved. (" << globalText.size() << " characters)\n";
}

// get patterns 
vector<string> getPatterns() {
    vector<string> patterns;
    int count;
    cout << "  How many patterns to search? ";
    cin >> count;
    cin.ignore();
    for (int i = 0; i < count; i++) {
        string p;
        cout << "  Pattern " << (i + 1) << ": ";
        getline(cin, p);
        if (!p.empty()) patterns.push_back(p);
    }
    return patterns;
}

//  3. Boyer-Moore Search Main
void boyerMooreSearch() {
    if (globalText.empty()) {
        cout << "  [!] No text loaded. Please load a file or enter text first.\n";
        return;
    }

    auto patterns = getPatterns();

    for (const auto& pattern : patterns) {
        int comparisons = 0;

        auto start = chrono::high_resolution_clock::now();
        auto positions = boyerMoore(globalText, pattern, comparisons);
        auto end   = chrono::high_resolution_clock::now();
        double ms  = chrono::duration<double, milli>(end - start).count();

        cout << "\n  Pattern: \"" << pattern << "\"\n";
        if (positions.empty()) {
            cout << "  No match found.\n";
        } else {
            cout << "  Matches at indices: ";
            for (int idx : positions) cout << idx << " ";
            cout << "\n";
            cout << "  Highlighted:\n  " << highlightMatches(globalText, pattern, positions) << "\n";
        }
        printStatistics("Boyer-Moore", comparisons, (int)positions.size(), ms);
    }
}

//  4. Rabin-Karp Search Main
void rabinKarpSearch() {
    if (globalText.empty()) {
        cout << "  [!] No text loaded. Please load a file or enter text first.\n";
        return;
    }

    auto patterns = getPatterns();

    for (const auto& pattern : patterns) {
        int comparisons = 0;

        auto start = chrono::high_resolution_clock::now();
        auto positions = rabinKarp(globalText, pattern, comparisons);
        auto end   = chrono::high_resolution_clock::now();
        double ms  = chrono::duration<double, milli>(end - start).count();

        cout << "\n  Pattern: \"" << pattern << "\"\n";
        if (positions.empty()) {
            cout << "  No match found.\n";
        } else {
            cout << "  Matches at indices: ";
            for (int idx : positions) cout << idx << " ";
            cout << "\n";
            cout << "  Highlighted:\n  " << highlightMatches(globalText, pattern, positions) << "\n";
        }
        printStatistics("Rabin-Karp", comparisons, (int)positions.size(), ms);
    }
}

//  5. Compare Algorithms
void compareAlgorithms() {
    if (globalText.empty()) {
        cout << "  [!] No text loaded. Please load a file or enter text first.\n";
        return;
    }

    string pattern;
    cout << "\n  Enter pattern to compare: ";
    cin.ignore();
    getline(cin, pattern);

    // Boyer-Moore
    int cmpBM = 0;
    auto t1s = chrono::high_resolution_clock::now();
    auto posBM = boyerMoore(globalText, pattern, cmpBM);
    auto t1e = chrono::high_resolution_clock::now();
    double msBM = chrono::duration<double, milli>(t1e - t1s).count();

    // Rabin-Karp
    int cmpRK = 0;
    auto t2s = chrono::high_resolution_clock::now();
    auto posRK = rabinKarp(globalText, pattern, cmpRK);
    auto t2e = chrono::high_resolution_clock::now();
    double msRK = chrono::duration<double, milli>(t2e - t2s).count();

    cout << "  COMPARISON RESULTS  |  Pattern: \"" << pattern << "\"\n";
    cout << "══════════════════════════════════════════\n";
    cout << left << setw(20) << "Metric"
         << setw(15) << "Boyer-Moore"
         << setw(15) << "Rabin-Karp" << "\n";
    cout << "──────────────────────────────────────────\n";
    cout << left << setw(20) << "Matches"
         << setw(15) << posBM.size()
         << setw(15) << posRK.size() << "\n";
    cout << left << setw(20) << "Comparisons"
         << setw(15) << cmpBM
         << setw(15) << cmpRK << "\n";
    cout << fixed << setprecision(4);
    cout << left << setw(20) << "Time (ms)"
         << setw(15) << msBM
         << setw(15) << msRK << "\n";
    cout << "══════════════════════════════════════════\n";

  
    if (cmpBM < cmpRK)
        cout << "  ✔ Boyer-Moore performed fewer comparisons.\n";
    else if (cmpRK < cmpBM)
        cout << "  ✔ Rabin-Karp performed fewer comparisons.\n";
    else
        cout << "  Both algorithms performed equal comparisons.\n";

    if (msBM < msRK)
        cout << "  ✔ Boyer-Moore was faster.\n";
    else if (msRK < msBM)
        cout << "  ✔ Rabin-Karp was faster.\n";
    else
        cout << "  Both algorithms ran in equal time.\n";
}

//  Run Built-in Test Cases
void runTestCases() {
    struct TestCase {
        string text, pattern;
        string note;
    };

    vector<TestCase> tests = {
        {"AAAAAAAAA", "AAA",       "Overlapping matches"},
        {"DATA STRUCTURE COURSE", "STRUCTURE", "Single match"},
        {"HELLO WORLD", "TEST",    "No match"},
        {"MISSISSIPPI", "ISSI",    "Multiple matches"},
        {"ALGORITHM",  "RITH",    "No match"},
    };

    cout << "  BUILT-IN TEST CASES\n";
    
    for (auto& tc : tests) {
        int c1 = 0, c2 = 0;
        auto bm = boyerMoore(tc.text, tc.pattern, c1);
        auto rk = rabinKarp (tc.text, tc.pattern, c2);

        cout << "\n  Text   : " << tc.text << "\n";
        cout << "  Pattern: " << tc.pattern << "  [" << tc.note << "]\n";
        if (bm.empty()) {
            cout << "  Result : No match found\n";
        } else {
            cout << "  Indices: ";
            for (int i : bm) cout << i << " ";
            cout << "\n";
            cout << "  Highlighted: " << highlightMatches(tc.text, tc.pattern, bm) << "\n";
        }
        cout << "  BM comparisons: " << c1 << " | RK comparisons: " << c2 << "\n";
        cout << "──────────────────────────────────────────────────────\n";
    }
}

//  Main
int main() {
    int choice;
    do {
   
        cout << "MENU\n";
     
        cout << "1. Load Text File\n";
        cout << "2. Enter Text Manually\n";
        cout << "3. Search Using Boyer-Moore\n";
        cout << "4. Search Using Rabin-Karp\n";
        cout << "5. Compare Algorithms\n";
        cout << "6. Run Built-in Test Cases\n";
        cout << "7. Exit\n";
        cout << "  Choice: ";
        cin >> choice;

        switch (choice) {
            case 1: loadFile();          break;
            case 2: manualInput();       break;
            case 3: boyerMooreSearch();  break;
            case 4: rabinKarpSearch();   break;
            case 5: compareAlgorithms(); break;
            case 6: runTestCases();      break;
            case 7: cout << "  Goodbye!\n"; break;
            default: cout << "  Invalid choice. Try again.\n";
        }
    } while (choice != 7);

    return 0;
}
