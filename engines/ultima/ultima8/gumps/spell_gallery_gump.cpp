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

#include "ultima/ultima8/gumps/spell_gallery_gump.h"

#include "ultima/ultima8/ultima8.h"
#include "ultima/ultima8/kernel/mouse.h"
#include "ultima/ultima8/usecode/necro_spells.h"
#include "ultima/ultima8/gfx/render_surface.h"
#include "ultima/ultima8/gfx/texture.h"
#include "ultima/ultima8/gfx/fonts/font.h"
#include "ultima/ultima8/gfx/fonts/font_manager.h"
#include "ultima/ultima8/gfx/fonts/rendered_text.h"

namespace Ultima {
namespace Ultima8 {

DEFINE_RUNTIME_CLASSTYPE_CODE(SpellGalleryGump)

// U8 game font 6 is the readable avatar/conversation font (also used by the
// credits). Font 9 renders as garbled glyphs, so use 6 for the gallery.
static const int kFontNum = 6;

SpellGalleryGump::SpellGalleryGump()
	: Gump(0, 0, 0, 0, 0, FLAG_DONT_SAVE, LAYER_NORMAL), _selected(-1),
	  _cellW(150), _cellH(20), _pad(8), _headerH(40), _fontH(10), _baseline(8),
	  _title(nullptr) {
	for (int i = 0; i < 48; ++i)
		_names[i] = nullptr;
	for (int c = 0; c < COLS; ++c) {
		_heads[c] = nullptr;
		for (int r = 0; r < ROWS; ++r)
			_cell[c][r] = -1;
	}
	int filled[COLS] = {};
	for (int i = 0; i < g_numNecroSpells; ++i) {
		const int c = g_necroSpells[i]._school;
		if (c < COLS && filled[c] < ROWS)
			_cell[c][filled[c]++] = i;
	}
}

SpellGalleryGump::~SpellGalleryGump() {
	delete _title;
	for (int i = 0; i < 48; ++i)
		delete _names[i];
	for (int c = 0; c < COLS; ++c)
		delete _heads[c];
}

void SpellGalleryGump::InitGump(Gump *newparent, bool take_focus) {
	Gump::InitGump(newparent, take_focus);

	// Reflect any spells constructed (focus items) since we last looked.
	Ultima8Engine::get_instance()->scanNecroFoci();

	Font *font = FontManager::get_instance()->getGameFont(kFontNum, true);
	if (font) {
		_fontH = font->getHeight();
		_baseline = font->getBaseline();
	}
	// Rows sized from the font: title row, school-name row, divider, then cells.
	_cellH = _fontH + 8;
	_headerH = 2 * (_fontH + 6) + 4;

	const int w = COLS * _cellW + 2 * _pad;
	const int h = _headerH + ROWS * _cellH + 2 * _pad;
	_dims = Common::Rect32(0, 0, w, h);

	if (font) {
		unsigned int rem;
		_title = font->renderText("Spells", rem);
		for (int i = 0; i < g_numNecroSpells && i < 48; ++i)
			_names[i] = font->renderText(g_necroSpells[i]._name, rem);
		for (int c = 0; c < COLS; ++c)
			_heads[c] = font->renderText(g_spellSchoolNames[c], rem);
	}

	// Centre on screen.
	setRelativePosition(CENTER);
}

int SpellGalleryGump::spellAtPoint(int32 mx, int32 my) const {
	int32 gx = mx, gy = my;
	// const_cast: ParentToGump is non-const but logically pure here.
	const_cast<SpellGalleryGump *>(this)->ParentToGump(gx, gy);

	const int gridTop = _pad + _headerH;
	if (gx < _pad || gy < gridTop)
		return -1;
	int col = (gx - _pad) / _cellW;
	int row = (gy - gridTop) / _cellH;
	if (col < 0 || col >= COLS || row < 0 || row >= ROWS)
		return -1;
	return _cell[col][row];
}

uint16 SpellGalleryGump::TraceObjId(int32 mx, int32 my) {
	if (PointOnGump(mx, my))
		return getObjId();
	return 0;
}

Gump *SpellGalleryGump::onMouseDown(int button, int32 mx, int32 my) {
	if (button == Mouse::BUTTON_LEFT) {
		int s = spellAtPoint(mx, my);
		if (s >= 0 && Ultima8Engine::get_instance()->isNecroSpellLearned(s))
			_selected = s;
		return this;
	}
	return nullptr;
}

void SpellGalleryGump::PaintThis(RenderSurface *surf, int32 /*lerp*/, bool /*scaled*/) {
	Ultima8Engine *eng = Ultima8Engine::get_instance();

	const int w = _dims.width(), h = _dims.height();

	// Panel background + border.
	surf->fillBlended(TEX32_PACK_RGBA(0x10, 0x08, 0x14, 0xE0), Common::Rect32(0, 0, w, h));
	const uint32 border = TEX32_PACK_RGB(0x9A, 0x70, 0xB0);
	surf->drawLine32(border, 0, 0, w - 1, 0);
	surf->drawLine32(border, 0, h - 1, w - 1, h - 1);
	surf->drawLine32(border, 0, 0, 0, h - 1);
	surf->drawLine32(border, w - 1, 0, w - 1, h - 1);

	if (_title)
		_title->draw(surf, _pad + 4, _pad + 3 + _baseline);

	const int gridTop = _pad + _headerH;
	Font *font = FontManager::get_instance()->getGameFont(kFontNum, true);
	unsigned int rem;

	for (int col = 0; col < COLS; ++col) {
		if (_heads[col])
			_heads[col]->draw(surf, _pad + col * _cellW + 4, _pad + (_fontH + 6) + 3 + _baseline);
	}
	surf->drawLine32(TEX32_PACK_RGB(0x6A, 0x50, 0x80), _pad, gridTop - 3, w - _pad - 1, gridTop - 3);
	const int textDy = (_cellH - _fontH) / 2 + _baseline; // centre a line of text in a cell
	const int cellIn = _cellW - 12;                          // cell width minus the gap between columns

	for (int col = 0; col < COLS; ++col)
	for (int row = 0; row < ROWS; ++row) {
		const int i = _cell[col][row];
		if (i < 0)
			continue;
		const int cx = _pad + col * _cellW;
		const int cy = gridTop + row * _cellH;
		const bool learned = eng->isNecroSpellLearned(i);

		// Selection highlight.
		if (i == _selected)
			surf->fillBlended(TEX32_PACK_RGBA(0x80, 0x60, 0xA0, 0x80),
			                  Common::Rect32(cx + 1, cy + 1, cx + cellIn, cy + _cellH - 1));

		if (_names[i])
			_names[i]->draw(surf, cx + 4, cy + textDy);

		// Assigned hotkey label ("F1".."F12"), right-aligned in the cell.
		for (int fk = 0; fk < 12; ++fk) {
			if (eng->necroHotkeySpell(fk) != i)
				continue;
			if (font) {
				RenderedText *t = font->renderText(Common::String::format("F%d", fk + 1), rem);
				int tw, th;
				t->getSize(tw, th);
				t->draw(surf, cx + cellIn - tw - 4, cy + textDy);
				delete t;
			}
			break;
		}

		// Grey out unlearned spells with a dark translucent overlay.
		if (!learned)
			surf->fillBlended(TEX32_PACK_RGBA(0x00, 0x00, 0x00, 0xB0),
			                  Common::Rect32(cx + 1, cy + 1, cx + cellIn, cy + _cellH - 1));
	}
}

} // End of namespace Ultima8
} // End of namespace Ultima
