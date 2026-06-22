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

#include "ultima/ultima8/gumps/inventory_grid_gump.h"

#include "common/system.h"
#include "ultima/ultima8/world/container.h"
#include "ultima/ultima8/world/item.h"
#include "ultima/ultima8/world/get_object.h"

namespace Ultima {
namespace Ultima8 {

DEFINE_RUNTIME_CLASSTYPE_CODE(InventoryGridGump)

InventoryGridGump::InventoryGridGump() : ContainerGump() {
}

InventoryGridGump::InventoryGridGump(const Shape *shape, uint32 frameNum,
		uint16 owner, uint32 flags, int32 layer)
	: ContainerGump(shape, frameNum, owner, flags, layer) {
}

InventoryGridGump::~InventoryGridGump() {
}

void InventoryGridGump::InitGump(Gump *newparent, bool take_focus) {
	ContainerGump::InitGump(newparent, take_focus);

	if (_parent) {
		int onX, offX, anchorY;
		computeSlideGeometry(_parent->getDims(), _dims, false /* slide from right */,
		                     onX, offX, anchorY);
		_slide.config(onX, offX, anchorY);
		_slide.openNow(g_system->getMillis());
		_x = offX;
		_y = anchorY;
	}
}

void InventoryGridGump::startClose() {
	_slide.closeNow(g_system->getMillis());
}

void InventoryGridGump::run() {
	// Finish closing once fully slid off screen.
	if (_slide._closing && _slide.finished(g_system->getMillis())) {
		Close();
		return;
	}

	// NB: intentionally not ContainerGump::run() -- that randomizes loose item
	// positions. We keep the grid invariant instead.
	Gump::run();

	Container *c = getContainer(_owner);
	if (!c) {
		Close();
		return;
	}

	normalizeGrid();
}

int InventoryGridGump::cols() const {
	int c = _itemArea.width() / CELL;
	return c < 1 ? 1 : c;
}

bool InventoryGridGump::cellOf(const Item *item, int &c, int &r) const {
	int32 x, y;
	item->getGumpLocation(x, y);
	if (x < 0 || y < 0 || (x % CELL) != 0 || (y % CELL) != 0)
		return false;
	c = x / CELL;
	r = y / CELL;
	return (c < cols());
}

bool InventoryGridGump::cellFree(int c, int r, const Item *except) const {
	Container *cont = getContainer(_owner);
	if (!cont)
		return true;
	for (const auto *item : cont->_contents) {
		if (item == except)
			continue;
		int ic, ir;
		if (cellOf(item, ic, ir) && ic == c && ir == r)
			return false;
	}
	return true;
}

void InventoryGridGump::placeRowMajor(Item *item) {
	const int n = cols();
	for (int r = 0; r * CELL <= 255; r++) {
		for (int c = 0; c < n; c++) {
			if (cellFree(c, r, item)) {
				item->setGumpLocation(c * CELL, r * CELL);
				return;
			}
		}
	}
	// Grid full (very large bag): leave the item where it is.
}

void InventoryGridGump::normalizeGrid() {
	Container *cont = getContainer(_owner);
	if (!cont)
		return;

	for (auto *item : cont->_contents) {
		int c, r;
		// Leave items already sitting alone in a valid cell untouched, so the
		// repack never disturbs the player's manual arrangement.
		if (cellOf(item, c, r) && cellFree(c, r, item))
			continue;
		placeRowMajor(item);
	}
}

void InventoryGridGump::DropItem(Item *item, int mx, int my) {
	// Let the base container handle the actual move (weight/volume, stack
	// split/merge, cross-gump, sub-containers). Re-fetch by id afterwards in
	// case it was merged away (destroyed).
	ObjId id = item->getObjId();
	ContainerGump::DropItem(item, mx, my);

	Item *it = getItem(id);
	if (!it || it->getParent() != _owner)
		return; // merged, or moved into a sub-container / elsewhere

	// Snap to the cell under the cursor if free, else the first free cell.
	int c = (mx - _itemArea.left) / CELL;
	int r = (my - _itemArea.top) / CELL;
	if (c < 0) c = 0;
	if (c >= cols()) c = cols() - 1;
	if (r < 0) r = 0;
	if (r * CELL > 255) r = 255 / CELL;

	if (cellFree(c, r, it))
		it->setGumpLocation(c * CELL, r * CELL);
	else
		placeRowMajor(it);
}

void InventoryGridGump::GetItemLocation(int32 /*lerp_factor*/) {
	// Screen-anchored slide position rather than item-relative positioning.
	_ix = 0;
	_iy = 0;
	_x = _slide.curX(g_system->getMillis());
	_y = _slide._anchorY;
}

} // End of namespace Ultima8
} // End of namespace Ultima
