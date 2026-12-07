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

#include "common/debug.h"
#include "common/hashmap.h"
#include "common/queue.h"
#include "common/str.h"
#include "ultima/ultima8/world/cave_generator.h"
#include "ultima/ultima8/world/cave_tables.h"

namespace Ultima {
namespace Ultima8 {

namespace {

const int32 OX = 8192, OY = 8192, Z = 56;   // the level's corner and floor height
const int F = 32;                           // fine cell (world units)
const int TILE = 128;                       // floor tile

// Rooms come in kinds, so open spaces vary
struct RoomKind {
	double _weight, _rx0, _rx1, _ry0, _ry1;
	bool _pillars;
	int _packLo, _packHi;    // monster eggs per room
};
const RoomKind kKinds[] = {
	{1, 2.6, 3.4, 2.4, 3.2, false, 0, 2},    // grotto: small pocket
	{3, 3.0, 4.6, 2.8, 4.0, false, 2, 4},    // chamber
	{3, 5.5, 9.0, 2.2, 3.2, false, 2, 4},    // hall: long, either way
	{3, 6.0, 9.0, 5.0, 7.5, true, 3, 6},     // cavern: big, rock pillars inside
	{1, 9.0, 12.5, 7.5, 10.0, true, 5, 9},   // vast
};
const int kHall = 2;

// black (back-face) frames of the wall pieces
bool isBlackFrame(int shape, int frame) {
	switch (shape) {
	case 26: case 32: return frame == 7 || frame == 8;
	case 27: case 28: case 30: return frame == 2 || frame == 3;
	case 31: return frame == 2 || frame == 3 || frame == 5;
	case 29: return frame == 6 || frame == 18;
	default: return false;
	}
}
int alongX(int shape) { return shape == 26 ? 128 : shape == 27 ? 96 : shape == 28 ? 64 : 0; }
int alongY(int shape) { return shape == 32 ? 128 : shape == 31 ? 96 : shape == 30 ? 64 : 0; }
int xLen(int cells) { return cells == 4 ? 26 : cells == 3 ? 27 : 28; }
int yLen(int cells) { return cells == 4 ? 32 : cells == 3 ? 31 : 30; }

uint64 posKey(int32 z, int32 x, int32 y) {
	return ((uint64)(uint16)z << 32) | ((uint64)(uint16)x << 16) | (uint16)y;
}

} // End of anonymous namespace

CaveGenerator::CaveGenerator(uint32 seed, int depth, int width, int height) :
		_rs(((uint64)seed << 1) ^ 0x9E3779B97F4A7C15ULL), _depth(MAX(1, depth)),
		_tw(CLIP(width, 16, 190)), _th(CLIP(height, 16, 190)) {
	_w = _tw * 4;
	_h = _th * 4;
	for (int i = 0; i < 8; i++)
		next();
}

uint32 CaveGenerator::next() {
	_rs ^= _rs >> 12;
	_rs ^= _rs << 25;
	_rs ^= _rs >> 27;
	return (uint32)((_rs * 0x2545F4914F6CDD1DULL) >> 32);
}

double CaveGenerator::uniform(double a, double b) {
	return a + (b - a) * (next() / 4294967296.0);
}

int CaveGenerator::rollInt(int a, int b) {
	return a + (int)(next() % (uint32)(b - a + 1));
}

int CaveGenerator::rollRange(int a, int b) {
	return a + (int)(next() % (uint32)(b - a));
}

int CaveGenerator::weighted(const Common::Array<double> &weights) {
	double total = 0;
	for (double w : weights)
		total += w;
	double r = uniform(0, total);
	for (uint i = 0; i < weights.size(); i++) {
		if (r < weights[i])
			return i;
		r -= weights[i];
	}
	return weights.size() - 1;
}

void CaveGenerator::put(int shape, int frame, int32 x, int32 y, int32 z) {
	CaveItem it;
	it._shape = shape;
	it._frame = frame;
	it._x = x;
	it._y = y;
	it._z = z;
	_out.push_back(it);
}

// ------------------------------------------------------------------ layout --
// Shapes are made on the 128-unit tile grid (chambers + winding tunnels), then
// upsampled to 32-unit cells with occasional small jogs along straight edges.

void CaveGenerator::tdisc(double cx, double cy, double r) {
	for (int y = (int)(cy - r) - 1; y < (int)(cy + r) + 2; y++)
		for (int x = (int)(cx - r) - 1; x < (int)(cx + r) + 2; x++)
			if (x >= 2 && x < _tw - 2 && y >= 2 && y < _th - 2 && (x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r)
				_tg[y * _tw + x] = 1;
}

void CaveGenerator::carvePillars(const Chamber &c) {
	// rock islands inside a big cavern: 2x2-3x3 tiles, clear of the walls
	for (int n = 0; n < (int)(c._rx * c._ry / 6); n++) {
		const int w = rollInt(2, 3), h = rollInt(2, 3);
		const int px = (int)(c._cx + uniform(-0.55, 0.55) * c._rx) - w / 2;
		const int py = (int)(c._cy + uniform(-0.55, 0.55) * c._ry) - h / 2;
		bool clear = true;
		for (int i = -2; i < w + 2 && clear; i++)
			for (int j = -2; j < h + 2 && clear; j++) {
				const int u = px + i, v = py + j;
				clear = u >= 0 && u < _tw && v >= 0 && v < _th && tileOpenAt(u, v);
			}
		if (!clear)
			continue;
		for (int i = 0; i < w; i++)
			for (int j = 0; j < h; j++) {
				const bool corner = (i == 0 && j == 0) || (i == w - 1 && j == h - 1);
				if (corner && roll() < 0.4)
					continue;   // knock a corner off now and then
				_tg[(py + j) * _tw + px + i] = 0;
			}
	}
}

void CaveGenerator::meander(double ax, double ay, double bx, double by, double amount, Common::Array<double> &pts) {
	pts.clear();
	pts.push_back(ax); pts.push_back(ay);
	pts.push_back(bx); pts.push_back(by);
	for (int depth = 0; depth < 3; depth++) {   // midpoint displacement
		Common::Array<double> nxt;
		nxt.push_back(pts[0]); nxt.push_back(pts[1]);
		for (uint i = 0; i + 3 < pts.size(); i += 2) {
			const double x0 = pts[i], y0 = pts[i + 1], x1 = pts[i + 2], y1 = pts[i + 3];
			double L = hypot(x1 - x0, y1 - y0);
			if (L == 0)
				L = 1;
			const double off = uniform(-amount, amount) * L;
			nxt.push_back((x0 + x1) / 2 - (y1 - y0) / L * off);
			nxt.push_back((y0 + y1) / 2 + (x1 - x0) / L * off);
			nxt.push_back(x1); nxt.push_back(y1);
		}
		pts = nxt;
	}
}

void CaveGenerator::carvePath(const Common::Array<double> &pts, double base) {
	// width swells and narrows along the way (radius in tiles), with the odd bulge
	double total = 0;
	for (uint i = 0; i + 3 < pts.size(); i += 2)
		total += hypot(pts[i + 2] - pts[i], pts[i + 3] - pts[i + 1]);
	const double ph = uniform(0, 6.28), freq = uniform(0.15, 0.35);
	double d = 0;
	for (uint i = 0; i + 3 < pts.size(); i += 2) {
		const double x0 = pts[i], y0 = pts[i + 1], x1 = pts[i + 2], y1 = pts[i + 3];
		const double L = hypot(x1 - x0, y1 - y0);
		const int n = (int)(L * 3) + 1;
		for (int k = 0; k < n; k++) {
			const double t = (double)k / n;
			const double r = base + 0.35 * sin(d * freq + ph);
			tdisc(x0 + (x1 - x0) * t, y0 + (y1 - y0) * t, MAX(1.6, r));
			d += L / n;
		}
	}
	for (int k = 0; k < (int)(total / 14); k++) {
		const int p = rollRange(0, pts.size() / 2);
		tdisc(pts[2 * p], pts[2 * p + 1], base + uniform(0.6, 1.2));
	}
}

void CaveGenerator::layout() {
	_tg.clear();
	_tg.resize(_tw * _th, 0);
	_chambers.clear();
	Common::Array<double> kindWeights;
	for (const RoomKind &k : kKinds)
		kindWeights.push_back(k._weight);

	const int target = MAX(3, (int)floor(7.0 * _tw * _th / (40 * 32) + 0.5));
	const int tries = 600 * MAX(1, _tw * _th / 1280);
	for (int t = 0; t < tries && (int)_chambers.size() < target; t++) {
		const int kind = weighted(kindWeights);
		const RoomKind &k = kKinds[kind];
		double rx = uniform(k._rx0, k._rx1), ry = uniform(k._ry0, k._ry1);
		if (kind == kHall && roll() < 0.5)
			SWAP(rx, ry);
		if (2 * rx + 6 > _tw || 2 * ry + 6 > _th)
			continue;
		const double cx = uniform(3 + rx, _tw - 3 - rx), cy = uniform(3 + ry, _th - 3 - ry);
		bool apart = true;
		for (const Chamber &o : _chambers)
			if (hypot((cx - o._cx) / (rx + o._rx), (cy - o._cy) / (ry + o._ry)) <= 1.25)
				apart = false;
		if (apart) {
			Chamber c = {cx, cy, rx, ry, kind};
			_chambers.push_back(c);
		}
	}
	for (const Chamber &c : _chambers) {
		const double ph0 = uniform(0, 6.28), ph1 = uniform(0, 6.28), ph2 = uniform(0, 6.28);
		for (int y = 2; y < _th - 2; y++)
			for (int x = 2; x < _tw - 2; x++) {
				const double dx = (x + 0.5 - c._cx) / c._rx, dy = (y + 0.5 - c._cy) / c._ry;
				const double a = atan2(dy, dx);
				const double wob = 1 + 0.15 * sin(2 * a + ph0) + 0.1 * sin(3 * a + ph1) + 0.06 * sin(5 * a + ph2);
				if (dx * dx + dy * dy <= wob * wob)
					_tg[y * _tw + x] = 1;
			}
	}

	// tunnels: a minimum spanning tree between the rooms, plus a few loops
	const int n = _chambers.size();
	Common::Array<int> ea, eb;
	Common::Array<bool> used(n, false);
	if (n)
		used[0] = true;
	for (int added = 1; added < n; added++) {
		double best = 1e18;
		int bi = -1, bj = -1;
		for (int i = 0; i < n; i++)
			if (used[i])
				for (int j = 0; j < n; j++)
					if (!used[j]) {
						const double dd = hypot(_chambers[i]._cx - _chambers[j]._cx, _chambers[i]._cy - _chambers[j]._cy);
						if (dd < best) {
							best = dd;
							bi = i;
							bj = j;
						}
					}
		ea.push_back(bi);
		eb.push_back(bj);
		used[bj] = true;
	}
	struct Pair { double _d; int _a, _b; };
	Common::Array<Pair> others;
	for (int i = 0; i < n; i++)
		for (int j = i + 1; j < n; j++) {
			bool inTree = false;
			for (uint e = 0; e < ea.size(); e++)
				if ((ea[e] == i && eb[e] == j) || (ea[e] == j && eb[e] == i))
					inTree = true;
			if (!inTree) {
				Pair p = {hypot(_chambers[i]._cx - _chambers[j]._cx, _chambers[i]._cy - _chambers[j]._cy), i, j};
				others.push_back(p);
			}
		}
	Common::sort(others.begin(), others.end(), [](const Pair &p, const Pair &q) { return p._d < q._d; });
	for (int e = 0; e < MIN<int>(others.size(), 1 + n / 8); e++) {
		ea.push_back(others[e]._a);
		eb.push_back(others[e]._b);
	}
	Common::Array<double> pts;
	for (uint e = 0; e < ea.size(); e++) {
		const double base = uniform(1.9, 2.4);     // tunnel radius in tiles (about 4-5 wide)
		meander(_chambers[ea[e]]._cx, _chambers[ea[e]]._cy, _chambers[eb[e]]._cx, _chambers[eb[e]]._cy, 0.25, pts);
		carvePath(pts, base);
	}
	// dead-end side passages ending in a small grotto
	for (int k = 0; k < MAX(1, n / 3) && n; k++) {
		const Chamber &c = _chambers[rollRange(0, n)];
		const double ang = uniform(0, 6.28), L = uniform(7, 12);
		const double ex = c._cx + cos(ang) * (c._rx + L), ey = c._cy + sin(ang) * (c._ry + L);
		if (!(ex > 5 && ex < _tw - 5 && ey > 5 && ey < _th - 5))
			continue;
		meander(c._cx, c._cy, ex, ey, 0.3, pts);
		carvePath(pts, uniform(1.7, 2.0));
		tdisc(ex, ey, uniform(2.4, 3.0));
	}
	for (const Chamber &c : _chambers)
		if (kKinds[c._kind]._pillars)
			carvePillars(c);
	// tile cleanup: no 1-tile rock spurs/pillars (they make awkward wall clusters)
	for (int pass = 0; pass < 3; pass++)
		for (int y = 1; y < _th - 1; y++)
			for (int x = 1; x < _tw - 1; x++) {
				if (tileOpenAt(x, y))
					continue;
				const bool n_ = tileOpenAt(x, y - 1), s_ = tileOpenAt(x, y + 1), w_ = tileOpenAt(x - 1, y), e_ = tileOpenAt(x + 1, y);
				if (n_ + s_ + w_ + e_ >= 3 || (n_ && s_) || (w_ && e_))
					_tg[y * _tw + x] = 1;
			}
}

void CaveGenerator::refine() {
	_grid.clear();
	_grid.resize(_w * _h, 0);
	for (int y = 0; y < _h; y++)
		for (int x = 0; x < _w; x++)
			_grid[y * _w + x] = _tg[(y / 4) * _tw + x / 4];

	// jogs: now and then push a 2-5 cell stretch of an edge in or out by one cell
	static const int dirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
	for (int j = 0; j < (int)(_w * _h * 0.004); j++) {
		const int x = rollRange(8, _w - 8), y = rollRange(8, _h - 8);
		if (!isOpen(x, y))
			continue;
		const int *d = dirs[rollRange(0, 4)];
		int k = 0;
		while (k < 12 && isOpen(x + d[0] * k, y + d[1] * k))
			k++;
		if (k >= 12)
			continue;
		const int bx = x + d[0] * k, by = y + d[1] * k;   // first rock cell
		const int length = rollInt(2, 5);
		const bool carve = roll() < 0.5;                // carve the rock back, or grow it
		const int px = d[1], py = d[0];                   // along the edge
		for (int t = 0; t < length; t++) {
			const int cx = bx + px * t, cy = by + py * t;
			if (carve) {
				if (inside(cx, cy) && cx >= 4 && cx < _w - 4 && cy >= 4 && cy < _h - 4)
					setOpen(cx, cy, true);
			} else {
				const int ox = cx - d[0], oy = cy - d[1];
				if (isOpen(ox, oy) && isOpen(ox - d[0], oy - d[1]) && isOpen(ox - 2 * d[0], oy - 2 * d[1]))
					setOpen(ox, oy, false);
			}
		}
	}

	// fine cleanup to what U8's 32-thick wall pieces can build
	for (int pass = 0; pass < 6; pass++) {
		bool changed = false;
		for (int y = 1; y < _h - 1; y++)
			for (int x = 1; x < _w - 1; x++) {
				if (isOpen(x, y))
					continue;
				const bool thin = (isOpen(x, y - 1) && isOpen(x, y + 1)) || (isOpen(x - 1, y) && isOpen(x + 1, y));
				const int rockn = !isOpen(x + 1, y) + !isOpen(x - 1, y) + !isOpen(x, y + 1) + !isOpen(x, y - 1);
				if (thin || rockn <= 1) {
					setOpen(x, y, true);
					changed = true;
				}
			}
		for (int y = 1; y < _h - 1; y++)
			for (int x = 1; x < _w - 1; x++) {
				const bool a = isOpen(x, y), b = isOpen(x + 1, y), c = isOpen(x, y + 1), d = isOpen(x + 1, y + 1);
				if (a && d && !b && !c) {
					setOpen(x + 1, y, true);
					changed = true;
				} else if (b && c && !a && !d) {
					setOpen(x, y, true);
					changed = true;
				}
			}
		if (!changed)
			break;
	}

	// keep only the biggest connected open area
	Common::Array<int> region(_w * _h, -1);
	int bestRegion = -1, bestSize = 0, regions = 0;
	Common::Array<int> stack;
	for (int i = 0; i < _w * _h; i++) {
		if (!_grid[i] || region[i] >= 0)
			continue;
		int size = 0;
		stack.push_back(i);
		region[i] = regions;
		while (!stack.empty()) {
			const int c = stack.back();
			stack.pop_back();
			size++;
			const int cx = c % _w, cy = c / _w;
			const int nb[4][2] = {{cx + 1, cy}, {cx - 1, cy}, {cx, cy + 1}, {cx, cy - 1}};
			for (const auto &q : nb)
				if (isOpen(q[0], q[1]) && region[q[1] * _w + q[0]] < 0) {
					region[q[1] * _w + q[0]] = regions;
					stack.push_back(q[1] * _w + q[0]);
				}
		}
		if (size > bestSize) {
			bestSize = size;
			bestRegion = regions;
		}
		regions++;
	}
	for (int i = 0; i < _w * _h; i++)
		_grid[i] = region[i] == bestRegion && bestRegion >= 0;
	for (Chamber &c : _chambers) {   // in fine cells from here on
		c._cx *= 4;
		c._cy *= 4;
		c._rx *= 4;
		c._ry *= 4;
	}
}

// ------------------------------------------------------------- cave mouths --
// The ways up and down are cave entrances built like U8's own (map 7, the
// caves north of Tenebrae): a recess two tiles wide in a room's north or west
// wall (the faces the camera sees), a rock post (392) at each front corner
// leaving a one-tile doorway, an arch stone (393) across the top and a rock
// roof. d = from the room into the rock; side = along the wall.

bool CaveGenerator::tileOpen(int tx, int ty) const {
	if (tx < 0 || ty < 0 || tx >= _tw || ty >= _th)
		return false;
	for (int y = ty * 4; y < ty * 4 + 4; y++)
		for (int x = tx * 4; x < tx * 4 + 4; x++)
			if (!isOpen(x, y))
				return false;
	return true;
}

bool CaveGenerator::tileRock(int tx, int ty) const {
	if (tx < 0 || ty < 0 || tx >= _tw || ty >= _th)
		return false;
	for (int y = ty * 4; y < ty * 4 + 4; y++)
		for (int x = tx * 4; x < tx * 4 + 4; x++)
			if (isOpen(x, y))
				return false;
	return true;
}

bool CaveGenerator::mouthOk(int tx, int ty, int dx, int dy) const {
	const int sx = dy == -1 ? 1 : 0, sy = dy == -1 ? 0 : 1;
	for (int k = -1; k < 3; k++)                // rock behind: recess + a tile either side
		if (!tileRock(tx + dx + sx * k, ty + dy + sy * k))
			return false;
	for (int k = 0; k < 2; k++)                 // and beyond
		if (!tileRock(tx + 2 * dx + sx * k, ty + 2 * dy + sy * k))
			return false;
	for (int k = -1; k < 3; k++)                // two rows of room in front
		for (int r = 0; r < 2; r++)
			if (!tileOpen(tx + sx * k - dx * r, ty + sy * k - dy * r))
				return false;
	return true;
}

void CaveGenerator::mouthTiles(const Mouth &m, int &r1x, int &r1y, int &r2x, int &r2y) const {
	const int sx = m._dy == -1 ? 1 : 0, sy = m._dy == -1 ? 0 : 1;
	r1x = m._tx + m._dx;
	r1y = m._ty + m._dy;
	r2x = r1x + sx;
	r2y = r1y + sy;
}

void CaveGenerator::split(int n, Common::Array<int> &parts) {
	// a run of n cells -> piece lengths of 4/3/2 cells, varied; a lone 1-cell
	// post only when the run itself is one cell (posts are costly in pieces)
	parts.clear();
	if (n == 1) {
		parts.push_back(1);
		return;
	}
	while (n > 0) {
		Common::Array<int> opts;
		Common::Array<double> w;
		for (int p = 4; p >= 2; p--)
			if (p <= n && n - p != 1) {
				opts.push_back(p);
				w.push_back(p == 4 ? 6 : p == 3 ? 3 : 2);
			}
		if (opts.empty()) {   // (n == 1 left over can't happen, but be safe)
			parts.push_back(n);
			break;
		}
		const int p = opts[weighted(w)];
		parts.push_back(p);
		n -= p;
	}
	for (int i = parts.size() - 1; i > 0; i--)
		SWAP(parts[i], parts[rollRange(0, i + 1)]);
}

// ------------------------------------------------------------------- build --

bool CaveGenerator::generate(CaveLevel &level) {
	_out.clear();
	layout();
	refine();
	if (_chambers.empty())
		return false;

	// walking distance from the first chamber: "up" near it, "down" far away
	int c0x = (int)_chambers[0]._cx, c0y = (int)_chambers[0]._cy;
	if (!isOpen(c0x, c0y)) {
		int best = 1 << 30;
		for (int y = 0; y < _h; y++)
			for (int x = 0; x < _w; x++)
				if (isOpen(x, y) && ABS(x - c0x) + ABS(y - c0y) < best) {
					best = ABS(x - c0x) + ABS(y - c0y);
					c0x = x;
					c0y = y;
				}
	}
	Common::Array<int> dist(_w * _h, -1);
	{
		Common::Queue<int> q;
		dist[c0y * _w + c0x] = 0;
		q.push(c0y * _w + c0x);
		while (!q.empty()) {
			const int c = q.pop();
			const int cx = c % _w, cy = c / _w;
			const int nb[4][2] = {{cx + 1, cy}, {cx - 1, cy}, {cx, cy + 1}, {cx, cy - 1}};
			for (const auto &p : nb)
				if (isOpen(p[0], p[1]) && dist[p[1] * _w + p[0]] < 0) {
					dist[p[1] * _w + p[0]] = dist[c] + 1;
					q.push(p[1] * _w + p[0]);
				}
		}
	}
	auto tileDist = [&](int tx, int ty) { return dist[(ty * 4 + 2) * _w + tx * 4 + 2]; };
	Common::Array<Mouth> cands;
	for (int ty = 0; ty < _th; ty++)
		for (int tx = 0; tx < _tw; tx++)
			for (int dir = 0; dir < 2; dir++) {
				const int dx = dir ? -1 : 0, dy = dir ? 0 : -1;
				if (mouthOk(tx, ty, dx, dy) && tileDist(tx, ty) >= 0) {
					Mouth m;
					m._tx = tx; m._ty = ty; m._dx = dx; m._dy = dy; m._ok = true;
					cands.push_back(m);
				}
			}
	if (cands.empty())
		return false;
	Mouth up = cands[0], down;
	for (const Mouth &m : cands)
		if (tileDist(m._tx, m._ty) < tileDist(up._tx, up._ty))
			up = m;
	for (const Mouth &m : cands)
		if (ABS(m._tx - up._tx) + ABS(m._ty - up._ty) > 6 &&
		        (!down._ok || tileDist(m._tx, m._ty) > tileDist(down._tx, down._ty)))
			down = m;
	{
		int maxDist = 0;
		for (int i = 0; i < _w * _h; i++)
			maxDist = MAX(maxDist, dist[i]);
		debug(1, "CaveGenerator: %u mouth spots, way down at walking distance %d of %d", cands.size(),
		      down._ok ? tileDist(down._tx, down._ty) : -1, maxDist);
	}
	const Mouth *mouths[2] = {&up, down._ok ? &down : nullptr};
	for (const Mouth *m : mouths) {
		if (!m)
			continue;
		int r[4];
		mouthTiles(*m, r[0], r[1], r[2], r[3]);
		for (int t = 0; t < 2; t++)
			for (int y = r[2 * t + 1] * 4; y < r[2 * t + 1] * 4 + 4; y++)
				for (int x = r[2 * t] * 4; x < r[2 * t] * 4 + 4; x++)
					setOpen(x, y, true);
	}

	auto cellMaxX = [](int x) { return OX + x * F + F - 1; };
	auto cellMaxY = [](int y) { return OY + y * F + F - 1; };
	auto nearOpen = [&](int x, int y, int r) {
		for (int dy = -r; dy <= r; dy++)
			for (int dx = -r; dx <= r; dx++)
				if (isOpen(x + dx, y + dy))
					return true;
		return false;
	};

	// Cutaway: rock with open floor behind it (north or west, within 4 cells)
	// is one wall layer high, so it never hides that floor
	Common::Array<uint8> low(_w * _h, 0);
	for (int y = 0; y < _h; y++)
		for (int x = 0; x < _w; x++) {
			if (isOpen(x, y))
				continue;
			for (int dy = 0; dy <= 4 && !low[y * _w + x]; dy++)
				for (int dx = 0; dx <= 4; dx++)
					if ((dx || dy) && isOpen(x - dx, y - dy)) {
						low[y * _w + x] = 1;
						break;
					}
		}
	for (const Mouth *m : mouths) {   // full-height rock around the entrances
		if (!m)
			continue;
		const int sx = m->_dy == -1 ? 1 : 0, sy = m->_dy == -1 ? 0 : 1;
		for (int k = -1; k < 3; k++)
			for (int r = 1; r < 3; r++) {
				const int cx = m->_tx + m->_dx * r + sx * k, cy = m->_ty + m->_dy * r + sy * k;
				for (int y = cy * 4; y < cy * 4 + 4; y++)
					for (int x = cx * 4; x < cx * 4 + 4; x++)
						if (inside(x, y))
							low[y * _w + x] = 0;
			}
	}
	auto isLow = [&](int x, int y) { return inside(x, y) && low[y * _w + x]; };
	auto hasLayer = [&](int layer, int x, int y) { return layer == 0 || !isLow(x, y); };
	auto exposed = [&](int layer, int x, int y) {
		// on the upper layer, tall rock also gets a face above neighbouring low
		// rock - but only near the floor
		return isOpen(x, y) || (layer == 1 && isLow(x, y) && nearOpen(x, y, 2));
	};

	// floor: every tile holding open floor
	Common::Array<uint8> floorTile(_tw * _th, 0);
	for (int y = 0; y < _h; y++)
		for (int x = 0; x < _w; x++)
			if (isOpen(x, y))
				floorTile[(y / 4) * _tw + x / 4] = 1;
	auto isFloorTile = [&](int tx, int ty) { return tx >= 0 && ty >= 0 && tx < _tw && ty < _th && floorTile[ty * _tw + tx]; };
	Common::Array<double> floorW;
	for (const CaveFrameUse &u : kCaveFloorFrames)
		floorW.push_back(u._count);
	for (int ty = 0; ty < _th; ty++)
		for (int tx = 0; tx < _tw; tx++)
			if (isFloorTile(tx, ty))
				put(301, kCaveFloorFrames[weighted(floorW)]._frame, OX + tx * TILE + TILE - 1, OY + ty * TILE + TILE - 1, Z);

	// walls, per layer: classify each rock cell by its exposed sides
	enum { kNone = 0, kAlongX, kAlongY, kPost };
	Common::Array<uint8> wallcell[2], face[2];
	Common::Array<int> parts;
	for (int layer = 0; layer < 2; layer++) {
		wallcell[layer].resize(_w * _h, kNone);
		face[layer].resize(_w * _h, 0);
		for (int y = 0; y < _h; y++)
			for (int x = 0; x < _w; x++) {
				if (isOpen(x, y) || !hasLayer(layer, x, y))
					continue;
				const bool n = exposed(layer, x, y - 1), s = exposed(layer, x, y + 1);
				const bool w = exposed(layer, x - 1, y), e = exposed(layer, x + 1, y);
				uint8 &c = wallcell[layer][y * _w + x];
				if ((n || s) && (w || e)) {
					c = kPost;
				} else if (n || s) {
					c = kAlongX;
					face[layer][y * _w + x] = s;   // south face visible
				} else if (w || e) {
					c = kAlongY;
					face[layer][y * _w + x] = e;   // east face visible
				} else if (exposed(layer, x - 1, y - 1) || exposed(layer, x + 1, y - 1) ||
				           exposed(layer, x - 1, y + 1) || exposed(layer, x + 1, y + 1)) {
					c = kPost;
				}
			}
		const int32 z = Z + 48 * layer;
		const Common::Array<uint8> &wc = wallcell[layer], &fc = face[layer];
		// x runs, row by row, same face direction
		for (int y = 0; y < _h; y++) {
			int x = 0;
			while (x < _w) {
				if (wc[y * _w + x] != kAlongX) {
					x++;
					continue;
				}
				const uint8 f = fc[y * _w + x];
				const int x0 = x;
				while (x < _w && wc[y * _w + x] == kAlongX && fc[y * _w + x] == f)
					x++;
				int cx = x0;
				split(x - x0, parts);
				for (int p : parts) {
					put(p == 1 ? 29 : xLen(p), p == 1 ? 0 : (f ? 1 : 0), cellMaxX(cx + p - 1), cellMaxY(y), z);
					cx += p;
				}
			}
		}
		for (int x = 0; x < _w; x++) {
			int y = 0;
			while (y < _h) {
				if (wc[y * _w + x] != kAlongY) {
					y++;
					continue;
				}
				const uint8 f = fc[y * _w + x];
				const int y0 = y;
				while (y < _h && wc[y * _w + x] == kAlongY && fc[y * _w + x] == f)
					y++;
				int cy = y0;
				split(y - y0, parts);
				for (int p : parts) {
					put(p == 1 ? 29 : yLen(p), p == 1 ? 0 : (f ? 1 : 0), cellMaxX(x), cellMaxY(cy + p - 1), z);
					cy += p;
				}
			}
		}
		for (int y = 0; y < _h; y++)
			for (int x = 0; x < _w; x++)
				if (wc[y * _w + x] == kPost)
					put(29, 0, cellMaxX(x), cellMaxY(y), z);
	}

	// Rock tops. Rock cells inside floor tiles are filled with black wall pieces
	// (rows merged into 64-128 long pieces, black posts for single cells) so the
	// rock top follows the fine edge.
	for (int layer = 0; layer < 2; layer++) {
		const int32 z = Z + 48 * layer;
		auto fill = [&](int x, int y) {
			return !isOpen(x, y) && isFloorTile(x / 4, y / 4) && hasLayer(layer, x, y) && wallcell[layer][y * _w + x] == kNone;
		};
		for (int y = 0; y < _h; y++) {
			int x = 0;
			while (x < _w) {
				if (!fill(x, y)) {
					x++;
					continue;
				}
				const int x0 = x;
				while (x < _w && fill(x, y))
					x++;
				int cx = x0;
				split(x - x0, parts);
				for (int p : parts) {
					if (p == 1)
						put(29, 6, cellMaxX(cx), cellMaxY(y), z);
					else
						put(xLen(p), 0, cellMaxX(cx + p - 1), cellMaxY(y), z);   // 0 = black frame
					cx += p;
				}
			}
		}
	}
	// Rock tiles with no floor get a black cap - but only where it hides floor
	// behind it (north/west). 2x2 blocks at the same height become one 256 cap.
	Common::Array<int> caps(_tw * _th, 0);
	for (int ty = 0; ty < _th; ty++)
		for (int tx = 0; tx < _tw; tx++) {
			if (isFloorTile(tx, ty))
				continue;
			int lowCells = 0;
			for (int y = ty * 4; y < ty * 4 + 4; y++)
				for (int x = tx * 4; x < tx * 4 + 4; x++)
					lowCells += isLow(x, y);
			const bool lowTile = lowCells > 8;
			const int reach = lowTile ? 2 : 4;
			bool hides = false;
			for (int dy = 0; dy <= reach && !hides; dy++)
				for (int dx = 0; dx <= reach && !hides; dx++)
					hides = isFloorTile(tx - dx, ty - dy);
			if (hides)
				caps[ty * _tw + tx] = Z + (lowTile ? 48 : 96);
		}
	for (int ty = 0; ty < _th; ty++)
		for (int tx = 0; tx < _tw; tx++) {
			const int h = caps[ty * _tw + tx];
			if (!h)
				continue;
			if (tx + 1 < _tw && ty + 1 < _th && caps[ty * _tw + tx + 1] == h && caps[(ty + 1) * _tw + tx] == h &&
			        caps[(ty + 1) * _tw + tx + 1] == h) {
				put(564, 2, OX + (tx + 2) * TILE - 1, OY + (ty + 2) * TILE - 1, h);
				caps[ty * _tw + tx + 1] = caps[(ty + 1) * _tw + tx] = caps[(ty + 1) * _tw + tx + 1] = 0;
			} else {
				put(334, 0, OX + tx * TILE + TILE - 1, OY + ty * TILE + TILE - 1, h);
			}
			caps[ty * _tw + tx] = 0;
		}

	// cave entrances: posts, arch stone, roof; bones before the way down;
	// marker eggs (teleport-egg shape 508, frame 1 - an inert destination):
	// quality 0xF0/0xF1 the doorway of the way up/down, 0xF2/0xF3 the arrival spot
	int32 upArriveX = 0, upArriveY = 0;
	for (int code = 0; code < 2; code++) {
		const Mouth *m = mouths[code];
		if (!m)
			continue;
		int r1x, r1y, r2x, r2y;
		mouthTiles(*m, r1x, r1y, r2x, r2y);
		int32 midX, midY, arrX, arrY;
		if (m->_dy == -1) {   // facing south: front edge along x
			const int32 fy = OY + m->_ty * TILE - 1;
			put(392, 2, OX + r1x * TILE + 63, fy, Z);            // left post
			put(392, 3, OX + (r2x + 1) * TILE - 1, fy, Z);       // right post
			midX = OX + (r1x + 1) * TILE;
			midY = OY + r1y * TILE + 64;
			arrX = midX;
			arrY = OY + (m->_ty + 1) * TILE + 64;
		} else {              // facing east: front edge along y
			const int32 fx = OX + m->_tx * TILE - 1;
			put(392, 2, fx, OY + r1y * TILE + 63, Z);            // north post
			put(392, 0, fx, OY + (r2y + 1) * TILE - 1, Z);       // south post
			midX = OX + r1x * TILE + 64;
			midY = OY + (r1y + 1) * TILE;
			arrX = OX + (m->_tx + 1) * TILE + 64;
			arrY = midY;
		}
		put(393, 8, OX + r1x * TILE + TILE - 1, OY + r1y * TILE + TILE - 1, Z + 48);   // arch stone
		put(393, 9, OX + r2x * TILE + TILE - 1, OY + r2y * TILE + TILE - 1, Z + 48);
		put(334, 0, OX + r1x * TILE + TILE - 1, OY + r1y * TILE + TILE - 1, Z + 96);   // roof
		put(334, 0, OX + r2x * TILE + TILE - 1, OY + r2y * TILE + TILE - 1, Z + 96);
		if (code == 1) {      // bones and skulls before the way down
			static const struct { int _shape, _size; uint8 _frames[4]; int _nframes; } bones[] = {
				{235, 96, {0, 1}, 2}, {237, 96, {0}, 1}, {359, 64, {0, 1, 2, 3}, 4}, {331, 32, {1, 2, 3}, 3}, {331, 32, {1, 2, 3}, 3},
			};
			// scattered either side of the way in - the walk from the arrival
			// spot to the doorway stays clear (bones are solid underfoot)
			const bool southFacing = m->_dy == -1;
			for (const auto &b : bones) {
				for (int t = 0; t < 20; t++) {
					const int32 bx = arrX + rollRange(-200, 201) + b._size / 2;
					const int32 by = arrY + rollRange(-120, 80) + b._size / 2;
					const int32 lo = southFacing ? bx - b._size + 1 : by - b._size + 1;
					const int32 hi = southFacing ? bx : by;
					const int32 lane = southFacing ? midX : midY;
					if (hi < lane - 96 || lo > lane + 96) {
						put(b._shape, b._frames[rollRange(0, b._nframes)], bx, by, Z);
						break;
					}
				}
			}
		}
		CaveItem mk;
		mk._shape = 508;
		mk._frame = 1;
		mk._z = Z;
		mk._x = midX; mk._y = midY; mk._quality = 0xF0 + code;
		_out.push_back(mk);
		mk._x = arrX; mk._y = arrY; mk._quality = 0xF2 + code;
		_out.push_back(mk);
		if (code == 0) {
			upArriveX = arrX;
			upArriveY = arrY;
		}
	}

	// frames: walls textured or black as their face is seen, picked the way U8's
	// own caves use them
	for (CaveItem &it : _out) {
		if (!alongX(it._shape) && !alongY(it._shape))
			continue;
		const bool visible = it._frame == 1;
		Common::Array<uint8> fr;
		Common::Array<double> w;
		for (int pass = 0; pass < 2 && fr.empty(); pass++)   // this height, else any
			for (const CaveFrameUse &u : kCaveWallFrames)
				if (u._shape == it._shape && (pass || u._z == it._z) && isBlackFrame(u._shape, u._frame) != visible) {
					fr.push_back(u._frame);
					w.push_back(u._count);
				}
		if (fr.empty())
			it._frame = visible ? 0 : (it._shape == 31 ? 2 : (it._shape == 26 || it._shape == 32) ? 7 : 2);
		else
			it._frame = fr[weighted(w)];
	}
	// posts (frame 0 placeholder): by the walls joined to them; fillers stay black
	Common::HashMap<uint64, int> xw, yw, xwMin, ywMin;
	for (uint i = 0; i < _out.size(); i++) {
		const CaveItem &it = _out[i];
		if (alongX(it._shape)) {
			xw[posKey(it._z, it._x, it._y)] = i;
			xwMin[posKey(it._z, it._x - alongX(it._shape) + 1, it._y)] = i;
		} else if (alongY(it._shape)) {
			yw[posKey(it._z, it._x, it._y)] = i;
			ywMin[posKey(it._z, it._x, it._y - alongY(it._shape) + 1)] = i;
		}
	}
	for (CaveItem &it : _out) {
		if (it._shape != 29 || it._frame != 0)
			continue;
		Common::String key;
		auto side = [&](const Common::HashMap<uint64, int> &m, uint64 k, char d) {
			if (!m.contains(k))
				return;
			const CaveItem &wall = _out[m[k]];
			if (!key.empty())
				key += ' ';
			key += d;
			key += isBlackFrame(wall._shape, wall._frame) ? 'B' : 'T';
		};
		side(yw, posKey(it._z, it._x, it._y - 32), 'N');
		side(ywMin, posKey(it._z, it._x, it._y + 1), 'S');
		side(xw, posKey(it._z, it._x - 32, it._y), 'W');
		side(xwMin, posKey(it._z, it._x + 1, it._y), 'E');
		if (key.empty())
			key = "-";
		Common::Array<uint8> fr;
		Common::Array<double> w;
		for (const CavePostUse &u : kCavePostFrames)
			if (key == u._joins) {
				fr.push_back(u._frame);
				w.push_back(u._count);
			}
		if (!fr.empty())
			it._frame = fr[weighted(w)];
	}

	// decor: stalagmites and pebbles, clear of the entrances
	const int sx0 = (upArriveX - OX) / F, sy0 = (upArriveY - OY) / F;   // the start cell
	Common::Array<uint8> taken(_w * _h, 0);
	auto markTaken = [&](int x, int y) {
		if (inside(x, y))
			taken[y * _w + x] = 1;
	};
	for (const Mouth *m : mouths) {
		if (!m)
			continue;
		const int sx = m->_dy == -1 ? 1 : 0, sy = m->_dy == -1 ? 0 : 1;
		for (int k = -1; k < 3; k++)
			for (int r = -1; r < 3; r++) {
				const int tx = m->_tx + sx * k - m->_dx * r, ty = m->_ty + sy * k - m->_dy * r;
				for (int y = ty * 4 - 2; y < ty * 4 + 6; y++)
					for (int x = tx * 4 - 2; x < tx * 4 + 6; x++)
						markTaken(x, y);
			}
	}
	const Common::Array<uint8> takenPortals = taken;
	auto openBlock = [&](int x, int y, int n, int mg) {
		for (int dy = -mg; dy < n + mg; dy++)
			for (int dx = -mg; dx < n + mg; dx++)
				if (!isOpen(x + dx, y + dy))
					return false;
		return true;
	};
	auto isTaken = [&](const Common::Array<uint8> &t, int x, int y) { return inside(x, y) && t[y * _w + x]; };
	for (int ty = 0; ty < _th; ty++)
		for (int tx = 0; tx < _tw; tx++) {
			const int x = tx * 4, y = ty * 4;
			if (!openBlock(x, y, 4, 2) || roll() >= 0.07 || ABS(x - sx0) + ABS(y - sy0) <= 10)
				continue;
			bool nearPortal = false;
			for (int j = -2; j < 6 && !nearPortal; j++)
				for (int i = -2; i < 6 && !nearPortal; i++)
					nearPortal = isTaken(takenPortals, x + i, y + j);
			if (nearPortal)
				continue;
			put(66, rollRange(0, 3), OX + tx * TILE + TILE - 1, OY + ty * TILE + TILE - 1, Z);   // stalagmite
			for (int j = 0; j < 4; j++)
				for (int i = 0; i < 4; i++)
					markTaken(x + i, y + j);
		}
	for (int y = 0; y < _h; y++)
		for (int x = 0; x < _w; x++)
			if (isOpen(x, y) && !taken[y * _w + x] && roll() < 0.015)
				put(465, rollRange(1, 15), cellMaxX(x), cellMaxY(y), Z);                   // pebbles

	// monsters: egg packs per room (U8's monster egg, shape 500: quality =
	// monster shape | probability bits, mapnum 1 = comes for the Avatar), tougher
	// further from the start and deeper down; the start chamber is safe
	double far = 1;
	for (const Chamber &c : _chambers)
		far = MAX(far, hypot(c._cx - sx0, c._cy - sy0));
	Common::Array<int> usedX, usedY;
	for (uint idx = 1; idx < _chambers.size(); idx++) {
		const Chamber &c = _chambers[idx];
		const RoomKind &k = kKinds[c._kind];
		const int n = k._packHi ? rollInt(k._packLo, k._packHi + (_depth - 1)) : 0;
		if (!n)
			continue;
		const double d = hypot(c._cx - sx0, c._cy - sy0) / far + 0.35 * (_depth - 1);
		static const uint16 shapes[5] = {119, 142, 76, 411, 83};   // skeleton, ghoul, kith, ghost, troll
		Common::Array<double> w;
		w.push_back(5.0);
		w.push_back(4.0);
		w.push_back(2.5 * d);
		w.push_back(2.0 * d);
		w.push_back(2.0 * MAX(0.0, d - 0.45));
		const uint16 lead = shapes[weighted(w)];
		for (int e = 0; e < n; e++) {
			const uint16 shape = roll() < 0.7 ? lead : shapes[weighted(w)];
			for (int t = 0; t < 40; t++) {
				const int x = (int)(c._cx + uniform(-0.6, 0.6) * c._rx);
				const int y = (int)(c._cy + uniform(-0.6, 0.6) * c._ry);
				if (!openBlock(x, y, 1, 1) || isTaken(taken, x, y))
					continue;
				bool spaced = true;
				for (uint u = 0; u < usedX.size(); u++)
					if (ABS(x - usedX[u]) + ABS(y - usedY[u]) < 3)
						spaced = false;
				if (!spaced)
					continue;
				usedX.push_back(x);
				usedY.push_back(y);
				CaveItem egg;
				egg._shape = 500;
				egg._x = cellMaxX(x);
				egg._y = cellMaxY(y);
				egg._z = Z;
				egg._quality = shape | (7 << 11);
				egg._mapNum = 1;
				_out.push_back(egg);
				break;
			}
		}
	}

	level._start = Point3(upArriveX, upArriveY, Z);
	level._items = _out;
	return true;
}

} // End of namespace Ultima8
} // End of namespace Ultima
