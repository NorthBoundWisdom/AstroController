#include "AstroController/ConsoleUI/MiraboxKeyRenderer.h"

#include <QBuffer>
#include <QColor>
#include <QFont>
#include <QFontMetrics>
#include <QImage>
#include <QPainter>

#include <algorithm>

namespace astro::ui
{

QByteArray renderMiraboxKeyJpeg(const astro::devices::mirabox_m18::MiraboxKeyFace& face, int size)
{
    const int side = std::clamp(size, 16, 256);
    QImage image(side, side, QImage::Format_RGB888);
    QColor background(face.backgroundHex);
    if (!background.isValid())
    {
        background = QColor(QStringLiteral("#1E293B"));
    }
    QColor ink(face.textHex);
    if (!ink.isValid())
    {
        ink = Qt::white;
    }
    image.fill(background);

    const QString text = face.text.trimmed();
    if (!text.isEmpty())
    {
        QPainter painter(&image);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setRenderHint(QPainter::TextAntialiasing, true);
        painter.setPen(ink);

        QFont font;
        font.setBold(true);
        const QRect area = image.rect().adjusted(3, 3, -3, -3);
        // Shrink until the (possibly wrapped) label fits inside the key.
        for (int px = side / 3; px >= 8; --px)
        {
            font.setPixelSize(px);
            const QFontMetrics metrics(font);
            const QRect bounds =
                metrics.boundingRect(area, Qt::AlignCenter | Qt::TextWordWrap, text);
            if (bounds.width() <= area.width() && bounds.height() <= area.height())
            {
                break;
            }
        }
        painter.setFont(font);
        painter.drawText(area, Qt::AlignCenter | Qt::TextWordWrap, text);
        painter.end();
    }

    QByteArray jpeg;
    QBuffer buffer(&jpeg);
    buffer.open(QIODevice::WriteOnly);
    if (!image.save(&buffer, "JPG", 90))
    {
        return {};
    }
    return jpeg;
}

} // namespace astro::ui
