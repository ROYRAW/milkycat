/*
 *  ppui/CheckBox.cpp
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

#include "CheckBox.h"
#include "Button.h"
#include "GraphicsAbstract.h"
#include "Event.h"
#include "Screen.h"
#include "Font.h"
#include "PPUIConfig.h"

namespace
{
	void fillRoundedBox(PPGraphicsAbstract* g, const PPRect& rect)
	{
		// Whole logical pixels keep the shape stable at 1x and 2x.
		if (rect.width() < 5 || rect.height() < 5)
		{
			g->fill(rect);
			return;
		}

		g->fill(PPRect(rect.x1 + 1, rect.y1, rect.x2 - 1, rect.y1 + 1));
		g->fill(PPRect(rect.x1, rect.y1 + 1, rect.x2, rect.y2 - 1));
		g->fill(PPRect(rect.x1 + 1, rect.y2 - 1, rect.x2 - 1, rect.y2));
	}

	void drawCheckMark(PPGraphicsAbstract* g, pp_int32 x, pp_int32 y)
	{
		// Geometric two-pixel check inside the 8x8 inner cell, no bitmap glyph.
		g->setPixel(x + 2, y + 4);
		g->setPixel(x + 2, y + 5);
		g->setPixel(x + 3, y + 5);
		g->setPixel(x + 3, y + 6);
		g->setPixel(x + 4, y + 6);
		g->setPixel(x + 4, y + 7);
		g->setPixel(x + 5, y + 5);
		g->setPixel(x + 5, y + 6);
		g->setPixel(x + 6, y + 4);
		g->setPixel(x + 6, y + 5);
		g->setPixel(x + 7, y + 2);
		g->setPixel(x + 7, y + 3);
		g->setPixel(x + 7, y + 4);
	}
}

static const char* checked = "\xFF";
static const char* notChecked = "\x20";

PPCheckBox::PPCheckBox(pp_int32 id, PPScreen* parentScreen, EventListenerInterface* eventListener, 
					   const PPPoint& location, 
					   bool checked /* = true */) :
	PPControl(id, parentScreen, eventListener, location, PPSize(10,10))
{
	button = new PPButton(id, parentScreen, this, location, this->size);
	button->setText(checked ? ::checked : ::notChecked);
}

PPCheckBox::~PPCheckBox()
{
	delete button;
}

bool PPCheckBox::isChecked() const
{
	return button->getText().compareTo(checked) == 0;
}

void PPCheckBox::checkIt(bool checked)
{
	button->setText(checked ? ::checked : ::notChecked);
}

// from control
void PPCheckBox::paint(PPGraphicsAbstract* graphics)
{
	if (!isVisible())
		return;

	const bool useFlat = (parentScreen != NULL && parentScreen->getFlat()) || button->isFlat();

	if (!useFlat)
	{
		button->paint(graphics);
		return;
	}

	const auto& palette = *PPUIConfig::getInstance();
	const PPColor& container = palette.getColor(PPUIConfig::ColorContainer);
	const PPColor& selection = palette.getColor(PPUIConfig::ColorSelection);
	const PPColor& borderColor = palette.getColor(PPUIConfig::ColorListBoxBorder);

	const bool active = isChecked();
	const bool held = button->isPressed();
	const bool hovered = button->isHovered();
	const bool disabled = !isEnabled() || !button->isEnabled();

	PPColor mark = *button->getTextColor();
	if (disabled)
		mark.interpolateFixed(container, 49152);

	PPColor fill = active ? selection : *button->getColor();
	if (disabled)
		fill.interpolateFixed(container, 32768);
	else if (held)
		fill.interpolateFixed(container, 24576);
	else if (hovered)
		fill.interpolateFixed(active ? mark : selection, active ? 57344 : 40960);

	PPColor outline = active ? selection : borderColor;
	if (disabled)
		outline.interpolateFixed(container, 32768);

	const PPRect bounds(location.x, location.y,
						location.x + size.width, location.y + size.height);

	graphics->setRect(bounds);
	graphics->setColor(outline);
	fillRoundedBox(graphics, bounds);

	const PPRect inner(bounds.x1 + 1, bounds.y1 + 1, bounds.x2 - 1, bounds.y2 - 1);
	graphics->setColor(fill);
	fillRoundedBox(graphics, inner);

	if (active)
	{
		graphics->setColor(mark);
		drawCheckMark(graphics, inner.x1, inner.y1);
	}
}
	
pp_int32 PPCheckBox::dispatchEvent(PPEvent* event)
{
	//if (!visible)
	//	return 0;

	if (event->getID() == eMouseEntered || event->getID() == eMouseLeft)
	{
		button->dispatchEvent(event);
	}
	else if (event->getID() == eLMouseDown)
	{
		button->dispatchEvent(event);
	}
	else if (event->getID() == eLMouseUp)
	{
		button->setText(isChecked() ? ::notChecked : ::checked);
		
		button->dispatchEvent(event);
	}
	
	parentScreen->paintControl(this);

	return 0;
}

pp_int32 PPCheckBox::handleEvent(PPObject* sender, PPEvent* event)
{
	return eventListener->handleEvent(reinterpret_cast<PPObject*>(this), event); 	
}

void PPCheckBox::enable(bool b)
{
	PPControl::enable(b);
	
	button->enable(b);
}

void PPCheckBox::setSize(const PPSize& size)
{
	PPControl::setSize(size);
	button->setSize(size);
}

void PPCheckBox::setLocation(const PPPoint& location)
{
	PPControl::setLocation(location);
	button->setLocation(location);
}

