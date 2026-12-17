#pragma once

#include "libyomu/DictionaryBank.hpp"

#include <libzippp.h>

#include <cstddef>
#include <cstdint>
#include <iterator>
#include <ranges>
#include <span>

namespace yomu {
    template<typename T>
    class BankView : public std::ranges::view_interface<BankView<T>> {
    private:
        using EntryIter = std::span<const libzippp::ZipEntry>::iterator;

    public:
        class iterator {
        public:
            using iterator_category = std::input_iterator_tag;
            using iterator_concept = std::forward_iterator_tag;
            using value_type = DictionaryBank<T>;
            using difference_type = std::ptrdiff_t;
            using reference = value_type;
            using pointer = void;

        private:
            EntryIter _it{};
            std::int64_t _format = 0;

        public:
            iterator() = default;

            iterator(EntryIter it, std::int64_t format)
                : _it{it}, _format{format}
            {}

            // defined in Dictionary.cpp
            value_type operator*() const;

            iterator& operator++()
            {
                ++_it;
                return *this;
            }

            iterator operator++(int)
            {
                auto tmp = *this;
                ++_it;
                return tmp;
            }

            friend bool operator==(const iterator& a, const iterator& b) { return a._it == b._it; }
        };

    private:
        std::span<const libzippp::ZipEntry> _entries;
        std::int64_t _format = 0;

    public:
        BankView() = default;

        BankView(std::span<const libzippp::ZipEntry> entries, std::int64_t format)
            : _entries{entries}, _format{format}
        {}

        [[nodiscard]] iterator begin() const { return {_entries.begin(), _format}; }

        [[nodiscard]] iterator end() const { return {_entries.end(), _format}; }

        [[nodiscard]] std::size_t size() const { return _entries.size(); }
    };

    // defined in Dictionary.cpp
    extern template class BankView<Term>;
    extern template class BankView<TermMeta>;
    extern template class BankView<Kanji>;
    extern template class BankView<KanjiMeta>;
    extern template class BankView<Tag>;
} // namespace yomu

// iterators only point to the Dictionary's entry list, so they stay valid after the view is gone
template<typename T>
inline constexpr bool std::ranges::enable_borrowed_range<yomu::BankView<T>> = true;
