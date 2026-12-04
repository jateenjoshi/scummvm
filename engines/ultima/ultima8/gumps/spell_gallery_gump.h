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

#ifndef ULTIMA8_GUMPS_SPELLGALLERYGUMP_H
#define ULTIMA8_GUMPS_SPELLGALLERYGUMP_H

#include "ultima/ultima8/gumps/gump.h"
#include "ultima/ultima8/usecode/necro_spells.h"
#include "ultima/ultima8/misc/classtype.h"

namespace Ultima {
namespace Ultima8 {

class RenderedText;

/**
 * Diablo-style spell gallery: one column per school (Necromancy, Theurgy,
 * Sorcery, Thaumaturgy) listing its spells.
 * Spells the avatar has constructed are lit; the rest are greyed out. Click a
 * learned spell to select it, then press F1-F12 to bind that spell to a hotkey
 * (handled by the engine's action dispatch while this gump is open). Pressing a
 * bound hotkey while the gallery is closed free-casts the spell.
 */
class SpellGalleryGump : public Gump {
public:
	ENABLE_RUNTIME_CLASSTYPE()

	SpellGalleryGump();
	~SpellGalleryGump() override;

	void InitGump(Gump *newparent, bool take_focus = true) override;
	void PaintThis(RenderSurface *surf, int32 lerp_factor, bool scaled) override;
	uint16 TraceObjId(int32 mx, int32 my) override;
	Gump *onMouseDown(int button, int32 mx, int32 my) override;

	//! Index of the currently selected (learned) spell, or -1.
	int selectedSpell() const { return _selected; }
	void setSelectedSpell(int s) { _selected = s; }

	// Layout.
	static const int COLS = kNumSpellSchools;
	static const int ROWS = 12; // most spells in one school (Sorcery)

private:
	//! Map a parent-relative point to a spell index, or -1.
	int spellAtPoint(int32 mx, int32 my) const;

	int _selected;
	int _cellW, _cellH, _pad, _headerH;
	int _fontH, _baseline; //!< text is drawn with its baseline at the given y
	//! Spell index in each cell (column = school, row = order in it), -1 = empty.
	int _cell[COLS][ROWS];
	RenderedText *_names[48];
	RenderedText *_heads[COLS];
	RenderedText *_title;
};

} // End of namespace Ultima8
} // End of namespace Ultima

#endif
