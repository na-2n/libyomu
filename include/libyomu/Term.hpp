#pragma once

#include "libyomu/Glossary.hpp"

#include <nlohmann/json.hpp>

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace yomu {
    class Term {
    private:
        std::string _expression;
        std::string _reading;
        std::vector<std::string> _defTags;
        std::vector<std::string> _rules;
        std::int64_t _score = 0;
        std::vector<Glossary> _glossary;
        std::int64_t _sequenceNum = -1;
        std::vector<std::string> _termTags;

    public:
        Term() = default;

        static constexpr std::string_view FileMatch = "term_bank_";
        static constexpr std::string_view BankName = "term bank";

        [[nodiscard]]
        const std::string& expression() const
        {
            return _expression;
        }

        [[nodiscard]]
        const std::string& reading() const
        {
            return _reading;
        }

        [[nodiscard]]
        const std::vector<std::string>& definitionTags() const
        {
            return _defTags;
        }

        [[nodiscard]]
        const std::vector<std::string>& rules() const
        {
            return _rules;
        }

        [[nodiscard]]
        std::int64_t score() const
        {
            return _score;
        }

        [[nodiscard]]
        const std::vector<Glossary>& glossary() const
        {
            return _glossary;
        }

        [[nodiscard]]
        std::int64_t sequenceNum() const
        {
            return _sequenceNum;
        }

        [[nodiscard]]
        const std::vector<std::string>& termTags() const
        {
            return _termTags;
        }

        static Term fromJson(const nlohmann::json& obj, std::int64_t format);
    };
} // namespace yomu
