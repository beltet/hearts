#pragma once

// Pure C++20 card primitives for the Hearts engine.
// This header (and the whole core library) has no Qt dependency so the game
// logic can be tested without a window or a GUI toolkit.

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>

namespace hearts {

enum class Suit : std::uint8_t { Clubs = 0, Diamonds, Hearts, Spades };

enum class Rank : std::uint8_t {
    Two = 2,
    Three,
    Four,
    Five,
    Six,
    Seven,
    Eight,
    Nine,
    Ten,
    Jack,
    Queen,
    King,
    Ace
};

inline constexpr std::array<Suit, 4> kAllSuits{Suit::Clubs, Suit::Diamonds,
                                               Suit::Hearts, Suit::Spades};

inline constexpr std::array<Rank, 13> kAllRanks{
    Rank::Two, Rank::Three, Rank::Four, Rank::Five, Rank::Six, Rank::Seven,
    Rank::Eight, Rank::Nine, Rank::Ten, Rank::Jack, Rank::Queen, Rank::King,
    Rank::Ace};

struct Card {
    Suit suit = Suit::Clubs;
    Rank rank = Rank::Two;

    friend constexpr bool operator==(const Card& a, const Card& b) = default;

    // Penalty points this card carries: 1 per heart, 13 for the queen of spades.
    constexpr int points() const noexcept {
        if (suit == Suit::Hearts) return 1;
        if (suit == Suit::Spades && rank == Rank::Queen) return 13;
        return 0;
    }

    constexpr bool isPointCard() const noexcept { return points() > 0; }
    constexpr bool isQueenOfSpades() const noexcept {
        return suit == Suit::Spades && rank == Rank::Queen;
    }
    constexpr bool isTwoOfClubs() const noexcept {
        return suit == Suit::Clubs && rank == Rank::Two;
    }
};

// Total ordering used for sorting hands: suit order (clubs first), then rank.
constexpr bool operator<(Card a, Card b) noexcept {
    if (a.suit != b.suit) return static_cast<std::uint8_t>(a.suit) < static_cast<std::uint8_t>(b.suit);
    return static_cast<std::uint8_t>(a.rank) < static_cast<std::uint8_t>(b.rank);
}

inline std::string toString(Card c) {
    static constexpr const char* kRankNames[] = {"2", "3", "4", "5", "6", "7", "8",
                                                 "9", "10", "J", "Q", "K", "A"};
    static constexpr const char* kSuitNames[] = {"C", "D", "H", "S"};
    const int r = static_cast<int>(c.rank) - 2;
    const int s = static_cast<int>(c.suit);
    return std::string(kRankNames[r]) + kSuitNames[s];
}

// Highest card of the led suit wins; there is no trump.
inline bool beats(const Card& candidate, const Card& currentBest, Suit ledSuit) noexcept {
    return candidate.suit == ledSuit &&
           static_cast<std::uint8_t>(candidate.rank) > static_cast<std::uint8_t>(currentBest.rank);
}

}  // namespace hearts