/*
 *  ppui/Button.h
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
//	PPButton control class
//
/////////////////////////////////////////////////////////////////
#ifndef BUTTON__H
#define BUTTON__H

#include "BasicTypes.h"
#include "Control.h"
#include <functional>
#include <vector>
#include "Event.h"

// Forwards
class PPGraphicsAbstract;
class PPFont;

class PPButton : public PPControl
{
public:
	// Flat-mode transport glyphs; classic mode keeps the original bitmap text.
	enum class TransportIcon : pp_uint8
	{
		None = 0,
		PlaySong,
		PlayPattern,
		Stop,
		Record,
		Plus,
		Minus,
		Follow
	};

	enum class NavigationIcon : pp_uint8 { None, Folder, Keyboard, Waveform, Play, Pencil, Stop, Undo, Redo, Copy, Paste, Add, Remove, ZoomIn, ZoomOut, ScaleX, ScaleY, Menu, Settings, Help, Cut, Crop, Save, Exit, Up, Down };

private:
	NavigationIcon navigationIcon = NavigationIcon::None;
	const char* navigationLabel = nullptr;
	bool compactActionStyle = false;
	std::function<bool()> navigationActive;
	PPSize navigationMaskSize{0, 0};
	std::vector<pp_uint8> navigationMask;
	void paintNavigation(PPGraphicsAbstract* g, const PPRect& bounds);
	void paintTransportBar(PPGraphicsAbstract* g);

	const PPColor* color;
	const PPColor* textColor;
	const PPColor* activeFillColor = nullptr;
	bool border;
	bool clickable;
	bool destructiveDialogAction = false;
	bool update;
	bool verticalText;
	bool flat;
	bool autoSizeFont;
	bool hovered;
	bool heading = false;
	TransportIcon transportIcon;
	bool transportBarStyle = false;

	PPPoint offset;
	
	bool pressed;

	bool invertShading;

	bool lMouseDown;
	bool rMouseDown;

	PPFont* font;
	PPString text;

	void paintHorizontalText(PPGraphicsAbstract* g, pp_int32 pressedOffset) const;

public:
	PPButton(pp_int32 id, PPScreen* parentScreen, EventListenerInterface* eventListener, 
			 const PPPoint& location, const PPSize& size, 
			 bool border = true, 
			 bool clickable = true, 
			 bool update = true);

	virtual ~PPButton();

	virtual void setSize(const PPSize& size) 
	{ 
		this->size = size; 
		if (this->size.width < 8)
			this->size.width = 8;	
		if (this->size.height < 8)
			this->size.height = 8;
	}

	void setColor(const PPColor& color) { this->color = &color; }
	const PPColor* getColor() const { return color; }

	void setXOffset(pp_int32 offset) { this->offset.x = offset; }
	void setYOffset(pp_int32 offset) { this->offset.y = offset; }

	void setText(const PPString& text);
	const PPString& getText() const { return text; }

	void setTextColor(const PPColor& color) { this->textColor = &color; }
	const PPColor* getTextColor() const { return textColor; }

	void setVerticalText(bool b) { verticalText = b; }

	void setFont(PPFont* font) { this->font = font; }
	PPFont* getFont() const { return font; }

	void setPressed(bool pressed) { this->pressed = pressed; }
	bool isPressed() const { return pressed; }

	void setUpdateable(bool b) { update = b; }

	void setClickable(bool b) { clickable = b; }
	void setDestructiveDialogAction() { destructiveDialogAction = true; }
	bool isClickable() const { return clickable; }
	
	void setInvertShading(bool b) { invertShading = b; }

	void setFlat(bool b) { flat = b; }
	bool isFlat() const { return flat; }
	bool isHovered() const { return hovered; }

	void setCompactActionStyle() { compactActionStyle = true; }
	void setNavigation(NavigationIcon icon, const char* label, std::function<bool()> isActive = {});
	void setTransportIcon(TransportIcon icon) { transportIcon = icon; }
	void setTransportBarStyle(bool enabled) { transportBarStyle = enabled; }
	TransportIcon getTransportIcon() const { return transportIcon; }
	void setActiveFillColor(const PPColor& color) { activeFillColor = &color; }
	
	void setHeading() { heading = true; }

	void setAutoSizeFont(bool autoSizeFont) { this->autoSizeFont = autoSizeFont; }

	virtual void paint(PPGraphicsAbstract* graphics);
	virtual pp_int32 dispatchEvent(PPEvent* event);
	
private:
	void handleButtonPress(bool& lMouseDown, bool& rMouseDown);
	void handleButtonRelease(bool& lMouseDown, bool& rMouseDown, PPEvent* event, EEventDescriptor postEvent);
};

#endif
