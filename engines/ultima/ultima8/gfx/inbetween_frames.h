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

#ifndef ULTIMA8_GFX_INBETWEENFRAMES_H
#define ULTIMA8_GFX_INBETWEENFRAMES_H

#include "common/array.h"
#include "common/hashmap.h"
#include "common/stream.h"

namespace Ultima {
namespace Ultima8 {

class ShapeFrame;

/**
 * Generated in-between frames for actor animations (e.g. the Avatar's walk),
 * loaded from an optional sidecar file. They are never stored on items: the
 * renderer swaps one in for drawing only, picked by how far the actor's
 * ActorAnimProcess is between two frames. Original game data is untouched.
 *
 * The frames are reachable through Shape::getFrame() with frame ids starting
 * at FRAME_BASE, so the painters, sorter and hit-testing need no changes.
 *
 * File format (little endian):
 *   "U8IB" | uint16 version (1) | uint16 steps | uint32 pairCount
 *   per pair: uint16 shape, uint16 frameA, uint16 frameB, then steps-1 frames
 *     (t = 1/steps .. (steps-1)/steps), each:
 *     int16 w, h, xoff, yoff | uint8 keycolor | w*h palette indices
 */
class InbetweenFrames {
public:
	static const uint32 FRAME_BASE = 0x40000000;
	//! Frame ids of the second set (in-betweens of SpriteOverrides art) start here.
	static const uint32 OVERRIDE_BASE = 0x50000000;

	//! Load the sidecar file; returns false (and stays empty) if absent/bad.
	static bool load(Common::SeekableReadStream &rs);
	//! Load the optional second set, made from the replacement frames of
	//! SpriteOverrides (same file format, same steps). findPair() uses it for
	//! frames that are currently replaced, the main set for everything else.
	static bool loadOverrides(Common::SeekableReadStream &rs);
	static void clear();

	static bool isEnabled() { return _enabled && _data; }
	static bool isSwitchedOn() { return _enabled; }
	static void setEnabled(bool enabled) { _enabled = enabled; }
	static bool isLoaded() { return _data != nullptr || _ovr != nullptr; }

	//! Number of sub-steps per source frame (in-betweens per pair + 1).
	static uint32 getSteps() { return _data ? _data->_steps : _ovr ? _ovr->_steps : 0; }

	//! Does any pair exist for this shape? Cheap pre-check.
	static bool hasShape(uint32 shape);

	//! Frame id of the first in-between for frameA -> frameB (the rest follow
	//! consecutively), or 0 if there is none. Uses the override set when
	//! frameA is currently replaced by SpriteOverrides.
	static uint32 findPair(uint32 shape, uint32 frameA, uint32 frameB);

	//! Resolve a frame id handed out by findPair (nullptr if not ours).
	static const ShapeFrame *getFrame(uint32 shape, uint32 frameId);

private:
	struct Entry {
		uint32 _shape;
		ShapeFrame *_frame;
	};

	struct Data {
		Common::Array<Entry> _frames;
		Common::HashMap<uint64, uint32> _pairs;   // key -> index of first frame
		Common::HashMap<uint32, bool> _shapes;
		uint32 _steps;
		~Data();
	};

	static Data *loadData(Common::SeekableReadStream &rs);

	static Data *_data;   // null until a file loads
	static Data *_ovr;    // in-betweens of replacement art (optional)
	static bool _enabled;
};

} // End of namespace Ultima8
} // End of namespace Ultima

#endif
