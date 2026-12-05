/*
 *  tracker/SamplePreviewControl.h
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

#ifndef SAMPLEPREVIEWCONTROL_H
#define SAMPLEPREVIEWCONTROL_H

#include "Control.h"
#include <cstdint>
#include <vector>

class Tracker;
class ModuleEditor;
struct TXMSample;

class SamplePreviewControl : public PPControl
{
public:
	SamplePreviewControl(Tracker& tracker, PPScreen* screen, const PPRect& bounds);
	bool hit(const PPPoint&) const override { return false; }
	bool isActive() const override { return false; }
	void paint(PPGraphicsAbstract* g) override;
	void clearCache();
	void geometryChanged();
	void finishGeometryChange();

private:
	struct Peak
	{
		pp_int32 minimum;
		pp_int32 maximum;
	};

	Tracker& tracker;
	const ModuleEditor* cachedModule = nullptr;
	const TXMSample* cachedSample = nullptr;
	std::uint64_t cachedRevision = 0;
	std::vector<Peak> peaks;
	std::vector<pp_uint8> mask;
	std::vector<Peak> scaledPeaks;
	pp_int32 maskWidth = 0;
	pp_int32 maskHeight = 0;
	bool geometryDirty = false;
	bool forceExactRebuild = false;

	void updateEnvelope(ModuleEditor& module, TXMSample& sample, pp_int32 width);
	void updateMask(pp_int32 width, pp_int32 height, bool sixteenBit);
};

#endif
