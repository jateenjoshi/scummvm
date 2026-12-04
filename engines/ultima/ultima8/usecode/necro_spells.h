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

#ifndef ULTIMA8_USECODE_NECROSPELLS_H
#define ULTIMA8_USECODE_NECROSPELLS_H

#include "common/scummsys.h"

namespace Ultima {
namespace Ultima8 {

/**
 * The U8 Necromancy ("Earth") spell book. Each spell is identified by the exact
 * name the in-game spell book uses (which is also the key used to free-cast it
 * by replaying the cheat menu) and the usecode effect routine it runs. Casting a
 * spell -- by reagents or via the cheat menu -- executes that shared effect
 * routine, so seeing it run is how we detect a spell has been "constructed".
 * (Effect class/offset captured by usecode tracing; tied to the U8 game data.)
 */
enum SpellSchool {
	kSchoolNecromancy, kSchoolTheurgy, kSchoolSorcery, kSchoolThaumaturgy, kNumSpellSchools
};

struct NecroSpellDef {
	const char *_name;     //!< spell-book name
	uint8 _school;         //!< SpellSchool
	uint16 _effectClass;   //!< usecode class of the spell's effect routine
	uint16 _effectOffset;  //!< entry offset of the effect routine in that class
	uint8 _argBytes;       //!< argument bytes the spell book passes to it
	uint8 _args[5];
};

//! All spells (despite the name): the 10 Necromancy spells first, then Theurgy,
//! Sorcery and Thaumaturgy.
extern const NecroSpellDef g_necroSpells[];
extern const int g_numNecroSpells;
static const int kNumNecromancySpells = 10;
extern const char *const g_spellSchoolNames[kNumSpellSchools];

/**
 * If (ucClass, offset) is the entry point of a Necromancy spell effect routine,
 * return that spell's index in g_necroSpells; otherwise -1.
 */
int necroSpellForEffect(uint16 ucClass, uint16 offset);

} // End of namespace Ultima8
} // End of namespace Ultima

#endif
