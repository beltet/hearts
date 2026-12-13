// Generates the application icon as a 512x512 PNG.
//
// Usage: hearts_icon [output.png]
//
// The tool draws two overlapping hearts cards on a green felt background, in
// the spirit of the classic Windows 3.1 Hearts icon. It reuses the engine's
// programmatic suit artwork (ui::CardPainter) so the icon matches the cards.

#include "cardpainter.h"

#include <QColor>
#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QPainterPath>
#include <QString>

namespace {

constexpr int kSize = 512;
const QColor kFelt(18, 82, 47);
const QColor kFeltEdge(10, 52, 30);
const QColor kCardFace(250, 248, 240);
const QColor kCardEdge(150, 140, 122);
const QColor kHeartRed(178, 34, 52);

void drawCard(QPainter& p, qreal angleDegrees, qreal cx, qreal cy, qreal scale) {
    p.save();
    p.translate(cx, cy);
    p.rotate(angleDegrees);
    p.scale(scale, scale);

    const qreal cw = 210;
    const qreal ch = 292;
    const QRectF card(-cw / 2.0, -ch / 2.0, cw, ch);

    // Card body with a thin border and a soft drop shadow.
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0, 0, 0, 60));
    p.drawRoundedRect(card.translated(4, 6), 20, 20);

    p.setPen(QPen(kCardEdge, 3));
    p.setBrush(kCardFace);
    p.drawRoundedRect(card, 20, 20);

    // Central heart pip.
    const QRectF heartBox(-cw * 0.30, -ch * 0.26, cw * 0.60, ch * 0.56);
    ui::CardPainter::drawSuit(p, hearts::Suit::Hearts, heartBox, kHeartRed);

    // Corner pips for a playing-card feel.
    const QRectF corner(-cw * 0.36, -ch * 0.40, cw * 0.14, ch * 0.13);
    ui::CardPainter::drawSuit(p, hearts::Suit::Hearts, corner, kHeartRed);
    const QRectF corner2(cw * 0.22, ch * 0.27, cw * 0.14, ch * 0.13);
    ui::CardPainter::drawSuit(p, hearts::Suit::Hearts, corner2, kHeartRed);

    p.restore();
}

}  // namespace

int main(int argc, char* argv[]) {
    QGuiApplication app(argc, argv);

    QImage img(kSize, kSize, QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);

    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);

    // Felt background: a rounded square with a subtle edge.
    const QRectF bg(10, 10, kSize - 20, kSize - 20);
    QPainterPath bgPath;
    bgPath.addRoundedRect(bg, 104, 104);
    p.setPen(QPen(kFeltEdge, 6));
    p.setBrush(kFelt);
    p.drawPath(bgPath);

    // Two fanned hearts cards.
    drawCard(p, -14, kSize * 0.40, kSize * 0.54, 1.0);
    drawCard(p, 14, kSize * 0.60, kSize * 0.54, 1.0);

    p.end();

    const QString out = (argc > 1)
                            ? QString::fromLocal8Bit(argv[1])
                            : QStringLiteral("hearts31.png");
    if (!img.save(out)) {
        return 1;
    }
    return 0;
}