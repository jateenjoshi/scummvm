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

#ifndef ULTIMA8_WORLD_RENDERSNAPSHOT_H
#define ULTIMA8_WORLD_RENDERSNAPSHOT_H

#include "common/array.h"
#include "ultima/ultima8/misc/point3.h"

namespace Ultima {
namespace Ultima8 {

//! One renderable item, captured from the live world at the end of a sim
//! frame. Positions are world-space (the camera projection is applied later
//! by the ItemSorter at paint time). The two endpoints are the lerp range
//! Item::setupLerp resolved for this frame; the renderer interpolates between
//! them by the paint-time lerp factor. Everything else the sorter/painter
//! needs is derived from the static shape assets keyed by _shape.
struct RenderItemSnapshot {
	uint16 _objId;
	uint32 _shape;
	uint32 _frame;
	uint32 _flags;
	uint32 _extFlags;
	Point3 _lPrev;   // world-space position at start of the lerp
	Point3 _lNext;   // world-space position at end of the lerp

	// Generated in-between frames (InbetweenFrames). _ibBase is the frame id
	// of the first in-between from _frame to the animation's next frame (0 =
	// none); the paint-time lerp factor sweeps the animation phase from
	// _ibPhase0 to _ibPhase1 (fractions of one source frame, 0..PHASE_ONE),
	// which selects which in-between, if any, replaces _frame.
	static const uint32 PHASE_ONE = 4096;
	uint32 _ibBase;
	uint16 _ibPhase0;
	uint16 _ibPhase1;
	uint16 _ibNextAnim;   // next frame's index in the action (weapon overlay)
};

//! An immutable (by convention) snapshot of everything the game-map renderer
//! needs for one sim frame. Built during the sim phase (GameMapGump::
//! buildRenderSnapshot) and consumed read-only during paint, so the renderer
//! never dereferences a live Item.
struct RenderSnapshot {
	Common::Array<RenderItemSnapshot> _items;  // final draw set (already culled)

	Point3 _camPrev;    // camera world location at lerp factor 0
	Point3 _camNext;    // camera world location at lerp factor 256

	// Dragging overlay (mirrors GameMapGump's _displayDragging state).
	bool   _dragging;
	Point3 _dragPos;
	uint32 _dragShape;
	uint32 _dragFrame;
	uint32 _dragFlags;

	uint32 _frameNum;   // Kernel frame number this snapshot was built for
	bool   _valid;      // false until first build

	RenderSnapshot() : _camPrev(), _camNext(), _dragging(false), _dragPos(),
		_dragShape(0), _dragFrame(0), _dragFlags(0), _frameNum(0), _valid(false) {
	}

	void clear() {
		_items.clear();
		_dragging = false;
		_valid = false;
	}
};

} // End of namespace Ultima8
} // End of namespace Ultima

#endif
