#pragma once

#include "libyomu/BankView.hpp"
#include "libyomu/Error.hpp"

#include <libzippp.h>
#include <nlohmann/json_fwd.hpp>

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace yomu {
    class Dictionary {
    private:
        using ZipArchive = libzippp::ZipArchive;
        using ZipEntry = libzippp::ZipEntry;

    public:
        enum class FrequencyMode {
            OccurrenceBased, // higher value is more common
            RankBased,       // lower value is more common
        };

    private:
        // Combines the `isUpdatable`, `indexUrl` and `downloadUrl` fields
        struct UpdateInfo {
            std::string indexUrl;
            std::string downloadUrl;
        };

        struct Metadata {
            std::string title = "";
            std::string revision = "";
            std::optional<std::string> description;
            std::optional<std::string> author;
            std::optional<std::string> url;
            std::optional<std::string> attribution;
            std::optional<std::string> sourceLanguage;
            std::optional<std::string> targetLanguage;
            std::optional<std::string> minimumYomitanVersion;
            std::optional<FrequencyMode> frequencyMode;
            std::optional<UpdateInfo> updateInfo;
        };

    private:
        std::unique_ptr<ZipArchive> _zip = nullptr;

        Metadata _meta;
        std::int64_t _format = 0;
        bool _sequenced = false;

        std::vector<ZipEntry> _termEntries;
        std::vector<ZipEntry> _termMetaEntries;
        std::vector<ZipEntry> _kanjiEntries;
        std::vector<ZipEntry> _kanjiMetaEntries;
        std::vector<ZipEntry> _tagEntries;

        std::vector<Tag> _legacyTags;

        void _parseMetadata(const nlohmann::json& obj);

        void _loadMetadata(const nlohmann::json& obj);

        void _init();

    public:
        Dictionary() = default;

        explicit Dictionary(std::unique_ptr<ZipArchive> zip)
            : _zip{std::move(zip)}
        {
            if (_zip == nullptr) {
                throw DictionaryError{"Dictionary archive is null"};
            }

            _init();
        }

        explicit Dictionary(const std::string& fileName)
            : _zip{std::make_unique<ZipArchive>(fileName)}
        {
            _init();
        }

        [[nodiscard]] BankView<Term> termBanks() const { return {_termEntries, _format}; }

        [[nodiscard]] BankView<TermMeta> termMetaBanks() const
        {
            return {_termMetaEntries, _format};
        }

        [[nodiscard]] BankView<Kanji> kanjiBanks() const { return {_kanjiEntries, _format}; }

        [[nodiscard]] BankView<KanjiMeta> kanjiMetaBanks() const
        {
            return {_kanjiMetaEntries, _format};
        }

        [[nodiscard]] BankView<Tag> tagBanks() const { return {_tagEntries, _format}; }

        [[nodiscard]] const std::vector<Tag>& legacyTags() const { return _legacyTags; }

        [[nodiscard]] const std::string& title() const { return _meta.title; }

        [[nodiscard]] const std::optional<std::string>& description() const
        {
            return _meta.description;
        }

        [[nodiscard]] const std::string& revision() const { return _meta.revision; }

        [[nodiscard]] const std::optional<std::string>& author() const { return _meta.author; }

        [[nodiscard]] const std::optional<std::string>& url() const { return _meta.url; }

        [[nodiscard]] const std::optional<std::string>& attribution() const
        {
            return _meta.attribution;
        }

        [[nodiscard]]
        const std::optional<std::string>& sourceLanguage() const
        {
            return _meta.sourceLanguage;
        }

        [[nodiscard]] const std::optional<std::string>& targetLanguage() const
        {
            return _meta.targetLanguage;
        }

        [[nodiscard]] const std::optional<std::string>& minimumYomitanVersion() const
        {
            return _meta.minimumYomitanVersion;
        }

        [[nodiscard]] const std::optional<FrequencyMode>& frequencyMode() const
        {
            return _meta.frequencyMode;
        }

        [[nodiscard]] const std::optional<UpdateInfo>& updateInfo() const
        {
            return _meta.updateInfo;
        }

        [[nodiscard]] std::int64_t format() const { return _format; }

        [[nodiscard]] bool sequenced() const { return _sequenced; }

        static std::unique_ptr<Dictionary> fromFile(const std::string& fileName);
    };
} // namespace yomu
