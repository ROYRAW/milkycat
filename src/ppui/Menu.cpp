/*
 *  ppui/Menu.cpp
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

/*
 *  PPMenu.cpp
 *  MilkyTracker
 *
 *  Created by Peter Barth on Fri Mar 04 2005.
 *
 */

#include "VectorFont.h"
#include <algorithm>
#include <cstring>
#include "Menu.h"
#include "Font.h"
#include "RoundedRect.h"
#include "ModernPopup.h"

// ------------- menu --------------------------------------------
PPMenu::PPMenu(PPFont* aFont, const PPColor& selectionColor, const PPColor& bgColor, bool bSubMenu/* = false*/) :
	font(aFont),
	backColor(&bgColor),
	borderColor(&selectionColor),
	selectionColor(&selectionColor),
	textBrightColor(NULL),
	textDarkColor(NULL),
	subMenu(bSubMenu),
	parentMenu(NULL),
  striped(false)
//borderColor(128, 128, 128)
{
}

static const char* menuShortcut(const PPMenu::Entry& entry)
{
	return std::strstr(entry.name.getStrBuffer(), " [ctrl+");
}

static pp_uint32 menuLabelLength(const PPMenu::Entry& entry)
{
	if (const auto* shortcut = menuShortcut(entry))
		return shortcut - entry.name.getStrBuffer();
	auto length = entry.name.length();
	if (entry.subMenu && length && (entry.name[length - 1] == '>' || entry.name[length - 1] == '\x10'))
	{
		--length;
		while (length && entry.name[length - 1] == ' ')
			--length;
	}
	return length;
}

pp_uint32 PPMenu::getMaxWidth(bool modern) const
{
	const PPUIText style(modern ? FontRole::UiRegular : FontRole::UiMedium, font);
	pp_uint32 maxWidth = 0;

	for (pp_int32 i = 0; i < items.size(); ++i)
	{
		const auto& entry = *items.get(i);
		if ((modern || style.isModern()) && entry.identifier == -1 && entry.name[0] == '\xc4')
			continue;
		auto width = style.getStrWidth(entry.name);
		if (modern)
		{
			width = style.getStrWidth(entry.name, menuLabelLength(entry));
			if (const auto* shortcut = menuShortcut(entry))
				width += 12 + style.getStrWidth(shortcut + 1);
			if (entry.subMenu)
				width += 12;
		}
		maxWidth = std::max(maxWidth, static_cast<pp_uint32>(width));
	}

	return maxWidth;
}

pp_uint32 PPMenu::getEntryHeight(bool modern) const
{
	if (modern)
		return font->getCharHeight() + 4;
#ifndef __LOWRES__
	return font->getCharHeight()+2;
#else
	return font->getCharHeight();
#endif
}

PPRect PPMenu::getBoundingRect(bool modern) const
{
	PPRect r;
	r.x1 = 0;
	r.y1 = 0;
	r.y2 = items.size()*getEntryHeight(modern)+4;
	r.x2 = getMaxWidth(modern) + (modern ? 16 : 5);
	return r;
}

bool PPMenu::setState(pp_int32 theId, pp_uint32 newState)
{
	bool b = false;
	for (pp_int32 i = 0; i < items.size(); i++)
	{
		if (items.get(i)->identifier == theId)
		{
			items.get(i)->state = newState;
			b = true;
		}
	}

	return b;
}

void PPMenu::paint(PPGraphicsAbstract* g, pp_int32 px, pp_int32 py, pp_int32 menuSelection, bool flat, bool modern)
{
	pp_int32 i;

	PPRect r = getBoundingRect(modern);
	if (modern)
	{
		using namespace PPModernPopup;
		const PPRect bounds(px, py, px + r.x2, py + r.y2);
		g->setColor(surface1);
		PPShapes::fillRoundedRect(g, bounds, 3);
		g->setColor(mantle);
		PPShapes::fillRoundedRect(g, PPRect(px + 1, py + 1, bounds.x2 - 1, bounds.y2 - 1), 2, &surface1);

		const PPUIText style(FontRole::UiRegular, font);
		const pp_int32 rowHeight = getEntryHeight(true);
		for (pp_int32 row = 0; row < items.size(); ++row)
		{
			const auto& entry = *items.get(row);
			const pp_int32 top = py + 2 + row * rowHeight;
			const pp_int32 center = top + rowHeight / 2;
			if (entry.identifier == -1 && entry.name[0] == '\xc4')
			{
				g->setColor(surface1);
				g->drawHLine(px + 8, bounds.x2 - 8, center);
				continue;
			}

			const bool disabled = (entry.state & 1) != 0;
			if (row == menuSelection && !disabled && entry.identifier != -1)
			{
				g->setColor(surface0);
				PPShapes::fillRoundedRect(g, PPRect(px + 3, top, bounds.x2 - 3, top + rowHeight), 2, &mantle);
			}

			g->setColor(disabled ? overlay1 : text);
			style.draw(g, PPString(entry.name, menuLabelLength(entry)), px + 8, top + 2);
			if (const auto* shortcut = menuShortcut(entry))
			{
				g->setColor(disabled ? overlay1 : subtext0);
				style.draw(g, shortcut + 1, bounds.x2 - 8 - style.getStrWidth(shortcut + 1), top + 2);
			}
			if (entry.subMenu)
			{
				const pp_int32 x = bounds.x2 - 9;
				g->drawLine(x - 2, center - 2, x, center);
				g->drawLine(x - 2, center + 2, x, center);
			}
		}
		return;
	}

#ifndef __LOWRES__
	const pp_int32 yOffset = 1;
#else
	const pp_int32 yOffset = 0;
#endif

	{
		PPColor color = *backColor;

		if (flat)
			g->setRect(px, py, px + r.x2, py + r.y2);
		else
			g->setRect(px, py, px + r.x2 + 2, py + r.y2 + 2);

		g->setColor(color);

		if (flat)
		{
			g->fill();
		}
		else
		{
			static pp_uint8 pattern[] = {224, 210, 198, 210, 224};

			for (pp_int32 i = py; i < py + r.y2; i++)
			{
				pp_int32 c = (pattern[(i-py)%5]-64);
				if( striped ) g->setColor(c,c,c);
				g->drawHLine(px, px + r.x2, i);
			}
		}

		// border

		color = flat ? *borderColor : *selectionColor;
		if (flat)
		{
			PPPoint location(px, py);
			PPSize size(r.x2, r.y2);
			g->setColor(color);
			g->drawHLine(location.x, location.x + size.width - 1, location.y);
			g->drawVLine(location.y, location.y + size.height - 1, location.x);
			g->drawHLine(location.x, location.x + size.width - 1, location.y + size.height - 1);
			g->drawVLine(location.y, location.y + size.height - 1, location.x + size.width - 1);
		}
		else
		{
			PPColor bColor = color;
			// adjust bright color
			bColor.scaleFixed(87163);
			PPPoint location(px,py);
			PPSize size(r.x2, r.y2);

			g->setColor(color);

			g->drawHLine(location.x, location.x + size.width, location.y);
			g->drawVLine(location.y, location.y + size.height, location.x);

			// adjust dark color
			bColor = color;
			bColor.scaleFixed(20000);

			g->setColor(bColor);

			g->drawHLine(location.x, location.x + size.width, location.y + size.height - 1);
			g->drawVLine(location.y, location.y + size.height, location.x + size.width - 1);

			g->setColor(0,0,0);
			g->drawHLine(location.x+1, location.x + size.width+1, location.y + size.height);
			g->drawVLine(location.y+1, location.y + size.height+1, location.x + size.width);
			g->drawHLine(location.x+1, location.x + size.width+2, location.y + size.height+1);
			g->drawVLine(location.y+1, location.y + size.height+2, location.x + size.width+1);
		}


	}

	const PPUIText style(modern ? FontRole::UiRegular : FontRole::UiMedium, font);

	pp_int32 they = 0;
	for (i = 0; i < items.size(); i++)
	{
		if (i == menuSelection)
		{
			PPColor color = *selectionColor;
			pp_int32 y = py + 2 + i*(getEntryHeight(modern))  - 1;
			pp_int32 h = (getEntryHeight(modern)+1);
			if (flat)
			{
				g->setColor(color);
				g->fill(PPRect(px + 1, y, px + r.x2 - 1, y + h));
			}
			else
			{
				PPColor nsdColor = color, nsbColor = color;
				nsdColor.scaleFixed(45000);
				nsbColor.scaleFixed(100000);
				PPRect rect(px+1, y, px + 1 + r.x2 - 3, y + h/2);
				g->fillVerticalShaded(rect, nsbColor, nsdColor, true);
				rect.y1 += h/2;
				rect.y2 += h/2 + 1;
				g->fillVerticalShaded(rect, nsbColor, nsdColor, false);
			}

			g->setColor(*textBrightColor);
		}
		else
			g->setColor(*textDarkColor);

		if (style.isModern() && items.get(i)->identifier == -1 && items.get(i)->name[0] == '\xc4')
		{
			const auto rect = g->getRect();
			g->setRect(px + 2, py + 2 + they, px + r.x2 - 2, py + 2 + they + getEntryHeight(modern));
			style.draw(g, items.get(i)->name, px + 2, py + 2 + they + yOffset);
			g->setRect(rect);
		}
		else if (items.get(i)->state & 1)
		{
			PPColor grayedout = PPColor( textBrightColor->r, textBrightColor->g, textBrightColor->b );
			grayedout.scaleFixed(45000);
			g->setColor(grayedout);
			style.draw(g, items.get(i)->name, px + 2, py + 2 + they+yOffset);
		}
		else if (flat)
		{
			style.draw(g, items.get(i)->name, px + 2, py + 2 + they+yOffset);
		}
		else
		{
			PPColor curCol = g->getColor();
			g->setColor((textBrightColor->r-curCol.r)>>1, (textBrightColor->g-curCol.g)>>1, (textBrightColor->b-curCol.b)>>1);
			style.draw(g, items.get(i)->name, px + 3, py + 3 + they+yOffset);
			g->setColor(curCol);
			style.draw(g, items.get(i)->name, px + 2, py + 2 + they+yOffset);
		}

		they+=getEntryHeight(modern);
	}
}
