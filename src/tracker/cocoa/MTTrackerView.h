/*
 *  tracker/cocoa/MTTrackerView.h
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

// ------- Cocoa/OpenGL -------
#import <Cocoa/Cocoa.h>
#import <OpenGL/gl3.h>

// ---------- Tracker ---------
#import "Event.h"
#import "MTKeyTranslator.h"

class PPScreen;

@interface MTTrackerView : NSOpenGLView

// Logical PPUI units and physical content viewport are deliberately separate.
@property NSSize logicalSize;
@property BOOL responsiveLayout;
- (NSRect)renderViewport;
- (void)finishMouseInteraction:(PPScreen*)screen;

// Defined in AppDelegate.mm.
void RaiseEventSynchronized(PPEvent* event);
void CommitTrackerWindowSize(bool liveResize);
BOOL WithTrackerFramebuffer(int width, int height, void (^upload)(const uint8_t*));

@end
