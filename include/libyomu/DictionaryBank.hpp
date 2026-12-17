#pragma once

#include "libyomu/Kanji.hpp"
#include "libyomu/Tag.hpp"
#include "libyomu/Term.hpp"
#include "libyomu/TermMeta.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace yomu {
    template<typename T>
    class DictionaryBank {
    private:
        std::string _name;
        std::int64_t _format = 0;
        std::vector<char> _data;
        std::vector<T> _items;
        bool _loaded = false;
        bool _invalidated = false;

    public:
        DictionaryBank(std::string name, std::int64_t format, std::vector<char> data)
            : _name{std::move(name)}, _format{format}, _data{std::move(data)}
        {}

        DictionaryBank(std::string name, std::vector<T> items)
            : _name{std::move(name)}, _items{std::move(items)}, _loaded{true}
        {}

        void load();

        void invalidate();

        [[nodiscard]] bool loaded() const { return _loaded; }

        [[nodiscard]] bool valid() const { return !_invalidated; }

        [[nodiscard]] const std::string& name() const { return _name; }

        [[nodiscard]] const std::vector<char>& data() const { return _data; }

        [[nodiscard]] const std::vector<T>& items() const { return _items; }
    };

    using TermBank = DictionaryBank<Term>;
    using TermMetaBank = DictionaryBank<TermMeta>;
    using KanjiBank = DictionaryBank<Kanji>;
    using KanjiMetaBank = DictionaryBank<KanjiMeta>;
    using TagBank = DictionaryBank<Tag>;

    // defined in DictionaryBank.cpp
    extern template class DictionaryBank<Term>;
    extern template class DictionaryBank<TermMeta>;
    extern template class DictionaryBank<Kanji>;
    extern template class DictionaryBank<KanjiMeta>;
    extern template class DictionaryBank<Tag>;
} // namespace yomu
