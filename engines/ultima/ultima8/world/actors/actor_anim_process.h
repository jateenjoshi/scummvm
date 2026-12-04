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

#ifndef WORLD_ACTORS_ACTORANIMPROCESS_H
#define WORLD_ACTORS_ACTORANIMPROCESS_H

#include "ultima/ultima8/kernel/process.h"
#include "ultima/ultima8/misc/direction.h"
#include "ultima/ultima8/world/actors/animation.h"

namespace Ultima {
namespace Ultima8 {

class Actor;
class AnimAction;
struct AnimFrame;
class AnimationTracker;
class Item;

class ActorAnimProcess : public Process {
public:
	ActorAnimProcess();
	ActorAnimProcess(Actor *actor, Animation::Sequence action, Direction dir,
	                 uint32 steps = 0);

	ENABLE_RUNTIME_CLASSTYPE()

	static const uint16 ACTOR_ANIM_PROC_TYPE = 0x00F0;

	void run() override;

	//! Diablo-style quick casting: the Avatar's spell-casting animations
	//! (cast1-cast5) play this many times faster. Spell scripts wait on these
	//! animations, so this is most of a spell's wind-up.
	static const int AVATAR_CAST_SPEED = 5;
	//! Until this time (ms) the Avatar's turn-to-face (stand) animations are sped
	//! up the same way: set briefly when a spell is cast from a hotkey.
	static uint32 _avatarQuickTurnUntil;
	//! The latest hotkey-cast spell script, and whether it has launched its
	//! projectile yet (it waits on it). After that, the cast animations it asks
	//! the Avatar to play are its wind-down, and are skipped.
	static ProcId _castPid;
	static bool _castFired;
	static const uint16 PROJECTILE_PROC_TYPE = 0x220;

	void terminate() override;

	Common::String dumpInfo() const override;

	Animation::Sequence getAction() const {
		return _action;
	}

	//! Where this animation is between two frames, for drawing generated
	//! in-between frames. On success: the shape frame being shown (cur), the
	//! one the next step will show (next), whether both are mirrored, and how
	//! far through the current frame's hold we are as step/steps, measured at
	//! the start of the paint interval that follows this sim frame.
	//! nextAnimIndex receives the next frame's index within the action.
	bool getInbetweenState(uint32 &cur, uint32 &next, bool &flipped,
	                       int &step, int &steps, uint32 &nextAnimIndex) const;

	bool loadData(Common::ReadStream *rs, uint32 version);
	void saveData(Common::WriteStream *ws) override;

protected:
	virtual bool init();

	//! perform special action for an animation
	void doSpecial();

	//! perform special action when hitting an opponent
	void doHitSpecial(Item *hit);

	//! Fire weapon
	void doFireWeaponCru(Actor *actor, const AnimFrame *frame);

	Animation::Sequence _action;
	Direction _dir;
	uint32 _steps;

	AnimationTracker *_tracker;
	int _repeatCounter;
	uint32 _currentStep;

	bool _firstFrame;

	bool _animAborted;

	bool _attackedSomething; // attacked and hit something with this animation

	//! Interpolate position on repeated frames
	bool _interpolate;

	void runStep();
};

} // End of namespace Ultima8
} // End of namespace Ultima

#endif
