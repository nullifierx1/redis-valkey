#pragma once

#include <span>
#include <string>

class DataBase;

struct LPushCommand {
    DataBase& database;
    const std::string& key;
    std::span<const std::string> values;
};

struct RPushCommand {
    DataBase& database;
    const std::string& key;
    std::span<const std::string> values;
};
