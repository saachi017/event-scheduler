#include "StorageManager.h"
#include <fstream>
#include <iostream> 

using namespace std;

using json = nlohmann::json;

StorageManager::StorageManager(const string& dataFolderPath) {
    m_eventsFile = dataFolderPath + "/events.json";
    m_roomsFile = dataFolderPath + "/rooms.json";
    m_usersFile = dataFolderPath + "/users.json";
}

json StorageManager::readJsonFile(const string& filePath) {
    ifstream file(filePath);
    if (!file.is_open()) {
        cerr << "Error: Could not open file: " << filePath << endl;
        return json::array(); 
    }
    
    json j;
    try {
        file >> j;
    } catch (json::parse_error& e) {
        cerr << "Error: Could not parse JSON file: " << filePath << "\n" << e.what() << endl;
        return json::array();
    }
    return j;
}

vector<Event> StorageManager::loadEvents() {
    json j = readJsonFile(m_eventsFile);
    try {
        return j.get<vector<Event>>();
    } catch (json::exception& e) {
        cerr << "Error: Could not convert JSON to vector<Event>.\n" << e.what() << endl;
        return {};
    }
}

map<string, Room> StorageManager::loadRooms() {
    json j = readJsonFile(m_roomsFile);
    map<string, Room> roomMap;
    try {
        vector<Room> rooms = j.get<vector<Room>>();
        for (const auto& room : rooms) {
            roomMap[room.roomId] = room;
        }
        return roomMap;
    } catch (json::exception& e) {
        cerr << "Error: Could not convert JSON to map<string, Room>.\n" << e.what() << endl;
        return {};
    }
}

map<string, User> StorageManager::loadUsers() {
    json j = readJsonFile(m_usersFile);
    map<string, User> userMap;
    try {
        vector<User> users = j.get<vector<User>>();
        for (const auto& user : users) {
            userMap[user.userId] = user;
        }
        return userMap;
    } catch (json::exception& e) {
        cerr << "Error: Could not convert JSON to map<string, User>.\n" << e.what() << endl;
        return {};
    }
}

void StorageManager::saveEvents(const vector<Event>& events) {
    ofstream file(m_eventsFile);
    if (!file.is_open()) {
        cerr << "Error: Could not open file for writing: " << m_eventsFile << endl;
        return;
    }
    
    json j = events;
    file << j.dump(4); 
}