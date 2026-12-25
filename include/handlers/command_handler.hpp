#pragma once

#include <commands/command_interface.hpp>
#include <commands/query_interface.hpp>
#include <database/database.hpp>
#include <handlers/parser.hpp>

#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>
#include <variant>

class CommandHandler {
public:
    CommandHandler();
    Result Execute(
        DataBase& data_base, 
        const ParsedCommand& command
    ) const;

private:
    using Operation = std::variant<std::unique_ptr<ICommand>, std::unique_ptr<IQuery>>;

    struct CommandLookup {
        const Operation* command = nullptr;
        size_t args_start = 0;
    };

    template <typename OperationType>
    void Add(std::unique_ptr<OperationType> operation) {
        auto name = ToUpper(operation->Name());
        commands_.emplace(std::move(name), std::move(operation));
    }

    CommandLookup FindCommand(
        const std::vector<std::string>& tokens
    ) const;
    
    static std::string ToUpper(std::string_view value);

    std::unordered_map<std::string, Operation> commands_;
};