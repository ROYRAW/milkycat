/*
 *  ppui/VectorFont.h
 *
 *  Copyright 2026 MilkyCat Contributors
 *
 *  This file is part of MilkyCat.
 *
 *  MilkyCat is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  MilkyCat is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with MilkyCat.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#ifndef VECTORFONT__H
#define VECTORFONT__H

#include "BasicTypes.h"
#include <vector>

class PPFont;
class PPGraphicsAbstract;

enum class FontRole : pp_uint8
{
	PatternMono = 0,
	UiRegular,
	UiMedium,
	UiSemibold,
	Count
};

struct CachedGlyph
{
	pp_int32 width = 0;
	pp_int32 height = 0;
	pp_int32 pitch = 0;
	pp_int32 bearingX = 0;
	pp_int32 bearingY = 0;
	pp_int32 advance = 0;
	std::vector<pp_uint8> alpha;
};

class PPVectorFontManager
{
public:
	static PPVectorFontManager* getInstance();

	bool initialize();
	void shutdown();

	bool isInitialized() const { return initialized; }
	bool isRoleAvailable(FontRole role) const;

	const CachedGlyph* getGlyph(FontRole role, pp_int32 pixelSize, pp_int32 scaleFactor, pp_uint32 codepoint);

	// Text uses the tracker byte encoding. Positions and widths are framebuffer pixels.
	pp_int32 measureStringWidth(FontRole role, pp_int32 pixelSize, pp_int32 scaleFactor, const char* str, PPFont* fallbackFont = NULL);

	void drawString(PPGraphicsAbstract* g,
					FontRole role,
					pp_int32 pixelSize,
					pp_int32 scaleFactor,
					const char* str,
					pp_int32 x,
					pp_int32 y,
					PPFont* fallbackFont = NULL,
					bool underlined = false);

	static bool isTrackerControlGlyph(pp_uint8 chr);

private:
	friend class PPUIText;
	PPVectorFontManager();
	~PPVectorFontManager();

	struct Impl;
	Impl* impl;
	bool initialized;

	PPVectorFontManager(const PPVectorFontManager&) = delete;
	PPVectorFontManager& operator=(const PPVectorFontManager&) = delete;
};

// Text used by PPUI controls. Byte offsets match the existing editable fields.
class PPUIText
{
public:
	PPUIText(FontRole role, PPFont* bitmap, bool allowModern = true, bool naturalAdvance = false);

	static void setModernEnabled(bool enabled);
	static bool isModernEnabled();

	bool isModern() const { return glyphs != nullptr; }
	pp_int32 getStrWidth(const char* text, pp_int32 length = -1) const;
	pp_int32 getColumnAt(const char* text, pp_int32 x) const;
	PPString shrinkString(const PPString& text, pp_int32 width, bool middle = false) const;
	void draw(PPGraphicsAbstract* g, const char* text, pp_int32 x, pp_int32 y, bool underlined = false) const;

private:
	friend class PPVectorFontManager;
	struct Glyphs;
	PPFont* bitmap;
	FontRole role;
	const Glyphs* glyphs;
	bool naturalAdvance;

	pp_int32 advance(pp_uint8 ch) const;
};

#endif
