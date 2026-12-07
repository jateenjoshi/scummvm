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

#ifndef ULTIMA8_GUMPS_GAMEMAPGUMP_H
#define ULTIMA8_GUMPS_GAMEMAPGUMP_H

#include "ultima/ultima8/gumps/gump.h"
#include "ultima/ultima8/misc/classtype.h"
#include "ultima/ultima8/misc/point3.h"
#include "ultima/ultima8/world/render_snapshot.h"

namespace Ultima {
namespace Ultima8 {

class ItemSorter;
class CameraProcess;
class Actor;

/**
 * The  gump which holds all the game map elements (floor, avatar, objects, etc)
 */
class GameMapGump : public Gump {
protected:
	ItemSorter *_displayList;

public:
	ENABLE_RUNTIME_CLASSTYPE()

	GameMapGump();
	GameMapGump(int x, int y, int w, int h);
	~GameMapGump() override;

	void        PaintThis(RenderSurface *surf, int32 lerp_factor, bool scaled) override;

	//! Capture the live world into the immutable render snapshot consumed by
	//! PaintThis. Called from the sim phase (end of a kernel frame) so the
	//! renderer never reads live Item state.
	void        buildRenderSnapshot();

	Point3 GetCameraLocation(int lerp_factor = 256);

	// Trace a click, and return ObjId (_parent coord space)
	uint16      TraceObjId(int32 mx, int32 my) override;

	// Trace a click, return ObjId, and the coordinates of the mouse click (gump coord space)
	virtual uint16      TraceCoordinates(int mx, int my, Point3 &coords,
	                                     int offsetx = 0, int offsety = 0,
	                                     Item *item = 0);

	// Get the location of an item in the gump (coords relative to this).
	// Returns false on failure
	bool        GetLocationOfItem(uint16 itemid, int32 &gx, int32 &gy,
	                                      int32 lerp_factor = 256) override;

	bool        StartDraggingItem(Item *item, int mx, int my) override;
	bool        DraggingItem(Item *item, int mx, int my) override;
	void        DraggingItemLeftGump(Item *item) override;
	void        StopDraggingItem(Item *item, bool moved) override;
	void        DropItem(Item *item, int mx, int my) override;

	void        run() override;

	Gump       *onMouseDown(int button, int32 mx, int32 my) override;
	void        onMouseUp(int button, int32 mx, int32 my) override;
	void        onMouseClick(int button, int32 mx, int32 my) override;
	void        onMouseDouble(int button, int32 mx, int32 my) override;

	void IncSortOrder(int count);

	bool loadData(Common::ReadStream *rs, uint32 version);
	void saveData(Common::WriteStream *ws) override;

	static void Set_highlightItems(bool highlight) {
		_highlightItems = highlight;
	}
	static bool is_highlightItems() {
		return _highlightItems;
	}
	// Diablo-style left-click point-and-click movement. Active only while
	// the player holds the click-to-move key (default 'v'); otherwise
	// left-click is vanilla U8 (item drag, look). Transient — not saved.
	static void Set_clickToMove(bool enabled) {
		_clickToMove = enabled;
	}
	static bool is_clickToMove() {
		return _clickToMove;
	}
	// Diablo-style left-click attack. Active only while the player holds
	// the combat key (default 'c'), which also keeps the avatar in combat.
	// Transient — not saved.
	static void Set_clickToAttack(bool enabled) {
		_clickToAttack = enabled;
	}
	static bool is_clickToAttack() {
		return _clickToAttack;
	}
	// Diablo-style casting: while the cast key (default 'x') is held, left-click
	// casts the current spell (chosen with F1-F12) at what was clicked. Transient.
	static void Set_clickToCast(bool enabled) {
		_clickToCast = enabled;
	}
	static bool is_clickToCast() {
		return _clickToCast;
	}
	// Diablo-style automap: the explored map drawn over the game view ('Tab').
	//! Fog of war is not drawn on these maps (Tenebrae: 39-41, the docks: 3).
	static bool mapHasFog(uint32 mapNum) { return !_fogOff && (_fogEverywhere || !((mapNum >= 39 && mapNum <= 41) || mapNum == 3 || mapNum == 61)); }   // (61: the generated village)
	//! Diagnostic (capture mode U8_FOG_EVERYWHERE): fog Tenebrae too.
	static bool _fogEverywhere;
	//! Diablo-style see-through walls: scenery in front of the Avatar is drawn
	//! see-through. (Capture mode U8_SEE_THROUGH_OFF turns it off.)
	static bool _seeThroughWalls;
	//! Diagnostic (capture mode U8_FOG_OFF): no fog anywhere.
	static bool _fogOff;
	//! True if the actor at p is out of the Avatar's sight under fog of war
	//! (as of the last game-map paint).
	static bool fogHidesActor(uint16 objId, const Point3 &p);
	static bool _fogActive;
	static int32 _fogAvatarX, _fogAvatarY;
	static void toggleAutomap() {
		_showAutomap = !_showAutomap;
	}
	static bool getShowFootpads() {
		return _showFootpads;
	}
	static void setShowFootpads(bool value) {
		_showFootpads = value;
	}
	static int getGridlines() {
		return _gridlines;
	}
	static void setGridlines(int gridlines) {
		_gridlines = gridlines;
	}

	void        RenderSurfaceChanged() override;

	// Render profiling (diagnostic): smoothed cost of building the sorted
	// display list vs blitting it, and the snapshot item count.
	double getProfSortMs() const { return _profSortMs; }
	double getProfBlitMs() const { return _profBlitMs; }
	double getProfMapMs() const { return _profMapMs; }
	uint32 getProfItemCount() const { return _profItemCount; }

protected:
	bool _displayDragging;
	uint32 _draggingShape;
	uint32 _draggingFrame;
	uint32 _draggingFlags;
	Point3 _draggingPos;

	// Click-to-move hold-to-steer state (transient, not saved): set while
	// the left button is held after a movement click, with the world point
	// the current pathfind is heading for.
	bool _leftClickMove;
	Point3 _leftClickTarget;

	// Immutable per-frame render snapshot (built in the sim phase, consumed
	// read-only by PaintThis). Transient — not saved.
	RenderSnapshot _snapshot;

	//! Fill ri's in-between-frame fields from the actor's animation state.
	void setupInbetween(const Item *item, RenderItemSnapshot &ri);

	// Render profiling (diagnostic), smoothed per paint.
	double _profSortMs;
	double _profBlitMs;
	double _profMapMs;
	uint32 _profItemCount;

	// Actor currently under the mouse cursor (0 = none). Recomputed every paint
	// so the hover outline tracks the cursor and reflects live alignment.
	ObjId _hoverActorId;

	//! Find the actor (if any) under the mouse cursor and store it in
	//! _hoverActorId for the hover outline.
	void updateHoverActor();

	//! Outline colour for the hovered actor: green if friendly to the avatar,
	//! red if hostile. Evaluated from live alignment, so it flips immediately.
	uint32 hoverOutlineColor(uint16 actorId) const;
	bool isHostileToAvatar(const Actor *npc) const;
	void paintHealthBars(RenderSurface *surf, int32 lerp_factor);
	void paintCurrentSpell(RenderSurface *surf);
	void paintAutomap(RenderSurface *surf);
	static void mapCellBounds(int &x0, int &x1, int &y0, int &y1);
public:
	static void invalidateMapBounds();   // the map's contents changed (generated levels)
protected:
	void paintFogOfWar(RenderSurface *surf, int32 lerp_factor);
	void paintHitFeedback(RenderSurface *surf, int32 lerp_factor);
	bool headAnchor(const Actor *a, int32 lerp_factor, int32 &gx, int32 &top);
public:
	//! Diagnostic (capture mode U8_BARS_TEST): bars for damaged NPCs of any alignment.
	static bool _barsTest;
private:

	static bool _highlightItems;
	static bool _clickToMove;
	static bool _clickToAttack;
	static bool _clickToCast;
	static bool _showAutomap;
	static bool _showFootpads;
	static int _gridlines;
};

} // End of namespace Ultima8
} // End of namespace Ultima

#endif
