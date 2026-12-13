#pragma once

// The Hearts table: a custom-painted widget that renders the felt, the four
// hands, the current trick and all interactive feedback. It is a pure view over
// the engine: it reads a HeartsGame and emits signals when the human acts.
//
// Seat model (matches the engine): 0 = human (bottom), 1 = left, 2 = across
// (top), 3 = right.

#include "card.h"
#include "game.h"

#include <QPoint>
#include <QPointF>
#include <QRect>
#include <QVector>
#include <QWidget>
#include <array>

namespace ui {

class GameBoard : public QWidget {
    Q_OBJECT

public:
    explicit GameBoard(QWidget* parent = nullptr);

    // The board reads this game; it never modifies it. May be nullptr.
    void setGame(hearts::HeartsGame* game);
    hearts::HeartsGame* game() const { return game_; }

    // Zoom levels are indices into a fixed set of scale factors.
    static constexpr int ZoomCount = 5;
    void setZoomIndex(int index);
    int zoomIndex() const { return zoomIndex_; }
    static double zoomScale(int index);

    void setBackStyle(int style);
    int backStyle() const { return backStyle_; }

    // Clears any pending pass selection (e.g. when a new deal starts).
    void clearSelection();

    // True while the human is choosing cards to pass.
    bool isPassing() const;
    // True when it is the human's turn to play a card.
    bool isHumanTurnToPlay() const;

signals:
    // The human clicked a card while it was their turn to play.
    void humanCardClicked(hearts::Card card);
    // The human confirmed exactly three cards to pass.
    void passConfirmed(std::array<hearts::Card, 3> cards);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    QSize sizeHint() const override;

private:
    // Everything the painter and the hit-tester need, derived from the current
    // widget size, the zoom level and the game state.
    struct BoardGeom {
        qreal cardW = 0;        // human / trick card width
        qreal cardH = 0;
        qreal oppCardW = 0;     // opponents' face-down card width
        qreal oppCardH = 0;
        QPointF trickCenter;
        QVector<QRect> humanRects;  // one per card in the human hand, in order
    };
    BoardGeom geometry() const;

    void drawTable(QPainter& p);
    void drawOpponentHand(QPainter& p, int seat, const BoardGeom& g);
    void drawTrick(QPainter& p, const BoardGeom& g);
    void drawHumanHand(QPainter& p, const BoardGeom& g);
    void drawSeatLabels(QPainter& p, const BoardGeom& g);
    void drawOverlayText(QPainter& p);

    hearts::HeartsGame* game_ = nullptr;
    int zoomIndex_ = 0;
    int backStyle_ = 0;
    QPoint hoverPos_ = QPoint(-1, -1);
    bool hasHover_ = false;
    // Cards selected for passing (only meaningful in the passing phase).
    QVector<hearts::Card> selection_;
};

}  // namespace ui