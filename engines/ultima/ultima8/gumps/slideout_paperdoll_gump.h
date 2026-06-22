/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#ifndef ULTIMA8_GUMPS_SLIDEOUTPAPERDOLLGUMP_H
#define ULTIMA8_GUMPS_SLIDEOUTPAPERDOLLGUMP_H

#include "ultima/ultima8/gumps/paperdoll_gump.h"
#include "ultima/ultima8/gumps/slideout_anim.h"
#include "ultima/ultima8/misc/classtype.h"

namespace Ultima {
namespace Ultima8 {

/**
 * Diablo-style character panel: the avatar's paperdoll (equip/weapon slots +
 * stats) as a slide-out panel on the left edge of the screen. Reuses all of
 * PaperdollGump's artwork, equip slots and drag-to-equip; this subclass only
 * adds the slide animation and screen anchoring.
 */
class SlideoutPaperdollGump : public PaperdollGump {
public:
	ENABLE_RUNTIME_CLASSTYPE()

	SlideoutPaperdollGump();
	SlideoutPaperdollGump(const Shape *shape, uint32 frameNum, uint16 owner,
	                      uint32 flags = FLAG_ITEM_DEPENDENT | FLAG_DONT_SAVE,
	                      int32 layer = LAYER_NORMAL);
	~SlideoutPaperdollGump() override;

	void InitGump(Gump *newparent, bool take_focus = true) override;
	void run() override;

	//! Begin sliding the panel out; it self-closes when fully off screen.
	void startClose();

protected:
	//! Screen-anchored slide position instead of item-relative positioning.
	void GetItemLocation(int32 lerp_factor) override;

	SlideAnim _slide;
};

} // End of namespace Ultima8
} // End of namespace Ultima

#endif
