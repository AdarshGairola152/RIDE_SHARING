import { LOCATIONS, INF, DehradunGraph } from './graph.js';
import { INITIAL_DRIVERS } from './data.js';

// ============================================================================
// SYSTEM STATE
// ============================================================================
class AppState {
    constructor() {
        this.graph = new DehradunGraph();
        this.drivers = [];
        this.bookings = [];
        this.nextDriverId = 105;
        this.initializeState();
    }

    initializeState() {
        // Cache direct distances for initial mock drivers to optimize matching
        this.drivers = INITIAL_DRIVERS.map(d => {
            const res = this.graph.dijkstra(d.curLoc, d.destLoc);
            return {
                ...d,
                directDistance: res.distance,
                directPath: res.path
            };
        });
    }

    addDriver(name, phone, src, dest, seats) {
        const res = this.graph.dijkstra(src, dest);
        const newDriver = {
            id: this.nextDriverId++,
            name,
            phone,
            curLoc: src,
            destLoc: dest,
            totalSeats: seats,
            availableSeats: seats,
            directDistance: res.distance,
            directPath: res.path,
            active: true
        };
        this.drivers.push(newDriver);
        return newDriver;
    }

    bookDriver(driverId, riderName, src, dest) {
        const driver = this.drivers.find(d => d.id === driverId);
        if (!driver || driver.availableSeats <= 0) return null;

        driver.availableSeats--;
        if (driver.availableSeats === 0) {
            driver.active = false;
        }

        const res = this.graph.dijkstra(src, dest);
        const newBooking = {
            riderName,
            driverName: driver.name,
            driverPhone: driver.phone,
            srcLoc: src,
            destLoc: dest,
            distance: res.distance,
            fare: res.distance * 8, // Rs. 8 per km
            path: res.path
        };
        this.bookings.push(newBooking);
        return newBooking;
    }
}

const state = new AppState();

// ============================================================================
// SVG GEOGRAPHIC COORDINATES FOR DEHRADUN ROAD NETWORK
// ============================================================================
const COORDS = {
    0: { x: 150, y: 470 }, // GEHU
    1: { x: 250, y: 470 }, // GEU
    2: { x: 210, y: 340 }, // ISBT
    3: { x: 520, y: 220 }, // Ghanta Ghar
    4: { x: 670, y: 220 }, // Rajpur Road
    5: { x: 120, y: 150 }, // Prem Nagar
    6: { x: 300, y: 50 },  // UPES
    7: { x: 240, y: 220 }, // FRI
    8: { x: 380, y: 220 }, // Ballupur
    9: { x: 480, y: 350 }, // Railway Station
    10: { x: 730, y: 160 }, // Jakhan
    11: { x: 380, y: 320 }, // Patel Nagar
    12: { x: 580, y: 160 }, // Karanpur
    13: { x: 200, y: 430 }, // Subhash Nagar
    14: { x: 740, y: 280 }, // Sahastradhara Crossing
    15: { x: 650, y: 380 }, // Rispana Pul
    16: { x: 780, y: 100 }, // Pacific Mall
    17: { x: 600, y: 220 }  // Dilaram Bazar
};

// ============================================================================
// UI RENDERING CONTROLLER
// ============================================================================

// Display Alerts
function showAlert(message, type = 'danger') {
    const container = document.getElementById('alert-container');
    container.innerHTML = `
        <div class="alert alert-${type}">
            <svg style="width:20px;height:20px;fill:currentColor" viewBox="0 0 20 20">
                <path fill-rule="evenodd" d="M18 10a8 8 0 11-16 0 8 8 0 0116 0zm-7-4a1 1 0 11-2 0 1 1 0 012 0zM9 9a1 1 0 000 2v3a1 1 0 001 1h1a1 1 0 100-2v-3a1 1 0 00-1-1H9z" clip-rule="evenodd"/>
            </svg>
            <span>${message}</span>
        </div>
    `;
    // Auto-dismiss after 6 seconds
    setTimeout(() => {
        container.innerHTML = '';
    }, 6000);
}

// Render SVG Map Network
function renderMap(activePath = [], driverPath = []) {
    const edgesGroup = document.getElementById('svg-edges');
    const weightsGroup = document.getElementById('svg-weights');
    const pulsesGroup = document.getElementById('svg-pulses');
    const nodesGroup = document.getElementById('svg-nodes');
    const labelsGroup = document.getElementById('svg-labels');

    edgesGroup.innerHTML = '';
    weightsGroup.innerHTML = '';
    pulsesGroup.innerHTML = '';
    nodesGroup.innerHTML = '';
    labelsGroup.innerHTML = '';

    // 1. Draw bidirectional roads (edges)
    const drawnEdges = new Set();
    for (let u = 0; u < state.graph.adj.length; ++u) {
        for (const edge of state.graph.adj[u]) {
            const v = edge.to;
            const edgeKey = [u, v].sort().join('-');
            if (drawnEdges.has(edgeKey)) continue;
            drawnEdges.add(edgeKey);

            const p1 = COORDS[u];
            const p2 = COORDS[v];

            // Check if this edge lies on the highlighted path
            let edgeClass = 'svg-edge';
            if (activePath.length > 0) {
                for (let i = 0; i < activePath.length - 1; ++i) {
                    if ((activePath[i] === u && activePath[i+1] === v) || (activePath[i] === v && activePath[i+1] === u)) {
                        edgeClass += ' svg-edge-active';
                        break;
                    }
                }
            } else if (driverPath.length > 0) {
                for (let i = 0; i < driverPath.length - 1; ++i) {
                    if ((driverPath[i] === u && driverPath[i+1] === v) || (driverPath[i] === v && driverPath[i+1] === u)) {
                        edgeClass += ' svg-edge-driver';
                        break;
                    }
                }
            }

            // Draw line
            const line = document.createElementNS('http://www.w3.org/2000/svg', 'line');
            line.setAttribute('x1', p1.x);
            line.setAttribute('y1', p1.y);
            line.setAttribute('x2', p2.x);
            line.setAttribute('y2', p2.y);
            line.setAttribute('class', edgeClass);
            edgesGroup.appendChild(line);

            // Draw road distance weight label (midpoint)
            const mx = (p1.x + p2.x) / 2;
            const my = (p1.y + p2.y) / 2 - 6;
            const text = document.createElementNS('http://www.w3.org/2000/svg', 'text');
            text.setAttribute('x', mx);
            text.setAttribute('y', my);
            text.setAttribute('class', 'svg-weight-text');
            text.setAttribute('text-anchor', 'middle');
            text.textContent = `${edge.weight} km`;
            weightsGroup.appendChild(text);
        }
    }

    // 2. Draw locations (nodes)
    for (let u = 0; u < LOCATIONS.length; ++u) {
        const p = COORDS[u];
        const isUni = (u === 0 || u === 1);
        const isActive = activePath.includes(u);
        const isDriverLoc = driverPath.includes(u);

        let nodeClass = 'svg-node';
        if (isUni) nodeClass += ' svg-node-uni';
        if (isActive) nodeClass += ' svg-node-active';
        else if (isDriverLoc) nodeClass += ' svg-node-driver';

        // Pulse effect for pathfinding nodes
        if (isActive) {
            const pulse = document.createElementNS('http://www.w3.org/2000/svg', 'circle');
            pulse.setAttribute('cx', p.x);
            pulse.setAttribute('cy', p.y);
            pulse.setAttribute('r', 9);
            pulse.setAttribute('class', 'node-pulse');
            pulse.setAttribute('fill', 'none');
            pulse.setAttribute('stroke', 'var(--accent-cyan)');
            pulsesGroup.appendChild(pulse);
        }

        // Draw node circle
        const circle = document.createElementNS('http://www.w3.org/2000/svg', 'circle');
        circle.setAttribute('cx', p.x);
        circle.setAttribute('cy', p.y);
        circle.setAttribute('r', 8);
        circle.setAttribute('class', nodeClass);
        circle.setAttribute('data-id', u);
        
        // Interactive node clicks to fill forms
        circle.addEventListener('click', () => handleNodeClick(u));
        nodesGroup.appendChild(circle);

        // Draw node label
        const label = document.createElementNS('http://www.w3.org/2000/svg', 'text');
        label.setAttribute('x', p.x);
        label.setAttribute('y', p.y + 22);
        label.setAttribute('class', `svg-text ${isUni ? 'svg-text-uni' : ''}`);
        label.setAttribute('text-anchor', 'middle');
        
        // Truncate name for clean rendering
        let displayName = LOCATIONS[u].split(' (')[0];
        label.textContent = displayName;
        labelsGroup.appendChild(label);
    }
}

// Click on map node to select locations in form helper
function handleNodeClick(nodeId) {
    const activeTab = document.querySelector('.nav-item.active').dataset.tab;
    if (activeTab === 'driver-tab') {
        const srcVal = document.getElementById('driver-src').value;
        if (!srcVal) {
            document.getElementById('driver-src').value = nodeId;
        } else {
            document.getElementById('driver-dest').value = nodeId;
        }
    } else if (activeTab === 'rider-tab') {
        const srcVal = document.getElementById('rider-src').value;
        if (!srcVal) {
            document.getElementById('rider-src').value = nodeId;
        } else {
            document.getElementById('rider-dest').value = nodeId;
        }
    }
}

// Render Stats Counters & Active Lists
function updateDashboardUI() {
    const activeCount = state.drivers.filter(d => d.active && d.availableSeats > 0).length;
    document.getElementById('stat-active-drivers').textContent = activeCount;
    document.getElementById('stat-bookings').textContent = state.bookings.length;

    // Quick Drivers list on map side-panel
    const quickList = document.getElementById('quick-drivers-list');
    quickList.innerHTML = '';

    state.drivers.forEach(d => {
        if (!d.active || d.availableSeats <= 0) return;
        const item = document.createElement('div');
        item.style.cssText = 'background-color: var(--bg-secondary); border: 1px solid var(--border-glass); padding: 0.75rem 1rem; border-radius: 8px; display: flex; justify-content: space-between; align-items: center; cursor: pointer; transition: var(--transition-smooth);';
        
        item.innerHTML = `
            <div>
                <strong style="font-size:0.9rem">${d.name}</strong>
                <p style="font-size:0.75rem; color:var(--text-muted); margin-top:0.15rem">
                    Phone: ${d.phone}
                </p>
                <p style="font-size:0.75rem; color:var(--text-muted); margin-top:0.15rem">
                    ${LOCATIONS[d.curLoc].split(' (')[0]} &rarr; ${LOCATIONS[d.destLoc].split(' (')[0]}
                </p>
            </div>
            <div style="text-align:right">
                <span class="seats-badge" style="padding: 0.15rem 0.4rem; font-size:0.7rem">${d.availableSeats} seats</span>
                <p style="font-size:0.7rem; color:var(--text-muted); margin-top:0.25rem">${d.directDistance.toFixed(1)} km</p>
            </div>
        `;
        // Highlighting driver route on hover
        item.addEventListener('mouseenter', () => renderMap([], d.directPath));
        item.addEventListener('mouseleave', () => renderMap([], []));
        quickList.appendChild(item);
    });

    if (quickList.innerHTML === '') {
        quickList.innerHTML = `<p style="color:var(--text-muted); font-size:0.85rem; text-align:center; padding: 1.5rem 0;">No active drivers.</p>`;
    }
}

// Populate Route Endpoint Selection Dropdowns
function populateDropdowns() {
    const dropdowns = [
        document.getElementById('driver-src'),
        document.getElementById('driver-dest'),
        document.getElementById('rider-src'),
        document.getElementById('rider-dest')
    ];

    dropdowns.forEach(dd => {
        dd.innerHTML = '<option value="" disabled selected>-- Select Location --</option>';
        LOCATIONS.forEach((loc, idx) => {
            const opt = document.createElement('option');
            opt.value = idx;
            opt.textContent = `${idx + 1}. ${loc}`;
            dd.appendChild(opt);
        });
    });
}

// Render Bookings logs ledger table
function renderBookingsLedger() {
    const tbody = document.getElementById('bookings-tbody');
    tbody.innerHTML = '';

    if (state.bookings.length === 0) {
        tbody.innerHTML = `
            <tr>
                <td colspan="5" class="empty-table-msg">
                    No ride bookings recorded in the system yet.
                </td>
            </tr>
        `;
        return;
    }

    state.bookings.forEach(b => {
        const tr = document.createElement('tr');
        tr.innerHTML = `
            <td><strong>${b.riderName}</strong></td>
            <td>${b.driverName}</td>
            <td><span style="font-family:'JetBrains Mono', monospace; font-size:0.85rem">${b.driverPhone}</span></td>
            <td>${LOCATIONS[b.srcLoc].split(' (')[0]}</td>
            <td>${LOCATIONS[b.destLoc].split(' (')[0]}</td>
            <td><span style="font-family:'JetBrains Mono', monospace">${b.distance.toFixed(2)} km</span></td>
            <td><strong style="color:var(--accent-green); font-family:'JetBrains Mono', monospace">₹${b.fare.toFixed(2)}</strong></td>
        `;
        tr.addEventListener('mouseenter', () => renderMap(b.path));
        tr.addEventListener('mouseleave', () => renderMap([]));
        tbody.appendChild(tr);
    });
}

// ============================================================================
// FORMS SUBMISSION HANDLERS
// ============================================================================

// Register Driver Form
document.getElementById('driver-form').addEventListener('submit', (e) => {
    e.preventDefault();
    const name = document.getElementById('driver-name').value.trim();
    const phone = document.getElementById('driver-phone').value.trim();
    const src = parseInt(document.getElementById('driver-src').value);
    const dest = parseInt(document.getElementById('driver-dest').value);
    const seats = parseInt(document.getElementById('driver-seats').value);

    // 1. University Validation (XOR check)
    if (!DehradunGraph.isValidUniversityRoute(src, dest)) {
        showAlert('University Constraint Violated! EXACTLY ONE of your current location and destination must be GEHU or GEU (inter-campus or public-to-public travel not allowed).', 'danger');
        return;
    }

    // 2. Routing Connectivity check
    const pathRes = state.graph.dijkstra(src, dest);
    if (pathRes.distance >= INF) {
        showAlert('No road connectivity available between selected locations!', 'danger');
        return;
    }

    // 3. Save Driver
    const newDriver = state.addDriver(name, phone, src, dest, seats);
    showAlert(`Driver "${name}" registered successfully! ID: ${newDriver.id}. Route: ${pathRes.distance.toFixed(1)} km`, 'success');
    
    // UI resets
    document.getElementById('driver-form').reset();
    updateDashboardUI();
    renderMap([], newDriver.directPath);
});

// Rider Search Form
document.getElementById('rider-form').addEventListener('submit', (e) => {
    e.preventDefault();
    const name = document.getElementById('rider-name').value.trim();
    const src = parseInt(document.getElementById('rider-src').value);
    const dest = parseInt(document.getElementById('rider-dest').value);

    // 1. University Validation (XOR check)
    if (!DehradunGraph.isValidUniversityRoute(src, dest)) {
        showAlert('University Constraint Violated! EXACTLY ONE of your pickup and destination locations must be GEHU or GEU (campus-to-campus or public-to-public travel not allowed).', 'danger');
        return;
    }

    // 2. Shortest route Dijkstra search
    const riderRoute = state.graph.dijkstra(src, dest);
    if (riderRoute.distance >= INF) {
        showAlert('No route available connecting selected locations!', 'danger');
        return;
    }

    // Show path analysis UI box
    const analysisBox = document.getElementById('route-analysis-box');
    analysisBox.style.display = 'block';
    const fareVal = riderRoute.distance * 8.0;
    document.getElementById('route-distance').textContent = `${riderRoute.distance.toFixed(2)} km (Fare: ₹${fareVal.toFixed(2)})`;
    document.getElementById('route-path-text').textContent = riderRoute.path.map(idx => LOCATIONS[idx].split(' (')[0]).join(' → ');

    // Highlight rider path on map
    renderMap(riderRoute.path);

    // 3. Heuristic Driver Matching Calculations (Optimized to 2 Dijkstra SSSP runs)
    const distFromSrc = state.graph.dijkstra(src); // SSSP from rider source
    const distFromDest = state.graph.dijkstra(dest); // SSSP from rider dest

    const matchesContainer = document.getElementById('matches-container');
    matchesContainer.innerHTML = '';

    const matches = [];
    state.drivers.forEach(d => {
        if (!d.active || d.availableSeats <= 0) return;

        const pickupDist = distFromSrc[d.curLoc];
        const rideDist = riderRoute.distance;
        const dropoffDist = distFromDest[d.destLoc];

        if (pickupDist >= INF || dropoffDist >= INF) return;

        const sharedDist = pickupDist + rideDist + dropoffDist;
        const detour = sharedDist - d.directDistance;

        const DETOUR_THRESHOLD = 8.0;
        if (detour <= DETOUR_THRESHOLD) {
            matches.push({
                driver: d,
                detour,
                pickupDist
            });
        }
    });

    // Sort matches: lowest detour first, closest pickup second
    matches.sort((a, b) => {
        if (Math.abs(a.detour - b.detour) > 1e-4) {
            return a.detour - b.detour;
        }
        return a.pickupDist - b.pickupDist;
    });

    // 4. Render matches
    if (matches.length === 0) {
        matchesContainer.innerHTML = `
            <div style="text-align:center; padding: 2rem; color:var(--text-muted); font-size:0.95rem;">
                No matching drivers headed in your direction are active right now.
            </div>
        `;
        return;
    }

    matches.forEach(m => {
        const d = m.driver;
        const card = document.createElement('div');
        card.setAttribute('class', 'match-card');
        card.innerHTML = `
            <div class="match-info">
                <h4>${d.name}</h4>
                <p style="font-family:'JetBrains Mono', monospace; font-size:0.75rem; color:var(--accent-orange);">${d.phone}</p>
                <p>Start: ${LOCATIONS[d.curLoc].split(' (')[0]}</p>
                <p>Dest: ${LOCATIONS[d.destLoc].split(' (')[0]}</p>
            </div>
            <div class="match-stat">
                <span class="match-stat-label">Detour</span>
                <span class="match-stat-val ${m.detour <= 1.0 ? 'detour-ideal' : ''}">${m.detour.toFixed(2)} km</span>
            </div>
            <div class="match-stat">
                <span class="match-stat-label">Pickup Dist</span>
                <span class="match-stat-val">${m.pickupDist.toFixed(2)} km</span>
            </div>
            <div class="match-stat">
                <span class="match-stat-label">Fare</span>
                <span class="match-stat-val" style="color:var(--accent-green)">₹${(riderRoute.distance * 8.0).toFixed(2)}</span>
            </div>
            <button class="btn-book" data-driver-id="${d.id}">Book Ride</button>
        `;

        // Handle ride booking
        card.querySelector('.btn-book').addEventListener('click', () => {
            const confirmedBooking = state.bookDriver(d.id, name, src, dest);
            if (confirmedBooking) {
                showAlert(`Booking confirmed! Rider: ${name} matched with Driver: ${d.name} (${d.phone}). Fare: ₹${(riderRoute.distance * 8.0).toFixed(2)}`, 'success');
                
                // UI resets
                document.getElementById('rider-form').reset();
                analysisBox.style.display = 'none';
                matchesContainer.innerHTML = '<p style="color:var(--text-muted); text-align:center; padding:2rem 0;">Select pickup/drop endpoints to view matching drivers.</p>';
                
                updateDashboardUI();
                renderBookingsLedger();
                renderMap(confirmedBooking.path);
            }
        });

        // Hover highlighting of shared path on map
        card.addEventListener('mouseenter', () => {
            // Draw driver's complete shared route
            // driver_loc -> rider_src -> rider_dest -> driver_dest
            const dRoute = state.graph.dijkstra(d.curLoc, src).path
                .concat(riderRoute.path.slice(1))
                .concat(state.graph.dijkstra(dest, d.destLoc).path.slice(1));
            renderMap(dRoute);
        });
        card.addEventListener('mouseleave', () => renderMap(riderRoute.path));

        matchesContainer.appendChild(card);
    });
});

// ============================================================================
// NAVIGATION & SPA TABS ROUTING
// ============================================================================
document.querySelectorAll('.sidebar .nav-item').forEach(item => {
    item.addEventListener('click', (e) => {
        const clickedTab = item.dataset.tab;
        
        // Update navigation classes
        document.querySelectorAll('.sidebar .nav-item').forEach(el => el.classList.remove('active'));
        item.classList.add('active');

        // Toggle panel displays
        document.querySelectorAll('.tab-panel').forEach(panel => {
            panel.classList.remove('active');
            if (panel.id === clickedTab || (panel.id === 'driver-tab' && clickedTab === 'driver-tab') || (panel.id === 'rider-tab' && clickedTab === 'rider-tab') || (panel.id === 'bookings-tab' && clickedTab === 'bookings-tab') || (panel.id === 'daa-tab' && clickedTab === 'daa-tab')) {
                panel.classList.add('active');
            }
        });

        // Page title header updates
        const titleEl = document.getElementById('view-title');
        const subtitleEl = document.getElementById('view-subtitle');
        if (clickedTab === 'dashboard') {
            titleEl.textContent = 'Dehradun Routing Dashboard';
            subtitleEl.textContent = 'Visual shortest-path and route similarity analysis';
            updateDashboardUI();
            renderMap();
        } else if (clickedTab === 'driver-tab') {
            titleEl.textContent = 'Driver Console';
            subtitleEl.textContent = 'Register active routes and list ride availability';
        } else if (clickedTab === 'rider-tab') {
            titleEl.textContent = 'Rider Hub';
            subtitleEl.textContent = 'Request rides and query matching driver detours';
        } else if (clickedTab === 'bookings-tab') {
            titleEl.textContent = 'Bookings Ledger';
            subtitleEl.textContent = 'Full historical list of confirmed student ride bookings';
            renderBookingsLedger();
        } else if (clickedTab === 'daa-tab') {
            titleEl.textContent = 'DAA Algorithm Lab';
            subtitleEl.textContent = 'Theoretical foundations, heuristics and complexity models';
        }
    });
});

// ============================================================================
// INITIAL APP BOOTSTRAP
// ============================================================================
window.addEventListener('DOMContentLoaded', () => {
    populateDropdowns();
    updateDashboardUI();
    renderMap();
});
