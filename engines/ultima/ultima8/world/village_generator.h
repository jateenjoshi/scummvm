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

#ifndef ULTIMA8_WORLD_VILLAGE_GENERATOR_H
#define ULTIMA8_WORLD_VILLAGE_GENERATOR_H

#include "ultima/ultima8/world/cave_generator.h"

namespace Ultima {
namespace Ultima8 {

//! Procedural villages built from West Tenebrae's pieces: a main road
//! wandering across in straight runs with bends, side roads branching off it
//! (sometimes joined by a lane), a market square with a well or statue, and
//! buildings lining the roads on every side - homes, farms with fenced fields,
//! a tavern, shops, a smithy, a weaver - each made of one or two blocks with a
//! hip roof per block, split into rooms by inner walls and doors, every room
//! furnished for its use. Villagers hatch from monster eggs; the main road runs
//! out through the woods at both ends (marker eggs, quality 0xF4: the ways
//! out; 0xF5: where the Avatar arrives). A port of u8-procgen/village.py and
//! building.py.
class VillageGenerator {
public:
	VillageGenerator(uint32 seed, int width = 64, int height = 48);
	bool generate(CaveLevel &level);

private:
	uint32 _seed;
	int _tw, _th;
};

} // End of namespace Ultima8
} // End of namespace Ultima

#endif
