#pragma once

#include "libyomu/DictionaryBank.hpp"

#include <libzippp.h>
#include <nlohmann/json.hpp>

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace yomu {
    class Dictionary {
    public:
        enum class FrequencyMode {
            OccurrenceBased, // higher value is more common
            RankBased,       // lower value is more common
        };

        // Combines the `isUpdatable`, `indexUrl` and `downloadUrl` fields
        struct UpdateInfo {
            std::string indexUrl;
            std::string downloadUrl;
        };

    private:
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

        Metadata _meta;
        std::int64_t _format = 0;
        bool _sequenced = false;

        std::vector<TermBank> _termBanks;
        std::vector<TermMetaBank> _termMetaBanks;
        std::vector<KanjiBank> _kanjiBanks;
        std::vector<KanjiMetaBank> _kanjiMetaBanks;
        std::vector<TagBank> _tagBanks;

        void _parseMetadata(const nlohmann::json& obj);

    public:
        void loadMetadata(const nlohmann::json& obj);

        [[nodiscard]] std::vector<TermBank>& termBanks() { return _termBanks; }

        [[nodiscard]] const std::vector<TermBank>& termBanks() const { return _termBanks; }

        [[nodiscard]] std::vector<TermMetaBank>& termMetaBanks() { return _termMetaBanks; }

        [[nodiscard]] const std::vector<TermMetaBank>& termMetaBanks() const
        {
            return _termMetaBanks;
        }

        [[nodiscard]] std::vector<KanjiBank>& kanjiBanks() { return _kanjiBanks; }

        [[nodiscard]] const std::vector<KanjiBank>& kanjiBanks() const { return _kanjiBanks; }

        [[nodiscard]] std::vector<KanjiMetaBank>& kanjiMetaBanks() { return _kanjiMetaBanks; }

        [[nodiscard]] const std::vector<KanjiMetaBank>& kanjiMetaBanks() const
        {
            return _kanjiMetaBanks;
        }

        [[nodiscard]] std::vector<TagBank>& tagBanks() { return _tagBanks; }

        [[nodiscard]] const std::vector<TagBank>& tagBanks() const { return _tagBanks; }

        void loadBanks();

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

        static std::unique_ptr<Dictionary> fromData(const std::vector<std::uint8_t>& data);
        static std::unique_ptr<Dictionary> fromFile(const std::string& fileName);
        static std::unique_ptr<Dictionary> from(libzippp::ZipArchive* zip);
    };
} // namespace yomu
