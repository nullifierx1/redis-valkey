#include <handlers/command_handler.hpp>
#include <handlers/parser.hpp>
#include <commands/string_commands.hpp>
#include <commands/common_commands.hpp>
#include <commands/list_commands.hpp>
#include <handlers/list_operation_handlers.hpp>
#include <commands/set_commands.hpp>
#include <commands/geo_commands.hpp>
#include <types/result.hpp>
#include <database/database.hpp>

#include <cctype>
#include <memory>
#include <utility>
#include <span>
#include <vector>
#include <string_view>

CommandHandler::CommandHandler() {
    /* string commands */
    (void)Register(std::make_unique<OperationAdapter<SetHandler>>());
    (void)Register(std::make_unique<OperationAdapter<GetHandler>>());
    (void)Register(std::make_unique<OperationAdapter<StrLenHandler>>());
    (void)Register(std::make_unique<OperationAdapter<AppendHandler>>());

    /* common commands */
    (void)Register(std::make_unique<OperationAdapter<TypeHandler>>());
    (void)Register(std::make_unique<OperationAdapter<DelHandler>>());
    (void)Register(std::make_unique<OperationAdapter<ExistsHandler>>());
    (void)Register(std::make_unique<OperationAdapter<DbSizeHandler>>());
    (void)Register(std::make_unique<OperationAdapter<FlushDbHandler>>());
    (void)Register(std::make_unique<OperationAdapter<KeysHandler>>());
    (void)Register(std::make_unique<OperationAdapter<ExpireHandler>>());
    (void)Register(std::make_unique<OperationAdapter<TtlHandler>>());
    (void)Register(std::make_unique<OperationAdapter<MemoryUsageHandler>>());
    (void)Register(std::make_unique<OperationAdapter<ConfigSetHandler>>());
    (void)Register(std::make_unique<OperationAdapter<ConfigGetHandler>>());

    /* list commands */
    (void)Register(std::make_unique<OperationAdapter<LPushHandler>>());
    (void)Register(std::make_unique<OperationAdapter<RPushHandler>>());
    (void)Register(std::make_unique<OperationAdapter<LLenHandler>>());
    (void)Register(std::make_unique<OperationAdapter<LIndexHandler>>());
    (void)Register(std::make_unique<OperationAdapter<LSetHandler>>());
    (void)Register(std::make_unique<OperationAdapter<LPopHandler>>());
    (void)Register(std::make_unique<OperationAdapter<RPopHandler>>());
    (void)Register(std::make_unique<OperationAdapter<LInsertHandler>>());
    (void)Register(std::make_unique<OperationAdapter<LRangeHandler>>());

    /* set commands */
    (void)Register(std::make_unique<OperationAdapter<SAddHandler>>());
    (void)Register(std::make_unique<OperationAdapter<SMembersHandler>>());
    (void)Register(std::make_unique<OperationAdapter<SCardHandler>>());
    (void)Register(std::make_unique<OperationAdapter<SIsMemberHandler>>());
    (void)Register(std::make_unique<OperationAdapter<SRemHandler>>());
    (void)Register(std::make_unique<OperationAdapter<SMoveHandler>>());
    (void)Register(std::make_unique<OperationAdapter<SDiffHandler>>());
    (void)Register(std::make_unique<OperationAdapter<SUnionHandler>>());
    (void)Register(std::make_unique<OperationAdapter<SInterHandler>>());

    /* geo commands */
    (void)Register(std::make_unique<OperationAdapter<GeoAddHandler>>());
    (void)Register(std::make_unique<OperationAdapter<GeoPosHandler>>());
    (void)Register(std::make_unique<OperationAdapter<GeoDistHandler>>());
    (void)Register(std::make_unique<OperationAdapter<GeoSearchHandler>>());
    (void)Register(std::make_unique<OperationAdapter<GeoSearchStoreHandler>>());
}

Result CommandHandler::Execute(
    DataBase& database,
    const ParsedCommand& command) const 
{
    if (command.tokens.empty()) {
        return Result::Error("empty command");
    }

    CommandLookup lookup = FindCommand(command.tokens);
    if (lookup.command == nullptr) {
        return Result::Error("unknown command");
    }

    std::span<const std::string> args(
        command.tokens.data() + lookup.args_start,
        command.tokens.size() - lookup.args_start
    );

    return (*lookup.command)->Execute(database, args);
}

CommandHandler::CommandLookup CommandHandler::FindCommand(
    const std::vector<std::string>& tokens) const 
{
    if (tokens.size() >= 2) {
        std::string two_word = ToUpper(tokens[0]) + " " + ToUpper(tokens[1]);
        auto target = commands_.find(two_word);
        if (target != commands_.end()) {
            return {&target->second, 2};
        }
    }

    std::string one_word = ToUpper(tokens[0]);
    auto target = commands_.find(one_word);
    if (target == commands_.end()) return {};

    return {&target->second, 1};
}

std::string CommandHandler::ToUpper(std::string_view value) {
    std::string result;
    result.reserve(value.size());

    for (char ch : value) {
        result.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(ch))));
    }

    return result;
}
