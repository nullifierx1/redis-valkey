#pragma once

#include <string>

class DataBase;

struct LLenQuery {
    const DataBase& database;
    const std::string& key;
};
