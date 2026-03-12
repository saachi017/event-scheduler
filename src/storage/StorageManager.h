#pragma once

#include <string>
#include <vector>
#include <map>
#include "core/event.h"
#include "core/room.h"
#include "core/user.h"
#include "nlohmann/json.hpp"

using namespace std;

class StorageManager {
public:
    StorageManager(const string& dataFolderPath);
    
    vector<Event> loadEvents();
    map<string, Room> loadRooms();
    map<string, User> loadUsers();
    
    void saveEvents(const vector<Event>& events);
    
private:
    string m_eventsFile;
    string m_roomsFile;
    string m_usersFile;

    nlohmann::json readJsonFile(const string& filePath);
};