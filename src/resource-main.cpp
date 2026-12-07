#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <cctype>
#include "data.h"
#include "greedy.h"
#include "graph.h"
#include <chrono>
#include <iomanip>
#include <limits>
using namespace std;
 

void baseTests(DataBuilder& data, int i) {
    GreedyAllocator greedy(data);
    FlowAllocator flow(data);
    vector<string> cases_small = {"normal", "scarcity", "conflict", "blank"};
    vector<string> cases_large = {"conflict", "scarcity", "normal", "medium", "dense", "large"};
    unordered_map<string, double> greedy_times; unordered_map<string, double> graph_times; 
    double accumulated_times; int repetitions = 10; 
    auto start = chrono::steady_clock::now();
    auto end = chrono::steady_clock::now();
    auto duration = chrono::duration_cast<chrono::microseconds>(end - start);
    switch (i)
    {
    case 1:
        // Test 1
        cout << "Base data load and allocation test:" << endl;
        data.loadAll("../data/test0/", "sample0");
        data.printAll();

        cout << endl << "== Greedy allocation ==" << endl;
        start = chrono::steady_clock::now();
        greedy.run();
        end = chrono::steady_clock::now();
        greedy.printResults();
        duration = chrono::duration_cast<chrono::microseconds>(end - start);
        cout << "Elapsed: " << (double)duration.count()/1000.0 << " ms" << endl;

        cout << endl << "== Graph flow allocation ==" << endl;
        start = chrono::steady_clock::now();
        flow.run(true);      // true = print augmenting paths
        end = chrono::steady_clock::now();
        flow.printResults();
        duration = chrono::duration_cast<chrono::microseconds>(end - start);
        cout << "Elapsed: " << (double)duration.count()/1000.0 << " ms" << endl;

        data.clearAll(); cout << "Data cleared" << endl;
        break;
    case 2:
        // Test 1.1
        cout << "Test cases for greedy vs graph flow allocation: small inputs";
        for (string c : cases_small) {
            cout << endl;
            cout << "== Test case: " << c << " ==" << endl;
            data.loadAll("../tests/" + c + "/", c);

            cout << "-- Greedy --" << endl;
            start = chrono::steady_clock::now();
            greedy.run();
            end = chrono::steady_clock::now();
            greedy.printResults();
            duration = chrono::duration_cast<chrono::microseconds>(end - start);
            cout << "Elapsed: " << (double)duration.count()/1000.0 << " ms" << endl;

            cout << "-- Graph flow --" << endl;

            start = chrono::steady_clock::now();
            flow.run();
            end = chrono::steady_clock::now();
            flow.printResults();
            duration = chrono::duration_cast<chrono::microseconds>(end - start);
            cout << "Elapsed: " << (double)duration.count()/1000.0 << " ms" << endl;

            data.clearAll();
        }
        break;
    case 3:
        // Test 1.2
        cout << "Test cases for greedy vs graph flow allocation: large inputs";
        for (string c : cases_large) {
            cout << endl;
            cout << "== Test case: " << c << " ==" << endl;
            data.loadAll("../tests/" + c + "/", c);

            cout << "-- Greedy --" << endl;
            start = chrono::steady_clock::now();
            greedy.run();
            end = chrono::steady_clock::now();
            //greedy.printResults();
            duration = chrono::duration_cast<chrono::microseconds>(end - start);
            cout << "Elapsed: " << (double)duration.count()/1000.0 << " ms" << endl;

            cout << "-- Graph flow --" << endl;

            start = chrono::steady_clock::now();
            flow.run();
            end = chrono::steady_clock::now();
            //flow.printResults();
            duration = chrono::duration_cast<chrono::microseconds>(end - start);
            cout << "Elapsed: " << (double)duration.count()/1000.0 << " ms" << endl;

            data.clearAll();
        }
        break;
    case 4:
        // Test 2
        cout << "Repetition of test cases - Average execution times" << endl;
        for (string c : cases_large) {
            cout << "Current test: " << c << flush;
            data.loadAll("../tests/" + c + "/", c);
            accumulated_times = 0.0;
            for (int r = 0; r < repetitions; r++) {
                start = chrono::steady_clock::now();
                greedy.run();
                end = chrono::steady_clock::now();
                duration = chrono::duration_cast<chrono::microseconds>(end - start);
                accumulated_times += (double)duration.count()/1000.0;
            }
            greedy_times[c] = accumulated_times/(double)repetitions;
            accumulated_times = 0.0;
            for (int r = 0; r < repetitions; r++) {
                start = chrono::steady_clock::now();
                flow.run();
                end = chrono::steady_clock::now();
                duration = chrono::duration_cast<chrono::microseconds>(end - start);
                accumulated_times += (double)duration.count()/1000.0;
            }
            graph_times[c] = accumulated_times/(double)repetitions;
            data.clearAll();
            cout << "\r" << string(30, ' ') << "\r" << flush;
        }
        cout << endl << "Printing results..." << endl;
        cout << left  << setw(10) << "Test"
             << right << setw(9) << "Greedy"
             << right << setw(9) << "Graph" << '\n';
        for (string c : cases_large) {
            cout << left  << setw(10) << c
                 << right << setw(9) << fixed << setprecision(3) << greedy_times[c]
                 << right << setw(9) << fixed << setprecision(3) << graph_times[c] << '\n';
        }
        break;
    default:
        cout << "Invalid selection." << endl;
        break;
    }
};

// ---------- command helpers ----------

string toLower(string s) {
    for (char& ch : s) ch = (char)tolower((unsigned char)ch);
    return s;
}

bool hasData(const DataBuilder& data) {
    return !data.getDepots().empty() || !data.getDisasters().empty() || !data.getRoutes().empty();
}

void printHelp() {
    cout << "Commands:" << endl;
    cout << "load <folder> <tag>   load disasters_<tag>.csv, supplies_<tag>.csv, routes_<tag>.csv" << endl;
    cout << "Usage: load ../tests/<name>   e.g. load ../tests/conflict" << endl;
    cout << "sample - load the sample data" << endl;
    cout << "show  - print the loaded data" << endl;
    cout << "greedy - run greedy allocation" << endl;
    cout << "graph [paths] - run graph flow allocation (paths = show augmenting paths)" << endl;
    cout << "compare - run both allocations" << endl;
    cout << "tests small|large - run the small or large test cases" << endl;
    cout << "times - average execution times over repeated runs" << endl;
    cout << "clear - clear the loaded data" << endl;
    cout << "help  - show this list" << endl;
    cout << "quit  - exit the program" << endl;
}

// Replaces any loaded data with the files from dir. Leaves nothing half-loaded on failure.
void loadData(DataBuilder& data, string dir, const string& tag, string& loadedName) {
    if (dir.back() != '/' && dir.back() != '\\') dir += '/';
    data.clearAll();
    if (!data.loadAll(dir, tag)) {
        data.clearAll();
        loadedName = "";
        cout << "Could not load '" << tag << "' from " << dir << endl;
        return;
    }
    loadedName = tag;
    cout << "Loaded '" << tag << "': " << data.getDepots().size() << " depots, "
         << data.getDisasters().size() << " disasters, "
         << data.getRoutes().size() << " routes." << endl;
}

void run_greedy(const DataBuilder& data) {
    GreedyAllocator greedy(data);
    cout << "== Greedy allocation ==" << endl;
    auto start = chrono::steady_clock::now();
    greedy.run();
    auto end = chrono::steady_clock::now();
    greedy.printResults();
    auto duration = chrono::duration_cast<chrono::microseconds>(end - start);
    cout << "Elapsed: " << (double)duration.count()/1000.0 << " ms" << endl;
}

void run_graph_flow(const DataBuilder& data, bool showPaths) {
    FlowAllocator flow(data);
    cout << "== Graph flow allocation ==" << endl;
    auto start = chrono::steady_clock::now();
    flow.run(showPaths);
    auto end = chrono::steady_clock::now();
    flow.printResults();
    auto duration = chrono::duration_cast<chrono::microseconds>(end - start);
    cout << "Elapsed: " << (double)duration.count()/1000.0 << " ms" << endl;
}

// ---------- main: command loop ----------

int main() {
    DataBuilder data;
    data.clearAll();
    string loadedName = "";

    cout << "--------- Emergency Resource Allocation -----------" << endl;
    cout << "Type 'help' to see the commands." << endl;

    string line;
    while (true) {
        cout << endl << (loadedName.empty() ? "" : "[" + loadedName + "] ") << "> ";
        if (!getline(cin, line)) break;           // input ended

        istringstream in(line);
        string cmd;
        if (!(in >> cmd)) continue;               // empty line
        cmd = toLower(cmd);

        vector<string> args;
        string word;
        while (in >> word) args.push_back(word);

        if (cmd == "quit" || cmd == "exit") {
            break;
        }
        else if (cmd == "help") {
            printHelp();
        }
        else if (cmd == "load") {
            if (args.empty()) {
                cout << "Usage: load ../tests/<name>   e.g. load ../tests/conflict" << endl;
            } else {
                string dir = args[0];
                string tag;
                if (args.size() >= 2) {
                    tag = args[1];
                } else {
                    // no tag given: use the folder's name, e.g. ../tests/conflict -> conflict
                    string trimmed = dir;
                    while (!trimmed.empty() && (trimmed.back() == '/' || trimmed.back() == '\\'))
                        trimmed.pop_back();
                    size_t slash = trimmed.find_last_of("/\\");
                    tag = (slash == string::npos) ? trimmed : trimmed.substr(slash + 1);
                }
                loadData(data, dir, tag, loadedName);
            }
        }
        else if (cmd == "sample") {
            loadData(data, "../data/test0/", "sample0", loadedName);
        }
        else if (cmd == "clear") {
            data.clearAll();
            loadedName = "";
            cout << "Data cleared." << endl;
        }
        else if (cmd == "show" || cmd == "greedy" || cmd == "graph" || cmd == "compare") {
            if (!hasData(data)) {
                cout << "No data loaded. Use 'load' or 'sample' first." << endl;
            }
            else if (cmd == "show") {
                data.printAll();
            }
            else if (cmd == "greedy") {
                run_greedy(data);
            }
            else if (cmd == "graph") {
                bool showPaths = !args.empty() && toLower(args[0]) == "paths";
                run_graph_flow(data, showPaths);
            }
            else {
                run_greedy(data);
                cout << endl;
                run_graph_flow(data, false);
            }
        }
        else if (cmd == "tests") {
            string which = args.empty() ? "" : toLower(args[0]);
            DataBuilder testData;                 // separate data, so loaded data is kept
            if (which == "small") baseTests(testData, 2);
            else if (which == "large") baseTests(testData, 3);
            else cout << "Usage: tests small|large" << endl;
        }
        else if (cmd == "times") {
            DataBuilder testData;
            baseTests(testData, 4);
        }
        else {
            cout << "Unknown command '" << cmd << "'. Type 'help' to see the commands." << endl;
        }
    }

    cout << "Thank you. Goodbye!" << endl;
    return 0;
}