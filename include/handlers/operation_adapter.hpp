#pragma once

#include <types/result.hpp>

#include <span>
#include <string>
#include <string_view>
#include <variant>

class DataBase;

class IOperationAdapter {
public:
    virtual ~IOperationAdapter() = default;
    [[nodiscard]] virtual std::string_view Name() const noexcept = 0;
    [[nodiscard]] virtual Result Execute(
        DataBase& database, std::span<const std::string> args
    ) const = 0;
};

template <typename Handler>
class OperationAdapter final : public IOperationAdapter {
public:
    [[nodiscard]] std::string_view Name() const noexcept override {
        return Handler::kName;
    }

    [[nodiscard]] Result Execute(
        DataBase& database, std::span<const std::string> args
    ) const override {
        const auto message = Handler::Parse(database, args);
        if (const auto* error = std::get_if<Result>(&message)) return *error;
        return Handler::Handle(std::get<0>(message));
    }
};
