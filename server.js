const http = require('http');
const fs = require('fs');
const path = require('path');

const PORT = 8080;

const USERS_FILE = 'users.txt';
const VEHICLES_FILE = 'vehicles.txt';
const SESSIONS_FILE = 'sessions.txt';

function hashPassword(password) {
    return password.split('').reduce((sum, char) => sum + char.charCodeAt(0), 0);
}

function parseLine(line, delimiter = ',') {
    return line.trim().split(delimiter).map(s => s.trim());
}

function loadUsers() {
    try {
        const data = fs.readFileSync(USERS_FILE, 'utf8');
        return data.split('\n')
            .filter(line => line.trim())
            .map(line => {
                const [username, passwordHash, role] = parseLine(line);
                return { username, passwordHash, role };
            });
    } catch (err) {
        return [];
    }
}

function saveUsers(users) {
    const data = users.map(u => `${u.username},${u.passwordHash},${u.role}`).join('\n') + '\n';
    fs.writeFileSync(USERS_FILE, data);
}

function loadVehicles() {
    try {
        const data = fs.readFileSync(VEHICLES_FILE, 'utf8');
        return data.split('\n')
            .filter(line => line.trim())
            .map(line => {
                const parts = parseLine(line);
                if (parts.length >= 11) {
                    return {
                        id: parts[0],
                        model: parts[1],
                        type: parts[2],
                        regNumber: parts[3],
                        owner: parts[4],
                        efficiency: parseFloat(parts[5]),
                        maintenanceFlag: parts[6] === '1',
                        latitude: parseFloat(parts[7]),
                        longitude: parseFloat(parts[8]),
                        batteryHealth: parseFloat(parts[9]),
                        tirePressure: parseFloat(parts[10])
                    };
                }
                return null;
            })
            .filter(v => v !== null);
    } catch (err) {
        return [];
    }
}

function saveVehicles(vehicles) {
    const data = vehicles.map(v =>
        `${v.id},${v.model},${v.type},${v.regNumber},${v.owner},${v.efficiency},${v.maintenanceFlag ? '1' : '0'},${v.latitude},${v.longitude},${v.batteryHealth},${v.tirePressure}`
    ).join('\n') + '\n';
    fs.writeFileSync(VEHICLES_FILE, data);
}

function loadSessions() {
    try {
        const data = fs.readFileSync(SESSIONS_FILE, 'utf8');
        return data.split('\n')
            .filter(line => line.trim())
            .map(line => {
                const parts = parseLine(line);
                if (parts.length >= 7) {
                    return {
                        vehicleId: parts[0],
                        timestamp: parts[1],
                        durationMin: parseFloat(parts[2]),
                        amount: parseFloat(parts[3]),
                        unit: parts[4],
                        cost: parseFloat(parts[5]),
                        carbonEmission: parseFloat(parts[6])
                    };
                }
                return null;
            })
            .filter(s => s !== null);
    } catch (err) {
        return [];
    }
}

function saveSessions(sessions) {
    const data = sessions.map(s =>
        `${s.vehicleId},${s.timestamp},${s.durationMin},${s.amount},${s.unit},${s.cost},${s.carbonEmission}`
    ).join('\n') + '\n';
    fs.writeFileSync(SESSIONS_FILE, data);
}

function getCurrentTime() {
    const now = new Date();
    return now.toISOString().slice(0, 16).replace('T', ' ');
}

function handleLogin(body) {
    const { username, password } = JSON.parse(body);
    const users = loadUsers();
    const hash = hashPassword(password).toString();

    const user = users.find(u => u.username === username && u.passwordHash === hash);
    if (user) {
        return { success: true, data: { username: user.username, role: user.role } };
    }
    return { success: false, status: 401 };
}

function handleRegister(body) {
    const { username, password } = JSON.parse(body);
    if (!username || !password) {
        return { success: true, data: { error: "Missing fields" } };
    }

    const users = loadUsers();
    const hash = hashPassword(password).toString();
    users.push({ username, passwordHash: hash, role: 'Driver' });
    saveUsers(users);

    return { success: true, data: { status: "ok" } };
}

function handleGetVehicles() {
    const vehicles = loadVehicles();
    return { success: true, data: vehicles };
}

function handlePostVehicle(body) {
    const vehicle = JSON.parse(body);
    const vehicles = loadVehicles();

    vehicle.maintenanceFlag = vehicle.maintenanceFlag || false;
    vehicle.latitude = vehicle.latitude || 12.9716;
    vehicle.longitude = vehicle.longitude || 77.5946;
    vehicle.batteryHealth = vehicle.batteryHealth || 100.0;
    vehicle.tirePressure = vehicle.tirePressure || 32.0;

    vehicles.push(vehicle);
    saveVehicles(vehicles);

    return { success: true, data: { status: "ok" } };
}

function handleDeleteVehicle(id) {
    const vehicles = loadVehicles();
    const filtered = vehicles.filter(v => v.id !== id);
    saveVehicles(filtered);
    return { success: true, data: { status: "deleted" } };
}

function handlePostSession(body) {
    const { vehicleId, durationMin, amount, rate } = JSON.parse(body);
    const vehicles = loadVehicles();
    const vehicle = vehicles.find(v => v.id === vehicleId);

    if (!vehicle) {
        return { success: true, data: { error: "Vehicle not found" } };
    }

    const unit = vehicle.type === 'Electric' ? 'kWh' : 'Liters';
    const cost = amount * rate;

    const CO2_PER_KWH = 0.5;
    const CO2_PER_LITER = 2.3;
    const carbonEmission = unit === 'kWh' ? amount * CO2_PER_KWH : amount * CO2_PER_LITER;

    const sessions = loadSessions();
    sessions.push({
        vehicleId,
        timestamp: getCurrentTime(),
        durationMin,
        amount,
        unit,
        cost,
        carbonEmission
    });
    saveSessions(sessions);

    return { success: true, data: { status: "ok" } };
}

function handleAnalytics() {
    const sessions = loadSessions();
    const vehicles = loadVehicles();

    const totalCost = sessions.reduce((sum, s) => sum + s.cost, 0);
    const totalCarbon = sessions.reduce((sum, s) => sum + s.carbonEmission, 0);

    return {
        success: true,
        data: {
            totalCost,
            totalCarbon,
            totalVehicles: vehicles.length
        }
    };
}

const server = http.createServer((req, res) => {
    res.setHeader('Access-Control-Allow-Origin', '*');
    res.setHeader('Access-Control-Allow-Methods', 'GET, POST, DELETE, OPTIONS');
    res.setHeader('Access-Control-Allow-Headers', 'Content-Type');

    if (req.method === 'OPTIONS') {
        res.writeHead(200);
        res.end();
        return;
    }

    console.log(`${req.method} ${req.url}`);

    let body = '';
    req.on('data', chunk => {
        body += chunk.toString();
    });

    req.on('end', () => {
        let response;
        let statusCode = 200;
        let contentType = 'application/json';

        try {
            if (req.url === '/api/login' && req.method === 'POST') {
                response = handleLogin(body);
                if (!response.success) statusCode = response.status;
            } else if (req.url === '/api/register' && req.method === 'POST') {
                response = handleRegister(body);
            } else if (req.url === '/api/vehicles' && req.method === 'GET') {
                response = handleGetVehicles();
            } else if (req.url === '/api/vehicles' && req.method === 'POST') {
                response = handlePostVehicle(body);
            } else if (req.url.startsWith('/api/vehicles?id=') && req.method === 'DELETE') {
                const id = req.url.split('?id=')[1];
                response = handleDeleteVehicle(id);
            } else if (req.url === '/api/sessions' && req.method === 'POST') {
                response = handlePostSession(body);
            } else if (req.url === '/api/analytics' && req.method === 'GET') {
                response = handleAnalytics();
            } else if (req.url.startsWith('/api/')) {
                response = { success: true, data: { error: "Not Found" } };
                statusCode = 404;
            } else {
                let filePath = req.url === '/' ? '/index.html' : req.url;
                filePath = path.join(__dirname, 'web', filePath);

                try {
                    const content = fs.readFileSync(filePath);
                    const ext = path.extname(filePath);

                    if (ext === '.html') contentType = 'text/html';
                    else if (ext === '.css') contentType = 'text/css';
                    else if (ext === '.js') contentType = 'application/javascript';
                    else contentType = 'text/plain';

                    res.writeHead(200, { 'Content-Type': contentType });
                    res.end(content);
                    return;
                } catch (err) {
                    response = { success: true, data: '404 Not Found' };
                    statusCode = 404;
                    contentType = 'text/plain';
                }
            }

            res.writeHead(statusCode, { 'Content-Type': contentType });
            res.end(JSON.stringify(response.data));

        } catch (error) {
            console.error('Error:', error);
            res.writeHead(500, { 'Content-Type': 'application/json' });
            res.end(JSON.stringify({ error: 'Internal Server Error' }));
        }
    });
});

server.listen(PORT, () => {
    console.log(`\n========================================`);
    console.log(`  EcoSystem Server Running!`);
    console.log(`  http://localhost:${PORT}`);
    console.log(`========================================\n`);
});
