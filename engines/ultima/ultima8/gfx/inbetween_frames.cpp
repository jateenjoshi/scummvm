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
#include "ultima/ultima8/gfx/sprite_overrides.h"

namespace Ultima {
namespace Ultima8 {

InbetweenFrames::Data *InbetweenFrames::_data = nullptr;
InbetweenFrames::Data *InbetweenFrames::_ovr = nullptr;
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
	delete _ovr;
	_ovr = nullptr;
}

bool InbetweenFrames::load(Common::SeekableReadStream &rs) {
	delete _data;
	_data = loadData(rs);
	if (_data && _ovr && _ovr->_steps != _data->_steps) {
		warning("InbetweenFrames: override set has %u steps, main set %u; dropping the override set", _ovr->_steps, _data->_steps);
		delete _ovr;
		_ovr = nullptr;
	}
	if (_data)
		debug(1, "InbetweenFrames: loaded %u frames, %u steps", _data->_frames.size(), _data->_steps);
	return _data != nullptr;
}

bool InbetweenFrames::loadOverrides(Common::SeekableReadStream &rs) {
	delete _ovr;
	_ovr = loadData(rs);
	if (_ovr && _data && _ovr->_steps != _data->_steps) {
		warning("InbetweenFrames: override set has %u steps, main set %u; ignoring it", _ovr->_steps, _data->_steps);
		delete _ovr;
		_ovr = nullptr;
	}
	if (_ovr)
		debug(1, "InbetweenFrames: loaded %u override frames", _ovr->_frames.size());
	return _ovr != nullptr;
}

InbetweenFrames::Data *InbetweenFrames::loadData(Common::SeekableReadStream &rs) {
	if (rs.readUint32BE() != MKTAG('U', '8', 'I', 'B') || rs.readUint16LE() != 1)
		return nullptr;
	const uint32 steps = rs.readUint16LE();
	const uint32 pairCount = rs.readUint32LE();
	if (steps < 2)
		return nullptr;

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
				return nullptr;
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
		return nullptr;
	}
	return d;
}

bool InbetweenFrames::hasShape(uint32 shape) {
	return (_data && _data->_shapes.contains(shape)) || (_ovr && _ovr->_shapes.contains(shape));
}

uint32 InbetweenFrames::findPair(uint32 shape, uint32 frameA, uint32 frameB) {
	// A replaced frame only blends with in-betweens made from the replacement art.
	const bool replaced = SpriteOverrides::getFrame(shape, frameA) != nullptr;
	Data *d = replaced ? _ovr : _data;
	if (!d)
		return 0;
	auto it = d->_pairs.find(pairKey(shape, frameA, frameB));
	if (it == d->_pairs.end())
		return 0;
	return (replaced ? OVERRIDE_BASE : FRAME_BASE) + it->_value;
}

const ShapeFrame *InbetweenFrames::getFrame(uint32 shape, uint32 frameId) {
	if (frameId < FRAME_BASE)
		return nullptr;
	const bool ovr = frameId >= OVERRIDE_BASE;
	const Data *d = ovr ? _ovr : _data;
	if (!d)
		return nullptr;
	const uint32 idx = frameId - (ovr ? OVERRIDE_BASE : FRAME_BASE);
	if (idx >= d->_frames.size() || d->_frames[idx]._shape != shape)
		return nullptr;
	return d->_frames[idx]._frame;
}

} // End of namespace Ultima8
} // End of namespace Ultima
