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

#ifndef ULTIMA8_WORLD_CAVE_GENERATOR_H
#define ULTIMA8_WORLD_CAVE_GENERATOR_H

#include "common/array.h"
#include "ultima/ultima8/misc/common_types.h"
#include "ultima/ultima8/misc/point3.h"

namespace Ultima {
namespace Ultima8 {

//! One item of a generated level: U8 shape/frame at a world position (the
//! item's origin, i.e. its max corner). Monster eggs carry quality/mapnum.
struct CaveItem {
	uint16 _shape = 0;
	uint16 _frame = 0;
	int32 _x = 0, _y = 0, _z = 0;
	uint16 _quality = 0;
	int16 _mapNum = -1;   // -1: the level's map
};

struct CaveLevel {
	Point3 _start;
	Common::Array<CaveItem> _items;
};

//! Procedural cave levels built from U8's own cave pieces (learned from map
//! 47): chambers and winding tunnels on the 128-unit floor grid, rock edges on
//! a 32-unit grid with the odd jog, wall/post frames picked as U8 uses them,
//! cave entrances like the ones north of Tenebrae (the ways up and down),
//! stalagmites, pebbles and monster egg packs that get tougher further in and
//! deeper down. A port of u8-procgen/gen2.py.
class CaveGenerator {
public:
	//! width/height in 128-unit tiles (16-190); depth = dungeon level (1 = top)
	CaveGenerator(uint32 seed, int depth, int width = 72, int height = 56);
	//! false if the layout had no room for the ways in and out (try another seed)
	bool generate(CaveLevel &level);

private:
	// random numbers (xorshift64*, own state so a seed always gives the same level)
	uint64 _rs;
	uint32 next();
	double uniform(double a, double b);   // [a, b)
	double roll() { return uniform(0, 1); }
	int rollInt(int a, int b);            // [a, b]
	int rollRange(int a, int b);          // [a, b)
	int weighted(const Common::Array<double> &weights);

	int _depth, _tw, _th, _w, _h;
	Common::Array<uint8> _tg;      // tile grid, 1 = open
	Common::Array<uint8> _grid;    // fine (32-unit) grid, 1 = open
	bool tileOpenAt(int x, int y) const { return _tg[y * _tw + x]; }
	bool inside(int x, int y) const { return x >= 0 && y >= 0 && x < _w && y < _h; }
	bool isOpen(int x, int y) const { return inside(x, y) && _grid[y * _w + x]; }
	void setOpen(int x, int y, bool o) { _grid[y * _w + x] = o; }

	struct Chamber { double _cx, _cy, _rx, _ry; int _kind; };
	Common::Array<Chamber> _chambers;
	void tdisc(double cx, double cy, double r);
	void carvePillars(const Chamber &c);
	void meander(double ax, double ay, double bx, double by, double amount, Common::Array<double> &pts);
	void carvePath(const Common::Array<double> &pts, double base);
	void layout();
	void refine();

	// cave mouths
	struct Mouth { int _tx, _ty, _dx, _dy; bool _ok = false; };
	bool tileOpen(int tx, int ty) const;
	bool tileRock(int tx, int ty) const;
	bool mouthOk(int tx, int ty, int dx, int dy) const;
	void mouthTiles(const Mouth &m, int &r1x, int &r1y, int &r2x, int &r2y) const;

	Common::Array<CaveItem> _out;
	void put(int shape, int frame, int32 x, int32 y, int32 z);
	void split(int n, Common::Array<int> &parts);
};

} // End of namespace Ultima8
} // End of namespace Ultima

#endif
