/*
 *  tracker/cocoa/AppDelegate.mm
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

// -------- Cocoa/OS X --------
#import <Cocoa/Cocoa.h>
#include <mutex>
#import <dispatch/dispatch.h>

// ---------- Tracker ---------
#import "DisplayDevice_COCOA.h"
#import "MidiReceiver_CoreMIDI.h"
#import "PPMutex.h"
#import "Screen.h"
#import "Tracker.h"
#import "CLIParser.h"
#import "AppDelegate.h"
#import "ModernPopup.h"
#import "VectorFont.h"
#include "MilkyCatVersion.h"

@implementation AppDelegate

// Static CLI parser instance
static CLIParser* sharedCLIParser = nullptr;

+ (void)setSharedCLIParser:(CLIParser*)parser {
	sharedCLIParser = parser;
}

+ (CLIParser*)sharedCLIParser {
	return sharedCLIParser;
}

// ---------- Display ---------
@synthesize myWindow;
@synthesize myTrackerView;
@synthesize myProgressWindow;
@synthesize myProgressIndicator;

// ------ Tracker Globals -----
static PPScreen*			myTrackerScreen;
static Tracker*				myTracker;
static PPDisplayDevice*		myDisplayDevice;
static MidiReceiver*		myMidiReceiver;

static PPMutex*				globalMutex;

static BOOL					startupAfterFullScreen;
static BOOL					startupComplete;
static BOOL					responsiveWindow;
static BOOL					transitioningFullScreen;
static NSMutableArray*		filesToLoad;

static CVDisplayLinkRef		displayLink;
static bool					layoutCommitInProgress = false;
static pp_uint32			lastLiveLayoutCommit = 0;

void ShowMilkyCatAbout()
{
	// An in-app menu command runs inside the tracker event dispatch.
	dispatch_async(dispatch_get_main_queue(), ^{
		[NSApp sendAction:@selector(showMilkyCatAbout:) to:NSApp.delegate from:nil];
	});
}

static NSString* const MilkyCatProjectURL = @"https://github.com/ROYRAW/milkycat";

// TODO: Crash handler

- (IBAction)showMilkyCatHelp:(id)sender
{
	if (!startupComplete || !myTrackerScreen)
		return;

	const std::lock_guard<PPMutex> lock(*globalMutex);
	myTracker->eventKeyDownBinding_InvokeHelp();
}

- (IBAction)openMilkyCatProject:(id)sender
{
	[[NSWorkspace sharedWorkspace] openURL:[NSURL URLWithString:MilkyCatProjectURL]];
}

- (IBAction)showMilkyCatAbout:(id)sender
{
	static NSWindow* about;
	static bool aboutModernText;
	NSBundle* bundle = [NSBundle mainBundle];
	NSString* version = [NSString stringWithFormat:@"%s (Build %d)", MILKYCAT_VERSION_STRING, MILKYCAT_BUILD_NUMBER];
	NSString* upstreamText = [NSString stringWithFormat:@"Based on MilkyTracker %s", MILKYTRACKER_COMPAT_VERSION];
	NSURL* logoURL = [bundle URLForResource:@"icon-256" withExtension:@"png"];
	NSImage* logo = logoURL ? [[NSImage alloc] initWithContentsOfURL:logoURL] : NSApp.applicationIconImage;
	NSString* copyright = @"MilkyTracker © Peter Barth and contributors";
	NSString* license = @"GNU GPL version 3 or later";
	if (!myTrackerScreen || !myTrackerScreen->usesModernPopups())
	{
		NSAttributedString* credits = [[NSAttributedString alloc] initWithString:
			[NSString stringWithFormat:@"Classic tracking. Modern feeling.\nMilkyCat %s (Build %d)\n%@\nOriginal developer: Peter (pailes) Barth\n%@\n%@\n%@",
				MILKYCAT_VERSION_STRING, MILKYCAT_BUILD_NUMBER, upstreamText, copyright, license, MilkyCatProjectURL]];
		[NSApp orderFrontStandardAboutPanelWithOptions:@{
			NSAboutPanelOptionApplicationIcon: logo,
			NSAboutPanelOptionApplicationVersion: version,
			NSAboutPanelOptionCredits: credits
		}];
		return;
	}

	const bool modernText = PPUIText::isModernEnabled();
	if (about && aboutModernText == modernText)
	{
		[about makeKeyAndOrderFront:nil];
		return;
	}

	[about close];
	aboutModernText = modernText;
	about = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, 410, 320)
		styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable
		backing:NSBackingStoreBuffered defer:NO];
	about.title = @"About MilkyCat";
	about.releasedWhenClosed = NO;
	about.appearance = [NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];
	const auto& background = PPModernPopup::mantle;
	about.backgroundColor = [NSColor colorWithSRGBRed:background.r/255.0
		green:background.g/255.0 blue:background.b/255.0 alpha:1];
	NSStackView* stack = [NSStackView stackViewWithViews:@[]];
	stack.orientation = NSUserInterfaceLayoutOrientationVertical;
	stack.alignment = NSLayoutAttributeCenterX;
	stack.spacing = 7;
	stack.translatesAutoresizingMaskIntoConstraints = NO;
	[about.contentView addSubview:stack];
	[NSLayoutConstraint activateConstraints:@[
		[stack.centerXAnchor constraintEqualToAnchor:about.contentView.centerXAnchor],
		[stack.centerYAnchor constraintEqualToAnchor:about.contentView.centerYAnchor]
	]];

	NSImageView* icon = [NSImageView imageViewWithImage:logo];
	icon.imageScaling = NSImageScaleProportionallyUpOrDown;
	[icon.widthAnchor constraintEqualToConstant:80].active = YES;
	[icon.heightAnchor constraintEqualToConstant:80].active = YES;
	[stack addArrangedSubview:icon];

	const auto& foreground = PPModernPopup::text;
	NSColor* textColor = [NSColor colorWithSRGBRed:foreground.r/255.0
		green:foreground.g/255.0 blue:foreground.b/255.0 alpha:1];
	NSArray<NSString*>* lines = @[@"MilkyCat", @"Classic tracking. Modern feeling.",
		[NSString stringWithFormat:@"Version %@", version],
		upstreamText,
		@"Original developer: Peter (pailes) Barth", copyright, license];
	for (NSUInteger i = 0; i < lines.count; ++i)
	{
		NSTextField* label = [NSTextField labelWithString:lines[i]];
		const CGFloat size = i == 0 ? 24 : 13;
		NSFont* geist = modernText ? [NSFont fontWithName:(i == 0 ? @"Geist-SemiBold" : @"Geist-Regular") size:size] : nil;
		label.font = geist ?: [NSFont systemFontOfSize:size weight:(i == 0 ? NSFontWeightSemibold : NSFontWeightRegular)];
		label.textColor = textColor;
		[stack addArrangedSubview:label];
	}
	NSButton* project = [NSButton buttonWithTitle:@"MilkyCat Project" target:self action:@selector(openMilkyCatProject:)];
	NSButton* upstream = [NSButton buttonWithTitle:@"MilkyTracker Upstream" target:self action:@selector(openMilkyTrackerUpstream:)];
	NSFont* buttonFont = modernText ? [NSFont fontWithName:@"Geist-Medium" size:13] : nil;
	if (buttonFont)
	{
		project.font = buttonFont;
		upstream.font = buttonFont;
	}
	[stack addArrangedSubview:project];
	[stack addArrangedSubview:upstream];

	[about center];
	[about makeKeyAndOrderFront:nil];
}

- (IBAction)openMilkyTrackerUpstream:(id)sender
{
	[[NSWorkspace sharedWorkspace] openURL:[NSURL URLWithString:@"https://github.com/milkytracker/MilkyTracker"]];
}

static thread_local bool dispatchingTrackerEvent = false;
static thread_local bool presentingTrackerEvent = false;

void PresentFileNavigationBeforeModal()
{
	if (!dispatchingTrackerEvent || ![NSThread isMainThread])
		return;

	// Cocoa runs a nested modal loop before the current tracker event releases its lock.
	// Present the prepared frame synchronously on the thread that already owns it.
	presentingTrackerEvent = true;
	AppDelegate* delegate = static_cast<AppDelegate*>(NSApp.delegate);
	[delegate.myTrackerView display];
	presentingTrackerEvent = false;
}

void RaiseEventSynchronized(PPEvent* event)
{
	if (myTrackerScreen && globalMutex->tryLock())
	{
		dispatchingTrackerEvent = true;
		myTrackerScreen->raiseEvent(event);
		dispatchingTrackerEvent = false;
		globalMutex->unlock();
	}
}

BOOL WithTrackerFramebuffer(int width, int height, void (^upload)(const uint8_t*))
{
	if (!myDisplayDevice || !globalMutex)
		return NO;

	std::unique_lock<PPMutex> lock;
	if (!presentingTrackerEvent)
	{
		if (!globalMutex->tryLock())
			return NO;
		lock = std::unique_lock<PPMutex>(*globalMutex, std::adopt_lock);
	}

	if (myDisplayDevice->resizeFramebuffer(width, height) && startupComplete)
		myTrackerScreen->paint(false, true);

	upload(myDisplayDevice->getFramebuffer());
	return YES;
}

void CommitTrackerWindowSize(bool liveResize)
{
#ifndef __LOWRES__
	if (!startupComplete || !responsiveWindow || transitioningFullScreen || !myDisplayDevice || !globalMutex)
		return;

	AppDelegate* delegate = static_cast<AppDelegate*>([NSApp delegate]);
	MTTrackerView* view = delegate.myTrackerView;

	if (liveResize)
	{
		if (![view inLiveResize])
			return;
		const pp_uint32 now = PPGetTickCount();
		if (now - lastLiveLayoutCommit < 16)
			return;
		lastLiveLayoutCommit = now;
	}
	else
		lastLiveLayoutCommit = 0;

	if (layoutCommitInProgress)
		return;

	const NSSize points = view.bounds.size;
	const NSSize minimum = delegate.myWindow.contentMinSize;
	const pp_int32 windowWidth = floor(MAX(minimum.width, points.width));
	const pp_int32 windowHeight = floor(MAX(minimum.height, points.height));
	const PPSize size = myDisplayDevice->getLogicalSizeForWindowPoints(windowWidth, windowHeight);
	const bool sameSize = myDisplayDevice->getSize() == size;
	if (sameSize && (liveResize || !myTracker->hasLiveDesktopResize()))
		return;


	layoutCommitInProgress = true;
	if (!globalMutex->tryLock())
	{
		layoutCommitInProgress = false;
		[view setNeedsDisplay:YES];
		return;
	}

	const std::lock_guard<PPMutex> lock(*globalMutex, std::adopt_lock);
	// Keep the previously committed layout while a larger modal dialog is open.
	const auto* modal = myTrackerScreen->getModalControl();
	if (modal && modal->isVisible() &&
		(modal->getSize().width > size.width || modal->getSize().height > size.height))
	{
		layoutCommitInProgress = false;
		return;
	}

	if (!liveResize)
		[view finishMouseInteraction:myTrackerScreen];
	myTracker->resizeDesktopLayout(size, liveResize);
	myTrackerScreen->paint(false, true);
	layoutCommitInProgress = false;
#endif
}

static CVReturn DisplayLinkCallback(CVDisplayLinkRef displayLink, const CVTimeStamp* now,
									const CVTimeStamp* outputTime, CVOptionFlags flagsIn,
									CVOptionFlags* flagsOut, void* displayLinkContext)
{
	// Raise the event on the main thread
	dispatch_async(dispatch_get_main_queue(), ^
	{
		if (!myTrackerScreen)
			return;

		AppDelegate* appDelegate = static_cast<AppDelegate*>([NSApp delegate]);
		if (appDelegate && [appDelegate.myTrackerView inLiveResize])
		{
			CommitTrackerWindowSize(true);
			[appDelegate.myTrackerView setNeedsDisplay:YES];
		}

		PPEvent e = PPEvent(eTimer);
		RaiseEventSynchronized(&e);
	});

	return kCVReturnSuccess;
}

- (void)initTracker
{
	// Let the native title bar show the window's Mantle background.
	// Keep the tracker view below the title bar and retain its original bounds.
	[myWindow setAppearance:[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua]];
	[myWindow setBackgroundColor:[NSColor colorWithSRGBRed:24.0/255.0 green:24.0/255.0 blue:37.0/255.0 alpha:1.0]];
	[myWindow setTitlebarAppearsTransparent:YES];
	[myWindow setTitle:@"Loading MilkyCat..."];
	[myWindow display];
	
	// Instantiate the tracker
	myTracker = new Tracker();
	
	// Retrieve and apply display settings
	PPSize windowSize = myTracker->getWindowSizeFromDatabase();
	pp_int32 scaleFactor = myTracker->getScreenScaleFactorFromDatabase();
	pp_int32 uiScalePercent = 100;
	bool fullScreen = myTracker->getFullScreenFlagFromDatabase();
#ifndef __LOWRES__
	responsiveWindow = myTracker->getResponsiveWindowLayoutFromDatabase();
	myTrackerView.responsiveLayout = responsiveWindow;
	if (responsiveWindow)
		uiScalePercent = myTracker->getUIScalePercentFromDatabase();
#endif
	
	// Bring up display device
	myDisplayDevice = new PPDisplayDevice(myWindow,
										  myTrackerView,
										  windowSize.width,
										  windowSize.height,
										  scaleFactor, responsiveWindow, uiScalePercent);
#ifndef __LOWRES__
	if (responsiveWindow)
		myTracker->enableResponsiveWindowLayout(static_cast<pp_int32>(myTrackerView.bounds.size.width));
#endif
	
	// Enable fullscreen mode if necessary
	myDisplayDevice->goFullScreen(fullScreen);
	
	// Should we wait for fullscreen transition before completing startup?
	startupAfterFullScreen = fullScreen;
	
	// Attach display to tracker
	myTrackerScreen = new PPScreen(myDisplayDevice, myTracker);
	myTracker->setScreen(myTrackerScreen);

	// Init MIDI
	myMidiReceiver = new MidiReceiver(*myTracker, *globalMutex);
	myMidiReceiver->init();
}

- (void)trackerStartUp
{
	// Force immediate screen updates during splash screen because Cocoa loop is blocked
	myDisplayDevice->setImmediateUpdates(true);
	
	const NSSize backing = [myTrackerView renderViewport].size;
	if (backing.width > 0 && backing.height > 0)
		WithTrackerFramebuffer(backing.width, backing.height, ^(const uint8_t*) {});

	// Perform startup
	myTracker->startUp();
	
	// Allow Cocoa to handle refresh again (keeps event processing smooth and responsive)
	myDisplayDevice->setImmediateUpdates(false);
	
	// CVDisplayLink gives us a callback synchronised with vertical blanking
	CVDisplayLinkCreateWithActiveCGDisplays(&displayLink);
	CVDisplayLinkSetOutputCallback(displayLink, &DisplayLinkCallback, NULL);
	CVDisplayLinkStart(displayLink);

	// Signal startup complete
	startupComplete = YES;
	
	// First try to load file from CLI if specified
	if (CLIParser* parser = [AppDelegate sharedCLIParser]) {
		if (const char* inputFile = parser->getPositionalArg(0)) {			
			NSString* filename = [NSString stringWithUTF8String:inputFile];
			[self application:NSApp openFile:filename];
		}
	}
	
	// Then handle any files that were queued during startup
	for (NSString* filename in filesToLoad) {
		[self application:NSApp openFile:filename];
	}
	[filesToLoad removeAllObjects];
	filesToLoad = nil;

}

- (void)timerCallback:(NSTimer*)theTimer
{
	if (!myTrackerScreen)
		return;
	
	PPEvent e = PPEvent(eTimer);
	RaiseEventSynchronized(&e);
}

- (void)applicationDidFinishLaunching:(NSNotification *)aNotification
{
	// Initialisation
	globalMutex = new PPMutex();
	[self initTracker];
	
	if (!startupAfterFullScreen)
		[self trackerStartUp];
}

#pragma mark Progress window
- (void)showProgress:(BOOL)yes
{
	if (yes)
	{
		[myProgressWindow makeKeyAndOrderFront:nil];
		[myProgressIndicator startAnimation:nil];
	}
	else
	{
		[myProgressIndicator stopAnimation:nil];
		[myProgressWindow orderOut:nil];
	}
}

#pragma mark Application events
- (NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication *)sender
{
	return myTracker->shutDown() ? NSTerminateNow : NSTerminateCancel;
}

- (void)applicationWillTerminate:(NSNotification *)aNotification
{
	myMidiReceiver->close();
	delete myMidiReceiver;

	CVDisplayLinkStop(displayLink);
	CVDisplayLinkRelease(displayLink);

	delete myTracker;
	delete myTrackerScreen;
	delete myDisplayDevice;
	myDisplayDevice = nullptr;
	delete globalMutex;
	globalMutex = nullptr;
}

#pragma mark File open events
- (BOOL)application:(NSApplication *)theApplication openFile:(NSString *)filename
{
	// Startup not complete; hold onto the file path and load it later
	if (!startupComplete)
	{
		if (!filesToLoad)
			filesToLoad = [[NSMutableArray alloc] initWithObjects:filename, nil];
		else
			[filesToLoad addObject:filename];
	}
	else
	{
		// Temp buffer for file path
		char filePath[PATH_MAX + 1];
		
		// Convert to C string
		[filename getCString:filePath maxLength:PATH_MAX encoding:NSUTF8StringEncoding];
		
		// Create system string from C string
		PPSystemString sysString(filePath);
		PPSystemString* sysStrPtr = &sysString;
		
		// Raise file drop event
		PPEvent event(eFileDragDropped, &sysStrPtr, sizeof(PPSystemString*));
		RaiseEventSynchronized(&event);
	}
	
	return YES;
}

- (void)application:(NSApplication *)theApplication openFiles:(NSArray *)filenames
{
	// Call the single openFile delegate method when multiple files are opened
	for (NSString* filename in filenames)
		[[NSApp delegate] application:NSApp openFile:filename];
}

#pragma mark Window events
- (void)windowDidResize:(NSNotification*)notification
{
	if (responsiveWindow && notification.object == myWindow)
	{
		CommitTrackerWindowSize([myTrackerView inLiveResize]);
		[myTrackerView setNeedsDisplay:YES];
	}
}

- (void)windowDidEndLiveResize:(NSNotification*)notification
{
	[self windowDidResize:notification];
}

- (BOOL)windowShouldClose:(id)sender
{
	[NSApp terminate:self];
	return NO;
}

- (void)windowDidResignKey:(NSNotification *)notification
{
	// Clear modifier keys if window loses focus
	clearKeyModifier(KeyModifierCTRL);
	clearKeyModifier(KeyModifierALT);
	clearKeyModifier(KeyModifierSHIFT);
}

- (void)windowWillEnterFullScreen:(NSNotification *)notification
{
	transitioningFullScreen = YES;
	PPEvent event(eFullScreen);
	RaiseEventSynchronized(&event);
}

- (void)windowWillExitFullScreen:(NSNotification *)notification
{
	transitioningFullScreen = YES;
	PPEvent event(eFullScreen);
	RaiseEventSynchronized(&event);
}

- (void)windowDidEnterFullScreen:(NSNotification *)notification
{
	if (startupAfterFullScreen)
	{
		[self trackerStartUp];
		startupAfterFullScreen = NO;
	}
	transitioningFullScreen = NO;
	[self windowDidResize:notification];
}

- (void)windowDidExitFullScreen:(NSNotification*)notification
{
	transitioningFullScreen = NO;
	[self windowDidResize:notification];
}
@end
