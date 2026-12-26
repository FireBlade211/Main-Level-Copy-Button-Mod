#include <Geode/Geode.hpp>
#include <Geode/cocos/support/zip_support/ZipUtils.h>

#include <optional>
#include <string>
#include <string_view>
#include <cstdlib>

using namespace geode::prelude;

inline bool convertGoldCoins(GJGameLevel* original, GJGameLevel* copy) {
    if (!original || !copy || original == copy)
        return false;

    constexpr std::string_view GoldCoinID = "142";
    constexpr std::string_view UserCoinID = "1329";

    struct PropertyRange {
        size_t start;
        size_t length;
    };

    // Decode Base64 + GZIP into the actual level string.
    auto decodeLevel = [](std::string const& encoded) -> std::optional<std::string> {
        auto compressed = LevelTools::base64DecodeString(encoded);

        if (compressed.empty())
            return std::nullopt;

        unsigned char* decompressed = nullptr;

        auto size = cocos2d::ZipUtils::ccInflateMemory(
            reinterpret_cast<unsigned char*>(compressed.data()),
            static_cast<unsigned int>(compressed.size()),
            &decompressed
        );

        if (size <= 0 || !decompressed) {
            free(decompressed);
            return std::nullopt;
        }

        std::string result(
            reinterpret_cast<char*>(decompressed),
            static_cast<size_t>(size)
        );

        free(decompressed);
        return result;
    };

    // Encode the actual level string into GZIP + Base64.
    auto encodeLevel = [](std::string const& data) -> std::optional<std::string> {
        unsigned char* compressed = nullptr;

        auto size = cocos2d::ZipUtils::ccDeflateMemory(
            reinterpret_cast<unsigned char*>(const_cast<char*>(data.data())),
            static_cast<unsigned int>(data.size()),
            &compressed,
            0
        );

        if (size <= 0 || !compressed) {
            delete[] compressed;
            return std::nullopt;
        }

        std::string compressedData(
            reinterpret_cast<char*>(compressed),
            static_cast<size_t>(size)
        );

        delete[] compressed;

        return std::string(LevelTools::base64EncodeString(compressedData));
    };

    // Find the value belonging to property 1 (object ID).
    auto findObjectID = [](std::string_view object)
        -> std::optional<PropertyRange>
    {
        size_t pos = 0;

        while (pos < object.size()) {
            auto keyEnd = object.find(',', pos);

            if (keyEnd == std::string_view::npos)
                break;

            auto valueStart = keyEnd + 1;
            auto valueEnd = object.find(',', valueStart);

            if (valueEnd == std::string_view::npos)
                valueEnd = object.size();

            if (object.substr(pos, keyEnd - pos) == "1") {
                return PropertyRange {
                    valueStart,
                    valueEnd - valueStart
                };
            }

            pos = valueEnd + 1;
        }

        return std::nullopt;
    };

    // Decode both levels.
    auto originalDecoded = decodeLevel(std::string(original->m_levelString));
    auto copyDecoded = decodeLevel(std::string(copy->m_levelString));

    if (!originalDecoded || !copyDecoded) {
        FLAlertLayer::create(
            "Error",
            "Failed to decompress level data!",
            "OK"
        )->show();
        return false;
    }

    auto const& originalData = *originalDecoded;
    auto const& copyData = *copyDecoded;

    std::string result;
    size_t objectCount = 0;

    // Append an object, optionally converting its ID.
    auto appendObject = [&](std::string_view object, bool convert) {
        if (object.empty())
            return;

        std::string converted(object);

        if (convert) {
            auto id = findObjectID(converted);

            if (id) {
                converted.replace(
                    id->start,
                    id->length,
                    UserCoinID
                );
            }
        }

        if (objectCount++ > 0)
            result += ';';

        result += converted;
    };

    auto processObjects = [&](std::string_view data, bool convertCoins) {
        size_t start = 0;

        while (start < data.size()) {
            auto end = data.find(';', start);

            if (end == std::string_view::npos)
                end = data.size();

            auto object = data.substr(start, end - start);
            auto id = findObjectID(object);

            bool isGoldCoin = id &&
                object.substr(id->start, id->length) == GoldCoinID;

            if (convertCoins) {
                if (isGoldCoin)
                    appendObject(object, true);
            }
            else {
                if (!isGoldCoin)
                    appendObject(object, false);
            }

            if (end == data.size())
                break;

            start = end + 1;
        }
    };

    // Retain everything except existing gold coins.
    processObjects(copyData, false);

    // Recreate original gold coins as user coins.
    processObjects(originalData, true);

    if (!result.empty() &&
        (copyData.ends_with(';') || originalData.ends_with(';')))
    {
        result += ';';
    }

    // Recompress and encode the resulting level.
    auto encoded = encodeLevel(result);

    if (!encoded) {
        FLAlertLayer::create(
            "Error",
            "Failed to compress level data!",
            "OK"
        )->show();
        return false;
    }

    copy->m_levelString = encoded->c_str();
    return true;
}
