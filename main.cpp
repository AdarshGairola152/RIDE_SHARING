#include <iostream>
#include <vector>
#include <string>
#include <queue>
#include <unordered_map>
#include <algorithm>
#include <iomanip>
#include <limits>
#include <cmath>

// ============================================================================
// CONSTANTS & GRAPH DEFINITIONS
// ============================================================================

const double INF = 1e9; // Representing infinity for unreachable routes

// Predefined locations (Graph Nodes)
const std::vector<std::string> LOCATIONS = {
    "GEHU (Graphic Era Hill University)", // 0
    "GEU (Graphic Era University)",      // 1
    "ISBT",                              // 2
    "Ghanta Ghar",                       // 3
    "Rajpur Road",                       // 4
    "Prem Nagar",                        // 5
    "UPES (Bidholi)",                    // 6
    "FRI",                               // 7
    "Ballupur",                          // 8
    "Railway Station",                   // 9
    "Jakhan",                            // 10
    "Patel Nagar",                       // 11
    "Karanpur",                          // 12
    "Subhash Nagar",                     // 13
    "Sahastradhara Crossing",            // 14
    "Rispana Pul",                       // 15
    "Pacific Mall",                      // 16
    "Dilaram Bazar"                      // 17
};

// Structure representing an Edge in our Adjacency List
struct Edge {
    int to;
    double weight; // Distance in kilometers
};

// Adjacency List representing the weighted graph
using Graph = std::vector<std::vector<Edge>>;

// ============================================================================
// DATA STRUCTURES FOR RIDE SHARING
// ============================================================================

// Structure representing a Path and its distance
struct PathResult {
    double distance;
    std::vector<int> path;
};

// Class representing a Driver/Ride Provider
class Driver {
public:
    int id;
    std::string name;
    std::string phone;   // Driver's contact number
    int curLoc;          // Source location index
    int destLoc;         // Destination location index
    int totalSeats;
    int availableSeats;
    double directDistance;
    std::vector<int> directPath;
    bool active;

    Driver(int id, std::string name, std::string phone, int curLoc, int destLoc, int seats, double distance, std::vector<int> path)
        : id(id), name(name), phone(phone), curLoc(curLoc), destLoc(destLoc), totalSeats(seats), 
          availableSeats(seats), directDistance(distance), directPath(path), active(true) {}
};

// Class representing a Rider
class Rider {
public:
    std::string name;
    int srcLoc;          // Start location index
    int destLoc;         // Destination location index

    Rider(std::string name, int src, int dest)
        : name(name), srcLoc(src), destLoc(dest) {}
};

// ============================================================================
// ALGORITHMS (DIJKSTRA & MATCHING)
// ============================================================================

class DijkstraSolver {
public:
    // Computes the shortest path from single source to single destination
    static PathResult solve(const Graph& graph, int src, int dest) {
        int n = graph.size();
        std::vector<double> dist(n, INF);
        std::vector<int> parent(n, -1);
        
        // Min-Heap Priority Queue: stores pair of (distance, vertex_index)
        using pii = std::pair<double, int>;
        std::priority_queue<pii, std::vector<pii>, std::greater<pii>> pq;
        
        dist[src] = 0.0;
        pq.push({0.0, src});
        
        while (!pq.empty()) {
            auto [d, u] = pq.top();
            pq.pop();
            
            // If we found a shorter path already, skip
            if (d > dist[u]) continue;
            
            // Early exit if we reached destination
            if (u == dest) break;
            
            for (const auto& edge : graph[u]) {
                int v = edge.to;
                double w = edge.weight;
                if (dist[u] + w < dist[v]) {
                    dist[v] = dist[u] + w;
                    parent[v] = u;
                    pq.push({dist[v], v});
                }
            }
        }
        
        PathResult result;
        result.distance = dist[dest];
        if (dist[dest] < INF) {
            int curr = dest;
            while (curr != -1) {
                result.path.push_back(curr);
                curr = parent[curr];
            }
            std::reverse(result.path.begin(), result.path.end());
        }
        return result;
    }

    // Computes Single-Source Shortest Path (SSSP) to all nodes
    static std::vector<double> solveSSSP(const Graph& graph, int src) {
        int n = graph.size();
        std::vector<double> dist(n, INF);
        
        using pii = std::pair<double, int>;
        std::priority_queue<pii, std::vector<pii>, std::greater<pii>> pq;
        
        dist[src] = 0.0;
        pq.push({0.0, src});
        
        while (!pq.empty()) {
            auto [d, u] = pq.top();
            pq.pop();
            
            if (d > dist[u]) continue;
            
            for (const auto& edge : graph[u]) {
                int v = edge.to;
                double w = edge.weight;
                if (dist[u] + w < dist[v]) {
                    dist[v] = dist[u] + w;
                    pq.push({dist[v], v});
                }
            }
        }
        return dist;
    }
};

// Struct to represent a candidate driver match
struct DriverMatch {
    int index;          // Index in active drivers list
    Driver* driverPtr;
    double detour;
    double pickupDist;
};

// ============================================================================
// SYSTEM MANAGER (RIDE MATCHING SYSTEM)
// ============================================================================

class RideMatchingSystem {
public:
    // Struct to record confirmed rider bookings in real-time
    struct BookingRecord {
        std::string riderName;
        std::string driverName;
        int srcLoc;
        int destLoc;
        double distance;
    };

private:
    Graph graph;
    std::vector<Driver> drivers;
    std::vector<BookingRecord> bookings;
    int nextDriverId;

    // Helper to build Dehradun's Graph
    void initializeGraph() {
        int n = LOCATIONS.size();
        graph.assign(n, std::vector<Edge>());

        // Helper to add bidirectional roads
        auto addRoad = [this](int u, int v, double w) {
            graph[u].push_back({v, w});
            graph[v].push_back({u, w});
        };

        // Road network implementation (Distances in km)
        addRoad(0, 1, 0.5);   // GEHU <-> GEU
        addRoad(0, 2, 3.5);   // GEHU <-> ISBT
        addRoad(1, 2, 3.0);   // GEU <-> ISBT
        addRoad(2, 8, 5.0);   // ISBT <-> Ballupur
        addRoad(2, 9, 5.5);   // ISBT <-> Railway Station
        addRoad(9, 3, 1.5);   // Railway Station <-> Ghanta Ghar
        addRoad(3, 4, 2.0);   // Ghanta Ghar <-> Rajpur Road
        addRoad(8, 3, 3.5);   // Ballupur <-> Ghanta Ghar
        addRoad(8, 7, 2.5);   // Ballupur <-> FRI
        addRoad(7, 5, 4.5);   // FRI <-> Prem Nagar
        addRoad(8, 5, 6.0);   // Ballupur <-> Prem Nagar
        addRoad(5, 6, 11.0);  // Prem Nagar <-> UPES
        addRoad(9, 8, 3.5);   // Railway Station <-> Ballupur
        addRoad(4, 6, 16.0);  // Rajpur Road <-> UPES

        // Expanded Locations Network
        addRoad(0, 13, 1.0);  // GEHU <-> Subhash Nagar
        addRoad(1, 13, 0.8);  // GEU <-> Subhash Nagar
        addRoad(13, 2, 2.2);  // Subhash Nagar <-> ISBT
        addRoad(2, 11, 2.5);  // ISBT <-> Patel Nagar
        addRoad(11, 9, 3.0);  // Patel Nagar <-> Railway Station
        addRoad(11, 8, 3.5);  // Patel Nagar <-> Ballupur
        addRoad(3, 12, 1.8);  // Ghanta Ghar <-> Karanpur
        addRoad(12, 4, 2.2);  // Karanpur <-> Rajpur Road
        addRoad(3, 17, 2.5);  // Ghanta Ghar <-> Dilaram Bazar
        addRoad(17, 4, 1.5);  // Dilaram Bazar <-> Rajpur Road
        addRoad(17, 12, 1.2); // Dilaram Bazar <-> Karanpur
        addRoad(4, 10, 3.0);  // Rajpur Road <-> Jakhan
        addRoad(10, 16, 1.0); // Jakhan <-> Pacific Mall
        addRoad(16, 6, 15.0); // Pacific Mall <-> UPES
        addRoad(17, 14, 3.5); // Dilaram Bazar <-> Sahastradhara Crossing
        addRoad(4, 14, 2.8);  // Rajpur Road <-> Sahastradhara Crossing
        addRoad(2, 15, 7.0);  // ISBT <-> Rispana Pul
        addRoad(15, 9, 4.0);  // Rispana Pul <-> Railway Station
        addRoad(15, 14, 5.5); // Rispana Pul <-> Sahastradhara Crossing
    }

    // Pre-populate some active rides for demo purposes
    void prePopulateDrivers() {
        // Driver 1: Aarav, ISBT -> GEHU, Seats: 1
        registerDriverDirect("Aarav", "+91-98765-43210", 2, 0, 1);
        // Driver 2: Neha, GEU -> Prem Nagar, Seats: 1
        registerDriverDirect("Neha", "+91-87654-32109", 1, 5, 1);
        // Driver 3: Rohan, Ballupur -> GEHU, Seats: 4
        registerDriverDirect("Rohan", "+91-76543-21098", 8, 0, 4);
        // Driver 4: Simran, GEHU -> UPES, Seats: 1
        registerDriverDirect("Simran", "+91-95432-10987", 0, 6, 1);
    }

public:
    RideMatchingSystem() : nextDriverId(101) {
        initializeGraph();
        prePopulateDrivers();
    }

    const Graph& getGraph() const { return graph; }

    // University Constraint check (XOR constraint)
    bool isValidUniversityRoute(int src, int dest) const {
        // Index 0 is GEHU, 1 is GEU
        // Valid if exactly one of them is GEHU/GEU, but not both
        bool isSrcUni = (src == 0 || src == 1);
        bool isDestUni = (dest == 0 || dest == 1);
        return isSrcUni != isDestUni;
    }

    // Direct registration helper (skips prints/validations for startup)
    void registerDriverDirect(std::string name, std::string phone, int src, int dest, int seats) {
        PathResult res = DijkstraSolver::solve(graph, src, dest);
        if (res.distance < INF) {
            drivers.push_back(Driver(nextDriverId++, name, phone, src, dest, seats, res.distance, res.path));
        }
    }

    // Register a Driver via terminal inputs
    bool registerDriver(std::string name, std::string phone, int src, int dest, int seats) {
        // 1. University Validation (XOR check)
        if (!isValidUniversityRoute(src, dest)) {
            std::cout << "\n\033[1;31m[REJECTED] University Constraint Violated!\033[0m\n";
            std::cout << "For campus safety and resource allocation, EXACTLY ONE of your START\n";
            std::cout << "and DESTINATION locations must be GEHU or GEU (campus-to-campus or public-to-public not allowed).\n";
            return false;
        }

        // 2. Routing Check
        PathResult res = DijkstraSolver::solve(graph, src, dest);
        if (res.distance >= INF) {
            std::cout << "\n\033[1;31m[REJECTED] Unreachable Location Error!\033[0m\n";
            std::cout << "There is no road connectivity between the selected locations.\n";
            return false;
        }

        // 3. Register Driver
        drivers.push_back(Driver(nextDriverId++, name, phone, src, dest, seats, res.distance, res.path));
        
        std::cout << "\n\033[1;32m[SUCCESS] Driver registered successfully!\033[0m\n";
        std::cout << "-------------------------------------------\n";
        std::cout << "Driver ID:         " << nextDriverId - 1 << "\n";
        std::cout << "Driver Name:       " << name << "\n";
        std::cout << "Phone Number:      " << phone << "\n";
        std::cout << "Route:             ";
        printPath(res.path);
        std::cout << "Total Distance:    " << std::fixed << std::setprecision(2) << res.distance << " km\n";
        std::cout << "Estimated Fare:    Rs. " << std::fixed << std::setprecision(2) << (res.distance * 8.0) << "\n";
        std::cout << "Available Seats:   " << seats << "\n";
        std::cout << "-------------------------------------------\n";
        return true;
    }

    // Perform Rider query and match drivers in real-time
    std::vector<DriverMatch> matchRider(int src, int dest) {
        std::vector<DriverMatch> matches;

        // 1. Calculate rider path properties
        PathResult riderRoute = DijkstraSolver::solve(graph, src, dest);
        if (riderRoute.distance >= INF) {
            return matches; // Unreachable
        }

        // 2. Precompute SSSPs to optimize routing queries
        // distFromSrc[x] stores distance from rider's source to node x
        std::vector<double> distFromSrc = DijkstraSolver::solveSSSP(graph, src);
        // distFromDest[x] stores distance from rider's destination to node x
        std::vector<double> distFromDest = DijkstraSolver::solveSSSP(graph, dest);

        // 3. Evaluate each active driver
        for (size_t i = 0; i < drivers.size(); ++i) {
            Driver& d = drivers[i];
            if (!d.active || d.availableSeats <= 0) continue;

            double pickupDist = distFromSrc[d.curLoc]; // Undirected graph: D(d.curLoc, src) == D(src, d.curLoc)
            double rideDist = riderRoute.distance;     // D(src, dest)
            double dropoffDist = distFromDest[d.destLoc]; // D(dest, d.destLoc)

            // Check if paths exist
            if (pickupDist >= INF || dropoffDist >= INF) continue;

            double sharedDist = pickupDist + rideDist + dropoffDist;
            double detour = sharedDist - d.directDistance;

            // Route similarity filter: Detour must be within an acceptable range (e.g. 8.0 km)
            const double DETOUR_THRESHOLD = 8.0;
            if (detour <= DETOUR_THRESHOLD) {
                matches.push_back({ (int)i, &d, detour, pickupDist });
            }
        }

        // 4. Sort matches based on detour (primary) and pickup proximity (secondary)
        std::sort(matches.begin(), matches.end(), [](const DriverMatch& a, const DriverMatch& b) {
            if (std::abs(a.detour - b.detour) > 1e-4) {
                return a.detour < b.detour;
            }
            return a.pickupDist < b.pickupDist;
        });

        return matches;
    }

    // Book a ride and update available seats
    bool bookRide(int driverIdx, const std::string& riderName, int src, int dest) {
        if (driverIdx < 0 || driverIdx >= (int)drivers.size()) return false;
        
        Driver& d = drivers[driverIdx];
        if (d.availableSeats <= 0) return false;

        d.availableSeats--;
        if (d.availableSeats == 0) {
            d.active = false; // Remove driver from active pool when seats are full
        }

        PathResult riderRoute = DijkstraSolver::solve(graph, src, dest);

        // Save booking record in real-time
        bookings.push_back({riderName, d.name, src, dest, riderRoute.distance});

        // Printing Booking Receipt
        std::cout << "\n\033[1;32m===========================================\033[0m\n";
        std::cout << "\033[1;32m            BOOKING CONFIRMATION           \033[0m\n";
        std::cout << "\033[1;32m===========================================\033[0m\n";
        std::cout << "Rider Name:         " << riderName << "\n";
        std::cout << "Pickup Point:       " << LOCATIONS[src] << "\n";
        std::cout << "Drop Location:      " << LOCATIONS[dest] << "\n";
        std::cout << "Assigned Driver:    " << d.name << " (ID: " << d.id << ")\n";
        std::cout << "Driver Phone No:    " << d.phone << " (For easy communication)\n";
        std::cout << "Driver Original:    " << LOCATIONS[d.curLoc] << " -> " << LOCATIONS[d.destLoc] << "\n";
        std::cout << "Ride Distance:      " << std::fixed << std::setprecision(2) << riderRoute.distance << " km\n";
        std::cout << "Estimated Fare:     Rs. " << std::fixed << std::setprecision(2) << (riderRoute.distance * 8.0) << " (@ Rs. 8/km)\n";
        std::cout << "Shortest Path:      ";
        printPath(riderRoute.path);
        std::cout << "Remaining Seats:    " << d.availableSeats << "\n";
        std::cout << "\033[1;32m===========================================\033[0m\n";
        std::cout << "Enjoy your ride! Please stay safe and share costs responsibly.\n";
        return true;
    }

    // Display list of all registered drivers
    void displayDrivers() const {
        bool any = false;
        std::cout << "\n====================================================================================================\n";
        std::cout << "                                ACTIVE DRIVERS / RIDES REGISTRATION LIST                            \n";
        std::cout << "====================================================================================================\n";
        std::cout << std::left << std::setw(6) << "ID"
                  << std::setw(12) << "Driver"
                  << std::setw(16) << "Phone No"
                  << std::setw(20) << "Current Location"
                  << std::setw(20) << "Destination"
                  << std::setw(12) << "Route Dist"
                  << std::setw(10) << "Seats Left" << "\n";
        std::cout << "----------------------------------------------------------------------------------------------------\n";
        
        for (const auto& d : drivers) {
            if (d.active && d.availableSeats > 0) {
                any = true;
                std::cout << std::left << std::setw(6) << d.id
                          << std::setw(12) << d.name
                          << std::setw(16) << d.phone
                          << std::setw(20) << truncateName(LOCATIONS[d.curLoc], 18)
                          << std::setw(20) << truncateName(LOCATIONS[d.destLoc], 18)
                          << std::fixed << std::setprecision(2) << std::setw(12) << d.directDistance
                          << std::setw(10) << d.availableSeats << "\n";
            }
        }
        if (!any) {
            std::cout << "                 No active drivers registered at the moment.                     \n";
        }
        std::cout << "====================================================================================================\n";
    }

    // Display list of all rider booking logs
    void displayBookings() const {
        std::cout << "\n=================================================================================\n";
        std::cout << "                      REAL-TIME RIDER BOOKING LOGS                               \n";
        std::cout << "=================================================================================\n";
        if (bookings.empty()) {
            std::cout << "                 No active rider bookings recorded in the system yet.            \n";
            std::cout << "=================================================================================\n";
            return;
        }
        std::cout << std::left << std::setw(15) << "Rider"
                  << std::setw(12) << "Driver"
                  << std::setw(20) << "Pickup"
                  << std::setw(20) << "Destination"
                  << std::setw(12) << "Distance" << "\n";
        std::cout << "---------------------------------------------------------------------------------\n";
        for (const auto& b : bookings) {
            std::cout << std::left << std::setw(15) << truncateName(b.riderName, 13)
                      << std::setw(12) << truncateName(b.driverName, 10)
                      << std::setw(20) << truncateName(LOCATIONS[b.srcLoc], 18)
                      << std::setw(20) << truncateName(LOCATIONS[b.destLoc], 18)
                      << std::fixed << std::setprecision(2) << std::setw(12) << b.distance << "\n";
        }
        std::cout << "=================================================================================\n";
    }

    // Printing representation of graph
    void displayGraph() const {
        std::cout << "\n=========================================================\n";
        std::cout << "         DEHRADUN ROAD NETWORK REPRESENTATION            \n";
        std::cout << "                  (ADJACENCY LIST)                       \n";
        std::cout << "=========================================================\n";
        for (size_t i = 0; i < graph.size(); ++i) {
            std::cout << "[" << i << "] " << LOCATIONS[i] << ":\n";
            for (const auto& edge : graph[i]) {
                std::cout << "    --> " << LOCATIONS[edge.to] 
                          << " (Distance: " << edge.weight << " km)\n";
            }
            std::cout << "---------------------------------------------------------\n";
        }
    }

    // Helper functions for terminal display
    static void printPath(const std::vector<int>& path) {
        for (size_t i = 0; i < path.size(); ++i) {
            std::cout << LOCATIONS[path[i]];
            if (i < path.size() - 1) std::cout << " -> ";
        }
        std::cout << "\n";
    }

    static std::string truncateName(const std::string& str, size_t maxLen) {
        if (str.length() > maxLen) {
            return str.substr(0, maxLen - 3) + "...";
        }
        return str;
    }
};

// ============================================================================
// CONSOLE INPUT UTILITIES
// ============================================================================

// Bulletproof integer input validation
int getIntegerInput(const std::string& prompt, int minVal, int maxVal) {
    int val;
    while (true) {
        std::cout << prompt;
        if (std::cin >> val) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            if (val >= minVal && val <= maxVal) {
                return val;
            }
            std::cout << "\033[1;31mInvalid choice!\033[0m Please enter a number between " << minVal << " and " << maxVal << ".\n";
        } else {
            if (std::cin.eof()) {
                std::cout << "\n[EOF reached. Exiting program.]\n";
                exit(0);
            }
            std::cout << "\033[1;31mInvalid format!\033[0m Please enter an integer number.\n";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
    }
}

// Get non-empty string input
std::string getStringInput(const std::string& prompt) {
    std::string s;
    while (true) {
        std::cout << prompt;
        if (!std::getline(std::cin, s)) {
            if (std::cin.eof()) {
                std::cout << "\n[EOF reached. Exiting program.]\n";
                exit(0);
            }
        }
        // Trim whitespace
        size_t start = s.find_first_not_of(" \t");
        size_t end = s.find_last_not_of(" \t");
        if (start != std::string::npos && end != std::string::npos) {
            return s.substr(start, end - start + 1);
        }
        std::cout << "\033[1;31mError:\033[0m Input cannot be empty! Please try again.\n";
    }
}

// Helper to select a location
int selectLocation(const std::string& label) {
    std::cout << "\nSelect " << label << " location:\n";
    for (size_t i = 0; i < LOCATIONS.size(); ++i) {
        std::cout << "  " << std::setw(2) << i + 1 << ". " << LOCATIONS[i] << "\n";
    }
    return getIntegerInput("Enter Choice (1-10): ", 1, 10) - 1;
}

// ============================================================================
// INFORMATION MENU (DAA THEORY & COMPLEXITY SCREEN)
// ============================================================================

void displayDAAExplanation() {
    std::cout << "\n=========================================================================\n";
    std::cout << "            DESIGN AND ANALYSIS OF ALGORITHMS (DAA) CORNER               \n";
    std::cout << "=========================================================================\n\n";
    
    std::cout << "\033[1;36m1. ALGORITHM DESCRIPTION: DIJKSTRA'S SSSP\033[0m\n";
    std::cout << "   - Uses a Min-Heap Priority Queue to locate the closest unvisited node\n";
    std::cout << "     optimizing traversal runtime.\n";
    std::cout << "   - Time Complexity: O((V + E) log V)\n";
    std::cout << "   - Space Complexity: O(V + E) to store distances, parents, and queue.\n\n";

    std::cout << "\033[1;36m2. HEURISTIC DESIGN: ROUTE SIMILARITY MATCHING\033[0m\n";
    std::cout << "   - Driver match evaluation uses a detour distance metric:\n";
    std::cout << "     Detour = D(Driver_Loc, Rider_Src) + D(Rider_Src, Rider_Dest) \n";
    std::cout << "              + D(Rider_Dest, Driver_Dest) - D(Driver_Loc, Driver_Dest)\n";
    std::cout << "   - A lower detour implies high path alignment (Route Similarity).\n";
    std::cout << "   - Detour limit set to <= 8.0 km. Non-overlapping rides are rejected.\n\n";

    std::cout << "\033[1;36m3. REAL-TIME UPDATE AND SYSTEM COMPLEXITY\033[0m\n";
    std::cout << "   - To query all active drivers: O(D * (V + E) log V)\n";
    std::cout << "   - Optimization implemented: SSSP run once from Rider Source and\n";
    std::cout << "     once from Rider Destination. All-pairs search reduced to just 2 Dijkstra runs!\n";
    std::cout << "     This optimizes matching lookup to O((V + E) log V + D).\n\n";

    std::cout << "\033[1;36m4. UNIVERSITY CONSTRAINT SANITATION\033[0m\n";
    std::cout << "   - Ensures safety and target application by verifying at least one endpoint\n";
    std::cout << "     is GEHU or GEU. Checked in O(1) before triggering path calculations.\n";
    std::cout << "=========================================================================\n";
    std::cout << "Press Enter to return to main menu...";
    std::cin.get();
}

// ============================================================================
// MAIN FUNCTION & MENU
// ============================================================================

int main() {
    RideMatchingSystem system;
    
    while (true) {
        std::cout << "\n\033[1;34m============================================================\033[0m\n";
        std::cout << "\033[1;34m   SMART UNIVERSITY RIDE SHARING SYSTEM (DAA MINI-PROJECT)  \033[0m\n";
        std::cout << "\033[1;34m============================================================\033[0m\n";
        std::cout << "  1. Register as a Ride Provider (Driver)\n";
        std::cout << "  2. Search & Book a Ride (Rider)\n";
        std::cout << "  3. View Active Drivers and Rides\n";
        std::cout << "  4. Show Dehradun Road Network Graph (Adjacency List)\n";
        std::cout << "  5. View Real-Time Rider Bookings (Logs)\n";
        std::cout << "  6. DAA Project Concept & Complexity Analysis\n";
        std::cout << "  7. Exit\n";
        std::cout << "\033[1;34m============================================================\033[0m\n";
        
        int choice = getIntegerInput("Select option (1-7): ", 1, 7);
        
        if (choice == 1) {
            std::cout << "\n--- DRIVER REGISTRATION MODULE ---\n";
            std::string name = getStringInput("Enter Driver Name: ");
            std::string phone = getStringInput("Enter Phone Number: ");
            int src = selectLocation("START (Current Location)");
            int dest = selectLocation("DESTINATION");
            int seats = getIntegerInput("Enter Available Seats (1-6): ", 1, 6);
            
            system.registerDriver(name, phone, src, dest, seats);
            
        } else if (choice == 2) {
            std::cout << "\n--- RIDER SEARCH MODULE ---\n";
            std::string name = getStringInput("Enter Rider Name: ");
            int src = selectLocation("PICKUP");
            int dest = selectLocation("DESTINATION");
            
            // Validate university constraint first (XOR check)
            if (!system.isValidUniversityRoute(src, dest)) {
                std::cout << "\n\033[1;31m[REJECTED] University Constraint Violated!\033[0m\n";
                std::cout << "For campus safety and resource allocation, EXACTLY ONE of your PICKUP\n";
                std::cout << "and DESTINATION locations must be GEHU or GEU (campuses-to-campus or public-to-public not allowed).\n";
                continue;
            }

            // Find matching rides
            std::vector<DriverMatch> matches = system.matchRider(src, dest);
            
            // Check routing connectivity
            PathResult directRes = DijkstraSolver::solve(system.getGraph(), src, dest);
            if (directRes.distance >= INF) {
                std::cout << "\n\033[1;31m[ERROR] No Route Available!\033[0m\n";
                std::cout << "There is no physical path connecting your pickup and destination.\n";
                continue;
            }

            std::cout << "\nYour Shortest Route Distance: " << std::fixed << std::setprecision(2) << directRes.distance << " km\n";
            std::cout << "Estimated Ride Fare:          Rs. " << std::fixed << std::setprecision(2) << (directRes.distance * 8.0) << " (@ Rs. 8/km)\n";
            std::cout << "Shortest Path Sequence:       ";
            RideMatchingSystem::printPath(directRes.path);
            
            if (matches.empty()) {
                std::cout << "\n\033[1;33m[NOTICE] No matching drivers headed in your direction are available.\033[0m\n";
                std::cout << "Please try again later or register a new route.\n";
                continue;
            }

            // Show matching driver choices
            std::cout << "\n=======================================================================================================\n";
            std::cout << "                                         MATCHING DRIVER RESULTS                                       \n";
            std::cout << "=======================================================================================================\n";
            std::cout << std::left << std::setw(5) << "#"
                      << std::setw(12) << "Driver"
                      << std::setw(16) << "Phone No"
                      << std::setw(18) << "Driver Start"
                      << std::setw(18) << "Driver Dest"
                      << std::setw(12) << "Detour Dist"
                      << std::setw(12) << "Pickup Dist"
                      << std::setw(10) << "Seats Left" << "\n";
            std::cout << "-------------------------------------------------------------------------------------------------------\n";
            for (size_t i = 0; i < matches.size(); ++i) {
                const auto& m = matches[i];
                std::cout << std::left << std::setw(5) << i + 1
                          << std::setw(12) << m.driverPtr->name
                          << std::setw(16) << m.driverPtr->phone
                          << std::setw(18) << RideMatchingSystem::truncateName(LOCATIONS[m.driverPtr->curLoc], 16)
                          << std::setw(18) << RideMatchingSystem::truncateName(LOCATIONS[m.driverPtr->destLoc], 16)
                          << std::fixed << std::setprecision(2) << std::setw(12) << m.detour
                          << std::setw(12) << m.pickupDist
                          << std::setw(10) << m.driverPtr->availableSeats << "\n";
            }
            std::cout << "=======================================================================================================\n";
            
            int bookChoice = getIntegerInput("Select a driver number to book (or 0 to cancel): ", 0, matches.size());
            if (bookChoice > 0) {
                int driverIdx = matches[bookChoice - 1].index;
                system.bookRide(driverIdx, name, src, dest);
            } else {
                std::cout << "Booking cancelled.\n";
            }
            
        } else if (choice == 3) {
            system.displayDrivers();
        } else if (choice == 4) {
            system.displayGraph();
        } else if (choice == 5) {
            system.displayBookings();
        } else if (choice == 6) {
            displayDAAExplanation();
        } else if (choice == 7) {
            std::cout << "\nThank you for using the Smart University Ride Sharing System!\n";
            std::cout << "Developer: University DAA Student\n";
            break;
        }
    }
    
    return 0;
}
