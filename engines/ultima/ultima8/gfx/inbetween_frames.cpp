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

#include "ultima/ultima8/misc/common_types.h"
#include "ultima/ultima8/gfx/inbetween_frames.h"
#include "ultima/ultima8/gfx/shape_frame.h"

namespace Ultima {
namespace Ultima8 {

InbetweenFrames::Data *InbetweenFrames::_data = nullptr;
bool InbetweenFrames::_enabled = true;

InbetweenFrames::Data::~Data() {
	for (auto &e : _frames)
		delete e._frame;
}

static inline uint64 pairKey(uint32 shape, uint32 a, uint32 b) {
	return (static_cast<uint64>(shape) << 32) | ((a & 0xFFFF) << 16) | (b & 0xFFFF);
}

void InbetweenFrames::clear() {
	delete _data;
	_data = nullptr;
}

bool InbetweenFrames::load(Common::SeekableReadStream &rs) {
	clear();

	if (rs.readUint32BE() != MKTAG('U', '8', 'I', 'B') || rs.readUint16LE() != 1)
		return false;
	const uint32 steps = rs.readUint16LE();
	const uint32 pairCount = rs.readUint32LE();
	if (steps < 2)
		return false;

	Data *d = new Data();
	d->_steps = steps;
	Common::Array<uint8> pixels;
	for (uint32 p = 0; p < pairCount; p++) {
		const uint32 shape = rs.readUint16LE();
		const uint32 a = rs.readUint16LE();
		const uint32 b = rs.readUint16LE();
		const uint64 key = pairKey(shape, a, b);
		const bool dup = d->_pairs.contains(key);
		if (!dup)
			d->_pairs[key] = d->_frames.size();

		for (uint32 k = 1; k < steps; k++) {
			const int16 w = rs.readSint16LE();
			const int16 h = rs.readSint16LE();
			const int16 xoff = rs.readSint16LE();
			const int16 yoff = rs.readSint16LE();
			const uint8 key8 = rs.readByte();
			if (w <= 0 || h <= 0 || w > 1024 || h > 1024 || rs.err() || rs.eos()) {
				warning("InbetweenFrames: bad frame in pair %u (shape %u %u->%u)", p, shape, a, b);
				delete d;
				return false;
			}
			pixels.resize(w * h);
			rs.read(pixels.data(), w * h);
			if (dup)
				continue;
			Entry e;
			e._shape = shape;
			e._frame = new ShapeFrame(w, h, xoff, yoff, pixels.data(), key8);
			d->_frames.push_back(e);
		}
		d->_shapes[shape] = true;
	}

	if (rs.err()) {
		delete d;
		return false;
	}
	_data = d;
	debug(1, "InbetweenFrames: loaded %u pairs, %u frames, %u steps", pairCount, d->_frames.size(), steps);
	return true;
}

bool InbetweenFrames::hasShape(uint32 shape) {
	return _data && _data->_shapes.contains(shape);
}

uint32 InbetweenFrames::findPair(uint32 shape, uint32 frameA, uint32 frameB) {
	if (!_data)
		return 0;
	auto it = _data->_pairs.find(pairKey(shape, frameA, frameB));
	if (it == _data->_pairs.end())
		return 0;
	return FRAME_BASE + it->_value;
}

const ShapeFrame *InbetweenFrames::getFrame(uint32 shape, uint32 frameId) {
	if (!_data || frameId < FRAME_BASE)
		return nullptr;
	const uint32 idx = frameId - FRAME_BASE;
	if (idx >= _data->_frames.size() || _data->_frames[idx]._shape != shape)
		return nullptr;
	return _data->_frames[idx]._frame;
}

} // End of namespace Ultima8
} // End of namespace Ultima
