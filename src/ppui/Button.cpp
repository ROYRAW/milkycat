/*
 *  ppui/Button.cpp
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
#include "Button.h"
#include "GraphicsAbstract.h"
#include "Event.h"
#include "Screen.h"
#include "Font.h"
#include "PPUIConfig.h"
#include "CheckBox.h"
#include "Container.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include "RoundedRect.h"
#include "ModernPopup.h"
#include "MessageBoxContainer.h"

namespace
{

	struct IconStroke
	{
		float x1, y1, x2, y2;

		bool covers(float x, float y) const
		{
			const float dx = x2 - x1;
			const float dy = y2 - y1;
			const float t = std::max(0.0f, std::min(1.0f,
				((x - x1) * dx + (y - y1) * dy) / (dx * dx + dy * dy)));
			const float px = x - x1 - t * dx;
			const float py = y - y1 - t * dy;
			return px * px + py * py <= 0.55f * 0.55f;
		}
	};

	template<std::size_t N>
	std::pair<const IconStroke*, std::size_t> iconOutline(const IconStroke (&strokes)[N])
	{
		return {strokes, N};
	}

	std::vector<pp_uint8> makeNavigationMask(PPButton::NavigationIcon icon, const PPRect& pixels)
	{
		constexpr IconStroke folder[] = {
			{1, 8, 1, 2}, {1, 2, 4, 2}, {4, 2, 5, 3}, {5, 3, 8, 3}, {8, 3, 8, 4.5f},
			{1, 8, 2.5f, 4.5f}, {2.5f, 4.5f, 9.5f, 4.5f}, {9.5f, 4.5f, 8, 8}, {8, 8, 1, 8}
		};
		constexpr IconStroke keyboard[] = {
			{1, 2, 9, 2}, {9, 2, 9, 8}, {9, 8, 1, 8}, {1, 8, 1, 2},
			{3.5f, 5, 3.5f, 8}, {6.5f, 5, 6.5f, 8},
			{2.8f, 2, 2.8f, 5}, {2.8f, 5, 4.2f, 5}, {4.2f, 5, 4.2f, 2},
			{5.8f, 2, 5.8f, 5}, {5.8f, 5, 7.2f, 5}, {7.2f, 5, 7.2f, 2}
		};
		constexpr IconStroke waveform[] = {
			{1, 5, 2, 5}, {2, 5, 3.2f, 2.7f}, {3.2f, 2.7f, 5, 8.5f},
			{5, 8.5f, 6.6f, 1.5f}, {6.6f, 1.5f, 8, 5}, {8, 5, 9, 5}
		};
		constexpr IconStroke play[] = {{2.5f, 1.5f, 8, 5}, {8, 5, 2.5f, 8.5f}, {2.5f, 8.5f, 2.5f, 1.5f}};
		constexpr IconStroke pencil[] = {
			{1.5f, 8.5f, 2.3f, 5.9f}, {2.3f, 5.9f, 7, 1.2f}, {7, 1.2f, 8.8f, 3},
			{8.8f, 3, 4.1f, 7.7f}, {4.1f, 7.7f, 1.5f, 8.5f}, {5.8f, 2.4f, 7.6f, 4.2f}
		};
		constexpr IconStroke stop[] = {{2, 2, 8, 2}, {8, 2, 8, 8}, {8, 8, 2, 8}, {2, 8, 2, 2}};
		constexpr IconStroke undo[] = {
			{4, 2, 1, 5}, {1, 5, 4, 7}, {1, 5, 7, 5}, {7, 5, 9, 7}, {9, 7, 9, 9}
		};
		constexpr IconStroke redo[] = {
			{6, 2, 9, 5}, {9, 5, 6, 7}, {9, 5, 3, 5}, {3, 5, 1, 7}, {1, 7, 1, 9}
		};
		constexpr IconStroke copy[] = {
			{1, 6, 1, 1}, {1, 1, 6, 1}, {4, 3, 9, 3}, {9, 3, 9, 9}, {9, 9, 4, 9}, {4, 9, 4, 3}
		};
		constexpr IconStroke paste[] = {
			{3, 2, 1, 2}, {1, 2, 1, 9}, {1, 9, 9, 9}, {9, 9, 9, 2}, {9, 2, 7, 2},
			{3, 1, 7, 1}, {7, 1, 7, 3}, {7, 3, 3, 3}, {3, 3, 3, 1}, {3, 6, 7, 6}
		};
		constexpr IconStroke add[] = {{2, 5, 8, 5}, {5, 2, 5, 8}};
		constexpr IconStroke remove[] = {{2, 5, 8, 5}};
		constexpr IconStroke zoomOut[] = {
			{3, 1, 6, 1}, {6, 1, 8, 3}, {8, 3, 8, 6}, {8, 6, 6, 8},
			{6, 8, 3, 8}, {3, 8, 1, 6}, {1, 6, 1, 3}, {1, 3, 3, 1},
			{7, 7, 9, 9}, {3, 4.5f, 6, 4.5f}
		};
		constexpr IconStroke zoomIn[] = {
			zoomOut[0], zoomOut[1], zoomOut[2], zoomOut[3], zoomOut[4], zoomOut[5],
			zoomOut[6], zoomOut[7], zoomOut[8], zoomOut[9], {4.5f, 3, 4.5f, 6}
		};
		constexpr IconStroke scaleX[] = {
			{1, 5, 9, 5}, {1, 5, 3, 3}, {1, 5, 3, 7}, {9, 5, 7, 3}, {9, 5, 7, 7}
		};
		constexpr IconStroke scaleY[] = {
			{5, 1, 5, 9}, {5, 1, 3, 3}, {5, 1, 7, 3}, {5, 9, 3, 7}, {5, 9, 7, 7}
		};
		constexpr IconStroke menu[] = {
			{1.5f, 3, 8.5f, 3}, {1.5f, 5, 8.5f, 5}, {1.5f, 7, 8.5f, 7}
		};
		constexpr IconStroke settings[] = {
			{1.5f, 3, 8.5f, 3}, {1.5f, 5, 8.5f, 5}, {1.5f, 7, 8.5f, 7},
			{3, 2, 3, 4}, {6, 4, 6, 6}, {4, 6, 4, 8}
		};
		constexpr IconStroke help[] = {
			{3, 2.5f, 5, 1.2f}, {5, 1.2f, 7, 2.5f}, {7, 2.5f, 7, 4}, {7, 4, 5, 5.2f},
			{5, 5.2f, 5, 6.2f}, {4.7f, 8.2f, 5.3f, 8.2f}
		};
		constexpr IconStroke cut[] = {
			{2, 1, 8, 8}, {8, 1, 2, 8}, {2, 6, 1, 8}, {1, 8, 2, 9}, {2, 9, 3, 8},
			{8, 6, 9, 8}, {9, 8, 8, 9}, {8, 9, 7, 8}
		};
		constexpr IconStroke crop[] = {
			{3, 1, 3, 7}, {3, 7, 9, 7}, {1, 3, 7, 3}, {7, 3, 7, 9}
		};
		constexpr IconStroke save[] = {
			{1, 1, 7, 1}, {7, 1, 9, 3}, {9, 3, 9, 9}, {9, 9, 1, 9}, {1, 9, 1, 1},
			{3, 1, 3, 4}, {3, 4, 7, 4}, {7, 4, 7, 1}, {3, 9, 3, 6}, {3, 6, 7, 6}, {7, 6, 7, 9}
		};
		constexpr IconStroke exit[] = {
			{4, 1, 1, 1}, {1, 1, 1, 9}, {1, 9, 4, 9},
			{4, 5, 9, 5}, {9, 5, 6, 2}, {9, 5, 6, 8}
		};
		constexpr IconStroke up[] = {{2, 6, 5, 3}, {5, 3, 8, 6}};
		constexpr IconStroke down[] = {{2, 4, 5, 7}, {5, 7, 8, 4}};
		const std::initializer_list<std::pair<const IconStroke*, std::size_t>> outlines = {
			iconOutline(folder), iconOutline(keyboard), iconOutline(waveform),
			iconOutline(play), iconOutline(pencil), iconOutline(stop),
			iconOutline(undo), iconOutline(redo), iconOutline(copy), iconOutline(paste),
			iconOutline(add), iconOutline(remove), iconOutline(zoomIn), iconOutline(zoomOut),
			iconOutline(scaleX), iconOutline(scaleY),
			iconOutline(menu), iconOutline(settings), iconOutline(help),
			iconOutline(cut), iconOutline(crop), iconOutline(save), iconOutline(exit), iconOutline(up), iconOutline(down)
		};
		const auto& outline = outlines.begin()[static_cast<std::size_t>(icon) - 1];
		const auto* strokes = outline.first;
		const auto count = outline.second;
		return PPShapes::makeMask(pixels, 10.0f / pixels.width(), 10.0f / pixels.height(),
			[=](float x, float y)
			{
				return std::any_of(strokes, strokes + count, [=](const IconStroke& stroke)
				{
					return stroke.covers(x, y);
				});
			});
	}

	void drawTransportOutline(PPGraphicsAbstract* g, const PPRect& bounds,
							  PPButton::TransportIcon icon, float radius)
	{
		using Icon = PPButton::TransportIcon;
		const int extent = static_cast<int>(std::ceil(radius + 1));
		const int cx = bounds.x1 + bounds.width() / 2;
		const int cy = bounds.y1 + bounds.height() / 2;
		const auto pixels = g->backingRect(PPRect(cx - extent, cy - extent, cx + extent, cy + extent));
		if (pixels.width() <= 0 || pixels.height() <= 0)
			return;

		const float centerX = extent + (bounds.width() % 2) * 0.5f;
		const float centerY = extent + (bounds.height() % 2) * 0.5f;
		const auto nearSegment = [](float x, float y, float x1, float y1, float x2, float y2)
		{
			const float dx = x2 - x1, dy = y2 - y1;
			const float length2 = dx * dx + dy * dy;
			const float t = length2 > 0 ? std::max(0.0f, std::min(1.0f,
				((x - x1) * dx + (y - y1) * dy) / length2)) : 0.0f;
			const float px = x - x1 - t * dx;
			const float py = y - y1 - t * dy;
			return px * px + py * py <= 0.014f;
		};

		PPShapes::paintMask(g, pixels, 2.0f * extent / pixels.width(), 2.0f * extent / pixels.height(),
			[=](float px, float py)
			{
				const float x = (px - centerX) / radius;
				const float y = (py - centerY) / radius;
				switch (icon)
				{
					case Icon::PlaySong:
						return nearSegment(x, y, -0.62f, -0.78f, 0.72f, 0.0f) ||
							   nearSegment(x, y, 0.72f, 0.0f, -0.62f, 0.78f) ||
							   nearSegment(x, y, -0.62f, 0.78f, -0.62f, -0.78f);
					case Icon::PlayPattern:
						return nearSegment(x, y, -0.72f, -0.62f, 0.18f, 0.0f) ||
							   nearSegment(x, y, 0.18f, 0.0f, -0.72f, 0.62f) ||
							   nearSegment(x, y, -0.72f, 0.62f, -0.72f, -0.62f) ||
							   nearSegment(x, y, 0.72f, -0.72f, 0.72f, 0.72f);
					case Icon::Stop:
						return nearSegment(x, y, -0.62f, -0.62f, 0.62f, -0.62f) ||
							   nearSegment(x, y, 0.62f, -0.62f, 0.62f, 0.62f) ||
							   nearSegment(x, y, 0.62f, 0.62f, -0.62f, 0.62f) ||
							   nearSegment(x, y, -0.62f, 0.62f, -0.62f, -0.62f);
					case Icon::Record:
					{
						const float d = std::sqrt(x * x + y * y);
						return std::abs(d - 0.62f) <= 0.13f;
					}
					case Icon::Follow:
						return nearSegment(x, y, 0.0f, -0.75f, 0.0f, 0.35f) ||
							   nearSegment(x, y, 0.0f, 0.58f, -0.55f, 0.02f) ||
							   nearSegment(x, y, 0.0f, 0.58f, 0.55f, 0.02f);
					default:
						return false;
				}
			});
	}

	void drawTransportIcon(PPGraphicsAbstract* g, const PPRect& bounds,
						   PPButton::TransportIcon icon, float radius)
	{
		using Icon = PPButton::TransportIcon;
		const int extent = static_cast<int>(std::ceil(radius + 1));
		const int cx = bounds.x1 + bounds.width() / 2;
		const int cy = bounds.y1 + bounds.height() / 2;
		const auto pixels = g->backingRect(PPRect(cx - extent, cy - extent, cx + extent, cy + extent));
		if (pixels.width() <= 0 || pixels.height() <= 0)
			return;

		const float centerX = extent + (bounds.width() % 2) * 0.5f;
		const float centerY = extent + (bounds.height() % 2) * 0.5f;
		PPShapes::paintMask(g, pixels, 2.0f * extent / pixels.width(), 2.0f * extent / pixels.height(),
				  [=](float px, float py)
				  {
					  const float x = px - centerX;
					  const float y = py - centerY;
					  const float ax = std::abs(x);
					  const float ay = std::abs(y);
					  switch (icon)
					  {
						  case Icon::PlaySong:
							  return x >= -0.75f * radius && x <= (1.05f * radius - 1.8f * ay);
						  case Icon::PlayPattern:
							  return (x >= -radius && x <= (0.45f * radius - 1.7f * ay)) ||
									 (x >= 0.67f * radius && x <= radius && ay <= 0.85f * radius);
						  case Icon::Stop:
							  return std::max(ax, ay) <= 0.72f * radius;
						  case Icon::Record:
							  return x * x + y * y <= 0.81f * radius * radius;
						  case Icon::Follow:
							  return (y >= -0.86f * radius && y <= 0.20f * radius && ax <= 0.21f * radius) ||
									 (y >= 0.02f * radius && ax <= 0.9f * (0.86f * radius - y));
						  case Icon::Plus:
						  case Icon::Minus:
							  return (ax <= radius && ay <= 0.85f) ||
									 (icon == Icon::Plus && ay <= radius && ax <= 0.85f);
						  default:
							  return false;
					  }
				  });
	}
}

PPButton::PPButton(pp_int32 id, PPScreen* parentScreen, EventListenerInterface* eventListener, 
				   const PPPoint& location, const PPSize& size, 
				   bool border/*= true*/, 
				   bool clickable/*= true*/, 
				   bool update/*=true*/) :
	PPControl(id, parentScreen, eventListener, location, size),
	color(&PPUIConfig::getInstance()->getColor(PPUIConfig::ColorDefaultButton)),
	textColor(&PPUIConfig::getInstance()->getColor(PPUIConfig::ColorDefaultButtonText)),
	border(border),
	clickable(clickable),
	update(update),
	verticalText(false),
	flat(false),
	autoSizeFont(true),
	hovered(false),
	transportIcon(TransportIcon::None),
	offset(0,0),
	invertShading(false),
	lMouseDown(false), rMouseDown(false)
{
	// default colors
	pressed = false;
	
	font = PPFont::getFont( PPFont::FONT_SYSTEM );
}

PPButton::~PPButton()
{
}

void PPButton::setNavigation(NavigationIcon icon, const char* label, std::function<bool()> isActive)
{
	navigationIcon = icon;
	navigationLabel = label;
	navigationActive = std::move(isActive);
	navigationMaskSize = PPSize(0, 0);
}

void PPButton::paintNavigation(PPGraphicsAbstract* g, const PPRect& bounds)
{
	using namespace PPModernPopup;
	const auto* owner = getOwnerControl();
	const PPColor& background = owner && owner->isContainer() ?
		static_cast<const PPContainer*>(owner)->getColor() : mantle;
	const bool compact = compactActionStyle || navigationIcon >= NavigationIcon::Undo;
	const bool available = enabled && (!compact || clickable);
	const bool selected = available && (navigationActive ? navigationActive() :
		(compactActionStyle && isPressed() && !lMouseDown && !rMouseDown));
	PPColor fill = selected ? blue : (hovered && available ? surface1 : surface0);
	PPColor foreground = selected ? crust : PPModernPopup::text;
	if (compactActionStyle)
	{
		const auto& palette = *PPUIConfig::getInstance();
		fill = palette.getColor(selected ? PPUIConfig::ColorSelection : PPUIConfig::ColorDefaultButton);
		foreground = palette.getColor(PPUIConfig::ColorDefaultButtonText);
		if (hovered && available && !selected)
			fill.interpolateFixed(foreground, 57344);
	}
	if (!available)
	{
		fill.interpolateFixed(background, 32768);
		if (compactActionStyle)
			foreground.interpolateFixed(background, 39322);
		else
			foreground = overlay1;
	}
	else if (pressed && (lMouseDown || rMouseDown))
		fill.interpolateFixed(background, selected ? 49152 : 32768);

	g->setColor(fill);
	PPShapes::fillRoundedRect(g, bounds, 2, &background);
	g->setColor(foreground);

	const bool hasIcon = navigationIcon != NavigationIcon::None;
	const pp_int32 iconSize = hasIcon ? (compact ? std::min(8, bounds.height() - 1) : 10) : 0;
	const PPString name = navigationLabel ? PPString(navigationLabel) : text;
	const pp_int32 gap = hasIcon && name.length() ? 2 : 0;
	auto* labelFont = PPFont::getFont(compact ? PPFont::FONT_TINY : PPFont::FONT_SYSTEM);
	PPUIText labelStyle(FontRole::UiMedium, labelFont, true, compact);
	if (!compact && labelStyle.getStrWidth(name) + iconSize + gap > bounds.width() - 2)
	{
		labelFont = PPFont::getFont(PPFont::FONT_TINY);
		labelStyle = PPUIText(FontRole::UiMedium, labelFont);
	}

	const auto label = compact ? labelStyle.shrinkString(name, bounds.width() - iconSize - gap - 1) : name;

	const auto width = iconSize + gap + labelStyle.getStrWidth(label);
	const auto x = bounds.x1 + (bounds.width() - width) / 2;
	const auto y = bounds.y1 + (bounds.height() - iconSize) / 2;
	const auto pixels = g->backingRect(PPRect(x, y, x + iconSize, y + iconSize));
	if (pixels.width() > 0 && pixels.height() > 0)
	{
		if (pixels.width() != navigationMaskSize.width || pixels.height() != navigationMaskSize.height)
		{
			navigationMask = makeNavigationMask(navigationIcon, pixels);
			navigationMaskSize = PPSize(pixels.width(), pixels.height());
		}
		g->drawBackingMask(navigationMask.data(), pixels);
	}
	labelStyle.draw(g, label, x + iconSize + gap,
		bounds.y1 + (bounds.height() - labelFont->getCharHeight()) / 2);
}

void PPButton::paintTransportBar(PPGraphicsAbstract* g)
{
	const bool held = pressed && (lMouseDown || rMouseDown);
	const bool active = pressed && !held;
	const PPRect bounds(location.x, location.y, location.x + size.width, location.y + size.height);

	// The button is transparent by design. Repaint its inner area with the
	// shared bar colour so a previous hover surface cannot remain as a
	// separate rounded patch after the pointer leaves.
	g->setColor(PPModernPopup::mantle);
	g->fill(PPRect(bounds.x1 + 1, bounds.y1 + 1, bounds.x2 - 1, bounds.y2 - 1));

	if (!active && (hovered || held))
	{
		g->setColor(PPModernPopup::surface0);
		PPShapes::fillRoundedRect(g, PPRect(bounds.x1 + 1, bounds.y1 + 2,
										   bounds.x2 - 1, bounds.y2 - 2), 2);
	}

	PPColor iconColor = PPUIConfig::getInstance()->getColor(PPUIConfig::ColorStaticText);
	if (active && activeFillColor)
		iconColor = *activeFillColor;
	if (!enabled)
		iconColor.interpolateFixed(PPModernPopup::surface0, 49152);

	g->setColor(iconColor);
	const pp_int32 shorter = size.width < size.height ? size.width : size.height;
	const float radius = std::min(5.0f, shorter * 0.5f - 2);
	if (radius >= 2)
	{
		if (active && transportIcon == TransportIcon::Record)
			drawTransportIcon(g, bounds, transportIcon, radius * 0.72f);
		else
			drawTransportOutline(g, bounds, transportIcon, radius);
	}
}

void PPButton::paint(PPGraphicsAbstract* g)
{
	if (!isVisible())
		return;

	const bool useFlat = flat || (parentScreen != NULL && parentScreen->getFlat());

	PPPoint location = this->location;

	g->setRect(location.x, location.y, location.x + size.width, location.y + size.height);

	if ((compactActionStyle || navigationIcon != NavigationIcon::None) && parentScreen && parentScreen->usesModernPopups())
	{
		paintNavigation(g, getBoundingRect());
		return;
	}

	if (useFlat)
	{
		const auto& palette = *PPUIConfig::getInstance();
		const PPColor& selection = palette.getColor(PPUIConfig::ColorSelection);
		const PPColor& container = palette.getColor(PPUIConfig::ColorContainer);
		const bool held = pressed && (lMouseDown || rMouseDown);
		const bool active = pressed && !held;
		const PPRect bounds(location.x, location.y, location.x + size.width, location.y + size.height);
		const PPColor& neutralText = palette.getColor(PPUIConfig::ColorDefaultButtonText);
		if (transportBarStyle)
		{
			paintTransportBar(g);
			return;
		}

		const bool transportToggle = transportIcon == TransportIcon::PlaySong ||
			transportIcon == TransportIcon::PlayPattern || transportIcon == TransportIcon::Record ||
			transportIcon == TransportIcon::Follow;
		// The tracker supplies the play and record accents through the text role.
		const PPColor* accentColor = activeFillColor ? (active ? activeFillColor : nullptr) :
			(textColor != &neutralText ? textColor : nullptr);
		const bool transportAccent = clickable && enabled && transportToggle && accentColor;
		const auto* owner = getOwnerControl();
		const bool dialogButton = clickable && parentScreen && parentScreen->usesModernPopups() &&
			dynamic_cast<const PPMessageBoxContainer*>(owner);
		const bool dialogAccent = dialogButton && enabled &&
			(destructiveDialogAction || getID() == PP_MESSAGEBOX_BUTTON_YES);
		PPColor fillColor = dialogButton ? PPModernPopup::surface0 : *color;

		if (clickable)
		{
			if (dialogAccent)
			{
				fillColor = destructiveDialogAction ? PPModernPopup::red : PPModernPopup::blue;
				if (held)
					fillColor.interpolateFixed(PPModernPopup::mantle, 49152);
				else if (hovered)
					fillColor.interpolateFixed(PPModernPopup::text, 49152);
			}
			else if (transportAccent)
			{
				fillColor = *accentColor;
				if (held)
					fillColor.interpolateFixed(container, 49152);
				else if (hovered)
					fillColor.interpolateFixed(neutralText, 57344);
			}
			else if (!enabled)
				fillColor.interpolateFixed(container, 32768);
			else if (held)
				fillColor.interpolateFixed(container, 24576);
			else if (active)
				fillColor.interpolateFixed(selection, 24576);
			else if (hovered)
				fillColor.interpolateFixed(selection, 40960);

			g->setColor(fillColor);
			const PPColor& background = dialogButton ? PPModernPopup::mantle :
				(owner && owner->isContainer() ? static_cast<const PPContainer*>(owner)->getColor() : container);
			PPShapes::fillRoundedRect(g, bounds, 2, &background);

			// A short underline marks latched controls without outlining every button.
			if (enabled && active && !transportToggle && size.width >= 8 && size.height >= 8)
			{
				PPColor indicator = *textColor;
				indicator.interpolateFixed(fillColor, 49152);
				g->setColor(indicator);
				const pp_int32 inset = size.width / 4;
				g->fill(PPRect(bounds.x1 + inset, bounds.y2 - 1, bounds.x2 - inset, bounds.y2));
			}
		}
		else
		{
			// Other controls use nonclickable buttons as rectangular surfaces.
			if (active)
				fillColor = selection;
			else if (held)
			{
				fillColor.interpolateFixed(selection, 32768);
				fillColor.scaleFixed(49152);
			}
			if (!enabled)
				fillColor.interpolateFixed(container, 32768);

			g->setColor(fillColor);
			g->fill();

			if (border)
			{
				PPColor outline = (hovered || held || active) ? selection : palette.getColor(PPUIConfig::ColorListBoxBorder);
				if (active)
					outline = *textColor;
				if (!enabled)
					outline.interpolateFixed(container, 32768);
				g->setColor(outline);
				g->drawHLine(bounds.x1, bounds.x2 - 1, bounds.y1);
				g->drawHLine(bounds.x1, bounds.x2 - 1, bounds.y2 - 1);
				g->drawVLine(bounds.y1, bounds.y2 - 1, bounds.x1);
				g->drawVLine(bounds.y1, bounds.y2 - 1, bounds.x2 - 1);
			}
		}

		g->setFont(font);
		if (transportIcon != TransportIcon::None)
		{
			const pp_int32 shorter = size.width < size.height ? size.width : size.height;
			const float r = std::min(6.0f, shorter * 0.5f - 2);

			if (r >= 2)
			{
				PPColor iconColor = transportToggle ? neutralText : *textColor;
				if (transportAccent)
					iconColor = container;
				if (!enabled)
					iconColor.interpolateFixed(container, 49152);

				g->setColor(iconColor);
				drawTransportIcon(g, bounds, transportIcon, r);
			}
		}
		else if (text)
		{
			PPColor flatTextColor = dialogAccent ? PPModernPopup::mantle :
				(dialogButton ? PPModernPopup::text : *textColor);
			if (!clickable || !enabled)
			{
				flatTextColor.r = (flatTextColor.r + fillColor.r) >> 1;
				flatTextColor.g = (flatTextColor.g + fillColor.g) >> 1;
				flatTextColor.b = (flatTextColor.b + fillColor.b) >> 1;
			}
			g->setColor(flatTextColor);

			if (!verticalText)
			{
				paintHorizontalText(g, 0);
			}
			else
			{
				pp_int32 cx = (size.width>>1)-(font->getCharWidth()>>1) + location.x;
				pp_int32 cy = (size.height>>1)-((font->getCharHeight()*text.length())>>1) + location.y + 1;
				g->drawStringVertical(text, cx+offset.x, cy+offset.y);
			}
		}
		return;
	}

	g->setColor(*color);

	PPColor nsdColor = *color, nsbColor = *color;
	//g->fill();
	{

		if (!pressed)
		{
			// adjust not so dark color
			nsdColor.scaleFixed(flat ? 65536 : 40000);
			
			// adjust bright color
			nsbColor.scaleFixed(flat ? 65536 : 80000);
		}
		else
		{
			// adjust not so dark color
			nsdColor.scaleFixed(flat ? 65536 : 30000);
			
			// adjust bright color
			nsbColor.scaleFixed(flat ? 65536 : 60000);
		}
		
		g->fillVerticalShaded(nsbColor, nsdColor, invertShading);

	}

	PPColor bColor = *color;

	g->setFont(font);

	if (!pressed)
	{			
		// adjust bright color
		bColor.scaleFixed(87163);
		
		g->setColor(bColor);
		
		g->drawHLine(location.x, location.x + size.width, location.y);
		g->drawVLine(location.y, location.y + size.height, location.x);

		// adjust dark color
		bColor = *color;
		bColor.scaleFixed(20000);

		g->setColor(bColor);
	
		g->drawHLine(location.x, location.x + size.width, location.y + size.height - 1);
		g->drawVLine(location.y, location.y + size.height, location.x + size.width - 1);
		
		if (text)
		{
			PPColor tColor = *textColor;
			if (!clickable || !enabled)
			{
				tColor.r = (tColor.r + color->r)>>1;
				tColor.g = (tColor.g + color->g)>>1;
				tColor.b = (tColor.b + color->b)>>1;
			}
			
			g->setColor(tColor);

			if (!verticalText)
			{
				paintHorizontalText(g, 0);
			}
			else
			{
				pp_int32 cx = (size.width>>1)-(font->getCharWidth()>>1) + location.x;
				pp_int32 cy = (size.height>>1)-((font->getCharHeight()*text.length())>>1) + location.y + 1;
				g->drawStringVertical(text, cx+offset.x, cy+offset.y);
			}
		}
	}
	else
	{
		// adjust dark color
		bColor = *color;
		bColor.scaleFixed(32768);
		
		g->setColor(bColor);
		
		g->drawHLine(location.x, location.x + size.width, location.y);
		g->drawVLine(location.y, location.y + size.height, location.x);

		g->setColor(bColor.r>>1,bColor.g>>1,bColor.b>>1);
		g->drawHLine(location.x, location.x + size.width, location.y + size.height - 1);
		g->drawVLine(location.y, location.y + size.height, location.x + size.width - 1);
	
		if( !flat ){
			g->drawHLine(location.x, location.x + size.width, location.y + size.height - 1);
			g->drawVLine(location.y, location.y + size.height, location.x + size.width - 1);
		}
		
		if (text)
		{
			g->setColor(*textColor);

			if (!verticalText)
			{
				paintHorizontalText(g, 1);
			}
			else
			{
				pp_int32 cx = (size.width>>1)-(font->getCharWidth()>>1) + location.x + 1;
				pp_int32 cy = (size.height>>1)-((font->getCharHeight()*text.length())>>1) + location.y + 2;
				g->drawStringVertical(text, cx+offset.x, cy+offset.y);
			}
		}
	}

	if (border && enabled)
	{
		bColor.r = bColor.g = bColor.b = 0;
		
		g->setColor(bColor);
	
		g->setRect(location.x-1, location.y-1, location.x + size.width+1, location.y + size.height+1);
		
		g->drawHLine(location.x, location.x + size.width, location.y-1);
		g->drawVLine(location.y, location.y + size.height, location.x-1);
		g->drawHLine(location.x, location.x + size.width, location.y + size.height);
		g->drawVLine(location.y, location.y + size.height, location.x + size.width);
	}

}

pp_int32 PPButton::dispatchEvent(PPEvent* event)
{ 
	if (event->getID() == eMouseEntered || event->getID() == eMouseLeft)
	{
		const bool newHovered = event->getID() == eMouseEntered;
		if (hovered != newHovered)
		{
			hovered = newHovered;
			if (parentScreen != NULL && (flat || parentScreen->getFlat()))
				parentScreen->paintControl(this);
		}
	}

	if (eventListener == NULL)
		return -1;

	//if (!visible)
	//	return 0;

	switch (event->getID())
	{
		case eLMouseDrag:
		case eRMouseDrag:
		{
			PPPoint p = *reinterpret_cast<const PPPoint*>(event->getDataPtr());
			if (!hit(p) && clickable && pressed && update)
			{
				pressed = false;
				parentScreen->paintControl(this);
			}
			else if (hit(p) && clickable && !pressed && update)
			{
				pressed = true;
				parentScreen->paintControl(this);
			}
		}
		break;

		case eLMouseDown:
			handleButtonPress(lMouseDown, rMouseDown);
			break;

		case eLMouseUp:
			handleButtonRelease(lMouseDown, rMouseDown, event, eCommand);
			break;
			
		case eRMouseDown:
			handleButtonPress(rMouseDown, lMouseDown);
			break;

		case eRMouseUp:
			handleButtonRelease(rMouseDown, lMouseDown, event, eCommandRight);
			break;

		case eLMouseRepeat:
		case eRMouseRepeat:
			if (clickable && pressed)
			{
				PPEvent e(eCommandRepeat);
				eventListener->handleEvent(reinterpret_cast<PPObject*>(this), &e); 
			}
			break;
		default:
			break;
	}
	return eventListener->handleEvent(reinterpret_cast<PPObject*>(this), event);
}

void PPButton::paintHorizontalText(PPGraphicsAbstract* g, pp_int32 pressedOffset) const
{
	// A leading tracker symbol can be followed by ASCII, e.g. the play-pattern icon.
	const auto first = static_cast<pp_uint8>(text[0]);
	const bool symbol = first < 0x20 || (first >= 0x7f && text.length() <= 2);
	PPFont* textFont = font;
	const auto role = heading ? FontRole::UiSemibold : FontRole::UiMedium;
	PPUIText style(role, textFont, !symbol);
	const pp_int32 margin = 1 + pressedOffset;
	const pp_int32 availableWidth = size.width - 2 * margin;
	if (style.isModern() && autoSizeFont && size.height >= 17 &&
		font->getCharHeight() <= PPFont::getFont(PPFont::FONT_SYSTEM)->getCharHeight())
	{
		auto* largerFont = PPFont::getFont(PPFont::FONT_LARGE);
		const PPUIText larger(role, largerFont);
		if (larger.isModern() && larger.getStrWidth(text) <= availableWidth)
		{
			style = larger;
			textFont = largerFont;
		}
	}
	const auto label = style.isModern() ? style.shrinkString(text, availableWidth) : text;
	const pp_int32 x = (size.width >> 1) - (style.getStrWidth(label) >> 1) +
		location.x + offset.x + pressedOffset;
	const pp_int32 y = (size.height >> 1) - (textFont->getCharHeight() >> 1) +
		location.y + offset.y + (style.isModern() ? 0 : 1) + pressedOffset;
	style.draw(g, label, x, y);
}

void PPButton::setText(const PPString& text) 
{ 
	bool lastCharIsPeriod = text.length() ? (text[text.length()-1] == '.') : false;
	
	this->text = text; 
	if (!heading)
		this->text.toLower();
	
	// Fall back to tiny font if string doesn't fit with current font
	if (autoSizeFont &&
		font != PPFont::getFont(PPFont::FONT_TINY) &&
		!verticalText && 
		((signed)font->getStrWidth(text) > size.width - (lastCharIsPeriod ? -6 : 2) ||
		 (signed)font->getCharHeight() > size.height))
	{
		font = PPFont::getFont(PPFont::FONT_TINY);
	}
}

void PPButton::handleButtonPress(bool& lMouseDown, bool& rMouseDown)
{
	if (rMouseDown)
	{
		lMouseDown = false;
		pressed = false;
		if (update)
			parentScreen->paintControl(this);
		return;
	}

	lMouseDown = true;
	if (clickable)
	{
		pressed = true;
		if (update)
			parentScreen->paintControl(this);
	}
}

void PPButton::handleButtonRelease(bool& lMouseDown, bool& rMouseDown, PPEvent* event, EEventDescriptor postEvent)
{
	lMouseDown = false;
	if (clickable && !rMouseDown && pressed)
	{
		pressed = false;
		
		if (update)
			parentScreen->paintControl(this);			
		
		if (hit(*reinterpret_cast<const PPPoint*>(event->getDataPtr())))
		{
			PPEvent e(postEvent);
			eventListener->handleEvent(reinterpret_cast<PPObject*>(this), &e); 
		}
		
	}
}

