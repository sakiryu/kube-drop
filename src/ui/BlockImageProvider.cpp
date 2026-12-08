#include "BlockImageProvider.h"

#include <QColor>
#include <QPainter>
#include <QRect>
#include <QStringView>

#include <algorithm>
#include <array>

using namespace Qt::StringLiterals;

namespace KubeDrop {

namespace {

// Coordinates are scaled 2x relative to logical pixels for HiDPI displays.
constexpr int PixelScale = 2;
constexpr int MinTilePixels = 8;
constexpr int DefaultTilePixels = 21 * PixelScale;
constexpr int DefaultDotTilePixels = 21;
constexpr int DotPixels = 2;
constexpr int MinScanlinePixels = 4;
constexpr int DefaultScanlineTilePixels = 4;
constexpr int ThickBorderMinPixels = 26 * PixelScale;
constexpr int RecessedCenterMinPixels = 16 * PixelScale;
constexpr int CenterDotPixels = 3 * PixelScale;
constexpr int PaletteSize = 7;

constexpr QColor DeepShadowColor(0x04, 0x01, 0x0C);
constexpr QColor ClearBorderColor(0x00, 0xF5, 0xFF);
constexpr QColor WellDotColor(0x24, 0x14, 0x4A);

QColor withAlpha(QColor color, float alpha) noexcept
{
    color.setAlphaF(alpha);
    return color;
}

QColor pieceColor(int pieceType) noexcept
{
    constexpr std::array<QColor, PaletteSize> Palette = {
        QColor(0x00, 0xF0, 0xFF), // I (cyan)
        QColor(0xFF, 0xE6, 0x00), // O (yellow)
        QColor(0xC4, 0x4D, 0xFF), // T (violet)
        QColor(0x39, 0xFF, 0x88), // S (green)
        QColor(0xFF, 0x2A, 0x6D), // Z (red/magenta)
        QColor(0x3B, 0x82, 0xFF), // J (blue)
        QColor(0xFF, 0x8C, 0x00), // L (orange)
    };
    const int index = pieceType - 1;
    return (index >= 0 && index < PaletteSize) ? Palette[index] : QColor(Qt::transparent);
}

} // namespace

/*!
    \class KubeDrop::BlockImageProvider
    \inmodule KubeDrop
    \inheaderfile BlockImageProvider.h
    \brief Procedural QQuickImageProvider generating block and backdrop tile sprites.

    Renders each board cell as a single \c Image node backed by Qt Quick's pixmap cache
    and texture atlas, and supplies repeatable 1x backdrop tiles for GPU-tiled backgrounds.
    Requests use:
    \list
        \li \c {image://blocks/clear} for flashing line-clear cells,
        \li \c {image://blocks/<pieceType>/<variant>} where \c pieceType is \c 1..7 and
            \c variant is \c solid or \c ghost,
        \li \c {image://blocks/dot} for the 1x empty-cell CRT pip tile (default 21x21),
        \li \c {image://blocks/scanline} for the 1x CRT scanline tile (default 4x4).
    \endlist
*/

BlockImageProvider::BlockImageProvider()
    : QQuickImageProvider(QQuickImageProvider::Image)
{
}

/*!
    Renders a single procedural sprite tile for \a id at \a requestedSize (defaulting
    to 42x42 for 2x block cells, 21x21 for \c dot, and 4x4 for \c scanline) and writes
    the resulting pixel dimensions to \a size.
*/
QImage BlockImageProvider::requestImage(const QString &id, QSize *size, const QSize &requestedSize)
{
    if (id == "scanline"_L1) {
        const int tileWidth = std::max(
            MinScanlinePixels,
            (requestedSize.width() > 0) ? requestedSize.width() : DefaultScanlineTilePixels);
        const int tileHeight = std::max(
            MinScanlinePixels,
            (requestedSize.height() > 0) ? requestedSize.height() : DefaultScanlineTilePixels);

        if (size != nullptr) {
            *size = QSize(tileWidth, tileHeight);
        }

        QImage image(tileWidth, tileHeight, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);

        QPainter painter(&image);
        painter.setRenderHint(QPainter::Antialiasing, false);
        painter.setPen(Qt::NoPen);
        painter.fillRect(0, 0, tileWidth, 1, withAlpha(Qt::black, 0.14f));
        return image;
    }

    if (id == "dot"_L1) {
        const int width = (requestedSize.width() > 0) ? requestedSize.width() : DefaultDotTilePixels;
        const int height =
            (requestedSize.height() > 0) ? requestedSize.height() : DefaultDotTilePixels;
        const int tileSize = std::max(MinTilePixels, std::min(width, height));

        if (size != nullptr) {
            *size = QSize(tileSize, tileSize);
        }

        QImage image(tileSize, tileSize, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);

        QPainter painter(&image);
        painter.setRenderHint(QPainter::Antialiasing, false);
        painter.setPen(Qt::NoPen);
        const int offset = (tileSize - DotPixels) / 2;
        painter.fillRect(offset, offset, DotPixels, DotPixels, WellDotColor);
        return image;
    }

    const int width = (requestedSize.width() > 0) ? requestedSize.width() : DefaultTilePixels;
    const int height = (requestedSize.height() > 0) ? requestedSize.height() : DefaultTilePixels;
    const int tileSize = std::max(MinTilePixels, std::min(width, height));

    if (size != nullptr) {
        *size = QSize(tileSize, tileSize);
    }

    QImage image(tileSize, tileSize, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);

    const auto parts = QStringView(id).split(u'/');
    const QStringView variant = (parts.size() >= 2) ? parts.at(1) : u"solid";
    const bool isClear = (id == "clear"_L1 || variant == "clear"_L1);

    QColor baseColor;
    if (!isClear) {
        const int pieceType = parts.isEmpty() ? 0 : parts.at(0).toInt();
        baseColor = pieceColor(pieceType);
        if (baseColor.alpha() == 0) {
            return image;
        }
    }

    const int frameBorder = (tileSize >= ThickBorderMinPixels) ? (2 * PixelScale) : PixelScale;
    const int bevel = std::max(PixelScale, (tileSize + 5) / 10);
    const QRect outer = image.rect().adjusted(1, 1, -1, -1);
    const QRect inner = outer.adjusted(frameBorder, frameBorder, -frameBorder, -frameBorder);

    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing, false);
    painter.setPen(Qt::NoPen);

    if (isClear) {
        painter.fillRect(outer, ClearBorderColor);
        if (inner.isValid()) {
            painter.fillRect(inner, Qt::white);
        }
        return image;
    }

    if (variant == "ghost"_L1) {
        const QRect ghostOuter = image.rect().adjusted(PixelScale, PixelScale, -PixelScale,
                                                       -PixelScale);
        const QRect ghostInner = ghostOuter.adjusted(PixelScale, PixelScale, -PixelScale,
                                                     -PixelScale);
        const QColor borderColor = withAlpha(baseColor, 0.85f);

        painter.fillRect(ghostInner, withAlpha(baseColor, 0.14f));

        // 1 logical px outline
        painter.fillRect(ghostOuter.left(), ghostOuter.top(), ghostOuter.width(), PixelScale,
                         borderColor);
        painter.fillRect(ghostOuter.left(), ghostOuter.bottom() - PixelScale + 1,
                         ghostOuter.width(), PixelScale, borderColor);
        painter.fillRect(ghostOuter.left(), ghostOuter.top(), PixelScale, ghostOuter.height(),
                         borderColor);
        painter.fillRect(ghostOuter.right() - PixelScale + 1, ghostOuter.top(), PixelScale,
                         ghostOuter.height(), borderColor);

        // Center dot (3x3 logical px)
        const int dotOffset = (tileSize - CenterDotPixels) / 2;
        painter.fillRect(dotOffset, dotOffset, CenterDotPixels, CenterDotPixels,
                         withAlpha(baseColor, 0.75f));
        return image;
    }

    // Solid beveled block
    painter.fillRect(outer, DeepShadowColor);
    if (!inner.isValid()) {
        return image;
    }

    painter.fillRect(inner, baseColor);

    // Top and left highlights
    painter.fillRect(inner.left(), inner.top(), inner.width(), bevel, withAlpha(Qt::white, 0.58f));
    painter.fillRect(inner.left(), inner.top(), bevel, inner.height(), withAlpha(Qt::white, 0.36f));

    // Bottom and right shadows
    painter.fillRect(inner.left(), inner.bottom() - bevel + 1, inner.width(), bevel,
                     withAlpha(Qt::black, 0.44f));
    painter.fillRect(inner.right() - bevel + 1, inner.top(), bevel, inner.height(),
                     withAlpha(Qt::black, 0.34f));

    // Inner recessed center on larger blocks (logical >= 16 px)
    if (tileSize >= RecessedCenterMinPixels) {
        const int inset = bevel + PixelScale;
        const QRect facet = inner.adjusted(inset, inset, -inset, -inset);
        if (facet.isValid()) {
            painter.fillRect(facet, withAlpha(Qt::black, 0.16f));
        }
    }

    // Top-left corner highlight
    painter.fillRect(inner.left() + PixelScale, inner.top() + PixelScale, bevel, bevel,
                     withAlpha(Qt::white, 0.92f));

    return image;
}

} // namespace KubeDrop
