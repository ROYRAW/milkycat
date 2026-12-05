/*
 *  ppui/StaticText.cpp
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

#include "VectorFont.h"
#include "StaticText.h"
#include "Event.h"
#include "GraphicsAbstract.h"
#include "Font.h"
#include "Tools.h"
#include "PPUIConfig.h"
#include "Screen.h"
#include "MessageBoxContainer.h"
#include "ModernPopup.h"

namespace
{
	void fillNumericPanel(PPGraphicsAbstract* g, const PPRect& rect)
	{
		if (rect.width() < 3 || rect.height() < 3)
		{
			g->fill(rect);
			return;
		}

		g->fill(PPRect(rect.x1, rect.y1 + 1, rect.x2, rect.y2 - 1));
		g->fill(PPRect(rect.x1 + 1, rect.y1, rect.x2 - 1, rect.y1 + 1));
		g->fill(PPRect(rect.x1 + 1, rect.y2 - 1, rect.x2 - 1, rect.y2));
	}
}

PPStaticText::PPStaticText(pp_int32 id,	PPScreen* parentScreen, EventListenerInterface* eventListener, 
						   const PPPoint& location, 
						   const PPString& text, 
						   bool drawShadow /*= false*/, 
						   bool drawUnderlined /*= false*/,
						   bool autoShrink /*= false*/) :
	PPControl(id, parentScreen, eventListener, location, PPSize(0,0)),
	color(&PPUIConfig::getInstance()->getColor(PPUIConfig::ColorStaticText)),
	drawShadow(drawShadow),
	underlined(drawUnderlined),
	autoShrink(autoShrink),
	shadowColor(0,0,0),
	text(text),
	extent(-1, -1)
{
	font = PPFont::getFont(PPFont::FONT_SYSTEM);		

	calcExtent();
}

PPStaticText::~PPStaticText()
{
}

void PPStaticText::paint(PPGraphicsAbstract* g)
{
	if (!isVisible())
		return;

	const PPUIText style(numeric ? FontRole::PatternMono :
						 (heading || underlined ? FontRole::UiSemibold : FontRole::UiRegular),
						 font, true, numeric);
	const pp_int32 paintWidth = extent.width >= 0 ? extent.width : size.width;
	const pp_int32 paintHeight = extent.height >= 0 ? extent.height : size.height;
	g->setRect(location.x, location.y, location.x + paintWidth, location.y + paintHeight + 1);

	const bool modernDialog = parentScreen && parentScreen->usesModernPopups() &&
		dynamic_cast<const PPMessageBoxContainer*>(getOwnerControl());
	const bool shadow = drawShadow && !modernDialog;
	const pp_int32 textWidth = paintWidth - (shadow ? 1 : 0);
	const PPString label = autoShrink || (style.isModern() && text.countLines() == 1) ?
		style.shrinkString(text, textWidth, autoShrink) : text;

	pp_int32 drawX = location.x;
	if (numeric && parentScreen != NULL && parentScreen->getFlat())
	{
		g->setColor(PPUIConfig::getInstance()->getColor(PPUIConfig::ColorListBoxBackground));
		fillNumericPanel(g, PPRect(location.x, location.y,
								   location.x + paintWidth, location.y + paintHeight + 1));
		drawX += (paintWidth - style.getStrWidth(label)) / 2;
	}

	if (shadow)
	{
		if (enabled)
			g->setColor(shadowColor);
		else
		{
			PPColor col(shadowColor);
			col.r+=color->r;
			col.g+=color->g;
			col.b+=color->b;
			col.scaleFixed(8192);
			g->setColor(col);
		}

		style.draw(g, label, drawX+1, location.y+1, underlined);
	}
	
	if (enabled)
		g->setColor(modernDialog && color == &PPUIConfig::getInstance()->getColor(PPUIConfig::ColorStaticText)
			? PPModernPopup::text : *color);
	else
	{
		PPColor col(*color);
		col.scaleFixed(40000);
		g->setColor(col);
	}

	style.draw(g, label, drawX, location.y, underlined);
}

pp_int32 PPStaticText::dispatchEvent(PPEvent* event)
{ 
	if (!eventListener)
		return -1;

	switch (event->getID())
	{
		case eLMouseDown:
			if (hit(*reinterpret_cast<const PPPoint*>(event->getDataPtr())))
			{
				PPEvent e(eCommand);
				return eventListener->handleEvent(reinterpret_cast<PPObject*>(this), &e); 
			}
			return 0;
        default:
            return -1;
	}
}

void PPStaticText::setText(const PPString& text)
{
	this->text = text;

	calcExtent();
}

void PPStaticText::setIntValue(pp_int32 value, pp_uint32 numDecDigits/* = 0*/, bool negative/*= false*/)
{
	
	/*char text[15];	

	_itoa(value, text, 10);
	
	setText(text);*/

	if (numDecDigits == 0)
	{
		if (negative)
		{
			numDecDigits = PPTools::getDecNumDigits(abs(value));
			numDecDigits++;
		}
		else
		{
			numDecDigits = PPTools::getDecNumDigits(value);
		}
	}

	// enough memory to hold 32bit Dec value
	char Dec[15];

	if (negative)
	{
		PPTools::convertToDec(Dec+1, abs(value), numDecDigits-1);
		if (value < 0)
			Dec[0] = '-';
		else	
			Dec[0] = '+';
	}
	else
	{
		PPTools::convertToDec(Dec, value, numDecDigits);
	}

	numeric = true;
	setText(Dec);
}

void PPStaticText::setValue(pp_int32 value, bool hex, pp_uint32 numDigits/* = 0*/, bool negative/* = false*/)
{
	if (hex)
		setHexValue(value, numDigits);
	else
		setIntValue(value, numDigits, negative);
}

void PPStaticText::setHexValue(pp_int32 value, pp_uint32 numHexDigits/*= 0*/)
{
	if (numHexDigits == 0)
		numHexDigits = PPTools::getHexNumDigits(value);

	// enough memory to hold 32bit hex value
	char hex[10];

	PPTools::convertToHex(hex, value, numHexDigits);

	numeric = true;
	setText(hex);
}

void PPStaticText::calcExtent()
{	
	size.height = font->getCharHeight()*text.countLines() + (drawShadow?1:0);
	size.width = font->getStrWidth(text) + (drawShadow?1:0);	
}
