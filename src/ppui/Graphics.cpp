/*
 *  ppui/Graphics.cpp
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

#include <algorithm>
#include <cstring>

namespace
{
	pp_uint32 blendChannel(pp_uint32 pixel, pp_int32 color, pp_uint32 alpha,
						   pp_uint32 shift, pp_uint32 maxValue)
	{
		const pp_uint32 background = (pixel >> shift) & maxValue;
		const pp_uint32 foreground = static_cast<pp_uint32>(color) * (maxValue + 1) / 256;
		return ((background * (255 - alpha) + foreground * alpha + 127) / 255) << shift;
	}
}

void PPGraphicsFrameBuffer::blendGlyphAlpha(const pp_uint8* mask, pp_int32 w, pp_int32 h,
										  pp_int32 maskPitch, pp_int32 x, pp_int32 y,
										  pp_int32 bytesPerPixel, pp_uint32 redShift,
										  pp_uint32 greenShift, pp_uint32 blueShift,
										  pp_uint32 redMax, pp_uint32 greenMax, pp_uint32 blueMax)
{
	if (!buffer || !mask || w <= 0 || h <= 0 || maskPitch < w)
		return;

	const pp_int32 left = std::max(x, currentClipRect.x1);
	const pp_int32 top = std::max(y, currentClipRect.y1);
	const pp_int32 right = std::min<pp_int64>(static_cast<pp_int64>(x) + w, currentClipRect.x2);
	const pp_int32 bottom = std::min<pp_int64>(static_cast<pp_int64>(y) + h, currentClipRect.y2);
	if (left >= right || top >= bottom)
		return;

	const pp_uint32 rgbMask = (redMax << redShift) | (greenMax << greenShift) | (blueMax << blueShift);
	for (pp_int32 row = top; row < bottom; ++row)
	{
		const pp_uint8* coverage = mask + static_cast<pp_int64>(row - y) * maskPitch + (left - x);
		pp_uint8* dest = buffer + static_cast<pp_int64>(row) * pitch + left * bytesPerPixel;
		for (pp_int32 col = left; col < right; ++col, dest += bytesPerPixel, ++coverage)
		{
			if (*coverage == 0)
				continue;

			pp_uint32 pixel;
			if (bytesPerPixel == 3)
			{
#ifdef __BIG_ENDIAN__
				pixel = (dest[0] << 16) | (dest[1] << 8) | dest[2];
#else
				pixel = dest[0] | (dest[1] << 8) | (dest[2] << 16);
#endif
			}
			else if (bytesPerPixel == 2)
			{
				pp_uint16 packed;
				std::memcpy(&packed, dest, sizeof(packed));
				pixel = packed;
			}
			else
				std::memcpy(&pixel, dest, sizeof(pixel));

			pixel = (pixel & ~rgbMask) |
				blendChannel(pixel, currentColor.r, *coverage, redShift, redMax) |
				blendChannel(pixel, currentColor.g, *coverage, greenShift, greenMax) |
				blendChannel(pixel, currentColor.b, *coverage, blueShift, blueMax);

			if (bytesPerPixel == 3)
			{
#ifdef __BIG_ENDIAN__
				dest[0] = pixel >> 16;
				dest[1] = pixel >> 8;
				dest[2] = pixel;
#else
				dest[0] = pixel;
				dest[1] = pixel >> 8;
				dest[2] = pixel >> 16;
#endif
			}
			else if (bytesPerPixel == 2)
			{
				const pp_uint16 packed = static_cast<pp_uint16>(pixel);
				std::memcpy(dest, &packed, sizeof(packed));
			}
			else
				std::memcpy(dest, &pixel, sizeof(pixel));
		}
	}
}
