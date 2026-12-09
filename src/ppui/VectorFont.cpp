/*
 *  ppui/VectorFont.cpp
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

#include "VectorFont.h"
#include "Font.h"
#include "GraphicsAbstract.h"

#include <ft2build.h>
#include FT_FREETYPE_H

#include <algorithm>
#include <array>
#include <map>
#include <limits>
#include <string>
#include <unordered_map>
#include <utility>

#ifdef __APPLE__
#include <mach-o/dyld.h>
#elif defined(_WIN32)
#include <cstdio>
#include <memory>
#include <windows.h>
#endif

namespace
{
	struct GlyphKey
	{
		pp_uint8 role;
		pp_int32 pixelSize;
		pp_int32 scaleFactor;
		pp_uint32 codepoint;

		bool operator==(const GlyphKey& other) const
		{
			return role == other.role &&
				   pixelSize == other.pixelSize &&
				   scaleFactor == other.scaleFactor &&
				   codepoint == other.codepoint;
		}
	};

	struct GlyphKeyHash
	{
		std::size_t operator()(const GlyphKey& k) const
		{
			std::size_t h = std::hash<pp_uint8>{}(k.role);
			h ^= std::hash<pp_int32>{}(k.pixelSize) + 0x9e3779b9 + (h << 6) + (h >> 2);
			h ^= std::hash<pp_int32>{}(k.scaleFactor) + 0x9e3779b9 + (h << 6) + (h >> 2);
			h ^= std::hash<pp_uint32>{}(k.codepoint) + 0x9e3779b9 + (h << 6) + (h >> 2);
			return h;
		}
	};

	const char* getFontFileName(FontRole role)
	{
		switch (role)
		{
			case FontRole::PatternMono: return "JetBrainsMono-Regular.ttf";
			case FontRole::UiRegular:   return "Geist-Regular.ttf";
			case FontRole::UiMedium:    return "Geist-Medium.ttf";
			case FontRole::UiSemibold:  return "Geist-SemiBold.ttf";
			default:                    return NULL;
		}
	}

	std::string bundleFontDirectory()
	{
#ifdef __APPLE__
		uint32_t size = 0;
		char empty = 0;
		_NSGetExecutablePath(&empty, &size);
		std::vector<char> executable(size);
		if (_NSGetExecutablePath(executable.data(), &size) == 0)
		{
			const std::string path(executable.data());
			const auto slash = path.find_last_of('/');
			if (slash != std::string::npos)
				return path.substr(0, slash) + "/../Resources/fonts/";
		}
#endif
		return {};
	}

#ifdef _WIN32
	std::wstring executableFontDirectory()
	{
		std::wstring executable(MAX_PATH, L'\0');
		for (;;)
		{
			const DWORD size = static_cast<DWORD>(executable.size());
			const DWORD length = GetModuleFileNameW(nullptr, &executable[0], size);
			if (length == 0)
				return {};
			if (length < size)
			{
				const auto slash = executable.find_last_of(L'\\', length - 1);
				if (slash != std::wstring::npos)
					return executable.substr(0, slash + 1) + L"resources\\fonts\\";
				return {};
			}
			executable.resize(executable.size() * 2);
		}
	}

	bool loadWindowsFont(FT_Library library, const std::wstring& directory,
						 const char* name, FT_Face& face, std::vector<FT_Byte>& bytes)
	{
		const std::wstring path = directory + std::wstring(name, name + std::char_traits<char>::length(name));
		std::unique_ptr<std::FILE, decltype(&std::fclose)> file(_wfopen(path.c_str(), L"rb"), std::fclose);
		if (!file || std::fseek(file.get(), 0, SEEK_END) != 0)
			return false;

		const long length = std::ftell(file.get());
		if (length <= 0 || std::fseek(file.get(), 0, SEEK_SET) != 0)
			return false;

		const auto size = static_cast<std::size_t>(length);
		bytes.resize(size);
		if (std::fread(bytes.data(), 1, size, file.get()) == size &&
			FT_New_Memory_Face(library, bytes.data(), length, 0, &face) == 0)
			return true;

		bytes.clear();
		return false;
	}
#endif

	void drawBitmapGlyph(PPGraphicsAbstract& g, const PPFont& font, pp_uint8 chr,
						 pp_int32 x, pp_int32 y, pp_int32 scale)
	{
		const auto width = static_cast<pp_int32>(font.getCharWidth());
		const auto height = static_cast<pp_int32>(font.getCharHeight());
		if (chr == 0xf4)
		{
			g.fill(PPRect(x + (width / 2) * scale, y + (height / 2) * scale,
						  x + (width / 2 + 1) * scale, y + (height / 2 + 1) * scale));
			return;
		}
		for (pp_int32 row = 0; row < height; ++row)
			for (pp_int32 col = 0; col < width; ++col)
				if (font.getPixelBit(chr, col, row))
					g.fill(PPRect(x + col * scale, y + row * scale,
								  x + (col + 1) * scale, y + (row + 1) * scale));
	}

}

struct PPUIText::Glyphs
{
	std::array<const CachedGlyph*, 128> letters{};
	pp_int32 pixelSize = 0;
	pp_int32 baseline = 0;
	pp_int32 fixedAdvance = 0;
};

struct PPVectorFontManager::Impl
{
	bool modernUiText = true;
	std::map<std::pair<FontRole, pp_uint32>, PPUIText::Glyphs> uiLayouts;
	FT_Library library = NULL;
	FT_Face faces[static_cast<pp_uint8>(FontRole::Count)] = {};
#ifdef _WIN32
	std::array<std::vector<FT_Byte>, static_cast<pp_uint8>(FontRole::Count)> fontBytes;
#endif
	std::unordered_map<GlyphKey, CachedGlyph, GlyphKeyHash> cache;
};

PPVectorFontManager* PPVectorFontManager::getInstance()
{
	static PPVectorFontManager instance;
	return &instance;
}

PPVectorFontManager::PPVectorFontManager() :
	impl(new Impl()),
	initialized(false)
{
}

PPVectorFontManager::~PPVectorFontManager()
{
	shutdown();
	delete impl;
	impl = NULL;
}

bool PPVectorFontManager::initialize()
{
	if (initialized)
		return true;

	if (FT_Init_FreeType(&impl->library) != 0)
	{
		impl->library = NULL;
		return false;
	}

	const std::string bundle = bundleFontDirectory();
	const std::string directories[] = { bundle, "resources/fonts/", "../resources/fonts/" };
#ifdef _WIN32
	const auto executableDirectory = executableFontDirectory();
#endif
	for (pp_uint8 i = 0; i < static_cast<pp_uint8>(FontRole::Count); ++i)
	{
		const char* name = getFontFileName(static_cast<FontRole>(i));
#ifdef _WIN32
		if (!executableDirectory.empty() &&
			loadWindowsFont(impl->library, executableDirectory, name, impl->faces[i], impl->fontBytes[i]))
		{
			initialized = true;
			continue;
		}
#endif
		for (const auto& directory : directories)
		{
			if (!directory.empty() &&
				FT_New_Face(impl->library, (directory + name).c_str(), 0, &impl->faces[i]) == 0)
			{
				initialized = true;
				break;
			}
		}
	}

	if (!initialized)
		shutdown();
	return initialized;
}

void PPVectorFontManager::shutdown()
{
	if (!impl)
		return;

	impl->uiLayouts.clear();
	impl->cache.clear();
	for (pp_uint8 i = 0; i < static_cast<pp_uint8>(FontRole::Count); i++)
	{
		if (impl->faces[i] != NULL)
		{
			FT_Done_Face(impl->faces[i]);
			impl->faces[i] = NULL;
		}
#ifdef _WIN32
		impl->fontBytes[i].clear();
#endif
	}

	if (impl->library != NULL)
	{
		FT_Done_FreeType(impl->library);
		impl->library = NULL;
	}
	initialized = false;
}

bool PPVectorFontManager::isRoleAvailable(FontRole role) const
{
	const pp_uint8 idx = static_cast<pp_uint8>(role);
	if (idx >= static_cast<pp_uint8>(FontRole::Count))
		return false;
	return impl->faces[idx] != NULL;
}

bool PPVectorFontManager::isTrackerControlGlyph(pp_uint8 chr)
{
	// Preserve classic tracker UI symbols (ellipsis, arrows, checkmark, control chars)
	return chr < 0x20 || chr >= 0x7F;
}

const CachedGlyph* PPVectorFontManager::getGlyph(FontRole role, pp_int32 pixelSize, pp_int32 scaleFactor, pp_uint32 codepoint)
{
	if (!isRoleAvailable(role) || pixelSize <= 0)
		return NULL;

	if (scaleFactor < 1)
		scaleFactor = 1;

	const GlyphKey key{ static_cast<pp_uint8>(role), pixelSize, scaleFactor, codepoint };
	auto it = impl->cache.find(key);
	if (it != impl->cache.end())
		return &it->second;

	FT_Face face = impl->faces[static_cast<pp_uint8>(role)];
	if (pixelSize > std::numeric_limits<pp_int32>::max() / scaleFactor)
		return NULL;
	const pp_int32 scaledPx = pixelSize * scaleFactor;
	if (FT_Set_Pixel_Sizes(face, 0, static_cast<FT_UInt>(scaledPx)) != 0)
		return NULL;

	const FT_UInt index = FT_Get_Char_Index(face, codepoint);
	if (index == 0 || FT_Load_Glyph(face, index, FT_LOAD_RENDER | FT_LOAD_NO_BITMAP) != 0)
		return NULL;

	FT_GlyphSlot slot = face->glyph;
	CachedGlyph glyph;
	glyph.width = static_cast<pp_int32>(slot->bitmap.width);
	glyph.height = static_cast<pp_int32>(slot->bitmap.rows);
	glyph.pitch = glyph.width;
	glyph.bearingX = slot->bitmap_left;
	glyph.bearingY = slot->bitmap_top;
	glyph.advance = static_cast<pp_int32>(slot->advance.x / 64);

	if (glyph.width > 0 && glyph.height > 0)
	{
		const FT_Bitmap& bitmap = slot->bitmap;
		if (bitmap.pixel_mode != FT_PIXEL_MODE_GRAY || bitmap.num_grays != 256)
			return NULL;

		glyph.alpha.reserve(static_cast<std::size_t>(glyph.width) * glyph.height);
		for (pp_int32 row = 0; row < glyph.height; ++row)
		{
			const auto* src = bitmap.buffer + static_cast<pp_int64>(row) * bitmap.pitch;
			glyph.alpha.insert(glyph.alpha.end(), src, src + glyph.width);
		}
	}

	auto inserted = impl->cache.emplace(key, std::move(glyph));
	return &inserted.first->second;
}

pp_int32 PPVectorFontManager::measureStringWidth(FontRole role, pp_int32 pixelSize, pp_int32 scaleFactor, const char* str, PPFont* fallbackFont)
{
	if (!str)
		return 0;
	if (!fallbackFont)
		fallbackFont = PPFont::getFont(PPFont::FONT_SYSTEM);

	scaleFactor = std::max<pp_int32>(1, scaleFactor);
	const pp_int32 bitmapAdvance = fallbackFont->getCharWidth() * scaleFactor;
	pp_int32 widestLine = 0;
	pp_int32 lineWidth = 0;
	for (const auto* p = reinterpret_cast<const pp_uint8*>(str); *p; ++p)
	{
		if (*p == '\n')
		{
			widestLine = std::max(widestLine, lineWidth);
			lineWidth = 0;
			continue;
		}
		const auto* glyph = isTrackerControlGlyph(*p) ? NULL : getGlyph(role, pixelSize, scaleFactor, *p);
		lineWidth += glyph ? glyph->advance : bitmapAdvance;
	}
	return std::max(widestLine, lineWidth);
}

void PPVectorFontManager::drawString(PPGraphicsAbstract* g, FontRole role, pp_int32 pixelSize,
									pp_int32 scaleFactor, const char* str, pp_int32 x, pp_int32 y,
									PPFont* fallbackFont, bool underlined)
{
	if (!g || !str)
		return;
	if (!fallbackFont)
		fallbackFont = PPFont::getFont(PPFont::FONT_SYSTEM);

	scaleFactor = std::max<pp_int32>(1, scaleFactor);
	const pp_int32 bitmapAdvance = fallbackFont->getCharWidth() * scaleFactor;
	const pp_int32 bitmapHeight = fallbackFont->getCharHeight() * scaleFactor;
	const pp_int32 baselineOffset = std::max<pp_int32>(0, pixelSize) * scaleFactor;
	const pp_int32 lineHeight = std::max(bitmapHeight, baselineOffset + scaleFactor);
	pp_int32 cursorX = x;

	for (const auto* p = reinterpret_cast<const pp_uint8*>(str); *p; ++p)
	{
		if (*p == '\n')
		{
			cursorX = x;
			y += lineHeight;
			continue;
		}

		const auto* glyph = isTrackerControlGlyph(*p) ? NULL : getGlyph(role, pixelSize, scaleFactor, *p);
		if (glyph)
		{
			if (!glyph->alpha.empty())
				g->drawGlyphAlpha(glyph->alpha.data(), glyph->width, glyph->height, glyph->pitch,
								  cursorX + glyph->bearingX, y + baselineOffset - glyph->bearingY);
		}
		else
			drawBitmapGlyph(*g, *fallbackFont, *p, cursorX, y, scaleFactor);

		const pp_int32 advance = glyph ? glyph->advance : bitmapAdvance;
		const pp_int32 underlineY = y + (glyph ? baselineOffset : bitmapHeight);
		if (underlined && advance > 0)
			g->fill(PPRect(cursorX, underlineY, cursorX + advance, underlineY + scaleFactor));
		cursorX += advance;
	}
}



PPUIText::PPUIText(FontRole role, PPFont* bitmap, bool allowModern, bool naturalAdvance) :
	bitmap(bitmap),
	role(role),
	glyphs(nullptr),
	naturalAdvance(naturalAdvance)
{
	auto* fonts = PPVectorFontManager::getInstance();
	if (!allowModern || !fonts->impl->modernUiText || !fonts->isRoleAvailable(role))
		return;

	const pp_int32 height = bitmap->getCharHeight();
	const pp_int32 width = bitmap->getCharWidth();
	auto& layouts = fonts->impl->uiLayouts;
	const auto key = std::make_pair(role, bitmap->getFontId());
	auto found = layouts.find(key);
	if (found == layouts.end())
	{
		for (pp_int32 pixelSize = height + 2; pixelSize > 0; --pixelSize)
		{
			Glyphs layout;
			layout.fixedAdvance = role == FontRole::PatternMono ? width : 0;
			pp_int32 ascent = 0, descent = 0;
			bool fits = true;
			for (pp_int32 ch = 32; ch < 127; ++ch)
			{
				const auto* glyph = fonts->getGlyph(role, pixelSize, 1, ch);
				layout.letters[ch] = glyph;
				if (!glyph)
					continue;

				ascent = std::max(ascent, glyph->bearingY);
				descent = std::max(descent, glyph->height - glyph->bearingY);
				if (role == FontRole::PatternMono &&
					(std::max<pp_int32>(0, glyph->bearingX) + glyph->width > width || glyph->advance > width))
					fits = false;
			}
			if (fits && ascent > 0 && ascent + descent <= height)
			{
				layout.pixelSize = pixelSize;
				layout.baseline = ascent + (height - ascent - descent) / 2;
				found = layouts.emplace(key, layout).first;
				break;
			}
		}
	}
	if (found != layouts.end())
		glyphs = &found->second;
}

void PPUIText::setModernEnabled(bool enabled)
{
	PPVectorFontManager::getInstance()->impl->modernUiText = enabled;
}

bool PPUIText::isModernEnabled()
{
	return PPVectorFontManager::getInstance()->impl->modernUiText;
}

pp_int32 PPUIText::advance(pp_uint8 ch) const
{
	if (glyphs && glyphs->fixedAdvance && !naturalAdvance)
		return glyphs->fixedAdvance;
	if (glyphs && ch < glyphs->letters.size())
	{
		const auto* glyph = glyphs->letters[ch];
		if (glyph)
		{
			const pp_int32 left = std::min<pp_int32>(0, glyph->bearingX);
			return std::max(glyph->advance, glyph->bearingX + glyph->width) - left;
		}
	}
	return bitmap->getCharWidth();
}

pp_int32 PPUIText::getStrWidth(const char* text, pp_int32 length) const
{
	if (!text)
		return 0;
	pp_int32 width = 0, widest = 0;
	for (pp_int32 i = 0; (length < 0 || i < length) && text[i]; ++i)
	{
		if (text[i] == '\n')
		{
			widest = std::max(widest, width);
			width = 0;
		}
		else
			width += advance(static_cast<pp_uint8>(text[i]));
	}
	return std::max(width, widest);
}

pp_int32 PPUIText::getColumnAt(const char* text, pp_int32 x) const
{
	pp_int32 col = 0;
	while (text[col] && x >= advance(static_cast<pp_uint8>(text[col])))
	{
		x -= advance(static_cast<pp_uint8>(text[col]));
		++col;
	}
	return col;
}

PPString PPUIText::shrinkString(const PPString& text, pp_int32 width, bool middle) const
{
	if (width <= 0)
		return "";
	if (getStrWidth(text) <= width)
		return text;

	const pp_int32 ellipsisWidth = advance(0xef);
	if (ellipsisWidth > width)
		return text.subString(0, getColumnAt(text, width));

	const pp_int32 room = width - ellipsisWidth;
	const pp_int32 prefix = getColumnAt(text, middle ? room / 2 : room);
	pp_int32 suffix = text.length();
	pp_int32 remaining = room - getStrWidth(text, prefix);
	if (middle)
	{
		while (suffix > prefix && remaining >= advance(static_cast<pp_uint8>(text[suffix - 1])))
		{
			--suffix;
			remaining -= advance(static_cast<pp_uint8>(text[suffix]));
		}
	}
	PPString shortened(text, prefix);
	shortened.append(static_cast<char>(0xef));
	for (pp_int32 i = suffix; i < static_cast<pp_int32>(text.length()); ++i)
		shortened.append(text[i]);
	return shortened;
}

void PPUIText::draw(PPGraphicsAbstract* g, const char* text, pp_int32 x, pp_int32 y, bool underlined) const
{
	g->setFont(bitmap);
	if (!glyphs)
	{
		g->drawString(text, x, y, underlined);
		return;
	}

	const pp_int32 height = bitmap->getCharHeight();
	const pp_int32 renderSize = g->getRenderFontSize(glyphs->pixelSize);
	auto* fonts = PPVectorFontManager::getInstance();
	pp_int32 pen = x;
	for (const auto* ch = reinterpret_cast<const pp_uint8*>(text); *ch; ++ch)
	{
		if (*ch == '\n')
		{
			y += height;
			pen = x;
			continue;
		}
		const auto* glyph = *ch < glyphs->letters.size() ? glyphs->letters[*ch] : nullptr;
		const pp_int32 step = advance(*ch);
		if (glyph)
		{
			if (renderSize != glyphs->pixelSize)
				glyph = fonts->getGlyph(role, renderSize, 1, *ch);
			if (!glyph)
				g->drawChar(*ch, pen, y);
			else if (!glyph->alpha.empty())
				g->drawRenderGlyph(glyph->alpha.data(), glyph->width, glyph->height, glyph->pitch,
								   pen, y + glyphs->baseline, std::max<pp_int32>(0, glyph->bearingX),
								   -glyph->bearingY, PPRect(pen, y, pen + step, y + height));
		}
		else if (*ch == 0xf4)
			g->setPixel(pen + bitmap->getCharWidth() / 2, y + height / 2);
		else
			g->drawChar(*ch, pen, y);

		if (underlined && step > 0)
			g->fill(PPRect(pen, y + height, pen + step, y + height + 1));
		pen += step;
	}
}
