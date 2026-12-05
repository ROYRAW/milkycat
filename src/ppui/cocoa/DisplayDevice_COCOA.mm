/*
 *  ppui/cocoa/DisplayDevice_COCOA.mm
 *
 *  Copyright 2014 Dale Whinham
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

#include "DisplayDevice_COCOA.h"
#include <algorithm>
#include <cmath>

namespace
{
pp_int32 selectUIScale(pp_int32 requested, const NSSize& available)
{
	const pp_int32 steps[] = {200, 175, 150, 125, 100};
	for (pp_int32 step : steps)
	{
		if (step > requested)
			continue;
		if (std::ceil(640.0 * step / 100.0) <= available.width &&
			std::ceil(480.0 * step / 100.0) <= available.height)
			return step;
	}
	return 100;
}
}

PPDisplayDevice::PPDisplayDevice(NSWindow* window, MTTrackerView* trackerView,
								 pp_int32 width, pp_int32 height, pp_int32 scaleFactor,
								 bool responsive, pp_int32 requestedUIScalePercent) :
	PPDisplayDeviceBase(responsive ? 640 : width, responsive ? 480 : height, scaleFactor),
	theWindow(window),
	theTrackerView(trackerView),
	framebufferSize(0, 0),
	immediateUpdates(NO),
	responsive(responsive),
	uiScalePercent(100)
{
	trackerView.logicalSize = NSMakeSize(size.width, size.height);
	// The requested zoom is in window points. Backing density is supplied by AppKit.
	const NSSize logical = trackerView.logicalSize;
	const NSRect visible = (window.screen ?: NSScreen.mainScreen).visibleFrame;
	const NSSize available = [window contentRectForFrameRect:visible].size;
	const CGFloat fittingZoom = MIN(available.width / width, available.height / height);
	const CGFloat zoom = MAX(1.0, MIN(static_cast<CGFloat>(scaleFactor), fittingZoom));
	if (responsive)
	{
		uiScalePercent = selectUIScale(requestedUIScalePercent, available);
		const CGFloat uiScale = uiScalePercent / 100.0;
		// Keep a 640x480 logical canvas independent of the physical display.
		const NSSize minimum = NSMakeSize(std::ceil(640.0 * uiScale), std::ceil(480.0 * uiScale));
		[window setContentMinSize:minimum];
		// Magnify still determines the preferred window points; UI scale only
		// changes how many logical units those points contain.
		[window setContentSize:NSMakeSize(MAX(minimum.width, MIN(floor(width * zoom), floor(available.width))),
		                                  MAX(minimum.height, MIN(floor(height * zoom), floor(available.height))))];
		printf("DISPLAY: UI scale requested %d%%, effective %d%%\n",
			   requestedUIScalePercent, uiScalePercent);
	}
	else
	{
		[window setContentSize:NSMakeSize(floor(width * zoom), floor(height * zoom))];
		[window setContentMinSize:logical];
		[window setContentAspectRatio:logical];
	}

	const NSSize pixels = [trackerView renderViewport].size;
	resizeFramebuffer(MAX(1, pixels.width), MAX(1, pixels.height));
	[window setAcceptsMouseMovedEvents:YES];
	[window makeFirstResponder:trackerView];
	[window makeKeyAndOrderFront:nil];
}

PPDisplayDevice::~PPDisplayDevice()
{
	delete currentGraphics;
}

bool PPDisplayDevice::resizeFramebuffer(pp_int32 width, pp_int32 height)
{
	if (width == framebufferSize.width && height == framebufferSize.height)
		return false;

	const pp_int32 pitch = width * 3;
	pixelBuffer.assign(static_cast<std::size_t>(pitch) * height, 0);
	delete currentGraphics;
	if (width == size.width && height == size.height)
		currentGraphics = new PPGraphics_BGR24(size.width, size.height, pitch, pixelBuffer.data());
	else
		currentGraphics = new PPGraphics_ScaledBGR24(size.width, size.height, width, height,
												  pitch, pixelBuffer.data());
	framebufferSize = PPSize(width, height);
	return true;
}

PPGraphicsAbstract* PPDisplayDevice::open()
{
	if (!isEnabled())
		return NULL;
	
	currentGraphics->lock = false;
	
	return currentGraphics;
}

void PPDisplayDevice::close()
{
	currentGraphics->lock = true;
}

void PPDisplayDevice::update()
{
	MTTrackerView* view = theTrackerView;
	if (![NSThread isMainThread])
	{
		dispatch_async(dispatch_get_main_queue(), ^{ [view setNeedsDisplay:YES]; });
	}
	else if (immediateUpdates)
		[view display];
	else
		[view setNeedsDisplay:YES];
}

void PPDisplayDevice::update(const PPRect&)
{
	// The swap chain presents a full frame. AppKit coalesces the invalidations.
	update();
}


void PPDisplayDevice::setTitle(const PPSystemString& title)
{
	NSString* nsTitle = [NSString stringWithCString:title encoding: NSUTF8StringEncoding];
	dispatch_async(dispatch_get_main_queue(), ^{
		theWindow.title = nsTitle;
	});
}


PPSize PPDisplayDevice::getUsableScreenSize() const
{
	const NSRect visible = (theWindow.screen ?: NSScreen.mainScreen).visibleFrame;
	const NSSize available = [theWindow contentRectForFrameRect:visible].size;
	return PPSize(static_cast<pp_int32>(floor(available.width)),
				  static_cast<pp_int32>(floor(available.height)));
}

pp_int32 PPDisplayDevice::getEffectiveUIScalePercent(pp_int32 requested) const
{
	const NSRect visible = (theWindow.screen ?: NSScreen.mainScreen).visibleFrame;
	const NSSize available = [theWindow contentRectForFrameRect:visible].size;
	return selectUIScale(requested, available);
}

PPSize PPDisplayDevice::getLogicalSizeForWindowPoints(pp_int32 windowWidth, pp_int32 windowHeight) const
{
	const pp_int32 scale = uiScalePercent > 0 ? uiScalePercent : 100;
	const auto toLogical = [scale](pp_int32 points)
	{
		const pp_int64 scaled = static_cast<pp_int64>(points) * 100;
		return std::max<pp_int32>(1, static_cast<pp_int32>((scaled + scale / 2) / scale));
	};
	return PPSize(toLogical(windowWidth), toLogical(windowHeight));
}

void PPDisplayDevice::setSize(const PPSize& size)
{
	if (!responsive || this->size == size)
		return;

	this->size = size;
	theTrackerView.logicalSize = NSMakeSize(size.width, size.height);
	// The graphics object uses both sizes, even when the backing dimensions stay the same.
	framebufferSize = PPSize(0, 0);
	const NSSize pixels = [theTrackerView renderViewport].size;
	resizeFramebuffer(MAX(1, pixels.width), MAX(1, pixels.height));
}

bool PPDisplayDevice::goFullScreen(bool b)
{
	if (b != bFullScreen)
	{
		[theWindow toggleFullScreen:nil];
		bFullScreen = b;
		return true;
	}
	return false;
}

PPSize PPDisplayDevice::getDisplayResolution() const
{
	CGSize screenSize = (theWindow.screen ?: NSScreen.mainScreen).frame.size;
	
	return PPSize(screenSize.width, screenSize.height);
}

void PPDisplayDevice::shutDown()
{
	[NSApp terminate:[NSApplication sharedApplication]];
}

void PPDisplayDevice::signalWaitState(bool b, const PPColor& color)
{
	AppDelegate* delegate = (AppDelegate *) [NSApp delegate];
	[delegate showProgress:b];
}

void PPDisplayDevice::setMouseCursor(MouseCursorTypes type)
{
	currentCursorType = type;
	
	switch (type)
	{
		case MouseCursorTypeStandard:
			[[NSCursor arrowCursor] set];
			break;
			
		case MouseCursorTypeResizeLeft:
			[[NSCursor resizeLeftCursor] set];
			break;
			
		case MouseCursorTypeResizeRight:
			[[NSCursor resizeRightCursor] set];
			break;
			
		case MouseCursorTypeHand:
			[[NSCursor pointingHandCursor] set];
			break;
		
		case MouseCursorTypeWait:
		default:
			break;
	}
}
