// Automated tests for the Hearts game engine.
//
// These tests drive the pure-C++ engine directly; no game window is shown.
// They cover dealing, passing, turn order, follow-suit, first-trick limits,
// heart breaking, trick winners, scoring, moon shots and match end, plus the
// computer players' ability to finish full matches with only legal moves.

#include <QtTest>

#include <algorithm>
#include <climits>

#include "ai.h"
#include "game.h"

using namespace hearts;

namespace {

constexpr int P = HeartsGame::PlayerCount;

// Plays out the passing phase for a freshly dealt hand using the AI for every
// seat. Returns when the phase becomes Playing.
void runAiPasses(HeartsGame& game, std::mt19937& rng) {
    if (game.phase() != Phase::Passing) return;
    for (int p = 0; p < P; ++p) {
        if (!game.canSubmitPass(p)) continue;
        const auto pass = ai::choosePass(game.hand(p), rng);
        Q_UNUSED(game.submitPass(p, pass));
    }
}

// Checks that the legal-move set for the current player obeys every rule that
// can be verified from public information. Called before each play.
void checkLegalMoveInvariants(const HeartsGame& game, int p) {
    const auto& hand = game.hand(p);
    const auto moves = game.legalMoves(p);
    QVERIFY2(!moves.empty(), "a player on turn must have at least one legal move");

    const bool leading = game.currentTrick().empty();
    const Suit led = game.ledSuit();
    const bool hasLedSuit = std::any_of(hand.begin(), hand.end(),
                                        [led](Card c) { return c.suit == led; });
    const bool onlyHearts = std::all_of(hand.begin(), hand.end(),
                                        [](Card c) { return c.suit == Suit::Hearts; });

    for (Card c : moves) {
        // Every legal move comes from the hand.
        QVERIFY(std::find(hand.begin(), hand.end(), c) != hand.end());
        // Follow suit when able.
        if (!leading && hasLedSuit) {
            QVERIFY2(c.suit == led, "must follow the led suit when able");
        }
        // Hearts locked until broken, unless the whole hand is hearts.
        if (c.suit == Suit::Hearts && !game.heartsBroken()) {
            QVERIFY2(onlyHearts, "hearts may not be played before they are broken");
        }
        // First trick: no point card while a harmless alternative exists.
        if (game.trickNumber() == 1) {
            const bool hasHarmless = std::any_of(
                moves.begin(), moves.end(), [](Card c) { return !c.isPointCard(); });
            if (hasHarmless) {
                QVERIFY2(!c.isPointCard(),
                         "point cards are banned on the first trick when an alternative exists");
            }
        }
    }
}

// Plays one complete hand (until HandOver/MatchOver) with the AI for every
// seat, checking invariants on every turn.
void runAiHand(HeartsGame& game, std::mt19937& rng) {
    int guard = 0;
    while (game.phase() == Phase::Playing && ++guard < 1000) {
        const int player = game.currentPlayer();
        QVERIFY2(player >= 0 && player < P, "a valid player must be active during play");
        checkLegalMoveInvariants(game, player);
        const Card card = ai::chooseMove(game, player, rng);
        QVERIFY2(game.isLegalMove(player, card), "AI must choose a legal move");
        QVERIFY2(game.playCard(player, card), "AI move must be accepted");
        if (game.trickComplete()) {
            game.collectTrick();
        }
    }
    QVERIFY2(game.phase() == Phase::HandOver || game.phase() == Phase::MatchOver,
             "a hand must reach a terminal phase");
}

// Plays full matches until one finishes. Returns the number of hands played.
int runAiMatch(HeartsGame& game, std::mt19937& rng, int maxHands = 200) {
    int hands = 0;
    int guard = 0;
    while (game.phase() != Phase::MatchOver && ++guard < maxHands * 50) {
        if (game.phase() == Phase::Passing) {
            runAiPasses(game, rng);
        } else if (game.phase() == Phase::Playing) {
            runAiHand(game, rng);
        } else if (game.phase() == Phase::HandOver) {
            game.continueAfterHandOver();
            ++hands;
        } else {
            break;
        }
    }
    return hands;
}

}  // namespace

class TestCore : public QObject {
    Q_OBJECT

private slots:
    void deckIntegrity();
    void dealDistribution();
    void passCycle();
    void twoOfClubsLeads();
    void legalMovesInvariantsAcrossHands();
    void heartsCanBeLedAfterBreaking();
    void trickWinnerIsHighestOfLedSuit();
    void scoringValues();
    void handPointsSumInvariant();
    void matchEndAndWinners();
    void aiFinishesFullMatch();
    void reproducibility();
    void noCardLostOrDuplicated();
};

void TestCore::deckIntegrity() {
    HeartsGame game(12345);
    std::array<Card, 52> all{};
    int index = 0;
    for (int p = 0; p < P; ++p) {
        for (Card c : game.hand(p)) {
            QVERIFY(index < 52);
            all[index++] = c;
        }
    }
    QCOMPARE(index, 52);
    std::sort(all.begin(), all.end());
    std::array<Card, 52> expected{};
    int i = 0;
    for (Suit s : kAllSuits) {
        for (Rank r : kAllRanks) expected[i++] = Card{s, r};
    }
    std::sort(expected.begin(), expected.end());
    QVERIFY(std::equal(all.begin(), all.end(), expected.begin()));
}

void TestCore::dealDistribution() {
    HeartsGame game(7);
    for (int p = 0; p < P; ++p) {
        QCOMPARE(static_cast<int>(game.hand(p).size()), HeartsGame::HandSize);
    }
    QCOMPARE(game.phase(), Phase::Passing);
}

void TestCore::passCycle() {
    QCOMPARE(HeartsGame::passDirectionForDeal(1), PassDirection::Left);
    QCOMPARE(HeartsGame::passDirectionForDeal(2), PassDirection::Right);
    QCOMPARE(HeartsGame::passDirectionForDeal(3), PassDirection::Across);
    QCOMPARE(HeartsGame::passDirectionForDeal(4), PassDirection::None);
    QCOMPARE(HeartsGame::passDirectionForDeal(5), PassDirection::Left);

    QCOMPARE(HeartsGame::passTarget(0, PassDirection::Left), 1);
    QCOMPARE(HeartsGame::passTarget(1, PassDirection::Left), 2);
    QCOMPARE(HeartsGame::passTarget(3, PassDirection::Left), 0);
    QCOMPARE(HeartsGame::passTarget(0, PassDirection::Right), 3);
    QCOMPARE(HeartsGame::passTarget(1, PassDirection::Right), 0);
    QCOMPARE(HeartsGame::passTarget(0, PassDirection::Across), 2);
    QCOMPARE(HeartsGame::passTarget(2, PassDirection::Across), 0);
}

void TestCore::twoOfClubsLeads() {
    HeartsGame game(99);
    std::mt19937 rng(99);
    runAiPasses(game, rng);
    QCOMPARE(game.phase(), Phase::Playing);
    QCOMPARE(game.trickNumber(), 1);

    const int leader = game.currentPlayer();
    bool holdsTwo = std::any_of(game.hand(leader).begin(), game.hand(leader).end(),
                                [](Card c) { return c.isTwoOfClubs(); });
    QVERIFY2(holdsTwo, "the first leader must hold the two of clubs");

    const auto moves = game.legalMoves(leader);
    QCOMPARE(static_cast<int>(moves.size()), 1);
    QVERIFY(moves.front().isTwoOfClubs());
    QVERIFY(game.playCard(leader, moves.front()));
}

void TestCore::legalMovesInvariantsAcrossHands() {
    // Play several full hands and verify the rule invariants on every turn.
    for (std::uint32_t seed = 1; seed <= 12; ++seed) {
        HeartsGame game(seed);
        std::mt19937 rng(seed);
        runAiPasses(game, rng);
        runAiHand(game, rng);
    }
}

void TestCore::heartsCanBeLedAfterBreaking() {
    // Once a heart has been played, heartsBroken becomes true and hearts may
    // be led. We verify the flag flips during play.
    bool sawBroken = false;
    for (std::uint32_t seed = 20; seed <= 35 && !sawBroken; ++seed) {
        HeartsGame game(seed);
        std::mt19937 rng(seed);
        runAiPasses(game, rng);
        int guard = 0;
        while (game.phase() == Phase::Playing && ++guard < 1000) {
            if (game.heartsBroken()) {
                sawBroken = true;
                break;
            }
            const int p = game.currentPlayer();
            const Card card = ai::chooseMove(game, p, rng);
            QVERIFY(game.isLegalMove(p, card));
            QVERIFY(game.playCard(p, card));
            if (game.trickComplete()) game.collectTrick();
        }
    }
    QVERIFY2(sawBroken, "hearts should be broken during normal play");
}

void TestCore::trickWinnerIsHighestOfLedSuit() {
    HeartsGame game(4242);
    std::mt19937 rng(4242);
    runAiPasses(game, rng);

    int tricksChecked = 0;
    int guard = 0;
    while (game.phase() == Phase::Playing && ++guard < 1000) {
        // Play one trick with the lowest legal card from each player.
        std::vector<TrickPlay> played;
        while (static_cast<int>(played.size()) < P) {
            const int p = game.currentPlayer();
            const auto moves = game.legalMoves(p);
            QVERIFY(!moves.empty());
            Card chosen = moves.front();
            for (Card c : moves) {
                if (static_cast<int>(c.rank) < static_cast<int>(chosen.rank)) chosen = c;
            }
            QVERIFY(game.playCard(p, chosen));
            played.push_back(TrickPlay{p, chosen});
        }
        QVERIFY(game.trickComplete());

        // Independently compute the winner: highest card of the led suit.
        const Suit led = played.front().card.suit;
        int expectedWinner = -1;
        Card best{led, Rank::Two};
        bool haveBest = false;
        for (const TrickPlay& tp : played) {
            if (tp.card.suit != led) continue;
            if (!haveBest || static_cast<int>(tp.card.rank) > static_cast<int>(best.rank)) {
                best = tp.card;
                expectedWinner = tp.player;
                haveBest = true;
            }
        }
        QCOMPARE(game.trickWinner(), expectedWinner);
        ++tricksChecked;
        game.collectTrick();
    }
    QCOMPARE(tricksChecked, HeartsGame::HandSize);
}

void TestCore::scoringValues() {
    const Card heart{Suit::Hearts, Rank::Five};
    const Card queen{Suit::Spades, Rank::Queen};
    const Card clubAce{Suit::Clubs, Rank::Ace};
    const Card diamondKing{Suit::Diamonds, Rank::King};
    QCOMPARE(heart.points(), 1);
    QCOMPARE(queen.points(), 13);
    QCOMPARE(clubAce.points(), 0);
    QCOMPARE(diamondKing.points(), 0);

    int total = 0;
    for (Suit s : kAllSuits) {
        for (Rank r : kAllRanks) total += Card{s, r}.points();
    }
    QCOMPARE(total, 26);
}

void TestCore::handPointsSumInvariant() {
    // After each hand the distributed points must sum to 26, or to 78 when
    // someone shot the moon (0 + 3*26).
    for (std::uint32_t seed = 1; seed <= 30; ++seed) {
        HeartsGame game(seed);
        std::mt19937 rng(seed);
        runAiPasses(game, rng);
        runAiHand(game, rng);

        int sum = 0;
        for (int p = 0; p < P; ++p) sum += game.handPoints(p);
        if (game.moonShooter() >= 0) {
            QCOMPARE(sum, 78);
            QCOMPARE(game.handPoints(game.moonShooter()), 0);
            for (int p = 0; p < P; ++p) {
                if (p != game.moonShooter()) QCOMPARE(game.handPoints(p), 26);
            }
        } else {
            QCOMPARE(sum, 26);
        }
    }
}

void TestCore::matchEndAndWinners() {
    for (std::uint32_t seed = 1; seed <= 8; ++seed) {
        HeartsGame game(seed);
        std::mt19937 rng(seed);
        runAiMatch(game, rng);
        QCOMPARE(game.phase(), Phase::MatchOver);

        bool reached = false;
        for (int p = 0; p < P; ++p) {
            if (game.totalPoints(p) >= HeartsGame::TargetScore) reached = true;
        }
        QVERIFY(reached);

        const auto winners = game.matchWinners();
        QVERIFY(!winners.empty());
        int lowest = INT32_MAX;
        for (int p = 0; p < P; ++p) lowest = std::min(lowest, game.totalPoints(p));
        for (int p : winners) QCOMPARE(game.totalPoints(p), lowest);
        // Every player with the lowest total is a winner (ties shared).
        for (int p = 0; p < P; ++p) {
            if (game.totalPoints(p) == lowest) {
                QVERIFY(std::find(winners.begin(), winners.end(), p) != winners.end());
            }
        }
    }
}

void TestCore::aiFinishesFullMatch() {
    HeartsGame game(20260613);
    std::mt19937 rng(20260613);
    const int hands = runAiMatch(game, rng);
    QCOMPARE(game.phase(), Phase::MatchOver);
    QVERIFY(hands >= 1);
}

void TestCore::reproducibility() {
    auto playSignature = [](std::uint32_t seed) {
        HeartsGame game(seed);
        std::mt19937 rng(seed);
        QString sig;
        int guard = 0;
        while (game.phase() != Phase::MatchOver && ++guard < 2000) {
            if (game.phase() == Phase::Passing) {
                for (int p = 0; p < P; ++p) {
                    if (!game.canSubmitPass(p)) continue;
                    const auto pass = ai::choosePass(game.hand(p), rng);
                    game.submitPass(p, pass);
                }
            } else if (game.phase() == Phase::Playing) {
                const int p = game.currentPlayer();
                const Card card = ai::chooseMove(game, p, rng);
                if (!game.isLegalMove(p, card)) return QString("ILLEGAL");
                game.playCard(p, card);
                sig += toString(card) + ",";
                if (game.trickComplete()) game.collectTrick();
            } else if (game.phase() == Phase::HandOver) {
                game.continueAfterHandOver();
            } else {
                break;
            }
        }
        return sig;
    };
    const QString a = playSignature(777);
    const QString b = playSignature(777);
    const QString c = playSignature(778);
    QVERIFY(!a.isEmpty());
    QVERIFY(a != "ILLEGAL");
    QVERIFY(b != "ILLEGAL");
    QVERIFY(c != "ILLEGAL");
    QCOMPARE(a, b);
    QVERIFY(a != c);
}

void TestCore::noCardLostOrDuplicated() {
    // Across many hands, the 52 cards are always conserved: at the start of
    // each hand the four hands hold 52 distinct cards, and after passing the
    // total is still 52.
    for (std::uint32_t seed = 200; seed < 215; ++seed) {
        HeartsGame game(seed);
        std::mt19937 rng(seed);

        auto countDistinct = [&game]() {
            std::vector<Card> all;
            for (int p = 0; p < P; ++p) {
                for (Card c : game.hand(p)) all.push_back(c);
            }
            std::sort(all.begin(), all.end());
            const bool distinct =
                std::unique(all.begin(), all.end()) == all.end();
            return std::make_pair(static_cast<int>(all.size()), distinct);
        };

        auto [beforeCount, beforeDistinct] = countDistinct();
        QCOMPARE(beforeCount, 52);
        QVERIFY(beforeDistinct);

        runAiPasses(game, rng);
        auto [afterCount, afterDistinct] = countDistinct();
        QCOMPARE(afterCount, 52);
        QVERIFY(afterDistinct);
    }
}

QTEST_MAIN(TestCore)
#include "test_core.moc"