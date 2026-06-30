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

	// Draw the custom Diablo-style panel (translucent background + gridlines +
	// items in cells) instead of the U8 backpack artwork.
	void PaintThis(RenderSurface *surf, int32 lerp_factor, bool scaled) override;

	// Hit-test by grid cell (the whole cell is clickable) rather than by the
	// item's sprite pixels, so small items in large cells are easy to click/use.
	uint16 TraceObjId(int32 mx, int32 my) override;

	// The whole panel rectangle is solid and captures the mouse, so clicks don't
	// fall through to the world behind it (the base class hit-tests the sparse
	// backpack sprite, letting clicks over its gaps pass through).
	bool PointOnGump(int mx, int my) override;

	// Snap a dropped item to the grid cell under the cursor (or the first free
	// cell), instead of the free-form pixel position the base container uses.
	void DropItem(Item *item, int mx, int my) override;

	//! Begin sliding the panel out; it self-closes when fully off screen.
	void startClose();

protected:
	//! Screen-anchored slide position instead of item-relative positioning.
	void GetItemLocation(int32 lerp_factor) override;

	//! Centre the item within its grid cell (paint + hit-test share this).
	void getItemCoords(Item *item, int32 &itemx, int32 &itemy) override;

	//! Side of a square grid cell, in item-area pixels.
	static const int CELL = 20;

	//! Number of grid columns that fit in the item area (>= 1).
	int cols() const;
	//! If item sits exactly on an in-range cell origin, return its (c,r).
	bool cellOf(const Item *item, int &c, int &r) const;
	//! True if no content item (other than `except`) occupies cell (c,r).
	bool cellFree(int c, int r, const Item *except) const;
	//! Assign `item` the first free cell, scanning row-major.
	void placeRowMajor(Item *item);
	//! Reflow any item not already in a valid, unique cell into a free cell,
	//! row-major, leaving validly-placed items where they are.
	void normalizeGrid();

	SlideAnim _slide;
};

} // End of namespace Ultima8
} // End of namespace Ultima

#endif
