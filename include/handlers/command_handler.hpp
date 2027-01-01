#pragma once

#include <handlers/operation_adapter.hpp>
#include <database/database.hpp>
#include <handlers/parser.hpp>

#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

class CommandHandler {
public:
    CommandHandler();
    Result Execute(
        DataBase& data_base, 
        const ParsedCommand& command
    ) const;

    [[nodiscard]] bool Register(std::unique_ptr<IOperationAdapter> operation) {
        if (!operation) return false;
        auto name = ToUpper(operation->Name());
        return commands_.try_emplace(std::move(name), std::move(operation)).second;
    }

private:
    using Operation = std::unique_ptr<IOperationAdapter>;

    struct CommandLookup {
        const Operation* command = nullptr;
        size_t args_start = 0;
    };

    CommandLookup FindCommand(
        const std::vector<std::string>& tokens
    ) const;
    
    static std::string ToUpper(std::string_view value);

    std::unordered_map<std::string, Operation> commands_;
};