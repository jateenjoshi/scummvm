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

#include "ultima/ultima8/usecode/necro_spells.h"

namespace Ultima {
namespace Ultima8 {

// Order here is the spell book's order, and is the bit index used for the
// persisted "learned" set -- do not reorder without a save-version bump.
const NecroSpellDef g_necroSpells[] = {
	{ "Death Speak",     0x586, 0x0080 },
	{ "Mask of Death",   0x586, 0x01AF },
	{ "Rock Flesh",      0x586, 0x02BF },
	{ "Summon Undead",   0x586, 0x0379 },
	{ "Open Ground",     0x586, 0x0AF8 },
	{ "Create Golem",    0x586, 0x0E57 },
	{ "Withstand Death", 0x586, 0x0FC9 },
	{ "Grant Peace",     0x586, 0x107D },
	{ "Call Quake",      0x586, 0x112D },
	{ "Meteor Shower",   0x585, 0x01CE },
};

const int g_numNecroSpells = 10;

int necroSpellForEffect(uint16 ucClass, uint16 offset) {
	for (int i = 0; i < g_numNecroSpells; ++i) {
		if (g_necroSpells[i]._effectClass == ucClass &&
		    g_necroSpells[i]._effectOffset == offset)
			return i;
	}
	return -1;
}

} // End of namespace Ultima8
} // End of namespace Ultima
