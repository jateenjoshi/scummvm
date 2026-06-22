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

#ifndef ULTIMA8_GUMPS_SLIDEOUT_ANIM_H
#define ULTIMA8_GUMPS_SLIDEOUT_ANIM_H

#include "common/rect.h"

namespace Ultima {
namespace Ultima8 {

// Shared slide-out animation state for the Diablo-style inventory panels.
// A panel is a normal gump whose parent-space _x is driven by this helper so it
// glides in from / out to a screen edge over a fixed duration. Kept frame-rate
// independent (time-based) so it stays smooth at the uncapped paint rate.
struct SlideAnim {
	int _onX = 0;        //!< parent-space _x with the panel fully on screen
	int _offX = 0;       //!< parent-space _x with the panel fully off screen
	int _anchorY = 0;    //!< parent-space _y (vertically centred)
	int _fromX = 0;
	int _toX = 0;
	uint32 _startMs = 0;
	uint32 _durationMs = 150;
	bool _closing = false;

	void config(int onX, int offX, int anchorY) {
		_onX = onX;
		_offX = offX;
		_anchorY = anchorY;
	}

	void openNow(uint32 nowMs) {
		_fromX = _offX;
		_toX = _onX;
		_startMs = nowMs;
		_closing = false;
	}

	void closeNow(uint32 nowMs) {
		_fromX = curX(nowMs); // start from wherever we are now
		_toX = _offX;
		_startMs = nowMs;
		_closing = true;
	}

	int curX(uint32 nowMs) const {
		uint32 elapsed = nowMs - _startMs;
		if (elapsed >= _durationMs)
			return _toX;
		double t = (double)elapsed / (double)_durationMs;
		return _fromX + (int)((_toX - _fromX) * t);
	}

	bool finished(uint32 nowMs) const {
		return (nowMs - _startMs) >= _durationMs;
	}
};

// Compute the on-screen / off-screen _x and the vertically-centred _y for a
// panel of the given local dims inside the given parent (desktop) rect.
// fromLeft anchors flush to the left edge (slides off to the left); otherwise
// flush to the right edge (slides off to the right). Accounts for the shape's
// draw offset stored in dims.left/top.
inline void computeSlideGeometry(const Common::Rect32 &parentDims,
                                 const Common::Rect32 &dims, bool fromLeft,
                                 int &onX, int &offX, int &anchorY) {
	const int w = dims.width();
	const int h = dims.height();
	if (fromLeft) {
		onX = parentDims.left - dims.left;
		offX = onX - w;
	} else {
		onX = parentDims.left + parentDims.width() - dims.left - w;
		offX = parentDims.left + parentDims.width() - dims.left;
	}
	anchorY = parentDims.top + (parentDims.height() - h) / 2 - dims.top;
}

} // End of namespace Ultima8
} // End of namespace Ultima

#endif
