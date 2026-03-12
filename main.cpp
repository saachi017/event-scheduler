#include <iostream>
#include <string>
#include <vector>
#include <map>
#include "httplib.h"
#include "nlohmann/json.hpp"
#include "storage/StorageManager.h"
#include "logic/scheduler.h"
#include "core/event.h"
#include "core/room.h"
#include "core/user.h"

using json = nlohmann::json;
using namespace std;

int main() {
    // --- 1. Load Data ---
    StorageManager storage("data");
    auto allEvents = storage.loadEvents();
    auto allRooms = storage.loadRooms();
    auto allUsers = storage.loadUsers();
    
    Scheduler scheduler(allEvents, allRooms, allUsers);

    cout << "--- System Ready ---\n";
    cout << "Loaded " << allEvents.size() << " events.\n";
    cout << "Loaded " << allRooms.size() << " rooms.\n";
    cout << "Loaded " << allUsers.size() << " users.\n";

    httplib::Server svr;

    // --- 3. CORS Preflight ---
    svr.Options("/(.*)", [](const httplib::Request &req, httplib::Response &res) {
        cout << "Responding to OPTIONS preflight request.\n";
        res.set_header("Access-Control-Allow-Origin", "*");
        res.set_header("Access-Control-Allow-Headers", "Content-Type");
        res.set_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
        res.status = 200;
    });

    // --- 4. API Routes ---
    
    svr.Get("/greedy", [&](const httplib::Request& req, httplib::Response& res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        vector<Event> result = scheduler.calculateMaxEventsGreedy();
        res.set_content(json(result).dump(4), "application/json");
    });
    
    svr.Get("/weighted", [&](const httplib::Request& req, httplib::Response& res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        vector<Event> result = scheduler.calculateMaxValueScheduleDP();
        res.set_content(json(result).dump(4), "application/json");
    });
    
    svr.Get("/conflicts", [&](const httplib::Request& req, httplib::Response& res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        vector<string> conflicts = scheduler.findConflicts();
        res.set_content(json(conflicts).dump(4), "application/json");
    });
    
    svr.Get("/dependencies", [&](const httplib::Request& req, httplib::Response& res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        scheduler.buildAdjacencyList();
        bool hasCycle = scheduler.hasDependencyCycle();
        res.set_content(json({{"hasCycle", hasCycle}}).dump(4), "application/json");
    });
    
    svr.Get("/overlaps", [&](const httplib::Request& req, httplib::Response& res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        vector<string> result = scheduler.findOverlappingEvents();
        res.set_content(json(result).dump(4), "application/json");
    });
    
    svr.Get("/userEvents", [&](const httplib::Request& req, httplib::Response& res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        map<string, vector<string>> userScheduleMap;
        for (const auto& userPair : allUsers) {
            userScheduleMap[userPair.second.name] = {};
        }
        for (const auto& event : allEvents) {
            for (const auto& attendeeId : event.attendeeIds) {
                if (allUsers.count(attendeeId)) {
                    userScheduleMap[allUsers.at(attendeeId).name].push_back(event.name);
                }
            }
        }
        res.set_content(json(userScheduleMap).dump(4), "application/json");
    });
    
    svr.Get("/roomSchedules", [&](const httplib::Request& req, httplib::Response& res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        map<string, vector<Event>> resultByID = scheduler.generateRoomSchedules();
        map<string, vector<Event>> resultByName;
        for(const auto& pair : resultByID) {
            string roomName = allRooms.count(pair.first) ? allRooms.at(pair.first).name : pair.first;
            resultByName[roomName] = pair.second;
        }
        res.set_content(json(resultByName).dump(4), "application/json");
    });

    svr.Get("/rooms", [&](const httplib::Request& req, httplib::Response& res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        vector<Room> roomList;
        for (const auto& pair : allRooms) {
            roomList.push_back(pair.second);
        }
        res.set_content(json(roomList).dump(4), "application/json");
    });

    svr.Get("/users", [&](const httplib::Request& req, httplib::Response& res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        vector<User> userList;
        for (const auto& pair : allUsers) {
            userList.push_back(pair.second);
        }
        res.set_content(json(userList).dump(4), "application/json");
    });

    svr.Get("/freeTimes", [&](const httplib::Request& req, httplib::Response& res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        map<string, vector<string>> result = scheduler.generateFreeTimeReport();
        res.set_content(json(result).dump(4), "application/json");
    });

    svr.Post("/addEvent", [&](const httplib::Request& req, httplib::Response& res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        try {
            Event newEvent = json::parse(req.body).get<Event>();
            
            if (scheduler.checkRoomConflict(newEvent)) {
                res.status = 409; 
                res.set_content(json({
                    {"success", false}, 
                    {"error", "ROOM CONFLICT: This room is not available at this time."}
                }).dump(4), "application/json");
            } else if (scheduler.checkUserConflict(newEvent)) {
                res.status = 409; 
                res.set_content(json({
                    {"success", false}, 
                    {"error", "USER CONFLICT: One or more attendees are already booked at this time."}
                }).dump(4), "application/json");
            } else {
                allEvents.push_back(newEvent);
                scheduler.buildAdjacencyList();
                storage.saveEvents(allEvents); 
                res.set_content(json({{"success", true}, {"eventName", newEvent.name}}).dump(4), "application/json");
            }
        } catch (json::exception& e) {
            res.status = 400;
            res.set_content(json({{"success", false}, {"error", e.what()}}).dump(4), "application/json");
        }
    });

    // --- 5. Start the Server ---
    cout << "Server starting... listening on http://localhost:12345\n";
    svr.listen("0.0.0.0", 12345); 

    return 0;
}