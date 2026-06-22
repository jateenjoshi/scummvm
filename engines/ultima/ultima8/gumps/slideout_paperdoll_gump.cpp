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

#include "ultima/ultima8/gumps/slideout_paperdoll_gump.h"

#include "common/system.h"

namespace Ultima {
namespace Ultima8 {

DEFINE_RUNTIME_CLASSTYPE_CODE(SlideoutPaperdollGump)

SlideoutPaperdollGump::SlideoutPaperdollGump() : PaperdollGump() {
}

SlideoutPaperdollGump::SlideoutPaperdollGump(const Shape *shape, uint32 frameNum,
		uint16 owner, uint32 flags, int32 layer)
	: PaperdollGump(shape, frameNum, owner, flags, layer) {
}

SlideoutPaperdollGump::~SlideoutPaperdollGump() {
}

void SlideoutPaperdollGump::InitGump(Gump *newparent, bool take_focus) {
	PaperdollGump::InitGump(newparent, take_focus);

	if (_parent) {
		int onX, offX, anchorY;
		computeSlideGeometry(_parent->getDims(), _dims, true /* slide from left */,
		                     onX, offX, anchorY);
		_slide.config(onX, offX, anchorY);
		_slide.openNow(g_system->getMillis());
		_x = offX;
		_y = anchorY;
	}
}

void SlideoutPaperdollGump::startClose() {
	_slide.closeNow(g_system->getMillis());
}

void SlideoutPaperdollGump::run() {
	// Finish closing once fully slid off screen.
	if (_slide._closing && _slide.finished(g_system->getMillis())) {
		Close();
		return;
	}

	PaperdollGump::run();
}

void SlideoutPaperdollGump::GetItemLocation(int32 /*lerp_factor*/) {
	// Screen-anchored slide position rather than item-relative positioning.
	_ix = 0;
	_iy = 0;
	_x = _slide.curX(g_system->getMillis());
	_y = _slide._anchorY;
}

} // End of namespace Ultima8
} // End of namespace Ultima
