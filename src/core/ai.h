#pragma once

// Computer opponents for Hearts.
//
// The AI only uses information a player could reasonably know: its own hand,
// the cards already played (public), whether hearts are broken (public) and
// the number of the current trick. It never looks at hidden hands.

#include "game.h"

#include <array>
#include <random>
#include <vector>

namespace hearts::ai {

// Picks the three cards to pass. Deterministic given the RNG state.
std::array<Card, 3> choosePass(const std::vector<Card>& hand, std::mt19937& rng);

// Picks one legal move for `player`. The game object is used read-only and
// only through its public-information queries. Returns a card that is always
// contained in HeartsGame::legalMoves(player).
Card chooseMove(const HeartsGame& game, int player, std::mt19937& rng);

}  // namespace hearts::ai