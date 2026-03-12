#include "scheduler.h"
#include <iostream>
#include <algorithm> 
#include <queue>     
#include <map>       
#include <vector>    
#include <string>    

using namespace std;

// --- Constructor ---
Scheduler::Scheduler(
    vector<Event>& allEvents,
    map<string, Room>& allRooms,
    map<string, User>& allUsers
) 
    : m_allEvents(allEvents),
      m_allRooms(allRooms),
      m_allUsers(allUsers) 
{
    buildAdjacencyList();
}

// --- Algorithm 1: Basic Greedy ---
vector<Event> Scheduler::calculateMaxEventsGreedy() {
    if (m_allEvents.empty()) { return {}; }
    auto sortedEvents = m_allEvents;
    sort(sortedEvents.begin(), sortedEvents.end());
    vector<Event> finalSchedule;
    finalSchedule.push_back(sortedEvents[0]);
    string lastFinishTime = sortedEvents[0].endTime;
    for (size_t i = 1; i < sortedEvents.size(); ++i) {
        if (sortedEvents[i].startTime >= lastFinishTime) {
            finalSchedule.push_back(sortedEvents[i]);
            lastFinishTime = sortedEvents[i].endTime;
        }
    }
    return finalSchedule;
}

// --- Algorithm 2: Weighted DP ---
vector<Event> Scheduler::calculateMaxValueScheduleDP() {
    if (m_allEvents.empty()) { return {}; }
    auto sortedEvents = m_allEvents;
    sort(sortedEvents.begin(), sortedEvents.end());
    int n = sortedEvents.size();
    vector<int> dp_table(n);
    for (int i = 0; i < n; ++i) {
        int value_incl = sortedEvents[i].value;
        int j = findLatestNonConflict(sortedEvents, i);
        if (j != -1) {
            value_incl += dp_table[j];
        }
        int value_excl = (i > 0) ? dp_table[i - 1] : 0;
        dp_table[i] = max(value_incl, value_excl);
    }
    vector<Event> finalSchedule;
    int i = n - 1;
    while (i >= 0) {
        int value_excl = (i > 0) ? dp_table[i-1] : 0;
        int j = findLatestNonConflict(sortedEvents, i);
        int value_incl = sortedEvents[i].value;
        if (j != -1) {
            value_incl += dp_table[j];
        }
        if (value_incl > value_excl) {
            finalSchedule.push_back(sortedEvents[i]);
            i = j;
        } else {
            i = i - 1;
        }
    }
    reverse(finalSchedule.begin(), finalSchedule.end());
    return finalSchedule;
}

// --- Algorithm 3: Dependency Check ---
void Scheduler::buildAdjacencyList() {
    m_adjList.clear();
    for(const auto& event : m_allEvents) {
        m_adjList[event.eventId] = event.dependencies;
    }
}
bool Scheduler::hasDependencyCycle() {
    buildAdjacencyList();
    map<string, bool> visited;
    map<string, bool> recStack;
    for (const auto& event : m_allEvents) {
        visited[event.eventId] = false;
        recStack[event.eventId] = false;
    }
    for (const auto& event : m_allEvents) {
        if (m_adjList.find(event.eventId) == m_adjList.end()) continue;
        if (!visited[event.eventId]) {
            if (hasCycleUtil(event.eventId, visited, recStack)) {
                return true;
            }
        }
    }
    return false;
}
bool Scheduler::hasCycleUtil(
    const string& eventId,
    map<string, bool>& visited,
    map<string, bool>& recStack
) {
    visited[eventId] = true;
    recStack[eventId] = true;
    if (m_adjList.count(eventId)) {
        for (const string& dependencyId : m_adjList.at(eventId)) {
            if (m_adjList.find(dependencyId) == m_adjList.end()) continue;
            if (!visited[dependencyId]) {
                if (hasCycleUtil(dependencyId, visited, recStack)) {
                    return true;
                }
            }
            else if (recStack[dependencyId]) {
                return true;
            }
        }
    }
    recStack[eventId] = false;
    return false;
}

// --- Algorithm 4: Conflict Checking ---
vector<string> Scheduler::findConflicts() {
    vector<string> conflictReports;
    for (size_t i = 0; i < m_allEvents.size(); ++i) {
        for (size_t j = i + 1; j < m_allEvents.size(); ++j) {
            const Event& eventA = m_allEvents[i];
            const Event& eventB = m_allEvents[j];
            bool overlaps = (eventA.startTime < eventB.endTime) && (eventA.endTime > eventB.startTime);
            if (overlaps) {
                if (!eventA.assignedRoomId.empty() && eventA.assignedRoomId == eventB.assignedRoomId) {
                    string roomName = m_allRooms.count(eventA.assignedRoomId) ? 
                                           m_allRooms.at(eventA.assignedRoomId).name : 
                                           eventA.assignedRoomId;
                    string report = "ROOM CONFLICT: Room '" + roomName + 
                                         "' is double-booked by '" + eventA.name + 
                                         "' and '" + eventB.name + "'.";
                    conflictReports.push_back(report);
                }
                for (const string& userIdA : eventA.attendeeIds) {
                    for (const string& userIdB : eventB.attendeeIds) {
                        if (userIdA == userIdB) {
                            string userName = m_allUsers.count(userIdA) ?
                                                   m_allUsers.at(userIdA).name :
                                                   userIdA;
                            string report = "USER CONFLICT: User '" + userName + 
                                                 "' is double-booked for '" + eventA.name + 
                                                 "' and '" + eventB.name + "'.";
                            conflictReports.push_back(report);
                            break; 
                        }
                    }
                }
            }
        }
    }
    return conflictReports;
}

// --- Algorithm 5: Find All Overlaps ---
vector<string> Scheduler::findOverlappingEvents() {
    vector<string> overlapReports;
    for (size_t i = 0; i < m_allEvents.size(); ++i) {
        for (size_t j = i + 1; j < m_allEvents.size(); ++j) {
            const Event& eventA = m_allEvents[i];
            const Event& eventB = m_allEvents[j];
            bool overlaps = (eventA.startTime < eventB.endTime) && (eventA.endTime > eventB.startTime);
            if (overlaps) {
                string report = "OVERLAP: '" + eventA.name + 
                                     "' (ends " + eventA.endTime + ") overlaps with '" + 
                                     eventB.name + "' (starts " + eventB.startTime + ").";
                overlapReports.push_back(report);
            }
        }
    }
    return overlapReports;
}

// --- Algorithm 6: Room Schedule Report ---
map<string, vector<Event>> Scheduler::generateRoomSchedules() {
    map<string, vector<Event>> roomSchedules;
    for (const auto& roomPair : m_allRooms) {
        roomSchedules[roomPair.first] = {}; 
    }
    for (const auto& event : m_allEvents) {
        if (!event.assignedRoomId.empty() && roomSchedules.count(event.assignedRoomId)) {
            roomSchedules[event.assignedRoomId].push_back(event);
        }
    }
    for (auto& roomPair : roomSchedules) {
        sort(roomPair.second.begin(), roomPair.second.end(), Event::CompareByStartTime());
    }
    return roomSchedules;
}

// --- Algorithm 7: Free Time Report (FIXED) ---
map<string, vector<string>> Scheduler::generateFreeTimeReport() {
    map<string, vector<string>> freeTimeReport;
    string dayStart = "08:00:00"; 
    string dayEnd = "18:00:00";   
    map<string, vector<Event>> busySchedules = this->generateRoomSchedules();
    for (const auto& roomPair : busySchedules) {
        string roomId = roomPair.first;
        string roomName = m_allRooms.count(roomId) ? m_allRooms.at(roomId).name : roomId;
        vector<string> gaps;
        const auto& eventsInRoom = roomPair.second; 
        string lastFinishTime = dayStart;
        for (const auto& event : eventsInRoom) {
            if (event.startTime > lastFinishTime) {
                gaps.push_back(lastFinishTime + " to " + event.startTime);
            }
            lastFinishTime = max(lastFinishTime, event.endTime); 
        }
        if (dayEnd > lastFinishTime) {
            gaps.push_back(lastFinishTime + " to " + dayEnd);
        }
        freeTimeReport[roomName] = gaps;
    }
    return freeTimeReport;
}

// --- Algorithm 8: Room Conflict Checker ---
bool Scheduler::checkRoomConflict(const Event& newEvent) {
    for (const auto& existingEvent : m_allEvents) {
        if (existingEvent.assignedRoomId == newEvent.assignedRoomId) {
            bool overlaps = (newEvent.startTime < existingEvent.endTime) && 
                            (newEvent.endTime > existingEvent.startTime);
            if (overlaps) {
                return true; 
            }
        }
    }
    return false; 
}

// --- Algorithm 9: User Conflict Checker ---
bool Scheduler::checkUserConflict(const Event& newEvent) {
    for (const string& newAttendeeId : newEvent.attendeeIds) {
        for (const auto& existingEvent : m_allEvents) {
            bool overlaps = (newEvent.startTime < existingEvent.endTime) && 
                            (newEvent.endTime > existingEvent.startTime);
            if (overlaps) {
                for (const string& existingAttendeeId : existingEvent.attendeeIds) {
                    if (newAttendeeId == existingAttendeeId) {
                        return true; 
                    }
                }
            }
        }
    }
    return false; 
}

// --- Helper for DP ---
int Scheduler::findLatestNonConflict(const vector<Event>& sortedEvents, int i) {
    int low = 0;
    int high = i - 1;
    int result = -1;
    while (low <= high) {
        int mid = (low + high) / 2;
        if (sortedEvents[mid].endTime <= sortedEvents[i].startTime) {
            result = mid;
            low = mid + 1;
        } else {
            high = mid - 1;
        }
    }
    return result;
}