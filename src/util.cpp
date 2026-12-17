#include "util.hpp"

#include "libyomu/Error.hpp"

#include <nlohmann/json.hpp>

#include <cmath>
#include <cstdint>
#include <limits>
#include <ranges>
#include <string>
#include <vector>

namespace yomu::util {
    std::vector<std::string_view> strsplit_view(std::string_view str, std::string_view delim)
    {
        auto parts = std::vector<std::string_view>{};

        for (auto part : str | std::views::split(delim)) {
            if (!part.empty()) {
                parts.emplace_back(part.begin(), part.end());
            }
        }

        return parts;
    }

    std::vector<std::string> strsplit(std::string_view str, std::string_view delim)
    {
        auto parts = std::vector<std::string>{};

        for (auto part : strsplit_view(str, delim)) {
            parts.emplace_back(part);
        }

        return parts;
    }

    std::int64_t toInt64(const nlohmann::json& obj)
    {
        constexpr auto min = std::numeric_limits<std::int64_t>::min();
        constexpr auto max = std::numeric_limits<std::int64_t>::max();

        if (obj.is_number_unsigned()) {
            if (auto value = obj.get<std::uint64_t>(); value <= static_cast<std::uint64_t>(max)) {
                return static_cast<std::int64_t>(value);
            }
        } else if (obj.is_number_integer()) {
            return obj.get<std::int64_t>();
        } else if (obj.is_number_float()) {
            // max isn't representable as a double and rounds up to 2^63, hence the strict comparison.
            // NaN fails both comparisons and falls through to the out of range error.
            if (auto value = std::trunc(obj.get<double>());
                value >= static_cast<double>(min) && value < static_cast<double>(max)) {
                return static_cast<std::int64_t>(value);
            }
        } else {
            throw DictionaryError{"Expected a number, got {}", obj.type_name()};
        }

        throw DictionaryError{"Number out of range: {}", obj.dump()};
    }

    std::vector<std::int64_t> toInt64Vector(const nlohmann::json& obj)
    {
        if (obj.is_number()) {
            return {toInt64(obj)};
        }

        if (!obj.is_array()) {
            throw DictionaryError{"Expected integer or integer array: {}", obj.dump()};
        }

        auto values = std::vector<std::int64_t>{};
        values.reserve(obj.size());

        for (const auto& value : obj) {
            values.push_back(toInt64(value));
        }

        return values;
    }
} // namespace yomu::util
