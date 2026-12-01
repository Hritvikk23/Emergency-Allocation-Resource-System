#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <queue>
#include <climits>
#include <algorithm>
#include <unordered_map>
#include <chrono>
#include <iomanip>
using namespace std;
 
class Disaster {
    public:
        string id;
        string type;
        string location;
        int severity;
        int population;
        int food, water, medical, shelter;
        int deadline;

        Disaster(vector<string> records) {
            id         = records[0];
            type       = records[1];
            location   = records[2];
            severity   = stoi(records[3]);
            population = stoi(records[4]);
            food       = stoi(records[5]);
            water      = stoi(records[6]);
            medical    = stoi(records[7]);
            shelter    = stoi(records[8]);
            deadline   = stoi(records[9]);
        }
};

class Depot {
    public:
        string id;
        string name;
        int food, water, medical, shelter;

        Depot(vector<string> records) {
            id      = records[0];
            name    = records[1];
            food    = stoi(records[2]);
            water   = stoi(records[3]);
            medical = stoi(records[4]);
            shelter = stoi(records[5]);
        }
};

class Route {
    public:
        string from; // depot id
        string to;   // disaster id
        double distance;
        double travelTime;
        int capacity;

        Route(vector<string> records) {
            from       = records[0];
            to         = records[1];
            distance   = stod(records[2]);
            travelTime = stod(records[3]);
            capacity   = stoi(records[4]);
        }
};

class DataBuilder {
    private:
        vector<Disaster> disasters;
        vector<Depot> depots;
        vector<Route> routes;

        vector<string> parseCSVLine(const string& line) {
            vector<string> cells;
            string currentCell = "";
            bool insideQuotes = false;

            for (size_t i = 0; i < line.length(); ++i) {
                char ch = line[i];

                if (ch == '"') {
                    if (insideQuotes && i + 1 < line.length() && line[i + 1] == '"') {
                        currentCell += '"';
                        i++;
                    } else {
                        insideQuotes = !insideQuotes;
                    }
                }
                else if (ch == ',' && !insideQuotes) {
                    cells.push_back(currentCell);
                    currentCell = "";
                }
                else if (ch != '\r') {
                    currentCell += ch;
                }
            }

            cells.push_back(currentCell);
            return cells;
        }

        bool readRows(const string& fileName, size_t minCols, vector<vector<string>>& rows) {
            ifstream file(fileName);
            if (!file.is_open()) {
                cerr << "Error: could not open " << fileName << endl;
                return false;
            }
            rows.clear();

            string line;
            bool header = true;
            while (getline(file, line)) {
                if (header) { header = false; continue; }
                if (line.empty()) continue;
                vector<string> cells = parseCSVLine(line);
                if (cells.size() >= minCols) rows.push_back(cells);
            }
            return true;
        }

    public:
        const vector<Disaster>& getDisasters() const { return disasters; }
        const vector<Depot>& getDepots() const { return depots; }
        const vector<Route>& getRoutes() const { return routes; }

        void clearAll() {
            disasters.clear();
            depots.clear();
            routes.clear();
        }

        bool loadDisasters(const string& fileName) {
            vector<vector<string>> rows;
            if (!readRows(fileName, 10, rows)) return false;
            disasters.clear();
            for (size_t i = 0; i < rows.size(); i++) {
                try {disasters.push_back(Disaster(rows[i]));} catch (...) {}
            }
            return true;
        }

        bool loadSupplies(const string& fileName) {
            vector<vector<string>> rows;
            if (!readRows(fileName, 6, rows)) return false;
            depots.clear();
            for (size_t i = 0; i < rows.size(); i++) {
                try {depots.push_back(Depot(rows[i]));} catch (...) {}
            }
            return true;
        }

        bool loadRoutes(const string& fileName) {
            vector<vector<string>> rows;
            if (!readRows(fileName, 5, rows)) return false;
            routes.clear();
            for (size_t i = 0; i < rows.size(); i++) {
                try {routes.push_back(Route(rows[i]));} catch (...) {}
            }
            return true;
        }

        bool loadAll(const string& dir, const string& tag) {
            return loadDisasters(dir + "disasters_" + tag + ".csv") && loadSupplies(dir + "supplies_" + tag + ".csv") && loadRoutes(dir + "routes_" + tag + ".csv");
        }

        void printAll() const {
            cout << "Depots (" << depots.size() << "):" << endl;
            for (size_t i = 0; i < depots.size(); i++) {
                const Depot& d = depots[i];
                cout << "  " << d.id << ", " << d.name << ", food " << d.food << ", water " << d.water
                     << ", medical " << d.medical << ", shelter " << d.shelter << endl;
            }
 
            cout << "Disasters (" << disasters.size() << "):" << endl;
            for (size_t i = 0; i < disasters.size(); i++) {
                const Disaster& e = disasters[i];
                cout << "  " << e.id << ", " << e.type << ", " << e.location << ", severity " << e.severity
                     << ", population " << e.population << ", food " << e.food << ", water " << e.water
                     << ", medical " << e.medical << ", shelter " << e.shelter
                     << ", deadline " << e.deadline << endl;
            }
 
            cout << "Routes (" << routes.size() << "):" << endl;
            for (size_t i = 0; i < routes.size(); i++) {
                const Route& r = routes[i];
                cout << "  " << r.from << " -> " << r.to << ", distance " << r.distance
                     << ", travel time " << r.travelTime << ", capacity " << r.capacity << endl;
            }
        }
};


// ---------- greedy allocation ----------
const char* RESOURCES_N[4] = {"food", "water", "medical", "shelter"};
const int SHIP_ORDER[4] = {2, 1, 0, 3};

class Allocation {
    public:
        string depotId;
        string disasterId;
        int amount[4];
};

class Candidate {
    public:
        double score;
        int route;
};

class GreedyAllocator {
    private:
        const DataBuilder& data;
        vector<vector<int>> stock, demand;
        vector<int> capacityLeft, routeDepot, routeDisaster;
        vector<Allocation> result;

        double urgency(const Disaster& dis) const {
            double hours = dis.deadline > 0 ? dis.deadline : 1;
            return dis.severity * (double)dis.population / hours;
        }

        int computeShipment(int d, int e, int cap, int out[4]) const {
            int remaining = cap, total = 0;
            for (int i = 0; i < 4; i++) out[i] = 0;
            for (int i = 0; i < 4; i++) {
                int k = SHIP_ORDER[i];
                int take = min(min(stock[d][k], demand[e][k]), remaining);
                out[k] = take;
                remaining -= take;
                total += take;
            }
            return total;
        }
    public:
        GreedyAllocator(const DataBuilder& builder) : data(builder) {}

        void run() {
            const vector<Depot>& depots = data.getDepots();
            const vector<Disaster>& disasters = data.getDisasters();
            const vector<Route>& routes = data.getRoutes();
            capacityLeft.clear(); routeDepot.clear(); routeDisaster.clear(); result.clear();
            unordered_map<string, int> depotIndex, disasterIndex;
            
            stock.assign(depots.size(), vector<int>(4, 0));
            for (size_t i = 0; i < depots.size(); i++) {
                stock[i][0] = depots[i].food;
                stock[i][1] = depots[i].water;
                stock[i][2] = depots[i].medical;
                stock[i][3] = depots[i].shelter;
                depotIndex[depots[i].id] = (int)i;
            }
            demand.assign(disasters.size(), vector<int>(4, 0));
            for (size_t i = 0; i < disasters.size(); i++) {
                demand[i][0] = disasters[i].food;
                demand[i][1] = disasters[i].water;
                demand[i][2] = disasters[i].medical;
                demand[i][3] = disasters[i].shelter;
                disasterIndex[disasters[i].id] = (int)i;
            }
            for (size_t r = 0; r < routes.size(); r++) {
                capacityLeft.push_back(routes[r].capacity);
                routeDepot.push_back(depotIndex.count(routes[r].from) ? depotIndex[routes[r].from] : -1);
                routeDisaster.push_back(disasterIndex.count(routes[r].to) ? disasterIndex[routes[r].to] : -1);
            }

            vector<Candidate> candidates;
            for (size_t r = 0; r < routes.size(); r++) {
                int d = routeDepot[r], e = routeDisaster[r];
                if (d < 0 || e < 0) continue;
                if (routes[r].travelTime / 60 > disasters[e].deadline) continue;
 
                double score = urgency(disasters[e]) / (routes[r].travelTime + 1.0);
                if (score != score) continue;
                Candidate c;
                c.score = score;
                c.route = (int)r;
                candidates.push_back(c);
            }
 
            sort(candidates.begin(), candidates.end(), [](const Candidate& a, const Candidate& b) {
                if (a.score != b.score) return a.score > b.score;
                return a.route < b.route;
            });
 
            int out[4];
            for (size_t i = 0; i < candidates.size(); i++) {
                int r = candidates[i].route;
                int d = routeDepot[r], e = routeDisaster[r];
                int total = computeShipment(d, e, capacityLeft[r], out);
                if (total <= 0) continue;
 
                Allocation a;
                a.depotId = depots[d].id;
                a.disasterId = disasters[e].id;
                for (int k = 0; k < 4; k++) {
                    a.amount[k] = out[k];
                    stock[d][k] -= out[k];
                    demand[e][k] -= out[k];
                }
                capacityLeft[r] -= total;
                result.push_back(a);
            }
        }

        const vector<Allocation>& getResult() const { return result; }

        void printResults() const {
            const vector<Disaster>& disasters = data.getDisasters();
 
            cout << "Shipments (" << result.size() << "):" << endl;
            long long shippedTotal = 0;
            for (size_t i = 0; i < result.size(); i++) {
                cout << "  " << result[i].depotId << " -> " << result[i].disasterId << ":";
                for (int k = 0; k < 4; k++) {
                    cout << " " << RESOURCES_N[k] << " - " << result[i].amount[k] << ";";
                    shippedTotal += result[i].amount[k];
                }
                cout << endl;
            }

            cout << "Unmet demand:" << endl;
            long long unmetTotal = 0;
            for (size_t e = 0; e < disasters.size(); e++) {
                long long unmet_check = 0;
                for (int k = 0; k < 4; k++) unmet_check += demand[e][k];
                if (unmet_check != 0) {
                    long long unmet = 0;
                    cout << "  " << disasters[e].id << ":";
                    for (int k = 0; k < 4; k++) {
                        cout << " " << RESOURCES_N[k] << " " << demand[e][k];
                        unmet += demand[e][k];
                    }
                    cout << endl;
                    unmetTotal += unmet;
                }
            }
            double acc = 100.0 * unmetTotal / ((shippedTotal + unmetTotal) == 0 ? 1 : shippedTotal + unmetTotal);
            cout << "Total unmet units: " << unmetTotal << " | " << fixed << setprecision(2) << acc << "\% unmet of the total demand" << endl;
        }
};

//Graph Method

// ---------- graph-based (max flow) allocation ----------

class flownetwork{
    private:
        int size;
        vector<vector<int>> capacity;
        vector<vector<int>> original;
        vector<string> names;

        bool bfs(int source, int sink, vector<int>& parent);
    public:
        flownetwork(int n);
        void addedge(int u, int v, int c);
        void set_node_name(int node, const string& name);
        int getflow(int u, int v) const;
        int edmondskarp(int source, int sink, bool showpaths = false);
};

flownetwork::flownetwork(int n){
    size = n;
    capacity.assign(n, vector<int>(n, 0));
    original.assign(n, vector<int>(n, 0));
    names.assign(n, "");
}

void flownetwork::addedge(int u, int v, int c){
    if(u<0 || u>=size || v<0 || v>=size || c<=0) return;
    capacity[u][v] += c;
    original[u][v] += c;
}

void flownetwork::set_node_name(int node, const string& name){
    if(node>=0 && node<size) names[node] = name;
}

int flownetwork::getflow(int u, int v) const{
    if(u<0 || u>=size || v<0 || v>=size) return 0;
    int f = original[u][v] - capacity[u][v];
    return f > 0 ? f : 0;
}

bool flownetwork::bfs(int source, int sink, vector<int>& parent){
    vector<bool> visited(size, false);
    queue<int> q;

    q.push(source);
    visited[source] = true;
    parent[source] = -1;

    while(!q.empty()){
        int u = q.front();
        q.pop();

        for(int v=0; v<size; v++){
            if(!visited[v] && capacity[u][v]>0){
                visited[v] = true;
                parent[v] = u;
                if(v==sink) return true;
                q.push(v);
            }
        }
    }
    return false;
}

int flownetwork::edmondskarp(int source, int sink, bool showpaths){
    if(source == sink) return 0;

    vector<int> parent(size, -1);
    int maxflow = 0;

    while(bfs(source, sink, parent)){
        int pathflow = INT_MAX;
        for(int v = sink; v != source; v = parent[v]){
            int u = parent[v];
            pathflow = min(pathflow, capacity[u][v]);
        }

        for(int v = sink; v != source; v = parent[v]){
            int u = parent[v];
            capacity[u][v] -= pathflow;
            capacity[v][u] += pathflow;
        }

        maxflow += pathflow;

        if(showpaths){
            vector<int> path;
            for(int v = sink; v != source; v = parent[v]) path.push_back(v);
            path.push_back(source);
            reverse(path.begin(), path.end());

            cout << "    Path: ";
            for(size_t i = 0; i < path.size(); i++){
                int node = path[i];
                cout << (names[node].empty() ? to_string(node) : names[node]);
                if(i + 1 < path.size()) cout << " -> ";
            }
            cout << ", flow " << pathflow << endl;
        }
    }
    return maxflow;
}

class FlowAllocator {
    private:
        const DataBuilder& data;
        vector<vector<int>> stock, demand;
        vector<int> capacityLeft, routeDepot, routeDisaster;
        vector<Allocation> result;

        void setup();
        bool routeUsable(size_t r) const;
        int depotNode(int d) const    { return 1 + d; }
        int disasterNode(int e) const { return 1 + (int)stock.size() + e; }

    public:
        FlowAllocator(const DataBuilder& builder) : data(builder) {}
        void run(bool showpaths = false);
        const vector<Allocation>& getResult() const { return result; }
        void printResults() const;
};

// Copy stock, demand and route capacities into working arrays (same as greedy).
void FlowAllocator::setup() {
    const vector<Depot>& depots = data.getDepots();
    const vector<Disaster>& disasters = data.getDisasters();
    const vector<Route>& routes = data.getRoutes();

    capacityLeft.clear(); routeDepot.clear(); routeDisaster.clear(); result.clear();
    unordered_map<string, int> depotIndex, disasterIndex;

    stock.assign(depots.size(), vector<int>(4, 0));
    for (size_t i = 0; i < depots.size(); i++) {
        stock[i][0] = depots[i].food;
        stock[i][1] = depots[i].water;
        stock[i][2] = depots[i].medical;
        stock[i][3] = depots[i].shelter;
        depotIndex[depots[i].id] = (int)i;
    }

    demand.assign(disasters.size(), vector<int>(4, 0));
    for (size_t i = 0; i < disasters.size(); i++) {
        demand[i][0] = disasters[i].food;
        demand[i][1] = disasters[i].water;
        demand[i][2] = disasters[i].medical;
        demand[i][3] = disasters[i].shelter;
        disasterIndex[disasters[i].id] = (int)i;
    }

    for (size_t r = 0; r < routes.size(); r++) {
        capacityLeft.push_back(routes[r].capacity);
        routeDepot.push_back(depotIndex.count(routes[r].from) ? depotIndex[routes[r].from] : -1);
        routeDisaster.push_back(disasterIndex.count(routes[r].to) ? disasterIndex[routes[r].to] : -1);
    }
}

// A route can be used if both ends exist, it meets the deadline, and it has capacity left.
bool FlowAllocator::routeUsable(size_t r) const {
    int d = routeDepot[r], e = routeDisaster[r];
    if (d < 0 || e < 0) return false;
    if (data.getRoutes()[r].travelTime / 60 > data.getDisasters()[e].deadline) return false;
    return capacityLeft[r] > 0;
}

void FlowAllocator::run(bool showpaths) {
    setup();

    const vector<Depot>& depots = data.getDepots();
    const vector<Disaster>& disasters = data.getDisasters();
    const vector<Route>& routes = data.getRoutes();

    int D = (int)depots.size();
    int E = (int)disasters.size();
    int source = 0;
    int sink = 1 + D + E;
    int N = D + E + 2;

    // one Allocation per route, filled in resource by resource
    vector<Allocation> perRoute(routes.size());
    for (size_t r = 0; r < routes.size(); r++) {
        perRoute[r].depotId = routes[r].from;
        perRoute[r].disasterId = routes[r].to;
        for (int k = 0; k < 4; k++) perRoute[r].amount[k] = 0;
    }

    for (int i = 0; i < 4; i++) {
        int k = SHIP_ORDER[i];   // medical, water, food, shelter
        flownetwork net(N);

        if (showpaths) {
            net.set_node_name(source, "S");
            net.set_node_name(sink, "T");
            for (int d = 0; d < D; d++) net.set_node_name(depotNode(d), depots[d].id);
            for (int e = 0; e < E; e++) net.set_node_name(disasterNode(e), disasters[e].id);
            cout << "  Resource: " << RESOURCES_N[k] << endl;
        }

        // source -> depot (stock)
        for (int d = 0; d < D; d++)
            net.addedge(source, depotNode(d), stock[d][k]);

        // depot -> disaster (remaining route capacity)
        for (size_t r = 0; r < routes.size(); r++)
            if (routeUsable(r))
                net.addedge(depotNode(routeDepot[r]), disasterNode(routeDisaster[r]), capacityLeft[r]);

        // disaster -> sink (demand)
        for (int e = 0; e < E; e++)
            net.addedge(disasterNode(e), sink, demand[e][k]);

        net.edmondskarp(source, sink, showpaths);

        // flow on each depot -> disaster pair
        vector<vector<int>> pairLeft(D, vector<int>(E, 0));
        for (int d = 0; d < D; d++)
            for (int e = 0; e < E; e++)
                pairLeft[d][e] = net.getflow(depotNode(d), disasterNode(e));

        // hand the pair's flow back to its route(s) and update state
        for (size_t r = 0; r < routes.size(); r++) {
            if (!routeUsable(r)) continue;
            int d = routeDepot[r], e = routeDisaster[r];
            int sent = min(pairLeft[d][e], capacityLeft[r]);
            if (sent <= 0) continue;

            perRoute[r].amount[k] += sent;
            stock[d][k]     -= sent;
            demand[e][k]    -= sent;
            capacityLeft[r] -= sent;
            pairLeft[d][e]  -= sent;
        }
    }

    // keep only routes that shipped something
    for (size_t r = 0; r < perRoute.size(); r++) {
        int total = 0;
        for (int k = 0; k < 4; k++) total += perRoute[r].amount[k];
        if (total > 0) result.push_back(perRoute[r]);
    }
}

// Same output format as GreedyAllocator so results are easy to compare.
void FlowAllocator::printResults() const {
    const vector<Disaster>& disasters = data.getDisasters();

    cout << "Shipments (" << result.size() << "):" << endl;
    for (size_t i = 0; i < result.size(); i++) {
        cout << "  " << result[i].depotId << " -> " << result[i].disasterId << ":";
        for (int k = 0; k < 4; k++) cout << " " << RESOURCES_N[k] << " - " << result[i].amount[k] << ";";
        cout << endl;
    }

    cout << "Unmet demand:" << endl;
    long long unmetTotal = 0;
    for (size_t e = 0; e < disasters.size(); e++) {
        long long unmet = 0;
        for (int k = 0; k < 4; k++) unmet += demand[e][k];
        if (unmet != 0) {
            cout << "  " << disasters[e].id << ":";
            for (int k = 0; k < 4; k++) cout << " " << RESOURCES_N[k] << " " << demand[e][k];
            cout << endl;
            unmetTotal += unmet;
        }
    }
    cout << "Total unmet units: " << unmetTotal << endl;
}


void baseTests(DataBuilder& data, int i) {
    GreedyAllocator greedy(data);
    FlowAllocator flow(data);
    vector<string> cases = {"normal", "scarcity", "conflict", "empty"};
    auto start = chrono::steady_clock::now();
    auto end = chrono::steady_clock::now();
    auto duration = chrono::duration_cast<chrono::microseconds>(end - start);
    auto durationg = chrono::duration_cast<chrono::microseconds>(end - start);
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
        cout << "Elapsed: " << duration.count() << " microseconds" << endl;

        cout << endl << "== Graph flow allocation ==" << endl;
        start = chrono::steady_clock::now();
        flow.run(true);      // true = print augmenting paths
        flow.printResults();
        end = chrono::steady_clock::now();
        duration = chrono::duration_cast<chrono::microseconds>(end - start);
        cout << "Elapsed: " << duration.count() << " microseconds" << endl;

        data.clearAll(); cout << "Data cleared" << endl;
        break;
    case 1:
        // Test 1
        cout << "Test cases for greedy vs graph flow allocation:";
        for (string c : cases) {
            cout << endl;
            cout << "== Test case: " << c << " ==" << endl;
            data.loadAll("../tests/" + c + "/", c);

            cout << "-- Greedy --" << endl;
            start = chrono::steady_clock::now();
            greedy.run();
            greedy.printResults();
            end = chrono::steady_clock::now();
            duration = chrono::duration_cast<chrono::microseconds>(end - start);
            cout << "Elapsed: " << duration.count() << " microseconds" << endl;

            cout << "-- Graph flow --" << endl;

            start = chrono::steady_clock::now();
            flow.run();
            flow.printResults();
            end = chrono::steady_clock::now();
            duration = chrono::duration_cast<chrono::microseconds>(end - start);
            cout << "Elapsed: " << duration.count() << " microseconds" << endl;

            data.clearAll();
        }
        break;
    case 2:
        // Test 1.2
        cout << "Test cases for greedy vs graph flow allocation: large input";
        cout << endl;
        cout << "== Test case: large ==" << endl;
        data.loadAll("../tests/large/", "large");
        cout << "-- Greedy --" << endl;
        start = chrono::steady_clock::now();
        greedy.run();
        greedy.printResults();
        end = chrono::steady_clock::now();
        duration = chrono::duration_cast<chrono::microseconds>(end - start);
        data.clearAll();

        data.loadAll("../tests/large/", "large");
        cout << "-- Graph flow --" << endl;
        start = chrono::steady_clock::now();
        flow.run();
        flow.printResults();
        end = chrono::steady_clock::now();
        durationg = chrono::duration_cast<chrono::microseconds>(end - start);
        cout << "Elapsed (Greedy): " << duration.count()/1000 << " milliseconds" << endl;
        cout << "Elapsed (Graph): " << durationg.count()/1000 << " milliseconds" << endl;

        data.clearAll();
        break;
    default:
        cout << "Invalid selection." << endl;
        break;
    }
};

/*
void baseTests(DataBuilder& data, int i) {
    GreedyAllocator greedy(data);
    vector<string> cases = {"normal", "scarcity", "conflict"};
    switch (i)
    {
    case 0:
        // Test 0
        cout << "Base data load and greedy allocation test:" << endl;
        data.loadAll("../data/test0/", "sample0");
        data.printAll();

        cout << endl << "== Greedy allocation ==" << endl;
        greedy.run();
        greedy.printResults();

        data.clearAll(); cout << "Data cleared" << endl;
        break;
    case 1:
        // Test 1
        cout << "Test cases for greedy allocation:";
        for (string c : cases) {
            cout << endl;
            cout << "== Test case: " << c << " ==" << endl;
            data.loadAll("../tests/" + c + "/", c);
            greedy.run();
            greedy.printResults();    
            data.clearAll();
        }
        break;
    default:
        cout << "Invalid selection." << endl;
        break;
    }
};
*/

int main() {
    DataBuilder data;
    data.clearAll();
    int nTest;
    cout << "Test type (0: Base data load; 1: Test cases): ";
    cin >> nTest;

    baseTests(data, nTest);
    return 0;
}