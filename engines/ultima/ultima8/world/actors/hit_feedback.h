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

#ifndef ULTIMA8_WORLD_ACTORS_HITFEEDBACK_H
#define ULTIMA8_WORLD_ACTORS_HITFEEDBACK_H

#include "common/array.h"
#include "common/scummsys.h"

namespace Ultima {
namespace Ultima8 {

/**
 * Recent hits, for on-screen feedback: the struck actor flashes white for a
 * moment and the damage floats up above it as a number. Runtime only.
 */
class HitFeedback {
public:
	struct Hit {
		uint16 _objId;
		int _damage;
		bool _toAvatar;
		uint32 _start;     // ms
		int _drift;        // sideways pixels, so repeated hits don't stack
	};

	static const uint32 FLASH_MS = 150;
	static const uint32 NUMBER_MS = 900;

	static void add(uint16 objId, int damage, bool toAvatar);
	//! Drop expired hits; returns the live ones.
	static const Common::Array<Hit> &live(uint32 now);

private:
	static Common::Array<Hit> _hits;
	static uint32 _count;
};

} // End of namespace Ultima8
} // End of namespace Ultima

#endif
