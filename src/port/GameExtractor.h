#pragma once

#ifdef PANDORY
#include <optional>
#include <string>
#else
#include "Companion.h"
#endif
#include <filesystem>
#include <vector>
#include <cstdint>

class GameExtractor {
public:
    static bool GenAssetFile();
    std::optional<std::string> ValidateChecksum() const;
    bool SelectGameFromUI();
    void GetRoms(std::vector<std::string>& roms);
    bool GenerateOTR() const;
private:
    std::filesystem::path mGamePath;
    std::vector<uint8_t> mGameData;
};
