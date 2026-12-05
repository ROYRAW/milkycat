/*
 *  ppui/Graphics_ScaledBGR24.cpp
 *
 *  Copyright 2009 Peter Barth
 *
 *  This file is part of Milkytracker.
 *
 *  Milkytracker is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  Milkytracker is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with Milkytracker.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "Graphics.h"
#include "Font.h"

#include <algorithm>
#include <vector>

PPGraphics_ScaledBGR24::PPGraphics_ScaledBGR24(pp_int32 width, pp_int32 height, pp_int32 pixelWidth,
											 pp_int32 pixelHeight, pp_int32 pitch, void* buffer) :
	PPGraphics_BGR24(width, height, pitch, buffer),
	pixelWidth(pixelWidth), pixelHeight(pixelHeight),
	physical(pixelWidth, pixelHeight, pitch, buffer)
{
	setRect(0, 0, width, height);
}

namespace
{
	pp_int32 scaleCoordinate(pp_int32 value, pp_int32 logical, pp_int32 physical)
	{
		const auto numerator = static_cast<pp_int64>(value) * physical;
		// Floor negative coordinates so clipped areas obey the same pixel boundaries.
		return (numerator < 0 ? numerator - logical + 1 : numerator) / logical;
	}
}

pp_int32 PPGraphics_ScaledBGR24::logicalCoordinate(pp_int32 pixel, pp_int32 logicalExtent, pp_int32 physicalExtent)
{
	if (pixel < 0 || physicalExtent <= 0)
		return 0;
	if (pixel >= physicalExtent)
		return logicalExtent;

	// Invert floor(logical * physical / logicalExtent) at the snapped pixel boundary.
	return ((static_cast<pp_int64>(pixel) + 1) * logicalExtent - 1) / physicalExtent;
}

pp_int32 PPGraphics_ScaledBGR24::pixelX(pp_int32 x) const
{
	return scaleCoordinate(x, width, pixelWidth);
}

pp_int32 PPGraphics_ScaledBGR24::pixelY(pp_int32 y) const
{
	return scaleCoordinate(y, height, pixelHeight) + physicalOffsetY;
}

pp_int32 PPGraphics_ScaledBGR24::pixelYUnshifted(pp_int32 y) const
{
	return scaleCoordinate(y, height, pixelHeight);
}

PPRect PPGraphics_ScaledBGR24::backingRect(const PPRect& rect) const
{
	return PPRect(pixelX(rect.x1), pixelY(rect.y1), pixelX(rect.x2), pixelY(rect.y2));
}

void PPGraphics_ScaledBGR24::drawBackingMask(const pp_uint8* mask, const PPRect& rect)
{
	physical.setColor(currentColor);
	physical.drawGlyphAlpha(mask, rect.width(), rect.height(), rect.width(), rect.x1, rect.y1);
}

void PPGraphics_ScaledBGR24::validateRect()
{
	PPGraphicsAbstract::validateRect();
	// The clip remains fixed in logical content space; only drawing is shifted.
	physical.setRect(PPRect(pixelX(currentClipRect.x1), pixelYUnshifted(currentClipRect.y1),
							pixelX(currentClipRect.x2), pixelYUnshifted(currentClipRect.y2)));
}

void PPGraphics_ScaledBGR24::setPixel(pp_int32 x, pp_int32 y)
{
	fill(PPRect(x, y, x + 1, y + 1));
}

void PPGraphics_ScaledBGR24::setPixel(pp_int32 x, pp_int32 y, const PPColor& color)
{
	physical.setColor(color);
	physical.fill(backingRect(PPRect(x, y, x + 1, y + 1)));
}

void PPGraphics_ScaledBGR24::fill(PPRect rect)
{
	physical.setColor(currentColor);
	physical.fill(backingRect(rect));
}

void PPGraphics_ScaledBGR24::fill()
{
	fill(currentClipRect);
}

void PPGraphics_ScaledBGR24::drawHLine(pp_int32 x1, pp_int32 x2, pp_int32 y)
{
	fill(PPRect(std::min(x1, x2), y, std::max(x1, x2), y + 1));
}

void PPGraphics_ScaledBGR24::drawVLine(pp_int32 y1, pp_int32 y2, pp_int32 x)
{
	fill(PPRect(x, std::min(y1, y2), x + 1, std::max(y1, y2)));
}

void PPGraphics_ScaledBGR24::drawLine(pp_int32 x1, pp_int32 y1, pp_int32 x2, pp_int32 y2)
{
	physical.setColor(currentColor);
	physical.drawLine(pixelX(x1), pixelY(y1), pixelX(x2), pixelY(y2));
}

void PPGraphics_ScaledBGR24::drawAntialiasedLine(pp_int32 x1, pp_int32 y1, pp_int32 x2, pp_int32 y2)
{
	physical.setColor(currentColor);
	physical.drawAntialiasedLine(pixelX(x1), pixelY(y1), pixelX(x2), pixelY(y2));
}

void PPGraphics_ScaledBGR24::drawChar(pp_uint8 ch, pp_int32 x, pp_int32 y, bool underlined)
{
	if (!currentFont)
		return;

	const pp_int32 w = currentFont->getCharWidth();
	const pp_int32 h = currentFont->getCharHeight();
	if (x + w <= currentClipRect.x1 || x >= currentClipRect.x2 ||
		y + h < currentClipRect.y1 || y >= currentClipRect.y2)
		return;

	for (pp_int32 row = 0; row < h; ++row)
	{
		pp_int32 start = -1;
		for (pp_int32 col = 0; col <= w; ++col)
		{
			if (col < w && currentFont->getPixelBit(ch, col, row))
			{
				if (start < 0)
					start = col;
			}
			else if (start >= 0)
			{
				drawHLine(x + start, x + col, y + row);
				start = -1;
			}
		}
	}
	if (underlined)
		drawHLine(x, x + w, y + h);
}

void PPGraphics_ScaledBGR24::blit(const pp_uint8* src, const PPPoint& pos, const PPSize& size,
								  pp_uint32 srcPitch, pp_uint32 bpp, pp_int32 intensity)
{
	// Bitmap assets retain their existing logical pixel grid.
	const pp_int32 top = std::max<pp_int32>(0, -pos.y);
	const pp_int32 bottom = std::min(size.height, height - pos.y);
	const pp_int32 left = std::max<pp_int32>(0, -pos.x);
	const pp_int32 right = std::min(size.width, width - pos.x);
	for (pp_int32 y = top; y < bottom; ++y)
	{
		const auto* line = src + y * srcPitch;
		for (pp_int32 x = left; x < right; ++x)
		{
			const auto* pixel = line + x * bpp;
			physical.setColor((pixel[0] * intensity) >> 8, (pixel[1] * intensity) >> 8,
							  (pixel[2] * intensity) >> 8);
			physical.fill(backingRect(PPRect(pos.x + x, pos.y + y, pos.x + x + 1, pos.y + y + 1)));
		}
	}
}

void PPGraphics_ScaledBGR24::drawGlyphAlpha(const pp_uint8* mask, pp_int32 w, pp_int32 h,
											pp_int32 pitch, pp_int32 x, pp_int32 y)
{
	// Legacy masks have logical dimensions. New text uses drawRenderGlyph directly.
	if (!mask || w <= 0 || h <= 0 || pitch < w)
		return;
	const auto dest = backingRect(PPRect(x, y, x + w, y + h));
	if (dest.width() <= 0 || dest.height() <= 0)
		return;
	std::vector<pp_uint8> pixels(static_cast<std::size_t>(dest.width()) * dest.height());
	for (pp_int32 row = 0; row < h; ++row)
		for (pp_int32 col = 0; col < w; ++col)
		{
			const pp_int32 begin = pixelX(x + col) - dest.x1;
			const pp_int32 end = pixelX(x + col + 1) - dest.x1;
			for (pp_int32 destRow = pixelY(y + row); destRow < pixelY(y + row + 1); ++destRow)
			{
				auto* line = pixels.data() + (destRow - dest.y1) * dest.width();
				std::fill(line + begin, line + end, mask[row * pitch + col]);
			}
		}
	physical.setColor(currentColor);
	physical.drawGlyphAlpha(pixels.data(), dest.width(), dest.height(), dest.width(), dest.x1, dest.y1);
}

pp_int32 PPGraphics_ScaledBGR24::getRenderFontSize(pp_int32 logicalSize) const
{
	return std::max<pp_int32>(1, (static_cast<pp_int64>(logicalSize) * pixelHeight + height / 2) / height);
}

void PPGraphics_ScaledBGR24::drawRenderGlyph(const pp_uint8* mask, pp_int32 w, pp_int32 h, pp_int32 pitch,
											 pp_int32 x, pp_int32 baseline, pp_int32 offsetX, pp_int32 offsetY,
											 const PPRect& cell)
{
	const auto rect = backingRect(cell);
	const pp_int32 px = std::max(rect.x1, std::min(pixelX(x) + offsetX, rect.x2 - w));
	const pp_int32 py = std::max(rect.y1, std::min(pixelY(baseline) + offsetY, rect.y2 - h));
	physical.setColor(currentColor);
	physical.drawGlyphAlpha(mask, std::min(w, rect.width()), std::min(h, rect.height()), pitch, px, py);
}
