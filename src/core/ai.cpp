#include "ai.h"

#include <algorithm>
#include <cstdint>
#include <limits>

namespace hearts::ai {
namespace {

int rankValue(Card c) { return static_cast<int>(c.rank); }

// Picks uniformly at random among the cards with the lowest score. Using the
// seeded RNG keeps the AI reproducible for a given seed while still varying
// among equally good options.
template <typename ScoreFn>
Card pickLowestScore(const std::vector<Card>& cards, ScoreFn score, std::mt19937& rng) {
    int best = std::numeric_limits<int>::max();
    for (Card c : cards) best = std::min(best, score(c));
    std::vector<Card> tied;
    for (Card c : cards) {
        if (score(c) == best) tied.push_back(c);
    }
    if (tied.size() <= 1) return tied.empty() ? cards.front() : tied.front();
    std::uniform_int_distribution<std::size_t> dist(0, tied.size() - 1);
    return tied[dist(rng)];
}

// How dangerous a card is to keep in your hand. Used for the pass decision:
// the three most dangerous cards are passed on. The queen of spades is the
// worst card to keep, so it is usually passed.
int keepDanger(Card c) {
    if (c.isQueenOfSpades()) return 1000;
    if (c.suit == Suit::Spades) {
        switch (c.rank) {
            case Rank::Ace: return 60;
            case Rank::King: return 45;
            case Rank::Jack: return 25;
            default: return static_cast<int>(c.rank) * 2;
        }
    }
    if (c.suit == Suit::Hearts) {
        switch (c.rank) {
            case Rank::Ace: return 14;
            case Rank::King: return 12;
            case Rank::Queen: return 10;
            default: return static_cast<int>(c.rank);
        }
    }
    return static_cast<int>(c.rank);
}

// Score for leading a card; lower is better.
int leadScore(Card c, bool onlyHeartsOrPenalty) {
    if (c.isQueenOfSpades()) return 10000;  // never lead the black lady unless forced
    if (c.suit == Suit::Hearts) {
        // Avoid leading hearts; only do so when there is effectively nothing else.
        return onlyHeartsOrPenalty ? 200 + rankValue(c) : 5000 + rankValue(c);
    }
    int base = rankValue(c) * 2;
    if (c.suit == Suit::Spades) base += 1;  // slightly prefer clubs/diamonds over spades
    return base;
}

// Score for a discard when void in the led suit; lower is played first.
// A discard can never give the discarder points (the trick winner takes them),
// so penalty cards are safest to dump rather than to keep and be forced onto.
int discardScore(Card c, bool heartsBroken) {
    if (c.isQueenOfSpades()) return -100;  // dump the black lady while void
    if (c.suit == Suit::Hearts) return heartsBroken ? rankValue(c) : 400 + rankValue(c);
    if (c.suit == Suit::Spades) return 50 + rankValue(c);
    return 100 + rankValue(c);  // clubs/diamonds: safe to keep, dump last
}

}  // namespace

std::array<Card, 3> choosePass(const std::vector<Card>& hand, std::mt19937& rng) {
    std::vector<Card> sorted = hand;
    // Add a little randomness before sorting so equal-danger cards vary.
    std::shuffle(sorted.begin(), sorted.end(), rng);
    std::stable_sort(sorted.begin(), sorted.end(), [](Card a, Card b) {
        return keepDanger(a) > keepDanger(b);
    });

    std::array<Card, 3> pass{};
    const std::size_t n = std::min<std::size_t>(3, sorted.size());
    for (std::size_t i = 0; i < n; ++i) {
        pass[i] = sorted[i];
    }
    return pass;
}

Card chooseMove(const HeartsGame& game, int player, std::mt19937& rng) {
    std::vector<Card> moves = game.legalMoves(player);
    if (moves.empty()) {
        // Defensive fallback; legalMoves is never empty during a normal turn.
        return game.hand(player).front();
    }
    if (moves.size() == 1) return moves.front();

    const auto& hand = game.hand(player);
    const bool heartsBroken = game.heartsBroken();
    const auto& trick = game.currentTrick();

    if (trick.empty()) {
        // Leading: is the hand only hearts (or hearts plus penalty cards)?
        bool onlyHeartsOrPenalty = true;
        for (Card c : hand) {
            if (!c.isPointCard() && c.suit != Suit::Hearts) {
                onlyHeartsOrPenalty = false;
                break;
            }
        }
        return pickLowestScore(
            moves, [onlyHeartsOrPenalty](Card c) { return leadScore(c, onlyHeartsOrPenalty); }, rng);
    }

    // Following a trick.
    const Suit led = trick.front().card.suit;
    const bool hasLedSuit = std::any_of(
        hand.begin(), hand.end(), [led](Card c) { return c.suit == led; });

    // The AI avoids taking point tricks: winning a trick hands its points to
    // the winner, so the goal is to duck and let an opponent collect them.
    // (Shooting the moon is not attempted.)

    if (hasLedSuit) {
        // Must follow suit. Play the lowest card of the led suit to duck; if
        // even that is the highest, the trick is won unavoidably.
        return pickLowestScore(moves, [led](Card c) {
            return c.suit == led ? rankValue(c) : 1000 + rankValue(c);
        }, rng);
    }

    // Void in the led suit: discard. Dump penalty cards (especially the queen
    // of spades) since a discard cannot cost the discarder any points.
    return pickLowestScore(moves, [heartsBroken](Card c) { return discardScore(c, heartsBroken); }, rng);
}

}  // namespace hearts::ai