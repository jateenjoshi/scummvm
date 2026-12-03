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

#include "common/system.h"
#include "ultima/ultima8/world/actors/hit_feedback.h"

namespace Ultima {
namespace Ultima8 {

Common::Array<HitFeedback::Hit> HitFeedback::_hits;
uint32 HitFeedback::_count = 0;

void HitFeedback::add(uint16 objId, int damage, bool toAvatar) {
	static const int drift[] = {0, 12, -12, 6, -6};
	Hit h;
	h._objId = objId;
	h._damage = damage;
	h._toAvatar = toAvatar;
	h._start = g_system->getMillis();
	h._drift = drift[_count++ % 5];
	_hits.push_back(h);
}

const Common::Array<HitFeedback::Hit> &HitFeedback::live(uint32 now) {
	for (uint i = 0; i < _hits.size();) {
		if (now - _hits[i]._start > NUMBER_MS)
			_hits.remove_at(i);
		else
			i++;
	}
	return _hits;
}

} // End of namespace Ultima8
} // End of namespace Ultima
