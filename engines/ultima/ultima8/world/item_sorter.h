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

#ifndef ULTIMA8_WORLD_ITEMSORTER_H
#define ULTIMA8_WORLD_ITEMSORTER_H

#include "common/rect.h"

namespace Ultima {
namespace Ultima8 {

class MainShapeArchive;
class Item;
class RenderSurface;
struct SortItem;
struct Point3;

class ItemSorter {
	MainShapeArchive    *_shapes;
	Common::Rect32      _clipWindow;

	SortItem    *_items;
	SortItem    *_itemsTail;
	SortItem    *_itemsUnused;
	SortItem    *_painted;

	int32       _camSx, _camSy;
	int32       _sortLimit;
	bool        _sortLimitChanged;

	// Avatar drawn with a generated in-between frame k of n toward its next
	// anim frame (_avatarIbK = 0: real frame); the weapon overlay follows.
	uint32      _avatarIbK, _avatarIbN, _avatarIbNextAnim;

public:
	//! Boating: how far the Avatar in a boat is drawn sunk into the hull (cut off there)
	static const int32 kBoatSink = 22;

	ItemSorter(int capacity);
	~ItemSorter();

	enum HitFace {
		X_FACE, Y_FACE, Z_FACE
	};

	// Begin creating the display list
	void BeginDisplayList(const Common::Rect32 &clipWindow, const Point3 &cam);

	void AddItem(const Point3 &pt, uint32 shape_num, uint32 frame_num, uint32 item_flags, uint32 ext_flags, uint16 item_num = 0);
	void AddItem(const Item *);                   // Add an Item. SetupLerp() MUST have been called

	// The Avatar was added with in-between frame k of n toward anim frame
	// nextAnim (reset by BeginDisplayList).
	void SetAvatarInbetween(uint32 k, uint32 n, uint32 nextAnim) {
		_avatarIbK = k;
		_avatarIbN = n;
		_avatarIbNextAnim = nextAnim;
	}

	// Finishes the display list and Paints
	//! Diablo-style see-through walls: mark everything drawn in front of the
	//! given item that overlaps it on screen, so it's painted see-through.
	void FadeOccluders(uint16 itemNum);

	void PaintDisplayList(RenderSurface *surf, bool item_highlight = false, bool showFootpads = false, int gridlines = 0);

	// Paint an outline around the item with the given id (if currently in the
	// display list), using col32 (0 = default). Must follow PaintDisplayList so
	// the item's screenspace position is up to date.
	void PaintHoverHighlight(RenderSurface *surf, uint16 itemId, uint32 color = 0);
	//! Repaint an item with a colour blended over its pixels (hit flash).
	void PaintFlash(RenderSurface *surf, uint16 itemId, uint32 col32);

	// Trace and find an object. Returns objid.
	// If face is non-NULL, also return the face of the 3d bbox (x,y) is on
	uint16 Trace(int32 x, int32 y, HitFace *face = 0, bool item_highlight = false);

	void IncSortLimit(int count);

private:
	bool PaintSortItem(RenderSurface *surf, SortItem *si, bool showFootpad, int gridlines);
};

} // End of namespace Ultima8
} // End of namespace Ultima

#endif
