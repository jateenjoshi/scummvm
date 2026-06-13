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

#include "ultima/ultima8/world/actors/click_attack_process.h"
#include "ultima/ultima8/world/actors/actor.h"
#include "ultima/ultima8/world/actors/animation.h"
#include "ultima/ultima8/world/get_object.h"
#include "ultima/ultima8/kernel/mouse.h"

namespace Ultima {
namespace Ultima8 {

DEFINE_RUNTIME_CLASSTYPE_CODE(ClickAttackProcess)

ClickAttackProcess::ClickAttackProcess() : Process(), _target(0), _firstSwing(true) {
	_type = CLICK_ATTACK_PROC_TYPE;
}

ClickAttackProcess::ClickAttackProcess(Actor *avatar, ObjId target)
	: _target(target), _firstSwing(true) {
	assert(avatar);
	_itemNum = avatar->getObjId();
	_type = CLICK_ATTACK_PROC_TYPE;
}

void ClickAttackProcess::run() {
	Actor *avatar = getActor(_itemNum);
	if (!avatar || avatar->isDead() || !avatar->isInCombat()) {
		// Avatar gone, dead, or combat ('c') released — stop swinging.
		terminate();
		return;
	}

	Actor *target = getActor(_target);
	if (!target || target->isDead() ||
		!target->hasFlags(Item::FLG_FASTAREA)) {
		// Target gone or out of the fast area — nothing to swing at.
		terminate();
		return;
	}

	// The initial swing is always granted — that's the click the user just
	// made. Subsequent swings only continue while the left button is held.
	if (!_firstSwing) {
		Mouse *mouse = Mouse::get_instance();
		if (!mouse->isMouseDownEvent(Mouse::BUTTON_LEFT)) {
			terminate();
			return;
		}
	}
	_firstSwing = false;

	Direction dir = avatar->getDirToItemCentre(*target);
	ProcId swing = avatar->doAnim(Animation::attack, dir);
	if (!swing) {
		// Couldn't start a swing this tick — bail out rather than spin.
		terminate();
		return;
	}
	waitFor(swing);
}

void ClickAttackProcess::saveData(Common::WriteStream *ws) {
	Process::saveData(ws);
	ws->writeUint16LE(_target);
	ws->writeByte(_firstSwing ? 1 : 0);
}

bool ClickAttackProcess::loadData(Common::ReadStream *rs, uint32 version) {
	if (!Process::loadData(rs, version))
		return false;

	_target = rs->readUint16LE();
	_firstSwing = (rs->readByte() != 0);
	return true;
}

} // End of namespace Ultima8
} // End of namespace Ultima
