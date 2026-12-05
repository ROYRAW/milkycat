/*
 *  tracker/SamplePreviewControl.cpp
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

#include "SamplePreviewControl.h"
#include "ControlIDs.h"
#include "Font.h"
#include "GraphicsAbstract.h"
#include "ListBox.h"
#include "ModuleEditor.h"
#include "Tracker.h"
#include "VectorFont.h"
#include "XModule.h"
#include <algorithm>
#include <cstdio>

SamplePreviewControl::SamplePreviewControl(Tracker& tracker, PPScreen* screen, const PPRect& bounds) :
	PPControl(SAMPLE_PREVIEW, screen, nullptr, PPPoint(bounds.x1, bounds.y1), PPSize(bounds.width(), bounds.height())),
	tracker(tracker)
{
}

void SamplePreviewControl::clearCache()
{
	cachedModule = nullptr;
	cachedSample = nullptr;
	peaks.clear();
	mask.clear();
	scaledPeaks.clear();
	maskWidth = 0;
	maskHeight = 0;
	geometryDirty = false;
	forceExactRebuild = false;
}

void SamplePreviewControl::geometryChanged()
{
	geometryDirty = true;
	forceExactRebuild = false;
}

void SamplePreviewControl::finishGeometryChange()
{
	geometryDirty = false;
	forceExactRebuild = true;
}

void SamplePreviewControl::updateEnvelope(ModuleEditor& module, TXMSample& sample, pp_int32 width)
{
	const auto revision = module.getSampleRevision();
	const bool sameData = cachedModule == &module && cachedSample == &sample && cachedRevision == revision;
	if (sameData && !forceExactRebuild)
	{
		// Geometry-only resize: keep the sample cache and resample it for display.
		if (peaks.size() == static_cast<size_t>(width) || geometryDirty)
			return;
	}

	cachedModule = &module;
	cachedSample = &sample;
	cachedRevision = revision;
	peaks.resize(width);
	scaledPeaks.clear();
	maskWidth = 0;
	maskHeight = 0;
	geometryDirty = false;
	forceExactRebuild = false;

	// Each source frame belongs to a bucket. When magnifying very short samples,
	// reuse the nearest frame for buckets that would otherwise be empty.
	for (pp_int32 x = 0; x < width; ++x)
	{
		const auto first = static_cast<mp_uint32>(static_cast<std::uint64_t>(x) * sample.samplen / width);
		const auto end = static_cast<mp_uint32>(static_cast<std::uint64_t>(x + 1) * sample.samplen / width);
		const auto initial = sample.getSampleValue(first);
		Peak peak{initial, initial};
		for (auto i = first + 1; i < end; ++i)
		{
			const auto value = sample.getSampleValue(i);
			peak.minimum = std::min(peak.minimum, value);
			peak.maximum = std::max(peak.maximum, value);
		}
		peaks[x] = peak;
	}
}

void SamplePreviewControl::updateMask(pp_int32 width, pp_int32 height, bool sixteenBit)
{
	if (maskWidth == width && maskHeight == height)
		return;

	const std::vector<Peak>* source = &peaks;
	if (peaks.size() != static_cast<size_t>(width))
	{
		if (peaks.empty() || width <= 0)
			return;

		scaledPeaks.resize(width);
		for (pp_int32 x = 0; x < width; ++x)
		{
			const size_t sourceIndex = static_cast<size_t>(x) * peaks.size() / width;
			scaledPeaks[x] = peaks[sourceIndex];
		}
		source = &scaledPeaks;
	}

	mask.assign(static_cast<size_t>(width) * height, 0);
	maskWidth = width;
	maskHeight = height;
	const pp_int32 limit = sixteenBit ? 32768 : 128;
	const pp_int32 center = height / 2;
	const auto toY = [height, center, limit](pp_int32 value)
	{
		return value >= 0 ? center - value * center / (limit - 1)
		                  : center - value * (height - 1 - center) / limit;
	};

	for (pp_int32 x = 0; x < width; ++x)
		for (pp_int32 y = toY((*source)[x].maximum); y <= toY((*source)[x].minimum); ++y)
			mask[static_cast<size_t>(y) * width + x] = 255;
}

void SamplePreviewControl::paint(PPGraphicsAbstract* g)
{
	if (!isVisible())
		return;

	const PPRect panel = getBoundingRect();
	g->setRect(panel);
	g->setColor(24, 24, 37); // Catppuccin Mocha Mantle
	g->fill(panel);

	auto* module = tracker.getModuleEditor();
	const pp_int32 instrument = tracker.getListBoxInstruments()->getSelectedIndex();
	const pp_int32 index = tracker.getListBoxSamples()->getSelectedIndex();
	TXMSample* sample = nullptr;
	if (instrument >= 0 && instrument < module->getNumInstruments() &&
		index >= 0 && index < module->getNumSamples(instrument))
		sample = module->getSampleInfo(instrument, index);

	const PPUIText title(FontRole::UiSemibold, PPFont::getFont(PPFont::FONT_SYSTEM), true, true);
	const pp_int32 textWidth = panel.width() - 12;
	char name[ModuleEditor::MAX_SMPTEXT + 1] = {};
	if (sample)
		module->getSampleName(instrument, index, name, ModuleEditor::MAX_SMPTEXT);

	g->setColor(205, 214, 244);
	title.draw(g, title.shrinkString(name[0] ? name : "Sample Preview", textWidth), panel.x1 + 6, panel.y1 + 6);

	const PPUIText body(FontRole::UiRegular, PPFont::getFont(PPFont::FONT_SYSTEM), true, true);
	g->setColor(166, 173, 200);
	if (!sample || !sample->sample || !sample->samplen)
	{
		clearCache();
		body.draw(g, "Empty sample", panel.x1 + 6, panel.y1 + 20);
		return;
	}

	const bool sixteenBit = (sample->type & 16) != 0;
	char length[16];
	char depth[8];
	std::snprintf(length, sizeof length, "%u", sample->samplen);
	std::snprintf(depth, sizeof depth, "%u", sixteenBit ? 16u : 8u);
	const PPUIText number(FontRole::PatternMono, PPFont::getFont(PPFont::FONT_SYSTEM), true, true);
	const pp_int32 metadataY = panel.y1 + 20;
	pp_int32 x = panel.x1 + 6;
	number.draw(g, length, x, metadataY);
	x += number.getStrWidth(length);
	body.draw(g, " samples", x, metadataY);
	x += body.getStrWidth(" samples") + 6;
	if (x + number.getStrWidth(depth) + body.getStrWidth("-bit") <= panel.x2 - 6)
	{
		number.draw(g, depth, x, metadataY);
		x += number.getStrWidth(depth);
		body.draw(g, "-bit", x, metadataY);
		x += body.getStrWidth("-bit") + 6;
		const char* loop = (sample->type & 3) == 2 ? "Ping-pong loop" :
			((sample->type & 32) ? "One-shot loop" : "Forward loop");
		if ((sample->type & 3) && sample->looplen && x + body.getStrWidth(loop) <= panel.x2 - 6)
			body.draw(g, loop, x, metadataY);
	}

	const PPRect plot(panel.x1 + 6, panel.y1 + 36, panel.x2 - 6, panel.y2 - 6);
	const auto backing = g->backingRect(plot);
	if (backing.width() <= 0 || backing.height() <= 0)
		return;

	g->setColor(49, 50, 68);
	g->drawHLine(plot.x1, plot.x2, (plot.y1 + plot.y2) / 2);
	updateEnvelope(*module, *sample, backing.width());
	updateMask(backing.width(), backing.height(), sixteenBit);
	g->setColor(148, 226, 213); // Catppuccin Mocha Teal
	g->drawBackingMask(mask.data(), backing);
}
