/*
 *  ppui/Graphics.h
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

/////////////////////////////////////////////////////////////////
//
//	Graphics class
//
/////////////////////////////////////////////////////////////////
#ifndef __GRAPHICS_H__
#define __GRAPHICS_H__

#include "GraphicsAbstract.h"

class PPGraphicsFrameBuffer : public PPGraphicsAbstract
{
protected:
	pp_int32 pitch;
	pp_uint8* buffer;

	void blendGlyphAlpha(const pp_uint8* mask, pp_int32 w, pp_int32 h, pp_int32 maskPitch,
						 pp_int32 x, pp_int32 y, pp_int32 bytesPerPixel,
						 pp_uint32 redShift, pp_uint32 greenShift, pp_uint32 blueShift,
						 pp_uint32 redMax = 255, pp_uint32 greenMax = 255, pp_uint32 blueMax = 255);

public:
	PPGraphicsFrameBuffer(pp_int32 w, pp_int32 h, pp_int32 p, void* buff) :
		PPGraphicsAbstract(w, h),
		pitch(p), buffer((pp_uint8*)buff)
	{
	}

	void setBufferProperties(pp_int32 p, void* buff)
	{
		pitch = p;
		buffer = (pp_uint8*)buff;
	}
};

#define __EMPTY__

#define SUBCLASS_GRAPHICS(baseclass, prologue, name, epilogue) \
class name : public baseclass \
{ \
private: \
	prologue \
public: \
	name(pp_int32 w, pp_int32 h, pp_int32 p, void* buff); \
	virtual void setPixel(pp_int32 x, pp_int32 y); \
	virtual void setPixel(pp_int32 x, pp_int32 y, const PPColor& color); \
	virtual void fill(PPRect r); \
	virtual void fill(); \
	virtual void drawHLine(pp_int32 x1, pp_int32 x2, pp_int32 y); \
	virtual void drawVLine(pp_int32 y1, pp_int32 y2, pp_int32 x); \
	virtual void drawLine(pp_int32 x1, pp_int32 y1, pp_int32 x2, pp_int32 y2); \
	virtual void drawAntialiasedLine(pp_int32 x1, pp_int32 y1, pp_int32 x2, pp_int32 y2); \
	virtual void blit(const pp_uint8* src, const PPPoint& p, const PPSize& size, pp_uint32 pitch, pp_uint32 bpp, pp_int32 intensity = 256); \
	virtual void drawChar(pp_uint8 chr, pp_int32 x, pp_int32 y, bool underlined = false); \
	virtual void drawString(const char* str, pp_int32 x, pp_int32 y, bool underlined = false); \
	virtual void drawStringVertical(const char* str, pp_int32 x, pp_int32 y, bool underlined = false); \
	virtual void drawGlyphAlpha(const pp_uint8* mask, pp_int32 w, pp_int32 h, pp_int32 maskPitch, pp_int32 x, pp_int32 y); \
	epilogue \
}; \

// trans is level of transparency - 0 = opaque, 255 = transparent
static inline void set_pixel_transp(PPGraphicsAbstract* g, pp_int32 x, pp_int32 y, PPColor* col, unsigned char trans)
{
	PPColor newColor;
	newColor.r = (col->r * (unsigned int)(255-trans))>>8;
	newColor.g = (col->g * (unsigned int)(255-trans))>>8;
	newColor.b = (col->b * (unsigned int)(255-trans))>>8;
	g->setPixel(x, y, newColor);
}

// used for win32
SUBCLASS_GRAPHICS(PPGraphicsFrameBuffer, __EMPTY__, PPGraphics_BGR24, __EMPTY__)
// Paint in logical coordinates into a physical BGR24 framebuffer.
class PPGraphics_ScaledBGR24 : public PPGraphics_BGR24
{
public:
	PPGraphics_ScaledBGR24(pp_int32 width, pp_int32 height, pp_int32 pixelWidth,
						   pp_int32 pixelHeight, pp_int32 pitch, void* buffer);

	static pp_int32 logicalCoordinate(pp_int32 pixel, pp_int32 logicalExtent, pp_int32 physicalExtent);

	void setPixel(pp_int32 x, pp_int32 y) override;
	void setPixel(pp_int32 x, pp_int32 y, const PPColor& color) override;
	void fill(PPRect rect) override;
	void fill() override;
	void drawHLine(pp_int32 x1, pp_int32 x2, pp_int32 y) override;
	void drawVLine(pp_int32 y1, pp_int32 y2, pp_int32 x) override;
	void drawLine(pp_int32 x1, pp_int32 y1, pp_int32 x2, pp_int32 y2) override;
	void drawAntialiasedLine(pp_int32 x1, pp_int32 y1, pp_int32 x2, pp_int32 y2) override;
	void blit(const pp_uint8* src, const PPPoint& pos, const PPSize& size,
			  pp_uint32 pitch, pp_uint32 bpp, pp_int32 intensity = 256) override;
	void drawChar(pp_uint8 ch, pp_int32 x, pp_int32 y, bool underlined = false) override;
	void drawGlyphAlpha(const pp_uint8* mask, pp_int32 w, pp_int32 h, pp_int32 pitch,
						pp_int32 x, pp_int32 y) override;
	pp_int32 getRenderFontSize(pp_int32 logicalSize) const override;
	void setPhysicalOffsetY(pp_int32 offset) override { physicalOffsetY = offset; }
	pp_int32 getPhysicalOffsetY() const override { return physicalOffsetY; }
	double getPhysicalScaleFactor() const override { return static_cast<double>(pixelHeight) / (height > 0 ? height : 1); }
	void drawRenderGlyph(const pp_uint8* mask, pp_int32 w, pp_int32 h, pp_int32 pitch,
						 pp_int32 x, pp_int32 baseline, pp_int32 offsetX, pp_int32 offsetY,
						 const PPRect& cell) override;

protected:
	void validateRect() override;

private:
	const pp_int32 pixelWidth, pixelHeight;
	PPGraphics_BGR24 physical;
	pp_int32 physicalOffsetY = 0;

	pp_int32 pixelX(pp_int32 x) const;
	pp_int32 pixelY(pp_int32 y) const;
	pp_int32 pixelYUnshifted(pp_int32 y) const;
	PPRect backingRect(const PPRect& rect) const override;
	void drawBackingMask(const pp_uint8* mask, const PPRect& rect) override;
};

// OSX (carbon, 32 bits with alpha channel)
SUBCLASS_GRAPHICS(PPGraphicsFrameBuffer, __EMPTY__, PPGraphics_ARGB32, __EMPTY__)
// used for wince (GAPI)
SUBCLASS_GRAPHICS(PPGraphicsFrameBuffer, __EMPTY__, PPGraphics_16BIT, __EMPTY__)
// OSX (carbon, 16 bit color, one unused bit)
SUBCLASS_GRAPHICS(PPGraphicsFrameBuffer, __EMPTY__, PPGraphics_15BIT, __EMPTY__)
// currently unused, big endian compatible version of PPGraphics_BGR24
SUBCLASS_GRAPHICS(PPGraphicsFrameBuffer, __EMPTY__, PPGraphics_BGR24_SLOW, __EMPTY__)

#define PROLOGUE \
	pp_uint32 bitPosR, bitPosG, bitPosB;

#define EPILOGUE \
	void setComponentBitpositions(pp_uint32 bitPosR, pp_uint32 bitPosG, pp_uint32 bitPosB) \
	{ \
		this->bitPosR = bitPosR; this->bitPosG = bitPosG; this->bitPosB = bitPosB; \
	}

// used in the SDL port, arbitrary bit positions but a little bit slower than the rest
SUBCLASS_GRAPHICS(PPGraphicsFrameBuffer, PROLOGUE, PPGraphics_24bpp_generic, EPILOGUE)
SUBCLASS_GRAPHICS(PPGraphicsFrameBuffer, PROLOGUE, PPGraphics_32bpp_generic, EPILOGUE)

#undef EPILOGUE
#undef PROLOGUE

#undef SUBCLASS_GRAPHICSABSTRACT

#undef __EMPTY__

#endif
