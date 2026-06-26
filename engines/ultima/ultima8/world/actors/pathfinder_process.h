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

#ifndef WORLD_ACTORS_PATHFINDERPROCESS_H
#define WORLD_ACTORS_PATHFINDERPROCESS_H

#include "ultima/ultima8/kernel/process.h"

#include "ultima/ultima8/world/actors/pathfinder.h"
#include "ultima/ultima8/misc/point3.h"

namespace Ultima {
namespace Ultima8 {

class Actor;

class PathfinderProcess : public Process {
public:
	PathfinderProcess();
	PathfinderProcess(Actor *actor, ObjId item, bool hit = false, bool running = false);
	//! Pathfind to a point. With allowPartial, an unreachable target
	//! walks to the closest reachable point instead of failing. With running,
	//! the path uses the run animation (out of combat) -- 'v' click-to-move.
	PathfinderProcess(Actor *actor, const Point3 &target, bool allowPartial = false,
	                  bool running = false);
	~PathfinderProcess() override;

	ENABLE_RUNTIME_CLASSTYPE()

	void run() override;
	void terminate() override;

	bool loadData(Common::ReadStream *rs, uint32 version);
	void saveData(Common::WriteStream *ws) override;

	//! Recompute the path toward a new destination without tearing the
	//! process down, so the in-flight step animation continues smoothly.
	//! Returns false (leaving the current path untouched) if no path to
	//! the new target exists.
	bool retarget(const Point3 &target);

protected:
	Point3 _target;
	ObjId _targetItem;
	bool _hitMode;
	// Walk to the closest reachable point when the target is unreachable
	// (point targets only; transient, not saved).
	bool _allowPartial;
	// Plan with the run animation (out of combat). Used by 'v' click-to-move,
	// including on retarget. Transient, not saved.
	bool _running;

	Common::Array<PathfindingAction> _path;
	unsigned int _currentStep;

public:
	static const uint16 PATHFINDER_PROC_TYPE = 0x204;
};

} // End of namespace Ultima8
} // End of namespace Ultima

#endif
