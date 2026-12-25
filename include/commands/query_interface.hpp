#pragma once

#include <types/result.hpp>

#include <span>
#include <string>
#include <string_view>

class DataBase;

class IQuery {
public:
    virtual ~IQuery() = default;
    [[nodiscard]] virtual std::string_view Name() const noexcept = 0;
    [[nodiscard]] virtual Result Execute(
        const DataBase& database,
        std::span<const std::string> args
    ) const = 0;
};
