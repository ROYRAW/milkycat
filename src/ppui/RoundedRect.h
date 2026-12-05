/*
 *  ppui/RoundedRect.h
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

#pragma once

#include "GraphicsAbstract.h"
#include <vector>

namespace PPShapes
{
	// Sample coverage within each backing pixel, including at fractional scales.
	template<class Contains>
	std::vector<pp_uint8> makeMask(const PPRect& pixels, float scaleX, float scaleY,
				   const Contains& contains)
	{
		if (pixels.width() <= 0 || pixels.height() <= 0)
			return {};

		constexpr int samples = 8;
		std::vector<pp_uint8> mask(static_cast<std::size_t>(pixels.width()) * pixels.height());
		auto* coverage = mask.data();
		for (int y = 0; y < pixels.height(); ++y)
		{
			for (int x = 0; x < pixels.width(); ++x)
			{
				int inside = 0;
				for (int sy = 0; sy < samples; ++sy)
					for (int sx = 0; sx < samples; ++sx)
						inside += contains((x + (sx + 0.5f) / samples) * scaleX,
										   (y + (sy + 0.5f) / samples) * scaleY);
				*coverage++ = (inside * 255 + samples * samples / 2) / (samples * samples);
			}
		}
		return mask;
	}

	template<class Contains>
	void paintMask(PPGraphicsAbstract* g, const PPRect& pixels, float scaleX, float scaleY,
				   const Contains& contains)
	{
		const auto mask = makeMask(pixels, scaleX, scaleY, contains);
		if (!mask.empty())
			g->drawBackingMask(mask.data(), pixels);
	}

	inline void fillRoundedRect(PPGraphicsAbstract* g, const PPRect& rect, int radius,
						 const PPColor* background = nullptr)
	{
		if (rect.width() <= 2 * radius || rect.height() <= 2 * radius)
		{
			g->fill(rect);
			return;
		}

		g->fill(PPRect(rect.x1 + radius, rect.y1, rect.x2 - radius, rect.y2));
		g->fill(PPRect(rect.x1, rect.y1 + radius, rect.x1 + radius, rect.y2 - radius));
		g->fill(PPRect(rect.x2 - radius, rect.y1 + radius, rect.x2, rect.y2 - radius));

		const PPColor foreground = g->getColor();
		for (int row = 0; row < 2; ++row)
		{
			for (int col = 0; col < 2; ++col)
			{
				const int x = col ? rect.x2 - radius : rect.x1;
				const int y = row ? rect.y2 - radius : rect.y1;
				const PPRect corner(x, y, x + radius, y + radius);
				const auto pixels = g->backingRect(corner);
				// Partial repaints omit the panel. Restore its color before blending.
				if (background)
				{
					g->setColor(*background);
					g->fill(corner);
					g->setColor(foreground);
				}
				if (pixels.width() <= 0 || pixels.height() <= 0)
					continue;
				paintMask(g, pixels, float(radius) / pixels.width(), float(radius) / pixels.height(),
						  [=](float px, float py)
						  {
							  const float dx = col ? px : radius - px;
							  const float dy = row ? py : radius - py;
							  return dx * dx + dy * dy <= radius * radius;
						  });
			}
		}
	}

}
