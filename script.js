document.addEventListener('DOMContentLoaded', () => {

    const outputDiv = document.getElementById('output');
    const modal = document.getElementById('addEventModal');
    const addEventForm = document.getElementById('addEventForm');
    const roomSelect = document.getElementById('eventRoom');
    const userCheckboxList = document.getElementById('userCheckboxList'); 

    // --- 1. Populate Dropdowns on Page Load ---
    async function populateRoomDropdown() {
        try {
            const response = await fetch(`http://127.0.0.1:12345/rooms`);
            if (!response.ok) throw new Error('Could not fetch rooms');
            const rooms = await response.json();
            
            for (const room of rooms) {
                const option = document.createElement('option');
                option.value = room.roomId;
                option.textContent = `${room.name} (Cap: ${room.capacity})`;
                roomSelect.appendChild(option);
            }
        } catch (error) {
            console.error("Failed to load rooms:", error);
        }
    }

    async function populateUserCheckboxes() {
         try {
            const response = await fetch(`http://127.0.0.1:12345/users`);
            if (!response.ok) throw new Error('Could not fetch users');
            const users = await response.json();
            
            userCheckboxList.innerHTML = ''; 
            for (const user of users) {
                const label = document.createElement('label');
                const checkbox = document.createElement('input');
                checkbox.type = 'checkbox';
                checkbox.value = user.userId;
                checkbox.id = `user-${user.userId}`;
                
                label.appendChild(checkbox);
                label.appendChild(document.createTextNode(` ${user.name}`));
                userCheckboxList.appendChild(label);
            }
        } catch (error) {
            console.error("Failed to load users:", error);
            userCheckboxList.innerHTML = "Error loading users.";
        }
    }
    
    populateRoomDropdown();
    populateUserCheckboxes(); 

    // --- 2. Connect Algorithm Buttons ---
    document.getElementById('btnGreedy').addEventListener('click', () => runAlgorithm('/greedy', displayEventTable));
    document.getElementById('btnWeighted').addEventListener('click', () => runAlgorithm('/weighted', displayEventTable));
    document.getElementById('btnConflicts').addEventListener('click', () => runAlgorithm('/conflicts', displayConflictList));
    document.getElementById('btnDeps').addEventListener('click', () => runAlgorithm('/dependencies', displaySimpleResult));
    document.getElementById('btnOverlaps').addEventListener('click', () => runAlgorithm('/overlaps', (data) => displayStringList(data, "All Time Overlaps")));
    document.getElementById('btnUserView').addEventListener('click', () => runAlgorithm('/userEvents', displayUserSchedules));
    document.getElementById('btnRoomSchedules').addEventListener('click', () => runAlgorithm('/roomSchedules', displayRoomSchedules));
    document.getElementById('btnFreeTimes').addEventListener('click', () => runAlgorithm('/roomSchedules', displayFreeTimes));
    
    // --- 3. Connect Modal Buttons ---
    document.getElementById('btnAddEvent').addEventListener('click', () => {
        modal.style.display = 'flex';
    });
    document.getElementById('closeModal').addEventListener('click', () => {
        modal.style.display = 'none';
    });
    addEventForm.addEventListener('submit', handleAddEventSubmit);

    // --- 4. Main Fetch Function ---
    async function runAlgorithm(endpoint, displayFunction) {
        outputDiv.innerHTML = '<p style="text-align:center;">Loading...</p>';
        try {
            const response = await fetch(`http://127.0.0.1:12345${endpoint}`);
            if (!response.ok) throw new Error(`Server responded with status: ${response.status}`);
            const data = await response.json();
            displayFunction(data);
        } catch (error) {
            displayError(error);
        }
    }

    // --- 5. MODIFIED: Form Submit Handler ---
    async function handleAddEventSubmit(e) {
        e.preventDefault(); 

        const selectedUserIds = [];
        const checkboxes = userCheckboxList.querySelectorAll('input[type="checkbox"]:checked');
        checkboxes.forEach((cb) => {
            selectedUserIds.push(cb.value);
        });

        const newEvent = {
            eventId: document.getElementById('eventId').value,
            name: document.getElementById('eventName').value,
            startTime: document.getElementById('startTime').value,
            endTime: document.getElementById('endTime').value,
            value: parseInt(document.getElementById('eventValue').value, 10),
            requiredCapacity: parseInt(document.getElementById('reqCapacity').value, 10),
            assignedRoomId: document.getElementById('eventRoom').value,
            attendeeIds: selectedUserIds, 
            dependencies: []
        };

        try {
            const response = await fetch('http://127.0.0.1:12345/addEvent', {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify(newEvent)
            });
            
            const result = await response.json();
            
            if (response.status === 409) { // 409 is "Conflict"
                throw new Error(result.error);
            }
            if (!response.ok) {
                throw new Error(result.error || "An unknown error occurred.");
            }
            
            modal.style.display = 'none';
            addEventForm.reset();
            outputDiv.innerHTML = `<h6>Success!</h6><p>Event '${result.eventName}' was added and saved.</p>`;
            
        } catch (error) {
            alert(`Booking Failed: ${error.message}`);
        }
    }

    // --- 6. Display Functions ---
    
    function displayError(error) {
        outputDiv.innerHTML = 
            `<h6>Error</h6>
             <p>Could not connect to the C++ server.</p>
             <small>${error.message}. Is the EventScheduler program running in VS Code?</small>`;
    }

    function displayEventTable(eventList) {
        if (eventList.length === 0) {
            outputDiv.innerHTML = "<p>No events found for this schedule.</p>";
            return;
        }
        let table = `<table><thead><tr><th>Event Name</th><th>Start</th><th>End</th><th>Value</th></tr></thead><tbody>`;
        for (const event of eventList) {
            table += `<tr><td>${event.name}</td><td>${event.startTime}</td><td>${event.endTime}</td><td>${event.value}</td></tr>`;
        }
        table += `</tbody></table>`;
        outputDiv.innerHTML = table;
    }

    function displayConflictList(conflictList) {
        if (conflictList.length === 0) {
            outputDiv.innerHTML = "<h6>RESULT: PASSED!</h6><p>No room or user conflicts were found.</p>";
            return;
        }
        let list = `<h6>RESULT: DANGER!</h6><p>${conflictList.length} conflicts found:</p><ul>`;
        for (const conflict of conflictList) {
            list += `<li>${conflict}</li>`;
        }
        list += `</ul>`;
        outputDiv.innerHTML = list;
    }
    
    function displayStringList(stringList, title) {
        if (stringList.length === 0) {
            outputDiv.innerHTML = `<p>No items found.</p>`;
            return;
        }
        let list = `<h4>${title}</h4><ul>`;
        for (const item of stringList) {
            list += `<li>${item}</li>`;
        }
        list += `</ul>`;
        outputDiv.innerHTML = list;
    }

    function displaySimpleResult(data) {
        if (data.hasCycle !== undefined) {
            outputDiv.innerHTML = data.hasCycle 
                ? `<h6>RESULT: DANGER!</h6><p>A dependency cycle was detected.</p>`
                : `<h6>RESULT: PASSED!</h6><p>No dependency cycles found.</p>`;
        } else {
            outputDiv.innerHTML = `<pre>${JSON.stringify(data, null, 4)}</pre>`;
        }
    }

    function displayUserSchedules(userMap) {
        let html = "<h4>User Schedules</h4>";
        if (Object.keys(userMap).length === 0) {
            outputDiv.innerHTML = "<p>No users found.</p>";
            return;
        }
        for (const userName in userMap) {
            const events = userMap[userName];
            html += `<h5>${userName}</h5>`;
            if (events.length === 0) {
                html += `<p><small>Not attending any events.</small></p>`;
            } else {
                html += `<ul>`;
                for (const eventName of events) {
                    html += `<li>${eventName}</li>`;
                }
                html += `</ul>`;
            }
        }
        outputDiv.innerHTML = html;
    }
    
    function displayRoomSchedules(roomMap) {
        const roomCount = Object.keys(roomMap).length;
        if (roomCount === 0) {
            outputDiv.innerHTML = "<p>No rooms are needed.</p>";
            return;
        }
        let html = `<h4>Room Schedule Report (${roomCount} Rooms)</h4>`;
        for (const roomName in roomMap) {
            const eventsInRoom = roomMap[roomName];
            html += `<h5>${roomName}</h5>`;
            if (eventsInRoom.length === 0) {
                html += "<p><small>This room is free all day.</small></p><br>";
            } else {
                let table = `<table><thead><tr><th>Event Name</th><th>Start</th><th>End</th><th>Value</th></tr></thead><tbody>`;
                for (const event of eventsInRoom) {
                    table += `<tr><td>${event.name}</td><td>${event.startTime}</td><td>${event.endTime}</td><td>${event.value}</td></tr>`;
                }
                table += `</tbody></table><br>`;
                html += table;
            }
        }
        outputDiv.innerHTML = html;
    }

    function displayFreeTimes(roomMap) {
        const dayStart = '08:00:00';
        const dayEnd = '18:00:00';
        let html = "<h4>Room Availability (Free Times)</h4>";
        
        if (Object.keys(roomMap).length === 0) {
            outputDiv.innerHTML = "<p>No rooms found.</p>";
            return;
        }

        for (const roomName in roomMap) {
            html += `<h5>${roomName}</h5>`;
            const eventsInRoom = roomMap[roomName];
            const eventsByDay = {};
            for (const event of eventsInRoom) {
                const date = event.startTime.split('T')[0];
                if (!eventsByDay[date]) {
                    eventsByDay[date] = [];
                }
                eventsByDay[date].push(event);
            }

            if (Object.keys(eventsByDay).length === 0) {
                html += `<ul><li>${dayStart} to ${dayEnd} (All day)</li></ul>`;
                continue;
            }

            for (const date in eventsByDay) {
                html += `<h6>On ${date}</h6><ul>`;
                let lastFinishTime = dayStart;
                const events = eventsByDay[date]; 
                let hasGaps = false;
                for (const event of events) {
                    const eventStartTime = event.startTime.split('T')[1];
                    const eventEndTime = event.endTime.split('T')[1];
                    
                    if (eventStartTime > lastFinishTime) {
                        html += `<li>${lastFinishTime} to ${eventStartTime}</li>`;
                        hasGaps = true;
                    }
                    lastFinishTime = eventEndTime > lastFinishTime ? eventEndTime : lastFinishTime;
                }
                if (dayEnd > lastFinishTime) {
                    html += `<li>${lastFinishTime} to ${dayEnd}</li>`;
                    hasGaps = true;
                }
                if (!hasGaps) {
                    html += `<li>No free time (fully booked ${dayStart} - ${dayEnd})</li>`;
                }
                html += `</ul>`;
            }
        }
        outputDiv.innerHTML = html;
    }
});