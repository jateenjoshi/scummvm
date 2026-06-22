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

#ifndef ULTIMA8_GUMPS_INVENTORYGRIDGUMP_H
#define ULTIMA8_GUMPS_INVENTORYGRIDGUMP_H

#include "ultima/ultima8/gumps/container_gump.h"
#include "ultima/ultima8/gumps/slideout_anim.h"
#include "ultima/ultima8/misc/classtype.h"

namespace Ultima {
namespace Ultima8 {

/**
 * Diablo-style inventory grid: the avatar's backpack as a slide-out panel on the
 * right edge of the screen, with items snapped to an invisible grid (one item
 * per cell, no overlap). Reuses ContainerGump's U8 backpack artwork and item
 * drag/drop; this subclass adds the slide animation and the grid placement.
 */
class InventoryGridGump : public ContainerGump {
public:
	ENABLE_RUNTIME_CLASSTYPE()

	InventoryGridGump();
	InventoryGridGump(const Shape *shape, uint32 frameNum, uint16 owner,
	                  uint32 flags = FLAG_ITEM_DEPENDENT | FLAG_DONT_SAVE,
	                  int32 layer = LAYER_NORMAL);
	~InventoryGridGump() override;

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
