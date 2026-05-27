// ============================================================================
// LOCATIONS & GRAPH TOPOLOGY
// ============================================================================

export const LOCATIONS = [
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
];

export const INF = 1e9;

// ============================================================================
// DATA STRUCTURE: MIN-HEAP PRIORITY QUEUE FOR DAA DIJKSTRA
// ============================================================================

export class MinHeap {
    constructor() {
        this.heap = [];
    }

    push(val, priority) {
        this.heap.push({ val, priority });
        this.bubbleUp(this.heap.length - 1);
    }

    pop() {
        if (this.heap.length === 0) return null;
        const min = this.heap[0];
        const end = this.heap.pop();
        if (this.heap.length > 0) {
            this.heap[0] = end;
            this.sinkDown(0);
        }
        return min;
    }

    bubbleUp(idx) {
        while (idx > 0) {
            let parentIdx = Math.floor((idx - 1) / 2);
            if (this.heap[idx].priority >= this.heap[parentIdx].priority) break;
            [this.heap[idx], this.heap[parentIdx]] = [this.heap[parentIdx], this.heap[idx]];
            idx = parentIdx;
        }
    }

    sinkDown(idx) {
        let leftIdx = 2 * idx + 1;
        let rightIdx = 2 * idx + 2;
        let smallest = idx;
        let length = this.heap.length;

        if (leftIdx < length && this.heap[leftIdx].priority < this.heap[smallest].priority) {
            smallest = leftIdx;
        }
        if (rightIdx < length && this.heap[rightIdx].priority < this.heap[smallest].priority) {
            smallest = rightIdx;
        }
        if (smallest !== idx) {
            [this.heap[idx], this.heap[smallest]] = [this.heap[smallest], this.heap[idx]];
            this.sinkDown(smallest);
        }
    }

    isEmpty() {
        return this.heap.length === 0;
    }
}

// ============================================================================
// GRAPH CLASS & PATHFINDER
// ============================================================================

export class DehradunGraph {
    constructor() {
        this.adj = Array.from({ length: LOCATIONS.length }, () => []);
        this.initializeRoads();
    }

    addRoad(u, v, weight) {
        this.adj[u].push({ to: v, weight });
        this.adj[v].push({ to: u, weight });
    }

    initializeRoads() {
        // Distances in km (same as C++ project)
        this.addRoad(0, 1, 0.5);   // GEHU <-> GEU
        this.addRoad(0, 2, 3.5);   // GEHU <-> ISBT
        this.addRoad(1, 2, 3.0);   // GEU <-> ISBT
        this.addRoad(2, 8, 5.0);   // ISBT <-> Ballupur
        this.addRoad(2, 9, 5.5);   // ISBT <-> Railway Station
        this.addRoad(9, 3, 1.5);   // Railway Station <-> Ghanta Ghar
        this.addRoad(3, 4, 2.0);   // Ghanta Ghar <-> Rajpur Road
        this.addRoad(8, 3, 3.5);   // Ballupur <-> Ghanta Ghar
        this.addRoad(8, 7, 2.5);   // Ballupur <-> FRI
        this.addRoad(7, 5, 4.5);   // FRI <-> Prem Nagar
        this.addRoad(8, 5, 6.0);   // Ballupur <-> Prem Nagar
        this.addRoad(5, 6, 11.0);  // Prem Nagar <-> UPES
        this.addRoad(9, 8, 3.5);   // Railway Station <-> Ballupur
        this.addRoad(4, 6, 16.0);  // Rajpur Road <-> UPES

        // Expanded Locations Network
        this.addRoad(0, 13, 1.0);  // GEHU <-> Subhash Nagar
        this.addRoad(1, 13, 0.8);  // GEU <-> Subhash Nagar
        this.addRoad(13, 2, 2.2);  // Subhash Nagar <-> ISBT
        this.addRoad(2, 11, 2.5);  // ISBT <-> Patel Nagar
        this.addRoad(11, 9, 3.0);  // Patel Nagar <-> Railway Station
        this.addRoad(11, 8, 3.5);  // Patel Nagar <-> Ballupur
        this.addRoad(3, 12, 1.8);  // Ghanta Ghar <-> Karanpur
        this.addRoad(12, 4, 2.2);  // Karanpur <-> Rajpur Road
        this.addRoad(3, 17, 2.5);  // Ghanta Ghar <-> Dilaram Bazar
        this.addRoad(17, 4, 1.5);  // Dilaram Bazar <-> Rajpur Road
        this.addRoad(17, 12, 1.2); // Dilaram Bazar <-> Karanpur
        this.addRoad(4, 10, 3.0);  // Rajpur Road <-> Jakhan
        this.addRoad(10, 16, 1.0); // Jakhan <-> Pacific Mall
        this.addRoad(16, 6, 15.0); // Pacific Mall <-> UPES
        this.addRoad(17, 14, 3.5); // Dilaram Bazar <-> Sahastradhara Crossing
        this.addRoad(4, 14, 2.8);  // Rajpur Road <-> Sahastradhara Crossing
        this.addRoad(2, 15, 7.0);  // ISBT <-> Rispana Pul
        this.addRoad(15, 9, 4.0);  // Rispana Pul <-> Railway Station
        this.addRoad(15, 14, 5.5); // Rispana Pul <-> Sahastradhara Crossing
    }

    // Dijkstra's Single-Source Shortest Path
    dijkstra(src, dest = null) {
        const n = LOCATIONS.length;
        const dist = Array(n).fill(INF);
        const parent = Array(n).fill(-1);
        const pq = new MinHeap();

        dist[src] = 0;
        pq.push(src, 0);

        while (!pq.isEmpty()) {
            const { val: u, priority: d } = pq.pop();

            if (d > dist[u]) continue;
            if (dest !== null && u === dest) break;

            for (const edge of this.adj[u]) {
                const v = edge.to;
                const w = edge.weight;
                if (dist[u] + w < dist[v]) {
                    dist[v] = dist[u] + w;
                    parent[v] = u;
                    pq.push(v, dist[v]);
                }
            }
        }

        // Reconstruct path to dest if dest is provided
        if (dest !== null) {
            const path = [];
            if (dist[dest] < INF) {
                let curr = dest;
                while (curr !== -1) {
                    path.push(curr);
                    curr = parent[curr];
                }
                path.reverse();
            }
            return { distance: dist[dest], path };
        }

        // Return full distance array for SSSP optimization
        return dist;
    }

    // Helper for university constraint (XOR check)
    static isValidUniversityRoute(src, dest) {
        const isSrcUni = (src === 0 || src === 1);
        const isDestUni = (dest === 0 || dest === 1);
        return isSrcUni !== isDestUni;
    }
}
