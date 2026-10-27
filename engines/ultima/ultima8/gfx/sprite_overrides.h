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

#ifndef ULTIMA8_GFX_SPRITEOVERRIDES_H
#define ULTIMA8_GFX_SPRITEOVERRIDES_H

#include "common/hashmap.h"
#include "common/stream.h"

namespace Ultima {
namespace Ultima8 {

class ShapeFrame;

/**
 * Replacement art for individual frames of the main shapes (e.g. the Avatar
 * re-rendered from a 3D model), loaded from an optional sidecar file. While
 * switched on, Shape::getFrame() returns the replacement instead of the
 * original frame; the original game data is untouched.
 *
 * File format (little endian):
 *   "U8SO" | uint16 version (1) | uint32 count
 *   per frame: uint16 shape, uint16 frame | int16 w, h, xoff, yoff |
 *              uint8 keycolor | w*h palette indices
 */
class SpriteOverrides {
public:
	//! Load the sidecar file; returns false (and stays empty) if absent/bad.
	static bool load(Common::SeekableReadStream &rs);
	static void clear();

	static bool isEnabled() { return _enabled && _data; }
	static bool isSwitchedOn() { return _enabled; }
	static void setEnabled(bool enabled) { _enabled = enabled; }
	static bool isLoaded() { return _data != nullptr; }

	//! Does any replacement exist for this shape (and is it switched on)?
	static bool hasShape(uint32 shape);

	//! The replacement for this frame, or nullptr.
	static const ShapeFrame *getFrame(uint32 shape, uint32 frame);

private:
	struct Data {
		Common::HashMap<uint32, ShapeFrame *> _frames;   // (shape << 16 | frame)
		Common::HashMap<uint32, bool> _shapes;
		~Data();
	};

	static Data *_data;   // null until a file loads
	static bool _enabled;
};

} // End of namespace Ultima8
} // End of namespace Ultima

#endif
