#include "libyomu/DictionaryBank.hpp"

#include "libyomu/Error.hpp"

#include <nlohmann/json.hpp>

#include <type_traits>
#include <utility>

namespace yomu {
    namespace {
        template<typename T>
        T parseEntry(const nlohmann::json& obj, std::int64_t format)
        {
            // only terms and kanji differ between dictionary formats
            if constexpr (std::is_same_v<T, Term> || std::is_same_v<T, Kanji>) {
                return T::fromJson(obj, format);
            } else {
                return T::fromJson(obj);
            }
        }
    } // namespace

    template<typename T>
    void DictionaryBank<T>::load()
    {
        if (_loaded) {
            return;
        }

        if (_invalidated) {
            throw DictionaryError{"{}: Cannot load an invalidated bank", _name};
        }

        try {
            auto arr = nlohmann::json::parse(
                _data.get(), _data.get() + _dataSize); // NOLINT(*-pointer-arithmetic)
            if (!arr.is_array()) {
                throw DictionaryError{"{} must be an array, got {}", T::BankName, arr.type_name()};
            }

            auto items = std::vector<T>{};
            items.reserve(arr.size());

            try {
                for (const auto& obj : arr) {
                    items.push_back(parseEntry<T>(obj, _format));
                }
            } catch (const nlohmann::json::exception& e) {
                throw DictionaryError{"Invalid {} entry: {}", T::BankName, e.what()};
            }

            _items = std::move(items);
        } catch (const nlohmann::json::exception& e) {
            throw DictionaryError{"Invalid data in {}: {}", _name, e.what()};
        } catch (const DictionaryError& e) {
            throw DictionaryError{"{}: {}", _name, e.what()};
        }

        _data = nullptr; // deallocate
        _loaded = true;
    }

    template<typename T>
    void DictionaryBank<T>::invalidate()
    {
        // frees up vector members
        std::vector<T>{}.swap(_items);

        _data = nullptr; // deallocate

        _loaded = false;
        _invalidated = true;
    }

    template<typename T>
    std::size_t DictionaryBank<T>::size() const
    {
        if (!_loaded) {
            throw DictionaryError{"{}: Bank has not been loaded", _name};
        }

        if (_invalidated) {
            throw DictionaryError{"{}: Bank is invalidated", _name};
        }

        return items().size();
    }

    template class DictionaryBank<Term>;
    template class DictionaryBank<TermMeta>;
    template class DictionaryBank<Kanji>;
    template class DictionaryBank<KanjiMeta>;
    template class DictionaryBank<Tag>;
} // namespace yomu
