#include "flags.h"

#include <QPainter>
#include <QPainterPath>

// Малюємо великим, а Qt зменшить до потрібного розміру без зубчиків.
static const int flagWidth = 96;
static const int flagHeight = 64;

static void drawUkraine(QPainter &painter)
{
    painter.fillRect(0, 0, flagWidth, flagHeight / 2, QColor(0, 87, 183));
    painter.fillRect(0, flagHeight / 2, flagWidth, flagHeight / 2, QColor(255, 215, 0));
}

static void drawBritain(QPainter &painter)
{
    const QColor red(200, 16, 46);
    painter.fillRect(0, 0, flagWidth, flagHeight, QColor(1, 33, 105));

    const QLineF diagonals[] = {QLineF(0, 0, flagWidth, flagHeight),
                                QLineF(0, flagHeight, flagWidth, 0)};
    painter.setPen(QPen(Qt::white, 14));
    painter.drawLines(diagonals, 2);
    painter.setPen(QPen(red, 5));
    painter.drawLines(diagonals, 2);

    const QLineF cross[] = {QLineF(flagWidth / 2, 0, flagWidth / 2, flagHeight),
                            QLineF(0, flagHeight / 2, flagWidth, flagHeight / 2)};
    painter.setPen(QPen(Qt::white, 22));
    painter.drawLines(cross, 2);
    painter.setPen(QPen(red, 13));
    painter.drawLines(cross, 2);
}

static QPixmap drawFlag(Language language)
{
    QPixmap flag(flagWidth, flagHeight);
    flag.fill(Qt::transparent);

    QPainter painter(&flag);
    painter.setRenderHint(QPainter::Antialiasing);

    // заокруглені кути
    QPainterPath shape;
    shape.addRoundedRect(QRectF(2, 2, flagWidth - 4, flagHeight - 4), 12, 12);
    painter.setClipPath(shape);

    if (language == Language::Ukrainian)
        drawUkraine(painter);
    else
        drawBritain(painter);

    // тонка рамка, щоб білі частини не зливалися зі світлим вікном
    painter.setClipping(false);
    painter.setPen(QPen(QColor(128, 128, 128, 160), 4));
    painter.setBrush(Qt::NoBrush);
    painter.drawPath(shape);
    return flag;
}

// Робить прозорою вже готову картинку. Якби прозорою була кожна смуга окремо,
// на британському прапорі одні просвічували б крізь інші.
static QPixmap fade(const QPixmap &picture, qreal opacity)
{
    QPixmap result(picture.size());
    result.fill(Qt::transparent);
    QPainter painter(&result);
    painter.setOpacity(opacity);
    painter.drawPixmap(0, 0, picture);
    return result;
}

QIcon flagIcon(Language language)
{
    const QPixmap flag = drawFlag(language);
    QIcon icon;
    icon.addPixmap(flag, QIcon::Normal, QIcon::On);            // вибрано
    icon.addPixmap(fade(flag, 0.4), QIcon::Normal, QIcon::Off);  // не вибрано
    icon.addPixmap(fade(flag, 0.8), QIcon::Active, QIcon::Off);  // під курсором
    return icon;
}
