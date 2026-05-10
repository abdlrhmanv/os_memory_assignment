// =============================================================================
// TEAM CONTRACT — gui/membar_widget.cpp
// -----------------------------------------------------------------------------
// PAINTS a proportional memory map: unavailable / free / allocated (rich colors).
// Timeline logic mirrors memory_reporter’s notion of gaps + holes + segments.
// =============================================================================

#include "membar_widget.hpp"  // MemoryBarWidget declaration

#include "../include/memsim/memory_simulator.hpp"  // MemorySimulator queries

#include <QFont>  // axis and legend typography
#include <QFontMetrics>  // elidedText for narrow stripes
#include <QHash>  // qHash for stable hues
#include <QLinearGradient>  // gradient fills per region
#include <QPainter>  // raster painting in paintEvent
#include <QPainterPath>  // rounded bar track clipping
#include <QPaintEvent>  // event type (unused but part of override signature)
#include <algorithm>  // std::sort for span ordering
#include <tuple>  // std::tuple for intermediate span records
#include <vector>  // std::vector for timeline

namespace {  // file-local painting helpers

enum class Kind { Unavailable, Free, Allocated };  // region classification for bar colors

struct MapRegion {  // one contiguous painted span
    int start{};  // inclusive start address
    int end{};  // inclusive end address
    Kind kind{};  // which color family
    QString label;  // process:segment or FREE / Unavailable
};  // end struct MapRegion

// Saturated, distinct color per allocated row (process + segment name).
QColor color_for_allocated(const QString& fullLabel) {  // full "P1:Code" style label
    const quint32 h = static_cast<quint32>(qHash(fullLabel));  // hash full label
    const int hue = static_cast<int>(h % 360u);  // hue wheel position
    const int sat = 165 + static_cast<int>((h >> 9) % 71);  // 165..235 saturation spread
    const int val = 195 + static_cast<int>((h >> 17) % 56);  // 195..250 value spread
    return QColor::fromHsv(hue, sat, val);  // vivid per-segment tint
}  // end color_for_allocated

// Fill colors for one timeline region (shared by gradient fill and label contrast).
void region_fill_colors(const MapRegion& r, QColor& top, QColor& bottom) {  //
    switch (r.kind) {  //
        case Kind::Unavailable:  //
            top = QColor(142, 150, 168);  //
            bottom = QColor(98, 106, 128);  //
            break;  //
        case Kind::Free:  //
            top = QColor(110, 220, 190);  //
            bottom = QColor(46, 168, 140);  //
            break;  //
        case Kind::Allocated: {  //
            const QColor base = color_for_allocated(r.label);  //
            top = base.lighter(112);  //
            bottom = base.darker(108);  //
            break;  //
        }  //
    }  //
}  //

// Pick light or dark ink from average fill luminance.
QColor text_color_for_fill(const QColor& top, const QColor& bottom) {  //
    const int lum = (299 * top.red() + 587 * top.green() + 114 * top.blue() +  //
                     299 * bottom.red() + 587 * bottom.green() + 114 * bottom.blue()) /
                    1000;  //
    return lum > 135 ? QColor(22, 26, 34) : QColor(245, 248, 252);  //
}  //

// Vertical gloss gradient: lighter at top, slightly darker at bottom.
void fill_gradient_rounded_rect(QPainter& painter, const QRect& r, const QColor& top, const QColor& bottom) {
    QLinearGradient grad(r.topLeft(), r.bottomLeft());  // top-to-bottom gradient
    grad.setColorAt(0.0, top);  // highlight edge
    grad.setColorAt(1.0, bottom);  // shadow edge
    painter.fillRect(r, QBrush(grad));  // fill rectangle
}  // end fill_gradient_rounded_rect

// Same sweep as CLI ASCII map: free + allocated spans, gaps marked unavailable.
std::vector<MapRegion> build_timeline(const memsim::MemorySimulator& sim) {  // build ordered regions
    const int total = sim.total_memory();  // address space size
    const auto& free_ = sim.free_partitions();  // holes
    const auto& allocated_ = sim.allocated_partitions();  // allocated segments

    std::vector<std::tuple<int, int, Kind, QString>> items;  // raw spans before gap fill
    items.reserve(free_.size() + allocated_.size());  // capacity
    for (const auto& h : free_) {  // each hole
        const int end = h.start + h.size - 1;  // inclusive end
        items.emplace_back(h.start, end, Kind::Free, QStringLiteral("Free hole"));  // on-bar + legend wording
    }  // end for
    for (const auto& a : allocated_) {  // each allocated partition
        const int end = a.start + a.size - 1;  // inclusive end
        items.emplace_back(a.start, end, Kind::Allocated,  // allocated kind
                           QString::fromStdString(a.process_name + ":" + a.segment_name));  // label
    }  // end for
    std::sort(items.begin(), items.end(),  // sort by start
              [](const auto& x, const auto& y) { return std::get<0>(x) < std::get<0>(y); });  // compare starts

    std::vector<MapRegion> timeline;  // output with gaps filled
    int cursor = 0;  // coverage cursor
    for (const auto& tup : items) {  // walk sorted items
        const int s = std::get<0>(tup);  // span start
        const int e = std::get<1>(tup);  // span end inclusive
        const Kind k = std::get<2>(tup);  // kind enum
        const QString& lab = std::get<3>(tup);  // label ref
        if (cursor < s) {  // gap before this item
            timeline.push_back(
                MapRegion{cursor, s - 1, Kind::Unavailable, QStringLiteral("Unused gap")});  // gap region
        }  // end if
        timeline.push_back(MapRegion{s, e, k, lab});  // actual span
        cursor = e + 1;  // advance cursor
    }  // end for
    if (cursor < total) {  // trailing gap to end of memory
        timeline.push_back(
            MapRegion{cursor, total - 1, Kind::Unavailable, QStringLiteral("Unused gap")});  // tail unavailable
    }  // end if
    return timeline;  // complete coverage [0,total-1]
}  // end build_timeline

// Draw one color swatch + caption for the legend row.
void legend_item(QPainter& painter, int& x, int y, const QLinearGradient& swatchGrad, const QString& text,
                 const QFont& font) {
    const int sw = 14;  // swatch width
    const int sh = 14;  // swatch height
    QRect swr(x, y, sw, sh);  // swatch rect
    painter.setPen(QPen(QColor(90, 100, 120), 1));  // swatch frame on dark UI
    painter.setBrush(QBrush(swatchGrad));  // gradient brush
    painter.drawRoundedRect(swr, 3, 3);  // rounded swatch
    painter.setBrush(Qt::NoBrush);  // reset
    painter.setFont(font);  // legend font
    painter.setPen(QColor(190, 200, 218));  // legend caption on dark background
    painter.drawText(x + sw + 6, y + sh - 3, text);  // label to the right of swatch
    x += sw + 6 + painter.fontMetrics().horizontalAdvance(text) + 18;  // advance x for next item
}  // end legend_item

}  // namespace

MemoryBarWidget::MemoryBarWidget(QWidget* parent) : QWidget(parent) {  // construct widget
    setMinimumHeight(118);  // bar + axis labels + color legend
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);  // stretch horizontally only
}  // end ctor

void MemoryBarWidget::bind(const memsim::MemorySimulator* sim) {  // update observed simulator
    sim_ = sim;  // store raw pointer (non-owning)
    update();  // schedule asynchronous repaint
}  // end bind

void MemoryBarWidget::paintEvent(QPaintEvent* event) {  // Qt paint hook
    (void)event;  // unused parameter silenced
    QPainter painter(this);  // paint on widget rect
    painter.setRenderHint(QPainter::Antialiasing, true);  // smooth edges
    painter.setRenderHint(QPainter::TextAntialiasing, true);  // smooth labels

    if (sim_ == nullptr || sim_->total_memory() <= 0) {  // nothing to draw
        painter.fillRect(rect(), QColor(21, 26, 38));  // match main window dark panel
        painter.setPen(QColor(150, 165, 188));  // muted hint text
        {
            QFont f;  // platform UI font
            f.setPointSize(10);  // readable idle size
            painter.setFont(f);  // apply
        }  //
        painter.drawText(rect(), Qt::AlignCenter, QStringLiteral("Apply setup to show memory map"));  // hint
        return;  // early exit
    }  // end if

    const int total = sim_->total_memory();  // scale denominator
    const std::vector<MapRegion> timeline = build_timeline(*sim_);  // regions to paint
    const int margin = 10;  // outer margin
    const int w = std::max(1, width() - 2 * margin);  // inner drawable width
    const int x0 = margin;  // left aligned track
    const int barH = 44;  // taller bar for gradient detail
    const int y0 = 10;  // top offset
    const int axisY = y0 + barH + 6;  // baseline for address labels

    // Panel behind the strip (dark theme)
    painter.fillRect(rect(), QColor(18, 23, 34));  // canvas under bar + legend

    // Rounded “track” behind the bar (subtle border)
    QRect trackRect(x0 - 2, y0 - 2, w + 4, barH + 4);  // outer frame
    QPainterPath trackPath;  // path for rounded clip + frame
    trackPath.addRoundedRect(trackRect, 8, 8);  // round corners
    painter.fillPath(trackPath, QColor(32, 40, 54));  // trough fill
    painter.setPen(QPen(QColor(58, 72, 96), 1));  // track outline
    painter.drawPath(trackPath);  // frame the bar

    painter.setClipPath(trackPath);  // clip segments to rounded interior (inset paint)

    for (const MapRegion& r : timeline) {  // paint each region as sub-rectangle
        const double rs = static_cast<double>(r.start) / static_cast<double>(total);  // normalized start
        const double re = static_cast<double>(r.end + 1) / static_cast<double>(total);  // normalized end exclusive
        const int x1 = x0 + static_cast<int>(rs * w);  // pixel left inclusive
        const int x2 = x0 + static_cast<int>(re * w) - 1;  // pixel right inclusive
        if (x2 < x1) {  // degenerate after rounding
            continue;  // skip zero-width
        }  // end if
        const int segW = std::max(1, x2 - x1 + 1);  // width in pixels
        QRect segRect(x1, y0, segW, barH);  // segment rectangle clipped to track

        QColor top;  // gradient top stop
        QColor bottom;  // gradient bottom stop
        region_fill_colors(r, top, bottom);  //
        fill_gradient_rounded_rect(painter, segRect, top, bottom);  // draw gradient block
    }  // end for regions

    painter.setClipping(false);  // labels and legend draw outside clip

    // Second pass: caption on each colored stripe (inside same geometry as fills)
    QFont barFont;  //
    barFont.setPointSize(8);  //
    barFont.setWeight(QFont::DemiBold);  //
    painter.setFont(barFont);  //
    const QFontMetrics bfm(painter.font());  //
    constexpr int kMinTextStripePx = 20;  // skip labels on hairline segments

    for (const MapRegion& r : timeline) {  // overlay text per region
        const double rs = static_cast<double>(r.start) / static_cast<double>(total);  //
        const double re = static_cast<double>(r.end + 1) / static_cast<double>(total);  //
        const int x1 = x0 + static_cast<int>(rs * w);  //
        const int x2 = x0 + static_cast<int>(re * w) - 1;  //
        if (x2 < x1) {  //
            continue;  //
        }  //
        const int segW = std::max(1, x2 - x1 + 1);  //
        if (segW < kMinTextStripePx) {  //
            continue;  // too narrow for readable text
        }  //
        QRect segRect(x1, y0, segW, barH);  //

        QColor top;  //
        QColor bottom;  //
        region_fill_colors(r, top, bottom);  //
        const QString& raw = r.label;  // Free hole / Unused gap / P1:Code (set in build_timeline)
        const QString elided = bfm.elidedText(raw, Qt::ElideMiddle, segW - 8);  // fit width with margin
        if (elided.isEmpty()) {  //
            continue;  //
        }  //

        const QColor ink = text_color_for_fill(top, bottom);  //
        const QColor shadow(0, 0, 0, ink.lightness() > 128 ? 55 : 90);  // subtle halo for contrast
        for (int dx = -1; dx <= 1; ++dx) {  // thin outline
            for (int dy = -1; dy <= 1; ++dy) {  //
                if (dx == 0 && dy == 0) {  //
                    continue;  //
                }  //
                painter.setPen(shadow);  //
                painter.drawText(segRect.translated(dx, dy), Qt::AlignCenter, elided);  //
            }  //
        }  //
        painter.setPen(ink);  //
        painter.drawText(segRect, Qt::AlignCenter, elided);  // main caption on stripe
    }  // end caption pass

    // Axis labels
    QFont axisFont;  // platform default family
    axisFont.setPointSize(9);  // axis size
    axisFont.setWeight(QFont::DemiBold);  // emphasize endpoints
    painter.setFont(axisFont);  // apply
    painter.setPen(QColor(200, 210, 225));  // light axis text on dark theme
    painter.drawText(QRect(x0, axisY, w / 2, 16), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("0"));  // start
    painter.drawText(QRect(x0 + w / 2, axisY, w / 2, 16), Qt::AlignRight | Qt::AlignVCenter,  // end label
                       QString::number(total - 1) + QStringLiteral("  (end)"));  // last index

    // Legend row — quick key for colors
    const int legY = axisY + 18;  // below axis
    int legX = x0;  // cursor for legend items
    QFont legFont;  // legend text
    legFont.setPointSize(8);  // compact legend
    painter.setFont(legFont);  // apply legend font

    QLinearGradient gUnav(QPoint(legX, legY), QPoint(legX, legY + 14));  // sample unavailable palette
    gUnav.setColorAt(0, QColor(142, 150, 168));  // match Unavailable top
    gUnav.setColorAt(1, QColor(98, 106, 128));  // match Unavailable bottom
    legend_item(painter, legX, legY, gUnav, QStringLiteral("Unused / gap"), legFont);  //

    QLinearGradient gFree(QPoint(legX, legY), QPoint(legX, legY + 14));  // free hole palette
    gFree.setColorAt(0, QColor(110, 220, 190));  // match Free top
    gFree.setColorAt(1, QColor(46, 168, 140));  // match Free bottom
    legend_item(painter, legX, legY, gFree, QStringLiteral("Free hole"), legFont);  //

    QLinearGradient gAlloc(QPoint(legX, legY), QPoint(legX, legY + 14));  // sample allocated (demo hue)
    const QColor demoAlloc = color_for_allocated(QStringLiteral("demo:segment"));  // stable demo chip
    gAlloc.setColorAt(0, demoAlloc.lighter(112));  //
    gAlloc.setColorAt(1, demoAlloc.darker(108));  //
    legend_item(painter, legX, legY, gAlloc, QStringLiteral("Allocated (per segment)"), legFont);  //
}  // end paintEvent
