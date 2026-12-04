#pragma once
#include <algorithm>
#include "data.h"
using namespace std;

const char* RESOURCES_N[4] = {"food", "water", "medical", "shelter"};
const int SHIP_ORDER[4] = {2, 1, 0, 3};

class Allocation {
    public:
        string depotId;
        string disasterId;
        int amount[4];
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

            while (true) {
                int best = -1;
                double bestScore = -1;
                int out[4];

                for (size_t r = 0; r < routes.size(); r++) {
                    int d = routeDepot[r], e = routeDisaster[r];
                    if (d < 0 || e < 0) continue;
                    if (routes[r].travelTime / 60 > disasters[e].deadline) continue;
                    if (computeShipment(d, e, capacityLeft[r], out) <= 0) continue;

                    double score = urgency(disasters[e]) / (routes[r].travelTime + 1.0);
                    if (score > bestScore) {
                        bestScore = score;
                        best = (int)r;
                    }
                }
                if (best < 0) break;

                int d = routeDepot[best], e = routeDisaster[best];
                int total = computeShipment(d, e, capacityLeft[best], out);
                Allocation a;
                a.depotId = depots[d].id;
                a.disasterId = disasters[e].id;
                for (int k = 0; k < 4; k++) {
                    a.amount[k] = out[k];
                    stock[d][k] -= out[k];
                    demand[e][k] -= out[k];
                }
                capacityLeft[best] -= total;
                result.push_back(a);
            }
        }

        const vector<Allocation>& getResult() const { return result; }

        void printResults() const {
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
            cout << "Total unmet units: " << unmetTotal << endl;
        }
};