// Implementation of the programmatic card artwork. See cardpainter.h.

#include "cardpainter.h"

#include <QFont>
#include <QFontMetrics>
#include <QHash>
#include <QPointF>
#include <vector>

namespace ui {

using hearts::Card;
using hearts::Rank;
using hearts::Suit;

namespace {

constexpr QColor kIvory(250, 248, 240);
constexpr QColor kInk(35, 33, 30);
constexpr QColor kRed(178, 34, 52);

// Maps unit coordinates (0..1) inside `r` to device points.
QPointF unit(const QRectF& r, qreal ux, qreal uy) {
    return QPointF(r.x() + ux * r.width(), r.y() + uy * r.height());
}

// Heart glyph path inside the unit square, scaled into `r`.
QPainterPath heartPath(const QRectF& r) {
    QPainterPath path;
    path.moveTo(unit(r, 0.50, 0.86));
    path.cubicTo(unit(r, 0.22, 0.64), unit(r, 0.08, 0.47), unit(r, 0.08, 0.33));
    path.cubicTo(unit(r, 0.08, 0.16), unit(r, 0.25, 0.10), unit(r, 0.37, 0.17));
    path.cubicTo(unit(r, 0.44, 0.21), unit(r, 0.48, 0.27), unit(r, 0.50, 0.33));
    path.cubicTo(unit(r, 0.52, 0.27), unit(r, 0.56, 0.21), unit(r, 0.63, 0.17));
    path.cubicTo(unit(r, 0.75, 0.10), unit(r, 0.92, 0.16), unit(r, 0.92, 0.33));
    path.cubicTo(unit(r, 0.92, 0.47), unit(r, 0.78, 0.64), unit(r, 0.50, 0.86));
    path.closeSubpath();
    return path;
}

// Spade = mirrored heart head plus a flared stem.
QPainterPath spadePath(const QRectF& r) {
    QPainterPath head;
    head.moveTo(unit(r, 0.50, 0.08));
    head.cubicTo(unit(r, 0.30, 0.36), unit(r, 0.10, 0.48), unit(r, 0.10, 0.60));
    head.cubicTo(unit(r, 0.10, 0.74), unit(r, 0.24, 0.80), unit(r, 0.36, 0.74));
    head.cubicTo(unit(r, 0.44, 0.70), unit(r, 0.48, 0.65), unit(r, 0.50, 0.61));
    head.cubicTo(unit(r, 0.52, 0.65), unit(r, 0.56, 0.70), unit(r, 0.64, 0.74));
    head.cubicTo(unit(r, 0.76, 0.80), unit(r, 0.90, 0.74), unit(r, 0.90, 0.60));
    head.cubicTo(unit(r, 0.90, 0.48), unit(r, 0.70, 0.36), unit(r, 0.50, 0.08));
    head.closeSubpath();

    QPainterPath stem;
    stem.moveTo(unit(r, 0.50, 0.55));
    stem.cubicTo(unit(r, 0.52, 0.72), unit(r, 0.56, 0.85), unit(r, 0.66, 0.93));
    stem.lineTo(unit(r, 0.34, 0.93));
    stem.cubicTo(unit(r, 0.44, 0.85), unit(r, 0.48, 0.72), unit(r, 0.50, 0.55));
    stem.closeSubpath();

    QPainterPath path;
    path.addPath(head);
    path.addPath(stem);
    return path;
}

// Pip layouts for ranks 2..10 as (x, y) in the unit pip area.
std::vector<QPointF> pipLayout(Rank rank) {
    using P = QPointF;
    const qreal L = 0.0, C = 0.5, R = 1.0;
    const qreal t = 0.0, m = 0.5, b = 1.0;
    switch (rank) {
        case Rank::Two:   return {P(C, t), P(C, b)};
        case Rank::Three: return {P(C, t), P(C, m), P(C, b)};
        case Rank::Four:  return {P(L, t), P(R, t), P(L, b), P(R, b)};
        case Rank::Five:  return {P(L, t), P(R, t), P(C, m), P(L, b), P(R, b)};
        case Rank::Six:   return {P(L, t), P(R, t), P(L, m), P(R, m), P(L, b), P(R, b)};
        case Rank::Seven: return {P(L, t), P(R, t), P(C, 0.25), P(L, m), P(R, m), P(L, b), P(R, b)};
        case Rank::Eight: return {P(L, t), P(R, t), P(C, 0.28), P(L, m), P(R, m), P(C, 0.72), P(L, b), P(R, b)};
        case Rank::Nine:  return {P(L, t), P(R, t), P(L, 1.0 / 3), P(R, 1.0 / 3), P(C, m),
                                  P(L, 2.0 / 3), P(R, 2.0 / 3), P(L, b), P(R, b)};
        case Rank::Ten:   return {P(L, t), P(R, t), P(C, 1.0 / 6), P(L, 1.0 / 3), P(R, 1.0 / 3),
                                  P(L, 2.0 / 3), P(R, 2.0 / 3), P(C, 5.0 / 6), P(L, b), P(R, b)};
        default:          return {};
    }
}

QString rankText(Rank rank) {
    switch (rank) {
        case Rank::Jack:  return QStringLiteral("J");
        case Rank::Queen: return QStringLiteral("Q");
        case Rank::King:  return QStringLiteral("K");
        case Rank::Ace:   return QStringLiteral("A");
        default:          return QString::number(static_cast<int>(rank));
    }
}

}  // namespace

QColor CardPainter::suitColor(Suit suit) {
    return (suit == Suit::Hearts || suit == Suit::Diamonds) ? kRed : kInk;
}

void CardPainter::drawSuit(QPainter& p, Suit suit, const QRectF& rect, const QColor& color) {
    p.save();
    p.setPen(Qt::NoPen);
    p.setBrush(color);
    switch (suit) {
        case Suit::Diamonds: {
            QPainterPath path;
            path.moveTo(unit(rect, 0.5, 0.0));
            path.lineTo(unit(rect, 1.0, 0.5));
            path.lineTo(unit(rect, 0.5, 1.0));
            path.lineTo(unit(rect, 0.0, 0.5));
            path.closeSubpath();
            p.drawPath(path);
            break;
        }
        case Suit::Hearts:
            p.drawPath(heartPath(rect));
            break;
        case Suit::Spades:
            p.drawPath(spadePath(rect));
            break;
        case Suit::Clubs: {
            const qreal rad = 0.20;
            p.drawEllipse(unit(rect, 0.50, 0.30), rad * rect.width(), rad * rect.height());
            p.drawEllipse(unit(rect, 0.28, 0.60), rad * rect.width(), rad * rect.height());
            p.drawEllipse(unit(rect, 0.72, 0.60), rad * rect.width(), rad * rect.height());
            QPainterPath stem;
            stem.moveTo(unit(rect, 0.44, 0.55));
            stem.lineTo(unit(rect, 0.56, 0.55));
            stem.lineTo(unit(rect, 0.63, 0.93));
            stem.lineTo(unit(rect, 0.37, 0.93));
            stem.closeSubpath();
            p.drawPath(stem);
            break;
        }
    }
    p.restore();
}

QRectF CardPainter::suitGlyphBox(const QRectF& area, qreal size) {
    const qreal w = size;
    const qreal h = size;
    return QRectF(area.center().x() - w / 2, area.center().y() - h / 2, w, h);
}

void CardPainter::drawCorner(QPainter& p, const Card& card, const QRectF& area) {
    const QColor color = suitColor(card.suit);
    QFont font = p.font();
    const qreal rankSize = area.height() * 0.17;
    font.setPixelSize(qMax(6, int(rankSize)));
    font.setBold(true);
    p.setFont(font);
    p.setPen(color);

    const QString text = rankText(card.rank);
    QFontMetrics fm(font);
    const qreal tw = fm.horizontalAdvance(text);
    const qreal margin = area.width() * 0.07;

    // Top-left index: rank with a small suit glyph beneath it.
    const QRectF rankRect(area.left() + margin, area.top() + margin, tw + 2.0, rankSize * 1.15);
    p.drawText(rankRect, Qt::AlignCenter, text);
    const QRectF smallSuit(area.left() + margin, area.top() + margin + rankSize * 1.15,
                           area.width() * 0.14, area.width() * 0.14);
    drawSuit(p, card.suit, smallSuit, color);

    // Bottom-right index: the same, rotated 180 degrees about the card centre.
    p.save();
    p.translate(area.center());
    p.rotate(180);
    p.translate(-area.center());
    p.drawText(rankRect, Qt::AlignCenter, text);
    drawSuit(p, card.suit, smallSuit, color);
    p.restore();
}

void CardPainter::drawPips(QPainter& p, const Card& card, const QRectF& area) {
    const QColor color = suitColor(card.suit);
    const auto pts = pipLayout(card.rank);
    if (pts.empty()) return;
    // Pip size scales with how many pips there are so dense ranks stay legible.
    const qreal pipSize = area.width() * (card.rank >= Rank::Nine ? 0.20 : 0.24);
    for (const QPointF& pt : pts) {
        const qreal cx = area.left() + pt.x() * area.width();
        const qreal cy = area.top() + pt.y() * area.height();
        QRectF box(cx - pipSize / 2, cy - pipSize / 2, pipSize, pipSize * 1.1);
        p.save();
        // Flip the lower-half pips upside down, like a real deck.
        if (pt.y() > 0.55) {
            p.translate(box.center());
            p.rotate(180);
            p.translate(-box.center());
        }
        drawSuit(p, card.suit, box, color);
        p.restore();
    }
}

void CardPainter::drawCourt(QPainter& p, const Card& card, const QRectF& area) {
    const QColor color = suitColor(card.suit);
    // Decorative double frame around the centre panel.
    QRectF frame = area.adjusted(-area.width() * 0.06, -area.height() * 0.04,
                                 area.width() * 0.06, area.height() * 0.04);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(color, 1.2));
    p.drawRoundedRect(frame, 4, 4);
    p.setPen(QPen(color, 0.8));
    p.drawRoundedRect(frame.adjusted(2.5, 2.5, -2.5, -2.5), 3, 3);

    // Large suit glyph in the centre with the rank letter above and below it.
    const QRectF glyph = suitGlyphBox(frame, frame.width() * 0.5);
    drawSuit(p, card.suit, glyph, color);

    QFont font = p.font();
    font.setPixelSize(qMax(7, int(frame.height() * 0.16)));
    font.setBold(true);
    p.setFont(font);
    p.setPen(color);
    const QString text = rankText(card.rank);
    p.drawText(QRectF(frame.left(), frame.top() + frame.height() * 0.06, frame.width(),
                      frame.height() * 0.2),
               Qt::AlignCenter, text);
    p.save();
    p.translate(frame.center());
    p.rotate(180);
    p.translate(-frame.center());
    p.drawText(QRectF(frame.left(), frame.top() + frame.height() * 0.06, frame.width(),
                      frame.height() * 0.2),
               Qt::AlignCenter, text);
    p.restore();
}

QImage CardPainter::renderFront(const Card& card) {
    QImage img(BaseWidth, BaseHeight, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);
    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QRectF body(0.5, 0.5, BaseWidth - 1.0, BaseHeight - 1.0);
    QPainterPath bodyPath;
    bodyPath.addRoundedRect(body, 6, 6);
    p.fillPath(bodyPath, kIvory);
    // Soft drop shadow along the bottom/right edge for depth.
    p.setPen(QPen(QColor(0, 0, 0, 40), 1));
    p.drawRoundedRect(body.adjusted(0.5, 0.5, -0.5, -0.5), 6, 6);
    p.setPen(QPen(kInk, 1.4));
    p.drawPath(bodyPath);

    // Inner printing area (where pips live), inset from the indices.
    const QRectF area = body.adjusted(body.width() * 0.20, body.height() * 0.12,
                                      -body.width() * 0.20, -body.height() * 0.12);

    drawCorner(p, card, body);

    if (card.rank == Rank::Ace) {
        const QRectF glyph = suitGlyphBox(body, body.width() * 0.5);
        drawSuit(p, card.suit, glyph, suitColor(card.suit));
    } else if (card.rank >= Rank::Jack) {
        drawCourt(p, card, area);
    } else {
        drawPips(p, card, area);
    }
    p.end();
    return img;
}

QImage CardPainter::renderBack(int style) {
    style = ((style % BackStyleCount) + BackStyleCount) % BackStyleCount;
    QImage img(BaseWidth, BaseHeight, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);
    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QRectF body(0.5, 0.5, BaseWidth - 1.0, BaseHeight - 1.0);
    QPainterPath bodyPath;
    bodyPath.addRoundedRect(body, 6, 6);

    static const QColor bgs[BackStyleCount] = {
        QColor(28, 52, 96),    // 0: navy
        QColor(120, 24, 32),   // 1: oxblood
        QColor(24, 78, 52),    // 2: forest
        QColor(40, 40, 44),    // 3: charcoal
    };
    static const QColor lines[BackStyleCount] = {
        QColor(255, 255, 255, 90),
        QColor(240, 210, 150, 90),
        QColor(255, 255, 255, 70),
        QColor(200, 200, 210, 80),
    };

    p.setClipPath(bodyPath);
    p.fillPath(bodyPath, bgs[style]);

    // Pattern: diagonal lattice, density varies per style.
    const QColor lc = lines[style];
    p.setPen(QPen(lc, 1));
    const qreal spacing = (style == 3) ? 6.0 : 8.0;
    for (qreal d = -BaseHeight; d < BaseWidth + BaseHeight; d += spacing) {
        p.drawLine(QPointF(d, 0), QPointF(d + BaseHeight, BaseHeight));
        if (style != 3) {
            p.drawLine(QPointF(d + BaseHeight, 0), QPointF(d, BaseHeight));
        }
    }
    p.setClipping(false);

    // Inner white keyline and outer border.
    p.setPen(QPen(kIvory, 2));
    p.drawRoundedRect(body.adjusted(3.5, 3.5, -3.5, -3.5), 4, 4);
    p.setPen(QPen(kInk, 1.4));
    p.drawPath(bodyPath);
    p.end();
    return img;
}

const QImage& CardPainter::front(const Card& card) {
    static QHash<int, QImage> cache;
    const int key = static_cast<int>(card.suit) * 16 + static_cast<int>(card.rank);
    auto it = cache.find(key);
    if (it == cache.end()) {
        it = cache.insert(key, renderFront(card));
    }
    return it.value();
}

const QImage& CardPainter::back(int style) {
    static QHash<int, QImage> cache;
    const int key = ((style % BackStyleCount) + BackStyleCount) % BackStyleCount;
    auto it = cache.find(key);
    if (it == cache.end()) {
        it = cache.insert(key, renderBack(key));
    }
    return it.value();
}

void CardPainter::paintCard(QPainter& p, const Card& card, const QRect& target,
                            bool faceUp, int backStyle, bool nearest) {
    const QImage& img = faceUp ? front(card) : back(backStyle);
    p.save();
    if (!nearest) {
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);
    }
    p.drawImage(target, img);
    p.restore();
}

}  // namespace ui