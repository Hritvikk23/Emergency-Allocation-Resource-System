#include <iostream>
#include <vector>
#include <string>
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

//main menu
int main() {
    DataBuilder data;
    data.clearAll();
    int nTest;

    while(true){
        cout << "--------- Emergency Resource Allocation----------- "<<endl;
        cout<< "1. Sample data"<<endl;
        cout<<"2. Small test cases"<<endl;
        cout<<"3. Large test cases"<<endl;
        cout<<"4. Average Execution times (repeated runs)"<<endl;
        cout << "0 to exit"<<endl;
        cout << "Choose a test: ";

        //When letters or any other input is entered
        if(!(cin>>nTest)){
            if(cin.eof()) break;
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Sorry, Please enter a number!"<<endl;
            continue;
        }
        if(nTest==0) break;

        baseTests(data, nTest);
    }
    cout<<"Thank you. Goodbye!"<<endl;   
    return 0;
}