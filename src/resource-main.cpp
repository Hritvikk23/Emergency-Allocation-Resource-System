#include <iostream>
#include <vector>
#include <string>
#include "data.h"
#include "greedy.h"
#include "graph.h"
#include <chrono>
#include <iomanip>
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
    case 0:
        // Test 0
        cout << "Base data load and allocation test:" << endl;
        data.loadAll("../data/test0/", "sample0");
        data.printAll();

        cout << endl << "== Greedy allocation ==" << endl;
        start = chrono::steady_clock::now();
        greedy.run();
        greedy.printResults();
        end = chrono::steady_clock::now();
        duration = chrono::duration_cast<chrono::microseconds>(end - start);
        cout << "Elapsed: " << (double)duration.count()/1000.0 << " ms" << endl;

        cout << endl << "== Graph flow allocation ==" << endl;
        start = chrono::steady_clock::now();
        flow.run(true);      // true = print augmenting paths
        flow.printResults();
        end = chrono::steady_clock::now();
        duration = chrono::duration_cast<chrono::microseconds>(end - start);
        cout << "Elapsed: " << (double)duration.count()/1000.0 << " ms" << endl;

        data.clearAll(); cout << "Data cleared" << endl;
        break;
    case 1:
        // Test 1.1
        cout << "Test cases for greedy vs graph flow allocation: small inputs";
        for (string c : cases_small) {
            cout << endl;
            cout << "== Test case: " << c << " ==" << endl;
            data.loadAll("../tests/" + c + "/", c);

            cout << "-- Greedy --" << endl;
            start = chrono::steady_clock::now();
            greedy.run();
            greedy.printResults();
            end = chrono::steady_clock::now();
            duration = chrono::duration_cast<chrono::microseconds>(end - start);
            cout << "Elapsed: " << (double)duration.count()/1000.0 << " ms" << endl;

            cout << "-- Graph flow --" << endl;

            start = chrono::steady_clock::now();
            flow.run();
            flow.printResults();
            end = chrono::steady_clock::now();
            duration = chrono::duration_cast<chrono::microseconds>(end - start);
            cout << "Elapsed: " << (double)duration.count()/1000.0 << " ms" << endl;

            data.clearAll();
        }
        break;
    case 2:
        // Test 1.2
        cout << "Test cases for greedy vs graph flow allocation: large inputs";
        for (string c : cases_large) {
            cout << endl;
            cout << "== Test case: " << c << " ==" << endl;
            data.loadAll("../tests/" + c + "/", c);

            cout << "-- Greedy --" << endl;
            start = chrono::steady_clock::now();
            greedy.run();
            //greedy.printResults();
            end = chrono::steady_clock::now();
            duration = chrono::duration_cast<chrono::microseconds>(end - start);
            cout << "Elapsed: " << (double)duration.count()/1000.0 << " ms" << endl;

            cout << "-- Graph flow --" << endl;

            start = chrono::steady_clock::now();
            flow.run();
            //flow.printResults();
            end = chrono::steady_clock::now();
            duration = chrono::duration_cast<chrono::microseconds>(end - start);
            cout << "Elapsed: " << (double)duration.count()/1000.0 << " ms" << endl;

            data.clearAll();
        }
        break;
    case 3:
        // Test 3
        cout << "Repetition of test cases - Average execution times" << endl;
        for (string c : cases_large) {
            cout << "Current test: " << c << flush;
            data.loadAll("../tests/" + c + "/", c);
            accumulated_times = 0.0;
            for (int i = 0; i < repetitions; i++) {
                start = chrono::steady_clock::now();
                greedy.run();
                end = chrono::steady_clock::now();
                duration = chrono::duration_cast<chrono::microseconds>(end - start);
                accumulated_times += (double)duration.count()/1000.0;
            }
            greedy_times[c] = accumulated_times/(double)repetitions;
            accumulated_times = 0.0;
            for (int i = 0; i < repetitions; i++) {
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

int main() {
    DataBuilder data;
    data.clearAll();
    int nTest;
    cout << "Test type (0: Base data load; 1: Small test cases; 2: Large test cases; 3: Time averages): ";
    cin >> nTest;

    baseTests(data, nTest);
    return 0;
}