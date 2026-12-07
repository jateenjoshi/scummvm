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

#include "ultima/ultima.h"
#include "common/system.h"
#include "ultima/ultima8/gumps/game_map_gump.h"
#include "ultima/ultima8/gfx/palette.h"
#include "ultima/ultima8/gfx/palette_manager.h"
#include "ultima/ultima8/world/minimap.h"
#include "ultima/ultima8/gumps/minimap_gump.h"
#include "ultima/ultima8/gfx/fonts/rendered_text.h"
#include "ultima/ultima8/gfx/fonts/font.h"
#include "ultima/ultima8/gfx/fonts/font_manager.h"
#include "ultima/ultima8/usecode/necro_spells.h"
#include "ultima/ultima8/gumps/gump_notify_process.h"
#include "ultima/ultima8/gumps/slider_gump.h"
#include "ultima/ultima8/kernel/kernel.h"
#include "ultima/ultima8/misc/direction_util.h"
#include "ultima/ultima8/world/world.h"
#include "ultima/ultima8/world/current_map.h"
#include "ultima/ultima8/world/actors/main_actor.h"
#include "ultima/ultima8/gfx/shape.h"
#include "ultima/ultima8/gfx/shape_frame.h"
#include "ultima/ultima8/world/get_object.h"
#include "ultima/ultima8/world/actors/hit_feedback.h"
#include "ultima/ultima8/world/actors/actor.h"
#include "ultima/ultima8/gfx/texture.h"
#include "ultima/ultima8/gfx/inbetween_frames.h"
#include "ultima/ultima8/gfx/sprite_overrides.h"
#include "ultima/ultima8/world/actors/actor_anim_process.h"
#include "ultima/ultima8/world/item_factory.h"
#include "ultima/ultima8/world/item_sorter.h"
#include "ultima/ultima8/world/camera_process.h"
#include "ultima/ultima8/ultima8.h"
#include "ultima/ultima8/world/get_object.h"
#include "ultima/ultima8/world/actors/avatar_mover_process.h"
#include "ultima/ultima8/world/actors/pathfinder_process.h"
#include "ultima/ultima8/world/actors/click_attack_process.h"
#include "ultima/ultima8/world/loop_script.h"
#include "ultima/ultima8/usecode/uc_list.h"
#include "ultima/ultima8/world/missile_tracker.h"
#include "ultima/ultima8/world/split_item_process.h"

namespace Ultima {
namespace Ultima8 {

DEFINE_RUNTIME_CLASSTYPE_CODE(GameMapGump)

bool GameMapGump::_highlightItems = false;
bool GameMapGump::_clickToMove = false;
bool GameMapGump::_clickToAttack = false;
bool GameMapGump::_clickToCast = false;
bool GameMapGump::_showAutomap = false;
bool GameMapGump::_fogEverywhere = false;
bool GameMapGump::_seeThroughWalls = true;
bool GameMapGump::_fogOff = false;
bool GameMapGump::_fogActive = false;
int32 GameMapGump::_fogAvatarX = 0;
int32 GameMapGump::_fogAvatarY = 0;
bool GameMapGump::_showFootpads = false;
int GameMapGump::_gridlines = 0;

GameMapGump::GameMapGump() :
	Gump(), _displayDragging(false), _displayList(0), _draggingShape(0),
		_draggingFrame(0), _draggingFlags(0), _leftClickMove(false),
		_profSortMs(0.0), _profBlitMs(0.0), _profMapMs(0.0), _profItemCount(0),
		_hoverActorId(0) {
	_displayList = new ItemSorter(2048);
}

GameMapGump::GameMapGump(int x, int y, int width, int height) :
		Gump(x, y, width, height, 0, FLAG_DONT_SAVE | FLAG_CORE_GUMP, LAYER_GAMEMAP),
		_displayList(0), _displayDragging(false), _draggingShape(0), _draggingFrame(0),
		_draggingFlags(0), _leftClickMove(false),
		_profSortMs(0.0), _profBlitMs(0.0), _profMapMs(0.0), _profItemCount(0),
		_hoverActorId(0) {
	// Offset the gump. We want 0,0 to be the centre
	_dims.moveTo(-_dims.width() / 2, -_dims.height() / 2);

	_displayList = new ItemSorter(2048);
}

GameMapGump::~GameMapGump() {
	delete _displayList;
}

Point3 GameMapGump::GetCameraLocation(int lerp_factor) {
	CameraProcess *camera = CameraProcess::GetCameraProcess();
	if (camera) {
		return camera->GetLerped(lerp_factor);
	}
	return CameraProcess::GetCameraLocation();
}

void GameMapGump::buildRenderSnapshot() {
	_snapshot.clear();

	World *world = World::get_instance();
	if (!world) return;
	CurrentMap *map = world->getCurrentMap();
	if (!map) return;

	// Camera endpoints (world space). The renderer lerps between these per
	// paint; for normal follow this is exact, only scripted scrolls approximate.
	_snapshot._camPrev = GetCameraLocation(0);
	_snapshot._camNext = GetCameraLocation(256);

	// Roof cull height, evaluated at the settled position (factor 256).
	CameraProcess *camera = CameraProcess::GetCameraProcess();
	int32 zlimit = 1 << 16;
	const Item *roof = nullptr;
	if (camera) {
		uint16 roofid = camera->findRoof(256);
		roof = getItem(roofid);
	} else {
		const Actor *av = getMainActor();
		Box b = av->getWorldBox();
		PositionInfo info = map->getPositionInfo(b, b, 0, 1);
		roof = info.roof;
	}
	if (roof)
		zlimit = roof->getZ();

	uint32 gametick = Kernel::get_instance()->getFrameNum();
	bool showEditorItems = Ultima8Engine::get_instance()->isShowEditorItems();
	const bool inbetweens = InbetweenFrames::isEnabled();

	// Gather every drawable item in the fast area into the snapshot. This is
	// the same loop PaintThis used to run inline, except it records the lerp
	// endpoints instead of projecting and adding to the display list.
	for (int cy = 0; cy < MAP_NUM_CHUNKS; cy++) {
		for (int cx = 0; cx < MAP_NUM_CHUNKS; cx++) {
			if (!map->isChunkFast(cx, cy)) continue;

			const Common::List<Item *> *items = map->getItemList(cx, cy);
			if (!items) continue;

			for (auto item : *items) {
				if (!item) continue;

				item->setupLerp(gametick);

				if (item->getZ() >= zlimit && !item->getShapeInfo()->is_draw())
					continue;
				if (!showEditorItems && item->getShapeInfo()->is_editor())
					continue;

				uint32 flags = item->getFlags();
				uint32 extFlags = item->getExtFlags();
				uint16 objId = item->getObjId();

				if (item->hasFlags(Item::FLG_INVISIBLE)) {
					// special case: invisible avatar _is_ drawn
					// HACK: unless EXT_TRANSPARENT is also set.
					// (Used for hiding the avatar when drawing a full area map)
					if (objId != kMainActorId ||
					        item->hasExtFlags(Item::EXT_TRANSPARENT))
						continue;
					flags &= ~Item::FLG_INVISIBLE;
					extFlags |= Item::EXT_TRANSPARENT;
				}

				RenderItemSnapshot ri;
				ri._objId = objId;
				ri._shape = item->getShape();
				ri._frame = item->getFrame();
				ri._flags = flags;
				ri._extFlags = extFlags;
				ri._lPrev = item->getLerpPrevPos();
				ri._lNext = item->getLerpNextPos();
				ri._ibBase = 0;
				ri._ibPhase0 = ri._ibPhase1 = 0;
				// findPair picks in-betweens matching the frame's art (original or replacement)
				if (inbetweens && InbetweenFrames::hasShape(ri._shape))
					setupInbetween(item, ri);
				// Boating (experimental): the Avatar in a boat is drawn standing (and
				// ItemSorter draws it sunk into the hull, cut off at the gunwale), so
				// it reads as seated - the Avatar has no sitting frames
				if (CurrentMap::_seaWalker && item->getObjId() == CurrentMap::_seaWalker) {
					if (const Actor *a = dynamic_cast<const Actor *>(item)) {
						ri._frame = Direction_ToUsecodeDir(a->getDir()) & 7;     // the stand frames
						ri._flags &= ~Item::FLG_FLIPPED;
						ri._ibBase = 0;
					}
				}
				_snapshot._items.push_back(ri);
			}
		}
	}

	// Dragging overlay.
	_snapshot._dragging = _displayDragging;
	if (_displayDragging) {
		_snapshot._dragPos = _draggingPos;
		_snapshot._dragShape = _draggingShape;
		_snapshot._dragFrame = _draggingFrame;
		_snapshot._dragFlags = _draggingFlags;
	}

	_snapshot._frameNum = gametick;
	_snapshot._valid = true;
}

// Record which generated in-between frames the renderer may substitute for
// this actor's current frame, and the animation phase range the coming paint
// interval covers. Positions lag one sim frame behind (paint lerps from the
// previous to the current position), and the anim process moves the actor
// (repeat+1)/steps of the way through the current frame's movement on run
// `step`, so over this interval the sprite should sweep step/steps ->
// (step+1)/steps of the way toward the next frame -- in lockstep with motion.
void GameMapGump::setupInbetween(const Item *item, RenderItemSnapshot &ri) {
	const Actor *actor = dynamic_cast<const Actor *>(item);
	if (!actor)
		return;

	const ActorAnimProcess *anim = dynamic_cast<const ActorAnimProcess *>(
		Kernel::get_instance()->findProcess(ri._objId, ActorAnimProcess::ACTOR_ANIM_PROC_TYPE));
	if (!anim)
		return;

	uint32 cur, next;
	bool flipped;
	int step, steps;
	uint32 nextAnim;
	if (!anim->getInbetweenState(cur, next, flipped, step, steps, nextAnim))
		return;
	if (cur != ri._frame || flipped != ((ri._flags & Item::FLG_FLIPPED) != 0))
		return;

	const uint32 base = InbetweenFrames::findPair(ri._shape, cur, next);
	if (!base)
		return;

	ri._ibBase = base;
	ri._ibPhase0 = static_cast<uint16>(step * RenderItemSnapshot::PHASE_ONE / steps);
	ri._ibPhase1 = static_cast<uint16>((step + 1) * RenderItemSnapshot::PHASE_ONE / steps);
	ri._ibNextAnim = static_cast<uint16>(nextAnim);
}

// Linear interpolation matching Item::doLerp, so positions are bit-identical
// to the old live-item path.
static inline int32 lerp32(int32 a, int32 b, int32 factor) {
	if (factor == 256) return b;
	if (factor == 0) return a;
	return (a * (256 - factor) + b * factor) >> 8;
}

void GameMapGump::PaintThis(RenderSurface *surf, int32 lerp_factor, bool scaled) {
	// Render profiling is gated on the overlay being shown (set per frame in
	// Ultima8Engine::paint()), so a hidden overlay adds no getMillis() calls.
	extern bool g_gumpProfiling;
	const bool prof = g_gumpProfiling;
	uint32 tFuncStart = prof ? g_system->getMillis() : 0;

	// The renderer consumes the immutable snapshot only — never live items.
	// The main loop rebuilds it once per sim frame; build on demand here for
	// the first frame and for off-main-loop callers (e.g. the debugger's
	// full-area-map dump) that have their own GameMapGump with no snapshot.
	if (!_snapshot._valid)
		buildRenderSnapshot();

	// Camera location, interpolated from the snapshot endpoints.
	Point3 loc(lerp32(_snapshot._camPrev.x, _snapshot._camNext.x, lerp_factor),
	           lerp32(_snapshot._camPrev.y, _snapshot._camNext.y, lerp_factor),
	           lerp32(_snapshot._camPrev.z, _snapshot._camNext.z, lerp_factor));

	Common::Rect32 clipWindow = surf->getClippingRect();

	// --- profiling: sort (display-list build) vs blit (PaintDisplayList) ---
	uint32 tStart = prof ? g_system->getMillis() : 0;

	_displayList->BeginDisplayList(clipWindow, loc);

	// Fog of war: NPCs out of the Avatar's sight aren't drawn at all.
	_fogActive = false;
	{
		World *world = World::get_instance();
		CurrentMap *map = world ? world->getCurrentMap() : nullptr;
		if (map && mapHasFog(map->getNum())) {
			for (const RenderItemSnapshot &ri : _snapshot._items) {
				if (ri._objId == kMainActorId) {
					_fogAvatarX = lerp32(ri._lPrev.x, ri._lNext.x, lerp_factor);
					_fogAvatarY = lerp32(ri._lPrev.y, ri._lNext.y, lerp_factor);
					_fogActive = true;
					break;
				}
			}
		}
	}

	for (const RenderItemSnapshot &ri : _snapshot._items) {
		Point3 p(lerp32(ri._lPrev.x, ri._lNext.x, lerp_factor),
		         lerp32(ri._lPrev.y, ri._lNext.y, lerp_factor),
		         lerp32(ri._lPrev.z, ri._lNext.z, lerp_factor));
		uint32 frame = ri._frame;
		if (ri._ibBase) {
			// Animation phase at this paint -> in-between index k (0 = the
			// real frame). Clamp so the last instant of a hold shows the last
			// in-between rather than jumping to the next real frame early.
			const uint32 phase = lerp32(ri._ibPhase0, ri._ibPhase1, lerp_factor);
			const uint32 n = InbetweenFrames::getSteps();
			uint32 k = phase * n / RenderItemSnapshot::PHASE_ONE;
			if (k >= n)
				k = n - 1;
			if (k > 0) {
				frame = ri._ibBase + k - 1;
				if (ri._objId == kMainActorId)
					_displayList->SetAvatarInbetween(k, n, ri._ibNextAnim);
			}
		}
		if (fogHidesActor(ri._objId, p))
			continue;
		_displayList->AddItem(p, ri._shape, frame, ri._flags, ri._extFlags, ri._objId);
	}

	// Dragging overlay.
	if (_snapshot._dragging) {
		_displayList->AddItem(_snapshot._dragPos, _snapshot._dragShape,
		                      _snapshot._dragFrame, _snapshot._dragFlags,
		                      Item::EXT_TRANSPARENT);
	}

	int gridlines = _gridlines;
	if (gridlines < 0) {
		World *world = World::get_instance();
		CurrentMap *map = world ? world->getCurrentMap() : nullptr;
		gridlines = map ? map->getChunkSize() : 0;
	}

	uint32 tSorted = prof ? g_system->getMillis() : 0;
	if (_seeThroughWalls)
		_displayList->FadeOccluders(kMainActorId);
	_displayList->PaintDisplayList(surf, _highlightItems, _showFootpads, gridlines);

	if (prof) {
		uint32 tBlit = g_system->getMillis();
		// Smoothed (1ms timer resolution, so a rough split).
		_profSortMs = _profSortMs * 0.9 + (double)(tSorted - tStart) * 0.1;
		_profBlitMs = _profBlitMs * 0.9 + (double)(tBlit - tSorted) * 0.1;
		_profMapMs = _profMapMs * 0.9 + (double)(tBlit - tFuncStart) * 0.1;
		_profItemCount = _snapshot._items.size();
	}

	// Outline the NPC under the cursor: green if friendly, red if hostile.
	// Recomputed every paint, so it follows the cursor and flips the instant
	// an NPC's alignment changes.
	updateHoverActor();
	if (_hoverActorId)
		_displayList->PaintHoverHighlight(surf, _hoverActorId, hoverOutlineColor(_hoverActorId));

	paintFogOfWar(surf, lerp_factor);
	paintHealthBars(surf, lerp_factor);
	paintHitFeedback(surf, lerp_factor);
	paintAutomap(surf);
	paintCurrentSpell(surf);
}

// Above an actor's head: the top of its visible sprite, so overlays never cover
// the face - but no more than 12px above its collision box, so a raised weapon
// (which extends the sprite) doesn't send them floating off.
bool GameMapGump::headAnchor(const Actor *a, int32 lerp_factor, int32 &gx, int32 &top) {
	int32 gy;
	if (!GetLocationOfItem(a->getObjId(), gx, gy, lerp_factor))
		return false;
	const int boxTop = gy - a->getWorldBox()._zd;
	const Shape *shape = a->getShapeObject();
	const ShapeFrame *frame = shape ? shape->getFrame(a->getFrame()) : nullptr;
	const int spriteTop = frame ? gy - frame->_yoff : boxTop;
	top = MIN(spriteTop, boxTop) < boxTop - 12 ? boxTop - 12 : MIN(spriteTop, boxTop);
	return true;
}

// Extent of the current map in automap cells along the world axes: every
// chunk holding ground, walls or roofs. Worked out once per map (and again
// when a generated level replaces the map's contents).
static uint32 s_boundsMap = 0xFFFFFFFF;

void GameMapGump::invalidateMapBounds() {
	s_boundsMap = 0xFFFFFFFF;
}

void GameMapGump::mapCellBounds(int &x0, int &x1, int &y0, int &y1) {
	uint32 &cachedMap = s_boundsMap;
	static int cx0 = 0, cx1 = 0, cy0 = 0, cy1 = 0;
	CurrentMap *map = World::get_instance()->getCurrentMap();
	if (map->getNum() != cachedMap) {
		cachedMap = map->getNum();
		const int C = MINMAPGUMP_SCALE;
		int lo[2] = {MAP_NUM_CHUNKS, MAP_NUM_CHUNKS}, hi[2] = {-1, -1};
		for (int cy = 0; cy < MAP_NUM_CHUNKS; cy++) {
			for (int cx = 0; cx < MAP_NUM_CHUNKS; cx++) {
				for (const Item *item : *map->getItemList(cx, cy)) {
					const ShapeInfo *si = item->getShapeInfo();
					if (si && !si->is_editor() && (si->_flags & (ShapeInfo::SI_LAND | ShapeInfo::SI_ROOF | ShapeInfo::SI_SEA))) {
						lo[0] = MIN(lo[0], cx); hi[0] = MAX(hi[0], cx);
						lo[1] = MIN(lo[1], cy); hi[1] = MAX(hi[1], cy);
						break;
					}
				}
			}
		}
		if (hi[0] < 0) {
			lo[0] = lo[1] = 0;
			hi[0] = hi[1] = MAP_NUM_CHUNKS - 1;
		}
		cx0 = lo[0] * C; cx1 = hi[0] * C + C - 1;
		cy0 = lo[1] * C; cy1 = hi[1] * C + C - 1;
	}
	x0 = cx0; x1 = cx1; y0 = cy0; y1 = cy1;
}

bool GameMapGump::fogHidesActor(uint16 objId, const Point3 &p) {
	if (!_fogActive || objId == kMainActorId || objId >= 256 || !getActor(objId))
		return false;
	const int64 dx = p.x - _fogAvatarX, dy = p.y - _fogAvatarY;
	return dx * dx + dy * dy > int64(FOG_SIGHT_RADIUS) * FOG_SIGHT_RADIUS;
}

// Diablo-style fog of war: the ground the Avatar has never seen is black, ground
// seen before but out of sight now is dimmed, and the area around the Avatar is
// clear. "Seen" is the explored-area map the automap shows (cells of 64x64
// world units, recorded within FOG_SIGHT_RADIUS of the Avatar). Each screen
// block is projected back onto the ground at the Avatar's height and its
// darkness blended from the four nearest cells, so edges are soft.
void GameMapGump::paintFogOfWar(RenderSurface *surf, int32 lerp_factor) {
	World *world = World::get_instance();
	CurrentMap *map = world ? world->getCurrentMap() : nullptr;
	MainActor *av = getMainActor();
	if (!map || !av || !mapHasFog(map->getNum()))
		return;
	MiniMapGump *mmg = dynamic_cast<MiniMapGump *>(Ultima8Engine::get_instance()->getDesktopGump()->FindGump<MiniMapGump>());
	if (!mmg)
		return;
	const Graphics::Surface *ms = mmg->currentMiniMap()->getSurface();
	const int cell = map->getChunkSize() / MINMAPGUMP_SCALE;

	int32 agx, agy;
	if (!GetLocationOfItem(av->getObjId(), agx, agy, lerp_factor))
		return;
	const Point3 a = av->getLerped();
	Point3 c;
	CameraProcess *cam = CameraProcess::GetCameraProcess();
	c = cam ? cam->GetLerped(lerp_factor, true) : CameraProcess::GetCameraLocation();

	// Darkness (0-255) of one cell: unexplored or explored-but-out-of-sight.
	const int UNSEEN = 0xF4, REMEMBERED = 0x98;
	auto cellFog = [&](int cx, int cy) -> int {
		if (cx < 0 || cy < 0 || cx >= ms->w || cy >= ms->h)
			return UNSEEN;
		return ms->getPixel(cx, cy) == 255 ? UNSEEN : REMEMBERED;
	};

	const int B = 4; // screen block size
	const int32 cu = c.x - c.y, cw = c.x + c.y;
	for (int sy = _dims.top; sy < _dims.bottom; sy += B) {
		for (int sx = _dims.left; sx < _dims.right; sx += B) {
			const int px = sx + B / 2, py = sy + B / 2;
			// screen -> world on the plane z = Avatar z
			const int32 u = 4 * px + cu;
			const int32 w = 8 * (py + a.z - c.z) + cw;
			const int32 wx = (u + w) / 2, wy = (w - u) / 2;

			// how much the Avatar sees this spot (1 = fully)
			const float dx = float(wx - a.x), dy = float(wy - a.y);
			const float d = sqrtf(dx * dx + dy * dy);
			float sight = 1.0f;
			if (d > FOG_SIGHT_RADIUS)
				sight = 0.0f;
			else if (d > FOG_SIGHT_CLEAR)
				sight = 1.0f - (d - FOG_SIGHT_CLEAR) / float(FOG_SIGHT_RADIUS - FOG_SIGHT_CLEAR);
			if (sight >= 1.0f)
				continue;

			// memory: bilinear over the four nearest cells
			const float fx = float(wx) / cell - 0.5f, fy = float(wy) / cell - 0.5f;
			const int ix = int(floorf(fx)), iy = int(floorf(fy));
			const float tx = fx - ix, ty = fy - iy;
			const float mem = (cellFog(ix, iy) * (1 - tx) + cellFog(ix + 1, iy) * tx) * (1 - ty)
			                + (cellFog(ix, iy + 1) * (1 - tx) + cellFog(ix + 1, iy + 1) * tx) * ty;
			const int alpha = int(mem * (1.0f - sight));
			if (alpha <= 0)
				continue;
			surf->fillBlended(TEX32_PACK_RGBA(0, 0, 0, alpha), Common::Rect32(sx, sy, sx + B, sy + B));
		}
	}
}

// Diablo-style automap ('Tab'): the explored-area map (the same data the 'm'
// minimap shows) in the top-right corner, projected the way the game is (each
// map cell an isometric diamond) so directions on the map match directions on
// screen. The panel is the shape of the whole current map - its world-axis
// rectangle seen from the game's angle - and only explored parts are drawn on
// it; the Avatar is a marker moving within it.
void GameMapGump::paintAutomap(RenderSurface *surf) {
	if (!_showAutomap)
		return;
	MiniMapGump *mmg = dynamic_cast<MiniMapGump *>(Ultima8Engine::get_instance()->getDesktopGump()->FindGump<MiniMapGump>());
	if (!mmg)
		return;
	MiniMap *mm = mmg->currentMiniMap();
	const Graphics::Surface *ms = mm->getSurface();
	const Common::Point a = mmg->avatarCell();
	Palette *pal = PaletteManager::get_instance()->getPalette(PaletteManager::Pal_Game);

	// The map's cell rectangle (cells are centred on integer coordinates, so
	// its edges are half a cell out).
	int x0, x1, y0, y1;
	mapCellBounds(x0, x1, y0, y1);
	const float X0 = MIN<int>(x0, a.x) - 0.5f, X1 = MAX<int>(x1, a.x) + 0.5f;
	const float Y0 = MIN<int>(y0, a.y) - 0.5f, Y1 = MAX<int>(y1, a.y) + 0.5f;

	// In iso terms a cell at (x, y) sits at u = x - y across and v = x + y
	// down; on screen that's (u * S, v * S / 2). Scale to fit MAXW x MAXH,
	// tucked into the top-right corner.
	const int MAXW = 260, MAXH = 180, M = 6;
	const float uMin = X0 - Y1, uMax = X1 - Y0, vMin = X0 + Y0, vMax = X1 + Y1;
	const float S = MIN(3.0f, MIN((MAXW - 2) / (uMax - uMin), (MAXH - 2) * 2 / (vMax - vMin)));
	const int PW = int((uMax - uMin) * S) + 2, PH = int((vMax - vMin) * S / 2) + 2;
	const Common::Rect32 box(_dims.right - M - PW, _dims.top + M, _dims.right - M, _dims.top + M + PH);
	const float uc = (uMin + uMax) / 2.0f, vc = (vMin + vMax) / 2.0f;
	const float cx = box.left + PW / 2.0f, cy = box.top + PH / 2.0f;
	auto toScreen = [&](float x, float y, int &sx, int &sy) {
		sx = int(floorf(cx + (x - y - uc) * S + 0.5f));
		sy = int(floorf(cy + (x + y - vc) * S / 2 + 0.5f));
	};

	auto explored = [&](int x, int y) {
		return x >= 0 && y >= 0 && x < ms->w && y < ms->h && ms->getPixel(x, y) != 255;
	};
	// Row by row: the map's outline gives a span (where X0 <= x <= X1 and
	// Y0 <= y <= Y1); fill it dark see-through, then the explored cells in it
	// one pixel at a time (the scale can be well under a pixel per cell),
	// merging same-coloured runs.
	for (int py = box.top; py < box.bottom; py++) {
		const float v = vc + 2.0f * (py + 0.5f - cy) / S;
		const float uLo = MAX(2 * X0 - v, v - 2 * Y1), uHi = MIN(2 * X1 - v, v - 2 * Y0);
		if (uLo > uHi)
			continue;
		const int pxLo = MAX<int>(box.left, int(ceilf(cx + (uLo - uc) * S - 0.5f)));
		const int pxHi = MIN<int>(box.right - 1, int(floorf(cx + (uHi - uc) * S - 0.5f)));
		if (pxLo > pxHi)
			continue;
		surf->fillBlended(TEX32_PACK_RGBA(0x08, 0x06, 0x10, 0xA0), Common::Rect32(pxLo, py, pxHi + 1, py + 1));

		uint32 runCol = 0;
		int runStart = 0;
		for (int px = pxLo; px <= pxHi + 1; px++) {
			uint32 col = 0;
			if (px <= pxHi) {
				const float u = uc + (px + 0.5f - cx) / S;
				const int x = int(floorf((u + v) / 2 + 0.5f)), y = int(floorf((v - u) / 2 + 0.5f));
				if (explored(x, y)) {
					// The map's own colours, see-through; the edge of what
					// you've explored is outlined.
					const bool edge = !explored(x + 1, y) || !explored(x - 1, y) || !explored(x, y + 1) || !explored(x, y - 1);
					if (edge) {
						col = TEX32_PACK_RGBA(0xE8, 0xD8, 0xB0, 0xA0);
					} else {
						byte r, g, b;
						pal->get(ms->getPixel(x, y), r, g, b);
						col = TEX32_PACK_RGBA(r, g, b, 0xA8);
					}
				}
			}
			if (col != runCol) {
				if (runCol)
					surf->fillBlended(runCol, Common::Rect32(runStart, py, px, py + 1));
				runCol = col;
				runStart = px;
			}
		}
	}

	// The map's outline: its four corners seen from the game's angle.
	int tx, ty, rx, ry, bx, by, lx, ly;
	toScreen(X0, Y0, tx, ty);
	toScreen(X1, Y0, rx, ry);
	toScreen(X1, Y1, bx, by);
	toScreen(X0, Y1, lx, ly);
	const uint32 border = TEX32_PACK_RGB(0x9A, 0x70, 0xB0);
	surf->drawLine32(border, tx, ty, rx, ry);
	surf->drawLine32(border, rx, ry, bx, by);
	surf->drawLine32(border, bx, by, lx, ly);
	surf->drawLine32(border, lx, ly, tx, ty);

	// Dungeon cave mouths, once seen: the way up as a pale upward triangle,
	// the way down as a red downward one.
	Ultima8Engine *eng = Ultima8Engine::get_instance();
	if (eng->genPortalsOnMap(mm->getMapNum())) {
		const int32 cellSize = World::get_instance()->getCurrentMap()->getChunkSize() / MINMAPGUMP_SCALE;
		for (const auto &p : eng->genPortals()) {
			const int cxl = p._end.x / cellSize, cyl = p._end.y / cellSize;
			if (!explored(cxl, cyl))
				continue;
			int px, py;
			toScreen(cxl, cyl, px, py);
			const bool down = Ultima8Engine::genPortalGoesDown(p);
			const uint32 col = down ? TEX32_PACK_RGB(0xFF, 0x50, 0x30) : TEX32_PACK_RGB(0x90, 0xE0, 0xFF);
			const uint32 edge = TEX32_PACK_RGB(0x10, 0x08, 0x08);
			for (int r = 0; r <= 4; r++) {
				// rows of a 9-wide triangle, point down (way down) or up (way up)
				const int w = down ? 4 - r : r;
				const int row = py - 2 + r;
				surf->fill32(edge, Common::Rect32(px - w - 1, row, px + w + 2, row + 1));
				surf->fill32(col, Common::Rect32(px - w, row, px + w + 1, row + 1));
			}
		}
	}

	// The Avatar: a bright marker where it stands.
	int mx, my;
	toScreen(a.x, a.y, mx, my);
	const uint32 mark = TEX32_PACK_RGB(0xFF, 0xF0, 0x60);
	surf->fill32(mark, Common::Rect32(mx, my - 2, mx + 1, my + 3));
	surf->fill32(mark, Common::Rect32(mx - 2, my, mx + 3, my + 1));
}

// The current spell (what 'x' + left-click casts), bottom-left: "F2  Rock Flesh".
// Bright while the cast key is held, dim otherwise; greyed if not yet learned.
void GameMapGump::paintCurrentSpell(RenderSurface *surf) {
	Ultima8Engine *eng = Ultima8Engine::get_instance();
	const int spell = eng->currentSpell();
	if (spell < 0 || spell >= g_numNecroSpells)
		return;
	Font *font = FontManager::get_instance()->getGameFont(6, true);
	if (!font)
		return;
	Common::String label = g_necroSpells[spell]._name;
	for (int fk = 0; fk < 12; fk++)
		if (eng->necroHotkeySpell(fk) == spell) {
			label = Common::String::format("F%d  %s", fk + 1, g_necroSpells[spell]._name);
			break;
		}
	unsigned int rem;
	RenderedText *txt = font->renderText(label, rem);
	int tw, th;
	txt->getSize(tw, th);
	th = font->getHeight();
	const int x = _dims.left + 6, y = _dims.bottom - th - 12;
	const bool held = is_clickToCast();
	surf->fillBlended(TEX32_PACK_RGBA(0x10, 0x08, 0x14, held ? 0xE0 : 0x90),
	                  Common::Rect32(x, y, x + tw + 12, y + th + 6));
	const uint32 border = held ? TEX32_PACK_RGB(0xD0, 0xA0, 0xF0) : TEX32_PACK_RGB(0x6A, 0x50, 0x80);
	surf->drawLine32(border, x, y, x + tw + 11, y);
	surf->drawLine32(border, x, y + th + 5, x + tw + 11, y + th + 5);
	surf->drawLine32(border, x, y, x, y + th + 5);
	surf->drawLine32(border, x + tw + 11, y, x + tw + 11, y + th + 5);
	txt->draw(surf, x + 6, y + 3 + font->getBaseline());
	delete txt;
	if (!eng->isNecroSpellLearned(spell))
		surf->fillBlended(TEX32_PACK_RGBA(0, 0, 0, 0xA0), Common::Rect32(x + 1, y + 1, x + tw + 11, y + th + 5));

	// Cooldown: the box dims and a bar along its bottom drains to empty.
	const float cd = eng->spellCooldownLeft();
	if (cd > 0) {
		surf->fillBlended(TEX32_PACK_RGBA(0, 0, 0, 0x70), Common::Rect32(x + 1, y + 1, x + tw + 11, y + th + 5));
		const int bw = (int)((tw + 10) * cd);
		surf->fill32(TEX32_PACK_RGB(0xD0, 0xA0, 0xF0), Common::Rect32(x + 1, y + th + 3, x + 1 + bw, y + th + 5));
	}
}

// Hit feedback: a struck actor flashes white for a moment.
void GameMapGump::paintHitFeedback(RenderSurface *surf, int32 lerp_factor) {
	const uint32 now = g_system->getMillis();
	for (const auto &h : HitFeedback::live(now)) {
		const uint32 age = now - h._start;
		const Actor *a = getActor(h._objId);
		if (age < HitFeedback::FLASH_MS && a && !a->isDead()) {
			const uint8 alpha = (uint8)(0xB0 * (HitFeedback::FLASH_MS - age) / HitFeedback::FLASH_MS);
			_displayList->PaintFlash(surf, h._objId, TEX32_PACK_RGBA(0xFF, 0xFF, 0xFF, alpha));
		}
	}
}

bool GameMapGump::_barsTest = false;

bool GameMapGump::isHostileToAvatar(const Actor *npc) const {
	const MainActor *avatar = getMainActor();
	return npc && avatar && (npc->getEnemyAlignment() & avatar->getAlignment());
}

// Diablo-style health bars: over every hostile NPC that has taken damage, and
// over whichever NPC is under the cursor. Drawn a few pixels above the top of
// the actor's current sprite, following its interpolated position.
void GameMapGump::paintHealthBars(RenderSurface *surf, int32 lerp_factor) {
	const int W = 24, H = 3;
	for (const auto &ri : _snapshot._items) {
		const Actor *a = getActor(ri._objId);
		if (!a || ri._objId == kMainActorId || a->isDead() || a->hasFlags(Item::FLG_INVISIBLE))
			continue;
		if (fogHidesActor(ri._objId, a->getLocation()))
			continue;
		const bool hostile = isHostileToAvatar(a);
		const uint16 full = a->getFullHP();
		const int hp = a->getHP();
		if (ri._objId != _hoverActorId && !((hostile || _barsTest) && hp < full))
			continue;
		int32 gx, top;
		if (!headAnchor(a, lerp_factor, gx, top))
			continue;
		const int x0 = gx - W / 2, y0 = top - H - 3;
		int filled = full ? (CLIP<int>(hp, 0, full) * W + full - 1) / full : 0;
		surf->fill32(TEX32_PACK_RGB(0x10, 0x08, 0x08), Common::Rect32(x0 - 1, y0 - 1, x0 + W + 1, y0 + H + 1));
		surf->fill32(TEX32_PACK_RGB(0x40, 0x10, 0x10), Common::Rect32(x0, y0, x0 + W, y0 + H));
		if (filled > 0)
			surf->fill32(hostile ? TEX32_PACK_RGB(0xD0, 0x18, 0x18) : TEX32_PACK_RGB(0x20, 0xB0, 0x30),
			             Common::Rect32(x0, y0, x0 + filled, y0 + H));
	}
}

// Trace a click, and return ObjId
uint16 GameMapGump::TraceObjId(int32 mx, int32 my) {
	uint16 objId_ = Gump::TraceObjId(mx, my);
	if (objId_ && objId_ != 65535) return objId_;

	ParentToGump(mx, my);
	return _displayList->Trace(mx, my, 0, _highlightItems);
}

uint16 GameMapGump::TraceCoordinates(int mx, int my, Point3 &coords,
									 int offsetx, int offsety, Item *item) {
	int32 dxd = 0, dyd = 0, dzd = 0;
	if (item)
		item->getFootpadWorld(dxd, dyd, dzd);

	Point3 c = GetCameraLocation();

	ItemSorter::HitFace face;
	ObjId trace = _displayList->Trace(mx, my, &face);

	Item *hit = getItem(trace);
	if (!hit) // strange...
		return 0;

	int32 hxd, hyd, hzd;
	Point3 h = hit->getLocation();
	hit->getFootpadWorld(hxd, hyd, hzd);

	// adjust mx (if dragged item wasn't 'picked up' at its origin)
	mx -= offsetx;
	my -= offsety;

	// mx = (coords.x - c.x - coords.y + c.y) / 4
	// my = (coords.x - c.x + coords.y - c.y) / 8 - coords.z + c.z

	// the below expressions solve these two equations to two of the coords,
	// while fixing the other coord

	switch (face) {
	case ItemSorter::Z_FACE:
		coords.x = 2 * mx + 4 * (my + h.z + hzd) + c.x - 4 * c.z;
		coords.y = -2 * mx + 4 * (my + h.z + hzd) + c.y - 4 * c.z;
		coords.z = h.z + hzd;
		break;
	case ItemSorter::X_FACE:
		coords.x = h.x + dxd;
		coords.y = -4 * mx + h.x + dxd - c.x + c.y;
		coords.z = -my + (h.x + dxd) / 4 - mx / 2 - c.x / 4 + c.z;
		break;
	case ItemSorter::Y_FACE:
		coords.x = 4 * mx + h.y + dyd + c.x - c.y;
		coords.y = h.y + dyd;
		coords.z = -my + mx / 2 + (h.y + dyd) / 4 - c.y / 4 + c.z;
		break;
	}

	return trace;
}

void GameMapGump::updateHoverActor() {
	_hoverActorId = 0;

	if (!_displayList)
		return;

	Mouse *mouse = Mouse::get_instance();
	if (!mouse)
		return;

	int32 mx = 0, my = 0;
	mouse->getMouseCoords(mx, my);
	ScreenSpaceToGump(mx, my);

	if (!_dims.contains(mx, my))
		return;

	// Trace against the display list built this frame (positions are current).
	uint16 objId = _displayList->Trace(mx, my, nullptr, _highlightItems);
	if (objId == 0 || objId == kMainActorId)
		return;

	Item *item = getItem(objId);
	if (!item || item->hasFlags(Item::FLG_INVISIBLE))
		return;

	// Only actors (NPCs) get the hover outline.
	if (dynamic_cast<Actor *>(item))
		_hoverActorId = objId;
}

uint32 GameMapGump::hoverOutlineColor(uint16 actorId) const {
	static const uint32 FRIENDLY = TEX32_PACK_RGBA(0x00, 0xFF, 0x00, 0xC0); // green
	static const uint32 HOSTILE  = TEX32_PACK_RGBA(0xFF, 0x00, 0x00, 0xC0); // red

	const Actor *npc = getActor(actorId);
	const MainActor *avatar = getMainActor();

	// Hostile to the avatar iff the avatar's alignment is in the NPC's enemy
	// alignment mask (the engine's canonical "is enemy" test). Read live, so a
	// friendly->hostile flip recolors on the next paint.
	if (npc && avatar && (npc->getEnemyAlignment() & avatar->getAlignment()))
		return HOSTILE;

	return FRIENDLY;
}

bool GameMapGump::GetLocationOfItem(uint16 itemid, int32 &gx, int32 &gy,
									int32 lerp_factor) {
	Item *item = getItem(itemid);
	if (!item)
		return false;

	Container *root = item->getRootContainer();
	if (root)
		item = root;

	if (item->hasFlags(Item::FLG_ETHEREAL))
		return false;

	// Hacks be us. Force the item into the fast area
	item->setupLerp(Kernel::get_instance()->getFrameNum());
	item->doLerp(lerp_factor);
	Point3 i = item->getLerped();

	// Get the camera's location
	Point3 c;
	CameraProcess *cam = CameraProcess::GetCameraProcess();
	if (cam)
		c = cam->GetLerped(lerp_factor, true);
	else
		c = CameraProcess::GetCameraLocation();

	// Screenspace bounding box bottom x coord (RNB x coord)
	gx = (i.x - i.y) / 4;
	// Screenspace bounding box bottom extent  (RNB y coord)
	gy = (i.x + i.y) / 8 - i.z;

	// Screenspace bounding box bottom x coord (RNB x coord)
	gx -= (c.x - c.y) / 4;
	// Screenspace bounding box bottom extent  (RNB y coord)
	gy -= (c.x + c.y) / 8 - c.z;

	return true;
}

void GameMapGump::run() {
	Gump::run();

	// Hold-to-steer: while the left button stays down after a movement
	// click, keep re-routing toward whatever world point is under the
	// cursor. The point under a stationary cursor drifts as the camera
	// follows the avatar, so this naturally keeps walking in the held
	// direction, Diablo-style.
	if (!_clickToMove || !_leftClickMove)
		return;

	// A held movement click that drifts lands in DRAG_CANCELLED (see
	// Mouse::startDragging) — that's the normal steering state. Only a
	// real item drag suspends steering.
	Mouse *mouse = Mouse::get_instance();
	if (!mouse->isMouseDownEvent(Mouse::BUTTON_LEFT) ||
	        (mouse->dragging() != Mouse::DRAG_NOT &&
	         mouse->dragging() != Mouse::DRAG_CANCELLED))
		return;

	MainActor *avatar = getMainActor();
	if (!avatar || Ultima8Engine::get_instance()->isAvatarInStasis())
		return;

	int32 mx, my;
	mouse->getMouseCoords(mx, my);
	ScreenSpaceToGump(mx, my);
	Point3 coords;
	TraceCoordinates(mx, my, coords);

	// Only re-route once the cursor's world point has drifted about a
	// tile from the current goal; if it hasn't (arrived, or the path
	// failed), don't re-path every frame.
	static const int32 kSteerRepathDist = 32;
	int32 dx = coords.x - _leftClickTarget.x;
	int32 dy = coords.y - _leftClickTarget.y;
	if (dx * dx + dy * dy <= kSteerRepathDist * kSteerRepathDist)
		return;

	// Retarget the live pathfinder when there is one — recomputing the
	// path in place keeps the current step animation running, so the walk
	// doesn't hitch on every re-route.
	Kernel *kernel = Kernel::get_instance();
	PathfinderProcess *pf = dynamic_cast<PathfinderProcess *>(kernel->findProcess(
		avatar->getObjId(), PathfinderProcess::PATHFINDER_PROC_TYPE));
	if (pf) {
		pf->retarget(coords);
	} else {
		kernel->addProcess(new PathfinderProcess(avatar, coords, true, true));
	}
	// Even on pathfind failure, remember the attempted goal so an
	// unreachable point isn't re-tried every frame.
	_leftClickTarget = coords;
}

// Pick the closest live hostile actor within `radius` of (x, y), other
// than the avatar themselves. Used by combat-mode left-click to decide
// who to attack at the end of a pathfind. Defined below onMouseUp.
static ObjId findClosestHostileNear(int32 x, int32 y, int radius, const Actor *avatar);

Gump *GameMapGump::onMouseDown(int button, int32 mx, int32 my) {
	int32 sx = mx, sy = my;
	ParentToGump(sx, sy);
	GumpToScreenSpace(sx, sy);

	// Diablo-style point-and-click. Two independent hold modifiers gate it:
	//   'v' (click-to-move): left-click pathfinds to the clicked actor or
	//       spot, with hold-to-steer.
	//   'c' (click-to-attack): the avatar is in combat while the key is
	//       held; a left-click walks into range of the clicked (or nearby)
	//       target and swings, repeating while the button stays held.
	// With neither held, left-click stays vanilla U8 (item drag, look).
	if (button == Mouse::BUTTON_LEFT && is_clickToCast()) {
		// 'x' held: cast the current spell at what was clicked - an actor or
		// item there, else the ground under the cursor.
		Ultima8Engine *eng = Ultima8Engine::get_instance();
		if (eng->canCastSpellNow()) {
			int32 cmx = mx, cmy = my;
			ParentToGump(cmx, cmy);
			Point3 coords;
			const uint16 objID = TraceCoordinates(cmx, cmy, coords);
			eng->castCurrentSpell(objID == kMainActorId ? 0 : objID);
		}
		return this;
	}

	if (button == Mouse::BUTTON_LEFT && (is_clickToAttack() || is_clickToMove())) {
		MainActor *avatar = getMainActor();
		if (avatar && !Ultima8Engine::get_instance()->isAvatarInStasis()) {
			int32 cmx = mx, cmy = my;
			ParentToGump(cmx, cmy);
			Point3 coords;
			uint16 objID = TraceCoordinates(cmx, cmy, coords);
			Kernel *kernel = Kernel::get_instance();

			// Click-to-attack ('c' held): resolve a target and, if found,
			// walk into attack range and start a repeating swing loop.
			if (is_clickToAttack()) {
				ObjId targetId = 0;
				Actor *clicked = getActor(objID);
				if (clicked && clicked != avatar && !clicked->isDead()) {
					// Directly clicked an actor — attack it regardless of
					// alignment. Guards and other neutrals are fair game
					// once you explicitly target them (they turn hostile
					// when struck), matching Diablo's click-to-attack.
					targetId = clicked->getObjId();
				} else {
					// Clicked ground/scenery: auto-target the closest
					// already-hostile actor within ~3 tiles, so a near-miss
					// click still swings at a real threat without picking a
					// neutral bystander.
					targetId = findClosestHostileNear(coords.x, coords.y, 96, avatar);
				}

				if (targetId) {
					kernel->killProcesses(avatar->getObjId(),
					                      PathfinderProcess::PATHFINDER_PROC_TYPE, true);
					kernel->killProcesses(avatar->getObjId(),
					                      ClickAttackProcess::CLICK_ATTACK_PROC_TYPE, true);

					// Hit-mode pathfind: stop at attack range, not adjacent.
					PathfinderProcess *pf = new PathfinderProcess(avatar, targetId, true);
					ProcId pfPid = kernel->addProcess(pf);

					// Swing loop: first swing on arrival, repeating while the
					// left button stays held (and 'c' keeps us in combat).
					ClickAttackProcess *cap = new ClickAttackProcess(avatar, targetId);
					kernel->addProcess(cap);
					cap->waitFor(pfPid);

					// Don't enable hold-to-steer during an attack approach.
					AvatarMoverProcess *ampAtk = Ultima8Engine::get_instance()->getAvatarMoverProcess();
					ampAtk->onMouseDown(button, sx, sy);
					return this;
				}
				// No target while attacking — fall through to move-to-point
				// so 'c' can also reposition the avatar during combat.
			}

			Actor *clickedActor = getActor(objID);
			if (clickedActor == avatar)
				clickedActor = nullptr;

			if (clickedActor && !clickedActor->isDead()) {
				// Pathfind to an actor — stops at adjacent tile.
				kernel->killProcesses(avatar->getObjId(),
				                      PathfinderProcess::PATHFINDER_PROC_TYPE, true);
				kernel->addProcess(new PathfinderProcess(avatar, objID, false, true));
			} else {
				// Retarget a live pathfinder where possible so repeated
				// clicks don't restart the walk cycle mid-step.
				PathfinderProcess *pf = dynamic_cast<PathfinderProcess *>(kernel->findProcess(
					avatar->getObjId(), PathfinderProcess::PATHFINDER_PROC_TYPE));
				if (pf) {
					pf->retarget(coords);
				} else {
					kernel->addProcess(new PathfinderProcess(avatar, coords, true, true));
				}
			}

			_leftClickMove = true;
			_leftClickTarget = coords;

			AvatarMoverProcess *ampLeft = Ultima8Engine::get_instance()->getAvatarMoverProcess();
			ampLeft->onMouseDown(button, sx, sy);
			return this;
		}
	}

	AvatarMoverProcess *amp = Ultima8Engine::get_instance()->getAvatarMoverProcess();
	if (button == Mouse::BUTTON_RIGHT || button == Mouse::BUTTON_LEFT) {
		amp->onMouseDown(button, sx, sy);
	}

	if (button == Mouse::BUTTON_LEFT || button == Mouse::BUTTON_RIGHT ||
	        button == Mouse::BUTTON_MIDDLE) {
		// we take all clicks
		return this;
	}

	return nullptr;
}

void GameMapGump::onMouseUp(int button, int32 mx, int32 my) {
	if (button == Mouse::BUTTON_LEFT)
		_leftClickMove = false;

	AvatarMoverProcess *amp = Ultima8Engine::get_instance()->getAvatarMoverProcess();
	if (button == Mouse::BUTTON_RIGHT || button == Mouse::BUTTON_LEFT) {
		amp->onMouseUp(button);
	}
}

static ObjId findClosestHostileNear(int32 x, int32 y, int radius, const Actor *avatar) {
	UCList itemlist(2);
	LOOPSCRIPT(script, LS_TOKEN_TRUE);
	CurrentMap *cm = World::get_instance()->getCurrentMap();
	cm->areaSearch(&itemlist, script, sizeof(script), nullptr, radius, false, x, y);

	ObjId closest = 0;
	int64 closestD2 = -1;
	for (uint i = 0; i < itemlist.getSize(); i++) {
		Actor *a = getActor(itemlist.getuint16(i));
		if (!a || a == avatar || a->isDead())
			continue;
		if ((a->getEnemyAlignment() & avatar->getAlignment()) == 0)
			continue;
		Point3 pt = a->getLocation();
		int64 dx = pt.x - x;
		int64 dy = pt.y - y;
		int64 d2 = dx * dx + dy * dy;
		if (closestD2 < 0 || d2 < closestD2) {
			closestD2 = d2;
			closest = a->getObjId();
		}
	}
	return closest;
}

void GameMapGump::onMouseClick(int button, int32 mx, int32 my) {
	switch (button) {
	case Mouse::BUTTON_LEFT: {
		// In click-to-move mode the left-click pathfind is fired on
		// mouse-down (see onMouseDown); swallow the click here so it
		// doesn't also "look". Otherwise fall back to vanilla U8 look.
		if (is_clickToMove() || is_clickToCast())
			break;

		MainActor *avatar = getMainActor();
		if (avatar->isInCombat()) break;

		if (Mouse::get_instance()->isMouseDownEvent(Mouse::BUTTON_RIGHT)) break;

		uint16 objID = TraceObjId(mx, my);
		Item *item = getItem(objID);
		if (item) {
			debugC(kDebugObject, "%s", item->dumpInfo().c_str());

			if (Ultima8Engine::get_instance()->isAvatarInStasis()) {
				debugC(kDebugObject, "Can't look: avatarInStasis");
			} else {
				item->callUsecodeEvent_look();
			}
		}
		break;
	}
	case Mouse::BUTTON_MIDDLE: {
		ParentToGump(mx, my);

		Point3 coords;
		uint16 objID = TraceCoordinates(mx, my, coords);
		Item *item = getItem(objID);
		if (item) {
			debugC(kDebugObject, "%s", item->dumpInfo().c_str());

			if (Ultima8Engine::get_instance()->isAvatarInStasis()) {
				debugC(kDebugObject, "Can't move: avatarInStasis");
			} else {
				Actor *avatarControlled = getControlledActor();
				PathfinderProcess *pfp = new PathfinderProcess(avatarControlled, coords);
				Kernel::get_instance()->killProcesses(avatarControlled->getObjId(), PathfinderProcess::PATHFINDER_PROC_TYPE, true);
				Kernel::get_instance()->addProcess(pfp);
			}
		}
	}
	default:
		break;
	}
}

void GameMapGump::onMouseDouble(int button, int32 mx, int32 my) {
	MainActor *avatar = getMainActor();
	switch (button) {
	case Mouse::BUTTON_LEFT: {
		if (avatar->isInCombat() || is_clickToCast()) break;

		if (Mouse::get_instance()->isMouseDownEvent(Mouse::BUTTON_RIGHT)) break;

		uint16 objID = TraceObjId(mx, my);
		Item *item = getItem(objID);
		if (item) {
			debugC(kDebugObject, "%s", item->dumpInfo().c_str());

			int range = 128; // CONSTANT!
			if (GAME_IS_CRUSADER) {
				range = 512;
			}

			if (Ultima8Engine::get_instance()->isAvatarInStasis()) {
				debugC(kDebugObject, "Can't use: avatarInStasis");
				break;
			}

			if (dynamic_cast<Actor *>(item) ||
			        avatar->canReach(item, range)) {
				// call the 'use' event
				item->use();
			} else {
				Mouse::get_instance()->flashCrossCursor();
			}
		}
		break;
	}
	default:
		break;
	}
}

void GameMapGump::IncSortOrder(int count) {
	_displayList->IncSortLimit(count);
}

bool GameMapGump::StartDraggingItem(Item *item, int mx, int my) {
//	ParentToGump(mx, my);

	bool hackMover = Ultima8Engine::get_instance()->isHackMoverEnabled();
	if (!hackMover) {
		if (!item->canDrag())
			return false;

		MainActor *avatar = getMainActor();
		if (!avatar->canReach(item, 128))
			return false;  // CONSTANT!
	}

	// get item offset
	int32 itemx = 0;
	int32 itemy = 0;
	GetLocationOfItem(item->getObjId(), itemx, itemy);
	Mouse::get_instance()->setDraggingOffset(mx - itemx, my - itemy);

	return true;
}

bool GameMapGump::DraggingItem(Item *item, int mx, int my) {
	// determine target location and set dragging_x/y/z
	int32 dox, doy;
	Mouse::get_instance()->getDraggingOffset(dox, doy);

	_draggingShape = item->getShape();
	_draggingFrame = item->getFrame();
	_draggingFlags = item->getFlags();
	_displayDragging = true;

	// determine if item can be dropped here

	ObjId trace = TraceCoordinates(mx, my, _draggingPos, dox, doy, item);
	if (!trace)
		return false;

	MainActor *avatar = getMainActor();
	if (trace == kMainActorId) { // dropping on self
		ObjId bp = avatar->getEquip(ShapeInfo::SE_BACKPACK);
		Container *backpack = getContainer(bp);
		return  backpack->CanAddItem(item, true);
	}

	bool hackMover = Ultima8Engine::get_instance()->isHackMoverEnabled();
	if (hackMover) {
		Mouse::get_instance()->setMouseCursor(Mouse::MOUSE_TARGET);
		return true;
	}

	bool throwing = false;
	if (!avatar->canReach(item, 128, // CONSTANT!
	                      _draggingPos.x, _draggingPos.y, _draggingPos.z)) {
		// can't reach, so see if we can throw
		int throwrange = item->getThrowRange();
		if (throwrange && avatar->canReach(item, throwrange, _draggingPos.x,
										   _draggingPos.y, _draggingPos.z)) {
			int speed = 64 - item->getTotalWeight() + avatar->getStr();
			if (speed < 1) speed = 1;
			Point3 pt = avatar->getLocation();
			MissileTracker t(item, 1, pt.x, pt.y, pt.z,
							 _draggingPos.x, _draggingPos.y, _draggingPos.z,
							 speed, 4);
			if (t.isPathClear())
				throwing = true;
			else
				return false;
		} else {
			return false;
		}
	}

	if (!item->canExistAt(_draggingPos))
		return false;

	if (throwing)
		Mouse::get_instance()->setMouseCursor(Mouse::MOUSE_TARGET);

	return true;
}

void GameMapGump::DraggingItemLeftGump(Item *item) {
	_displayDragging = false;
}


void GameMapGump::StopDraggingItem(Item *item, bool moved) {
	_displayDragging = false;

	if (!moved) return; // nothing to do

	// make items on top of item fall and call release on supporting items
	item->grab();
}

void GameMapGump::DropItem(Item *item, int mx, int my) {
	int32 dox, doy;
	Mouse::get_instance()->getDraggingOffset(dox, doy);

	_displayDragging = false;
	Actor *avatar = getMainActor();

	ObjId trace = TraceCoordinates(mx, my, _draggingPos, dox, doy, item);
	Item *targetitem = getItem(trace);
	bool canReach = avatar->canReach(item, 128, // CONSTANT!
									_draggingPos.x, _draggingPos.y, _draggingPos.z);

	bool hackMover = Ultima8Engine::get_instance()->isHackMoverEnabled();
	if (hackMover)
		canReach = true;

	if (item->getShapeInfo()->hasQuantity()) {
		if (item->getQuality() > 1) {
			// more than one, so see if we should ask if we should split it up
			Item *splittarget = nullptr;

			// also try to combine
			if (canReach && targetitem && item->canMergeWith(targetitem)) {
				splittarget = targetitem;
			}

			if (!splittarget) {
				// create new item
				splittarget = ItemFactory::createItem(
					item->getShape(), item->getFrame(), 0,
					item->getFlags() & (Item::FLG_DISPOSABLE | Item::FLG_OWNED | Item::FLG_INVISIBLE | Item::FLG_FLIPPED | Item::FLG_FAST_ONLY | Item::FLG_LOW_FRICTION), item->getNpcNum(), item->getMapNum(),
					item->getExtFlags() & (Item::EXT_SPRITE | Item::EXT_HIGHLIGHT | Item::EXT_TRANSPARENT), true);
				if (!splittarget) {
					warning("ContainerGump failed to create item (%u,%u) while splitting",
							item->getShape(), item->getFrame());
					return;
				}
			}

			SliderGump *slidergump = new SliderGump(100, 100,
													0, item->getQuality(),
													item->getQuality());
			slidergump->InitGump(0);
			slidergump->CreateNotifier(); // manually create notifier
			Process *notifier = slidergump->GetNotifyProcess();
			SplitItemProcess *splitproc = new SplitItemProcess(item, splittarget);
			Kernel::get_instance()->addProcess(splitproc);
			splitproc->waitFor(notifier);
			item = splittarget;
		} else {
			// try to combine items
			if (canReach && targetitem && item->canMergeWith(targetitem)) {
				uint16 newquant = targetitem->getQuality() + item->getQuality();
				if (newquant > Item::MAX_QUANTITY) {
					item->setQuality(newquant - Item::MAX_QUANTITY);
					targetitem->setQuality(Item::MAX_QUANTITY);
					// maybe this isn't needed? original doesn't do it here..
					targetitem->callUsecodeEvent_combine();
				} else {
					targetitem->setQuality(newquant);
					targetitem->callUsecodeEvent_combine();
					// combined, so delete other
					item->destroy();
				}
				return;
			}
		}
	}

	if (trace == kMainActorId) { // dropping on self
		ObjId bp = avatar->getEquip(ShapeInfo::SE_BACKPACK);
		Container *backpack = getContainer(bp);
		if (backpack && item->moveToContainer(backpack)) {
			debugC(kDebugObject, "Dropped item in backpack");
			item->randomGumpLocation();
			return;
		}
	}

	if (!canReach) {
		// can't reach, so throw
		debugC(kDebugObject, "Throwing item to (%d, %d, %d)",
			   _draggingPos.x, _draggingPos.y, _draggingPos.z);
		int speed = 64 - item->getTotalWeight() + avatar->getStr();
		if (speed < 1)
			speed = 1;
		Point3 pt = avatar->getLocation();
		// CHECKME: correct position to throw from?
		// CHECKME: correct events triggered when doing this move?
		item->move(pt.x, pt.y, pt.z + 24);
		int32 tx, ty;
		tx = _draggingPos.x;
		ty = _draggingPos.y;
		int inaccuracy = 4 * (30 - avatar->getDex());
		if (inaccuracy < 20)
			inaccuracy = 20; // just in case dex > 25

		Common::RandomSource &rs = Ultima8Engine::get_instance()->getRandomSource();
		tx += rs.getRandomNumberRngSigned(-inaccuracy, inaccuracy);
		ty += rs.getRandomNumberRngSigned(-inaccuracy, inaccuracy);
		MissileTracker t(item, 1, tx, ty, _draggingPos.z,
		                 speed, 4);
		t.launchItem();

		Direction dir = Direction_GetWorldDir(_draggingPos.y - pt.y,
											  _draggingPos.x - pt.x,
											   dirmode_8dirs);
		avatar->doAnim(Animation::stand, dir);
	} else {
		debugC(kDebugObject, "Dropping item at (%d, %d, %d)",
			   _draggingPos.x, _draggingPos.y, _draggingPos.z);

		// CHECKME: collideMove and grab (in StopDraggingItem)
		// both call release on supporting items.

		item->collideMove(_draggingPos.x, _draggingPos.y, _draggingPos.z,
		                  true, true); // teleport item
		item->fall();
	}
}

void GameMapGump::RenderSurfaceChanged() {
	// Resize the desktop gump to match the parent
	Common::Rect32 new_dims = _parent->getDims();
	_dims.setWidth(new_dims.width());
	_dims.setHeight(new_dims.height());

	// Offset the gump. We want 0,0 to be the centre
	_dims.moveTo(-_dims.width() / 2, -_dims.height() / 2);

	Gump::RenderSurfaceChanged();
}

void GameMapGump::saveData(Common::WriteStream *ws) {
	warning("Trying to save GameMapGump");
}

bool GameMapGump::loadData(Common::ReadStream *rs, uint32 version) {
	warning("Trying to load GameMapGump");

	return false;
}

} // End of namespace Ultima8
} // End of namespace Ultima
