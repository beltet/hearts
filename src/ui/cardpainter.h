#pragma once

// Programmatic card artwork for the Hearts table.
//
// Every card face and the four card backs are drawn from scratch with QPainter
// into a QImage at a fixed base resolution. The board then blits those images
// with nearest-neighbour (Qt::FastTransformation) scaling so zooming reproduces
// the crisp, pixelated look of the original Windows 3.1 card set.
//
// This file depends only on Qt Gui; it has no knowledge of the game engine.

#include "card.h"

#include <QColor>
#include <QImage>
#include <QPainter>
#include <QPainterPath>
#include <QRectF>

namespace ui {

class CardPainter {
public:
    // Base pixel size of a rendered card (5:7 ratio, like a real playing card).
    static constexpr int BaseWidth = 70;
    static constexpr int BaseHeight = 98;

    // Number of distinct card-back patterns available (styles 0..3).
    static constexpr int BackStyleCount = 4;

    // Renders a face-up card. Result is cached; safe to call every frame.
    static const QImage& front(const hearts::Card& card);

    // Renders a face-down card with the given back pattern (0..BackStyleCount-1).
    static const QImage& back(int style);

    // Fills `rect` with the given suit glyph in `color`. `rect` is treated as a
    // square-ish bounding box; the glyph is centred inside it.
    static void drawSuit(QPainter& p, hearts::Suit suit, const QRectF& rect,
                         const QColor& color);

    static QColor suitColor(hearts::Suit suit);

    // Draws a full card (front or back) scaled into `target`. When `nearest`
    // is true the blit uses nearest-neighbour filtering for the retro look.
    static void paintCard(QPainter& p, const hearts::Card& card, const QRect& target,
                          bool faceUp, int backStyle, bool nearest = true);

private:
    static QImage renderFront(const hearts::Card& card);
    static QImage renderBack(int style);
    static void drawPips(QPainter& p, const hearts::Card& card, const QRectF& area);
    static void drawCourt(QPainter& p, const hearts::Card& card, const QRectF& area);
    static void drawCorner(QPainter& p, const hearts::Card& card, const QRectF& area);
    static QRectF suitGlyphBox(const QRectF& area, qreal size);
};

}  // namespace ui