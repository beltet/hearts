#pragma once

// Hearts game engine: dealing, passing, trick play, scoring and match end.
// Pure C++20, no Qt. The UI and the tests both drive this class.

#include "card.h"

#include <array>
#include <cstdint>
#include <random>
#include <vector>

namespace hearts {

enum class PassDirection { Left, Right, Across, None };

enum class Phase {
    Passing,    // players are choosing the three cards they pass
    Playing,    // tricks are being played
    HandOver,   // the deal is finished, scores are shown, waiting for the next deal
    MatchOver   // at least one player reached the target score
};

struct TrickPlay {
    int player = 0;
    Card card{};
};

// Why a candidate move is illegal (used for user feedback).
enum class IllegalReason {
    None,
    NotYourTurn,
    WrongPhase,
    NotInHand,
    MustPlayTwoOfClubs,
    MustFollowSuit,
    HeartsNotBroken,
    FirstTrickPointCard
};

class HeartsGame {
public:
    static constexpr int PlayerCount = 4;
    static constexpr int HandSize = 13;
    static constexpr int TargetScore = 100;
    static constexpr int TotalTrickPoints = 26;  // 13 hearts + queen of spades

    HeartsGame() { newMatch(1); }
    explicit HeartsGame(std::uint32_t seed) { newMatch(seed); }

    // --- Match lifecycle -------------------------------------------------
    // Starts a brand new match: totals reset, deal 1 is dealt.
    void newMatch(std::uint32_t seed);
    // Deals the next hand. Only valid in Phase::HandOver.
    void continueAfterHandOver();

    // --- State queries ---------------------------------------------------
    Phase phase() const { return phase_; }
    int dealNumber() const { return dealNumber_; }  // 1-based within the match
    PassDirection passDirection() const { return passDirectionForDeal(dealNumber_); }
    int dealer() const { return (dealNumber_ - 1) % PlayerCount; }
    int currentPlayer() const { return currentPlayer_; }  // -1 when nobody is active
    bool heartsBroken() const { return heartsBroken_; }
    int trickNumber() const { return trickNumber_; }  // 1-based within the hand
    const std::array<std::vector<Card>, PlayerCount>& hands() const { return hands_; }
    const std::vector<Card>& hand(int p) const { return hands_[p]; }
    std::uint32_t seed() const { return seed_; }

    // --- Passing ---------------------------------------------------------
    bool canSubmitPass(int p) const {
        return phase_ == Phase::Passing && !passSubmitted_[p];
    }
    bool passesComplete() const {
        bool all = true;
        for (bool b : passSubmitted_) all = all && b;
        return all;
    }
    const std::array<bool, PlayerCount>& passSubmitted() const { return passSubmitted_; }
    // Validates and records the pass. Returns false when invalid or already submitted.
    bool submitPass(int p, const std::array<Card, 3>& cards);

    // --- Playing ---------------------------------------------------------
    // All cards the player may legally play right now.
    std::vector<Card> legalMoves(int p) const;
    bool isLegalMove(int p, Card c) const;
    IllegalReason illegalReason(int p, Card c) const;
    // Plays the card. Returns false (state unchanged) when illegal.
    bool playCard(int p, Card c);

    const std::vector<TrickPlay>& currentTrick() const { return trick_; }
    bool trickComplete() const { return trickComplete_; }
    int trickWinner() const { return trickWinner_; }  // valid while trickComplete()
    // Suit that was led to the current trick; clubs when no trick is in progress.
    Suit ledSuit() const {
        return trick_.empty() ? Suit::Clubs : trick_.front().card.suit;
    }
    bool trickInProgress() const { return !trick_.empty() && !trickComplete_; }

    // Clears a completed trick and advances the game (next leader or hand end).
    // Only valid when trickComplete() is true and phase is Playing.
    void collectTrick();

    // --- Scoring ---------------------------------------------------------
    int handPoints(int p) const { return handPoints_[p]; }   // points taken this deal
    int totalPoints(int p) const { return totalPoints_[p]; } // match total
    int moonShooter() const { return moonShooter_; }         // -1 while unknown/none
    // Indices of the players with the lowest total; valid in Phase::MatchOver.
    std::vector<int> matchWinners() const;

    // Seat model: 0 = human (bottom), 1 = left, 2 = across, 3 = right.
    // "Left" means the next seat in play order (p + 1) % 4.
    static int passTarget(int p, PassDirection dir) {
        switch (dir) {
            case PassDirection::Left: return (p + 1) % PlayerCount;
            case PassDirection::Right: return (p + 3) % PlayerCount;
            case PassDirection::Across: return (p + 2) % PlayerCount;
            case PassDirection::None: return p;
        }
        return p;
    }

    static PassDirection passDirectionForDeal(int dealNumber) {
        switch (((dealNumber - 1) % 4 + 4) % 4) {
            case 0: return PassDirection::Left;
            case 1: return PassDirection::Right;
            case 2: return PassDirection::Across;
            default: return PassDirection::None;
        }
    }

private:
    void dealNextHand();
    void exchangePasses();
    void beginPlay();
    void finalizeHand();

    std::mt19937 rng_;
    std::uint32_t seed_ = 0;
    Phase phase_ = Phase::Passing;
    int dealNumber_ = 0;  // 0 before the first deal
    std::array<std::vector<Card>, PlayerCount> hands_;
    std::array<bool, PlayerCount> passSubmitted_{};
    std::array<std::array<Card, 3>, PlayerCount> passedCards_{};
    int currentPlayer_ = -1;
    bool heartsBroken_ = false;
    int trickNumber_ = 0;
    std::vector<TrickPlay> trick_;
    bool trickComplete_ = false;
    int trickWinner_ = -1;
    std::array<int, PlayerCount> handPoints_{};
    std::array<int, PlayerCount> totalPoints_{};
    int moonShooter_ = -1;
};

}  // namespace hearts