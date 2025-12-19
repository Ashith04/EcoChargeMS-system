#ifndef ECOSYSTEM_H
#define ECOSYSTEM_H

#include "utils.h"
#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <iomanip>
#include <map>

// --- Models ---

struct User {
    std::string username;
    std::string passwordHash; // Store as string for simplicity in File I/O
    std::string role; // Admin, Manager, Driver

    std::string toString() const {
        return username + "," + passwordHash + "," + role;
    }

    std::string toJson() const {
        return "{\"username\":\"" + username + "\", \"role\":\"" + role + "\"}";
    }
};

struct Vehicle {
    std::string id;
    std::string model;
    std::string type; // Electric, Hybrid, Biofuel
    std::string regNumber;
    std::string owner;
    double efficiency; // kWh/km or L/100km
    bool maintenanceFlag;
    double latitude;
    double longitude;
    double batteryHealth; // %
    double tirePressure; // PSI

    std::string toString() const {
        return id + "," + model + "," + type + "," + regNumber + "," + owner + "," + 
               std::to_string(efficiency) + "," + (maintenanceFlag ? "1" : "0") + "," +
               std::to_string(latitude) + "," + std::to_string(longitude) + "," +
               std::to_string(batteryHealth) + "," + std::to_string(tirePressure);
    }

    std::string toJson() const {
        return "{\"id\":\"" + id + "\", \"model\":\"" + model + "\", \"type\":\"" + type + 
               "\", \"regNumber\":\"" + regNumber + "\", \"owner\":\"" + owner + 
               "\", \"efficiency\":" + std::to_string(efficiency) + 
               ", \"maintenanceFlag\":" + (maintenanceFlag ? "true" : "false") + 
               ", \"latitude\":" + std::to_string(latitude) + 
               ", \"longitude\":" + std::to_string(longitude) + 
               ", \"batteryHealth\":" + std::to_string(batteryHealth) + 
               ", \"tirePressure\":" + std::to_string(tirePressure) + "}";
    }
};

struct Session {
    std::string vehicleId;
    std::string timestamp;
    double durationMin;
    double amount; // kWh or Liters
    std::string unit;
    double cost;
    double carbonEmission; // kg CO2

    std::string toString() const {
        // vehicleId,timestamp,duration,amount,unit,cost,carbon
        return vehicleId + "," + timestamp + "," + std::to_string(durationMin) + "," + std::to_string(amount) + "," + unit + "," + std::to_string(cost) + "," + std::to_string(carbonEmission);
    }

    std::string toJson() const {
        return "{\"vehicleId\":\"" + vehicleId + "\", \"timestamp\":\"" + timestamp + 
               "\", \"durationMin\":" + std::to_string(durationMin) + 
               ", \"amount\":" + std::to_string(amount) + 
               ", \"unit\":\"" + unit + 
               "\", \"cost\":" + std::to_string(cost) + 
               ", \"carbonEmission\":" + std::to_string(carbonEmission) + "}";
    }
};

// --- Managers ---

class AuthManager {
private:
    std::vector<User> users;
    std::string filename = "users.txt";

public:
    User* loggedInUser = nullptr;

    AuthManager() {
        loadUsers();
    }

    void loadUsers() {
        users.clear();
        std::ifstream file(filename);
        std::string line;
        while (std::getline(file, line)) {
            if (line.empty()) continue;
            auto parts = Utils::split(line, ',');
            if (parts.size() >= 3) {
                users.push_back({ parts[0], parts[1], parts[2] });
            }
        }
    }

    void saveUsers() {
        std::ofstream file(filename);
        for (const auto& u : users) {
            file << u.toString() << "\n";
        }
    }

    bool login(std::string username, std::string password) {
        size_t hash = Utils::hashPassword(password);
        std::string hashStr = std::to_string(hash);

        for (auto& u : users) {
            if (u.username == username && u.passwordHash == hashStr) {
                loggedInUser = &u;
                return true;
            }
        }
        return false;
    }

    void logout() {
        loggedInUser = nullptr;
    }

    void registerUser(std::string username, std::string password, std::string role) {
        size_t hash = Utils::hashPassword(password);
        users.push_back({ username, std::to_string(hash), role });
        saveUsers();
    }
    
    std::string getCurrentRole() {
        if (loggedInUser) return loggedInUser->role;
        return "";
    }
};

class VehicleManager {
private:
    std::vector<Vehicle> vehicles;
    std::string filename = "vehicles.txt";

public:
    VehicleManager() {
        loadVehicles();
    }

    void loadVehicles() {
        vehicles.clear();
        std::ifstream file(filename);
        std::string line;
        while (std::getline(file, line)) {
            if (line.empty()) continue;
            auto parts = Utils::split(line, ',');
            if (parts.size() >= 11) {
                Vehicle v;
                v.id = parts[0];
                v.model = parts[1];
                v.type = parts[2];
                v.regNumber = parts[3];
                v.owner = parts[4];
                try {
                    v.efficiency = std::stod(parts[5]);
                    v.maintenanceFlag = (parts[6] == "1");
                    v.latitude = std::stod(parts[7]);
                    v.longitude = std::stod(parts[8]);
                    v.batteryHealth = std::stod(parts[9]);
                    v.tirePressure = std::stod(parts[10]);
                } catch(...) { continue; }
                vehicles.push_back(v);
            } else if (parts.size() >= 7) {
                 // Backward compatibility for old format
                Vehicle v;
                v.id = parts[0];
                v.model = parts[1];
                v.type = parts[2];
                v.regNumber = parts[3];
                v.owner = parts[4];
                try {
                    v.efficiency = std::stod(parts[5]);
                    v.maintenanceFlag = (parts[6] == "1");
                    // Defaults
                    v.latitude = 12.9716; // Bangalore
                    v.longitude = 77.5946;
                    v.batteryHealth = 100.0;
                    v.tirePressure = 32.0;
                } catch(...) { continue; }
                vehicles.push_back(v);
            }
        }
    }

    void saveVehicles() {
        std::ofstream file(filename);
        for (const auto& v : vehicles) {
            file << v.toString() << "\n";
        }
    }

    void addVehicle(Vehicle v) {
        vehicles.push_back(v);
        saveVehicles();
    }

    bool deleteVehicle(std::string id) {
        for (auto it = vehicles.begin(); it != vehicles.end(); ++it) {
            if (it->id == id) {
                vehicles.erase(it);
                saveVehicles();
                return true;
            }
        }
        return false; // Not found
    }

    Vehicle* getVehicle(std::string id) {
        for (auto& v : vehicles) {
            if (v.id == id) return &v;
        }
        return nullptr;
    }

    std::vector<Vehicle> getAllVehicles() {
        return vehicles;
    }

    void updateVehicle(const Vehicle& updatedV) {
         for (auto& v : vehicles) {
            if (v.id == updatedV.id) {
                v = updatedV;
                saveVehicles();
                return;
            }
        }
    }
};

class SessionManager {
private:
    std::vector<Session> sessions;
    std::string filename = "sessions.txt";

    // Emission Factors (Approximate)
    // India Grid Electricity: ~0.82 kg CO2 per kWh (Can vary, using 0.5 as generic global avg/clean mix)
    // Gasoline: ~2.3 kg CO2 per Liter
    const double CO2_PER_KWH = 0.5;
    const double CO2_PER_LITER = 2.3;

public:
    SessionManager() {
        loadSessions();
    }

    void loadSessions() {
        sessions.clear();
        std::ifstream file(filename);
        std::string line;
        while (std::getline(file, line)) {
            if (line.empty()) continue;
            auto parts = Utils::split(line, ',');
            // Expected: vehicleId, timestamp, duration, amount, unit, cost, carbon
            if (parts.size() >= 7) {
                Session s;
                s.vehicleId = parts[0];
                s.timestamp = parts[1];
                try {
                    s.durationMin = std::stod(parts[2]);
                    s.amount = std::stod(parts[3]);
                    s.unit = parts[4];
                    s.cost = std::stod(parts[5]);
                    s.carbonEmission = std::stod(parts[6]);
                } catch(...) { continue; }
                sessions.push_back(s);
            }
        }
    }

    void saveSessions() {
        std::ofstream file(filename);
        for (const auto& s : sessions) {
            file << s.toString() << "\n";
        }
    }

    void logSession(std::string vId, double duration, double amount, std::string unit, double rate, std::string vType) {
        Session s;
        s.vehicleId = vId;
        s.timestamp = Utils::getCurrentTime();
        s.durationMin = duration;
        s.amount = amount;
        s.unit = unit;
        s.cost = amount * rate;
        
        // Calculate Emissions
        if (unit == "kWh") {
             s.carbonEmission = amount * CO2_PER_KWH;
        } else if (unit == "Liters") {
             s.carbonEmission = amount * CO2_PER_LITER;
        } else {
            s.carbonEmission = 0;
        }

        sessions.push_back(s);
        saveSessions();
    }

    void showAnalytics() {
        double totalCost = 0;
        double totalEnergy = 0; // rough sum
        double totalCarbon = 0;
        
        std::cout << "\n--- ANALYTICS REPORT ---\n";
        std::cout << "Total Sessions: " << sessions.size() << "\n";
        
        for(const auto& s : sessions) {
            totalCost += s.cost;
            totalCarbon += s.carbonEmission;
        }

        std::cout << "Total Revenue/Cost: " << std::fixed << std::setprecision(2) << totalCost << " Units\n";
        std::cout << "Total Carbon Footprint: " << totalCarbon << " kg CO2\n";
        std::cout << "------------------------\n";
    }

    std::vector<Session> getSessionsForVehicle(std::string vId) {
        std::vector<Session> vSessions;
        for (const auto& s : sessions) {
            if (s.vehicleId == vId) {
                vSessions.push_back(s);
            }
        }
        return vSessions;
    }
};

#endif // ECOSYSTEM_H
