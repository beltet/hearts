#include "game.h"

#include <algorithm>
#include <numeric>

namespace hearts {
namespace {

// Builds a fresh 52-card deck: every card exactly once.
std::array<Card, 52> makeDeck() {
    std::array<Card, 52> deck{};
    std::size_t i = 0;
    for (Suit s : kAllSuits) {
        for (Rank r : kAllRanks) {
            deck[i++] = Card{s, r};
        }
    }
    return deck;
}

bool handContains(const std::vector<Card>& hand, Card c) {
    return std::find(hand.begin(), hand.end(), c) != hand.end();
}

bool handIsAllHearts(const std::vector<Card>& hand) {
    return std::all_of(hand.begin(), hand.end(),
                       [](Card c) { return c.suit == Suit::Hearts; });
}

bool handHasSuit(const std::vector<Card>& hand, Suit s) {
    return std::any_of(hand.begin(), hand.end(),
                       [s](Card c) { return c.suit == s; });
}

}  // namespace

void HeartsGame::newMatch(std::uint32_t seed) {
    seed_ = seed;
    rng_.seed(seed);
    totalPoints_.fill(0);
    dealNumber_ = 0;
    moonShooter_ = -1;
    dealNextHand();
}

void HeartsGame::continueAfterHandOver() {
    if (phase_ != Phase::HandOver) return;
    dealNextHand();
}

void HeartsGame::dealNextHand() {
    ++dealNumber_;

    auto deck = makeDeck();
    std::shuffle(deck.begin(), deck.end(), rng_);
    for (int p = 0; p < PlayerCount; ++p) {
        auto it = deck.begin() + p * HandSize;
        hands_[p].assign(it, it + HandSize);
        std::sort(hands_[p].begin(), hands_[p].end());
    }

    passSubmitted_.fill(false);
    passedCards_ = {};
    handPoints_.fill(0);
    heartsBroken_ = false;
    trickNumber_ = 1;
    trick_.clear();
    trickComplete_ = false;
    trickWinner_ = -1;
    moonShooter_ = -1;

    if (passDirection() == PassDirection::None) {
        beginPlay();
    } else {
        phase_ = Phase::Passing;
        // The human always chooses first; the controller drives the computers.
        currentPlayer_ = 0;
    }
}

void HeartsGame::exchangePasses() {
    const PassDirection dir = passDirection();
    if (dir == PassDirection::None) {
        beginPlay();
        return;
    }

    // Collect everything first: no player sees the incoming cards before all
    // choices are final.
    std::array<std::vector<Card>, PlayerCount> received;
    for (int p = 0; p < PlayerCount; ++p) {
        const int target = passTarget(p, dir);
        for (Card c : passedCards_[p]) {
            received[target].push_back(c);
        }
    }
    for (int p = 0; p < PlayerCount; ++p) {
        for (Card c : passedCards_[p]) {
            auto& hand = hands_[p];
            hand.erase(std::remove(hand.begin(), hand.end(), c), hand.end());
        }
        for (Card c : received[p]) {
            hands_[p].push_back(c);
        }
        std::sort(hands_[p].begin(), hands_[p].end());
    }
    beginPlay();
}

void HeartsGame::beginPlay() {
    phase_ = Phase::Playing;
    // The player holding the two of clubs leads the first trick of the hand.
    int leader = 0;
    for (int p = 0; p < PlayerCount; ++p) {
        if (handContains(hands_[p], Card{Suit::Clubs, Rank::Two})) {
            leader = p;
            break;
        }
    }
    currentPlayer_ = leader;
}

bool HeartsGame::submitPass(int p, const std::array<Card, 3>& cards) {
    if (!canSubmitPass(p)) return false;
    if (p < 0 || p >= PlayerCount) return false;

    // The three cards must be distinct and come from the player's hand.
    for (std::size_t i = 0; i < cards.size(); ++i) {
        if (!handContains(hands_[p], cards[i])) return false;
        for (std::size_t j = i + 1; j < cards.size(); ++j) {
            if (cards[i] == cards[j]) return false;
        }
    }

    passedCards_[p] = cards;
    passSubmitted_[p] = true;

    if (passesComplete()) {
        exchangePasses();
    }
    return true;
}

std::vector<Card> HeartsGame::legalMoves(int p) const {
    std::vector<Card> moves;
    if (phase_ != Phase::Playing || p != currentPlayer_) return moves;

    const auto& hand = hands_[p];
    const bool leading = trick_.empty();
    const Suit led = trick_.empty() ? Suit::Clubs : trick_.front().card.suit;
    const bool mustFollow = !leading && handHasSuit(hand, led);
    const bool onlyHearts = handIsAllHearts(hand);
    const bool firstTrick = trickNumber_ == 1;

    for (Card c : hand) {
        // Must follow the led suit when able.
        if (mustFollow && c.suit != led) continue;
        // First trick: the two of clubs must be led by its holder.
        if (leading && firstTrick && !c.isTwoOfClubs()) continue;
        // Hearts stay locked until broken, unless the whole hand is hearts.
        if (c.suit == Suit::Hearts && !heartsBroken_ && !onlyHearts) continue;
        moves.push_back(c);
    }

    // First trick: point cards (hearts, queen of spades) may not be played
    // unless the player has no other legal option.
    if (firstTrick && !moves.empty()) {
        const bool hasNonPoint = std::any_of(
            moves.begin(), moves.end(), [](Card c) { return !c.isPointCard(); });
        if (hasNonPoint) {
            moves.erase(std::remove_if(moves.begin(), moves.end(),
                                       [](Card c) { return c.isPointCard(); }),
                        moves.end());
        }
    }
    return moves;
}

bool HeartsGame::isLegalMove(int p, Card c) const {
    const auto moves = legalMoves(p);
    return std::find(moves.begin(), moves.end(), c) != moves.end();
}

IllegalReason HeartsGame::illegalReason(int p, Card c) const {
    if (phase_ != Phase::Playing) return IllegalReason::WrongPhase;
    if (p != currentPlayer_) return IllegalReason::NotYourTurn;
    if (!handContains(hands_[p], c)) return IllegalReason::NotInHand;

    const auto& hand = hands_[p];
    const bool leading = trick_.empty();
    const Suit led = trick_.empty() ? Suit::Clubs : trick_.front().card.suit;
    const bool firstTrick = trickNumber_ == 1;

    if (leading && firstTrick && !c.isTwoOfClubs()) return IllegalReason::MustPlayTwoOfClubs;
    if (!leading && handHasSuit(hand, led) && c.suit != led) return IllegalReason::MustFollowSuit;
    if (c.suit == Suit::Hearts && !heartsBroken_ && !handIsAllHearts(hand)) {
        return IllegalReason::HeartsNotBroken;
    }
    // First-trick point-card rule, checked against the other legal options.
    if (firstTrick) {
        bool hasNonPointAlternative = false;
        for (Card other : hand) {
            if (other == c) continue;
            if (other.isPointCard()) continue;
            // other must itself be playable to count as an alternative
            if (!leading && handHasSuit(hand, led) && other.suit != led) continue;
            if (other.suit == Suit::Hearts && !heartsBroken_ && !handIsAllHearts(hand)) continue;
            hasNonPointAlternative = true;
            break;
        }
        if (c.isPointCard() && hasNonPointAlternative) return IllegalReason::FirstTrickPointCard;
    }
    return IllegalReason::None;
}

bool HeartsGame::playCard(int p, Card c) {
    if (phase_ != Phase::Playing || p != currentPlayer_) return false;
    if (!isLegalMove(p, c)) return false;

    auto& hand = hands_[p];
    hand.erase(std::remove(hand.begin(), hand.end(), c), hand.end());
    trick_.push_back(TrickPlay{p, c});

    if (c.suit == Suit::Hearts) heartsBroken_ = true;

    if (trick_.size() == static_cast<std::size_t>(PlayerCount)) {
        // Resolve the trick: highest card of the led suit wins.
        const Suit led = trick_.front().card.suit;
        int winner = trick_.front().player;
        Card best = trick_.front().card;
        for (std::size_t i = 1; i < trick_.size(); ++i) {
            if (beats(trick_[i].card, best, led)) {
                best = trick_[i].card;
                winner = trick_[i].player;
            }
        }
        trickWinner_ = winner;
        trickComplete_ = true;
        for (const TrickPlay& tp : trick_) {
            handPoints_[winner] += tp.card.points();
        }
    } else {
        // Advance to the next seat within the trick; the leader is set by
        // collectTrick() once the trick is resolved.
        currentPlayer_ = (currentPlayer_ + 1) % PlayerCount;
    }
    return true;
}

void HeartsGame::collectTrick() {
    if (phase_ != Phase::Playing || !trickComplete_) return;

    const int winner = trickWinner_;
    if (hands_[winner].empty()) {
        finalizeHand();
        return;
    }

    trick_.clear();
    trickComplete_ = false;
    trickWinner_ = -1;
    ++trickNumber_;
    currentPlayer_ = winner;
}

void HeartsGame::finalizeHand() {
    // Shooting the moon: taking all 26 points gives the shooter 0 and everyone
    // else 26 for this deal.
    moonShooter_ = -1;
    for (int p = 0; p < PlayerCount; ++p) {
        if (handPoints_[p] == TotalTrickPoints) {
            moonShooter_ = p;
            break;
        }
    }
    if (moonShooter_ >= 0) {
        handPoints_[moonShooter_] = 0;
        for (int p = 0; p < PlayerCount; ++p) {
            if (p != moonShooter_) handPoints_[p] += TotalTrickPoints;
        }
    }

    for (int p = 0; p < PlayerCount; ++p) {
        totalPoints_[p] += handPoints_[p];
    }

    bool matchOver = false;
    for (int p = 0; p < PlayerCount; ++p) {
        if (totalPoints_[p] >= TargetScore) {
            matchOver = true;
            break;
        }
    }
    phase_ = matchOver ? Phase::MatchOver : Phase::HandOver;
    currentPlayer_ = -1;
}

std::vector<int> HeartsGame::matchWinners() const {
    std::vector<int> winners;
    if (phase_ != Phase::MatchOver) return winners;
    int lowest = totalPoints_[0];
    for (int p = 1; p < PlayerCount; ++p) {
        lowest = std::min(lowest, totalPoints_[p]);
    }
    for (int p = 0; p < PlayerCount; ++p) {
        if (totalPoints_[p] == lowest) winners.push_back(p);
    }
    return winners;
}

}  // namespace hearts