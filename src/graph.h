#pragma once
#include <queue>
#include <climits>
#include <algorithm>
#include "data.h"
#include "greedy.h"
using namespace std;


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
