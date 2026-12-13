// Implementation of the Hearts table view. See gameboard.h.

#include "gameboard.h"

#include "cardpainter.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QRadialGradient>
#include <QtMath>

#include <algorithm>
#include <cmath>

namespace ui {

using hearts::Card;
using hearts::HeartsGame;
using hearts::Phase;
using hearts::Suit;

namespace {

constexpr double kZoomScales[GameBoard::ZoomCount] = {1.0, 1.5, 2.0, 2.5, 3.0};

constexpr double kPi = 3.14159265358979323846;

constexpr QColor kFelt(18, 92, 54);
constexpr QColor kFeltDark(12, 66, 40);
constexpr QColor kRail(92, 64, 40);
constexpr QColor kLabel(235, 235, 225);

// Seat name shown next to each hand. Translated by the caller via tr().
const char* kSeatKey[4] = {"you", "left", "across", "right"};

}  // namespace

GameBoard::GameBoard(QWidget* parent) : QWidget(parent) {
    setMouseTracking(true);  // enable hover highlighting
    setMinimumSize(560, 460);
    setAttribute(Qt::WA_OpaquePaintEvent, true);
    QPalette pal = palette();
    pal.setColor(QPalette::Window, kFelt);
    setPalette(pal);
    setAutoFillBackground(true);
}

void GameBoard::setGame(HeartsGame* game) {
    game_ = game;
    clearSelection();
    update();
}

void GameBoard::setZoomIndex(int index) {
    zoomIndex_ = qBound(0, index, GameBoard::ZoomCount - 1);
    update();
}

double GameBoard::zoomScale(int index) {
    return kZoomScales[qBound(0, index, GameBoard::ZoomCount - 1)];
}

void GameBoard::setBackStyle(int style) {
    backStyle_ = ((style % CardPainter::BackStyleCount) + CardPainter::BackStyleCount)
                 % CardPainter::BackStyleCount;
    update();
}

void GameBoard::clearSelection() {
    selection_.clear();
    update();
}

bool GameBoard::isPassing() const {
    return game_ && game_->phase() == Phase::Passing && game_->canSubmitPass(0);
}

bool GameBoard::isHumanTurnToPlay() const {
    return game_ && game_->phase() == Phase::Playing && game_->currentPlayer() == 0;
}

GameBoard::BoardGeom GameBoard::geometry() const {
    BoardGeom g;
    const double scale = zoomScale(zoomIndex_);
    g.cardW = CardPainter::BaseWidth * scale;
    g.cardH = CardPainter::BaseHeight * scale;
    g.oppCardW = g.cardW * 0.62;
    g.oppCardH = g.cardH * 0.62;
    g.trickCenter = QPointF(width() / 2.0, height() * 0.44);

    const int n = game_ ? static_cast<int>(game_->hand(0).size()) : 0;
    const qreal sideMargin = g.cardW * 0.55;
    const qreal bottomMargin = g.cardH * 0.10;
    const qreal availW = width() - 2 * sideMargin;
    qreal spacing = 0;
    if (n > 1) {
        spacing = (availW - g.cardW) / (n - 1);
        // Keep the fan readable: never tighter than ~18% of a card, never wider
        // than 62% of a card.
        spacing = qBound(g.cardW * 0.18, spacing, g.cardW * 0.62);
    }
    const qreal fanW = g.cardW + spacing * (n > 0 ? n - 1 : 0);
    const qreal startX = (width() - fanW) / 2.0;
    const qreal baseY = height() - g.cardH - bottomMargin;
    const qreal arcLift = g.cardH * 0.05;

    g.humanRects.clear();
    g.humanRects.reserve(n);
    for (int i = 0; i < n; ++i) {
        const qreal t = (n > 1) ? static_cast<qreal>(i) / (n - 1) : 0.5;
        const qreal lift = arcLift * qSin(kPi * t);
        const bool selected = isPassing() &&
                              std::find(selection_.begin(), selection_.end(),
                                        game_->hand(0)[i]) != selection_.end();
        const qreal selLift = selected ? g.cardH * 0.16 : 0.0;
        const QRectF r(startX + i * spacing, baseY - lift - selLift, g.cardW, g.cardH);
        g.humanRects.push_back(r.toRect());
    }
    return g;
}

void GameBoard::drawTable(QPainter& p) {
    const QRectF full(0, 0, width(), height());
    QRadialGradient grad(full.center(), qMax(width(), height()) * 0.72);
    grad.setColorAt(0.0, kFelt);
    grad.setColorAt(1.0, kFeltDark);
    p.fillRect(full, grad);
    // Wooden rail around the edge for the classic table look.
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(kRail, 6));
    p.drawRoundedRect(full.adjusted(3, 3, -3, -3), 12, 12);
    p.setPen(QPen(QColor(0, 0, 0, 90), 1));
    p.drawRoundedRect(full.adjusted(6.5, 6.5, -6.5, -6.5), 10, 10);
}

void GameBoard::drawOpponentHand(QPainter& p, int seat, const BoardGeom& g) {
    if (!game_) return;
    const int n = static_cast<int>(game_->hand(seat).size());
    if (n == 0) return;
    const qreal cw = g.oppCardW;
    const qreal ch = g.oppCardH;

    if (seat == 2) {
        // Across: a horizontal fan along the top edge.
        qreal spacing = 0;
        if (n > 1) {
            spacing = (width() * 0.55 - cw) / (n - 1);
            spacing = qBound(cw * 0.20, spacing, cw * 0.55);
        }
        const qreal fanW = cw + spacing * (n - 1);
        const qreal startX = (width() - fanW) / 2.0;
        const qreal y = g.cardH * 0.06 + 8;
        for (int i = 0; i < n; ++i) {
            QRectF r(startX + i * spacing, y, cw, ch);
            CardPainter::paintCard(p, game_->hand(seat)[i], r.toRect(), false, backStyle_, true);
        }
    } else {
        // Left / Right: a vertical fan hugging the side edge.
        qreal spacing = 0;
        if (n > 1) {
            spacing = (height() * 0.52 - ch) / (n - 1);
            spacing = qBound(ch * 0.16, spacing, ch * 0.42);
        }
        const qreal fanH = ch + spacing * (n - 1);
        const qreal startY = (height() - fanH) / 2.0;
        const qreal x = (seat == 1) ? (g.oppCardW * 0.30 + 8)
                                    : (width() - g.oppCardW - g.oppCardW * 0.30 - 8);
        for (int i = 0; i < n; ++i) {
            QRectF r(x, startY + i * spacing, cw, ch);
            CardPainter::paintCard(p, game_->hand(seat)[i], r.toRect(), false, backStyle_, true);
        }
    }
}

void GameBoard::drawTrick(QPainter& p, const BoardGeom& g) {
    if (!game_) return;
    const auto& trick = game_->currentTrick();
    if (trick.empty()) return;
    const qreal tw = g.cardW * 0.92;
    const qreal th = g.cardH * 0.92;
    const QPointF off[4] = {
        QPointF(0, g.cardH * 0.60),        // 0: bottom (human)
        QPointF(-g.cardW * 0.95, 0),       // 1: left
        QPointF(0, -g.cardH * 0.60),       // 2: across
        QPointF(g.cardW * 0.95, 0),        // 3: right
    };
    for (const hearts::TrickPlay& tp : trick) {
        const QPointF center = g.trickCenter + off[tp.player];
        const QRectF r(center.x() - tw / 2, center.y() - th / 2, tw, th);
        CardPainter::paintCard(p, tp.card, r.toRect(), true, backStyle_, true);
    }
}

void GameBoard::drawHumanHand(QPainter& p, const BoardGeom& g) {
    if (!game_) return;
    const auto& hand = game_->hand(0);
    for (int i = 0; i < hand.size(); ++i) {
        const QRect& r = g.humanRects[i];
        CardPainter::paintCard(p, hand[i], r, true, backStyle_, true);
        const bool selected = isPassing() && selection_.contains(hand[i]);
        const bool hovered = hasHover_ && r.contains(hoverPos_);
        if (selected) {
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(QColor(255, 214, 90), 2.5));
            p.drawRoundedRect(r.adjusted(1.5, 1.5, -1.5, -1.5), 5, 5);
        } else if (hovered && isHumanTurnToPlay() && game_->isLegalMove(0, hand[i])) {
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(QColor(130, 205, 255), 2.5));
            p.drawRoundedRect(r.adjusted(1.5, 1.5, -1.5, -1.5), 5, 5);
        }
    }
}

void GameBoard::drawSeatLabels(QPainter& p, const BoardGeom& g) {
    if (!game_) return;
    QFont f = p.font();
    f.setPixelSize(qMax(10, int(g.cardH * 0.11)));
    f.setBold(true);
    p.setFont(f);

    auto seatName = [this](int seat) -> QString {
        switch (seat) {
            case 0:  return tr("You");
            case 1:  return tr("Left");
            case 2:  return tr("Across");
            default: return tr("Right");
        }
    };
    auto drawLabel = [&p](const QString& text, const QRectF& box, Qt::Alignment align) {
        p.setPen(QPen(QColor(0, 0, 0, 140)));
        p.drawText(box.translated(1, 1), align, text);
        p.setPen(QPen(kLabel));
        p.drawText(box, align, text);
    };

    const qreal m = 14;
    // Across (top), centred.
    drawLabel(QStringLiteral("%1  %2").arg(seatName(2)).arg(game_->totalPoints(2)),
              QRectF(m, m, width() - 2 * m, g.cardH * 0.16), Qt::AlignHCenter | Qt::AlignTop);
    // Left, vertically centred on the left edge.
    drawLabel(QStringLiteral("%1  %2").arg(seatName(1)).arg(game_->totalPoints(1)),
              QRectF(g.oppCardW + 12, height() * 0.30, width() * 0.22, g.cardH * 0.16),
              Qt::AlignLeft | Qt::AlignVCenter);
    // Right, vertically centred on the right edge.
    drawLabel(QStringLiteral("%1  %2").arg(seatName(3)).arg(game_->totalPoints(3)),
              QRectF(width() * 0.55, height() * 0.30, width() * 0.45 - g.oppCardW - 12,
                     g.cardH * 0.16),
              Qt::AlignRight | Qt::AlignVCenter);
    // You, bottom-left corner.
    drawLabel(QStringLiteral("%1  %2").arg(seatName(0)).arg(game_->totalPoints(0)),
              QRectF(m, height() - g.cardH * 0.20, width() * 0.4, g.cardH * 0.16),
              Qt::AlignLeft | Qt::AlignBottom);
}

void GameBoard::drawOverlayText(QPainter& p) {
    if (!game_) return;
    if (game_->phase() == Phase::Passing && game_->canSubmitPass(0)) {
        QString dir;
        switch (game_->passDirection()) {
            case hearts::PassDirection::Left:   dir = tr("to the left"); break;
            case hearts::PassDirection::Right:  dir = tr("to the right"); break;
            case hearts::PassDirection::Across: dir = tr("across"); break;
            case hearts::PassDirection::None:   dir = tr(""); break;
        }
        const QString msg = dir.isEmpty()
                                ? tr("Select three cards to pass")
                                : tr("Select three cards to pass %1").arg(dir);
        QFont f = p.font();
        f.setPixelSize(qMax(13, height() / 42));
        f.setBold(true);
        p.setFont(f);
        const QRectF box(0, height() * 0.60, width(), height() * 0.10);
        p.setPen(QPen(QColor(0, 0, 0, 150)));
        p.drawText(box.translated(1, 1), Qt::AlignCenter, msg);
        p.setPen(QPen(QColor(255, 240, 170)));
        p.drawText(box, Qt::AlignCenter, msg);
    }
}

void GameBoard::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    drawTable(p);
    const BoardGeom g = geometry();
    if (game_) {
        drawOpponentHand(p, 1, g);
        drawOpponentHand(p, 2, g);
        drawOpponentHand(p, 3, g);
        drawTrick(p, g);
        drawHumanHand(p, g);
        drawSeatLabels(p, g);
        drawOverlayText(p);
    }
}

void GameBoard::mousePressEvent(QMouseEvent* e) {
    if (!game_ || e->button() != Qt::LeftButton) return;
    const BoardGeom g = geometry();
    const QPoint pos = e->pos();
    // Hit-test from the topmost card (drawn last) downwards.
    for (int i = static_cast<int>(g.humanRects.size()) - 1; i >= 0; --i) {
        if (!g.humanRects[i].contains(pos)) continue;
        const Card c = game_->hand(0)[i];
        if (isPassing()) {
            auto it = std::find(selection_.begin(), selection_.end(), c);
            if (it != selection_.end()) {
                selection_.erase(it);
            } else if (selection_.size() < 3) {
                selection_.push_back(c);
            }
            update();
            if (selection_.size() == 3) {
                const std::array<Card, 3> arr{selection_[0], selection_[1], selection_[2]};
                emit passConfirmed(arr);
            }
        } else if (isHumanTurnToPlay()) {
            emit humanCardClicked(c);
        }
        return;
    }
}

void GameBoard::mouseMoveEvent(QMouseEvent* e) {
    hoverPos_ = e->pos();
    hasHover_ = true;
    update();
}

void GameBoard::leaveEvent(QEvent*) {
    hasHover_ = false;
    hoverPos_ = QPoint(-1, -1);
    update();
}

QSize GameBoard::sizeHint() const {
    return QSize(680 + 80 * zoomIndex_, 520 + 60 * zoomIndex_);
}

}  // namespace ui