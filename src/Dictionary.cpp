#include "libyomu/Dictionary.hpp"

#include "libyomu/Error.hpp"
#include "libyomu/Kanji.hpp"
#include "libyomu/Tag.hpp"
#include "libyomu/Term.hpp"
#include "libyomu/TermMeta.hpp"

#include "util.hpp"

#include <cstddef>
#include <libzippp.h>
#include <memory>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <format>
#include <ranges>
#include <string>
#include <tuple>

#ifdef _DEBUG
#include <iostream>
#define LOG_DBG(str, ...) (std::cout << std::format(str, __VA_ARGS__) << std::endl)
#else
#define LOG_DBG(str, ...)
#endif

namespace yomu {
    namespace {
        using libzippp::ZipArchive;
        using libzippp::ZipEntry;

        // Matches Yomitan's /^<prefix>(\d+)\.json$/
        bool isBankFile(std::string_view name, std::string_view prefix)
        {
            constexpr auto ext = std::string_view{".json"};

            if (!name.starts_with(prefix) || !name.ends_with(ext)) {
                return false;
            }

            auto num = name.substr(prefix.size(), name.size() - prefix.size() - ext.size());
            return !num.empty()
                && std::ranges::all_of(num, [](char c) { return c >= '0' && c <= '9'; });
        }

        std::uint64_t bankNumber(std::string_view name, std::string_view prefix)
        {
            constexpr auto ext = std::string_view{".json"};

            auto num = name.substr(prefix.size(), name.size() - prefix.size() - ext.size());
            auto value = std::uint64_t{0};
            std::from_chars(num.data(), num.data() + num.size(), // NOLINT(*-pointer-arithmetic)
                            value);

            return value;
        }

        void sortBanks(std::vector<ZipEntry>& entries, std::string_view prefix)
        {
            std::ranges::stable_sort(entries, {}, [&](const ZipEntry& entry) {
                return bankNumber(entry.getName(), prefix);
            });
        }

        bool isHttpUrl(std::string_view url)
        {
            return url.starts_with("http://") || url.starts_with("https://");
        }

        // libzippp reports errors through a plain function pointer and prints them to stderr by
        // default
        thread_local auto zipError = std::string{}; // NOLINT(*-avoid-non-const-global-variables)

        void captureZipError(const std::string& message, const std::string& strerror,
                             int zipErrorCode, int systemErrorCode)
        {
            std::ignore = message;
            std::ignore = strerror;
            std::ignore = zipErrorCode;
            std::ignore = systemErrorCode;

            zipError = strerror;
        }
    } // namespace

    template<typename T>
    DictionaryBank<T> BankView<T>::iterator::operator*() const
    {
        const auto& entry = *_it;

        // only report errors from this read
        zipError.clear();

        auto data = std::unique_ptr<char[]>{
            reinterpret_cast<char*>(entry.readAsBinary())}; // NOLINT(*-reinterpret-cast)
        if (data == nullptr) {
            throw DictionaryError{"Failed to read {}: {}", entry.getName(), zipError};
        }

        return {entry.getName(), _format, std::move(data), entry.getSize()};
    }

    template class BankView<Term>;
    template class BankView<TermMeta>;
    template class BankView<Kanji>;
    template class BankView<KanjiMeta>;
    template class BankView<Tag>;

    void Dictionary::_parseMetadata(const nlohmann::json& obj)
    {
        if (!obj.is_object()) {
            throw DictionaryError{"index.json must be an object, got {}", obj.type_name()};
        }

        if (!obj.contains("title")) {
            throw DictionaryError{"index.json is missing the required 'title' field"};
        }

        if (!obj.contains("revision")) {
            throw DictionaryError{"index.json is missing the required 'revision' field"};
        }

        if (obj.contains("format") && obj.at("format").is_number()) {
            _format = util::toInt64(obj.at("format"));
        } else if (obj.contains("version")) {
            _format = util::toInt64(obj.at("version"));
        } else {
            throw DictionaryError{"index.json is missing the required 'format' or 'version' field"};
        }

        if (_format < 1 || _format > 3) {
            throw DictionaryError{"Unsupported dictionary format: {}", _format};
        }

        _meta.title = obj.at("title");
        _meta.revision = obj.at("revision");

        if (obj.contains("sequenced")) {
            _sequenced = obj.at("sequenced");
        }

        for (auto [key, field] : {
                 std::pair{"description", &_meta.description},
                 std::pair{"author", &_meta.author},
                 std::pair{"url", &_meta.url},
                 std::pair{"attribution", &_meta.attribution},
                 std::pair{"sourceLanguage", &_meta.sourceLanguage},
                 std::pair{"targetLanguage", &_meta.targetLanguage},
                 std::pair{"minimumYomitanVersion", &_meta.minimumYomitanVersion},
             }) {
            if (obj.contains(key)) {
                *field = obj.at(key).get<std::string>();
            }
        }

        if (obj.contains("frequencyMode")) {
            auto mode = obj.at("frequencyMode").get<std::string>();

            if (mode == "occurrence-based") {
                _meta.frequencyMode = FrequencyMode::OccurrenceBased;
            } else if (mode == "rank-based") {
                _meta.frequencyMode = FrequencyMode::RankBased;
            } else {
                throw DictionaryError{"Unknown frequency mode: {}", mode};
            }
        }

        // Yomitan rejects `isUpdatable: false` and non-http(s) update URLs
        if (obj.contains("isUpdatable")) {
            auto indexUrl = obj.value("indexUrl", "");
            auto downloadUrl = obj.value("downloadUrl", "");

            if (!obj.at("isUpdatable").get<bool>()
                || !isHttpUrl(indexUrl)
                || !isHttpUrl(downloadUrl)) {
                throw DictionaryError{"Invalid index data for updatable dictionary"};
            }

            _meta.updateInfo = UpdateInfo{
                .indexUrl = std::move(indexUrl),
                .downloadUrl = std::move(downloadUrl),
            };
        }

        // Legacy tag definitions, kept apart from the tag banks
        if (obj.contains("tagMeta")) {
            for (auto& [name, tag] : obj.at("tagMeta").items()) {
                _legacyTags.push_back(Tag::fromJson(name, tag));
            }
        }
    }

    void Dictionary::_init()
    {
        enum class FileType {
            Index,
            TermBank,
            TermMetaBank,
            KanjiBank,
            KanjiMetaBank,
            TagBank,
            Unknown,
        };

        _zip->setErrorHandlerCallback(captureZipError);
        zipError.clear();

        _zip->open();
        if (!_zip->isOpen()) {
            throw DictionaryError{"Failed to open dictionary archive: {}", zipError};
        }

        auto index = _zip->getEntry("index.json");
        if (index.isNull()) {
            throw DictionaryError{"Dictionary archive has no index.json in its root"};
        }

        auto data = std::unique_ptr<char[]>{
            reinterpret_cast<char*>(index.readAsBinary())}; // NOLINT(*-reinterpret-cast)
        if (data == nullptr) {
            throw DictionaryError{"Failed to read {}: {}", index.getName(), zipError};
        }

        try {
            _loadMetadata(nlohmann::json::parse(
                data.get(),
                data.get() + index.getSize())); // NOLINT(*-pointer-arithmetic)
        } catch (const nlohmann::json::exception& e) {
            throw DictionaryError{"Invalid data in {}: {}", index.getName(), e.what()};
        }

        auto entries = _zip->getEntries() | std::views::filter([](auto& e) {
                           return e.isFile() && e.getName() != "index.json";
                       });
        for (auto& entry : entries) {
            auto name = entry.getName();

            auto type = isBankFile(name, Term::FileMatch)      ? FileType::TermBank
                      : isBankFile(name, TermMeta::FileMatch)  ? FileType::TermMetaBank
                      : isBankFile(name, Kanji::FileMatch)     ? FileType::KanjiBank
                      : isBankFile(name, KanjiMeta::FileMatch) ? FileType::KanjiMetaBank
                      : isBankFile(name, Tag::FileMatch)       ? FileType::TagBank
                                                               : FileType::Unknown;
            switch (type) {
                case FileType::TermBank:
                    _termEntries.push_back(std::move(entry));
                    break;

                case FileType::TermMetaBank:
                    _termMetaEntries.push_back(std::move(entry));
                    break;

                case FileType::KanjiBank:
                    _kanjiEntries.push_back(std::move(entry));
                    break;

                case FileType::KanjiMetaBank:
                    _kanjiMetaEntries.push_back(std::move(entry));
                    break;

                case FileType::TagBank:
                    _tagEntries.push_back(std::move(entry));
                    break;

                default:
                    continue;
            }
        }

        sortBanks(_termEntries, Term::FileMatch);
        sortBanks(_termMetaEntries, TermMeta::FileMatch);
        sortBanks(_kanjiEntries, Kanji::FileMatch);
        sortBanks(_kanjiMetaEntries, KanjiMeta::FileMatch);
        sortBanks(_tagEntries, Tag::FileMatch);
    }

    void Dictionary::_loadMetadata(const nlohmann::json& obj)
    {
        try {
            _parseMetadata(obj);
        } catch (const nlohmann::json::exception& e) {
            throw DictionaryError{"Invalid index.json: {}", e.what()};
        }
    }

    std::unique_ptr<Dictionary> Dictionary::fromFile(const std::string& fileName)
    {
        return std::make_unique<Dictionary>(fileName);
    }
} // namespace yomu
