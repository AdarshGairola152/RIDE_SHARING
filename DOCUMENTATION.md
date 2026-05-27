# Smart University Ride Sharing System using DAA
## Project Documentation & Theoretical Analysis

This documentation provides a comprehensive explanation of the algorithmic and structural design decisions behind the **Smart University Ride Sharing System**. It serves as an explanatory reference for the project architecture, time/space complexity analysis, and viva preparation.

---

## 1. Dehradun Road Network Map (Graph Visualization)

The campus ride-sharing system models the expanded road network of Dehradun using a weighted, undirected graph with 18 locations (vertices) and 33 road segments (edges). Below is the visualization of the locations and distances:

```mermaid
graph TD
    GEHU["GEHU (Graphic Era Hill University)"] ---|0.5 km| GEU["GEU (Graphic Era University)"]
    GEHU ---|3.5 km| ISBT["ISBT"]
    GEU ---|3.0 km| ISBT
    ISBT ---|5.0 km| Ballupur["Ballupur"]
    ISBT ---|5.5 km| RS["Railway Station"]
    RS ---|1.5 km| GG["Ghanta Ghar"]
    RS ---|3.5 km| Ballupur
    GG ---|2.0 km| RR["Rajpur Road"]
    Ballupur ---|3.5 km| GG
    Ballupur ---|2.5 km| FRI["FRI"]
    FRI ---|4.5 km| PN["Prem Nagar"]
    Ballupur ---|6.0 km| PN
    PN ---|11.0 km| UPES["UPES"]
    RR ---|16.0 km| UPES

    %% New Locations & Edges (Expanded Dehradun Network)
    GEHU ---|1.0 km| SN["Subhash Nagar"]
    GEU ---|0.8 km| SN
    SN ---|2.2 km| ISBT
    ISBT ---|2.5 km| PTN["Patel Nagar"]
    PTN ---|3.0 km| RS
    PTN ---|3.5 km| Ballupur
    GG ---|1.8 km| KP["Karanpur"]
    KP ---|2.2 km| RR
    GG ---|2.5 km| DB["Dilaram Bazar"]
    DB ---|1.5 km| RR
    DB ---|1.2 km| KP
    RR ---|3.0 km| JK["Jakhan"]
    JK ---|1.0 km| PM["Pacific Mall"]
    PM ---|15.0 km| UPES
    DB ---|3.5 km| SC["Sahastradhara Crossing"]
    RR ---|2.8 km| SC
    ISBT ---|7.0 km| RP["Rispana Pul"]
    RP ---|4.0 km| RS
    RP ---|5.5 km| SC

    style GEHU fill:#e1f5fe,stroke:#01579b,stroke-width:2px;
    style GEU fill:#e1f5fe,stroke:#01579b,stroke-width:2px;
    style UPES fill:#fff3e0,stroke:#e65100,stroke-width:1px;
```

---

## 2. Core DAA Concept Explanations

### 2.1 Why a Graph is Used
A road network is naturally modeled as a **Graph** $G = (V, E)$, where:
- **Vertices ($V$)**: Represent physical landmarks, intersections, or destinations (e.g., GEHU, ISBT, UPES).
- **Edges ($E$)**: Represent the road connections between these landmarks.
- **Weights ($W$)**: Represent physical distance in kilometers or travel time.

Using a graph enables us to solve spatial routing queries mathematically, pathfind via graph traversal, and model complex interconnected road topologies that sequential or simple hierarchical structures (like lists or trees) cannot express.

### 2.2 Why the Adjacency List is Preferred
Graphs are typically stored as either an **Adjacency Matrix** or an **Adjacency List**. We chose the Adjacency List because:
1. **Space Efficiency**: In a road network, the number of road connections per location is generally low (the graph is *sparse*). The space complexity of an Adjacency List is $O(|V| + |E|)$, whereas an Adjacency Matrix is $O(|V|^2)$. For our $18$-node network, matrix size is minor, but for real-world scaling (thousands of intersections), a matrix would waste $O(|V|^2)$ space on non-existent connections.
2. **Iteration Speed**: Finding the neighbors of a node takes $O(\text{degree}(v))$ time in an Adjacency List, rather than $O(|V|)$ in a matrix, speeding up Dijkstra's vertex expansion.

### 2.3 Why Dijkstra’s Algorithm is Used
Dijkstra's Algorithm is the standard and most efficient algorithm for solving the **Single-Source Shortest Path (SSSP)** problem on graphs with non-negative edge weights.
- In our system, edge weights represent positive physical distances (in kilometers), meaning there are no negative cycles.
- Dijkstra's algorithm allows us to accurately determine:
  1. The absolute shortest distance from a rider's source to their destination.
  2. The shortest distance from a driver's location to the rider's pickup point.
  3. The exact chain of physical locations (the path) the vehicle must traverse.

### 2.4 Why a Priority Queue (Min-Heap) Improves Efficiency
The classical implementation of Dijkstra's algorithm searches the entire vertex set to find the node with the minimum distance at each step, yielding a time complexity of $O(|V|^2)$.
By using a **Min-Heap (Priority Queue)**:
- We can extract the vertex with the minimum distance in $O(\log |V|)$ time.
- Updating node distances (relaxation) takes $O(\log |V|)$ time.
- This reduces the overall time complexity to $O((|V| + |E|) \log |V|)$, which scales exceptionally well for large, sparse road networks.

---

## 3. System Heuristics & Matching Logic

### 3.1 Driver Matching & Route Similarity Heuristic
Simple ride-matching systems only check if a driver is close to the rider's source. However, this is highly inefficient if the driver is headed in the opposite direction.
Our system employs a **Detour-based Route Similarity Heuristic**:

1. **Rider Route Calculation**: Compute shortest path and distance $D(S_R, D_R)$ for the rider.
2. **Shared Ride Path**: If the driver (located at $L_{Driver}$ heading to $Dest_{Driver}$) picks up the rider:
   - The driver must travel: $L_{Driver} \rightarrow S_R$ (Pickup)
   - Then drive the rider: $S_R \rightarrow D_R$ (Ride)
   - Then travel to their own destination: $D_R \rightarrow Dest_{Driver}$ (Dropoff)
   - Total Shared Distance: $Dist_{Shared} = D(L_{Driver}, S_R) + D(S_R, D_R) + D(D_R, Dest_{Driver})$.
3. **Original Direct Distance**: The driver's original direct path length is $Dist_{Direct} = D(L_{Driver}, Dest_{Driver})$.
4. **Detour Calculation**:
   $$\text{Detour} = Dist_{Shared} - Dist_{Direct}$$
5. **Matching Criteria**:
   - The driver must have available seats ($\ge 1$).
   - The detour must be within a maximum threshold (e.g., $8.0$ km). This ensures the driver is not forced to make unreasonable deviations.
   - We rank drivers by sorting them in ascending order of **Detour** (representing highest route similarity) and then by **Pickup Distance** (representing closest initial driver location).

```
               [S_R] ------------> [D_R]
              /                      \
   [L_Driver]                         [Dest_Driver]
```

### 3.2 Real-Time Ride Update Concept
- **Dynamic Registrations**: Drivers can join the system at any time. When a driver registers, they are stored in an active `std::vector<Driver>` in memory.
- **Seat Management**: When a rider books a ride, the system decrements the driver's available seats. If the available seats reach `0`, the driver is automatically deactivated from future matchings.
- **Dynamic Search**: When a rider requests a match, Dijkstra's algorithm runs dynamically against the active driver pool to calculate real-time detours.

---

## 4. Complexity Analysis

| Operation / Algorithm | Time Complexity | Space Complexity | Explanation |
| :--- | :--- | :--- | :--- |
| **Dijkstra's Algorithm** | $O((V + E) \log V)$ | $O(V + E)$ | Min-heap tracks vertex distances; relaxation executes for each adjacent edge. |
| **Driver Registration** | $O(1)$ | $O(1)$ (per driver) | Inserts driver details into a dynamic array / vector. |
| **Driver Search & Match** | $O(D \cdot (V + E) \log V)$ | $O(V)$ | Runs Dijkstra for each active driver $D$ to compute pickup, ride, and dropoff distances. |
| **Seat Booking / Update** | $O(1)$ | $O(1)$ | Direct vector index modification and decrement. |

- **$V$**: Number of vertices (locations = 18)
- **$E$**: Number of edges (road segments = 33)
- **$D$**: Number of registered active drivers

---

## 5. Architectural Safeguards

### 5.1 University Constraint (XOR Campus Sanitation)
To maintain campus security, target application efficiency, and filter out short campus-to-campus rides or purely public commutes, the system enforces a strict **XOR** validation rule:
$$\text{Valid Ride} \iff (Source \in \{GEHU, GEU\}) \oplus (Destination \in \{GEHU, GEU\})$$
- A ride must start at GEHU/GEU and end at a public landmark, OR start at a public landmark and end at GEHU/GEU.
- Travel between two university campuses (e.g. GEHU $\leftrightarrow$ GEU) or between two public points (e.g. ISBT $\leftrightarrow$ Ghanta Ghar) is rejected, preventing public misuse and minimizing inter-campus shuttle load.
- Both rider requests and driver routes are subject to this check before insertion/calculation.

### 5.2 Ride Fare Matrix
To establish fair cost-sharing amongst students, a transparent fare calculation is dynamically executed based on path finding distances:
$$\text{Estimated Fare} = \text{Route Distance (in km)} \times \text{Rs. 8.00 / km}$$
- Replaces subjective bargaining with algorithmic transparency.
- Fares are displayed in real-time on matches lookup lists and printed on confirmed bookings receipts.

---

## 6. Viva Prep Questions & Answers

1. **Q: Why does a detour threshold matter in ride sharing?**
   - *A:* Without a detour threshold, a driver going from ISBT to GEHU could match with a rider going from Ballupur to UPES, which forces the driver to go way out of their way. The detour constraint protects driver convenience.
2. **Q: What happens if there is no path between two locations?**
   - *A:* Dijkstra will return infinity ($\infty$) distance. The matching algorithm detects this and filters out invalid paths, showing a friendly "No Route Available" warning.
3. **Q: Can Dijkstra handle negative weights?**
   - *A:* No, Dijkstra assumes non-negative edge weights. If a negative weight exists, Dijkstra's greedy choice might fail since a longer path with a negative edge could end up cheaper. For negative weights, Bellman-Ford is used. Since physical road distances are always positive, Dijkstra is optimal here.
4. **Q: What are the benefits of the XOR university constraint?**
   - *A:* It sanitizes system loads by restricting operations only to true university commutes. It prevents public ride-hailing abuse (where neither source nor dest is university) and campus-to-campus shuttle clogging (where both are university nodes).
5. **Q: How does the system generate driver contact information?**
   - *A:* Drivers provide their phone numbers during registration. This number is displayed to booked riders, establishing direct peer-to-peer communication for final coordination.
