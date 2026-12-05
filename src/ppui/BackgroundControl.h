/*
 *  ppui/BackgroundControl.h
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

#ifndef BACKGROUNDCONTROL__H
#define BACKGROUNDCONTROL__H

#include "BasicTypes.h"
#include "Control.h"

class PPGraphicsAbstract;

/**
 * Passive full-surface control.
 *
 * It fills the desktop with the current theme colour and deliberately ignores
 * all mouse events, so controls added later remain completely interactive.
 */
class PPBackgroundControl : public PPControl
{
public:
	PPBackgroundControl(pp_int32 id, PPScreen* parentScreen,
						const PPPoint& location, const PPSize& size,
						const PPColor& color);

	virtual void paint(PPGraphicsAbstract* graphics);

	virtual bool hit(const PPPoint&) const { return false; }
	virtual bool isActive() const { return false; }
	virtual bool gainsFocus() const { return false; }

	void setColor(const PPColor& color) { this->color = &color; }

private:
	const PPColor* color;
};

#endif
