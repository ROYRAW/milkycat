/*
 *  tracker/TrackerConfig.cpp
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

#include "TrackerConfig.h"
#include "version.h"

const PPString TrackerConfig::stringButtonPlus("+");
const PPString TrackerConfig::stringButtonMinus("-");

const PPString TrackerConfig::stringButtonUp("\xfe");
const PPString TrackerConfig::stringButtonDown("\xfd");

const PPString TrackerConfig::stringButtonExtended("\xf0");
const PPString TrackerConfig::stringButtonCollapsed("=");

const PPPoint TrackerConfig::trackerExitBounds(4,4);

PPColor TrackerConfig::colorThemeMain(64, 96, 128);
PPColor TrackerConfig::colorRecordModeButtonText(255, 0, 0);

PPColor TrackerConfig::colorPatternEditorBackground(17, 17, 27);
PPColor TrackerConfig::colorPatternEditorCursor(137, 180, 250);
PPColor TrackerConfig::colorPatternEditorCursorLine(49, 50, 68);
PPColor TrackerConfig::colorPatternEditorCursorLineHighLight(137, 180, 250);
PPColor TrackerConfig::colorPatternEditorSelection(69, 71, 90);

PPColor TrackerConfig::colorPatternEditorNote(166, 227, 161);
PPColor TrackerConfig::colorPatternEditorInstrument(148, 226, 213);
PPColor TrackerConfig::colorPatternEditorVolume(137, 220, 235);
PPColor TrackerConfig::colorPatternEditorEffect(203, 166, 247);
PPColor TrackerConfig::colorPatternEditorOperand(203, 166, 247);

PPColor TrackerConfig::colorHighLight_1(137, 180, 250);
PPColor TrackerConfig::colorHighLight_2(166, 173, 200);
PPColor TrackerConfig::colorScopes(255, 255, 255);
PPColor TrackerConfig::colorScopesRecordIndicator(255, 0, 0);
PPColor TrackerConfig::colorPeakClipIndicator(255, 0, 0);
PPColor TrackerConfig::colorRowHighLight_1(24, 24, 37);
PPColor TrackerConfig::colorRowHighLight_2(24, 24, 37);

PPColor TrackerConfig::colorSampleEditorWaveform(255, 255, 128);

// how many open tabs are allowed
#ifndef __LOWRES__
pp_int32 TrackerConfig::numTabs = 32;
#else
pp_int32 TrackerConfig::numTabs = 1;
#endif

// How many channels possible in XM module? We take the standard here => 32 channels
pp_int32 TrackerConfig::numPlayerChannels = 32;
// How many channels allocated for instrument playback only? Doesn't cut notes
pp_int32 TrackerConfig::numVirtualChannels = 32;
// The final amount of channels to be mixed, add two for playing samples on seperate channels without having to cut notes
pp_int32 TrackerConfig::totalPlayerChannels = TrackerConfig::numPlayerChannels + TrackerConfig::numVirtualChannels + 2;
// This can't be changed later, it's the maximum of channels possible
const pp_int32 TrackerConfig::maximumPlayerChannels = MAXCHANNELS;

bool TrackerConfig::useVirtualChannels = false;

const pp_int32 TrackerConfig::numPredefinedEnvelopes = 10;
const pp_int32 TrackerConfig::numPredefinedColorPalettes = 6;

const PPString TrackerConfig::defaultPredefinedVolumeEnvelope("060203050700000000C000040100000800B0000E00200018005800200020");
const PPString TrackerConfig::defaultPredefinedPanningEnvelope("06020305000000000080000A00A0001E006000320080003C008000460080");

const PPString TrackerConfig::defaultProTrackerPanning("0000002000FFFF0000FFFF0000FFFF0000FFFF0000FFFF0000FFFF0000FFFF0000FFFF00");

namespace
{
const char mochaPalette[] =
	"2C" // Number of colors
	"A6E3A1" // ColorPatternNote
	"94E2D5" // ColorPatternInstrument
	"89DCEB" // ColorPatternVolume
	"CBA6F7" // ColorPatternEffect
	"CBA6F7" // ColorPatternOperand
	"89B4FA" // ColorCursor
	"313244" // ColorCursorLine
	"89B4FA" // ColorCursorLineHighlighted
	"1E1E2E" // ColorTheme
	"CDD6F4" // ColorForegroundText
	"313244" // ColorButtons
	"CDD6F4" // ColorButtonText
	"45475A" // ColorSelection
	"181825" // ColorListBoxBackground
	"45475A" // ColorPatternSelection
	"89B4FA" // ColorTextHighlited
	"94E2D5" // ColorScopes
	"A6ADC8" // ColorTextHighlitedSecond
	"181825" // ColorRowHighlitedFirst
	"181825" // ColorRowHighlitedSecond
	"181825" // ColorScrollBarBackground
	"F38BA8" // ColorRecordModeButtonText
	"F38BA8" // ColorScopesRecordIndicator
	"F38BA8" // ColorPeakClipIndicator
	"94E2D5" // ColorSampleEditorWaveform
	"DB00A0"
	"DB00A0"
	"DB00A0"
	"DB00A0"
	"DB00A0"
	"DB00A0"
	"DB00A0"
	"DB00A0"
	"DB00A0"
	"DB00A0"
	"DB00A0"
	"DB00A0"
	"DB00A0"
	"DB00A0"
	"DB00A0"
	"DB00A0"
	"DB00A0"
	"DB00A0"
	"11111B"; // ColorPatternBackground
}

const PPString TrackerConfig::defaultColorPalette(mochaPalette);

const char* TrackerConfig::predefinedColorPalettes[TrackerConfig::numPredefinedColorPalettes] =
{
	mochaPalette,
// classic
"2BFFFFFF80E0FF80FF80FF80E0FFE0808080FF602040A01830406080FFFFFFC0C0C00000008080FF282849103060FFFF00FFFFFFFFFF80202020101010203040FF0000FF0000FF0000FFFF803B00403B00403B00403B00403B00403B00403B00403B00403B00403B00403B00403B00403B00403B00403B00403B00403B00403B0040",
// bluish
"2BFFFFFF7FB5FFA7DDFF00B5FF7FFFFF0000593F5A7F8618C9405DA7FFFFFFC0C0C000000080B5FF18183A103060FFFF00FFFFFFFFFF8020202010101018183AFF0000FF0000FF0000FFFF805B00205B00205B00205B00205B00205B00205B00205B00205B00205B00205B00205B00205B00205B00205B00205B00205B00205B0020",
// nice one
"2BFFFFFFFFD6D6FFFFFFFFD6D6FFFFFF21140D6B5F57C2355D937F8CFFFFFFA6A6A6000000D6C2C92C242C605060FFFF00FFFFFFFFFF802020201010102C242CFF0000FF0000FF0000FFFF803B00403B00403B00403B00403B00403B00403B00403B00403B00403B00403B00403B00403B00403B00403B00403B00403B00403B0040",
// rusty
"2BFFFFFFDDD0DDFFD0DDC9B5D0C2A7C22114217F647F785743403549FFFFFF7F737F000000937F8C202030403040FFFF00FFFFFFFFFF80202020101010202030FF0000FF0000FF0000FFFF809B00E09B00E09B00E09B00E09B00E09B00E09B00E09B00E09B00E09B00E09B00E09B00E09B00E09B00E09B00E09B00E09B00E09B00E0",
// red one
"2BFFFFFFFF9393E45000FFA786FF5780350000602114A01830570028FFFFFFC0C0C00000007D0000200000500010FFFF00FFFFFFFFFF80202020101010200000FF0000FF0000FF0000FFFF809B00E09B00E09B00E09B00E09B00E09B00E09B00E09B00E09B00E09B00E09B00E09B00E09B00E09B00E09B00E09B00E09B00E09B00E0"
};


const PPSystemString TrackerConfig::untitledSong("Untitled");

const pp_int32 TrackerConfig::numMixFrequencies = 4;
const pp_int32 TrackerConfig::mixFrequencies[] = {11025, 22050, 44100, 48000};
