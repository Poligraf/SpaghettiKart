// Pandory DX: the game data (mk64.o2r) is made on a PC from the user's own ROM; the device build leaves Torch out.
#include <cstdio>
#include "port/GameExtractor.h"
bool GameExtractor::SelectGameFromUI() {
    fprintf(stderr, "mk64.o2r not found: make it on a PC from your own ROM and put it beside the game (see README.txt)\n");
    return false;
}
std::optional<std::string> GameExtractor::ValidateChecksum() const { return std::nullopt; }
bool GameExtractor::GenerateOTR() const { return false; }
void GameExtractor::GetRoms(std::vector<std::string>&) {}
