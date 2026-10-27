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

#include "common/array.h"
#include "ultima/ultima8/misc/common_types.h"
#include "ultima/ultima8/gfx/sprite_overrides.h"
#include "ultima/ultima8/gfx/shape_frame.h"

namespace Ultima {
namespace Ultima8 {

SpriteOverrides::Data *SpriteOverrides::_data = nullptr;
bool SpriteOverrides::_enabled = true;

SpriteOverrides::Data::~Data() {
	for (auto &f : _frames)
		delete f._value;
}

static inline uint32 frameKey(uint32 shape, uint32 frame) {
	return (shape << 16) | (frame & 0xFFFF);
}

void SpriteOverrides::clear() {
	delete _data;
	_data = nullptr;
}

bool SpriteOverrides::load(Common::SeekableReadStream &rs) {
	clear();

	if (rs.readUint32BE() != MKTAG('U', '8', 'S', 'O') || rs.readUint16LE() != 1)
		return false;
	const uint32 count = rs.readUint32LE();

	Data *d = new Data();
	Common::Array<uint8> pixels;
	for (uint32 i = 0; i < count; i++) {
		const uint32 shape = rs.readUint16LE();
		const uint32 frame = rs.readUint16LE();
		const int16 w = rs.readSint16LE();
		const int16 h = rs.readSint16LE();
		const int16 xoff = rs.readSint16LE();
		const int16 yoff = rs.readSint16LE();
		const uint8 key8 = rs.readByte();
		if (w <= 0 || h <= 0 || w > 1024 || h > 1024 || rs.err() || rs.eos()) {
			warning("SpriteOverrides: bad frame %u (shape %u frame %u)", i, shape, frame);
			delete d;
			return false;
		}
		pixels.resize(w * h);
		rs.read(pixels.data(), w * h);
		const uint32 key = frameKey(shape, frame);
		if (d->_frames.contains(key))
			continue;
		d->_frames[key] = new ShapeFrame(w, h, xoff, yoff, pixels.data(), key8);
		d->_shapes[shape] = true;
	}

	if (rs.err()) {
		delete d;
		return false;
	}
	_data = d;
	debug(1, "SpriteOverrides: loaded %u frames", d->_frames.size());
	return true;
}

bool SpriteOverrides::hasShape(uint32 shape) {
	return isEnabled() && _data->_shapes.contains(shape);
}

const ShapeFrame *SpriteOverrides::getFrame(uint32 shape, uint32 frame) {
	if (!isEnabled())
		return nullptr;
	auto it = _data->_frames.find(frameKey(shape, frame));
	return it == _data->_frames.end() ? nullptr : it->_value;
}

} // End of namespace Ultima8
} // End of namespace Ultima
