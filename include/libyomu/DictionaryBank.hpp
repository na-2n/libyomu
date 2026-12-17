#pragma once

#include "libyomu/Kanji.hpp"
#include "libyomu/Tag.hpp"
#include "libyomu/Term.hpp"
#include "libyomu/TermMeta.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace yomu {
    template<typename T>
    class DictionaryBank {
    private:
        std::string _name;
        std::int64_t _format = 0;
        std::unique_ptr<char[]> _data = nullptr;
        std::size_t _dataSize = 0;
        std::vector<T> _items;
        bool _loaded = false;
        bool _invalidated = false;

    public:
        DictionaryBank(std::string name, std::int64_t format, std::unique_ptr<char[]> data,
                       std::size_t dataSize)
            : _name{std::move(name)}, _format{format}, _data{std::move(data)}, _dataSize{dataSize}
        {}

        DictionaryBank(std::string name, std::vector<T> items)
            : _name{std::move(name)}, _items{std::move(items)}, _loaded{true}
        {}

        ~DictionaryBank() = default;

        DictionaryBank(const DictionaryBank& other) = delete;
        DictionaryBank(DictionaryBank&& other) noexcept
            : _name{std::move(other._name)},
              _format{other._format},
              _data{std::move(other._data)},
              _dataSize{other._dataSize},
              _items{std::move(other._items)},
              _loaded{std::exchange(other._loaded, false)},
              _invalidated{std::exchange(other._invalidated, true)}
        {}

        DictionaryBank& operator=(const DictionaryBank& other) = delete;
        DictionaryBank& operator=(DictionaryBank&& other) noexcept
        {
            _name = std::move(other._name);
            _format = other._format;
            _data = std::move(other._data);
            _dataSize = other._dataSize;
            _items = std::move(other._items);
            _loaded = std::exchange(other._loaded, false);
            _invalidated = std::exchange(other._invalidated, true);

            return *this;
        }

        void load();

        void invalidate();

        [[nodiscard]] std::size_t size() const;

        [[nodiscard]] bool loaded() const { return _loaded; }

        [[nodiscard]] bool valid() const { return !_invalidated; }

        [[nodiscard]] const std::string& name() const { return _name; }

        [[nodiscard]] const char* data() const { return _data.get(); }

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
