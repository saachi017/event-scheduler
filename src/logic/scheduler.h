#pragma once

#include <map>
#include <queue> 
#include "core/event.h"
#include "core/room.h"
#include "core/user.h"

using namespace std;

class Scheduler {
public:
    Scheduler(
        vector<Event>& allEvents,
        map<string, Room>& allRooms,
        map<string, User>& allUsers
    );

    // --- Algorithms ---
    vector<Event> calculateMaxEventsGreedy();
    vector<Event> calculateMaxValueScheduleDP();
    bool hasDependencyCycle();
    vector<string> findConflicts();
    vector<string> findOverlappingEvents();
    map<string, vector<Event>> generateRoomSchedules(); 
    map<string, vector<string>> generateFreeTimeReport();
    bool checkRoomConflict(const Event& newEvent);
    bool checkUserConflict(const Event& newEvent);

    // --- Public Helper ---
    void buildAdjacencyList();

private:
    // --- Core Data References ---
    vector<Event>& m_allEvents;
    map<string, Room>& m_allRooms;
    map<string, User>& m_allUsers;
    
    map<string, vector<string>> m_adjList;

    // --- Private Helpers for Algorithms ---
    int findLatestNonConflict(const vector<Event>& sortedEvents, int i);
    
    bool hasCycleUtil(
        const string& eventId,
        map<string, bool>& visited,
        map<string, bool>& recStack
    );
};