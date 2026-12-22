#include "AstroController/ConsoleUI/MiraboxKeyRenderer.h"

#include <QBuffer>
#include <QColor>
#include <QFont>
#include <QFontMetrics>
#include <QImage>
#include <QLinearGradient>
#include <QPainter>
#include <QPen>

#include <algorithm>

namespace astro::ui
{

namespace
{

void drawFittedText(QPainter& painter, const QRect& area, const QString& text, int maxPx)
{
    if (text.isEmpty() || area.isEmpty())
    {
        return;
    }
    QFont font;
    font.setBold(true);
    for (int px = std::max(8, maxPx); px >= 8; --px)
    {
        font.setPixelSize(px);
        const QFontMetrics metrics(font);
        const QRect bounds = metrics.boundingRect(area, Qt::AlignCenter | Qt::TextWordWrap, text);
        if (bounds.width() <= area.width() && bounds.height() <= area.height())
        {
            break;
        }
    }
    painter.setFont(font);
    painter.drawText(area, Qt::AlignCenter | Qt::TextWordWrap, text);
}

} // namespace

QByteArray renderMiraboxKeyJpeg(const astro::devices::mirabox_m18::MiraboxKeyFace& face,
                                bool active, int size)
{
    const int side = std::clamp(size, 16, 256);
    QImage image(side, side, QImage::Format_RGB888);
    QColor baseColor(face.backgroundHex);
    if (!baseColor.isValid())
    {
        baseColor = QColor(QStringLiteral("#1E293B"));
    }
    QColor ink(face.textHex);
    if (!ink.isValid())
    {
        ink = Qt::white;
    }

    const QString text = astro::devices::mirabox_m18::faceDisplayText(face, active);

    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    if (!active)
    {
        // Rich subtle vertical depth gradient so the 64x64 LCD looks crisp on hardware & panel.
        QLinearGradient bgGrad(0, 0, 0, side);
        bgGrad.setColorAt(0.0, baseColor.lighter(114));
        bgGrad.setColorAt(1.0, baseColor.darker(118));
        painter.fillRect(image.rect(), bgGrad);

        QPen rimPen(QColor(255, 255, 255, 28), 1.0);
        painter.setPen(rimPen);
        painter.drawRect(QRectF(0.5, 0.5, side - 1.0, side - 1.0));

        painter.setPen(ink);
        drawFittedText(painter, image.rect().adjusted(4, 4, -4, -4), text, side / 3);
    }
    else
    {
        // High-contrast switched/ON face: clean luminous surface, inset rounded top accent bar,
        // dark crisp typography, and vivid emerald "ON" indicator pill.
        QLinearGradient bgGrad(0, 0, 0, side);
        bgGrad.setColorAt(0.0, QColor(QStringLiteral("#F8FAFC")));
        bgGrad.setColorAt(1.0, QColor(QStringLiteral("#E2E8F0")));
        painter.fillRect(image.rect(), bgGrad);

        QColor accent = baseColor;
        if (accent.red() + accent.green() + accent.blue() < 60)
        {
            accent = QColor(QStringLiteral("#06B6D4"));
        }

        const int borderW = std::max(2, side / 28);
        QPen framePen(QColor(QStringLiteral("#10B981")), borderW);
        painter.setPen(framePen);
        painter.setBrush(Qt::NoBrush);
        painter.drawRect(QRectF(borderW * 0.5, borderW * 0.5, side - borderW, side - borderW));

        const int inset = borderW + 2;
        const int barHeight = std::max(4, side / 12);
        painter.setPen(Qt::NoPen);
        painter.setBrush(accent);
        painter.drawRoundedRect(QRectF(inset, inset, side - inset * 2, barHeight), barHeight / 2.0,
                                barHeight / 2.0);

        const int pillH = std::max(12, side / 4);
        const int pillW = std::max(24, side / 2);
        const QRect pillRect((side - pillW) / 2, side - pillH - inset, pillW, pillH);
        painter.setBrush(QColor(QStringLiteral("#10B981")));
        painter.drawRoundedRect(pillRect, pillH / 2.0, pillH / 2.0);

        painter.setPen(Qt::white);
        QFont pillFont;
        pillFont.setBold(true);
        pillFont.setPixelSize(std::max(8, pillH - 5));
        painter.setFont(pillFont);
        painter.drawText(pillRect, Qt::AlignCenter, QStringLiteral("ON"));

        const int textTop = inset + barHeight + 2;
        const QRect textArea(inset, textTop, side - inset * 2, pillRect.top() - textTop - 2);
        painter.setPen(QColor(QStringLiteral("#0F172A")));
        drawFittedText(painter, textArea, text, side / 3);
    }
    painter.end();

    QByteArray jpeg;
    QBuffer buffer(&jpeg);
    buffer.open(QIODevice::WriteOnly);
    if (!image.save(&buffer, "JPG", 92))
    {
        return {};
    }
    return jpeg;
}

} // namespace astro::ui
