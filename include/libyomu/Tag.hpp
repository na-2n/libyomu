#pragma once

#include <nlohmann/json.hpp>

#include <cstdint>
#include <string>
#include <string_view>

namespace yomu {
    class Tag {
    private:
        std::string _name;
        std::string _category;
        std::int64_t _order = 0;
        std::string _notes;
        std::int64_t _score = 0;

    public:
        Tag() = default;

        static constexpr std::string_view FileMatch = "tag_bank_";
        static constexpr std::string_view BankName = "tag bank";

        [[nodiscard]]
        const std::string& name() const
        {
            return _name;
        }

        [[nodiscard]]
        const std::string& category() const
        {
            return _category;
        }

        [[nodiscard]]
        std::int64_t order() const
        {
            return _order;
        }

        [[nodiscard]]
        const std::string& notes() const
        {
            return _notes;
        }

        [[nodiscard]]
        std::int64_t score() const
        {
            return _score;
        }

        // Tag bank row: [name, category, order, notes, score]
        static Tag fromJson(const nlohmann::json& arr);

        // Legacy index.json `tagMeta` entry: name -> {category, order, notes, score}
        static Tag fromJson(std::string_view name, const nlohmann::json& obj);
    };
} // namespace yomu
