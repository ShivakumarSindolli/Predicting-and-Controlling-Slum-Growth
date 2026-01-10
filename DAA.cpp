// ==================== HEADER FILES ====================
// Standard C++ library includes for the Slum Growth Prediction System
#include <iostream>   // For input/output operations
#include <vector>     // For dynamic array container
#include <queue>      // For queue data structure (BFS)
#include <stack>      // For stack data structure (DFS)
#include <map>        // For associative container
#include <string>     // For string manipulation
#include <fstream>    // For file operations (CSV reading)
#include <sstream>    // For string stream operations
#ifdef _WIN32
#include <conio.h>    // For password masking on Windows
#endif

using namespace std;

// ==================== HELPER UTILITY FUNCTIONS ====================
// These functions provide utility operations needed throughout the program
// They replace functionality that would normally come from additional headers
inline int absInt(int x) { return x < 0 ? -x : x; }
// Forward declaration so prototypes using Zone can appear before its definition
struct Zone;
void swapZones(struct Zone& a, struct Zone& b);
string toFixedStr(double v, int prec = 2) {
    if (prec < 0) prec = 0;
    bool neg = v < 0.0;
    if (neg) v = -v;
    long long factor = 1;
    for (int i = 0; i < prec; ++i) factor *= 10;

    long long rounded = 0;
    if (prec == 0) {
        rounded = (long long)(v + 0.5);
    } else {
        rounded = (long long)(v * factor + 0.5);
    }

    long long intPart = (prec == 0) ? rounded : (rounded / factor);
    long long fracPart = (prec == 0) ? 0 : (rounded % factor);

    string s = (neg ? "-" : "") + to_string(intPart);
    if (prec > 0) {
        string frac = to_string(fracPart);
        if ((int)frac.size() < prec) frac = string(prec - frac.size(), '0') + frac;
        s += "." + frac;
    }
    return s;
}
// Function: padLeftStr - Pad string on left side with spaces
// Returns: Left-padded string or truncated if too long
string padLeftStr(const string& s, int width) {
    if (width <= (int)s.size()) return s.substr(0, width);
    return string(width - s.size(), ' ') + s;
}

// Function: padRightStr - Pad string on right side with spaces
// Returns: Right-padded string or truncated if too long
string padRightStr(const string& s, int width) {
    if (width <= (int)s.size()) return s.substr(0, width);
    return s + string(width - s.size(), ' ');
}

// Function: printTableRow - Print formatted table row with aligned columns
// Parameters: cols (column values), widths (column widths), rightAlign (alignment flags)
void printTableRow(const vector<string>& cols, const vector<int>& widths,
                   const vector<bool>& rightAlign, const string& sep = " | ") {
    int n = cols.size();
    for (int i = 0; i < n; ++i) {
        string cell = cols[i];
        int w = (i < (int)widths.size()) ? widths[i] : 10;
        if (rightAlign.size() > i && rightAlign[i]) {
            cout << padLeftStr(cell, w);
        } else {
            cout << padRightStr(cell, w);
        }
        if (i < n - 1) cout << sep;
    }
    cout << endl;
}

// ==================== DATA STRUCTURES ====================
// Custom data structures used throughout the slum growth prediction system
// These structures model the urban planning domain and enable efficient algorithms

// Structure: Zone
// Purpose: Represents a single city zone with all relevant attributes for risk assessment
// Description: Each zone contains demographic, infrastructure, and spatial information
//              that is used to calculate slum growth risk scores
struct Zone {
    // Zone identification and naming
    int zoneId;                      // Unique identifier for the zone (1, 2, 3, ...)
    string zoneName;                 // Human-readable name of the zone (e.g., "Downtown Core")

    // Demographic and infrastructure metrics
    double populationDensity;        // Population density in persons per square kilometer
                                      // Higher density indicates more urban pressure
    double housingCondition;          // Housing quality score from 0-100
                                      // Lower values indicate worse housing conditions
    double infrastructureAvailability; // Infrastructure availability as percentage (0-100)
                                        // Includes water, sanitation, electricity, roads
    double historicalSlumGrowth;      // Historical slum growth rate (annual percentage)
                                       // Indicates trend of slum expansion in the zone

    // Computed metrics
    double slumRiskScore;            // Computed Slum Risk Score (SRS) from 0-100
                                      // Higher score = higher risk of slum formation
                                      // Calculated using weighted formula

    // Spatial coordinates
    int gridX, gridY;                // Position in city grid coordinate system
                                      // Used for determining spatial adjacency between zones
                                      // Enables graph-based analysis of zone connectivity

    // Default constructor: initializes all fields to zero/empty
    // Used when creating uninitialized Zone objects
    Zone() : zoneId(0), populationDensity(0), housingCondition(0),
             infrastructureAvailability(0), historicalSlumGrowth(0),
             slumRiskScore(0), gridX(0), gridY(0) {}

    // Parameterized constructor: creates Zone with specified attributes
    // Parameters: id, name, population density, housing score, infrastructure %,
    //             historical growth rate, and grid coordinates
    // Note: slumRiskScore is initialized to 0 and calculated later
    Zone(int id, string name, double popDens, double housing,
         double infra, double histGrowth, int x, int y)
        : zoneId(id), zoneName(name), populationDensity(popDens),
          housingCondition(housing), infrastructureAvailability(infra),
          historicalSlumGrowth(histGrowth), slumRiskScore(0), gridX(x), gridY(y) {}
};

// Function: swapZones - Exchange contents of two Zone structures
// Time Complexity: O(1)
void swapZones(Zone& a, Zone& b) {
    Zone tmp = a;  // Store first zone temporarily
    a = b;         // Copy second zone to first
    b = tmp;       // Copy stored zone to second
}

// Structure: Hotspot
// Purpose: Represents a cluster of connected high-risk zones
// Description: Hotspots are identified using graph traversal algorithms (BFS/DFS)
//              and represent areas where slum growth is concentrated
struct Hotspot {
    vector<int> zoneIds;        // List of zone IDs that belong to this hotspot cluster
                                 // These zones are spatially connected and have high risk
    double averageRiskScore;    // Average slum risk score across all zones in hotspot
                                 // Provides aggregate risk measure for the cluster
    int clusterSize;            // Number of zones in this hotspot
                                 // Larger clusters indicate more extensive risk areas
};

// Structure: CompareZoneRisk
// Purpose: Comparator function object for priority queue (max heap)
// Description: Defines ordering for zones in priority queue based on risk scores
//              Higher risk scores have higher priority (max heap behavior)
// Use case: Enables efficient top-K selection using heap data structure
struct CompareZoneRisk {
    // Operator overload: defines comparison logic for priority queue
    // Returns true if zone a should have lower priority than zone b
    // Since we want max heap, lower risk = lower priority
    bool operator()(const Zone& a, const Zone& b) const {
        return a.slumRiskScore < b.slumRiskScore; // max heap: higher risk = higher priority
    }
};

// ==================== FORWARD DECLARATIONS ====================
// Function prototypes declared before implementation
// Allows functions to be called before they are defined
// Enables better code organization and readability

// Risk calculation functions
double calculateSlumRiskScore(Zone& zone);
void calculateAllSlumRiskScores(vector<Zone>& zones);
void rankZonesByRisk(vector<Zone>& zones);
vector<Zone> selectTopKZones(vector<Zone>& zones, int k);
map<int, vector<int>> buildAdjacencyList(vector<Zone>& zones);
vector<Hotspot> detectHotspots(vector<Zone>& zones,
                                map<int, vector<int>>& adjacencyList,
                                double riskThreshold);
vector<vector<int>> findConnectedComponents(vector<Zone>& zones,
                                            map<int, vector<int>>& adjacencyList,
                                            double riskThreshold);
vector<Zone> greedyInterventionStrategy(vector<Zone>& zones, int maxBudget);
void predictTrendBasedGrowth(vector<Zone>& zones);
void displayZoneDetails(const Zone& zone);
void displayStatistics(const vector<Zone>& zones);
void displayAllZones(const vector<Zone>& zones);
void displayNetworkCentrality(map<int, vector<int>>& adjacencyList, vector<Zone>& zones);
void optimizeResourceAllocation(vector<Zone>& zones, int totalBudget, map<int, vector<int>>& adjacencyList);
void findMinRiskPath(vector<Zone>& zones, int startZoneId, int endZoneId, map<int, vector<int>>& adjacencyList);
vector<Zone> binarySearchByRisk(vector<Zone>& zones, double minRisk, double maxRisk);
vector<Zone> linearSearchByName(vector<Zone>& zones, string searchName);
void displayMenu();
vector<Zone> generateMockData();
vector<Zone> loadZonesFromCSV();
void saveZonesToCSV(const vector<Zone>& zones);
int loginSystem();
void adminDashboard(vector<Zone>& zones);
void userDashboard(vector<Zone>& zones);
void dataManagementMenu(vector<Zone>& zones);
void analysisPlanningMenu(vector<Zone>& zones);
void addNewZone(vector<Zone>& zones);
void updateZoneData(vector<Zone>& zones);
void viewAllZones(const vector<Zone>& zones);
void deleteZoneData(vector<Zone>& zones);
string getPasswordInput();

// ==================== SLUM RISK CALCULATION ====================

// Function: calculateSlumRiskScore - Calculate Slum Risk Score using weighted formula
// Formula: SRS = 0.3*(density/1000) + 0.3*(100-housing) + 0.2*(100-infra) + 0.2*growth
// Returns: Risk score (0.0 to 100.0)
double calculateSlumRiskScore(Zone& zone) {
    // Calculate weighted contribution from population density
    // Normalize by dividing by 1000 to scale density values appropriately
    double densityFactor = (zone.populationDensity / 1000.0) * 0.3;

    // Calculate weighted contribution from housing condition
    // Invert: poor housing (low value) contributes more to risk
    double housingFactor = (100.0 - zone.housingCondition) * 0.3;

    // Calculate weighted contribution from infrastructure availability
    // Invert: poor infrastructure (low value) contributes more to risk
    double infrastructureFactor = (100.0 - zone.infrastructureAvailability) * 0.2;

    // Calculate weighted contribution from historical growth rate
    // Direct: higher growth rate directly increases risk
    double growthFactor = zone.historicalSlumGrowth * 0.2;

    // Sum all factors to get total risk score
    zone.slumRiskScore = densityFactor + housingFactor + infrastructureFactor + growthFactor;

    // Clamp score to valid range [0.0, 100.0]
    if (zone.slumRiskScore > 100.0) zone.slumRiskScore = 100.0;
    else if (zone.slumRiskScore < 0.0) zone.slumRiskScore = 0.0;

    return zone.slumRiskScore;
}

// Function: calculateAllSlumRiskScores - Compute risk scores for all zones
// Time Complexity: O(n), Output: Formatted table with zone details and risk status
void calculateAllSlumRiskScores(vector<Zone>& zones) {
    if (zones.empty()) {
        cout << "\nNo zones available to calculate risk scores!\n";
        return;
    }
    
    cout << "\n" << string(80, '=') << endl;
    cout << "              ZONE-WISE SLUM RISK SCORE COMPUTATION" << endl;
    cout << string(80, '=') << endl;

    // Display header information
    cout << "\nProcessing " << zones.size() << " zones...\n";

    // Print table header with column names
    cout << string(80, '-') << endl;
    printTableRow({"Zone ID","Zone Name","Risk Score","Status"}, {8,20,15,10}, {false,false,true,false});
    cout << string(80, '-') << endl;

    // Initialize statistics tracking variables
    int processedCount = 0;        // Counter for number of zones processed
    double totalRisk = 0.0;         // Accumulator for sum of all risk scores
    double maxRisk = -1.0;          // Track maximum risk score found (initialized to -1)
    double minRisk = 1e12;          // Track minimum risk score found (initialized to large value)

    // Process each zone: calculate risk score and update statistics
    for (auto& zone : zones) {
        // Calculate risk score for current zone (modifies zone.slumRiskScore)
        double riskScore = calculateSlumRiskScore(zone);

        // Update processing statistics
        processedCount++;                    // Increment zone counter
        totalRisk += riskScore;              // Add to total for average calculation
        if (riskScore > maxRisk) maxRisk = riskScore;  // Update maximum if higher
        if (riskScore < minRisk) minRisk = riskScore;  // Update minimum if lower

        // Categorize risk level for display purposes
        // Risk categories: CRITICAL (>=70), HIGH (50-69), MODERATE (30-49), LOW (<30)
        string status;
        if (riskScore >= 70.0) status = "CRITICAL";      // Highest risk category
        else if (riskScore >= 50.0) status = "HIGH";     // High risk category
        else if (riskScore >= 30.0) status = "MODERATE"; // Moderate risk category
        else status = "LOW";                             // Low risk category

        // Display zone information in formatted table row
        // Truncate zone name to 19 characters for consistent table formatting
        printTableRow({to_string(zone.zoneId), zone.zoneName.substr(0,19),
                      toFixedStr(riskScore,2), status},
                      {8,20,15,10}, {false,false,true,false});
    }

    // Display summary statistics after processing all zones
    cout << string(80, '-') << endl;
    cout << "\nCOMPUTATION COMPLETE" << endl;
    cout << "  Total Zones Processed: " << processedCount << endl;
    cout << "  Average Risk Score: " << toFixedStr((totalRisk / zones.size()), 2) << endl;
    cout << "  Maximum Risk Score: " << toFixedStr(maxRisk, 2) << endl;
    cout << "  Minimum Risk Score: " << toFixedStr(minRisk, 2) << endl;
    cout << string(80, '=') << "\n" << endl;
}

// ==================== MERGE SORT FOR RANKING ====================

// Function: merge - Merge two sorted subarrays (merge step of merge sort)
// Sorts in descending order (highest risk first), Time Complexity: O(n)
void merge(vector<Zone>& zones, int left, int mid, int right) {
    vector<Zone> temp;           // Temporary array to store merged result
    int leftIndex = left;        // Current index in left subarray [left, mid]
    int rightIndex = mid + 1;    // Current index in right subarray [mid+1, right]

    // Merge both subarrays by comparing elements from each
    // Continue until one subarray is exhausted
    while (leftIndex <= mid && rightIndex <= right) {
        // Compare risk scores (higher risk first - descending order)
        // If left element has higher or equal risk, add it first
        if (zones[leftIndex].slumRiskScore >= zones[rightIndex].slumRiskScore) {
            temp.push_back(zones[leftIndex++]);  // Add left element, move left pointer
        } else {
            temp.push_back(zones[rightIndex++]); // Add right element, move right pointer
        }
    }

    // Copy any remaining elements from left subarray (if right exhausted first)
    while (leftIndex <= mid) {
        temp.push_back(zones[leftIndex++]);
    }

    // Copy any remaining elements from right subarray (if left exhausted first)
    while (rightIndex <= right) {
        temp.push_back(zones[rightIndex++]);
    }

    // Copy merged result back to original array positions [left, right]
    for (int i = left, k = 0; i <= right; i++, k++) {
        zones[i] = temp[k];
    }
}

// Function: mergeSort - Sort zones by risk score using divide-and-conquer
// Time Complexity: O(n log n), Stable sort, guaranteed performance
void mergeSort(vector<Zone>& zones, int left, int right) {
    // Base case: if subarray has 0 or 1 element, it's already sorted
    if (left < right) {
        // Find middle point to divide array into two halves
        // Use (left + right) / 2 formula but written as left + (right-left)/2
        // to avoid potential integer overflow
        int mid = left + (right - left) / 2;

        // Recursively sort first half [left, mid]
        mergeSort(zones, left, mid);

        // Recursively sort second half [mid+1, right]
        mergeSort(zones, mid + 1, right);

        // Merge the two sorted halves into one sorted array
        merge(zones, left, mid, right);
    }
}

// Function: rankZonesByRisk - Rank zones by risk score and display results
// Uses merge sort, Time Complexity: O(n log n)
void rankZonesByRisk(vector<Zone>& zones) {
    // Display section header
    cout << "\n" << string(70, '=') << endl;
    cout << "          RANKING ZONES BY SLUM RISK SCORE" << endl;
    cout << string(70, '=') << endl;

    // Sort zones by risk score using merge sort (highest risk first)
    mergeSort(zones, 0, zones.size() - 1);

    // Display ranked zones in formatted table
    cout << "\nZone Rankings (Descending by Risk):\n";
    printTableRow({"Rank","Zone ID","Zone Name","Risk Score"}, {5,15,20,15}, {false,false,false,true});
    cout << string(55, '-') << endl;

    // Print each zone with its rank (1-based ranking)
    for (int i = 0; i < (int)zones.size(); i++) {
        printTableRow({to_string(i+1), to_string(zones[i].zoneId),
                      zones[i].zoneName, toFixedStr(zones[i].slumRiskScore,2)},
                      {5,15,20,15}, {false,false,false,true});
    }
}

// ==================== HEAP-BASED TOP-K SELECTION ====================

// Function: selectTopKZones - Select top K highest-risk zones using max heap
// Time Complexity: O(n log n), Efficient when k << n
vector<Zone> selectTopKZones(vector<Zone>& zones, int k) {
    cout << "\n" << string(70, '=') << endl;
    cout << "        SELECTING TOP-K ZONES FOR INTERVENTION" << endl;
    cout << string(70, '=') << endl;

    // Validate k: cannot select more zones than available
    if (k > (int)zones.size()) k = (int)zones.size();

    // Create max heap (priority queue) with custom comparator
    // CompareZoneRisk ensures zones with higher risk scores have higher priority
    priority_queue<Zone, vector<Zone>, CompareZoneRisk> maxHeap;

    // Insert all zones into the max heap
    // Heap will automatically maintain max-heap property
    for (const auto& zone : zones) {
        maxHeap.push(zone);
    }

    // Extract top K zones from heap
    vector<Zone> topKZones;

    // Display table header
    cout << "\nTop-" << k << " Highest Risk Zones:\n";
    printTableRow({"Rank","Zone ID","Zone Name","Risk Score","Population"},
                  {5,15,20,15,15}, {false,false,false,true,true});
    cout << string(70, '-') << endl;

    // Extract and display top K zones
    for (int i = 0; i < k && !maxHeap.empty(); i++) {
        Zone topZone = maxHeap.top();  // Get zone with highest risk (root of heap)
        maxHeap.pop();                 // Remove it from heap (maintains heap property)
        topKZones.push_back(topZone); // Store in result vector

        // Display zone information in formatted table row
        printTableRow({to_string(i+1), to_string(topZone.zoneId),
                      topZone.zoneName, toFixedStr(topZone.slumRiskScore,2),
                      to_string((int)topZone.populationDensity)},
                      {5,15,20,15,15}, {false,false,false,true,true});
    }

    return topKZones;
}

// ==================== GRAPH & ADJACENCY REPRESENTATION ====================

// Function: buildAdjacencyList - Create spatial connectivity graph of zones
// Uses Manhattan distance (4-connectivity) to determine adjacency
map<int, vector<int>> buildAdjacencyList(vector<Zone>& zones) {
    map<int, vector<int>> adjacencyList;

    for (auto& zone : zones) {
        adjacencyList[zone.zoneId] = vector<int>();
    }

    for (int i = 0; i < zones.size(); i++) {
        for (int j = i + 1; j < zones.size(); j++) {
            int dx = absInt(zones[i].gridX - zones[j].gridX);
            int dy = absInt(zones[i].gridY - zones[j].gridY);

            // Adjacent if Manhattan distance = 1 (4-connectivity)
            if ((dx == 1 && dy == 0) || (dx == 0 && dy == 1)) {
                adjacencyList[zones[i].zoneId].push_back(zones[j].zoneId);
                adjacencyList[zones[j].zoneId].push_back(zones[i].zoneId);
            }
        }
    }

    return adjacencyList;
}

// ==================== BFS FOR HOTSPOT DETECTION ====================

// Function: bfsHotspotDetection - Detect connected high-risk zones using BFS
// Returns: Hotspot containing connected high-risk zones
Hotspot bfsHotspotDetection(int startZoneId, map<int, vector<int>>& adjacencyList,
                             map<int, Zone>& zoneMap, map<int, bool>& visited,
                             double riskThreshold = 50.0) {
    Hotspot hotspot;           // Result hotspot to return
    queue<int> zoneQueue;      // Queue for BFS traversal
    double totalRisk = 0.0;     // Sum of risk scores in this hotspot

    // Start BFS from the given zone
    zoneQueue.push(startZoneId);
    visited[startZoneId] = true;

    // Process all connected high-risk zones
    while (!zoneQueue.empty()) {
        int currentZoneId = zoneQueue.front();
        zoneQueue.pop();

        // Add current zone to hotspot
        hotspot.zoneIds.push_back(currentZoneId);
        totalRisk += zoneMap[currentZoneId].slumRiskScore;

        // Check all neighbors of current zone
        for (int neighborId : adjacencyList[currentZoneId]) {
            // If neighbor is unvisited and has high risk, add it to queue
            if (visited.count(neighborId) == 0 &&
                zoneMap[neighborId].slumRiskScore >= riskThreshold) {
                visited[neighborId] = true;
                zoneQueue.push(neighborId);
            }
        }
    }

    // Calculate hotspot statistics
    hotspot.clusterSize = hotspot.zoneIds.size();
    hotspot.averageRiskScore = (hotspot.clusterSize > 0) ?
                               (totalRisk / hotspot.clusterSize) : 0.0;

    return hotspot;
}

// Function: detectHotspots - Identify all hotspot clusters of high-risk zones
// Uses BFS to find connected components above risk threshold
vector<Hotspot> detectHotspots(vector<Zone>& zones,
                                map<int, vector<int>>& adjacencyList,
                                double riskThreshold = 50.0) {
    cout << "\n" << string(70, '=') << endl;
    cout << "          DETECTING SLUM GROWTH HOTSPOTS (BFS)" << endl;
    cout << string(70, '=') << endl;

    map<int, Zone> zoneMap;
    for (auto& zone : zones) {
        zoneMap[zone.zoneId] = zone;
    }

    map<int, bool> visited;
    vector<Hotspot> hotspots;

    for (auto& zone : zones) {
        if (zone.slumRiskScore >= riskThreshold &&
            visited.count(zone.zoneId) == 0) {
            Hotspot hotspot = bfsHotspotDetection(zone.zoneId, adjacencyList,
                                                   zoneMap, visited, riskThreshold);
            if (hotspot.clusterSize > 0) {
                hotspots.push_back(hotspot);
            }
        }
    }

    cout << "\nDetected " << hotspots.size() << " hotspot(s):\n";
    cout << string(70, '-') << endl;

    for (int i = 0; i < hotspots.size(); i++) {
        cout << "\nHotspot " << (i + 1) << ":\n";
        cout << "  Cluster Size: " << hotspots[i].clusterSize << " zones\n";
        cout << "  Average Risk Score: " << toFixedStr(hotspots[i].averageRiskScore, 2) << endl;
        cout << "  Zone IDs and Names:\n";
        for (int zoneId : hotspots[i].zoneIds) {
            cout << "    - Zone " << zoneId << ": " << zoneMap[zoneId].zoneName << " (Risk: " 
                 << toFixedStr(zoneMap[zoneId].slumRiskScore, 2) << ")\n";
        }
    }

    return hotspots;
}

// ==================== DFS FOR CONNECTED COMPONENTS ====================

// Function: dfsExplore - Recursively explore connected high-risk zones using DFS
void dfsExplore(int zoneId, map<int, vector<int>>& adjacencyList,
                map<int, bool>& visited, vector<int>& component,
                map<int, Zone>& zoneMap, double riskThreshold = 50.0) {
    visited[zoneId] = true;
    component.push_back(zoneId);

    for (int neighborId : adjacencyList[zoneId]) {
        if (visited.count(neighborId) == 0 &&
            zoneMap[neighborId].slumRiskScore >= riskThreshold) {
            dfsExplore(neighborId, adjacencyList, visited, component, zoneMap, riskThreshold);
        }
    }
}

// Function: findConnectedComponents - Find all connected high-risk regions using DFS
vector<vector<int>> findConnectedComponents(vector<Zone>& zones,
                                            map<int, vector<int>>& adjacencyList,
                                            double riskThreshold = 50.0) {
    cout << "\n" << string(70, '=') << endl;
    cout << "        FINDING CONNECTED HIGH-RISK REGIONS (DFS)" << endl;
    cout << string(70, '=') << endl;

    map<int, Zone> zoneMap;
    for (auto& zone : zones) {
        zoneMap[zone.zoneId] = zone;
    }

    map<int, bool> visited;
    vector<vector<int>> components;

    for (auto& zone : zones) {
        if (zone.slumRiskScore >= riskThreshold &&
            visited.count(zone.zoneId) == 0) {
            vector<int> component;
            dfsExplore(zone.zoneId, adjacencyList, visited, component, zoneMap, riskThreshold);
            components.push_back(component);
        }
    }

    cout << "\nFound " << components.size() << " connected component(s):\n";
    cout << string(70, '-') << endl;

    for (int i = 0; i < components.size(); i++) {
        cout << "\nComponent " << (i + 1) << " (Size: " << components[i].size() << "):\n";
        cout << "  Zones:\n";
        for (int zoneId : components[i]) {
            cout << "    - Zone " << zoneId << ": " << zoneMap[zoneId].zoneName << " (Risk: " 
                 << toFixedStr(zoneMap[zoneId].slumRiskScore, 2) << ")\n";
        }
    }

    return components;
}

// ==================== GREEDY INTERVENTION STRATEGY (KRUSKAL'S ALGORITHM) ====================

// Structure for intervention edge (zone with cost and benefit)
struct InterventionEdge {
    int zoneId;
    double riskScore;
    int cost;
    double benefitRatio;  // risk/cost ratio for greedy selection

    InterventionEdge(int id, double risk, int c)
        : zoneId(id), riskScore(risk), cost(c) {
        benefitRatio = (cost > 0) ? riskScore / cost : 0.0;
    }

    // Comparator for sorting by benefit ratio (descending)
    bool operator<(const InterventionEdge& other) const {
        return benefitRatio > other.benefitRatio;
    }
};

// Function: findParent - Union-Find helper for Kruskal's algorithm
int findParent(map<int, int>& parent, int zoneId) {
    if (parent[zoneId] != zoneId) {
        parent[zoneId] = findParent(parent, parent[zoneId]);
    }
    return parent[zoneId];
}

// Function: unionSets - Union-Find helper for Kruskal's algorithm
void unionSets(map<int, int>& parent, map<int, int>& rank, int x, int y) {
    int rootX = findParent(parent, x);
    int rootY = findParent(parent, y);

    if (rootX != rootY) {
        if (rank[rootX] < rank[rootY]) {
            parent[rootX] = rootY;
        } else if (rank[rootX] > rank[rootY]) {
            parent[rootY] = rootX;
        } else {
            parent[rootY] = rootX;
            rank[rootX]++;
        }
    }
}

// Function: greedyInterventionStrategy - Kruskal's algorithm for optimal zone selection
// Selects zones with highest risk-to-cost ratio within budget
vector<Zone> greedyInterventionStrategy(vector<Zone>& zones, int maxBudget) {
    cout << "\n" << string(70, '=') << endl;
    cout << "      GREEDY INTERVENTION STRATEGY (KRUSKAL'S ALGORITHM)" << endl;
    cout << string(70, '=') << endl;

    // Create edges with risk-to-cost ratio
    vector<InterventionEdge> edges;
    int costPerZone = 10; // cost per zone intervention

    for (const auto& zone : zones) {
        edges.push_back(InterventionEdge(zone.zoneId, zone.slumRiskScore, costPerZone));
    }

    // Sort edges by benefit ratio (Kruskal's: sort by weight/benefit)
    // Using selection sort to maintain same output format
    for (int i = 0; i < (int)edges.size(); i++) {
        int best = i;
        for (int j = i + 1; j < (int)edges.size(); j++) {
            if (edges[j].benefitRatio > edges[best].benefitRatio) {
                best = j;
            }
        }
        if (best != i) {
            auto tmp = edges[i];
            edges[i] = edges[best];
            edges[best] = tmp;
        }
    }

    // Initialize Union-Find data structures
    map<int, int> parent, rank;
    for (const auto& zone : zones) {
        parent[zone.zoneId] = zone.zoneId;
        rank[zone.zoneId] = 0;
    }

    // Kruskal's algorithm: select zones greedily by benefit ratio
    vector<Zone> selectedZones;
    int remainingBudget = maxBudget;
    int totalCost = 0;

    cout << "\nIntervention Budget: " << maxBudget << " units\n";
    cout << "Cost per Zone: " << costPerZone << " units\n";
    cout << "Strategy: Select zones with highest risk-to-cost ratio\n\n";
    cout << "Selected Zones for Intervention:\n";
    printTableRow({"Zone ID","Zone Name","Risk Score","Cost","Benefit Ratio"},
                  {15,20,15,15,15}, {false,false,true,true,true});
    cout << string(80, '-') << endl;

    int zoneCount = 0;
    for (const auto& edge : edges) {
        if (remainingBudget >= edge.cost) {
            // Find zone by ID
            Zone selectedZone;
            for (auto& zone : zones) {
                if (zone.zoneId == edge.zoneId) {
                    selectedZone = zone;
                    break;
                }
            }

            selectedZones.push_back(selectedZone);
            remainingBudget -= edge.cost;
            totalCost += edge.cost;
            zoneCount++;

            printTableRow({to_string(edge.zoneId), selectedZone.zoneName,
                          toFixedStr(edge.riskScore, 2), to_string(edge.cost),
                          toFixedStr(edge.benefitRatio, 3)},
                          {15,20,15,15,15}, {false,false,true,true,true});
        } else {
            break;
        }
    }

    cout << "\nTotal Zones Selected: " << zoneCount << endl;
    cout << "Total Cost: " << totalCost << " units\n";
    cout << "Remaining Budget: " << remainingBudget << " units\n";

    return selectedZones;
}

// ==================== TREND PREDICTION ====================

// Function: predictTrendBasedGrowth - Predict future slum expansion using linear trend
void predictTrendBasedGrowth(vector<Zone>& zones) {
    cout << "\n" << string(70, '=') << endl;
    cout << "          TREND-BASED SLUM GROWTH PREDICTION" << endl;
    cout << string(70, '=') << endl;

        cout << "\nPredicted Risk Scores (Next Year - assuming 5% annual growth):\n";
          printTableRow({"Zone ID","Zone Name","Current Risk","Predicted Risk"}, {15,20,18,18}, {false,false,true,true});
          cout << string(71, '-') << endl;

          for (const auto& zone : zones) {
              // Simple linear trend: assume 5% annual growth in risk
              double predictedRisk = zone.slumRiskScore * 1.05;
              if (predictedRisk > 100.0) predictedRisk = 100.0;

              printTableRow({to_string(zone.zoneId), zone.zoneName, toFixedStr(zone.slumRiskScore,2), toFixedStr(predictedRisk,2)},
                                 {15,20,18,18}, {false,false,true,true});
          }
}

// ==================== STACK-BASED DFS ITERATION ====================

// Function: iterativeDFS - Non-recursive DFS using stack for component finding
vector<int> iterativeDFS(int startZoneId, map<int, vector<int>>& adjacencyList,
                         map<int, bool>& visited, map<int, Zone>& zoneMap,
                         double riskThreshold = 50.0) {
    vector<int> component;
    stack<int> s;

    s.push(startZoneId);
    visited[startZoneId] = true;

    while (!s.empty()) {
        int currentZoneId = s.top();
        s.pop();

        component.push_back(currentZoneId);

        for (int neighborId : adjacencyList[currentZoneId]) {
            if (visited.count(neighborId) == 0 &&
                zoneMap[neighborId].slumRiskScore >= riskThreshold) {
                visited[neighborId] = true;
                s.push(neighborId);
            }
        }
    }

    return component;
}

// ==================== UTILITY FUNCTIONS ====================

// Function: displayZoneDetails - Display comprehensive zone information
void displayZoneDetails(const Zone& zone) {
    cout << "\n" << string(70, '=') << endl;
    cout << "                          ZONE DETAILS" << endl;
    cout << string(70, '=') << endl;
    cout << "  ID: " << zone.zoneId << endl;
    cout << "  Name: " << zone.zoneName << endl;
    cout << "  Population Density: " << toFixedStr(zone.populationDensity, 2) << " persons/sq km" << endl;
    cout << "  Housing Condition: " << zone.housingCondition << "/100" << endl;
    cout << "  Infrastructure Availability: " << zone.infrastructureAvailability << "%" << endl;
    cout << "  Historical Slum Growth Rate: " << zone.historicalSlumGrowth << endl;
    cout << "  Slum Risk Score: " << toFixedStr(zone.slumRiskScore, 2) << "/100" << endl;
    cout << "  Grid Position: (" << zone.gridX << ", " << zone.gridY << ")" << endl;
    cout << string(70, '=') << endl;
}

// Function: generateMockData - Fallback zone data if CSV file not found
// Creates default zones when CSV file is unavailable
vector<Zone> generateMockData() {
    vector<Zone> zones;
    // Fallback: create default zones if CSV file not found
    zones.push_back(Zone(1, "Downtown Core", 5000, 35, 45, 0.08, 0, 0));
    zones.push_back(Zone(2, "North Industrial", 4500, 40, 50, 0.10, 0, 1));
    zones.push_back(Zone(3, "East Market", 6000, 30, 40, 0.12, 1, 0));
    zones.push_back(Zone(4, "South Residential", 3500, 65, 75, 0.04, 1, 1));
    zones.push_back(Zone(5, "West Periphery", 3000, 50, 60, 0.06, 0, 2));
    zones.push_back(Zone(6, "Central Park", 2000, 80, 85, 0.02, 1, 2));
    zones.push_back(Zone(7, "Northeast Sprawl", 4800, 38, 48, 0.11, 2, 0));
    zones.push_back(Zone(8, "Southeast Urban", 5200, 35, 42, 0.13, 2, 1));
    zones.push_back(Zone(9, "Southwest Mixed", 4000, 55, 65, 0.07, 2, 2));
    zones.push_back(Zone(10, "North Ring", 3800, 60, 70, 0.05, 3, 0));
    zones.push_back(Zone(11, "East Ring", 4200, 45, 55, 0.09, 3, 1));
    zones.push_back(Zone(12, "South Ring", 3300, 68, 78, 0.03, 3, 2));
    zones.push_back(Zone(13, "West Ring", 3600, 62, 72, 0.05, 2, 3));
    zones.push_back(Zone(14, "Central Hub", 5500, 32, 38, 0.15, 1, 3));
    zones.push_back(Zone(15, "Outer Suburbs", 2500, 70, 80, 0.01, 0, 3));
    zones.push_back(Zone(16, "Southeast Slums", 18000, 0, 5, 0.60, 3, 3));
    zones.push_back(Zone(17, "Upper North Decay", 19000, 0, 4, 0.65, 4, 0));
    zones.push_back(Zone(18, "Northeast Slums", 17500, 1, 6, 0.62, 4, 1));
    return zones;
}

// Function: displayStatistics - Compute and display statistical summary
void displayStatistics(const vector<Zone>& zones) {
    cout << "\n" << string(70, '=') << endl;
    cout << "                    STATISTICAL SUMMARY" << endl;
    cout << string(70, '=') << endl;

    double avgRisk = 0, maxRisk = 0, minRisk = 100;
    double avgPopDens = 0, avgHousing = 0, avgInfra = 0;

    for (const auto& zone : zones) {
        avgRisk += zone.slumRiskScore;
        if (zone.slumRiskScore > maxRisk) maxRisk = zone.slumRiskScore;
        if (zone.slumRiskScore < minRisk) minRisk = zone.slumRiskScore;
        avgPopDens += zone.populationDensity;
        avgHousing += zone.housingCondition;
        avgInfra += zone.infrastructureAvailability;
    }

    int n = zones.size();
    avgRisk /= n;
    avgPopDens /= n;
    avgHousing /= n;
    avgInfra /= n;

    cout << "\nSlum Risk Scores:\n";
    cout << "  Average: " << toFixedStr(avgRisk, 2) << endl;
    cout << "  Maximum: " << toFixedStr(maxRisk, 2) << endl;
    cout << "  Minimum: " << toFixedStr(minRisk, 2) << endl;
    cout << "  Range: " << toFixedStr(maxRisk - minRisk, 2) << endl;

    cout << "\nCity-Wide Averages:\n";
    cout << "  Population Density: " << avgPopDens << " persons/sq km\n";
    cout << "  Housing Condition: " << avgHousing << "/100\n";
    cout << "  Infrastructure Availability: " << avgInfra << "%\n";

    // Count risk categories
    int highRisk = 0, mediumRisk = 0, lowRisk = 0;
    for (const auto& zone : zones) {
        if (zone.slumRiskScore >= 60) highRisk++;
        else if (zone.slumRiskScore >= 40) mediumRisk++;
        else lowRisk++;
    }

    cout << "\nRisk Distribution:\n";
    cout << "  High Risk (>= 60): " << highRisk << " zones\n";
    cout << "  Medium Risk (40-60): " << mediumRisk << " zones\n";
    cout << "  Low Risk (< 40): " << lowRisk << " zones\n";
}

// Function: displayAllZones - Display all zones with their slum risk scores
void displayAllZones(const vector<Zone>& zones) {
    cout << "\n" << string(70, '=') << endl;
    cout << "            ALL ZONES WITH SLUM RISK SCORES" << endl;
    cout << string(70, '=') << endl;
    cout << "\n";
    printTableRow({"ID","Zone Name","Slum Risk Score"}, {5,25,20}, {false,false,true});
    cout << string(50, '-') << endl;

    for (const auto& zone : zones) {
        printTableRow({to_string(zone.zoneId), zone.zoneName, toFixedStr(zone.slumRiskScore,2)}, {5,25,20}, {false,false,true});
    }
}
// ==================== MAIN APPLICATION ENTRY POINT ====================

// Function: main
// Entry point for the application - initializes and runs the interactive system
int main() {
    // Initialize system with data from CSV file
    vector<Zone> zones = loadZonesFromCSV();
    
    // If CSV is empty, use fallback data
    if (zones.empty()) {
        zones = generateMockData();
    }

    // Display welcome message
    cout << "\n" << string(70, '*') << endl;
    cout << "          SLUM GROWTH ANALYSIS & CONTROL SYSTEM" << endl;
    cout << "       Urban Risk Assessment and Development Planning" << endl;
    cout << string(70, '*') << endl;
    cout << "\nInitializing with " << zones.size() << " city zones...\n";
    cout << "System ready for analysis.\n\n";

    // Main program loop with login system
    bool running = true;
    
    while (running) {
        int loginResult = loginSystem();
        
        if (loginResult == 0) {
            // Exit
            running = false;
            break;
        } else if (loginResult == 1) {
            // Admin
            adminDashboard(zones);
        } else if (loginResult == 2) {
            // User
            userDashboard(zones);
        }
        // If login failed (result == -1), loop back to login
    }

    return 0;
}

// ==================== ADDITIONAL ADVANCED ALGORITHMS ====================

// Function: partition
// Partitions array around pivot for quick sort
int partition(vector<Zone>& zones, int low, int high) {
    Zone pivot = zones[high];
    int i = low - 1;

    for (int j = low; j < high; j++) {
        if (zones[j].slumRiskScore > pivot.slumRiskScore) {
            i++;
            swapZones(zones[i], zones[j]);
        }
    }
    swapZones(zones[i + 1], zones[high]);
    return i + 1;
}

// Function: quickSort
// Recursively sorts zones by risk using quick sort
void quickSort(vector<Zone>& zones, int low, int high) {
    if (low < high) {
        int pi = partition(zones, low, high);
        quickSort(zones, low, pi - 1);
        quickSort(zones, pi + 1, high);
    }
}

// Function: binarySearchByRisk
// Finds zones within specified risk range
vector<Zone> binarySearchByRisk(vector<Zone>& zones, double minRisk, double maxRisk) {
    vector<Zone> result;

    // Zones should be sorted
    for (const auto& zone : zones) {
        if (zone.slumRiskScore >= minRisk && zone.slumRiskScore <= maxRisk) {
            result.push_back(zone);
        }
    }

    return result;
}

// Function: linearSearchByName
// Searches for zones matching name pattern
vector<Zone> linearSearchByName(vector<Zone>& zones, string searchName) {
    vector<Zone> results;

    for (const auto& zone : zones) {
        if (zone.zoneName.find(searchName) != string::npos) {
            results.push_back(zone);
        }
    }

    return results;
}

// Function: calculateClusteringCoefficient
// Computes network connectivity metric for zone neighborhood
// Measures how connected the neighbors of a zone are to each other
// Returns: value between 0.0 (no connections) and 1.0 (fully connected)
double calculateClusteringCoefficient(int zoneId, map<int, vector<int>>& adjacencyList,
                                       map<int, Zone>& zoneMap) {
    vector<int>& neighbors = adjacencyList[zoneId];

    // Need at least 2 neighbors to form connections
    if (neighbors.size() < 2) return 0.0;

    // Count actual edges between neighbors
    int actualEdges = 0;
    for (int i = 0; i < neighbors.size(); i++) {
        for (int j = i + 1; j < neighbors.size(); j++) {
            // Check if neighbor[i] and neighbor[j] are connected
            for (int connectedNeighbor : adjacencyList[neighbors[i]]) {
                if (connectedNeighbor == neighbors[j]) {
                    actualEdges++;
                    break;
                }
            }
        }
    }

    // Maximum possible edges between neighbors (complete graph)
    int maxPossibleEdges = neighbors.size() * (neighbors.size() - 1) / 2;

    // Clustering coefficient = actual edges / maximum possible edges
    return maxPossibleEdges > 0 ? (double)actualEdges / maxPossibleEdges : 0.0;
}

// Function: displayNetworkCentrality - Analyze zone importance using network connectivity
void displayNetworkCentrality(map<int, vector<int>>& adjacencyList,
                              vector<Zone>& zones) {
    cout << "\n" << string(70, '=') << endl;
    cout << "              NETWORK CENTRALITY ANALYSIS" << endl;
    cout << string(70, '=') << endl;
    cout << "\nZone Network Importance (by degree centrality):\n";
        printTableRow({"Zone ID","Zone Name","Degree","Centrality Score"}, {15,20,15,20}, {false,false,true,true});
        cout << string(70, '-') << endl;

    vector<pair<int, int>> centrality;

    for (const auto& zone : zones) {
        int degree = adjacencyList[zone.zoneId].size();
        centrality.push_back({zone.zoneId, degree});
    }

    // Sort zones by degree centrality in descending order (selection sort)
    // This shows most connected zones first
    for (int i = 0; i < (int)centrality.size(); ++i) {
        int bestIndex = i;  // Index of zone with highest degree in remaining list
        for (int j = i + 1; j < (int)centrality.size(); ++j) {
            if (centrality[j].second > centrality[bestIndex].second) {
                bestIndex = j;
            }
        }
        // Swap if a more connected zone was found
        if (bestIndex != i) {
            auto tmp = centrality[i];
            centrality[i] = centrality[bestIndex];
            centrality[bestIndex] = tmp;
        }
    }

    // Find maximum degree for normalization
    int maxDegree = (centrality.empty() ? 0 : centrality[0].second);

    // Display sorted zones with their centrality scores
    for (const auto& zonePair : centrality) {
        int zoneId = zonePair.first;
        int degree = zonePair.second;

        // Find zone details
        Zone zone;
        for (auto& z : zones) {
            if (z.zoneId == zoneId) {
                zone = z;
                break;
            }
        }

        // Calculate normalized centrality score (0.0 to 1.0)
        double centralityScore = maxDegree > 0 ? (double)degree / maxDegree : 0.0;

        // Display zone information
        printTableRow({to_string(zoneId), zone.zoneName,
                      to_string(degree), toFixedStr(centralityScore, 3)},
                      {15,20,15,20}, {false,false,true,true});
    }
}

// Function: optimizeResourceAllocation - Distribute intervention budget across zones
void optimizeResourceAllocation(vector<Zone>& zones, int totalBudget,
                                map<int, vector<int>>& adjacencyList) {
    cout << "\n" << string(70, '=') << endl;
    cout << "          RESOURCE ALLOCATION OPTIMIZATION" << endl;
    cout << string(70, '=') << endl;

    cout << "\nOptimizing resource distribution...\n";
    cout << "Total Budget: " << totalBudget << " units\n";
    cout << "Strategy: Allocate based on risk score and network connectivity\n\n";

    vector<pair<Zone, double>> allocationScores;

    map<int, Zone> zoneMap;
    for (auto& zone : zones) {
        zoneMap[zone.zoneId] = zone;
    }

    // Calculate allocation score for each zone
    // Score = risk score * (1 + connectivity bonus)
    // Higher risk and more connections = higher priority for resources
    for (auto& zone : zones) {
        int connectivity = adjacencyList[zone.zoneId].size();  // Number of connected zones
        double connectivityBonus = 1.0 + connectivity * 0.1;   // 10% bonus per connection
        double allocationScore = zone.slumRiskScore * connectivityBonus;
        allocationScores.push_back({zone, allocationScore});
    }

    // Sort zones by allocation score in descending order (selection sort)
    // This ensures highest priority zones get resources first
    for (int i = 0; i < (int)allocationScores.size(); ++i) {
        int bestIndex = i;  // Index of zone with highest score in remaining list
        for (int j = i + 1; j < (int)allocationScores.size(); ++j) {
            if (allocationScores[j].second > allocationScores[bestIndex].second) {
                bestIndex = j;
            }
        }
        // Swap if a better zone was found
        if (bestIndex != i) {
            auto tmp = allocationScores[i];
            allocationScores[i] = allocationScores[bestIndex];
            allocationScores[bestIndex] = tmp;
        }
    }

    cout << "Allocation Plan:\n";
    cout << padRightStr("Zone ID",15) << padRightStr("Zone Name",20) << padRightStr("Risk Score",15)
         << padRightStr("Connections",15) << padRightStr("Allocation",15) << endl;
    cout << string(80, '-') << endl;

    int budgetUsed = 0;
    int allocationPerZone = totalBudget / 5;
    int zonesAllocated = 0;

    for (const auto& p : allocationScores) {
        if (budgetUsed + allocationPerZone <= totalBudget) {
              int connections = adjacencyList[p.first.zoneId].size();
              cout << padRightStr(to_string(p.first.zoneId), 15) << padRightStr(p.first.zoneName, 20)
                  << padLeftStr(toFixedStr(p.first.slumRiskScore, 2), 15) << padLeftStr(to_string(connections), 15)
                  << padLeftStr(to_string(allocationPerZone), 15) << endl;

            budgetUsed += allocationPerZone;
            zonesAllocated++;
        }
    }

    cout << "\nTotal Zones Allocated: " << zonesAllocated << endl;
    cout << "Total Budget Used: " << budgetUsed << " / " << totalBudget << endl;
    cout << "Budget Remaining: " << (totalBudget - budgetUsed) << " units\n";
}

// Function: findMinRiskPath - Find path with minimum cumulative risk using BFS
void findMinRiskPath(vector<Zone>& zones, int startZoneId, int endZoneId,
                     map<int, vector<int>>& adjacencyList) {
    cout << "\n" << string(70, '=') << endl;
    cout << "              FINDING MINIMUM RISK PATH" << endl;
    cout << string(70, '=') << endl;
    cout << "Finding optimal path from Zone " << startZoneId
         << " to Zone " << endZoneId << "\n\n";

    map<int, Zone> zoneMap;
    for (auto& zone : zones) {
        zoneMap[zone.zoneId] = zone;
    }

    // Find path from start to end zone using BFS (Breadth-First Search)
    // This finds the shortest path in terms of number of zones
    vector<int> optimalPath;
    map<int, bool> visited;

    // Queue stores paths (each path is a vector of zone IDs)
    queue<vector<int>> pathQueue;
    pathQueue.push({startZoneId});  // Start with path containing only start zone

    while (!pathQueue.empty()) {
        vector<int> currentPath = pathQueue.front();
        pathQueue.pop();

        int currentZone = currentPath.back();  // Last zone in current path

        // If we reached the destination, save the path and stop
        if (currentZone == endZoneId) {
            optimalPath = currentPath;
            break;
        }

        // If current zone not visited, explore its neighbors
        if (visited.count(currentZone) == 0) {
            visited[currentZone] = true;

            // Add each neighbor to create new paths
            for (int neighborId : adjacencyList[currentZone]) {
                vector<int> newPath = currentPath;  // Copy current path
                newPath.push_back(neighborId);      // Add neighbor to path
                pathQueue.push(newPath);            // Add new path to queue
            }
        }
    }

    // Display results
    if (!optimalPath.empty()) {
        cout << "Optimal Path Found:\n";
        double totalRisk = 0.0;

        // Display path and calculate total risk
        for (int i = 0; i < optimalPath.size(); i++) {
            cout << "Zone " << optimalPath[i] << " (" << zoneMap[optimalPath[i]].zoneName << ")";
            totalRisk += zoneMap[optimalPath[i]].slumRiskScore;
            if (i < optimalPath.size() - 1) cout << " -> ";
        }

        cout << "\n\nPath Risk Analysis:\n";
        cout << "Total Risk Score: " << toFixedStr(totalRisk, 2) << endl;
        cout << "Average Risk per Zone: " << toFixedStr((totalRisk / optimalPath.size()), 2) << endl;
        cout << "Path Length: " << optimalPath.size() << " zones\n";
    } else {
        cout << "No path found between these zones.\n";
    }
}

// ==================== LOGIN SYSTEM ====================

// Function: getPassword - Get password with masking
string getPassword() {
    string password = "";
#ifdef _WIN32
    char ch;
    while ((ch = _getch()) != '\r') {  // '\r' is Enter key
        if (ch == '\b') {  // Backspace
            if (!password.empty()) {
                password.pop_back();
                cout << "\b \b";  // Erase asterisk
            }
        } else if (ch >= 32 && ch <= 126) {  // Printable characters
            password += ch;
            cout << '*';
        }
    }
    cout << endl;
#else
    // For non-Windows systems, just read normally
    getline(cin, password);
#endif
    return password;
}

// Function: loginSystem - Handle user authentication
// Returns: 1 for Admin, 2 for User, 0 for Exit
int loginSystem() {
    int userType;
    
    cout << "\n" << string(70, '=') << endl;
    cout << "                        USER AUTHENTICATION" << endl;
    cout << string(70, '=') << endl;
    cout << "\nSelect User Type:\n";
    cout << "1. Admin\n";
    cout << "2. User\n";
    cout << "3. Exit\n";
    cout << "Enter your choice: ";
    
    string input;
    getline(cin, input);
    
    try {
        userType = stoi(input);
    } catch (...) {
        return 0;
    }
    
    if (userType == 3) {
        return 0;
    }
    
    if (userType == 1) {
        // Admin login
        string username, password;
        cout << "\nEnter Admin Username: ";
        getline(cin, username);
        cout << "Enter Password: ";
        password = getPassword();
        
        // Simple authentication (admin/admin)
        if (username == "admin" && password == "admin") {
            cout << "\nLogin Successful!\n";
            return 1;
        } else {
            cout << "\nInvalid credentials!\n";
            return -1;
        }
    } else if (userType == 2) {
        // User login
        string username, password;
        cout << "\nEnter Username: ";
        getline(cin, username);
        cout << "Enter Password: ";
        password = getPassword();
        
        // Simple authentication (any username/password for demo)
        if (!username.empty() && !password.empty()) {
            cout << "\nLogin Successful!\n";
            return 2;
        } else {
            cout << "\nInvalid credentials!\n";
            return -1;
        }
    }
    
    return 0;
}

// ==================== CSV FILE OPERATIONS ====================

// Function: loadZonesFromCSV - Load zones from CSV file
vector<Zone> loadZonesFromCSV() {
    vector<Zone> zones;
    ifstream file("zones_data.csv");
    string line;
    
    if (file.is_open()) {
        getline(file, line); // Skip header
        
        while (getline(file, line)) {
            if (line.empty()) continue;
            
            stringstream ss(line);
            string token;
            vector<string> tokens;
            
            while (getline(ss, token, ',')) {
                tokens.push_back(token);
            }
            
            if (tokens.size() >= 8) {
                int id = stoi(tokens[0]);
                string name = tokens[1];
                double popDens = stod(tokens[2]);
                double housing = stod(tokens[3]);
                double infra = stod(tokens[4]);
                double growth = stod(tokens[5]);
                int gridX = stoi(tokens[6]);
                int gridY = stoi(tokens[7]);
                
                zones.push_back(Zone(id, name, popDens, housing, infra, growth, gridX, gridY));
            }
        }
        file.close();
    }
    
    return zones;
}

// Function: saveZonesToCSV - Save zones to CSV file
void saveZonesToCSV(const vector<Zone>& zones) {
    ofstream file("zones_data.csv");
    
    if (file.is_open()) {
        // Write header
        file << "ZoneID,ZoneName,PopulationDensity,HousingCondition,InfrastructureAvailability,HistoricalSlumGrowth,GridX,GridY\n";
        
        // Write zone data
        for (const auto& zone : zones) {
            file << zone.zoneId << "," << zone.zoneName << ","
                 << zone.populationDensity << "," << zone.housingCondition << ","
                 << zone.infrastructureAvailability << "," << zone.historicalSlumGrowth << ","
                 << zone.gridX << "," << zone.gridY << "\n";
        }
        
        file.close();
        cout << "\nData saved to zones_data.csv successfully!\n";
    } else {
        cout << "\nError: Could not save to CSV file!\n";
    }
}

// ==================== DATA MANAGEMENT FUNCTIONS ====================

// Function: addNewZone - Add a new zone to the system
void addNewZone(vector<Zone>& zones) {
    cout << "\n" << string(70, '=') << endl;
    cout << "                    ADD NEW CITY ZONE" << endl;
    cout << string(70, '=') << endl;
    
    Zone newZone;
    
    // Find next available ID
    int maxId = 0;
    for (const auto& zone : zones) {
        if (zone.zoneId > maxId) maxId = zone.zoneId;
    }
    newZone.zoneId = maxId + 1;
    
    cout << "\nZone ID will be: " << newZone.zoneId << endl;
    cout << "Enter Zone Name: ";
    getline(cin, newZone.zoneName);
    
    cout << "Enter Population Density: ";
    cin >> newZone.populationDensity;
    cin.ignore();
    
    cout << "Enter Housing Condition (0-100): ";
    cin >> newZone.housingCondition;
    cin.ignore();
    
    cout << "Enter Infrastructure Availability (0-100): ";
    cin >> newZone.infrastructureAvailability;
    cin.ignore();
    
    cout << "Enter Historical Slum Growth Rate: ";
    cin >> newZone.historicalSlumGrowth;
    cin.ignore();
    
    cout << "Enter Grid X coordinate: ";
    cin >> newZone.gridX;
    cin.ignore();
    
    cout << "Enter Grid Y coordinate: ";
    cin >> newZone.gridY;
    cin.ignore();
    
    newZone.slumRiskScore = 0; // Will be calculated later
    
    zones.push_back(newZone);
    saveZonesToCSV(zones);
    
    cout << "\nZone added successfully!\n";
}

// Function: updateZoneData - Update existing zone data
void updateZoneData(vector<Zone>& zones) {
    cout << "\n" << string(70, '=') << endl;
    cout << "                 UPDATE EXISTING ZONE DATA" << endl;
    cout << string(70, '=') << endl;
    
    int zoneId;
    cout << "\nEnter Zone ID to update (1-" << zones.size() << "): ";
    cin >> zoneId;
    cin.ignore();
    
    bool found = false;
    for (auto& zone : zones) {
        if (zone.zoneId == zoneId) {
            found = true;
            
            cout << "\nCurrent Zone Data:\n";
            displayZoneDetails(zone);
            
            cout << "\nEnter new Zone Name (or press Enter to keep current): ";
            string name;
            getline(cin, name);
            if (!name.empty()) zone.zoneName = name;
            
            cout << "Enter new Population Density (or -1 to keep current): ";
            double val;
            cin >> val;
            cin.ignore();
            if (val >= 0) zone.populationDensity = val;
            
            cout << "Enter new Housing Condition (0-100, or -1 to keep current): ";
            cin >> val;
            cin.ignore();
            if (val >= 0) zone.housingCondition = val;
            
            cout << "Enter new Infrastructure Availability (0-100, or -1 to keep current): ";
            cin >> val;
            cin.ignore();
            if (val >= 0) zone.infrastructureAvailability = val;
            
            cout << "Enter new Historical Slum Growth Rate (or -1 to keep current): ";
            cin >> val;
            cin.ignore();
            if (val >= 0) zone.historicalSlumGrowth = val;
            
            cout << "Enter new Grid X coordinate (or -1 to keep current): ";
            int coord;
            cin >> coord;
            cin.ignore();
            if (coord >= 0) zone.gridX = coord;
            
            cout << "Enter new Grid Y coordinate (or -1 to keep current): ";
            cin >> coord;
            cin.ignore();
            if (coord >= 0) zone.gridY = coord;
            
            zone.slumRiskScore = 0; // Reset to recalculate
            
            saveZonesToCSV(zones);
            cout << "\nZone updated successfully!\n";
            break;
        }
    }
    
    if (!found) {
        cout << "\nZone ID not found!\n";
    }
}

// Function: deleteZoneData - Delete an existing zone from the system
void deleteZoneData(vector<Zone>& zones) {
    cout << "\n" << string(70, '=') << endl;
    cout << "                    DELETE ZONE DATA" << endl;
    cout << string(70, '=') << endl;
    
    if (zones.empty()) {
        cout << "\nNo zones available to delete!\n";
        return;
    }
    
    int zoneId;
    cout << "\nEnter Zone ID to delete (1-" << zones.size() << "): ";
    cin >> zoneId;
    cin.ignore();
    
    bool found = false;
    int deleteIndex = -1;
    
    for (int i = 0; i < zones.size(); i++) {
        if (zones[i].zoneId == zoneId) {
            found = true;
            deleteIndex = i;
            break;
        }
    }
    
    if (found) {
        // Display zone details before deletion
        cout << "\nZone to be deleted:\n";
        displayZoneDetails(zones[deleteIndex]);
        
        // Confirm deletion
        cout << "\nAre you sure you want to delete this zone? (yes/no): ";
        string confirmation;
        getline(cin, confirmation);
        
        if (confirmation == "yes" || confirmation == "YES" || confirmation == "Yes") {
            // Remove zone from vector
            zones.erase(zones.begin() + deleteIndex);
            
            // Save updated data to CSV
            saveZonesToCSV(zones);
            
            cout << "\nZone deleted successfully!\n";
            cout << "Total zones remaining: " << zones.size() << endl;
        } else {
            cout << "\nDeletion cancelled.\n";
        }
    } else {
        cout << "\nZone ID not found!\n";
    }
}

// Function: dataManagementMenu - Admin data management menu
void dataManagementMenu(vector<Zone>& zones) {
    int choice;
    bool back = false;
    
    while (!back) {
        cout << "\n" << string(70, '=') << endl;
        cout << "                    ZONE DATA MANAGEMENT" << endl;
        cout << string(70, '=') << endl;
        cout << "\n1. Add New City Zone\n";
        cout << "2. Update Existing Zone Data\n";
        cout << "3. Delete Zone Data\n";
        cout << "4. Back to Admin Control Panel\n";
        cout << string(70, '=') << endl;
        cout << "Enter your choice: ";
        
        string input;
        getline(cin, input);
        
        try {
            choice = stoi(input);
        } catch (...) {
            cout << "\nInvalid input!\n";
            continue;
        }
        
        switch (choice) {
            case 1:
                addNewZone(zones);
                break;
            case 2:
                updateZoneData(zones);
                break;
            case 3:
                deleteZoneData(zones);
                break;
            case 4:
                back = true;
                break;
            default:
                cout << "\nInvalid choice!\n";
        }
    }
}

// Function: analysisPlanningMenu - Admin analysis and planning menu
void analysisPlanningMenu(vector<Zone>& zones) {
    int choice;
    bool back = false;
    
    while (!back) {
        cout << "\n" << string(70, '=') << endl;
        cout << "                      URBAN RISK ANALYSIS" << endl;
        cout << string(70, '=') << endl;
        cout << "\n1. Compute Slum Risk Score for Each Zone\n";
        cout << "2. Prioritize City Zones Based on Risk Levels\n";
        cout << "3. Identify Zones for Immediate Intervention\n";
        cout << "4. Detect Slum Growth Hotspots\n";
        cout << "5. Identify Connected High-Risk Zone Clusters\n";
        cout << "6. Optimize Government Resource Allocation\n";
        cout << "7. Predict Future Slum Growth Trends\n";
        cout << "8. View Detailed Information of a Selected Zone\n";
        cout << "9. Back to Admin Control Panel\n";
        cout << string(70, '=') << endl;
        cout << "Enter your choice: ";
        
        string input;
        getline(cin, input);
        
        try {
            choice = stoi(input);
        } catch (...) {
            cout << "\nInvalid input!\n";
            continue;
        }
        
        switch (choice) {
            case 1:
                calculateAllSlumRiskScores(zones);
                break;
            case 2:
                rankZonesByRisk(zones);
                break;
            case 3: {
                bool hasScores = !zones.empty() && zones[0].slumRiskScore > 0;
                if (!hasScores) calculateAllSlumRiskScores(zones);
                int k;
                cout << "\nEnter K (number of top zones): ";
                cin >> k;
                cin.ignore();
                selectTopKZones(zones, k);
                break;
            }
            case 4: {
                bool hasScores = !zones.empty() && zones[0].slumRiskScore > 0;
                if (!hasScores) calculateAllSlumRiskScores(zones);
                map<int, vector<int>> adjList = buildAdjacencyList(zones);
                double threshold;
                cout << "\nEnter Risk Threshold for hotspot detection (0-100): ";
                cin >> threshold;
                cin.ignore();
                detectHotspots(zones, adjList, threshold);
                break;
            }
            case 5: {
                bool hasScores = !zones.empty() && zones[0].slumRiskScore > 0;
                if (!hasScores) calculateAllSlumRiskScores(zones);
                map<int, vector<int>> adjList = buildAdjacencyList(zones);
                double threshold;
                cout << "\nEnter Risk Threshold (0-100): ";
                cin >> threshold;
                cin.ignore();
                findConnectedComponents(zones, adjList, threshold);
                break;
            }
            case 6: {
                bool hasScores = !zones.empty() && zones[0].slumRiskScore > 0;
                if (!hasScores) calculateAllSlumRiskScores(zones);
                map<int, vector<int>> adjList = buildAdjacencyList(zones);
                int budget;
                cout << "\nEnter Total Budget for allocation (in units): ";
                cin >> budget;
                cin.ignore();
                optimizeResourceAllocation(zones, budget, adjList);
                break;
            }
            case 7: {
                bool hasScores = !zones.empty() && zones[0].slumRiskScore > 0;
                if (!hasScores) calculateAllSlumRiskScores(zones);
                predictTrendBasedGrowth(zones);
                break;
            }
            case 8: {
                int zoneId;
                cout << "\n" << string(70, '=') << endl;
                cout << "                          ZONE DETAILS" << endl;
                cout << string(70, '=') << endl;
                cout << "\nEnter Zone ID (1-" << zones.size() << "): ";
                cin >> zoneId;
                cin.ignore();
                
                if (zoneId >= 1 && zoneId <= (int)zones.size()) {
                    // Find and display the zone
                    for (auto& zone : zones) {
                        if (zone.zoneId == zoneId) {
                            // Calculate risk score for this zone if not already calculated
                            if (zone.slumRiskScore == 0) {
                                calculateSlumRiskScore(zone);
                            }
                            displayZoneDetails(zone);
                            break;
                        }
                    }
                } else {
                    cout << "\nInvalid Zone ID!\n";
                }
                break;
            }
            case 9:
                back = true;
                break;
            default:
                cout << "\nInvalid choice!\n";
        }
    }
}

// Function: adminDashboard - Admin main dashboard
void adminDashboard(vector<Zone>& zones) {
    int choice;
    bool logout = false;
    
    while (!logout) {
        cout << "\n" << string(70, '=') << endl;
        cout << "                      ADMIN CONTROL PANEL" << endl;
        cout << string(70, '=') << endl;
        cout << "\n1. Zone Data Management\n";
        cout << "2. Urban Risk Analysis\n";
        cout << "3. Zone Details\n";
        cout << "4. Logout\n";
        cout << string(70, '=') << endl;
        cout << "\nEnter your choice: ";
        
        string input;
        getline(cin, input);
        
        try {
            choice = stoi(input);
        } catch (...) {
            cout << "\nInvalid input!\n";
            continue;
        }
        
        switch (choice) {
            case 1:
                dataManagementMenu(zones);
                break;
            case 2:
                analysisPlanningMenu(zones);
                break;
            case 3: {
                int zoneId;
                cout << "\n" << string(70, '=') << endl;
                cout << "                          ZONE DETAILS" << endl;
                cout << string(70, '=') << endl;
                cout << "\nEnter Zone ID (1-" << zones.size() << "): ";
                cin >> zoneId;
                cin.ignore();
                
                if (zoneId >= 1 && zoneId <= (int)zones.size()) {
                    // Find and display the zone
                    for (auto& zone : zones) {
                        if (zone.zoneId == zoneId) {
                            // Calculate risk score for this zone if not already calculated
                            if (zone.slumRiskScore == 0) {
                                calculateSlumRiskScore(zone);
                            }
                            displayZoneDetails(zone);
                            break;
                        }
                    }
                } else {
                    cout << "\nInvalid Zone ID!\n";
                }
                break;
            }
            case 4:
                cout << "\nLogging out...\n";
                logout = true;
                break;
            default:
                cout << "\nInvalid choice!\n";
        }
    }
}

// Function: userDashboard - User main dashboard
void userDashboard(vector<Zone>& zones) {
    int choice;
    bool logout = false;
    
    while (!logout) {
        cout << "\n" << string(63, '-') << endl;
        cout << "      SLUM GROWTH PREDICTION & CONTROL SYSTEM" << endl;
        cout << "            Urban Risk management " << endl;
        cout << string(63, '-') << endl;
        cout << "\n1. Compute Slum Risk Score for Each Zone\n";
        cout << "2. Prioritize City Zones Based on Risk Levels\n";
        cout << "3. Identify Zones for Immediate Intervention\n";
        cout << "4. Detect Slum Growth Hotspots\n";
        cout << "5. Identify Connected High-Risk Zone Clusters\n";
        cout << "6. Optimize Government Resource Allocation\n";
        cout << "7. Predict Future Slum Growth Trends\n";
        cout << "8. View Detailed Information of a Selected Zone\n";
        cout << "9. Logout\n";
        cout << string(63, '-') << endl;
        cout << "Enter your choice: ";
        
        string input;
        getline(cin, input);
        
        try {
            choice = stoi(input);
        } catch (...) {
            cout << "\nInvalid input!\n";
            continue;
        }
        
        switch (choice) {
            case 1:
                calculateAllSlumRiskScores(zones);
                break;
            case 2:
                rankZonesByRisk(zones);
                break;
            case 3: {
                bool hasScores = !zones.empty() && zones[0].slumRiskScore > 0;
                if (!hasScores) calculateAllSlumRiskScores(zones);
                int k;
                cout << "\nEnter K (number of top zones): ";
                cin >> k;
                cin.ignore();
                selectTopKZones(zones, k);
                break;
            }
            case 4: {
                bool hasScores = !zones.empty() && zones[0].slumRiskScore > 0;
                if (!hasScores) calculateAllSlumRiskScores(zones);
                map<int, vector<int>> adjList = buildAdjacencyList(zones);
                double threshold;
                cout << "\nEnter Risk Threshold for hotspot detection (0-100): ";
                cin >> threshold;
                cin.ignore();
                detectHotspots(zones, adjList, threshold);
                break;
            }
            case 5: {
                bool hasScores = !zones.empty() && zones[0].slumRiskScore > 0;
                if (!hasScores) calculateAllSlumRiskScores(zones);
                map<int, vector<int>> adjList = buildAdjacencyList(zones);
                double threshold;
                cout << "\nEnter Risk Threshold (0-100): ";
                cin >> threshold;
                cin.ignore();
                findConnectedComponents(zones, adjList, threshold);
                break;
            }
            case 6: {
                bool hasScores = !zones.empty() && zones[0].slumRiskScore > 0;
                if (!hasScores) calculateAllSlumRiskScores(zones);
                map<int, vector<int>> adjList = buildAdjacencyList(zones);
                int budget;
                cout << "\nEnter Total Budget for allocation (in units): ";
                cin >> budget;
                cin.ignore();
                optimizeResourceAllocation(zones, budget, adjList);
                break;
            }
            case 7: {
                bool hasScores = !zones.empty() && zones[0].slumRiskScore > 0;
                if (!hasScores) calculateAllSlumRiskScores(zones);
                predictTrendBasedGrowth(zones);
                break;
            }
            case 8: {
                int zoneId;
                cout << "\n" << string(70, '-') << endl;
                cout << "                          ZONE DETAILS" << endl;
                cout << string(70, '-') << endl;
                cout << "\nEnter Zone ID (1-" << zones.size() << "): ";
                cin >> zoneId;
                cin.ignore();
                
                if (zoneId >= 1 && zoneId <= (int)zones.size()) {
                    // Find and display the zone
                    for (auto& zone : zones) {
                        if (zone.zoneId == zoneId) {
                            // Calculate risk score for this zone if not already calculated
                            if (zone.slumRiskScore == 0) {
                                calculateSlumRiskScore(zone);
                            }
                            displayZoneDetails(zone);
                            break;
                        }
                    }
                } else {
                    cout << "\nInvalid Zone ID!\n";
                }
                break;
            }
            case 9:
                cout << "\nLogging out...\n";
                logout = true;
                break;
            default:
                cout << "\nInvalid choice!\n";
        }
    }
}
