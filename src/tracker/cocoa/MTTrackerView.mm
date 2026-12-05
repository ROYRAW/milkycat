/*
 *  tracker/cocoa/MTTrackerView.mm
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

#import "MTTrackerView.h"
#include "Graphics.h"
#include "Screen.h"
#include "TrackerConfig.h"

// Nice macro for in-lining shader source
#define GLSL(src) "#version 150 core\n" #src

// Width of border drawn when dragging and dropping
#define FOCUS_RING_WIDTH 4

@implementation MTTrackerView
{
	GLuint uiTextureName;
	GLsizei textureWidth, textureHeight;
}

static GLuint uiVertexArrayName;
static GLuint uiVertexBufferName;
static GLuint focusRingVertexArrayName;
static GLuint focusRingVertexBufferName;
static GLuint shaderProgramName;

static GLint texCoordAttrib = -1;
static GLint posAttrib = -1;
static GLint colorUniform = -1;

static const GLfloat uiVertices[] =
{
//   ___Pos.___     _Texture_
//  /          \   /         \
//    X      Y      U      V
	-1.0f, -1.0f,  0.0f,  1.0f, // bottom left
	-1.0f,  1.0f,  0.0f,  0.0f, // top left
	 1.0f, -1.0f,  1.0f,  1.0f, // bottom right
	 1.0f,  1.0f,  1.0f,  0.0f  // top right
};

static GLfloat focusRingVertices[] =
{
//    X      Y
	-1.0f, -1.0f,
	-0.9f, -0.9f,
	-1.0f,  1.0f,
	-0.9f,  0.9f,
	 1.0f,  1.0f,
	 0.9f,  0.9f,
	 1.0f, -1.0f,
	 0.9f, -0.9f,
	-1.0f, -1.0f,
	-0.9f, -0.9f
};

// --- Mouse/Key Variables ----
static const double MOUSE_REPEAT_DELAY			= 0.5;
static const double LEFT_MOUSE_REPEAT_INTERVAL	= 0.06;
static const double RIGHT_MOUSE_REPEAT_INTERVAL = 0.02;
static NSTimer* lMouseTimer;
static NSTimer* rMouseTimer;
static PPPoint curPoint;
static BOOL drawFocusRing;

// ----------------------------------------------
//  Use inverted view coordinates for mouse etc.
// ----------------------------------------------
- (BOOL)isFlipped
{
	return YES;
}

// ---------------------------------------------
//  Sets up OpenGL context upon UI construction
// ---------------------------------------------
- (void)awakeFromNib
{
	NSLog(@"Creating OpenGL context...");
	
	NSOpenGLPixelFormatAttribute attrs[] =
	{
		NSOpenGLPFADoubleBuffer,
		// Prevents GPU switching on dual-GPU machines
		NSOpenGLPFAAllowOfflineRenderers,
		NSOpenGLPFADepthSize, 24,
		// Switch to OpenGL 3.2
		NSOpenGLPFAOpenGLProfile, NSOpenGLProfileVersion3_2Core,
		0
	};
	
	NSOpenGLPixelFormat *pf = [[NSOpenGLPixelFormat alloc] initWithAttributes:attrs];
	
	if (!pf)
		NSLog(@"Failed to create OpenGL pixel format!");
	
	NSOpenGLContext* context = [[NSOpenGLContext alloc] initWithFormat:pf shareContext:nil];
	
	// Crash on legacy OpenGL function calls; assists with debugging
	CGLEnable((CGLContextObj) [context CGLContextObj], kCGLCECrashOnRemovedFunctions);

	// Apply pixel format and context
	[self setPixelFormat:pf];
	[self setOpenGLContext:context];
	
	// Enable Retina awareness
	[self setWantsBestResolutionOpenGLSurface:YES];
	
	// Register as a drag and drop receiver
	[self registerForDraggedTypes:[NSArray arrayWithObjects: NSFilenamesPboardType, nil]];
	
	// Register to receive frame resize notifications
	[self setPostsFrameChangedNotifications:YES];
	[[NSNotificationCenter defaultCenter] addObserver:self
											 selector:@selector(frameDidChangeNotification:)
												 name:NSViewFrameDidChangeNotification
											   object:self];
}

// --------------------------------------------------
//  Updates focus ring vertices if view size changes
// --------------------------------------------------
- (void)frameDidChangeNotification:(NSNotification *)notification
{
	[self setNeedsDisplay:YES];
}

- (void)viewDidChangeBackingProperties
{
	[super viewDidChangeBackingProperties];
	[self setNeedsDisplay:YES];
}

// ----------------------------------------------
//  Initialises OpenGL VAO, VBO, EBO and shaders
// ----------------------------------------------
- (void)prepareOpenGL
{
	NSLog(@"Initialising OpenGL...");
	
	// Compile shaders
	shaderProgramName = [self compileShaders];
	glUseProgram(shaderProgramName);
	
	// Setup attributes
	texCoordAttrib = glGetAttribLocation(shaderProgramName, "texCoord");
	posAttrib = glGetAttribLocation(shaderProgramName, "position");
	colorUniform = glGetUniformLocation(shaderProgramName, "color");
	
	// Generate and bind UI VAO
	glGenVertexArrays(1, &uiVertexArrayName);
	glBindVertexArray(uiVertexArrayName);
	
	// Generate and bind VBO
	glGenBuffers(1, &uiVertexBufferName);
	glBindBuffer(GL_ARRAY_BUFFER, uiVertexBufferName);
	glBufferData(GL_ARRAY_BUFFER, sizeof uiVertices, uiVertices, GL_STATIC_DRAW);
	
	// Setup pointers to position and texture vertices
	glVertexAttribPointer(posAttrib, 2, GL_FLOAT, GL_FALSE, 4 * sizeof (GLfloat), 0);
	glVertexAttribPointer(texCoordAttrib, 2, GL_FLOAT, GL_FALSE, 4 * sizeof (GLfloat), (GLvoid*)(2 * sizeof (GLfloat)));
	glEnableVertexAttribArray(texCoordAttrib);
	glEnableVertexAttribArray(posAttrib);
	
	// Generate and bind focus ring VAO
	glGenVertexArrays(1, &focusRingVertexArrayName);
	glBindVertexArray(focusRingVertexArrayName);
	
	// Generate focus ring VBO
	glGenBuffers(1, &focusRingVertexBufferName);

	// Allocate the VBO; its contents are refreshed when the overlay is drawn.
	glBindBuffer(GL_ARRAY_BUFFER, focusRingVertexBufferName);
	glBufferData(GL_ARRAY_BUFFER, sizeof focusRingVertices, focusRingVertices, GL_DYNAMIC_DRAW);
	
	// Setup pointer to position vertices
	glVertexAttribPointer(posAttrib, 2, GL_FLOAT, GL_FALSE, 2 * sizeof (GLfloat), 0);
	glEnableVertexAttribArray(posAttrib);

	glActiveTexture(GL_TEXTURE0);
	glGenTextures(1, &uiTextureName);
	glBindTexture(GL_TEXTURE_2D, uiTextureName);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

	[super prepareOpenGL];
}

// -------------------------------------------------------
//  Recalculates focus ring vertices based on view bounds
// -------------------------------------------------------
- (void)updateFocusRingVertices:(NSSize)viewport
{
	const CGFloat backingScale = self.window.backingScaleFactor;
	GLfloat innerX = 1.0f - FOCUS_RING_WIDTH * backingScale / viewport.width;
	GLfloat innerY = 1.0f - FOCUS_RING_WIDTH * backingScale / viewport.height;
	
	focusRingVertices[2] = focusRingVertices[6] = focusRingVertices[18] = -innerX;
	focusRingVertices[3] = focusRingVertices[15] = focusRingVertices[19] = -innerY;
	focusRingVertices[10] = focusRingVertices[14] = innerX;
	focusRingVertices[7] = focusRingVertices[11] = innerY;
	
	// Select VAO/VBO and update vertices
	glBindVertexArray(focusRingVertexArrayName);
	glBindBuffer(GL_ARRAY_BUFFER, focusRingVertexBufferName);
	glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof focusRingVertices, focusRingVertices);
}

// ------------------------------------------------------
//  Compiles shaders and returns shader program identity
// ------------------------------------------------------
- (GLuint)compileShaders
{
	NSLog(@"Compiling shaders...");
	
	// Vertex shader program
	static const GLchar* vertexShaderSrc = GLSL
	(
		 in vec2 position;
		 in vec2 texCoord;
		 
		 out vec2 texCoord_out;
		 
		 void main()
		 {
			 gl_Position = vec4(position, 0.0f, 1.0f);
			 texCoord_out = texCoord;
		 }
	);
	
	// Fragment shader program
	static const GLchar* fragShaderSrc = GLSL
	(
		 in vec2 texCoord_out;
		 
		 out vec4 fragColor;
		 
		 uniform vec4 color;
		 uniform sampler2D s;
		 
		 void main()
		 {
			 fragColor = mix(texture(s, texCoord_out), color, color.w);
		 }
	);
	
	GLuint vertexShaderName;
	GLuint fragmentShaderName;
	GLuint program;
	
	// Compile vertex shader
	vertexShaderName = glCreateShader(GL_VERTEX_SHADER);
	glShaderSource(vertexShaderName, 1, &vertexShaderSrc, NULL);
	glCompileShader(vertexShaderName);
	
	// Compile fragment shader
	fragmentShaderName = glCreateShader(GL_FRAGMENT_SHADER);
	glShaderSource(fragmentShaderName, 1, &fragShaderSrc, NULL);
	glCompileShader(fragmentShaderName);
	
	// Attach shaders to program and link
	program = glCreateProgram();
	glAttachShader(program, vertexShaderName);
	glAttachShader(program, fragmentShaderName);
	glLinkProgram(program);
	
	// We have a valid program; shaders no longer needed
	glDeleteShader(vertexShaderName);
	glDeleteShader(fragmentShaderName);
	return program;
}

- (NSRect)renderViewport
{
	const NSSize backing = [self convertRectToBacking:self.bounds].size;
	const int width = lround(backing.width);
	const int height = lround(backing.height);
	if (width <= 0 || height <= 0 || self.logicalSize.width <= 0 || self.logicalSize.height <= 0)
		return NSZeroRect;

	// Use a pixel-aligned viewport with the logical aspect ratio, including in fullscreen.
	const CGFloat aspect = self.logicalSize.width / self.logicalSize.height;
	const int renderWidth = MIN(width, static_cast<int>(lround(height * aspect)));
	const int renderHeight = MIN(height, static_cast<int>(lround(width / aspect)));
	return NSMakeRect((width - renderWidth) / 2, (height - renderHeight) / 2, renderWidth, renderHeight);
}

- (void)drawRect:(NSRect)dirtyRect
{
	CommitTrackerWindowSize([self inLiveResize]);
	[[self openGLContext] makeCurrentContext];
	const NSRect viewport = [self renderViewport];
	const GLsizei width = viewport.size.width;
	const GLsizei height = viewport.size.height;
	const int backingHeight = lround([self convertRectToBacking:self.bounds].size.height);
	glViewport(viewport.origin.x, backingHeight - NSMaxY(viewport), width, height);
	if (self.responsiveLayout)
	{
		// Letterbox margins outside the viewport follow the current theme colour.
		const PPColor& theme = TrackerConfig::colorThemeMain;
		glClearColor(theme.r / 255.0f, theme.g / 255.0f, theme.b / 255.0f, 1.0f);
	}
	else
		glClearColor(0, 0, 0, 1);
	glClear(GL_COLOR_BUFFER_BIT);

	if (uiTextureName && width > 0 && height > 0)
	{
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, uiTextureName);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
		glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
		BOOL uploaded = WithTrackerFramebuffer(width, height, ^(const uint8_t* pixels) {
			if (textureWidth != width || textureHeight != height)
			{
				glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_BGR, GL_UNSIGNED_BYTE, pixels);
				textureWidth = width;
				textureHeight = height;
			}
			else
				glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height, GL_BGR, GL_UNSIGNED_BYTE, pixels);
		});
		if (!uploaded && textureWidth > 0)
			dispatch_async(dispatch_get_main_queue(), ^{ [self setNeedsDisplay:YES]; });

		if (textureWidth == width && textureHeight == height)
		{
			glUseProgram(shaderProgramName);
			glBindVertexArray(uiVertexArrayName);
			glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

			if (drawFocusRing)
			{
				[self updateFocusRingVertices:viewport.size];
				NSColor* color = [[NSColor selectedControlColor] colorUsingColorSpaceName:NSCalibratedRGBColorSpace];
				glUniform4f(colorUniform, color.redComponent, color.greenComponent, color.blueComponent, 1.0f);
				glDrawArrays(GL_TRIANGLE_STRIP, 0, 10);
				glUniform4f(colorUniform, 0, 0, 0, 0);
			}
		}
	}

	[[self openGLContext] flushBuffer];
}

- (PPPoint)translateMouseCoordinates:(NSEvent*)theEvent
{
	const NSRect viewport = [self renderViewport];
	if (NSIsEmptyRect(viewport))
		return PPPoint(0, 0);

	const NSPoint point = [self convertPoint:theEvent.locationInWindow fromView:nil];
	const NSRect bounds = self.bounds;
	const NSSize backing = [self convertRectToBacking:bounds].size;
	// Keep the flipped view's top-left origin. AppKit's backing points use the opposite Y axis.
	const int x = floor((point.x - NSMinX(bounds)) * backing.width / bounds.size.width - viewport.origin.x);
	const int y = floor((point.y - NSMinY(bounds)) * backing.height / bounds.size.height - viewport.origin.y);
	return PPPoint(PPGraphics_ScaledBGR24::logicalCoordinate(x, self.logicalSize.width, viewport.size.width),
				   PPGraphics_ScaledBGR24::logicalCoordinate(y, self.logicalSize.height, viewport.size.height));
}

- (void)finishMouseInteraction:(PPScreen*)screen
{
	if (lMouseTimer)
	{
		[lMouseTimer invalidate];
		lMouseTimer = nil;
		PPEvent release(eLMouseUp, &curPoint, sizeof curPoint);
		screen->raiseEvent(&release);
	}
	if (rMouseTimer)
	{
		[rMouseTimer invalidate];
		rMouseTimer = nil;
		PPEvent release(eRMouseUp, &curPoint, sizeof curPoint);
		screen->raiseEvent(&release);
	}
}

#pragma mark Mouse events
- (void)mouseDown:(NSEvent *)theEvent
{
	lMouseTimer = [NSTimer scheduledTimerWithTimeInterval:MOUSE_REPEAT_DELAY target:self selector:@selector(mouseHeld:) userInfo:nil repeats:NO];
	curPoint = [self translateMouseCoordinates:theEvent];
	
#if DEBUG
	NSLog(@"Left mouse pressed at (%d, %d)", curPoint.x, curPoint.y);
#endif

	PPEvent myEvent(eLMouseDown, &curPoint, sizeof (PPPoint));
	RaiseEventSynchronized(&myEvent);
}

- (void)mouseUp:(NSEvent *)theEvent
{
	// Cancel repeat timer
	[lMouseTimer invalidate];
	lMouseTimer = nil;
	curPoint = [self translateMouseCoordinates:theEvent];
	
	// Use OS double click tracking (respects user's double click speed setting)
	if (theEvent.clickCount == 2)
	{
#if DEBUG
		NSLog(@"Left mouse double clicked at (%d, %d)", curPoint.x, curPoint.y);
#endif
		PPEvent myEvent(eLMouseDoubleClick, &curPoint, sizeof (PPPoint));
		RaiseEventSynchronized(&myEvent);
	}
	
#if DEBUG
	NSLog(@"Left mouse released at (%d, %d)", curPoint.x, curPoint.y);
#endif
	
	PPEvent myEvent(eLMouseUp, &curPoint, sizeof (PPPoint));
	RaiseEventSynchronized(&myEvent);
}

- (void)mouseHeld:(NSTimer *)timer
{
	lMouseTimer = [NSTimer scheduledTimerWithTimeInterval:LEFT_MOUSE_REPEAT_INTERVAL target:self selector:@selector(mouseHeld:) userInfo:nil repeats:NO];
	PPEvent myEvent(eLMouseRepeat, &curPoint, sizeof (PPPoint));
	RaiseEventSynchronized(&myEvent);
}

- (void)rightMouseDown:(NSEvent *)theEvent
{
	rMouseTimer = [NSTimer scheduledTimerWithTimeInterval:MOUSE_REPEAT_DELAY target:self selector:@selector(rightMouseHeld:) userInfo:nil repeats:NO];
	curPoint = [self translateMouseCoordinates:theEvent];
	
	// Use OS double click tracking (respects user's double click speed setting)
	if (theEvent.clickCount == 2)
	{
#if DEBUG
		NSLog(@"Right mouse double clicked at (%d, %d)", curPoint.x, curPoint.y);
#endif
		PPEvent myEvent(eRMouseDoubleClick, &curPoint, sizeof(PPPoint));
		RaiseEventSynchronized(&myEvent);
	}
	
#if DEBUG
	NSLog(@"Right mouse pressed at (%d, %d)", curPoint.x, curPoint.y);
#endif
	
	PPEvent myEvent(eRMouseDown, &curPoint, sizeof(PPPoint));
	RaiseEventSynchronized(&myEvent);
}

- (void)rightMouseUp:(NSEvent *)theEvent
{
	// Cancel repeat timer
	[rMouseTimer invalidate];
	rMouseTimer = nil;
	curPoint = [self translateMouseCoordinates:theEvent];
	
#if DEBUG
	NSLog(@"Right mouse released at (%d, %d)", curPoint.x, curPoint.y);
#endif
	
	PPEvent myEvent(eRMouseUp, &curPoint, sizeof(PPPoint));
	RaiseEventSynchronized(&myEvent);
}

- (void)rightMouseHeld:(NSTimer *)timer
{
	rMouseTimer = [NSTimer scheduledTimerWithTimeInterval:RIGHT_MOUSE_REPEAT_INTERVAL target:self selector:@selector(rightMouseHeld:) userInfo:nil repeats:NO];
	PPEvent myEvent(eRMouseRepeat, &curPoint, sizeof(PPPoint));
	RaiseEventSynchronized(&myEvent);
}

- (void)otherMouseDown:(NSEvent *)theEvent
{
	curPoint = [self translateMouseCoordinates:theEvent];
	PPEvent myEvent(eMMouseDown, &curPoint, sizeof(PPPoint));
	RaiseEventSynchronized(&myEvent);
}

- (void)otherMouseUp:(NSEvent *)theEvent
{
	curPoint = [self translateMouseCoordinates:theEvent];
	PPEvent myEvent(eMMouseUp, &curPoint, sizeof(PPPoint));
	RaiseEventSynchronized(&myEvent);
}

- (void)scrollWheel:(NSEvent *)theEvent
{
	static float xMouseFract = 0.0;
	static float yMouseFract = 0.0;
	curPoint = [self translateMouseCoordinates:theEvent];

#if DEBUG
	NSLog(@"Scroll wheel event: Delta x %.2f, y %.2f @ (%d,%d)", theEvent.deltaX, theEvent.deltaY, curPoint.x, curPoint.y);
#endif

	CGFloat dX = theEvent.deltaX;
	CGFloat dY = theEvent.deltaY;
	if(xMouseFract * dX < 0.0) xMouseFract = 0;
	if(yMouseFract * dY < 0.0) yMouseFract = 0;
	TMouseWheelEventParams mouseWheelParams;
	mouseWheelParams.pos.x = curPoint.x;
	mouseWheelParams.pos.y = curPoint.y;
	mouseWheelParams.deltaX = xMouseFract + dX;
	mouseWheelParams.deltaY = yMouseFract + dY;
	xMouseFract += float(dX) - mouseWheelParams.deltaX;
	yMouseFract += float(dY) - mouseWheelParams.deltaY;

	PPEvent myEvent(eMouseWheelMoved, &mouseWheelParams, sizeof(TMouseWheelEventParams));
	RaiseEventSynchronized(&myEvent);
}

- (void)mouseMoved:(NSEvent *)theEvent
{
	curPoint = [self translateMouseCoordinates:theEvent];

	// Native tooltips for the modern Pattern Order rail. The software UI has
	// no tooltip layer of its own, so the view exposes the hovered action.
	NSString* tip = nil;
	if (self.responsiveLayout && curPoint.x >= 0 && curPoint.x < 112 &&
		curPoint.y >= 24 && curPoint.y < 76)
	{
		if (curPoint.x < 56)
			tip = @"Pattern order list";
		else if (curPoint.y < 35)
			tip = curPoint.x < 76 ? @"Expand or collapse pattern order list"
								 : @"Insert new order position";
		else if (curPoint.y < 46)
			tip = curPoint.x < 76 ? @"Append current pattern to order list"
								 : (curPoint.x < 95 ? @"Next pattern"
													: @"Previous pattern");
		else if (curPoint.y < 56)
			tip = curPoint.x < 76 ? @"Duplicate current order entry"
								 : @"Delete current order entry";
		else if (curPoint.y < 66)
			tip = @"Change song length";
		else if (curPoint.y < 76)
			tip = @"Change song repeat";
	}
	if (![self.toolTip isEqualToString:tip])
		self.toolTip = tip;

#if DEBUG
	NSLog(@"Mouse moved to (%d, %d)", curPoint.x, curPoint.y);
#endif

	PPEvent myEvent(eMouseMoved, &curPoint, sizeof(PPPoint));
	RaiseEventSynchronized(&myEvent);
}

- (void)mouseDragged:(NSEvent *)theEvent
{
	curPoint = [self translateMouseCoordinates:theEvent];
	
#if DEBUG
	NSLog(@"Left mouse dragged to (%d, %d)", curPoint.x, curPoint.y);
#endif
	
	PPEvent myEvent(eLMouseDrag, &curPoint, sizeof(PPPoint));
	RaiseEventSynchronized(&myEvent);
}

- (void)rightMouseDragged:(NSEvent *)theEvent
{
	curPoint = [self translateMouseCoordinates:theEvent];
	
#if DEBUG
	NSLog(@"Right mouse dragged to (%d, %d)", curPoint.x, curPoint.y);
#endif
	
	PPEvent myEvent(eRMouseDrag, &curPoint, sizeof(PPPoint));
	RaiseEventSynchronized(&myEvent);
}

#pragma mark Keyboard events
- (void)keyDown:(NSEvent *)theEvent
{
	pp_uint16 character = theEvent.characters.length > 0 ? [theEvent.characters characterAtIndex:0] : 0;

	// Remap backspace
	if (character == NSDeleteCharacter)
		character = NSBackspaceCharacter;
	
	pp_uint16 chr[] = { [MTKeyTranslator toVK:theEvent.keyCode],
						[MTKeyTranslator toSC:theEvent.keyCode],
						 character };
	
#if DEBUG
	NSLog(@"Key pressed: Keycode=%d, VK=%d, SC=%d, Char=%d (%c)", theEvent.keyCode, chr[0], chr[1], chr[2], chr[2]);
#endif
	
	// Is the key an ASCII character?
	if (chr[2] >= 32 && chr[2] <= 127)
	{
		// Yes: Send an eKeyChar event
		PPEvent myEvent(eKeyChar, &chr[2], sizeof(pp_uint16));
		RaiseEventSynchronized(&myEvent);
	}
	PPEvent myEvent(eKeyDown, &chr, sizeof(chr));
	RaiseEventSynchronized(&myEvent);
}

- (void)keyUp:(NSEvent *)theEvent
{
	pp_uint16 chr[] = { [MTKeyTranslator toVK:theEvent.keyCode],
						[MTKeyTranslator toSC:theEvent.keyCode],
						static_cast<pp_uint16>(theEvent.characters.length > 0 ? [theEvent.characters characterAtIndex:0] : 0) };
#if DEBUG
	NSLog(@"Key released: Keycode=%d, VK=%d, SC=%d, Char=%c", theEvent.keyCode, chr[0], chr[1], chr[2]);
#endif
	
	PPEvent myEvent(eKeyUp, &chr, sizeof(chr));
	RaiseEventSynchronized(&myEvent);
}

- (void)flagsChanged:(NSEvent*)theEvent
{
	unsigned long flags = [theEvent modifierFlags];
	BOOL keyDown = NO;
	
	pp_uint16 chr[] = { [MTKeyTranslator toVK:theEvent.keyCode],
						[MTKeyTranslator toSC:theEvent.keyCode] };
	
	switch ([theEvent keyCode])
	{
		// Both Shift keys behave as modifiers
		case kVK_Shift:
		case kVK_RightShift:
			if (flags & NSShiftKeyMask)
			{
				keyDown = YES;
				setKeyModifier(KeyModifierSHIFT);
			}
			else
				clearKeyModifier(KeyModifierSHIFT);
			break;
			
		// Only Left Command is used as a modifier
		case kVK_Command:
			if (flags & NSCommandKeyMask)
				setKeyModifier(KeyModifierCTRL);
			else
				clearKeyModifier(KeyModifierCTRL);
			// Break omitted intentionally
		case kVK_RightCommand:
			keyDown = flags & NSCommandKeyMask ? YES : NO;
			break;

		// Control could RightControl if mapped to an alternative key (ie, Caps-Lock)
		case kVK_Control:
		case kVK_RightControl:
			if (flags & NSEventModifierFlagControl)
				setKeyModifier(KeyModifierCTRL);
			else
				clearKeyModifier(KeyModifierCTRL);
			break;

		// Only Left Option is used as a modifier
		case kVK_Option:
			if (flags & NSAlternateKeyMask)
				setKeyModifier(KeyModifierALT);
			else
				clearKeyModifier(KeyModifierALT);
			// Break omitted intentionally
		case kVK_RightOption:
			keyDown = flags & NSAlternateKeyMask ? YES : NO;
			break;
			
		case kVK_CapsLock:
			keyDown = YES;
			break;
			
		default:
			return;
	}
	
#if DEBUG
	NSLog(@"Modifier %s: Keycode=%d, VK=%d, SC=%d", keyDown ? "pressed" : "released", theEvent.keyCode, chr[0], chr[1]);
#endif
	
	PPEvent myEvent(keyDown ? eKeyDown : eKeyUp, &chr, sizeof(chr));
	RaiseEventSynchronized(&myEvent);
}

#pragma mark Drag and drop events
- (NSDragOperation)draggingEntered:(id <NSDraggingInfo>)sender
{
	NSPasteboard* pboard = [sender draggingPasteboard];
	
	if ([[pboard types] containsObject:NSFilenamesPboardType])
	{
		drawFocusRing = YES;
		[self setNeedsDisplay: YES];
		return NSDragOperationGeneric;
	}
	
	return NSDragOperationNone;
}

- (void)draggingExited:(id<NSDraggingInfo>)sender
{
	drawFocusRing = NO;
	[self setNeedsDisplay: YES];
}

- (BOOL)performDragOperation:(id <NSDraggingInfo>)sender
{
	NSPasteboard* pboard = [sender draggingPasteboard];
 
	if ([[pboard types] containsObject:NSFilenamesPboardType])
	{
		drawFocusRing = NO;
		[self setNeedsDisplay: YES];
		NSArray* files = [pboard propertyListForType:NSFilenamesPboardType];
		[[NSApp delegate] application:NSApp openFiles:files];
		return YES;
	}
	
	return NO;
}
@end
