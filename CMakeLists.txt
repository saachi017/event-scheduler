# --- Project Setup ---
cmake_minimum_required(VERSION 3.10)
project(EventScheduler VERSION 1.0)

# --- Standard C++ ---
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- Find nlohmann/json ---
include_directories(lib) 

# --- Our Source Files ---
# This block fixes your "undefined reference" linker errors
set(PROJECT_SOURCES
    main.cpp
    src/logic/scheduler.cpp
    src/storage/StorageManager.cpp
)

# --- Create the Executable ---
add_executable(EventScheduler ${PROJECT_SOURCES})

# --- Link the Include Directories ---
target_include_directories(EventScheduler PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/lib"
)

# --- FIX: Define Windows 10 for httplib.h ---
if (WIN32)
    target_compile_definitions(EventScheduler PRIVATE _WIN32_WINNT=0x0A00)
endif()

# --- Link Libraries (FOR WINDOWS) ---
# This is required for httplib.h
if (WIN32)
    target_link_libraries(EventScheduler PRIVATE ws2_32 wsock32)
endif()