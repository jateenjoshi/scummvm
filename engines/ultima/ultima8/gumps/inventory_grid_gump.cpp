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
#include "ultima/ultima8/ultima8.h"
#include "ultima/ultima8/world/container.h"
#include "ultima/ultima8/world/item.h"
#include "ultima/ultima8/world/get_object.h"
#include "ultima/ultima8/kernel/kernel.h"
#include "ultima/ultima8/games/game_data.h"
#include "ultima/ultima8/gfx/render_surface.h"
#include "ultima/ultima8/gfx/shape.h"
#include "ultima/ultima8/gfx/shape_frame.h"
#include "ultima/ultima8/gfx/main_shape_archive.h"
#include "ultima/ultima8/gfx/texture.h"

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
		// Custom Diablo-style panel: ignore the U8 backpack art size and instead
		// fill ~the right half of the screen. Local origin (0,0) at our top-left.
		const Common::Rect32 pd = _parent->getDims();
		const int margin = 4;
		int panelW = pd.width() * 45 / 100;
		int panelH = pd.height() - 2 * margin;
		_dims = Common::Rect32(0, 0, panelW, panelH);

		// Inner grid area, padded inside the panel border.
		const int pad = 6;
		_itemArea = Common::Rect32(pad, pad, panelW - pad, panelH - pad);

		int onX, offX, anchorY;
		computeSlideGeometry(pd, _dims, false /* slide from right */,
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

bool InventoryGridGump::PointOnGump(int mx, int my) {
	// Our custom panel fills the whole _dims rectangle (translucent background +
	// gridlines), unlike the base ContainerGump which hit-tests against the
	// sparse backpack-art sprite. Without this override, clicks over the
	// transparent parts of that old sprite fall through to the world behind the
	// panel -- so double-clicking an item there double-clicks the world instead.
	int32 gx = mx, gy = my;
	ParentToGump(gx, gy);
	return _dims.contains(gx, gy);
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

uint16 InventoryGridGump::TraceObjId(int32 mx, int32 my) {
	// Child gumps first (matches ContainerGump).
	uint16 objId = Gump::TraceObjId(mx, my);
	if (objId && objId != 65535)
		return objId;

	ParentToGump(mx, my);

	// Map the cursor to a grid cell; the whole cell counts as the item, so a
	// small sprite in a big cell is still easy to click, use and drag.
	if (mx >= _itemArea.left && my >= _itemArea.top) {
		int c = (mx - _itemArea.left) / CELL;
		int r = (my - _itemArea.top) / CELL;
		if (c >= 0 && c < cols()) {
			Container *cont = getContainer(_owner);
			if (cont) {
				for (auto *item : cont->_contents) {
					int ic, ir;
					if (cellOf(item, ic, ir) && ic == c && ir == r)
						return item->getObjId();
				}
			}
		}
	}

	// Empty cell or outside the grid: return self.
	return getObjId();
}

void InventoryGridGump::getItemCoords(Item *item, int32 &itemx, int32 &itemy) {
	// Item gump location is the cell origin (c*CELL, r*CELL). Centre the item's
	// frame within that cell. Paint anchors the frame's (_xoff,_yoff) hotspot at
	// (itemx,itemy), so the visible top-left is (itemx-_xoff, itemy-_yoff); we
	// solve for the hotspot that centres the frame. Used by both PaintThis and
	// the inherited TraceObjId, so clicks stay aligned with the drawing.
	int32 gx, gy;
	item->getGumpLocation(gx, gy);
	const int cellL = _itemArea.left + gx;
	const int cellT = _itemArea.top + gy;

	const Shape *s = item->getShapeObject();
	const ShapeFrame *fr = s ? s->getFrame(item->getFrame()) : nullptr;
	if (fr) {
		itemx = cellL + (CELL - fr->_width) / 2 + fr->_xoff;
		itemy = cellT + (CELL - fr->_height) / 2 + fr->_yoff;
	} else {
		itemx = cellL;
		itemy = cellT;
	}
}

void InventoryGridGump::PaintThis(RenderSurface *surf, int32 /*lerp_factor*/, bool /*scaled*/) {
	// Translucent panel background (not the U8 backpack artwork).
	surf->fillBlended(TEX32_PACK_RGBA(0x14, 0x10, 0x0A, 0xD0),
	                  Common::Rect32(0, 0, _dims.width(), _dims.height()));

	// Gridlines over the whole cells that fit in the item area.
	const int n = cols();
	const int rows = _itemArea.height() / CELL;
	const int gx0 = _itemArea.left, gy0 = _itemArea.top;
	const int gx1 = gx0 + n * CELL, gy1 = gy0 + rows * CELL;
	const uint32 lineCol = TEX32_PACK_RGB(0x6A, 0x5A, 0x3A);
	for (int c = 0; c <= n; c++)
		surf->drawLine32(lineCol, gx0 + c * CELL, gy0, gx0 + c * CELL, gy1);
	for (int r = 0; r <= rows; r++)
		surf->drawLine32(lineCol, gx0, gy0 + r * CELL, gx1, gy0 + r * CELL);

	// Panel border.
	const uint32 borderCol = TEX32_PACK_RGB(0x9A, 0x82, 0x55);
	const int w = _dims.width() - 1, h = _dims.height() - 1;
	surf->drawLine32(borderCol, 0, 0, w, 0);
	surf->drawLine32(borderCol, 0, h, w, h);
	surf->drawLine32(borderCol, 0, 0, 0, h);
	surf->drawLine32(borderCol, w, 0, w, h);

	// Items, painted at the coords ContainerGump::TraceObjId hit-tests, so
	// clicks line up with the cells.
	Container *cont = getContainer(_owner);
	if (!cont)
		return;
	int32 frameNum = Kernel::get_instance()->getFrameNum();
	bool showEditorItems = Ultima8Engine::get_instance()->isShowEditorItems();
	for (auto *item : cont->_contents) {
		item->setupLerp(frameNum);
		if (!showEditorItems && item->getShapeInfo()->is_editor())
			continue;
		int32 itemx, itemy;
		getItemCoords(item, itemx, itemy);
		const Shape *s = item->getShapeObject();
		assert(s);
		surf->Paint(s, item->getFrame(), itemx, itemy);
	}

	// Dragging ghost.
	if (_displayDragging) {
		int32 itemx = _draggingX + _itemArea.left;
		int32 itemy = _draggingY + _itemArea.top;
		Shape *s = GameData::get_instance()->getMainShapes()->getShape(_draggingShape);
		if (s)
			surf->PaintInvisible(s, _draggingFrame, itemx, itemy, false,
			                     (_draggingFlags & Item::FLG_FLIPPED) != 0);
	}
}

} // End of namespace Ultima8
} // End of namespace Ultima
