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

#ifndef ULTIMA8_GUMPS_MINIMAPGUMP_H
#define ULTIMA8_GUMPS_MINIMAPGUMP_H

#include "ultima/ultima8/gumps/resizable_gump.h"
#include "ultima/ultima8/misc/classtype.h"

namespace Common {
class Path;
}

namespace Ultima {
namespace Ultima8 {

class MiniMap;

class MiniMapGump : public ResizableGump {
private:
	Common::HashMap<uint32, MiniMap *> _minimaps;
	int32 _ax, _ay;
	// Generated dungeon levels share one map slot: each level's explored area
	// is kept here (by level) while another level occupies the slot.
	Common::HashMap<int, MiniMap *> _levelMaps;

public:
	ENABLE_RUNTIME_CLASSTYPE()

	MiniMapGump();
	MiniMapGump(int x, int y);
	~MiniMapGump() override;

	void run() override;

	void generate();

	//! The explored-area map for the current game map (created if needed), and
	//! the Avatar's cell in it - for the Diablo-style automap overlay.
	MiniMap *currentMiniMap();
	Common::Point avatarCell() const { return Common::Point(_ax, _ay); }
	void clear();
	//! A generated level replaces mapNum's contents: keep the explored area of
	//! level 'from' (0: discard it) and bring back level 'to's (0 or unseen: blank).
	void switchLevel(uint32 mapNum, int from, int to);
	//! Forget the kept levels (a new set of generated levels)
	void clearLevels();
	//! The kept levels' explored areas, for saved games (mapNum: their map slot)
	void saveLevels(Common::WriteStream *ws) const;
	bool loadLevels(Common::ReadStream *rs, uint32 version, uint32 mapNum);
	bool dump(const Common::Path &filename) const;

	void        PaintThis(RenderSurface *surf, int32 lerp_factor, bool scaled) override;
	uint16      TraceObjId(int32 mx, int32 my) override;

	Gump *onMouseDown(int button, int32 mx, int32 my) override;
	void onMouseDouble(int button, int32 mx, int32 my) override;

	bool loadData(Common::ReadStream *rs, uint32 version);
	void saveData(Common::WriteStream *ws) override;
};

} // End of namespace Ultima8
} // End of namespace Ultima

#endif
