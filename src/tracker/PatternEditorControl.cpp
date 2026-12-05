/*
 *  tracker/PatternEditorControl.cpp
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

#include "PatternEditorControl.h"
#include <cmath>
#include "GraphicsAbstract.h"
#include "Tools.h"
#include "Screen.h"
#include "Control.h"
#include "Font.h"
#include "VectorFont.h"

#include <algorithm>
#include "XModule.h"
#include "Menu.h"
#include "Undo.h"
#include "ContextMenu.h"
#include "KeyBindings.h"
#include "DialogBase.h"
#include "PPUIConfig.h"

#include "TrackerConfig.h"
#include "ControlIDs.h"

#define SCROLLBARWIDTH  SCROLLBUTTONSIZE

PatternEditorControl::PatternEditorControl(pp_int32 id, PPScreen* parentScreen, EventListenerInterface* eventListener,
										   const PPPoint& location, const PPSize& size, bool border/*= true*/) :
	PPControl(id, parentScreen, eventListener, location, size),
	borderColor(&TrackerConfig::colorThemeMain),
	cursorColor(&TrackerConfig::colorPatternEditorCursorLine),
	selectionColor(&TrackerConfig::colorPatternEditorSelection),
	font(NULL),
	hTopScrollbar(NULL), hBottomScrollbar(NULL), vLeftScrollbar(NULL), vRightScrollbar(NULL),
	caughtControl(NULL),
	controlCaughtByLMouseButton(false), controlCaughtByRMouseButton(false),
	patternEditor(NULL), module(NULL), pattern(NULL),
	currentOrderlistIndex(0),
	songPos(),
	startIndex(0), startPos(0), visualScrollOffset(0.0), smoothFollowRow(-1),
	visibleWidth(0), visibleHeight(0), slotSize(0),
	muteChannels(),
	recChannels(),
	cursorPositions(),
	cursorSizes(),
	cursorCopy(), preCursor(), ppreCursor(NULL),
	startSelection(false),
	keyboardStartSelection(false),
	assureUpdate(false), assureCursor(false),
	selectionTicker(0),
	hasDragged(false),
	moveSelection(false),
	moveSelectionInitialPos(),
	moveSelectionFinalPos(),
	menuPosX(0),
	menuPosY(0),
	menuInvokeChannel(-1), lastMenuInvokeChannel(-1),
	editMenuControl(NULL),
	eventKeyDownBindings(NULL),
	scanCodeBindings(NULL),
	eventKeyDownBindingsMilkyTracker(NULL), scanCodeBindingsMilkyTracker(NULL), eventKeyDownBindingsFastTracker(NULL), scanCodeBindingsFastTracker(NULL),
	editMode(),
	selectionKeyModifier(0),
	lastAction(RMouseDownActionInvalid), RMouseDownInChannelHeading(-1),

	dialog(NULL),
	transposeHandlerResponder(NULL)
{
	fprintf(stderr, "%d %d\n", undoInfo.startIndex, undoInfo.startPos);

	// default color
	bgColor.r = 0;
	bgColor.g = 0;
	bgColor.b = 0;

	vLeftScrollbar = new PPScrollbar(0, parentScreen, this, PPPoint(location.x, location.y), size.height, false);
	vRightScrollbar = new PPScrollbar(1, parentScreen, this, PPPoint(location.x + size.width - SCROLLBARWIDTH, location.y), size.height, false);
	hTopScrollbar = new PPScrollbar(2, parentScreen, this, PPPoint(location.x + SCROLLBARWIDTH, location.y), size.width - SCROLLBARWIDTH*2, true);
	hBottomScrollbar = new PPScrollbar(3, parentScreen, this, PPPoint(location.x + SCROLLBARWIDTH, location.y + size.height - SCROLLBARWIDTH), size.width - SCROLLBARWIDTH*2, true);

	songPos.orderListIndex = songPos.row = -1;

	// context menu
	editMenuControl = new PPContextMenu(4, parentScreen, this, PPPoint(0,0), TrackerConfig::colorPatternEditorCursorLine, false, PPFont::getFont(PPFont::FONT_SYSTEM));

  if( !parentScreen->getClassic() ){

    moduleMenuControl = new PPContextMenu(4, parentScreen, this, PPPoint(0,0), TrackerConfig::colorPatternEditorCursorLine);
    moduleMenuControl->setSubMenu(true);
    moduleMenuControl->addEntry("New", MAINMENU_ZAP);
    moduleMenuControl->addEntry("Load", MAINMENU_LOAD);
    moduleMenuControl->addEntry("Save", MAINMENU_SAVE);
    moduleMenuControl->addEntry("Save as", MAINMENU_SAVEAS);
    moduleMenuControl->addEntry("\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4", -1);
    moduleMenuControl->addEntry("Optimize", MAINMENU_OPTIMIZE);
    moduleMenuControl->addEntry("Playback mode", MAINMENU_QUICKOPTIONS);

    patternMenuControl = new PPContextMenu(4, parentScreen, this, PPPoint(0,0), TrackerConfig::colorPatternEditorCursorLine);
    patternMenuControl->setSubMenu(true);
    patternMenuControl->addEntry("Transpose", MAINMENU_TRANSPOSE);
    patternMenuControl->addEntry("Advanced edit", MAINMENU_ADVEDIT);
	patternMenuControl->addEntry("Toggle #/b notation", BUTTON_PATTERN_SHARPFLAT);
    patternMenuControl->addEntry("\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4", -1);
    patternMenuControl->addEntry("Render to sample", BUTTON_PATTERN_CAPTURE);
    patternMenuControl->addEntry("Render to sample [overdub]", BUTTON_PATTERN_CAPTURE_OVERDUB);

	keyboardMenuControl = new PPContextMenu(4, parentScreen, this, PPPoint(0,0), TrackerConfig::colorPatternEditorCursorLine);
    keyboardMenuControl->setSubMenu(true);
    keyboardMenuControl->addEntry("Octave +", BUTTON_OCTAVE_PLUS );
    keyboardMenuControl->addEntry("Octave -", BUTTON_OCTAVE_MINUS );
    keyboardMenuControl->addEntry("Step +", BUTTON_ADD_PLUS );
    keyboardMenuControl->addEntry("Step -", BUTTON_ADD_MINUS );

    editMenuControl->addEntry("Song          >", 0xFFFF, moduleMenuControl);
    editMenuControl->addEntry("Pattern       >", 0xFFFF, patternMenuControl);
    editMenuControl->addEntry("Keyboard      >", 0xFFFF, keyboardMenuControl);


    channelMenuControl = new PPContextMenu(4, parentScreen, this, PPPoint(0,0), TrackerConfig::colorPatternEditorCursorLine);
    channelMenuControl->setSubMenu(true);
    channelMenuControl->addEntry("Mute", MenuCommandIDMuteChannel);
    channelMenuControl->addEntry("Solo", MenuCommandIDSoloChannel);
    channelMenuControl->addEntry("Unmute all", MenuCommandIDUnmuteAll);
    channelMenuControl->addEntry("\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4", -1);
    channelMenuControl->addEntry("Select", MenuCommandIDSelectChannel);
    channelMenuControl->addEntry("Select all", MenuCommandIDSelectAll);
    channelMenuControl->addEntry("Swap", MenuCommandIDSwapChannels);
    channelMenuControl->addEntry("\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4", -1);
    channelMenuControl->addEntry("Add", MenuCommandIDChannelAdd);
    channelMenuControl->addEntry("Delete", MenuCommandIDChannelDelete);
    editMenuControl->addEntry("Channel       >", 0xFFFF, channelMenuControl);

	helpMenuControl = new PPContextMenu(4, parentScreen, this, PPPoint(0,0), TrackerConfig::colorPatternEditorCursorLine);
    helpMenuControl->setSubMenu(true);
    helpMenuControl->addEntry("MilkyCat Help", MAINMENU_HELP );
    helpMenuControl->addEntry("About MilkyCat", MAINMENU_ABOUT );
    editMenuControl->addEntry("Help          >", 0xFFFF, helpMenuControl);

    editMenuControl->addEntry("\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4", -1);
    editMenuControl->addEntry("Undo", MenuCommandIDUndo);
    editMenuControl->addEntry("Redo", MenuCommandIDRedo);
    editMenuControl->addEntry("\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4", -1);
    editMenuControl->addEntry("Cut", MenuCommandIDCut);
    editMenuControl->addEntry("Copy", MenuCommandIDCopy);
    editMenuControl->addEntry("Paste", MenuCommandIDPaste);

    editMenuPasteControl = new PPContextMenu(4, parentScreen, this, PPPoint(0,0), TrackerConfig::colorPatternEditorCursorLine);
	editMenuPasteControl->setSubMenu(true);
    editMenuPasteControl->addEntry("Paste Porous", MenuCommandIDPorousPaste);
    editMenuPasteControl->addEntry("Paste Repeat [ctrl+r]", MenuCommandIDPasteStepFill);
    editMenuControl->addEntry("Paste special >", 0xFFF, editMenuPasteControl );

    editMenuControl->addEntry("\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4", -1);
    editMenuControl->addEntry("Toggle follow", BUTTON_ABOUT_FOLLOWSONG);

  }else{
    editMenuControl->addEntry("Mute channel", MenuCommandIDMuteChannel);
    editMenuControl->addEntry("Solo channel", MenuCommandIDSoloChannel);
    editMenuControl->addEntry("Unmute all", MenuCommandIDUnmuteAll);
    editMenuControl->addEntry("\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4", -1);
    editMenuControl->addEntry("Mark channel", MenuCommandIDSelectChannel);
    editMenuControl->addEntry("Mark all", MenuCommandIDSelectAll);
    editMenuControl->addEntry("\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4", -1);
    editMenuControl->addEntry("Undo", MenuCommandIDUndo);
    editMenuControl->addEntry("Redo", MenuCommandIDRedo);
    editMenuControl->addEntry("\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4", -1);
    editMenuControl->addEntry("Cut", MenuCommandIDCut);
    editMenuControl->addEntry("Copy", MenuCommandIDCopy);
    editMenuControl->addEntry("Paste", MenuCommandIDPaste);
    editMenuControl->addEntry("Porous Paste", MenuCommandIDPorousPaste);
    editMenuControl->addEntry("\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4\xc4", -1);
    editMenuControl->addEntry("Swap channels", MenuCommandIDSwapChannels);
  }

	//editMenuControl->setNotifyParentOnHide(true);

	initKeyBindings();

#ifdef __LOWRES__
	setFont(PPFont::getFont(PPFont::FONT_TINY));
#else
	setFont(PPFont::getFont(PPFont::FONT_SYSTEM));
#endif

	setRecordMode(false);

	transposeHandlerResponder = new TransposeHandlerResponder(*this);
}

PatternEditorControl::~PatternEditorControl()
{
	if (patternEditor)
		patternEditor->removeNotificationListener(this);

	delete vLeftScrollbar;
	delete vRightScrollbar;
	delete hTopScrollbar;
	delete hBottomScrollbar;

	delete editMenuControl;
	delete editMenuPasteControl;

	delete eventKeyDownBindingsMilkyTracker;
	delete scanCodeBindingsMilkyTracker;
	delete eventKeyDownBindingsFastTracker;
	delete scanCodeBindingsFastTracker;

	delete transposeHandlerResponder;
	delete dialog;
}

void PatternEditorControl::setFont(PPFont* font)
{
	this->font = font;
	preparePatternGlyphs();

	adjustExtents();

	if( parentScreen->getClassic() ){
		// classic contextmenu font scales along with patternfont
		editMenuControl->setFont(font);
	}

	assureCursorVisible();
}

void PatternEditorControl::setUsePatternMono(bool enabled)
{
	if (usePatternMono == enabled)
		return;
	usePatternMono = enabled;
	preparePatternGlyphs();
	adjustExtents();
}

bool PatternEditorControl::usesModernPatternLayout() const
{
#ifndef __LOWRES__
	return !parentScreen->getClassic() && parentScreen->getFlat();
#else
	return false;
#endif
}

void PatternEditorControl::setSpacing(pp_uint32 spacing)
{
	properties.spacing = spacing;
	adjustExtents();
}

void PatternEditorControl::preparePatternGlyphs()
{
	patternGlyphs.fill(nullptr);
	auto* fonts = PPVectorFontManager::getInstance();
	if (!usePatternMono || !fonts->isRoleAvailable(FontRole::PatternMono))
		return;

	const pp_int32 cellWidth = font->getCharWidth();
	const pp_int32 cellHeight = font->getCharHeight();
	// PatternTools emits these ASCII characters for notes, row numbers, volumes and effects.
	const char alphabet[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZb#+-<>";

	// The display scales the software buffer after painting. Fit in framebuffer pixels.
	for (pp_int32 pixelSize = 2 * cellHeight; pixelSize > 0; --pixelSize)
	{
		std::array<const CachedGlyph*, 128> glyphs{};
		pp_int32 left = 0, right = 0, ascent = 0, descent = 0;

		for (const char* ch = alphabet; *ch; ++ch)
		{
			const auto* glyph = fonts->getGlyph(FontRole::PatternMono, pixelSize, 1, *ch);
			glyphs[static_cast<unsigned char>(*ch)] = glyph;
			if (!glyph)
				continue;

			left = std::min(left, glyph->bearingX);
			right = std::max(right, std::max(glyph->advance, glyph->bearingX + glyph->width));
			ascent = std::max(ascent, glyph->bearingY);
			descent = std::max(descent, glyph->height - glyph->bearingY);
		}

		const pp_int32 inkWidth = right - left;
		const pp_int32 inkHeight = ascent + descent;
		if (inkWidth > cellWidth || inkHeight > cellHeight)
			continue;

		if (!glyphs['0'])
			return;

		compactCharWidth = cellWidth;
		const pp_int32 narrowWidth = cellWidth - 1;
		bool fits = inkWidth <= narrowWidth;
		for (const char* ch = alphabet; fits && *ch; ++ch)
		{
			const auto* retinaGlyph = fonts->getGlyph(FontRole::PatternMono, pixelSize * 2, 1, *ch);
			fits = glyphs[static_cast<unsigned char>(*ch)] && retinaGlyph &&
				   retinaGlyph->width <= narrowWidth * 2 && retinaGlyph->height <= cellHeight * 2;
		}
		// Note-off, volume slides and unknown effects retain their bitmap glyphs.
		for (pp_uint8 ch : {0xf1, 0xf2, 0xf3, 0xfa, 0xfd, 0xfe})
			for (pp_int32 y = 0; fits && y < cellHeight; ++y)
				fits = !font->getPixelBit(ch, narrowWidth, y);
		if (fits)
			compactCharWidth = narrowWidth;

		patternGlyphs = glyphs;
		patternGlyphSize = pixelSize;
		patternGlyphOriginX = (cellWidth - inkWidth) / 2 - left;
		patternGlyphBaseline = (cellHeight - inkHeight) / 2 + ascent;
		break;
	}
}

void PatternEditorControl::drawPatternText(PPGraphicsAbstract* g, const char* text, pp_int32 x, pp_int32 y,
										   const std::array<const CachedGlyph*, 128>& renderGlyphs) const
{
	if (!patternGlyphs['0'])
	{
		g->drawString(text, x, y);
		return;
	}

	const pp_int32 cellWidth = patternCharWidth;
	const pp_int32 cellHeight = font->getCharHeight();
	for (const auto* ch = reinterpret_cast<const pp_uint8*>(text); *ch; ++ch, x += cellWidth)
	{
		const auto* glyph = *ch < renderGlyphs.size() ? renderGlyphs[*ch] : nullptr;
		if (glyph)
		{
			if (!glyph->alpha.empty())
				g->drawRenderGlyph(glyph->alpha.data(), glyph->width, glyph->height, glyph->pitch,
								   x + patternGlyphOriginX, y + patternGlyphBaseline, glyph->bearingX,
								   -glyph->bearingY, PPRect(x, y, x + cellWidth, y + cellHeight));
		}
		else if (*ch == 0xf4)
			g->setPixel(x + cellWidth / 2, y + cellHeight / 2);
		else
			g->drawChar(*ch, x, y);
	}
}

bool PatternEditorControl::releaseScrollbar()
{
	if (!caughtControl)
		return false;

	PPPoint point = caughtControl->getLocation();
	PPEvent release(controlCaughtByRMouseButton ? eRMouseUp : eLMouseUp, &point, sizeof point);
	dispatchEvent(&release);
	return true;
}

void PatternEditorControl::updateScrollbarGeometry()
{
	const auto update = [this](PPScrollbar*& bar, pp_int32 id, const PPPoint& p, pp_int32 length, bool horizontal)
	{
		if (!bar)
			bar = new PPScrollbar(id, parentScreen, this, p, length, horizontal);
		else
		{
			if (bar->getLocation().x != p.x || bar->getLocation().y != p.y)
				bar->setLocation(p);
			const pp_int32 current = horizontal ? bar->getSize().width : bar->getSize().height;
			if (current != length)
				bar->setSize(length);
		}
	};

	update(vLeftScrollbar, 0, PPPoint(location.x, location.y), size.height, false);
	update(vRightScrollbar, 1, PPPoint(location.x + size.width - SCROLLBARWIDTH, location.y), size.height, false);
	update(hTopScrollbar, 2, PPPoint(location.x + SCROLLBARWIDTH, location.y), size.width - SCROLLBARWIDTH*2, true);
	update(hBottomScrollbar, 3, PPPoint(location.x + SCROLLBARWIDTH, location.y + size.height - SCROLLBARWIDTH), size.width - SCROLLBARWIDTH*2, true);

	adjustScrollBarSizes();
	assureCursorVisible();
}

void PatternEditorControl::setSize(const PPSize& size)
{
	if (this->size == size)
		return;

	PPControl::setSize(size);

	visibleWidth = size.width - (getRowCountWidth() + 4) - SCROLLBARWIDTH*2;
	visibleHeight = size.height - (font->getCharHeight() + 4) - SCROLLBARWIDTH*2;

	updateScrollbarGeometry();
}

void PatternEditorControl::setLocation(const PPPoint& location)
{
	if (this->location.x == location.x && this->location.y == location.y)
		return;

	PPControl::setLocation(location);

	visibleWidth = size.width - (getRowCountWidth() + 4) - SCROLLBARWIDTH*2;
	visibleHeight = size.height - (font->getCharHeight() + 4) - SCROLLBARWIDTH*2;

	updateScrollbarGeometry();
}

static inline pp_int32 myMod(pp_int32 a, pp_int32 b)
{
	pp_int32 r = a % b;
	return r < 0 ? b + r : r;
}

void PatternEditorControl::paint(PPGraphicsAbstract* g)
{
	if (!isVisible())
		return;

	// ;----------------- make layout extents
	adjustExtents();
	validate();

	const bool modernPattern = usesModernPatternLayout();
	const bool focused = hasFocus || !properties.showFocus;

	// ;----------------- colors
	PPColor lineColor;

	if (focused)
		lineColor = *cursorColor;
	else
		lineColor.r = lineColor.g = lineColor.b = 64;

	PPColor bColor = *borderColor, dColor = *borderColor, bCursor = lineColor, dCursor = lineColor;
	// adjust dark color
	dColor.scaleFixed(32768);
	// adjust bright color
	bColor.scaleFixed(87163);
	// adjust dark color
	dCursor.scaleFixed(32768);
	// adjust bright color
	bCursor.scaleFixed(87163);

	g->setRect(location.x+SCROLLBARWIDTH, location.y+SCROLLBARWIDTH,
			   location.x + size.width - SCROLLBARWIDTH, location.y + size.height - SCROLLBARWIDTH);

	g->setColor(bgColor);

	g->fill();

	g->setFont(font);

	// ;----------------- not going any further with invalid pattern
	if (pattern == NULL)
		return;

#ifndef __LOWRES__
	const PPUIText muteStyle(FontRole::UiMedium, font, modernPattern);
#endif

	auto renderGlyphs = patternGlyphs;
	if (patternGlyphs['0'])
	{
		const auto renderSize = g->getRenderFontSize(patternGlyphSize);
		if (renderSize != patternGlyphSize)
		{
			auto* fonts = PPVectorFontManager::getInstance();
			for (pp_uint32 ch = 0; ch < renderGlyphs.size(); ++ch)
				if (patternGlyphs[ch])
					renderGlyphs[ch] = fonts->getGlyph(FontRole::PatternMono, renderSize, 1, ch);
		}
	}

	char name[32];

	mp_sint32 i,j;

	// ;----------------- selection layout
	PatternEditorTools::Position selectionStart, selectionEnd;
	selectionStart = patternEditor->getSelection().start;
	selectionEnd = patternEditor->getSelection().end;

	PPString statusLine;
	PPFont  *statusFont = font->getFontId() == PPFont::FONT_LARGE || font->getFontId() == PPFont::FONT_HUGE
						? PPFont::getFont(PPFont::FONT_SYSTEM)
						: PPFont::getFont(PPFont::FONT_TINY);

	PatternEditorTools::flattenSelection(selectionStart, selectionEnd);

	// only entire instrument column is allowed
	if (selectionStart.inner >= 1 && selectionStart.inner<=2)
		selectionStart.inner = 1;
	if (selectionEnd.inner >= 1 && selectionEnd.inner<=2)
		selectionEnd.inner = 2;
	// only entire volume column is allowed
	if (selectionStart.inner >= 3 && selectionStart.inner<=4)
		selectionStart.inner = 3;
	if (selectionEnd.inner >= 3 && selectionEnd.inner<=4)
		selectionEnd.inner = 4;

	PatternEditorTools::Position& cursor = patternEditor->getCursor();

	if (cursor.inner < 0 || cursor.inner >= 8)
		cursor.inner = 0;

	// ;----------------- some constants
	PatternTools* patternTools = &this->patternTools;

	// ;----------------- Little adjustment for scrolling in center
	if (properties.scrollMode == ScrollModeToCenter)
	{
		if ((size.height - (SCROLLBARWIDTH + ((signed)font->getCharHeight()+4)))/(signed)font->getCharHeight() > (pattern->rows - startIndex + 1) && startIndex > 0)
			startIndex--;
	}

	// ;----------------- start painting rows
	pp_int32 startx = location.x + SCROLLBARWIDTH + getRowCountWidth() + 4;

	pp_int32 previousPatternIndex = currentOrderlistIndex;
	pp_int32 previousRowIndex = 0;

	pp_int32 nextPatternIndex = currentOrderlistIndex;
	pp_int32 nextRowIndex = this->pattern->rows-1;

	pp_int32 songPosOrderListIndex = currentOrderlistIndex;

	TXMPattern* pattern = this->pattern;

	// ----------------- colors -----------------
	PPColor noteColor = TrackerConfig::colorPatternEditorNote;
	PPColor insColor = TrackerConfig::colorPatternEditorInstrument;
	PPColor volColor = TrackerConfig::colorPatternEditorVolume;
	PPColor effColor = TrackerConfig::colorPatternEditorEffect;
	PPColor opColor = TrackerConfig::colorPatternEditorOperand;
	PPColor hiLightPrimary = TrackerConfig::colorHighLight_1;
	PPColor hiLightSecondary = TrackerConfig::colorHighLight_2;
	PPColor hiLightPrimaryRow = TrackerConfig::colorRowHighLight_1;
	PPColor hiLightSecondaryRow = TrackerConfig::colorRowHighLight_2;

	PPColor textColor = PPUIConfig::getInstance()->getColor(PPUIConfig::ColorStaticText);

	pp_int32 numVisibleChannels = patternEditor->getNumChannels();

	// channel headers and status line are independent of the scroll clip
		// draw channels
		for (j = startPos; j < numVisibleChannels; j++)
		{

			g->setFont(font);
			pp_int32 px = (location.x + (j-startPos) * slotSize + SCROLLBARWIDTH) + (getRowCountWidth() + 4);

			// columns are already in invisible area => abort
			if (px >= location.x + size.width)
				break;

			pp_int32 py = location.y + SCROLLBARWIDTH;

			PPRect header(px, py, px+slotSize-3, py + font->getCharHeight()+1);
			if (modernPattern)
			{
				PPColor headerColor = bgColor;
				headerColor.interpolateFixed(*borderColor, 30000);
				g->setColor(menuInvokeChannel == j ? *selectionColor : headerColor);
				g->fill(header);
			}
			else
			{
				const bool activeHeader = menuInvokeChannel == j;
				PPColor dark = activeHeader ? dColor.invert() : dColor;
				PPColor bright = dark;
				dark.scaleFixed(activeHeader ? 30000 : 50000);
				bright.scaleFixed(activeHeader ? 60000 : 80000);
				g->fillVerticalShaded(header, bright, dark, false);
			}

			if (modernPattern)
			{
				PPColor numberColor = textColor;
				numberColor.interpolateFixed(dColor, muteChannels[j] ? 32768 : 57344);
				g->setColor(menuInvokeChannel == j ? textColor : numberColor);
			}
			else if (muteChannels[j])
			{
				g->setColor(128, 128, 128);
			}
			else
			{
				if (!(j&1))
					g->setColor(hiLightPrimary);
				else
					g->setColor(textColor);

				if (j == menuInvokeChannel)
				{
					PPColor col = g->getColor();
					col.r = textColor.r - col.r;
					col.g = textColor.g - col.g;
					col.b = textColor.b - col.b;
					col.clamp();
					g->setColor(col);
				}
			}

			sprintf(name, "%i", j+1);

#ifndef __LOWRES__
			const bool modernNumber = modernPattern && renderGlyphs['0'];
			const bool modernMute = muteChannels[j] && muteStyle.isModern();
			if (modernNumber || modernMute)
			{
				const char* muteLabel = modernMute ? " Mute" : (muteChannels[j] ? " <Mute>" : "");
				const pp_int32 numberWidth = strlen(name) * (modernNumber ? patternCharWidth : font->getCharWidth());
				const pp_int32 labelWidth = numberWidth + muteStyle.getStrWidth(muteLabel);
				const pp_int32 labelX = px + (slotSize >> 1) - (labelWidth >> 1);
				const PPColor oldColor = g->getColor();

				if (modernNumber)
					drawPatternText(g, name, labelX, py + 1, renderGlyphs);
				else
					g->drawString(name, labelX, py + 1);
				g->setColor(oldColor);
				if (modernMute)
				{
					PPColor muteColor = textColor;
					muteColor.interpolateFixed(dColor, 45056);
					g->setColor(muteColor);
					muteStyle.draw(g, muteLabel, labelX + numberWidth, py + 1);
					g->setColor(oldColor);
				}
				else if (muteChannels[j])
					g->drawString(muteLabel, labelX + numberWidth, py + 1);
			}
			else
#endif
			{
				if (muteChannels[j])
					strcat(name, " <Mute>");

				g->drawString(name, px + (slotSize>>1)-(((pp_int32)strlen(name)*font->getCharWidth())>>1), py+1);
			}

			if (cursor.channel == j) {
				py = py + font->getCharHeight() + 6;

				g->setFont( statusFont );
				drawStatus( statusLine, opColor, g, cursor, font, -(font->getCharWidth()*2) +  px - 2  );
			}
		}


	const PPRect savedClip = g->getRect();
	g->setRect(location.x + SCROLLBARWIDTH, getPatternRowY(),
			   location.x + size.width - SCROLLBARWIDTH,
			   location.y + size.height - SCROLLBARWIDTH);

	const double physicalScale = g->getPhysicalScaleFactor();
	const pp_int32 physicalOffset = physicalScale != 1.0 ?
		(pp_int32)llround(visualScrollOffset * physicalScale) : 0;
	const pp_int32 logicalOffset = physicalScale != 1.0 ? 0 : (pp_int32)llround(visualScrollOffset);
	const pp_int32 savedPhysicalOffset = g->getPhysicalOffsetY();
	g->setPhysicalOffsetY(physicalOffset);

	const pp_int32 firstVisualRow = std::max(0, startIndex - (visualScrollOffset > 0.0 ? 1 : 0));
	for (pp_int32 i2 = firstVisualRow;; i2++)
	{
		i = i2 < 0 ? startIndex - i2 - 1: i2;

		pp_int32 px = location.x + SCROLLBARWIDTH;

		pp_int32 py = getPatternRowY() + logicalOffset + (i - startIndex) * font->getCharHeight();

		// rows are already in invisible area => abort
		if (py >= location.y + size.height)
			break;

		pp_int32 row = i;


		if (properties.prospective && properties.scrollMode == ScrollModeStayInCenter && currentOrderlistIndex != -1)
		{
			if (i < 0)
			{
				previousRowIndex--;
				if (previousRowIndex < 0)
				{
					previousPatternIndex--;
					if (previousPatternIndex >= 0)
					{
						pattern = &module->phead[module->header.ord[previousPatternIndex]];
						previousRowIndex = pattern->rows-1;

						noteColor.set(TrackerConfig::colorThemeMain.r, TrackerConfig::colorThemeMain.g, TrackerConfig::colorThemeMain.b);
						insColor = volColor = effColor = opColor = noteColor;
					}
					else
					{
						continue;
					}
				}

				songPosOrderListIndex = previousPatternIndex;
				row = previousRowIndex;
			}
			else if (i >= this->pattern->rows)
			{
				nextRowIndex++;
				if (nextRowIndex == pattern->rows && nextPatternIndex < module->header.ordnum)
				{
					nextPatternIndex++;
					if (nextPatternIndex < module->header.ordnum)
					{
						pattern = &module->phead[module->header.ord[nextPatternIndex]];
						nextRowIndex = 0;

						// Outside current range display colors of main theme
						noteColor.set(TrackerConfig::colorThemeMain.r, TrackerConfig::colorThemeMain.g, TrackerConfig::colorThemeMain.b);
						insColor = volColor = effColor = opColor = noteColor;
					}
					else
					{
						continue;
					}
				}
				else if (nextPatternIndex >= module->header.ordnum)
				{
					continue;
				}

				songPosOrderListIndex = nextPatternIndex;
				row = nextRowIndex;
			}
			else
			{
				songPosOrderListIndex = currentOrderlistIndex;
				pattern = this->pattern;

				// inside current range display colors as usual
				noteColor = TrackerConfig::colorPatternEditorNote;
				insColor = TrackerConfig::colorPatternEditorInstrument;
				volColor = TrackerConfig::colorPatternEditorVolume;
				effColor = TrackerConfig::colorPatternEditorEffect;
				opColor = TrackerConfig::colorPatternEditorOperand;
			}
		}
		else
		{
			if (i2 < 0 || i2 >= pattern->rows)
				continue;

			row = i;
		}

		const bool primaryRow = !(i % properties.highlightSpacingPrimary);
		const bool secondaryRow = !(i % properties.highlightSpacingSecondary);
		const bool playbackRow =
			(row == songPos.row && songPosOrderListIndex == songPos.orderListIndex) ||
			(i >= 0 && i < pattern->rows && i == songPos.row && songPos.orderListIndex == -1);

		PPColor rowBackground = bgColor;
		if (primaryRow && properties.highLightRowPrimary)
			rowBackground = hiLightPrimaryRow;
		else if (secondaryRow && properties.highLightRowSecondary)
			rowBackground = hiLightSecondaryRow;

		if (playbackRow)
		{
			if (modernPattern)
				rowBackground.interpolateFixed(*selectionColor, 32768);
			else
				rowBackground = PPColor(TrackerConfig::colorThemeMain.r >> 1,
										TrackerConfig::colorThemeMain.g >> 1,
										TrackerConfig::colorThemeMain.b >> 1);
		}

		const bool followCursor = (i == cursor.row && cursor.row == smoothFollowRow);
		const bool fixedPlayhead = visualScrollOffset > 0.0 && (playbackRow || followCursor);
		const pp_int32 highlightY = py - (fixedPlayhead ? logicalOffset : 0);
		g->setPhysicalOffsetY(fixedPlayhead ? 0 : physicalOffset);

		if (i == cursor.row)
		{
			rowBackground = modernPattern ? TrackerConfig::colorPatternEditorCursorLine : lineColor;
			g->setColor(modernPattern ? (focused ? *cursorColor : rowBackground) : bCursor);
			g->drawHLine(startx - (getRowCountWidth() + 4), startx+visibleWidth, highlightY - 1);
			g->setColor(modernPattern ? rowBackground : dCursor);
			g->drawHLine(startx - (getRowCountWidth() + 4), startx+visibleWidth, highlightY + (pp_int32)font->getCharHeight());
		}

		if (i == cursor.row || playbackRow || (primaryRow && properties.highLightRowPrimary) ||
			(secondaryRow && properties.highLightRowSecondary))
		{
			g->setColor(rowBackground);
			for (pp_int32 k = 0; k < (pp_int32)font->getCharHeight(); k++)
				g->drawHLine(startx - (getRowCountWidth() + 4), startx+visibleWidth, highlightY + k);
		}
		g->setPhysicalOffsetY(physicalOffset);

		// In the flat layout the secondary text role supplies the row numbers.
		g->setColor(modernPattern || secondaryRow ? hiLightSecondary : textColor);
		if (!modernPattern && primaryRow)
			g->setColor(hiLightPrimary);

		if (properties.hexCount)
			PatternTools::convertToHex(name, myMod(row, pattern->rows), properties.prospective ? 2 : PatternTools::getHexNumDigits(pattern->rows-1));
		else
			PatternTools::convertToDec(name, myMod(row, pattern->rows), properties.prospective ? 3 : PatternTools::getDecNumDigits(pattern->rows-1));

		g->setFont(font);
		drawPatternText(g, name, px, py, renderGlyphs);

		for (j = startPos; j < numVisibleChannels; j++)
		{
			pp_int32 px = (j-startPos) * slotSize + startx;

			// columns are already in invisible area => abort
			if (px >= location.x + size.width)
				break;

			PPColor cellBackground = rowBackground;
			if (j >= selectionStart.channel && i >= selectionStart.row &&
				j <= selectionEnd.channel && i <= selectionEnd.row && i < this->pattern->rows)
			{
				cellBackground = *selectionColor;
				g->setColor(cellBackground);

				if (!modernPattern && playbackRow)
				{
					PPColor c = g->getColor();
					c.r = (TrackerConfig::colorThemeMain.r + c.r)>>1;
					c.g = (TrackerConfig::colorThemeMain.g + c.g)>>1;
					c.b = (TrackerConfig::colorThemeMain.b + c.b)>>1;
					c.clamp();
					g->setColor(c);
				}

				if (!modernPattern && i == cursor.row)
				{
					PPColor c = g->getColor();
					c.r+=lineColor.r;
					c.g+=lineColor.g;
					c.b+=lineColor.b;
					c.clamp();
					g->setColor(c);
				}

				if (selectionStart.channel == selectionEnd.channel && j == selectionStart.channel)
				{
					pp_int32 startx = cursorPositions[selectionStart.inner];
					pp_int32 endx = cursorPositions[selectionEnd.inner] + cursorSizes[selectionEnd.inner];
					g->fill(PPRect(px + startx, py - (i == cursor.row ? 1 : 0), px + endx, py + font->getCharHeight() + (i == cursor.row ? 1 : 0)));
				}
				else if (j == selectionStart.channel)
				{
					pp_int32 offset = cursorPositions[selectionStart.inner];
					g->fill(PPRect(px + offset, py - (i == cursor.row ? 1 : 0), px + slotSize, py + font->getCharHeight() + (i == cursor.row ? 1 : 0)));
				}
				else if (j == selectionEnd.channel)
				{
					pp_int32 offset = cursorPositions[selectionEnd.inner] + cursorSizes[selectionEnd.inner];
					g->fill(PPRect(px, py - (i == cursor.row ? 1 : 0), px + offset, py + font->getCharHeight() + (i == cursor.row ? 1 : 0)));
				}
				else
				{
					g->fill(PPRect(px, py - (i == cursor.row ? 1 : 0), px + slotSize, py + font->getCharHeight() + (i == cursor.row ? 1 : 0)));
				}
			}

			// --------------------- draw cursor ---------------------
			if (j == cursor.channel &&
				i == cursor.row)
			{
				const bool fixedCursor = visualScrollOffset > 0.0 && cursor.row == smoothFollowRow;
				const pp_int32 cursorY = py - (fixedCursor ? logicalOffset : 0);
				if (fixedCursor)
					g->setPhysicalOffsetY(0);
				if (focused)
					cellBackground = TrackerConfig::colorPatternEditorCursor;
				else if (modernPattern)
					cellBackground.interpolateFixed(TrackerConfig::colorPatternEditorCursor, 32768);
				else
					cellBackground = PPUIConfig::getInstance()->getColor(PPUIConfig::ColorGrayedOutSelection);
				g->setColor(cellBackground);

				for (pp_int32 k = cursorPositions[cursor.inner]; k < cursorPositions[cursor.inner]+cursorSizes[cursor.inner]; k++)
					g->drawVLine(cursorY, cursorY + font->getCharHeight(), px + k);

				PPColor c = g->getColor();
				PPColor c2 = c;
				if (!modernPattern)
				{
					c.scaleFixed(32768);
					c2.scaleFixed(87163);
				}
				g->setColor(c2);
				g->drawHLine(px + cursorPositions[cursor.inner], px + cursorPositions[cursor.inner]+cursorSizes[cursor.inner], cursorY - 1);
				g->setColor(c);
				g->drawHLine(px + cursorPositions[cursor.inner], px + cursorPositions[cursor.inner]+cursorSizes[cursor.inner], cursorY + font->getCharHeight());
				if (fixedCursor)
					g->setPhysicalOffsetY(physicalOffset);
			}

			patternTools->setPosition(pattern, j, row);

			pp_int32 eff, op;
			patternTools->getEffect(PatternTools::getMainEffectIndex(*pattern), eff, op);
			patternTools->convertEffectsToFT2(eff, op);

			pp_int32 volume = 0;
			if (pattern->effnum >= 2)
			{
				pp_int32 volEffect, volOperand;
				patternTools->getEffect(0, volEffect, volOperand);
				patternTools->convertEffectsToFT2(volEffect, volOperand);
				volume = patternTools->getVolumeFromEffect(volEffect, volOperand);
			}

			const auto fieldColor = [&](PPColor color, bool placeholder)
			{
				if (muteChannels[j])
					color.scaleFixed(properties.muteFade);
				if (modernPattern && placeholder)
					color.interpolateFixed(cellBackground, 16384);
				return color;
			};

			const pp_int32 note = patternTools->getNote();
			PPColor noteCol = noteColor;

			// Show notes in red if outside PT 3 octaves
			if(properties.ptNoteLimit
			   && note > 0
			   && ((note >= 71 && note < patternTools->getNoteOffNote())
				   || note < 36))
			{
				noteCol.set(0xff,00,00);
			}

			g->setColor(fieldColor(noteCol, note == 0));
			patternTools->getNoteName(name, note);
			drawPatternText(g, name, px + cursorPositions[0], py, renderGlyphs);

			const pp_uint32 instrument = patternTools->getInstrument();
			g->setColor(fieldColor(insColor, instrument == 0));

			if (instrument)
				patternTools->convertToHex(name, instrument, 2);
			else
			{
				name[0] = name[1] = '\xf4';
				name[2] = 0;
			}

			if (name[0] == '0')
				name[0] = '\xf4';

			if (modernPattern && instrument && name[0] == '\xf4')
			{
				g->setColor(fieldColor(insColor, true));
				drawPatternText(g, "\xf4", px + cursorPositions[1], py, renderGlyphs);
				g->setColor(fieldColor(insColor, false));
				drawPatternText(g, name + 1, px + cursorPositions[2], py, renderGlyphs);
			}
			else
				drawPatternText(g, name, px + cursorPositions[1], py, renderGlyphs);

			patternTools->getVolumeName(name, volume);
			g->setColor(fieldColor(volColor, volume == 0));
			drawPatternText(g, name, px + cursorPositions[3], py, renderGlyphs);

			const bool emptyEffect = eff == 0 && op == 0;

			if (emptyEffect)
			{
				name[0] = properties.zeroEffectCharacter;
				name[1] = 0;
			}
			else
				patternTools->getEffectName(name, eff);

			g->setColor(fieldColor(effColor, emptyEffect));
			drawPatternText(g, name, px + cursorPositions[5], py, renderGlyphs);

			if (emptyEffect)
			{
				name[0] = name[1] = properties.zeroEffectCharacter;
				name[2] = 0;
			}
			else
			{
				patternTools->convertToHex(name, op, 2);
			}

			g->setColor(fieldColor(opColor, emptyEffect));
			drawPatternText(g, name, px + cursorPositions[6], py, renderGlyphs);
		}
	}

	g->setPhysicalOffsetY(savedPhysicalOffset);
	g->setRect(savedClip);

	pp_int32 py = location.y + 3*SCROLLBARWIDTH + statusFont->getCharHeight();

	for (j = startPos; j < numVisibleChannels; j++)
	{

		pp_int32 px = (location.x + (j-startPos) * slotSize + SCROLLBARWIDTH) + (getRowCountWidth() + 4);

		// columns are already in invisible area => abort
		if (px >= location.x + size.width)
			break;

		px += slotSize - 3;

		if (modernPattern)
		{
			PPColor lineCol = *borderColor;
			lineCol.interpolateFixed(bgColor, 45000);
			g->setColor(lineCol);
			g->drawVLine(py, py + size.height, px+1);
		}
		else
		{
			g->setColor(*borderColor);

			g->drawVLine(py, py + size.height, px+1);

			g->setColor(bColor);

			g->drawVLine(py, py + size.height, px);

			g->setColor(dColor);

			g->drawVLine(py, py + size.height, px+2);
		}

	}

	// ;----------------- Margin lines
	// draw margin vertical line
	g->setColor(*borderColor);

	pp_int32 px = location.x + SCROLLBARWIDTH;
	px+=getRowCountWidth() + 1;
	g->drawVLine(py, py + size.height, px+1);

	g->setColor(bColor);
	g->drawVLine(py, py + size.height, px);

	g->setColor(dColor);
	g->drawVLine(py, py + size.height, px+2);

	// draw margin horizontal lines
	for (j = 0; j < visibleWidth / slotSize + 1; j++)
	{
		pp_int32 px = (location.x + j * slotSize + SCROLLBARWIDTH) + (getRowCountWidth() + 4) - 1;

		// columns are already in invisible area => abort
		if (px >= location.x + size.width)
			break;

		pp_int32 py = location.y + SCROLLBARWIDTH;

		py+=font->getCharHeight() + 1;

		// Did we reach the maximum number of channels already?
		// no: just draw seperate horizontal line segments between the vertical margin lines
		if (startPos + j < numVisibleChannels)
		{
			g->setColor(*borderColor);
			g->drawHLine(px, px + slotSize - 1, py+1);

			g->setColor(bColor);
			g->drawHLine(px + 1, px + slotSize - 2, py);

			g->setColor(dColor);
			g->drawHLine(px + 1, px + slotSize - 2, py+2);
		}
		// yes: draw the horizontal margin line completely to the right and abort loop
		else
		{
			g->setColor(*borderColor);
			g->drawHLine(px, location.x + size.width, py+1);

			g->setColor(bColor);
			g->drawHLine(px + 1, location.x + size.width, py);

			g->setColor(dColor);
			g->drawHLine(px + 1, location.x + size.width, py+2);
			break;
		}
	}

	// --------------------- draw moved selection ---------------------
	// Use the same visual scroll transform as the rows: logical offset for
	// unscaled rendering, physical offset for Retina/scaled rendering.
	g->setPhysicalOffsetY(physicalOffset);

	if (properties.advancedDnd && hasValidSelection() && moveSelection)
	{
		pp_int32 moveSelectionRows = moveSelectionFinalPos.row - moveSelectionInitialPos.row;
		pp_int32 moveSelectionChannels = moveSelectionFinalPos.channel - moveSelectionInitialPos.channel;

		pp_int32 i1 = selectionStart.row + moveSelectionRows;
		pp_int32 j1 = selectionStart.channel + moveSelectionChannels;
		pp_int32 i2 = selectionEnd.row + moveSelectionRows;
		pp_int32 j2 = selectionEnd.channel + moveSelectionChannels;

		if (i2 >= 0 && j2 >= 0 && i1 < pattern->rows && j1 < numVisibleChannels)
		{
			i1 = PPTools::clamp(i1, 0, pattern->rows);
			i2 = PPTools::clamp(i2, 0, pattern->rows);
			j1 = PPTools::clamp(j1, 0, numVisibleChannels);
			j2 = PPTools::clamp(j2, 0, numVisibleChannels);

			pp_int32 x1 = (location.x + (j1 - startPos) * slotSize + SCROLLBARWIDTH) + cursorPositions[selectionStart.inner] + (getRowCountWidth() + 4);
			pp_int32 y1 = getPatternRowY() + logicalOffset + (i1 - startIndex) * font->getCharHeight();

			pp_int32 x2 = (location.x + (j2 - startPos) * slotSize + SCROLLBARWIDTH) + cursorPositions[selectionEnd.inner]+cursorSizes[selectionEnd.inner] + (getRowCountWidth() + 3);
			pp_int32 y2 = getPatternRowY() + logicalOffset + (i2 - startIndex + 1) * font->getCharHeight() - 1;

			// use a different color for cloning the selection instead of moving it
			if (::getKeyModifier() & selectionKeyModifier)
				g->setColor(hiLightPrimary);
			else
				g->setColor(textColor);

			const pp_int32 dashLen = 6;

			// inner dashed lines
			g->drawHLineDashed(x1, x2, y1, dashLen, 3);
			g->drawHLineDashed(x1, x2, y2, dashLen, 3 + y2 - y1);
			g->drawVLineDashed(y1, y2, x1, dashLen, 3);
			g->drawVLineDashed(y1, y2+2, x2, dashLen, 3 + x2 - x1);

			// outer dashed lines
			g->drawHLineDashed(x1-1, x2+1, y1-1, dashLen, 1);
			g->drawHLineDashed(x1-1, x2, y2+1, dashLen, 3 + y2 - y1);
			g->drawVLineDashed(y1-1, y2+1, x1-1, dashLen, 1);
			g->drawVLineDashed(y1-1, y2+2, x2+1, dashLen, 3 + x2 - x1);
		}

	}

	g->setPhysicalOffsetY(savedPhysicalOffset);

	// draw scrollbars
	hTopScrollbar->paint(g);
	hBottomScrollbar->paint(g);
	vLeftScrollbar->paint(g);
	vRightScrollbar->paint(g);
}

void PatternEditorControl::attachPatternEditor(PatternEditor* patternEditor)
{
	if (this->patternEditor)
		this->patternEditor->removeNotificationListener(this);

	this->patternEditor = patternEditor;
	patternEditor->addNotificationListener(this);

	this->module = patternEditor->getModule();
	this->pattern = patternEditor->getPattern();

	adjustScrollBarPositionsAndSizes();
}

void PatternEditorControl::reset()
{
	patternEditor->reset();

	menuInvokeChannel = -1;
	menuPosX = menuPosY = 0;

	// clear selection
	startSelection = false;
}

void PatternEditorControl::setNumVisibleChannels(pp_int32 channels)
{
	patternEditor->setNumVisibleChannels(channels);

	adjustScrollBarPositionsAndSizes();

	validate();
}

pp_int32 PatternEditorControl::getRowCountWidth() const
{
	if (pattern == NULL)
		return 0;

	if (!properties.prospective)
	{
		if (properties.hexCount)
			return patternCharWidth*PatternTools::getHexNumDigits(pattern->rows-1);
		else
			return patternCharWidth*PatternTools::getDecNumDigits(pattern->rows-1);
	}
	else
	{
		if (properties.hexCount)
			return patternCharWidth*2;
		else
			return patternCharWidth*3;
	}
}

void PatternEditorControl::adjustExtents()
{
	const bool compact = usesModernPatternLayout() && patternGlyphs['0'];
	patternCharWidth = compact ? compactCharWidth : font->getCharWidth();
	visibleWidth = size.width - (getRowCountWidth() + 4) - SCROLLBARWIDTH * 2;
	visibleHeight = size.height - (font->getCharHeight() + 4) - SCROLLBARWIDTH * 3;

	const pp_int32 oldSlotSize = slotSize;
	const pp_int32 fieldGap = 1 + properties.spacing;
	const pp_int32 effectGap = compact ? 0 : 1;
	const pp_int32 glyphCounts[] = {3, 1, 1, 1, 1, 1, 1, 1};
	const pp_int32 gaps[] = {fieldGap, 0, fieldGap, 0, fieldGap, effectGap, 0, 3};
	pp_int32 x = 0;
	for (pp_int32 column = 0; column < 8; ++column)
	{
		cursorPositions[column] = x;
		cursorSizes[column] = glyphCounts[column] * patternCharWidth;
		x += cursorSizes[column] + gaps[column];
	}
	slotSize = x;

	if (slotSize != oldSlotSize && pattern)
	{
		validate();
		assureCursorVisible(false, true);
	}
}

pp_int32 PatternEditorControl::getPatternRowY() const
{
	return location.y + SCROLLBARWIDTH + 2 * font->getCharHeight() + 8;
}

pp_int32 PatternEditorControl::getRowHeight() const
{
	return font->getCharHeight();
}

pp_int32 PatternEditorControl::getVisualPatternRowY() const
{
	return getPatternRowY() + (pp_int32)llround(visualScrollOffset);
}

pp_int32 PatternEditorControl::getInnerColumn(pp_int32 x) const
{
	const pp_int32 offset = x % slotSize;
	for (pp_int32 column = 7; column > 0; --column)
		if (offset >= cursorPositions[column])
			return column;
	return 0;
}

void PatternEditorControl::adjustVerticalScrollBarPositions(mp_sint32 startIndex)
{
	// adjust scrollbar positions
	if (properties.scrollMode != ScrollModeStayInCenter)
	{
		pp_int32 visibleItems = (visibleHeight) / font->getCharHeight();
		const pp_int32 scrollableRows = pattern->rows - visibleItems;
		const pp_int32 position = scrollableRows > 0 ? static_cast<pp_int32>(startIndex * (65536.0f / scrollableRows)) : 0;
		vLeftScrollbar->setBarPosition(position);
		vRightScrollbar->setBarPosition(position);
	}
	else
	{
		const pp_int32 position = pattern->rows > 1 ? static_cast<pp_int32>(65536.0f *
			(static_cast<float>(patternEditor->getCursor().row) / (pattern->rows - 1))) : 0;
		vLeftScrollbar->setBarPosition(position);
		vRightScrollbar->setBarPosition(position);
	}
}

void PatternEditorControl::adjustHorizontalScrollBarPositions(mp_sint32 startPos)
{
	const pp_int32 scrollableChannels = patternEditor->getNumChannels() - visibleWidth / slotSize;
	const pp_int32 position = scrollableChannels > 0 ? startPos * 65536 / scrollableChannels : 0;
	hTopScrollbar->setBarPosition(position);
	hBottomScrollbar->setBarPosition(position);
}

void PatternEditorControl::adjustScrollBarSizes()
{
	float s;
	if (properties.scrollMode != ScrollModeStayInCenter)
	{
		s = (float)(visibleHeight) / (float)(pattern->rows*(font->getCharHeight()));
	}
	else
	{
		//s = (float)(visibleHeight>>1) / (float)((pattern->rows-1)*(font->getCharHeight()));

		s = 1.0f / (float)pattern->rows;
		if (s > 1.0f)
			s = 1.0f;
	}

	vLeftScrollbar->setBarSize((pp_int32)(s*65536.0f), false);
	vRightScrollbar->setBarSize((pp_int32)(s*65536.0f), false);

	s = (float)(visibleWidth) / (float)(patternEditor->getNumChannels()*slotSize);
	hTopScrollbar->setBarSize((pp_int32)(s*65536.0f), false);
	hBottomScrollbar->setBarSize((pp_int32)(s*65536.0f), false);
}

void PatternEditorControl::adjustScrollBarPositionsAndSizes()
{
	if (pattern == NULL)
		return;

	adjustScrollBarSizes();

	adjustVerticalScrollBarPositions(startIndex);
	adjustHorizontalScrollBarPositions(startPos);
}

void PatternEditorControl::setScrollbarPositions(mp_sint32 startIndex, mp_sint32 startPos)
{
	adjustHorizontalScrollBarPositions(startPos);
	adjustVerticalScrollBarPositions(startIndex);
}

void PatternEditorControl::scrollCursorUp()
{
	if (pattern == NULL)
		return;

	/*cursor.row--;
	if (cursor.row < 0)
		cursor.row = 0;*/

	eventKeyDownBinding_UP();
}

void PatternEditorControl::scrollCursorDown()
{
	if (pattern == NULL)
		return;

	/*cursor.row++;
	if (cursor.row > pattern->rows - 1)
		cursor.row = pattern->rows - 1;*/

	eventKeyDownBinding_DOWN();
}

void PatternEditorControl::assureCursorVisible(bool row/* = true*/, bool channel/* = true*/)
{
	if (pattern == NULL)
		return;

	PatternEditorTools::Position& cursor = patternEditor->getCursor();

	if (row)
	{

		if (cursor.row >= 0)
		{

			switch (properties.scrollMode)
			{
				case ScrollModeToEnd:
				{
					pp_int32 visibleItems = (visibleHeight - font->getCharHeight()) / font->getCharHeight();


					if ((startIndex <= cursor.row) &&
						((cursor.row - startIndex) * font->getCharHeight()) <= (visibleHeight - font->getCharHeight()))
					{
					}
					else if (cursor.row > startIndex &&
							 cursor.row + visibleItems < pattern->rows)
					{
						//startIndex = cursorPositionRow;
						startIndex+=(cursor.row-(startIndex+visibleItems));
					}
					else if (cursor.row < startIndex &&
							 cursor.row + visibleItems < pattern->rows)
					{
						//startIndex = cursorPositionRow;
						startIndex+=(cursor.row-startIndex);
					}
					else
					{
						startIndex = cursor.row - visibleItems;
						if (startIndex < 0)
							startIndex = 0;
					}
					break;
				}

				case ScrollModeToCenter:
				{
					pp_int32 mid = (visibleHeight/2) / font->getCharHeight();
					startIndex = cursor.row - mid;
					if (startIndex < 0)
						startIndex = 0;
					break;
				}

				case ScrollModeStayInCenter:
				{
					pp_int32 mid = (visibleHeight/2) / font->getCharHeight();
					startIndex = cursor.row - mid;
					break;
				}
			}
		}

		adjustVerticalScrollBarPositions(startIndex);
	}

	if (channel)
	{

		if (cursor.channel >= 0)
		{
			pp_int32 visibleChannels = std::max<pp_int32>(0, visibleWidth / slotSize - 1);

			pp_int32 cursorPos = (cursor.channel-startPos) * slotSize +
								 cursorPositions[cursor.inner];

			pp_int32 cursorWidth = cursorSizes[cursor.inner];

			if ((startPos <= cursor.channel) &&
				cursorPos <= visibleWidth - cursorWidth)
			{
			}
			else if (cursor.channel > startPos &&
				cursorPos < visibleWidth - cursorWidth)
			{
				startPos+=(cursor.channel-(startPos+visibleChannels));
			}
			else if (cursor.channel < startPos &&
				cursor.channel + visibleChannels < (signed)patternEditor->getNumChannels())
			{
				startPos+=(cursor.channel-startPos);
			}
			else
			{
				startPos = cursor.channel - visibleChannels;
				if (startPos < 0)
					startPos = 0;
			}

		}

		adjustHorizontalScrollBarPositions(startPos);
	}

}

mp_sint32 PatternEditorControl::getNextRecordingChannel(mp_sint32 currentChannel)
{
	if (currentChannel < 0 || currentChannel >= TrackerConfig::MAXCHANNELS)
		return -1;

	for (pp_int32 i = currentChannel+1; i < currentChannel + 1 + module->header.channum; i++)
	{
		pp_int32 c = i % module->header.channum;
		if (recChannels[c])
			return c;
	}

	return currentChannel;
}

void PatternEditorControl::advanceRow(bool assureCursor/* = true*/, bool repaint/* = true*/)
{
	if (!properties.rowAdvance)
		return;

	/*if (cursor.row + rowInsertAdd < pattern->rows - 1)
	{
		cursor.row+=rowInsertAdd;
	}
	else
		cursor.row = pattern->rows - 1;*/

	PatternEditorTools::Position& cursor = patternEditor->getCursor();

	cursor.row = (cursor.row + properties.rowInsertAdd)/* % pattern->rows*/;

	pp_int32 res = 0;
	if (cursor.row > pattern->rows-1)
	{
		res = notifyUpdate(PatternEditorControl::AdvanceCodeWrappedEnd);
	}

	if (!res && cursor.row > pattern->rows-1)
	{
		cursor.row %= pattern->rows;
	}

	if (assureCursor)
		assureCursorVisible();

	if (repaint)
		parentScreen->paintControl(this);
}

void PatternEditorControl::advance()
{
	PatternEditorTools::Position& cursor = patternEditor->getCursor();

	// Multichannel editing means:
	// If we're in the note column and a note has been entered
	// locate cursor to next recording channel
	if (properties.multiChannelEdit && cursor.inner == 0)
		cursor.channel = getNextRecordingChannel(cursor.channel);

	advanceRow(false, false);

	assureCursorVisible();
}

void PatternEditorControl::setRow(pp_int32 row, bool bAssureCursorVisible/* = true*/)
{
	if (pattern == NULL)
		return;

	PatternEditorTools::Position& cursor = patternEditor->getCursor();

	if (row >= 0 && row < pattern->rows)
		cursor.row = row;

	if (bAssureCursorVisible)
		assureCursorVisible(true, false);
}

void PatternEditorControl::setChannel(pp_int32 chn, pp_int32 posInner)
{
	if (pattern == NULL)
		return;

	PatternEditorTools::Position& cursor = patternEditor->getCursor();

	if (chn >= 0 && chn < pattern->channum)
		cursor.channel = chn;

	cursor.inner = posInner;

	assureCursorVisible(false, true);
}

void PatternEditorControl::validate()
{
	if (pattern == NULL)
		return;

	// validate scrollbar sizes
	adjustScrollBarSizes();
	/*float s = (float)(visibleHeight) / (float)(pattern->rows*(font->getCharHeight()));

	vLeftScrollbar->setBarSize((pp_int32)(s*65536.0f), false);
	vRightScrollbar->setBarSize((pp_int32)(s*65536.0f), false);

	s = (float)(visibleWidth) / (float)(numVisibleChannels*slotSize);

	hTopScrollbar->setBarSize((pp_int32)(s*65536.0f), false);
	hBottomScrollbar->setBarSize((pp_int32)(s*65536.0f), false);*/

	PatternEditorTools::Position& cursor = patternEditor->getCursor();

	// validate cursor position
	if (cursor.channel >= patternEditor->getNumChannels())
	{
		cursor.channel = patternEditor->getNumChannels()-1;
		assureCursorVisible(false, true);
	}

	if (cursor.row >= pattern->rows)
	{
		cursor.row = pattern->rows-1;
		assureCursorVisible(true, false);
	}

	pp_int32 visibleItems = (visibleHeight - font->getCharHeight()) / font->getCharHeight();

	if (properties.scrollMode != ScrollModeStayInCenter)
	{
		if (startIndex + visibleItems > pattern->rows)
		{
			startIndex-=(startIndex + visibleItems)-pattern->rows;
		}

		if (startIndex < 0)
			startIndex = 0;
	}

	pp_int32 visibleChannels = (visibleWidth) / slotSize;
	if (startPos + visibleChannels > patternEditor->getNumChannels())
	{
		startPos-=(startPos + visibleChannels)-patternEditor->getNumChannels();
	}

	if (startPos < 0)
		startPos = 0;

	// validate selection
	/*flattenSelection();

	if ((selectionStart.channel >= 0 && selectionStart.channel > numVisibleChannels-1) ||
		(selectionStart.row >= 0 && selectionStart.row > pattern->rows-1))
	{
		resetSelection();
		return;
	}

	if (selectionEnd.channel >= 0 && selectionEnd.channel > numVisibleChannels-1)
		selectionEnd.channel = numVisibleChannels-1;

	if (selectionEnd.row >= 0 && selectionEnd.row > pattern->rows-1)
		selectionEnd.row = pattern->rows-1;*/
}

bool PatternEditorControl::hasValidSelection() const
{
	return patternEditor->hasValidSelection();
}

void PatternEditorControl::markChannel(pp_int32 channel, bool invert/* = true*/)
{
	PatternEditor::Selection currentSelection = patternEditor->getSelection();

	if (currentSelection.start.channel == channel &&
		currentSelection.start.row == 0 &&
		currentSelection.end.channel == channel &&
		currentSelection.end.row == pattern->rows - 1 &&
		invert)
	{
		patternEditor->resetSelection();
	}
	else
	{
		patternEditor->selectChannel(channel);
	}
}

void PatternEditorControl::selectAll()
{
	patternEditor->selectAll();
}

void PatternEditorControl::deselectAll()
{
	patternEditor->resetSelection();
}

void PatternEditorControl::executeMenuCommand(pp_int32 commandId)
{
	switch (commandId)
	{
		case MenuCommandIDMuteChannel:
		{
			muteChannels[menuInvokeChannel] = !muteChannels[menuInvokeChannel];
			PPEvent e(eValueChanged, &muteChannels, sizeof(muteChannels));
			eventListener->handleEvent(reinterpret_cast<PPObject*>(this), &e);
			break;
		}

		case MenuCommandIDSoloChannel:
		{
			for (pp_uint32 i = 0; i < sizeof(muteChannels)/sizeof(pp_uint8); i++)
				muteChannels[i] = true;
			muteChannels[menuInvokeChannel] = false;
			PPEvent e(eValueChanged, &muteChannels, sizeof(muteChannels));
			eventListener->handleEvent(reinterpret_cast<PPObject*>(this), &e);
			break;
		}

		case MenuCommandIDUnmuteAll:
		{
			for (pp_uint32 i = 0; i < sizeof(muteChannels)/sizeof(pp_uint8); i++)
				muteChannels[i] = false;
			PPEvent e(eValueChanged, &muteChannels, sizeof(muteChannels));
			eventListener->handleEvent(reinterpret_cast<PPObject*>(this), &e);
			break;
		}

		// cut
		case MenuCommandIDCut:
			eventKeyCharBinding_Cut();
			break;

		// copy
		case MenuCommandIDCopy:
			eventKeyCharBinding_Copy();
			break;

		// paste
		case MenuCommandIDPaste:
			eventKeyCharBinding_Paste();
			break;

		// transparent paste
		case MenuCommandIDPorousPaste:
			eventKeyCharBinding_TransparentPaste();
			break;

		// stepfill paste
		case MenuCommandIDPasteStepFill:
			eventKeyCharBinding_PasteStepFill(); // Operates on block
			break;

		// mark all
		case MenuCommandIDSelectAll:
			eventKeyCharBinding_SelectAll();
			break;

		// mark channel
		case MenuCommandIDSelectChannel:
			markChannel(menuInvokeChannel);
			break;

		case MenuCommandIDUndo:
			patternEditor->undo();
			break;

		case MenuCommandIDRedo:
			patternEditor->redo();
			break;

		case MenuCommandIDSwapChannels:
			patternEditor->swapChannels(patternEditor->getCursor().channel, menuInvokeChannel);
			break;

		case MenuCommandIDChannelAdd:{
			 patternEditor->triggerButton(BUTTON_MENU_ITEM_ADDCHANNELS, parentScreen, eventListener);
			 break;
		 }

		case MenuCommandIDChannelDelete:{
			 patternEditor->triggerButton(BUTTON_MENU_ITEM_SUBCHANNELS, parentScreen, eventListener);
			 break;
		}

		case MAINMENU_LOAD:
		case MAINMENU_ZAP:
		case MAINMENU_SAVE:
		case MAINMENU_SAVEAS:
		case MAINMENU_CONFIG:
		case MAINMENU_TRANSPOSE:
		case MAINMENU_ADVEDIT:
		case MAINMENU_QUICKOPTIONS:
		case MAINMENU_OPTIMIZE:
		case MAINMENU_HELP:
		case MAINMENU_ABOUT:
		case BUTTON_ABOUT_FOLLOWSONG:
		case BUTTON_OCTAVE_PLUS:
		case BUTTON_OCTAVE_MINUS:
		case BUTTON_ADD_PLUS:
		case BUTTON_ADD_MINUS:
		case BUTTON_PATTERN_CAPTURE:
		case BUTTON_PATTERN_CAPTURE_OVERDUB:
		case BUTTON_PATTERN_SHARPFLAT:
		{
			 patternEditor->triggerButton(commandId, parentScreen, eventListener);
			 break;
		}
	}

	// Hack:
	if (parentScreen->getContextMenuControl() == editMenuControl)
	{
		menuInvokeChannel = -1;
		lastMenuInvokeChannel = -1;
	}

}

void PatternEditorControl::switchEditMode(EditModes mode)
{
	switch (mode)
	{
		case EditModeMilkyTracker:
		{
			// Assign keyboard bindings
			eventKeyDownBindings = eventKeyDownBindingsMilkyTracker;
			scanCodeBindings = scanCodeBindingsMilkyTracker;

			selectionKeyModifier = KeyModifierSHIFT;
			break;
		}

		case EditModeFastTracker:
		{
			// Assign keyboard bindings
			eventKeyDownBindings = eventKeyDownBindingsFastTracker;
			scanCodeBindings = scanCodeBindingsFastTracker;

			selectionKeyModifier = KeyModifierALT;
			break;
		}
	}

	editMode = mode;
}

void PatternEditorControl::unmuteAll()
{
	memset(muteChannels, 0, sizeof(muteChannels));

	PPEvent e(eValueChanged, &muteChannels, sizeof(muteChannels));
	eventListener->handleEvent(reinterpret_cast<PPObject*>(this), &e);
}

void PatternEditorControl::setRecordMode(bool b)
{
	cursorColor = b ? &TrackerConfig::colorPatternEditorCursorLineHighLight : &TrackerConfig::colorPatternEditorCursorLine;
}

void PatternEditorControl::editorNotification(EditorBase* sender, EditorBase::EditorNotifications notification)
{
	switch (notification)
	{
		case PatternEditor::EditorDestruction:
		{
			patternEditor = NULL;
			break;
		}

		case PatternEditor::NotificationReload:
		{
			pattern = patternEditor->getPattern();
			module = patternEditor->getModule();
			adjustScrollBarPositionsAndSizes();
			validate();
			break;
		}

		case PatternEditor::NotificationChanges:
		{
			bool lazyUpdateNotifications = patternEditor->getLazyUpdateNotifications();
			bool numRowsChanged = patternEditor->getLastOperationDidChangeRows();
			bool cursorChanged = patternEditor->getLastOperationDidChangeCursor();

			// if this is a lazy notification it means we're only
			// notifying that something has changed, instead of refreshing the screen
			// which means that the screen is probably refreshed somewhere else
			// and the notification itself comes actually from this control
			if (lazyUpdateNotifications)
			{
				notifyChanges();
				return;
			}

			notifyChanges();

			if (numRowsChanged)
				adjustScrollBarPositionsAndSizes();

			if (cursorChanged)
				assureCursorVisible();

			validate();

			parentScreen->paintControl(this, false);
			break;
		}

		case PatternEditor::NotificationFeedUndoData:
		{
			undoInfo = UndoInfo(startIndex, startPos);
			patternEditor->setUndoUserData(&undoInfo, sizeof(undoInfo));
			break;
		}

		case PatternEditor::NotificationFetchUndoData:
			if (sizeof(undoInfo) == patternEditor->getUndoUserDataLen())
			{
				memcpy(&undoInfo, patternEditor->getUndoUserData(), sizeof(undoInfo));

				assureCursorVisible();
				setScrollbarPositions(undoInfo.startIndex, undoInfo.startPos);
				validate();
				parentScreen->paintControl(this, false);
				notifyUpdate();
			}
			break;
		default:
			break;
	}
}

/*
 * updateUnderCursor()
 *
 * This is a startingpoint for easier-control of milkytracker pattern editing,
 * like updating values using ctrl-up/down (possibly indirectly via handheld dev: trigger + up/down/left/right)
 * incX / incY range = -1..0..1
 *
 */
void PatternEditorControl::updateUnderCursor( mp_sint32 incX, mp_sint32 incY ){
	PatternTools patternTools;
	pp_int32 eff = 0;
	pp_int32 op  = 0;
	PatternEditorTools::Position& cursor = patternEditor->getCursor();
	patternTools.setPosition( patternEditor->getPattern(), cursor.channel, cursor.row);

	if( cursor.inner == 1 || cursor.inner == 2 ){
		// we don't use incY but instead instrument listbox changes
		pp_int32 ins = patternEditor->getCurrentActiveInstrument();
		patternEditor->writeInstrument(PatternEditor::NibbleTypeBoth, ins, true, NULL);
	}
	// *FUTURE* possibly cycle through values of volume/effect values/types by
	// ctrl up/down in stepmode by calling following functions:
	//
	//bool writeFT2Volume(NibbleTypes nibleType, pp_uint8 value, bool withUndo = false, PatternAdvanceInterface* advanceImpl = NULL);
	//bool writeEffectNumber(pp_uint8 value, bool withUndo = false, PatternAdvanceInterface* advanceImpl = NULL);
	//bool writeEffectOperand(NibbleTypes nibleType, pp_uint8 value, bool withUndo = false, PatternAdvanceInterface* advanceImpl = NULL);
	//bool writeEffect(pp_int32 effNum, pp_uint8 eff, pp_uint8 op,
	//				 bool withUndo = false,
	//				 PatternAdvanceInterface* advanceImpl = NULL);
	//bool writeEffectNumber(pp_uint8 value, bool withUndo = false, PatternAdvanceInterface* advanceImpl = NULL);
	//bool writeEffectOperand(NibbleTypes nibleType, pp_uint8 value, bool withUndo = false, PatternAdvanceInterface* advanceImpl = NULL);

}

void PatternEditorControl::drawStatus(
		PPString s,
		PPColor c,
		PPGraphicsAbstract* g,
		PatternEditorTools::Position cursor,
		PPFont *font,
		pp_uint32 px)
{
	g->setColor(c);
#ifndef __LOWRES__
	const PPUIText style(FontRole::UiRegular, g->getCurrentFont(),
						 !parentScreen->getClassic() && parentScreen->getFlat());
	const bool modern = style.isModern();
#else
	const bool modern = false;
#endif
	switch( cursor.inner ){
		case 0: s = PPString(modern ? "Note" : "note"); break;
		case 1:
		case 2: s = PPString(modern ? "Instrument" : "instrument"); break;
		case 3: s = PPString("FX1 type"); break;
		case 4: s = PPString("FX1 param"); break;
		case 5: s = PPString("FX2 type"); break;
		case 6: s = PPString("FX2 param1"); break;
		case 7: s = PPString("FX2 param2"); break;
		default: s = PPString(""); break;
	}
	if( status.length() > 0 ){
		s.append(": ");
		s.append(status);
	}
	if( cursor.inner == 0  ) s.append(modern ? " // Use Space to record" : " // use space to record");
	if( cursor.inner == 1  || cursor.inner == 2) s.append(" // use 0123456789 A-F");
	if( cursor.inner == 3 ) s.append(" // use 01234+-lrpdmsuv");
	if( cursor.inner == 4 ) s.append(" // use 0123456789");
	if( cursor.inner == 5 ) s.append(" // use 1-9 A-F");
	if( cursor.inner == 6 || cursor.inner == 7 ) s.append(" // use 0-9 A-F");
	const pp_int32 x = px + 3 + font->getCharWidth() * 2;
	const pp_int32 y = location.y + SCROLLBARWIDTH + font->getCharHeight() + 6;
#ifndef __LOWRES__
	if (modern)
		style.draw(g, s, x, y);
	else
#endif
		g->drawString(s, x, y);
}
