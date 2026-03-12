#pragma once

#include <string>
#include "nlohmann/json.hpp"
using namespace std;

class Room {
public:
    string roomId;
    string name;
    int capacity;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Room, roomId, name, capacity);