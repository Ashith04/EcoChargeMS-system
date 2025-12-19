const API_URL = "http://localhost:8080/api";

let map = null;
let markers = {};
let allVehicles = [];

document.getElementById('login-form').addEventListener('submit', async (e) => {
    e.preventDefault();
    const u = document.getElementById('username').value;
    const p = document.getElementById('password').value;
    try {
        const res = await fetch(`${API_URL}/login`, { method: 'POST', body: JSON.stringify({ username: u, password: p }) });
        if (res.ok) {
            document.getElementById('login-screen').classList.add('d-none');
            document.getElementById('app-screen').classList.remove('d-none');
            initDashboard();
        } else alert('Invalid');
    } catch (e) { alert('Server Error'); }
});

function toggleAuth(mode) {
    if (mode == 'register') {
        document.getElementById('login-form').classList.add('d-none');
        document.getElementById('register-form').classList.remove('d-none');
    } else {
        document.getElementById('register-form').classList.add('d-none');
        document.getElementById('login-form').classList.remove('d-none');
    }
}

document.getElementById('register-form').addEventListener('submit', async (e) => {
    e.preventDefault();
    const u = document.getElementById('reg-username').value;
    const p = document.getElementById('reg-password').value;
    const res = await fetch(`${API_URL}/register`, { method: 'POST', body: JSON.stringify({ username: u, password: p }) });
    if (res.ok) { alert('Done. Login.'); toggleAuth('login'); } else alert('Error');
});

function showView(name) {
    document.querySelectorAll('.view').forEach(e => e.classList.add('d-none'));
    document.getElementById(`${name}-view`).classList.remove('d-none');

    if (name === 'dashboard' && map) setTimeout(() => map.invalidateSize(), 200);
}

async function initDashboard() {
    if (!map) {
        map = L.map('map').setView([12.9716, 77.5946], 12);
        L.tileLayer('https://{s}.basemaps.cartocdn.com/dark_all/{z}/{x}/{y}{r}.png', {
            attribution: '© OpenStreetMap drivers'
        }).addTo(map);
    }

    loadVehicles();
    loadAnalytics();
}

async function loadVehicles() {
    const res = await fetch(`${API_URL}/vehicles`);
    allVehicles = await res.json();

    const listContainer = document.getElementById('vehicle-list-container');
    const crudBody = document.getElementById('crud-table-body');
    const sessionSel = document.getElementById('session-vid');

    listContainer.innerHTML = '';
    crudBody.innerHTML = '';
    sessionSel.innerHTML = '';

    for (let id in markers) map.removeLayer(markers[id]);
    markers = {};

    allVehicles.forEach(v => {
        const item = document.createElement('div');
        item.className = 'vehicle-item';
        item.innerHTML = `
            <div class="v-header"><span class="v-id">${v.id}</span> <span class="v-model">${v.model}</span></div>
            <div class="v-stats">
                <span class="stat-tag" style="color:${v.batteryHealth > 90 ? '#00ff88' : '#ffaa00'}">🔋 ${v.batteryHealth}%</span>
                <span class="stat-tag">⚙ ${v.tirePressure} PSI</span>
            </div>
        `;
        item.onclick = () => focusVehicle(v.id);
        listContainer.appendChild(item);

        if (v.latitude && v.longitude) {
            const m = L.marker([v.latitude, v.longitude]).addTo(map);
            m.bindPopup(`<b>${v.model}</b><br>Owner: ${v.owner}<br>Status: ${v.maintenanceFlag ? 'Service Needed' : 'Good'}`);
            markers[v.id] = m;
        }

        const tr = document.createElement('tr');
        tr.innerHTML = `<td>${v.id}</td><td>${v.model}</td><td>${v.type}</td><td>${v.owner}</td>`;
        crudBody.appendChild(tr);

        const opt = document.createElement('option');
        opt.value = v.id; opt.text = v.id;
        sessionSel.appendChild(opt);
    });
}

function focusVehicle(id) {
    if (markers[id]) {
        map.setView(markers[id].getLatLng(), 15);
        markers[id].openPopup();
    }
}

async function loadAnalytics() {
    const res = await fetch(`${API_URL}/analytics`);
    const data = await res.json();
    document.getElementById('total-cost').innerText = `INR ${data.totalCost.toFixed(2)}`;
    document.getElementById('total-carbon').innerText = `${data.totalCarbon.toFixed(1)} kg`;
}

document.getElementById('vehicle-form').addEventListener('submit', async (e) => {
    e.preventDefault();
    const v = {
        id: document.getElementById('v-id').value,
        model: document.getElementById('v-model').value,
        type: document.getElementById('v-type').value,
        regNumber: document.getElementById('v-reg').value,
        owner: document.getElementById('v-owner').value,
        efficiency: parseFloat(document.getElementById('v-eff').value),
        maintenanceFlag: false
    };
    await fetch(`${API_URL}/vehicles`, { method: 'POST', body: JSON.stringify(v) });
    document.getElementById('addVehicleModal').classList.add('d-none');
    loadVehicles();
});

document.getElementById('session-form').addEventListener('submit', async (e) => {
    e.preventDefault();
    const s = {
        vehicleId: document.getElementById('session-vid').value,
        durationMin: parseFloat(document.getElementById('session-duration').value),
        amount: parseFloat(document.getElementById('session-amount').value),
        rate: parseFloat(document.getElementById('session-rate').value)
    };
    await fetch(`${API_URL}/sessions`, { method: 'POST', body: JSON.stringify(s) });
    alert('Logged!');
});
