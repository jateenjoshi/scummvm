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

#ifndef WORLD_ACTORS_CLICKATTACKPROCESS_H
#define WORLD_ACTORS_CLICKATTACKPROCESS_H

#include "ultima/ultima8/kernel/process.h"

namespace Ultima {
namespace Ultima8 {

class Actor;

//! Swings at a pre-resolved target. Chained after a PathfinderProcess via
//! waitFor so that a left-click in combat mode walks the avatar to the
//! target and then attacks. After the first swing (the initial click),
//! the process continues to swing each iteration as long as the left
//! mouse button remains held and the target is still valid.
class ClickAttackProcess : public Process {
public:
	ClickAttackProcess();
	ClickAttackProcess(Actor *avatar, ObjId target);

	ENABLE_RUNTIME_CLASSTYPE()

	void run() override;

	bool loadData(Common::ReadStream *rs, uint32 version);
	void saveData(Common::WriteStream *ws) override;

	static const uint16 CLICK_ATTACK_PROC_TYPE = 0x1001;

private:
	ObjId _target;
	bool _firstSwing;
};

} // End of namespace Ultima8
} // End of namespace Ultima

#endif
