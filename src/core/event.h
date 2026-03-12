#pragma once

#include <string>
#include <vector>
#include "nlohmann/json.hpp"

using namespace std;

class Event {
public:
    string eventId;
    string name;
    string startTime;
    string endTime;
    
    int value;
    int requiredCapacity;
    
    string assignedRoomId;
    vector<string> attendeeIds;
    vector<string> dependencies;

    // Comparator for the SIMPLE greedy (sort by END time)
    bool operator<(const Event& other) const {
        return endTime < other.endTime;
    }

    // Comparator for MIN-ROOMS (sort by START time)
    struct CompareByStartTime {
        bool operator()(const Event& a, const Event& b) const {
            return a.startTime < b.startTime;
        }
    };
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(
    Event,
    eventId,
    name,
    startTime,
    endTime,
    value,
    requiredCapacity,
    assignedRoomId,
    attendeeIds,
    dependencies
);