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

#include "common/util.h"
#include "ultima/ultima8/usecode/necro_spells.h"

namespace Ultima {
namespace Ultima8 {

// Order here is the spell book's order, and is the bit index used for the
// persisted "learned" set -- do not reorder without a save-version bump.
// Necromancy comes first, in its spell book's order: its index is the bit used for
// the persisted "learned" set and the value saved for F-key bindings, so do not
// reorder. The other schools follow (appended 2026-12, so older saves still match).
// Effect routines and arguments were captured from the game's own (cheat) spell
// book, which spawns <class>:<offset> with the Avatar as "this" and these bytes.
const NecroSpellDef g_necroSpells[] = {
	{ "Death Speak",       kSchoolNecromancy,  0x586, 0x0080, 2, { 0x00, 0x00, 0x00, 0x00, 0x00 } },
	{ "Mask of Death",     kSchoolNecromancy,  0x586, 0x01AF, 0, { 0x00, 0x00, 0x00, 0x00, 0x00 } },
	{ "Rock Flesh",        kSchoolNecromancy,  0x586, 0x02BF, 0, { 0x00, 0x00, 0x00, 0x00, 0x00 } },
	{ "Summon Undead",     kSchoolNecromancy,  0x586, 0x0379, 5, { 0x00, 0x00, 0x00, 0x00, 0x00 } },
	{ "Open Ground",       kSchoolNecromancy,  0x586, 0x0AF8, 0, { 0x00, 0x00, 0x00, 0x00, 0x00 } },
	{ "Create Golem",      kSchoolNecromancy,  0x586, 0x0E57, 2, { 0x00, 0x00, 0x00, 0x00, 0x00 } },
	{ "Withstand Death",   kSchoolNecromancy,  0x586, 0x0FC9, 0, { 0x00, 0x00, 0x00, 0x00, 0x00 } },
	{ "Grant Peace",       kSchoolNecromancy,  0x586, 0x107D, 0, { 0x00, 0x00, 0x00, 0x00, 0x00 } },
	{ "Call Quake",        kSchoolNecromancy,  0x586, 0x112D, 2, { 0x0A, 0x00, 0x00, 0x00, 0x00 } },
	{ "Meteor Shower",     kSchoolNecromancy,  0x585, 0x01CE, 0, { 0x00, 0x00, 0x00, 0x00, 0x00 } },
	{ "Divination",        kSchoolTheurgy,     0x596, 0x0080, 0, { 0x00, 0x00, 0x00, 0x00, 0x00 } },
	{ "Healing Touch",     kSchoolTheurgy,     0x596, 0x0B38, 2, { 0x01, 0x00, 0x00, 0x00, 0x00 } },
	{ "Aerial Servant",    kSchoolTheurgy,     0x596, 0x1093, 0, { 0x00, 0x00, 0x00, 0x00, 0x00 } },
	{ "Restoration",       kSchoolTheurgy,     0x596, 0x1CD0, 2, { 0x01, 0x00, 0x00, 0x00, 0x00 } },
	{ "Fade From Sight",   kSchoolTheurgy,     0x596, 0x2327, 0, { 0x00, 0x00, 0x00, 0x00, 0x00 } },
	{ "Air Walk",          kSchoolTheurgy,     0x596, 0x25AA, 0, { 0x00, 0x00, 0x00, 0x00, 0x00 } },
	{ "Hear Truth",        kSchoolTheurgy,     0x596, 0x2A7D, 0, { 0x00, 0x00, 0x00, 0x00, 0x00 } },
	{ "Intervention",      kSchoolTheurgy,     0x596, 0x2C59, 0, { 0x00, 0x00, 0x00, 0x00, 0x00 } },
	{ "Reveal",            kSchoolTheurgy,     0x596, 0x2E3F, 0, { 0x00, 0x00, 0x00, 0x00, 0x00 } },
	{ "Flame Bolt",        kSchoolSorcery,     0x583, 0x110F, 2, { 0x00, 0x00, 0x00, 0x00, 0x00 } },
	{ "Create Fire",       kSchoolSorcery,     0x583, 0x195D, 2, { 0x00, 0x00, 0x00, 0x00, 0x00 } },
	{ "Explosion",         kSchoolSorcery,     0x583, 0x1AFE, 2, { 0x00, 0x00, 0x00, 0x00, 0x00 } },
	{ "Summon Daemon",     kSchoolSorcery,     0x589, 0x0080, 2, { 0x00, 0x00, 0x00, 0x00, 0x00 } },
	{ "Banish Daemon",     kSchoolSorcery,     0x589, 0x0AD8, 2, { 0x00, 0x00, 0x00, 0x00, 0x00 } },
	{ "Conflagration",     kSchoolSorcery,     0x589, 0x122E, 0, { 0x00, 0x00, 0x00, 0x00, 0x00 } },
	{ "Endure Heat",       kSchoolSorcery,     0x583, 0x177A, 0, { 0x00, 0x00, 0x00, 0x00, 0x00 } },
	{ "Fire Shield",       kSchoolSorcery,     0x583, 0x12DF, 0, { 0x00, 0x00, 0x00, 0x00, 0x00 } },
	{ "Armor Of Flames",   kSchoolSorcery,     0x583, 0x1CEB, 0, { 0x00, 0x00, 0x00, 0x00, 0x00 } },
	{ "Ignite",            kSchoolSorcery,     0x583, 0x059A, 2, { 0x00, 0x00, 0x00, 0x00, 0x00 } },
	{ "Extinguish",        kSchoolSorcery,     0x583, 0x0AF5, 2, { 0x00, 0x00, 0x00, 0x00, 0x00 } },
	{ "Flash",             kSchoolSorcery,     0x583, 0x0E47, 5, { 0x00, 0x00, 0x00, 0x00, 0x00 } },
	{ "Confusion Blast",   kSchoolThaumaturgy, 0x585, 0x0080, 2, { 0x00, 0x00, 0x00, 0x00, 0x00 } },
	{ "Summon Creature",   kSchoolThaumaturgy, 0x585, 0x0225, 5, { 0x00, 0x00, 0x00, 0x00, 0x00 } },
	{ "Death Blast",       kSchoolThaumaturgy, 0x585, 0x0C2D, 2, { 0x00, 0x00, 0x00, 0x00, 0x00 } },
	{ "Call Destruction",  kSchoolThaumaturgy, 0x585, 0x078C, 0, { 0x00, 0x00, 0x00, 0x00, 0x00 } },
	{ "Etherial Travel",   kSchoolThaumaturgy, 0x585, 0x0821, 0, { 0x00, 0x00, 0x00, 0x00, 0x00 } },
	{ "Devastation",       kSchoolThaumaturgy, 0x585, 0x09DD, 0, { 0x00, 0x00, 0x00, 0x00, 0x00 } },
};

const int g_numNecroSpells = ARRAYSIZE(g_necroSpells);

const char *const g_spellSchoolNames[kNumSpellSchools] = {
	"Necromancy", "Theurgy", "Sorcery", "Thaumaturgy"
};

int necroSpellForEffect(uint16 ucClass, uint16 offset) {
	// Learning is only tracked for Necromancy so far.
	for (int i = 0; i < kNumNecromancySpells; ++i) {
		if (g_necroSpells[i]._effectClass == ucClass &&
		    g_necroSpells[i]._effectOffset == offset)
			return i;
	}
	return -1;
}

} // End of namespace Ultima8
} // End of namespace Ultima
