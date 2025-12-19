#include <iostream>
#include <string>
#include <vector>
#include <limits>
#include "EcoSystem.h"

using namespace std;

// Initialize Managers
AuthManager authMgr;
VehicleManager vehicleMgr;
SessionManager sessionMgr;

void clearInput() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

void pause() {
    cout << "\nPress Enter to continue...";
    cin.ignore();
    cin.get();
}

void vehicleMenu() {
    while (true) {
        cout << "\n--- VEHICLE MANAGEMENT ---\n";
        cout << "1. List All Vehicles\n";
        cout << "2. Add New Vehicle\n";
        cout << "3. Delete Vehicle\n";
        cout << "4. Search Vehicle\n";
        cout << "5. Flag for Maintenance\n";
        cout << "6. Back\n";
        cout << "Select: ";
        
        int choice;
        cin >> choice;

        if (cin.fail()) {
            clearInput();
            continue;
        }

        if (choice == 1) {
            auto vehicles = vehicleMgr.getAllVehicles();
            cout << "\nID | Model | Type | Owner | Efficiency | Maintenance\n";
            cout << "--------------------------------------------------------\n";
            for (const auto& v : vehicles) {
                cout << v.id << " | " << v.model << " | " << v.type << " | " << v.owner 
                     << " | " << v.efficiency << " | " << (v.maintenanceFlag ? "YES" : "NO") << endl;
            }
        } 
        else if (choice == 2) {
            // Add (Only Admin/Manager)
            if (authMgr.getCurrentRole() == "Driver") {
                cout << "Access Denied.\n"; 
                continue; 
            }
            Vehicle v;
            cout << "ID: "; cin >> v.id;
            cout << "Model: "; cin.ignore(); getline(cin, v.model);
            cout << "Type (Electric/Hybrid/Biofuel): "; cin >> v.type;
            cout << "Reg Number: "; cin >> v.regNumber;
            cout << "Owner: "; cin.ignore(); getline(cin, v.owner);
            cout << "Efficiency (kWh/km or L/100km): "; cin >> v.efficiency;
            v.maintenanceFlag = false;
            vehicleMgr.addVehicle(v);
            cout << "Vehicle Added.\n";
        }
        else if (choice == 3) {
             // Delete (Only Admin)
             if (authMgr.getCurrentRole() != "Admin") {
                cout << "Access Denied. Admin only.\n"; 
                continue; 
            }
            string id;
            cout << "Vehicle ID to Delete: "; cin >> id;
            if (vehicleMgr.deleteVehicle(id)) cout << "Deleted.\n";
            else cout << "Not Found.\n";
        }
        else if (choice == 4) {
             string key;
             cout << "Enter Model or ID to search: "; cin >> key;
             auto vehicles = vehicleMgr.getAllVehicles();
             bool found = false;
             for(auto& v : vehicles) {
                 if(v.id == key || v.model.find(key) != string::npos) {
                     cout << "FOUND: " << v.id << " - " << v.model << endl;
                     found = true;
                 }
             }
             if(!found) cout << "No matches.\n";
        }
        else if (choice == 5) {
             string id;
             cout << "Enter Vehicle ID to flag: "; cin >> id;
             Vehicle* v = vehicleMgr.getVehicle(id);
             if (v) {
                 v->maintenanceFlag = true;
                 vehicleMgr.updateVehicle(*v);
                 cout << "Flagged for maintenance.\n";
             } else {
                 cout << "Vehicle not found.\n";
             }
        }
        else if (choice == 6) break;
    }
}

void sessionMenu() {
    while(true) {
        cout << "\n--- CHARGING / FUELING ---\n";
        cout << "1. New Session\n";
        cout << "2. View Last Sessions\n";
        cout << "3. Back\n";
        cout << "Select: ";
        int choice; cin >> choice;

        if (choice == 1) {
            string vId;
            cout << "Vehicle ID: "; cin >> vId;
            Vehicle* v = vehicleMgr.getVehicle(vId);
            if (!v) { cout << "Vehicle not found.\n"; continue; }
            
            if (v->maintenanceFlag) {
                cout << "WARNING: Vehicle " << v->model << " is flagged for maintenance!\n";
            }

            double duration, amount, rate;
            cout << "Duration (mins): "; cin >> duration;
            
            string unit = (v->type == "Electric") ? "kWh" : "Liters";
            cout << "Amount (" << unit << "): "; cin >> amount;
            
            cout << "Rate per unit: "; cin >> rate;

            sessionMgr.logSession(v->id, duration, amount, unit, rate, v->type);
            cout << "Session Logged Successfully.\n";
        } 
        else if (choice == 2) {
             // Show all sessions for now
             cout << "Logging not fully displayed here (Check Analytics for summary or sessions.txt).\n";
        }
        else if (choice == 3) break;
    }
}

void mainMenu() {
    while (true) {
        cout << "\n=== ECO VEHICLE MANAGEMENT SYSTEM ===\n";
        cout << "User: " << (authMgr.loggedInUser ? authMgr.loggedInUser->username : "Guest") << "\n";
        cout << "1. Login\n";
        cout << "2. Register (Admin Only)\n";
        cout << "3. Vehicle Management\n";
        cout << "4. Charging/Fueling Session\n";
        cout << "5. Analytics & Reports\n";
        cout << "6. Exit\n";
        cout << "Select: ";

        int choice;
        cin >> choice;

        if (cin.fail()) {
            clearInput();
            continue;
        }

        if (choice == 1) {
            string u, p;
            cout << "Username: "; cin >> u;
            cout << "Password: "; cin >> p;
            if (authMgr.login(u, p)) {
                cout << "Login Successful! Role: " << authMgr.loggedInUser->role << endl;
            } else {
                cout << "Invalid Credentials.\n";
            }
        }
        else if (choice == 2) {
             if (!authMgr.loggedInUser || authMgr.loggedInUser->role != "Admin") {
                 cout << "Access Denied.\n";
                 continue;
             }
             string u, p, r;
             cout << "New Username: "; cin >> u;
             cout << "New Password: "; cin >> p;
             cout << "Role (Admin/Manager/Driver): "; cin >> r;
             authMgr.registerUser(u, p, r);
             cout << "User registered.\n";
        }
        else if (choice == 3) {
            if (!authMgr.loggedInUser) { cout << "Please Login First.\n"; continue; }
            vehicleMenu();
        }
        else if (choice == 4) {
            if (!authMgr.loggedInUser) { cout << "Please Login First.\n"; continue; }
            sessionMenu();
        }
        else if (choice == 5) {
            if (!authMgr.loggedInUser) { cout << "Please Login First.\n"; continue; }
            sessionMgr.showAnalytics();
        }
        else if (choice == 6) {
            cout << "Exiting...\n";
            break;
        }
        else {
            cout << "Invalid Option.\n";
        }
    }
}

int main() {
    // Note: Creating default admin if no users exist
    // This part is automatically handled by trying to load users. 
    // If file is empty, you must manually add 'admin' 'admin' 'Admin' via code or text file
    // For prototype, we will seed it in main if empty count.
    
    // We are relying on pre-created files in the Artifacts mostly, but let's check.
    // Ideally, AuthManager could have an 'ensureAdmin' method.
    
    mainMenu();
    return 0;
}
