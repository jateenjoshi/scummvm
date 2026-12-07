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

#include "common/hashmap.h"
#include "common/str.h"
#include "ultima/ultima8/world/village_generator.h"

namespace Ultima {
namespace Ultima8 {

namespace {

const int32 OX = 8192, OY = 8192, Z = 48;   // the village's corner and ground height
const int T = 128;                          // tile
const int C = 32;                           // wall / furniture grid
const int B = 3;                            // the woods round the edge

// ---------------------------------------------------------------- random --
struct Rng {
	uint64 _s;
	explicit Rng(uint32 seed) : _s(((uint64)seed << 1) ^ 0xD1B54A32D192ED03ULL) {
		for (int i = 0; i < 8; i++)
			next();
	}
	uint32 next() {
		_s ^= _s >> 12; _s ^= _s << 25; _s ^= _s >> 27;
		return (uint32)((_s * 0x2545F4914F6CDD1DULL) >> 32);
	}
	double roll() { return next() / 4294967296.0; }
	int between(int a, int b) { return a + (int)(next() % (uint32)(b - a + 1)); }   // [a, b]
	int below(int a, int b) { return a + (int)(next() % (uint32)(b - a)); }         // [a, b)
	template<class V> typename V::value_type pick(const V &v) { return v[below(0, v.size())]; }
	int weighted(const double *w, int n) {
		double t = 0;
		for (int i = 0; i < n; i++)
			t += w[i];
		double r = roll() * t;
		for (int i = 0; i < n; i++) {
			if (r < w[i])
				return i;
			r -= w[i];
		}
		return n - 1;
	}
	template<class V> void shuffle(V &v) {
		for (int i = (int)v.size() - 1; i > 0; i--)
			SWAP(v[i], v[below(0, i + 1)]);
	}
};
template<class T> Common::Array<T> arr(std::initializer_list<T> l) {
	Common::Array<T> a;
	for (const T &x : l)
		a.push_back(x);
	return a;
}

uint32 cellKey(int x, int y) { return ((uint32)(x + 256) << 12) | (uint32)(y + 256); }

// ---------------------------------------------------------------- pieces --
// Building styles (learned from West Tenebrae): timber houses and stone
// cottages. Wall frames by the side whose face is seen ('I' inner walls).
struct FrameUse { uint16 _shape; char _side; uint8 _frame; uint8 _weight; };
const FrameUse kTimberFrames[] = {
	{149, 'N', 1, 32}, {149, 'N', 6, 16}, {149, 'N', 0, 12}, {150, 'N', 0, 1}, {151, 'N', 0, 1},
	{149, 'S', 3, 24}, {149, 'S', 2, 24}, {149, 'S', 4, 13}, {151, 'S', 1, 1},
	{145, 'W', 0, 36}, {145, 'W', 1, 27}, {145, 'W', 6, 9}, {146, 'W', 0, 1}, {147, 'W', 0, 1},
	{145, 'E', 2, 31}, {145, 'E', 3, 29}, {145, 'E', 5, 25}, {146, 'E', 0, 2}, {146, 'E', 1, 1}, {147, 'E', 1, 1},
	{149, 'I', 0, 8}, {149, 'I', 1, 8}, {150, 'I', 0, 1}, {151, 'I', 0, 1},
	{145, 'I', 1, 8}, {145, 'I', 0, 7}, {146, 'I', 0, 1}, {147, 'I', 0, 1},
};
const FrameUse kStoneFrames[] = {
	{15, 'N', 1, 56}, {15, 'N', 0, 23}, {14, 'N', 0, 1}, {13, 'N', 0, 1},
	{15, 'S', 1, 35}, {15, 'S', 2, 21}, {15, 'S', 3, 11}, {14, 'S', 0, 9}, {14, 'S', 1, 8}, {13, 'S', 1, 25}, {13, 'S', 0, 7},
	{10, 'W', 1, 61}, {10, 'W', 5, 9}, {8, 'W', 0, 1}, {7, 'W', 0, 1},
	{10, 'E', 2, 32}, {10, 'E', 1, 29}, {10, 'E', 3, 5}, {10, 'E', 4, 4}, {8, 'E', 0, 14}, {8, 'E', 1, 14}, {7, 'E', 0, 16}, {7, 'E', 1, 7},
	{15, 'I', 1, 1}, {15, 'I', 0, 1}, {14, 'I', 0, 1}, {13, 'I', 0, 1}, {10, 'I', 1, 1}, {8, 'I', 0, 1}, {7, 'I', 0, 1},
};
enum Post { kPostNW, kPostNE, kPostSW, kPostSE, kPostJamb, kPostJoin };
struct Style {
	uint16 _floor; uint8 _floorFrames[2]; uint16 _post;
	uint16 _xw[5], _yw[5];                    // wall piece by length in cells (2-4)
	const FrameUse *_frames; int _nframes;
	bool _southThree;                         // a 96-long piece is fine on the south face
	uint8 _pf[6];                             // post frames by Post
};
const Style kTimber = {163, {0, 1}, 148, {0, 0, 151, 150, 149}, {0, 0, 147, 146, 145},
                       kTimberFrames, ARRAYSIZE(kTimberFrames), false, {8, 8, 3, 21, 1, 7}};
const Style kStone = {35, {2, 3}, 12, {0, 0, 13, 14, 15}, {0, 0, 7, 8, 10},
                      kStoneFrames, ARRAYSIZE(kStoneFrames), true, {2, 2, 1, 4, 0, 0}};

enum Use { kLiving, kCottage, kBed, kKitchen, kStore, kBarn, kTavernHall, kShopRoom, kForge, kWeave };
enum Role { kHome, kFarm, kTavern, kShop, kSmithy, kWeaver, kNumRoles };
enum Kind { kCottageK, kLonghouse, kFarmStore, kDeep, kLHouse, kFarmBarn, kTavernK, kShopK, kSmithyK, kWeaverK };
struct KindRange { Kind _kind; int _lo, _hi, _d; };
const KindRange kHomeKinds[] = {{kCottageK, 4, 5, 4}, {kLonghouse, 6, 8, 4}, {kDeep, 5, 7, 8}, {kLHouse, 6, 8, 8}};
const KindRange kFarmKinds[] = {{kFarmStore, 6, 8, 4}, {kFarmBarn, 6, 8, 8}, {kCottageK, 5, 6, 4}, {kDeep, 6, 7, 8}};
const KindRange kTavernKinds[] = {{kTavernK, 8, 9, 8}};
const KindRange kShopKinds[] = {{kShopK, 5, 7, 4}};
const KindRange kSmithyKinds[] = {{kSmithyK, 6, 8, 4}};
const KindRange kWeaverKinds[] = {{kWeaverK, 6, 8, 4}};

struct Block { int _tx, _ty, _w, _d; };
struct Wall { char _axis; int _at, _c0, _c1; };
struct Door { char _axis; int _at, _c; };
struct Room { int _c0, _r0, _c1, _r1; Use _use; };
struct Plan {
	Common::Array<Block> _blocks;
	Common::Array<Wall> _walls;
	Common::Array<Door> _doors;          // [0]: the front door
	Common::Array<Room> _rooms;
};

class Village;

// ------------------------------------------------------------- buildings --
class Builder {
public:
	Builder(Rng &rng, Common::Array<CaveItem> &out) : _rng(rng), _out(out) {}
	void put(int sh, int fr, int32 x, int32 y, int32 z, uint16 q = 0, int16 mn = -1) {
		CaveItem it;
		it._shape = sh; it._frame = fr; it._x = x; it._y = y; it._z = z; it._quality = q; it._mapNum = mn;
		_out.push_back(it);
	}

	// A plan for a kind of building in a w x d tile footprint, the front door
	// in a south wall
	Plan planFor(Kind kind, int w, int d) {
		Plan p;
		const int W = w * 4, D = d * 4;
		auto rect = [&](int tx, int ty, int bw, int bd, Use u) {
			Room r = {tx * 4 + 1, ty * 4 + 1, (tx + bw) * 4 - 2, (ty + bd) * 4 - 2, u};
			return r;
		};
		auto front = [&](int tx, int bw, int ty, int bd) {
			const int lo = tx * 4 + 2, hi = (tx + bw) * 4 - 7;
			Door dr = {'x', (ty + bd) * 4 - 1, _rng.between(lo, MAX(lo, hi))};
			return dr;
		};
		auto blk = [](int tx, int ty, int w_, int d_) { Block b = {tx, ty, w_, d_}; return b; };
		auto wall = [](char a, int at, int c0, int c1) { Wall wl = {a, at, c0, c1}; return wl; };
		auto door = [](char a, int at, int c) { Door dr = {a, at, c}; return dr; };
		auto room = [](int c0, int r0, int c1, int r1, Use u) { Room r = {c0, r0, c1, r1, u}; return r; };
		switch (kind) {
		case kCottageK:
			p._blocks.push_back(blk(0, 0, w, 4));
			p._doors.push_back(front(0, w, 0, 4));
			p._rooms.push_back(rect(0, 0, w, 4, kCottage));
			break;
		case kShopK:
			p._blocks.push_back(blk(0, 0, w, 4));
			p._doors.push_back(front(0, w, 0, 4));
			p._rooms.push_back(rect(0, 0, w, 4, kShopRoom));
			break;
		case kLonghouse: case kFarmStore: case kSmithyK: case kWeaverK: {   // two rooms side by side
			const int split = _rng.between(2, w - 2) * 4 + (_rng.roll() < 0.5 ? 0 : 2);
			Use work = kind == kSmithyK ? kForge : kind == kWeaverK ? kWeave : kLiving;
			Use west = kind == kFarmStore ? kStore : kBed, east = kind == kFarmStore ? kKitchen : work;
			if (_rng.roll() < 0.5)
				SWAP(west, east);
			const int doorWall = _rng.between(2, 9);
			p._blocks.push_back(blk(0, 0, w, 4));
			p._walls.push_back(wall('y', split, 0, D - 1));
			p._rooms.push_back(room(1, 1, split - 1, 14, west));
			p._rooms.push_back(room(split + 1, 1, W - 2, 14, east));
			const bool eastSide = W - 2 - split >= 8;
			const int lo = eastSide ? split + 2 : 2, hi = eastSide ? W - 7 : split - 7;
			p._doors.push_back(door('x', 15, _rng.between(lo, MAX(lo, hi))));
			p._doors.push_back(door('y', split, doorWall));
			break;
		}
		case kDeep: {                                             // front room, bedrooms behind
			p._blocks.push_back(blk(0, 0, w, 8));
			p._walls.push_back(wall('x', 16, 0, W - 1));
			p._rooms.push_back(room(1, 17, W - 2, 30, kLiving));
			p._doors.push_back(front(0, w, 0, 8));
			p._doors.push_back(door('x', 16, _rng.between(2, W - 7)));
			if (w >= 6 && _rng.roll() < 0.7) {
				const int split = _rng.between(2, w - 2) * 4;
				p._walls.push_back(wall('y', split, 0, 16));
				p._rooms.push_back(room(1, 1, split - 1, 15, kBed));
				p._rooms.push_back(room(split + 1, 1, W - 2, 15, _rng.roll() < 0.5 ? kBed : kStore));
				p._doors[1] = door('x', 16, _rng.between(2, MAX(2, split - 7)));
				p._doors.push_back(door('x', 16, _rng.between(split + 2, MAX(split + 2, W - 7))));
			} else {
				p._rooms.push_back(room(1, 1, W - 2, 15, kBed));
			}
			break;
		}
		case kLHouse: case kFarmBarn: {                           // main block in front, a wing behind one end
			const int ww = 4;
			const bool east = _rng.roll() < 0.5;
			const int wx = east ? w - ww : 0;
			const Use wingUse = kind == kLHouse ? kBed : kBarn, mainUse = kind == kLHouse ? kLiving : kKitchen;
			p._blocks.push_back(blk(0, 4, w, 4));
			p._blocks.push_back(blk(wx, 0, ww, 4));
			p._walls.push_back(wall('x', 16, wx * 4, (wx + ww) * 4 - 1));
			p._doors.push_back(front(0, w, 4, 4));
			p._doors.push_back(door('x', 16, wx * 4 + _rng.between(2, ww * 4 - 7)));
			p._rooms.push_back(room(1, 17, W - 2, 30, mainUse));
			p._rooms.push_back(room(wx * 4 + 1, 1, (wx + ww) * 4 - 2, 15, wingUse));
			if (kind == kFarmBarn && w >= 7) {                    // and a store room at the other end
				const int split = east ? 3 * 4 : (w - 3) * 4;
				p._walls.push_back(wall('y', split, 16, 31));
				p._rooms[0] = east ? room(split + 1, 17, W - 2, 30, mainUse) : room(1, 17, split - 1, 30, mainUse);
				p._rooms.push_back(east ? room(1, 17, split - 1, 30, kStore) : room(split + 1, 17, W - 2, 30, kStore));
				p._doors.push_back(door('y', split, 17 + _rng.between(1, 5)));
				const int lo = east ? split + 2 : 2, hi = east ? W - 7 : split - 7;
				p._doors[0] = door('x', 31, _rng.between(lo, MAX(lo, hi)));
			}
			break;
		}
		case kTavernK: {                                          // a big hall, a storeroom behind
			const int back = _rng.between(8, 11);
			p._blocks.push_back(blk(0, 0, w, d));
			p._walls.push_back(wall('x', back, 0, W - 1));
			p._doors.push_back(front(0, w, 0, d));
			p._doors.push_back(door('x', back, _rng.between(2, W - 7)));
			p._rooms.push_back(room(1, back + 1, W - 2, D - 2, kTavernHall));
			p._rooms.push_back(room(1, 1, W - 2, back - 1, kStore));
			break;
		}
		}
		return p;
	}

	// Move the front door to the 'side' wall (S as planned, N, E or W), into the
	// front-most room that reaches it; false if there is none
	bool setFront(Plan &p, char side, int w, int d) {
		if (side == 'S')
			return true;
		const int W = w * 4;
		auto inTiles = [&](int tx, int ty) {
			for (const Block &b : p._blocks)
				if (tx >= b._tx && tx < b._tx + b._w && ty >= b._ty && ty < b._ty + b._d)
					return true;
			return false;
		};
		if (side == 'E' || side == 'W') {
			const int col = side == 'E' ? W - 1 : 0;
			const Room *best = nullptr;
			for (const Room &r : p._rooms) {
				const bool edge = side == 'E' ? r._c1 == W - 2 : r._c0 == 1;
				if (!edge || r._r1 - r._r0 < 6 || r._use == kBarn)
					continue;
				bool all = true;
				for (int y = r._r0; y <= r._r1 && all; y++)
					all = inTiles(col / 4, y / 4);
				if (all && (!best || r._r1 > best->_r1))
					best = &r;
			}
			if (!best)
				return false;
			Door dr = {'y', col, _rng.between(best->_r0 + 1, best->_r1 - 4)};
			p._doors[0] = dr;
		} else {
			Common::Array<const Room *> cand;
			for (const Room &r : p._rooms)
				if (r._r0 == 1 && r._c1 - r._c0 >= 6 && r._use != kBarn)
					cand.push_back(&r);
			if (cand.empty())
				return false;
			const Room *r = cand[_rng.below(0, cand.size())];
			Door dr = {'x', 0, _rng.between(r->_c0 + 1, r->_c1 - 4)};
			p._doors[0] = dr;
		}
		return true;
	}

	// Put the building up at (X0, Y0); returns its front door (outside face)
	void build(int32 X0, int32 Y0, const Plan &p, bool stone, int32 &doorX, int32 &doorY);

private:
	Rng &_rng;
	Common::Array<CaveItem> &_out;

	int splitPiece(int n, bool threeOk) {
		// a run of n cells -> a piece of 4/3/2 cells (never leaving 1), or a 1-cell post
		int opts[3], w[3], k = 0;
		for (int p = 4; p >= 2; p--)
			if (p <= n && n - p != 1 && (p != 3 || threeOk)) {
				opts[k] = p; w[k] = p == 4 ? 6 : p == 3 ? 3 : 2; k++;
			}
		if (!k)
			return n >= 2 ? 2 : 1;
		double wd[3] = {(double)w[0], (double)w[1], (double)w[2]};
		return opts[_rng.weighted(wd, k)];
	}
	void splitRun(int n, bool threeOk, Common::Array<int> &parts) {
		parts.clear();
		while (n > 0) {
			const int p = splitPiece(n, threeOk);
			parts.push_back(p);
			n -= p;
		}
		_rng.shuffle(parts);
	}
	int wallFrame(const Style &s, int shape, char side) {
		for (int pass = 0; pass < 2; pass++) {
			const char want = pass ? (side == 'I' ? 'N' : side) : side;
			double w[16];
			uint8 f[16];
			int k = 0;
			for (int i = 0; i < s._nframes && k < 16; i++)
				if (s._frames[i]._shape == shape && s._frames[i]._side == want) {
					w[k] = s._frames[i]._weight; f[k] = s._frames[i]._frame; k++;
				}
			if (k)
				return f[_rng.weighted(w, k)];
		}
		return 0;
	}
	void furnish(const Room &room, Common::HashMap<uint32, bool> &occ, Common::HashMap<uint32, bool> &furn,
	             int32 X0, int32 Y0);
};

// ------------------------------------------------------------- furniture --
struct OnTopSize { uint16 _shape; uint8 _w, _h; };
const OnTopSize kOnTopSize[] = {{537, 2, 3}, {624, 1, 3}, {540, 1, 3}, {243, 2, 1}, {244, 2, 1}};

void Builder::furnish(const Room &rm, Common::HashMap<uint32, bool> &occ, Common::HashMap<uint32, bool> &furn,
                      int32 X0, int32 Y0) {
	const int c0 = rm._c0, r0 = rm._r0, c1 = rm._c1, r1 = rm._r1;
	auto busy = [&](int x, int y) { return occ.contains(cellKey(x, y)) || furn.contains(cellKey(x, y)); };
	// margins: N/W can touch the walls; S/E keep a cell clear (those walls hide what is behind)
	auto fits = [&](int cx, int cy, int w, int h, int mN, int mW, bool halo) {
		if (cx < c0 + mW || cy < r0 + mN || cx + w - 1 > c1 - 1 || cy + h - 1 > r1 - 1)
			return false;
		for (int x = cx; x < cx + w; x++)
			for (int y = cy; y < cy + h; y++)
				if (busy(x, y))
					return false;
		if (!halo)
			return true;
		const int g = w * h >= 9 ? 2 : 1;      // big pieces two cells (on the view's diagonal one still looks like a heap)
		for (int x = cx - g; x < cx + w + g; x++)
			for (int y = cy - g; y < cy + h + g; y++)
				if (furn.contains(cellKey(x, y)))
					return false;
		return true;
	};
	struct At { int _x, _y; bool _ok; };
	auto place = [&](int sh, int fr, int w, int h, int cx, int cy, int z) {
		for (int x = cx; x < cx + w; x++)
			for (int y = cy; y < cy + h; y++)
				furn[cellKey(x, y)] = true;
		put(sh, fr, X0 + (cx + w) * C - 1, Y0 + (cy + h) * C - 1, Z + z);
		At a = {cx, cy, true};
		return a;
	};
	auto add = [&](int sh, int fr, int w, int h, char where, int z) {
		Common::Array<At> spots;
		if (where == 'N') {
			for (int x = c0; x <= c1; x++) { At a = {x, r0, true}; spots.push_back(a); }
		} else if (where == 'W') {
			for (int y = r0; y <= r1; y++) { At a = {c0, y, true}; spots.push_back(a); }
		} else {
			for (int x = c0 + 1; x < c1; x++)
				for (int y = r0 + 1; y < r1; y++) { At a = {x, y, true}; spots.push_back(a); }
		}
		_rng.shuffle(spots);
		for (const At &s : spots)
			if (fits(s._x, s._y, w, h, where == 'M' ? 1 : 0, where == 'M' ? 1 : 0, true))
				return place(sh, fr, w, h, s._x, s._y, z);
		At none = {0, 0, false};
		return none;
	};
	auto onTop = [&](int sh, const Common::Array<int> &frames, At at, int w, int h, int z, int n) {
		int iw = 1, ih = 1;
		for (const OnTopSize &o : kOnTopSize)
			if (o._shape == sh) { iw = o._w; ih = o._h; }
		for (int i = 0; i < n; i++) {
			const int x = at._x + _rng.below(iw - 1, MAX(iw, w)), y = at._y + _rng.below(ih - 1, MAX(ih, h));
			put(sh, _rng.pick(frames), X0 + (x + 1) * C - 1, Y0 + (y + 1) * C - 1, Z + z);
		}
	};
	struct Tbl { At _at; int _w, _h; };
	auto table = [&](bool big, int chLo, int chHi) {
		At t = big ? add(263, 0, 4, 4, 'M', 0) : add(225, 0, 7, 3, 'M', 0);
		if (!t._ok) {
			t = add(263, 0, 4, 4, 'M', 0);
			big = true;
		}
		Tbl r = {t, big ? 4 : 7, big ? 4 : 3};
		if (!t._ok)
			return r;
		const int w = r._w, h = r._h, cx = t._x, cy = t._y;
		int seats[4][3] = {{cx - 2, cy + h / 2 - 1, 7}, {cx + w, cy + h / 2 - 1, 3}, {cx + 1, cy - 2, 2}, {cx + w - 3, cy + h, 5}};
		for (int i = 3; i > 0; i--) {
			const int j = _rng.below(0, i + 1);
			for (int k = 0; k < 3; k++)
				SWAP(seats[i][k], seats[j][k]);
		}
		const int n = _rng.between(chLo, chHi);
		for (int i = 0; i < n; i++) {
			const int sx = seats[i][0], sy = seats[i][1];
			if (!fits(sx, sy, 2, 2, 0, 0, false))
				continue;
			bool lonely = true;     // only its own table beside it
			for (int x = sx - 1; x < sx + 3 && lonely; x++)
				for (int y = sy - 1; y < sy + 3 && lonely; y++)
					if (furn.contains(cellKey(x, y)) && !(x >= cx && x < cx + w && y >= cy && y < cy + h))
						lonely = false;
			if (lonely)
				place(222, seats[i][2], 2, 2, sx, sy, 0);
		}
		return r;
	};
	auto dress = [&]() {
		const int32 wy = Y0 + r0 * C;                                    // the room's north wall face
		const int x = _rng.between(c0 + 1, MAX(c0 + 1, c1 - 3));
		if (_rng.roll() < 0.55)
			put(329, _rng.pick(arr<int>({1, 4, 2, 5, 3})), X0 + (x + 3) * C - 1, wy, Z);           // tapestry
		else
			put(236, _rng.pick(arr<int>({1, 4, 3, 5})), X0 + (x + 2) * C - 1, wy, Z + 8);         // painting
		if (_rng.roll() < 0.7) {
			const int lx = _rng.between(c0, MAX(c0, c1 - 3));
			put(314, _rng.below(0, 3), X0 + (lx + 3) * C - 1, wy + 31, Z + 24);                  // wall lamp
		}
	};
	auto bed = [&](int n) {
		for (int i = 0; i < n; i++)
			if (!(_rng.roll() < 0.5 && add(175, _rng.roll() < 0.5 ? 4 : 2, 6, 3, 'N', 0)._ok))
				add(196, _rng.roll() < 0.5 ? 1 : 3, 3, 6, 'W', 0);
	};
	auto hearth = [&]() {
		const double r = _rng.roll();
		if (r < 0.4) add(277, _rng.roll() < 0.5 ? 1 : 4, 4, 2, 'N', 0);          // fireplace
		else if (r < 0.8) add(280, 1, 3, 3, 'N', 0);                             // oven
		else add(276, _rng.roll() < 0.5 ? 1 : 4, 2, 4, 'W', 0);                  // fireplace on the west wall
	};
	auto barrel = [&](const char *where) { add(115, _rng.below(0, 2), 2, 2, where[_rng.below(0, strlen(where))], 0); };
	auto sack = [&](const char *where) { add(333, _rng.below(0, 2), 2, 2, where[_rng.below(0, strlen(where))], 0); };
	const Common::Array<int> f01 = arr<int>({0, 1}), f012 = arr<int>({0, 1, 2});

	switch (rm._use) {
	case kLiving: case kCottage: {
		hearth();
		Tbl t = table(_rng.roll() < 0.3, 2, 4);
		if (t._at._ok) {
			onTop(537, f01, t._at, t._w, t._h, 16, 1);
			if (_rng.roll() < 0.6)
				onTop(_rng.pick(arr<int>({182, 183, 180, 178})), f012, t._at, t._w, t._h, 16, _rng.between(1, 2));
		}
		if (rm._use == kCottage) {
			bed(1);
			add(327, _rng.below(0, 2), 2, 2, 'N', 0);
		}
		if (_rng.roll() < 0.5) add(283, _rng.pick(arr<int>({0, 1, 3})), 3, 2, 'N', 32);   // shelf
		if (_rng.roll() < 0.5) add(231, 0, 1, 7, 'W', 0);                                 // bench
		for (int i = _rng.between(0, 2); i > 0; i--) barrel("NW");
		if (_rng.roll() < 0.4) add(117, 0, 2, 3, 'W', 0);
		dress();
		break;
	}
	case kBed:
		bed(_rng.pick(arr<int>({1, 1, 2})));
		add(327, _rng.below(0, 2), 2, 2, 'N', 0);
		if (_rng.roll() < 0.7) add(307, 0, 4, 2, 'N', 0);                                 // wardrobe
		if (_rng.roll() < 0.6) add(_rng.roll() < 0.5 ? 117 : 673, 0, 2, 3, 'W', 0);       // chest
		if (_rng.roll() < 0.4) add(453, 0, 1, 1, 'N', 0);                                 // tall candle
		if (_rng.roll() < 0.3) add(208, _rng.below(0, 3), 3, 5, 'M', 0);                  // desk
		dress();
		break;
	case kKitchen: {
		add(280, 1, 3, 3, 'N', 0);                                                        // oven
		Tbl t = table(false, 1, 3);
		if (t._at._ok) {
			onTop(_rng.roll() < 0.5 ? 537 : 538, arr<int>({0, 1, 16, 17}), t._at, t._w, t._h, 16, 2);
			onTop(_rng.pick(arr<int>({182, 183, 176})), f012, t._at, t._w, t._h, 16, 1);
		}
		for (int i = _rng.between(1, 3); i > 0; i--) barrel("NW");
		for (int i = _rng.between(1, 2); i > 0; i--) sack("WM");
		add(283, _rng.pick(arr<int>({0, 1, 3})), 3, 2, 'N', 32);
		for (int i = 0; i < 2; i++) add(185, _rng.below(0, 2), 1, 1, 'M', 0);
		dress();
		break;
	}
	case kStore:
		for (int i = _rng.between(2, 4); i > 0; i--) barrel("NWM");
		for (int i = _rng.between(2, 5); i > 0; i--) sack("NWM");
		if (_rng.roll() < 0.7) add(177, 0, 5, 3, 'N', 0);                                 // keg
		for (int i = _rng.between(1, 3); i > 0; i--) add(185, _rng.below(0, 2), 1, 1, 'M', 0);
		if (_rng.roll() < 0.6) add(78, 0, 3, 2, 'N', 0);
		break;
	case kTavernHall: {
		for (int i = 0; i < 2; i++) add(177, 0, 5, 3, 'N', 0);                            // kegs on the back wall
		At bar = add(204, _rng.roll() < 0.5 ? 0 : 2, 4, 2, 'M', 0);                       // the counter
		if (bar._ok)
			onTop(178, arr<int>({0, 1, 3}), bar, 4, 2, 32, 2);
		hearth();
		for (int i = 0; i < 5; i++) {
			Tbl t = table(true, 2, 4);
			if (t._at._ok)
				onTop(_rng.pick(arr<int>({178, 182, 183})), arr<int>({0, 1, 2, 3}), t._at, t._w, t._h, 16, _rng.between(1, 3));
		}
		add(283, _rng.pick(arr<int>({0, 1, 3})), 3, 2, 'N', 32);
		add(231, 0, 1, 7, 'W', 0);
		dress();
		break;
	}
	case kShopRoom:
		for (int i = 0; i < 2; i++) {
			At c = add(204, _rng.roll() < 0.5 ? 0 : 2, 4, 2, 'M', 0);                     // counters
			if (c._ok)
				onTop(538, arr<int>({16, 17, 18, 0, 1, 2}), c, 4, 2, 32, 2);              // wares
		}
		for (int i = 0; i < 2; i++) add(283, _rng.pick(arr<int>({0, 1, 3})), 3, 2, 'N', 32);
		add(78, 0, 3, 2, 'N', 0); add(117, 0, 2, 3, 'W', 0);                             // chests
		for (int i = _rng.between(1, 2); i > 0; i--) barrel("NW");
		dress();
		break;
	case kForge: {
		add(280, 1, 3, 3, 'N', 0);                                                        // the forge
		add(440, 0, 1, 1, 'M', 0);                                                        // anvil
		add(320, 0, 1, 1, 'M', 0);                                                        // bellows
		add(226, 0, 7, 1, 'N', 0);                                                        // workbench
		At w = add(225, 0, 7, 3, 'M', 0);
		if (w._ok)
			onTop(_rng.pick(arr<int>({540, 243, 244})), arr<int>({0}), w, 7, 3, 16, 2);   // tools and blades
		for (int i = _rng.between(1, 3); i > 0; i--) barrel("W");
		for (int i = 0; i < 2; i++) add(838, 0, 1, 2, 'W', 0);                            // firewood
		dress();
		break;
	}
	case kWeave:
		for (int i = 0; i < 2; i++) add(323, 0, 2, 2, 'M', 0);                            // looms
		for (int i = _rng.between(2, 3); i > 0; i--) add(324, _rng.below(0, 2), 3, 3, 'M', 0);   // wool
		add(283, _rng.pick(arr<int>({0, 1, 3})), 3, 2, 'N', 32);
		for (int i = 0; i < 2; i++) add(185, _rng.below(0, 2), 1, 1, 'M', 0);
		if (_rng.roll() < 0.5) add(231, 0, 1, 7, 'W', 0);
		dress();
		break;
	case kBarn:
		for (int i = _rng.between(4, 8); i > 0; i--) add(719, 0, 1, 1, "NWM"[_rng.below(0, 3)], 0);   // hay
		for (int i = _rng.between(1, 3); i > 0; i--) sack("M");
		for (int i = _rng.between(1, 2); i > 0; i--) add(838, 0, 1, 2, 'W', 0);           // firewood
		if (_rng.roll() < 0.6) add(177, 0, 5, 3, 'N', 0);
		if (_rng.roll() < 0.5) add(533, 0, 2, 2, 'M', 0);                                 // rope
		break;
	}
}

void roofRow(int L, bool stone, int row, Common::Array<int> &r) {
	r.clear();
	auto rep = [&](int f, int n) { for (int i = 0; i < n; i++) r.push_back(f); };
	if (stone) {   // blue slate
		switch (row) {
		case 0: r.push_back(8); rep(2, L - 3); r.push_back(6); r.push_back(7); break;
		case 1: if (L == 4) { r.push_back(1); r.push_back(16); r.push_back(3); r.push_back(3); }
		        else { r.push_back(1); r.push_back(17); rep(18, L - 5); r.push_back(19); r.push_back(3); r.push_back(3); } break;
		case 2: r.push_back(5); rep(0, L - 3); r.push_back(9); r.push_back(3); break;
		default: r.push_back(4); rep(0, L - 2); r.push_back(9); break;
		}
	} else {       // red tiles
		switch (row) {
		case 0: r.push_back(31); rep(30, L - 3); r.push_back(27); r.push_back(28); break;
		case 1: if (L == 4) { r.push_back(29); r.push_back(42); r.push_back(33); r.push_back(33); }
		        else { r.push_back(29); r.push_back(46); rep(47, L - 5); r.push_back(45); r.push_back(33); r.push_back(33); } break;
		case 2: r.push_back(26); rep(32, L - 3); r.push_back(34); r.push_back(33); break;
		default: r.push_back(25); rep(32, L - 2); r.push_back(34); break;
		}
	}
}

void Builder::build(int32 X0, int32 Y0, const Plan &p, bool stone, int32 &doorX, int32 &doorY) {
	const Style &S = stone ? kStone : kTimber;
	const int32 ZR = Z + 40;                                              // the roof on the walls
	Common::HashMap<uint32, bool> tiles;
	int NX = 0, NY = 0;
	for (const Block &b : p._blocks) {
		for (int i = 0; i < b._w; i++)
			for (int j = 0; j < b._d; j++)
				tiles[cellKey(b._tx + i, b._ty + j)] = true;
		NX = MAX(NX, (b._tx + b._w) * 4);
		NY = MAX(NY, (b._ty + b._d) * 4);
	}
	auto isTile = [&](int tx, int ty) { return tiles.contains(cellKey(tx, ty)); };
	auto foot = [&](int x, int y) { return x >= 0 && y >= 0 && isTile(x / 4, y / 4); };

	// floor (straw on barn floors)
	for (const auto &t : tiles) {
		const int tx = (int)(t._key >> 12) - 256, ty = (int)(t._key & 0xFFF) - 256;
		put(S._floor, S._floorFrames[_rng.below(0, 2)], X0 + tx * T + T - 1, Y0 + ty * T + T - 1, Z);
	}
	for (const Room &r : p._rooms)
		if (r._use == kBarn)
			for (int tx = r._c0 / 4; tx <= r._c1 / 4; tx++)
				for (int ty = r._r0 / 4; ty <= r._r1 / 4; ty++)
					if (isTile(tx, ty))
						put(720, _rng.below(0, 2), X0 + tx * T + T - 1, Y0 + ty * T + T - 1, Z);

	// walls on the 32-unit grid: each cell of the outline classed by its outside sides
	struct Cell { char _type, _side; Post _post; };   // type 'x'/'y' wall, 'p' post, 'd' door
	Common::HashMap<uint32, Cell> kind;
	for (int y = 0; y < NY; y++)
		for (int x = 0; x < NX; x++) {
			if (!foot(x, y))
				continue;
			const bool n = !foot(x, y - 1), s = !foot(x, y + 1), w = !foot(x - 1, y), e = !foot(x + 1, y);
			const bool diag = !foot(x - 1, y - 1) || !foot(x + 1, y - 1) || !foot(x - 1, y + 1) || !foot(x + 1, y + 1);
			Cell c = {0, 0, kPostJoin};
			if ((n || s) && (w || e)) {
				c._type = 'p'; c._post = n ? (w ? kPostNW : kPostNE) : (w ? kPostSW : kPostSE);
			} else if (n || s) {
				c._type = 'x'; c._side = n ? 'N' : 'S';
			} else if (w || e) {
				c._type = 'y'; c._side = w ? 'W' : 'E';
			} else if (diag) {
				c._type = 'p'; c._post = kPostJoin;                           // inside corner of an L
			} else {
				continue;
			}
			kind[cellKey(x, y)] = c;
		}
	for (const Wall &wl : p._walls)                                           // inner walls
		for (int c = wl._c0; c <= wl._c1; c++) {
			const uint32 k = wl._axis == 'x' ? cellKey(c, wl._at) : cellKey(wl._at, c);
			if (kind.contains(k)) {
				if (kind[k]._type != wl._axis) {
					Cell j = {'p', 0, kPostJoin};                             // where it meets another wall
					kind[k] = j;
				}
			} else {
				Cell in = {wl._axis, 'I', kPostJoin};
				kind[k] = in;
			}
		}
	for (const Door &d : p._doors) {                                          // 4 cells of door, a jamb post either side
		for (int k = -1; k < 5; k++) {
			Cell c = {(char)(k == -1 || k == 4 ? 'p' : 'd'), 0, kPostJamb};
			kind[d._axis == 'x' ? cellKey(d._c + k, d._at) : cellKey(d._at, d._c + k)] = c;
		}
		if (d._axis == 'x')
			put(69, d._at == 0 ? 3 : 2, X0 + (d._c + 4) * C - 1, Y0 + d._at * C + C - 1, Z);   // DOOR_EW
		else
			put(68, 2, X0 + d._at * C + C - 1, Y0 + (d._c + 4) * C - 1, Z);                   // DOOR_NS
	}
	Common::Array<int> parts;
	auto same = [&](int x, int y, const Cell &c) {
		if (!kind.contains(cellKey(x, y)))
			return false;
		const Cell &o = kind[cellKey(x, y)];
		return o._type == c._type && o._side == c._side;
	};
	for (int y = 0; y < NY; y++) {                                            // runs along x
		int x = 0;
		while (x < NX) {
			if (!kind.contains(cellKey(x, y)) || kind[cellKey(x, y)]._type != 'x') {
				x++;
				continue;
			}
			const Cell c = kind[cellKey(x, y)];
			const int x0 = x;
			while (x < NX && same(x, y, c))
				x++;
			splitRun(x - x0, c._side != 'S' || S._southThree, parts);
			int cx = x0;
			for (int pl : parts) {
				if (pl == 1)
					put(S._post, S._pf[kPostJoin], X0 + cx * C + C - 1, Y0 + y * C + C - 1, Z);
				else
					put(S._xw[pl], wallFrame(S, S._xw[pl], c._side), X0 + (cx + pl) * C - 1, Y0 + y * C + C - 1, Z);
				cx += pl;
			}
		}
	}
	for (int x = 0; x < NX; x++) {                                            // runs along y
		int y = 0;
		while (y < NY) {
			if (!kind.contains(cellKey(x, y)) || kind[cellKey(x, y)]._type != 'y') {
				y++;
				continue;
			}
			const Cell c = kind[cellKey(x, y)];
			const int y0 = y;
			while (y < NY && same(x, y, c))
				y++;
			splitRun(y - y0, true, parts);
			int cy = y0;
			for (int pl : parts) {
				if (pl == 1)
					put(S._post, S._pf[kPostJoin], X0 + x * C + C - 1, Y0 + cy * C + C - 1, Z);
				else
					put(S._yw[pl], wallFrame(S, S._yw[pl], c._side), X0 + x * C + C - 1, Y0 + (cy + pl) * C - 1, Z);
				cy += pl;
			}
		}
	}
	for (const auto &k : kind)
		if (k._value._type == 'p') {
			const int x = (int)(k._key >> 12) - 256, y = (int)(k._key & 0xFFF) - 256;
			put(S._post, S._pf[k._value._post], X0 + x * C + C - 1, Y0 + y * C + C - 1, Z);
		}

	// roofs: one hip roof per block (two stacked when 8 deep); eaves only on outside edges
	Common::Array<int> row;
	for (const Block &b : p._blocks) {
		for (int j = 0; j < b._d; j++) {
			roofRow(b._w, stone, j % 4, row);
			for (int i = 0; i < b._w; i++)
				put(412, row[i], X0 + (b._tx + i) * T + T - 1, Y0 + (b._ty + j) * T + T - 1, ZR);
		}
		for (int i = 0; i < b._w; i++) {
			const bool end = i == 0 || i == b._w - 1;
			if (!isTile(b._tx + i, b._ty - 1))
				put(410, stone ? 2 : 5, X0 + (b._tx + i + 1) * T - 1, Y0 + b._ty * T - 1, ZR);
			if (!isTile(b._tx + i, b._ty + b._d))
				put(410, stone ? (end ? 0 : 1) : 4, X0 + (b._tx + i + 1) * T + 31, Y0 + (b._ty + b._d) * T + (stone ? 31 : 63), ZR);
		}
		for (int j = 0; j < b._d; j++) {
			const bool end = j == 0 || j == b._d - 1;
			if (!isTile(b._tx - 1, b._ty + j))
				put(118, stone ? 1 : 5, X0 + b._tx * T - 1, Y0 + (b._ty + j + 1) * T - 1, ZR);
			if (!isTile(b._tx + b._w, b._ty + j))
				put(118, stone ? (end ? 0 : 2) : 4, X0 + (b._tx + b._w) * T + 31, Y0 + (b._ty + j + 1) * T + 31, ZR);
		}
	}

	// furniture, room by room; walls taken, doorways kept clear
	Common::HashMap<uint32, bool> occ, furn;
	for (const auto &k : kind)
		occ[k._key] = true;
	for (const Door &d : p._doors)
		for (int k = -1; k < 5; k++)
			for (int off = -3; off <= 3; off++)
				if (off)
					occ[d._axis == 'x' ? cellKey(d._c + k, d._at + off) : cellKey(d._at + off, d._c + k)] = true;
	for (const Room &r : p._rooms)
		furnish(r, occ, furn, X0, Y0);

	const Door &f = p._doors[0];                                              // the front door's outside face
	if (f._axis == 'x') {
		doorX = X0 + (f._c + 2) * C;
		doorY = Y0 + f._at * C + (f._at ? C : 0);
	} else {
		doorX = X0 + f._at * C + (f._at ? C : 0);
		doorY = Y0 + (f._c + 2) * C;
	}
}

} // End of anonymous namespace

VillageGenerator::VillageGenerator(uint32 seed, int width, int height) :
		_seed(seed), _tw(CLIP(width, 40, 120)), _th(CLIP(height, 32, 100)) {
}

bool VillageGenerator::generate(CaveLevel &level) {
	Rng rng(_seed);
	const int TW = _tw, TH = _th;
	Common::Array<CaveItem> out;
	Builder builder(rng, out);
	auto put = [&](int sh, int fr, int32 x, int32 y, int32 z, uint16 q = 0, int16 mn = -1) { builder.put(sh, fr, x, y, z, q, mn); };
	auto tmax = [](int t) { return t * T + T - 1; };

	// 'g' grass, 'r' road, 'h' building, 'f' field
	Common::Array<char> grid(TW * TH, 'g');
	auto inb = [&](int x, int y, int m) { return x >= m && y >= m && x < TW - m && y < TH - m; };
	auto at = [&](int x, int y) -> char & { return grid[y * TW + x]; };
	auto fill = [&](int x0, int y0, int x1, int y1, char c) {    // x1, y1 exclusive
		for (int y = MAX(0, y0); y < MIN(TH, y1); y++)
			for (int x = MAX(0, x0); x < MIN(TW, x1); x++)
				at(x, y) = c;
	};
	auto isroad = [&](int x, int y) { return inb(x, y, 0) && at(x, y) == 'r'; };

	// ----- roads: a main road wandering east-west in straight runs with bends
	Common::Array<int> mainAt(TW, -1);                          // column -> top row of the main road
	{
		int y = rng.between(TH / 2 - 3, TH / 2 + 1), x = B;
		const int ylo = B + 10, yhi = TH - B - 13;
		while (x < TW - B) {
			const int run = MIN(TW - B - x, rng.between(6, 12));
			fill(x, y, x + run, y + 3, 'r');
			for (int xx = x; xx < x + run; xx++)
				mainAt[xx] = y;
			x += run;
			if (x < TW - B) {
				static const int bends[6] = {-3, -2, -1, 1, 2, 3};
				const int ny = MAX(ylo, MIN(yhi, y + bends[rng.below(0, 6)]));
				fill(x - 3, MIN(y, ny), x, MAX(y, ny) + 3, 'r');   // the bend
				y = ny;
			}
		}
		// it runs on out through the woods at both ends: the ways in and out
		fill(0, mainAt[B], B, mainAt[B] + 3, 'r');
		fill(TW - B, mainAt[TW - B - 1], TW, mainAt[TW - B - 1] + 3, 'r');
		for (int xx = 0; xx < B; xx++) {
			mainAt[xx] = mainAt[B];
			mainAt[TW - 1 - xx] = mainAt[TW - B - 1];
		}
	}
	auto wanderY = [&](int x, int y0, int y1, int width, int xlo, int xhi, int &ex, int &ey) {
		const int step = y1 > y0 ? 1 : -1;
		int y = y0;
		while ((y1 - y) * step > 0) {
			const int run = MIN(ABS(y1 - y), rng.between(5, 10));
			const int a = MIN(y, y + step * run), b = MAX(y, y + step * run);
			fill(x, a, x + width, b + 1, 'r');
			y += step * run;
			if ((y1 - y) * step > 0) {
				static const int jogs[4] = {-2, -1, 1, 2};
				const int nx = MAX(xlo, MIN(xhi, x + jogs[rng.below(0, 4)]));
				fill(MIN(x, nx), y - (step > 0 ? width - 1 : 0), MAX(x, nx) + width, y + (step > 0 ? 1 : width), 'r');
				x = nx;
			}
		}
		ex = x;
		ey = y;
	};
	// side roads, alternately north and south, from points along the main road
	Common::Array<int> branchXs;
	for (int x = B + rng.between(7, 11); x < TW - B - 8; x += rng.between(11, 16))
		branchXs.push_back(x);
	struct End { bool _north; int _x, _y; };
	Common::Array<End> ends;
	for (uint i = 0; i < branchXs.size(); i++) {
		const int bx = branchXs[i];
		int top = -1, bottom = -1;
		for (int y = 0; y < TH; y++)
			if (isroad(bx, y)) {
				if (top < 0) top = y;
				bottom = y;
			}
		if (top < 0)
			continue;
		const bool north = ((i % 2) == 0) != (rng.roll() < 0.25);
		End e;
		e._north = north;
		if (north)
			wanderY(bx, top, rng.between(B + 4, B + 8), 2, B + 3, TW - B - 6, e._x, e._y);
		else
			wanderY(bx, bottom, rng.between(TH - B - 9, TH - B - 5), 2, B + 3, TW - B - 6, e._x, e._y);
		ends.push_back(e);
	}
	// now and then a lane joins two side-road ends on the same side
	for (int n = 1; n >= 0; n--) {
		Common::Array<End> side;
		for (const End &e : ends)
			if (e._north == (n == 1))
				side.push_back(e);
		if (side.size() >= 2 && rng.roll() < 0.6) {
			rng.shuffle(side);
			End a = side[0], b = side[1];
			if (a._x > b._x || (a._x == b._x && a._y > b._y))
				SWAP(a, b);
			const int ly = n ? MIN(a._y, b._y) : MAX(a._y, b._y) - 1;
			fill(a._x, ly, b._x + 2, ly + 2, 'r');
			fill(a._x, MIN(a._y, ly), a._x + 2, MAX(a._y, ly) + 2, 'r');
			fill(b._x, MIN(b._y, ly), b._x + 2, MAX(b._y, ly) + 2, 'r');
		}
	}
	// the square: 6x6 beside the main road at the side road nearest the middle,
	// on whichever side that side road doesn't take
	int mid = TW / 2;
	for (int bx : branchXs)
		if (ABS(bx - TW / 2) < ABS(mid - TW / 2) || mid == TW / 2)
			mid = bx;
	const bool northHere = isroad(mid, mainAt[mid] - 1) || isroad(mid, mainAt[mid] - 2);
	const int sqX = mid - 2, sqY = northHere ? mainAt[mid] + 3 : mainAt[mid] - 6;
	fill(sqX, sqY, sqX + 6, sqY + 6, 'r');
	auto inSquare = [&](int x, int y) { return x >= sqX && x < sqX + 6 && y >= sqY && y < sqY + 6; };

	// ----- buildings line the roads, front door towards the road
	struct House { int _x0, _y0, _w, _d; bool _stone; Role _role; Plan _plan; int32 _doorX, _doorY; };
	Common::Array<House> houses;
	struct Field { int _x, _y, _w, _h; };
	Common::Array<Field> fields;
	auto areaFree = [&](int x0, int y0, int x1, int y1) {
		for (int y = y0 - 1; y < y1 + 1; y++)
			for (int x = x0 - 1; x < x1 + 1; x++)
				if (!inb(x, y, B) || at(x, y) != 'g')
					return false;
		return true;
	};
	auto kindsFor = [](Role r, int &n) -> const KindRange * {
		switch (r) {
		case kHome: n = ARRAYSIZE(kHomeKinds); return kHomeKinds;
		case kFarm: n = ARRAYSIZE(kFarmKinds); return kFarmKinds;
		case kTavern: n = ARRAYSIZE(kTavernKinds); return kTavernKinds;
		case kShop: n = ARRAYSIZE(kShopKinds); return kShopKinds;
		case kSmithy: n = ARRAYSIZE(kSmithyKinds); return kSmithyKinds;
		default: n = ARRAYSIZE(kWeaverKinds); return kWeaverKinds;
		}
	};
	auto place = [&](int ax, int ay, char side, Role role) {
		int n;
		const KindRange *kinds = kindsFor(role, n);
		const KindRange &k = kinds[rng.below(0, n)];
		const int w = rng.between(k._lo, k._hi), d = k._d;
		const int gap = rng.below(0, 3) < 2 ? 1 : 2;
		const int off = (side == 'S' || side == 'N') ? rng.between(1, w - 2) : rng.between(1, d - 2);
		int x0, y0;
		switch (side) {
		case 'S': x0 = ax - off; y0 = ay - gap - d; break;
		case 'N': x0 = ax - off; y0 = ay + gap + 1; break;
		case 'E': x0 = ax - gap - w; y0 = ay - off; break;
		default:  x0 = ax + gap + 1; y0 = ay - off; break;
		}
		if (!areaFree(x0, y0, x0 + w, y0 + d))
			return false;
		Plan plan = builder.planFor(k._kind, w, d);
		if (!builder.setFront(plan, side, w, d))
			return false;
		House h;
		h._x0 = x0; h._y0 = y0; h._w = w; h._d = d; h._stone = rng.roll() < 0.35; h._role = role;
		h._plan = plan; h._doorX = h._doorY = 0;
		for (const Block &b : plan._blocks)
			fill(x0 + b._tx, y0 + b._ty, x0 + b._tx + b._w, y0 + b._ty + b._d, 'h');
		houses.push_back(h);
		if (role == kFarm && rng.roll() < 0.8) {                    // a fenced field beside the farmhouse
			const int fw = rng.between(3, 5), fh = rng.between(3, 4);
			const int cand[4][2] = {{x0 + w + 1, y0 + d - fh}, {x0 - fw - 1, y0 + d - fh}, {x0, y0 - fh - 1}, {x0, y0 + d + 1}};
			for (const auto &c : cand)
				if (areaFree(c[0], c[1], c[0] + fw, c[1] + fh)) {
					Field f = {c[0], c[1], fw, fh};
					fields.push_back(f);
					fill(c[0], c[1], c[0] + fw, c[1] + fh, 'f');
					break;
				}
		}
		return true;
	};
	struct Spot { int _x, _y; char _side; };
	Common::Array<Spot> spots;
	static const struct { char _side; int _dx, _dy; } kFace[4] = {{'S', 0, -1}, {'N', 0, 1}, {'E', -1, 0}, {'W', 1, 0}};
	for (int y = 0; y < TH; y++)
		for (int x = 0; x < TW; x++)
			if (isroad(x, y) && !inSquare(x, y))
				for (const auto &f : kFace)
					if (inb(x + f._dx, y + f._dy, 0) && at(x + f._dx, y + f._dy) == 'g') {
						Spot s = {x, y, f._side};
						spots.push_back(s);
					}
	rng.shuffle(spots);
	const int cx = sqX + 3, cy = sqY + 3;
	auto dist = [&](int x, int y) { return hypot(x - cx, y - cy) / hypot(TW / 2.0, TH / 2.0); };
	// the tavern faces the square (or near it); then shops and a smithy near the middle
	{
		Common::Array<Spot> nearSq = spots;
		Common::sort(nearSq.begin(), nearSq.end(), [&](const Spot &a, const Spot &b) {
			return ABS(a._x - cx) + ABS(a._y - cy) < ABS(b._x - cx) + ABS(b._y - cy);
		});
		for (uint i = 0; i < nearSq.size() && i < 80; i++)
			if (place(nearSq[i]._x, nearSq[i]._y, nearSq[i]._side, kTavern))
				break;
		Common::Array<Spot> byDist = spots;
		Common::sort(byDist.begin(), byDist.end(), [&](const Spot &a, const Spot &b) { return dist(a._x, a._y) < dist(b._x, b._y); });
		static const Role trades[3] = {kShop, kSmithy, kShop};
		for (Role r : trades)
			for (const Spot &s : byDist)
				if (place(s._x, s._y, s._side, r))
					break;
	}
	rng.shuffle(spots);
	Common::Array<Spot> ordered;                                  // fronts the camera sees (S, E) first
	for (const Spot &s : spots)
		if (s._side == 'S' || s._side == 'E')
			ordered.push_back(s);
	for (const Spot &s : spots)
		if (s._side == 'N' || s._side == 'W')
			ordered.push_back(s);
	for (const Spot &s : ordered) {
		if ((s._side == 'N' || s._side == 'W') && rng.roll() < 0.5)
			continue;
		const double dd = dist(s._x, s._y);
		const double w[4] = {10, 1 + 14 * dd * dd, 0.8, 1.2 * MAX(0.0, 1 - 2 * dd)};
		static const Role roles[4] = {kHome, kFarm, kWeaver, kShop};
		place(s._x, s._y, s._side, roles[rng.weighted(w, 4)]);
	}

	// ----- ground: paths to doors set two back, cobbles with grass edges, soil, grass
	for (const House &h : houses) {
		const Door &f = h._plan._doors[0];
		int tx, ty, sx, sy;
		if (f._axis == 'x') {
			tx = h._x0 + (f._c + 2) / 4; ty = h._y0 + f._at / 4; sx = 0; sy = f._at ? 1 : -1;
		} else {
			tx = h._x0 + f._at / 4; ty = h._y0 + (f._c + 2) / 4; sx = f._at ? 1 : -1; sy = 0;
		}
		int px = tx + sx, py = ty + sy, n = 0;
		while (inb(px, py, 0) && at(px, py) == 'g' && n < 3) {
			px += sx; py += sy; n++;
		}
		if (n >= 2 && isroad(px, py))
			for (int i = 1; i <= n; i++)
				at(tx + sx * i, ty + sy * i) = 'r';
	}
	for (int y = 0; y < TH; y++)
		for (int x = 0; x < TW; x++) {
			const char c = at(x, y);
			if (c == 'h')
				continue;                                        // the building's own floor
			if (c == 'f') {
				put(4, rng.roll() < 0.5 ? 14 : 15, OX + tmax(x), OY + tmax(y), Z);   // tilled soil
			} else if (c == 'r') {
				const int m = (!isroad(x, y - 1) ? 1 : 0) | (!isroad(x, y + 1) ? 2 : 0) | (!isroad(x - 1, y) ? 4 : 0) | (!isroad(x + 1, y) ? 8 : 0);
				int fr;
				switch (m) {
				case 1: fr = 4 + rng.below(0, 2); break;          // grass to the north
				case 2: fr = 16 + rng.below(0, 2); break;         // south
				case 8: fr = 7 + rng.below(0, 2); break;          // east
				case 4: fr = 12 + rng.below(0, 2); break;         // west
				case 1 | 4: fr = 15; break;
				case 1 | 8: fr = 18; break;
				case 2 | 4: fr = 20; break;
				case 2 | 8: fr = 9; break;
				default: fr = rng.below(0, 4); break;
				}
				put(242, fr, OX + tmax(x), OY + tmax(y), Z);
			} else {
				put(3, 26 + rng.below(0, 3), OX + tmax(x), OY + tmax(y), Z);
			}
		}
	for (House &h : houses)
		builder.build(OX + h._x0 * T, OY + h._y0 * T, h._plan, h._stone, h._doorX, h._doorY);

	// ----- fields: crop rows on tilled soil, a low rail fence with a gap to get in
	for (const Field &f : fields) {
		const int crop = rng.below(0, 3);
		for (int j = 0; j < f._h * 2 - 1; j++)
			for (int k = 0; k < f._w * 128 / 192; k++)
				put(649, crop, OX + f._x * T + 191 + 192 * k, OY + f._y * T + 95 + 64 * j, Z);
		for (int k = 0; k < f._w; k++) {
			if (k != f._w / 2)
				put(157, 0, OX + (f._x + k) * T + 127, OY + (f._y + f._h) * T + 31, Z);
			put(157, 0, OX + (f._x + k) * T + 127, OY + f._y * T - 1, Z);
		}
		for (int j = 0; j < f._h; j++) {
			put(153, 0, OX + f._x * T - 1, OY + (f._y + j) * T + 127, Z);
			put(153, 0, OX + (f._x + f._w) * T + 31, OY + (f._y + j) * T + 127, Z);
		}
		put(156, 0, OX + f._x * T - 1, OY + f._y * T - 1, Z);
		put(156, 0, OX + (f._x + f._w) * T + 31, OY + f._y * T - 1, Z);
		put(156, 0, OX + f._x * T - 1, OY + (f._y + f._h) * T + 31, Z);
		put(156, 0, OX + (f._x + f._w) * T + 31, OY + (f._y + f._h) * T + 31, Z);
	}

	// ----- decor
	Common::Array<bool> taken(TW * TH, false);
	auto freeAt = [&](int x, int y, int w, int h) {
		for (int yy = y; yy < y + h; yy++)
			for (int xx = x; xx < x + w; xx++)
				if (!inb(xx, yy, 0) || at(xx, yy) != 'g' || taken[yy * TW + xx])
					return false;
		return true;
	};
	auto take = [&](int x, int y, int w, int h) {
		for (int yy = y; yy < y + h; yy++)
			for (int xx = x; xx < x + w; xx++)
				if (inb(xx, yy, 0))
					taken[yy * TW + xx] = true;
	};
	auto nearDoor = [&](int x, int y) {
		for (const House &h : houses)
			if (ABS(OX + tmax(x) - h._doorX) < 200 && ABS(OY + tmax(y) - h._doorY) < 200)
				return true;
		return false;
	};
	auto lamp = [&](int32 px, int32 py) {
		// a lamp post and its head 80 up (post frame 0 takes a NS head down-left
		// of it, frame 5 an EW head up-right)
		if (rng.roll() < 0.5) {
			put(67, 0, px, py, Z); put(690, 0, px - 32, py + 32, Z + 80);
		} else {
			put(67, 5, px, py, Z); put(691, 1, px + 32, py - 32, Z + 80);
		}
	};
	// the square: a well or a statue, market tables with produce, a bench, lamps
	const int32 sx0 = OX + sqX * T, sy0 = OY + sqY * T;
	if (rng.roll() < 0.6)
		put(664, 0, sx0 + 3 * T + 31, sy0 + 3 * T + 31, Z);                          // well
	else
		put(275, rng.below(0, 4), sx0 + 3 * T + 95, sy0 + 3 * T + 95, Z);           // statue
	static const int produce[6] = {16, 17, 18, 0, 1, 2};
	const int32 mt[2][2] = {{sx0 + 32, sy0 + 64}, {sx0 + 4 * T - 32, sy0 + 4 * T + 64}};
	for (const auto &m : mt) {
		put(225, 0, m[0] + 223, m[1] + 95, Z);                                       // market table
		for (int j = rng.between(3, 5); j > 0; j--)
			put(538, produce[rng.below(0, 6)], m[0] + 31 + 32 * rng.below(0, 7), m[1] + 31 + 32 * rng.below(0, 3), Z + 16);
		put(115, rng.below(0, 2), m[0] + 223 + 64, m[1] + 95, Z);
	}
	put(226, 0, sx0 + 5 * T - 33, sy0 + T + 31, Z);                                  // bench
	lamp(sx0 + 63, sy0 + 63);
	lamp(sx0 + 5 * T + 63, sy0 + 5 * T + 63);
	// lamp posts beside straight stretches of road, 11 tiles or more apart
	{
		Common::Array<int> cand;
		for (int i = 0; i < TW * TH; i++)
			cand.push_back(i);
		rng.shuffle(cand);
		Common::Array<int> lx, ly;
		for (int i : cand) {
			const int x = i % TW, y = i / TW;
			const bool straight = (isroad(x - 1, y + 1) && isroad(x, y + 1) && isroad(x + 1, y + 1)) ||
			                      (isroad(x - 1, y - 1) && isroad(x, y - 1) && isroad(x + 1, y - 1)) ||
			                      (isroad(x + 1, y - 1) && isroad(x + 1, y) && isroad(x + 1, y + 1)) ||
			                      (isroad(x - 1, y - 1) && isroad(x - 1, y) && isroad(x - 1, y + 1));
			if (!straight || !freeAt(x, y, 1, 1) || nearDoor(x, y))
				continue;
			bool apart = true;
			for (uint k = 0; k < lx.size() && apart; k++)
				apart = ABS(x - lx[k]) + ABS(y - ly[k]) >= 11;
			if (!apart)
				continue;
			lamp(OX + x * T + 63, OY + y * T + 63);
			take(x, y, 1, 1);
			lx.push_back(x);
			ly.push_back(y);
		}
	}
	// farmyards: hay bales, barrels and firewood round farms and fields
	Common::Array<bool> farmy(TW * TH, false);
	auto markFarm = [&](int x0, int y0, int x1, int y1) {
		for (int y = MAX(0, y0); y < MIN(TH, y1); y++)
			for (int x = MAX(0, x0); x < MIN(TW, x1); x++)
				farmy[y * TW + x] = true;
	};
	for (const House &h : houses)
		if (h._role == kFarm)
			markFarm(h._x0 - 2, h._y0 - 2, h._x0 + h._w + 2, h._y0 + h._d + 2);
	for (const Field &f : fields)
		markFarm(f._x - 2, f._y - 2, f._x + f._w + 2, f._y + f._h + 2);
	for (int y = 0; y < TH; y++)
		for (int x = 0; x < TW; x++)
			if (farmy[y * TW + x] && freeAt(x, y, 1, 1) && !nearDoor(x, y) && rng.roll() < 0.12) {
				const double r = rng.roll();
				if (r < 0.5) {
					for (int k = rng.between(1, 3) - 1; k >= 0; k--)
						put(719, 0, OX + x * T + 31 + 32 * k, OY + y * T + 63, Z);         // hay bales
				} else if (r < 0.8) {
					put(115, rng.below(0, 2), OX + x * T + 63, OY + y * T + 63, Z);       // barrel
				} else {
					put(838, 0, OX + x * T + 31, OY + y * T + 63, Z);                      // firewood
				}
				take(x, y, 1, 1);
			}
	// yards: shrubs, trees where there is room, the odd giant mushroom (not on farms)
	for (int y = B; y < TH - B; y++)
		for (int x = B; x < TW - B; x++) {
			if (!freeAt(x, y, 1, 1) || nearDoor(x, y))
				continue;
			bool roadNear = false;
			for (int dx = -1; dx <= 1; dx++)
				for (int dy = -1; dy <= 1; dy++)
					roadNear = roadNear || isroad(x + dx, y + dy);
			const double r = rng.roll();
			if (r < 0.02 && !roadNear && !farmy[y * TW + x]) {
				put(65, rng.below(0, 16), OX + x * T + 95, OY + y * T + 95, Z);              // giant mushroom
				take(x, y, 1, 1);
			} else if (r < 0.06 && freeAt(x - 1, y - 1, 3, 3)) {
				bool clear = true;
				for (int dx = -2; dx <= 2 && clear; dx++)
					for (int dy = -2; dy <= 2 && clear; dy++)
						clear = !isroad(x + dx, y + dy) && !(inb(x + dx, y + dy, 0) && at(x + dx, y + dy) == 'h');
				if (clear) {
					put(199, 0, OX + x * T + 159, OY + y * T + 159, Z);                       // a tree
					take(x - 1, y - 1, 3, 3);
				}
			} else if (r < 0.15) {
				put(434, rng.below(0, 5), OX + x * T + (rng.roll() < 0.5 ? 63 : 127), OY + y * T + (rng.roll() < 0.5 ? 63 : 127), Z);
				take(x, y, 1, 1);
			}
		}
	// woods all round the edge (the big trees reach two tiles out: not over the roads out)
	for (int y = 0; y < TH; y++)
		for (int x = 0; x < TW; x++) {
			if (MIN(MIN(x, y), MIN(TW - 1 - x, TH - 1 - y)) >= B || (x + y) % 2 || rng.roll() >= 0.8)
				continue;
			bool roadClose = false, roadTouch = false;
			for (int dx = -1; dx <= 2; dx++)
				for (int dy = -1; dy <= 2; dy++)
					roadClose = roadClose || isroad(x + dx, y + dy);
			for (int dx = -1; dx <= 1; dx++)
				for (int dy = -1; dy <= 1; dy++)
					roadTouch = roadTouch || isroad(x + dx, y + dy);
			if (roadClose) {
				if (!roadTouch)
					put(74, rng.below(0, 4), OX + x * T + 95, OY + y * T + 95, Z);
			} else if (rng.roll() < 0.5) {
				put(199, 0, OX + x * T + 159, OY + y * T + 159, Z);
			} else {
				put(74, rng.below(0, 4), OX + x * T + 95, OY + y * T + 95, Z);
			}
		}

	// ----- the ways out: marker eggs (teleport-egg shape 508, frame 1, inert)
	// on each road tile at the very ends of the main road (quality 0xF4), and
	// where the Avatar arrives, a little way in from the west (0xF5)
	for (int ex = 0; ex < TW; ex += TW - 1)
		for (int k = 0; k < 3; k++)
			put(508, 1, OX + ex * T + 64, OY + (mainAt[ex] + k) * T + 64, Z, 0xF4);
	const int32 startX = OX + (B + 2) * T + 64, startY = OY + (mainAt[B + 2] + 1) * T + 64;
	put(508, 1, startX, startY, Z, 0xF5);

	// ----- villagers: U8's townsfolk that wander (peasant 707, child 708,
	// red-robed townsman 200), hatched from monster eggs (quality = shape |
	// always-hatch bits, mapnum = activity: 0 loiter, 2 stand); shopkeepers and
	// the innkeeper stand at work
	static const uint16 folk[5] = {707, 707, 200, 200, 708};
	Common::Array<int32> eggX, eggY;
	auto villager = [&](int32 px, int32 py, uint16 shape, int activity) {
		for (uint i = 0; i < eggX.size(); i++)
			if (ABS(px - eggX[i]) + ABS(py - eggY[i]) < 96)
				return;
		eggX.push_back(px);
		eggY.push_back(py);
		put(500, 0, px, py, Z, (shape ? shape : folk[rng.below(0, 5)]) | (7 << 11), activity);
	};
	for (const House &h : houses)
		for (const Room &r : h._plan._rooms) {
			const int32 mx = OX + h._x0 * T + ((r._c0 + r._c1) / 2) * 32 + 31;
			const int32 my = OY + h._y0 * T + ((r._r0 + r._r1) / 2) * 32 + 31;
			if (r._use == kTavernHall || r._use == kShopRoom) {
				villager(mx, my, 707, 2);                                            // at work
				if (r._use == kTavernHall)
					for (int i = rng.between(2, 3); i > 0; i--)
						villager(mx + rng.between(-3, 3) * 64, my + rng.between(-2, 2) * 64, 0, 0);
			} else if ((r._use == kLiving || r._use == kCottage || r._use == kKitchen || r._use == kForge ||
			            r._use == kWeave) && rng.roll() < 0.4) {
				villager(mx, my, 0, 0);                                              // someone at home
			}
		}
	for (const Field &f : fields)
		villager(OX + f._x * T + f._w * 64, OY + f._y * T + f._h * 64, rng.roll() < 0.5 ? 707 : 200, 0);   // a farmer
	for (int i = rng.between(3, 5); i > 0; i--)                                      // folk on the square
		villager(OX + sqX * T + rng.between(1, 5) * 128 + 31, OY + sqY * T + rng.between(1, 5) * 128 + 31, 0, 0);
	{
		Common::Array<int> road;
		for (int y = B; y < TH - B; y++)
			for (int x = B; x < TW - B; x++)
				if (isroad(x, y) && !inSquare(x, y))
					road.push_back(y * TW + x);
		rng.shuffle(road);
		const uint n = MIN<uint>(road.size(), MAX<uint>(4, road.size() / 40));
		for (uint i = 0; i < n; i++)
			villager(OX + (road[i] % TW) * T + 63, OY + (road[i] / TW) * T + 63, 0, 0);   // out and about
	}

	level._start = Point3(startX, startY, Z);
	level._items = out;
	return !houses.empty();
}

} // End of namespace Ultima8
} // End of namespace Ultima
