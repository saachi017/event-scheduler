#pragma once

#include <string>
#include "nlohmann/json.hpp"
using namespace std;

class User {
public:
    string userId;
    string name;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(User, userId, name);