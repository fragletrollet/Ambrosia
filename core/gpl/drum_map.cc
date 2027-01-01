// Copyright 2011 Emilie Gillet (Grids). Changed 2026 for the XXL: plain C++, no AVR parts.
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <http://www.gnu.org/licenses/>.
#include "core/gpl/drum_map.h"

#include "core/gpl/drum_nodes.h"

namespace xxl {

static const uint8_t* const drum_map[5][5] = {
  { node_10, node_8, node_0, node_9, node_11 },
  { node_15, node_7, node_13, node_12, node_6 },
  { node_18, node_14, node_4, node_5, node_3 },
  { node_23, node_16, node_21, node_1, node_2 },
  { node_24, node_19, node_17, node_20, node_22 },
};

static uint8_t Mix(uint8_t a, uint8_t b, uint8_t balance) { return uint8_t((a * (255 - balance) + b * balance) >> 8); }

static uint8_t ReadDrumMap(int step, int instrument, uint8_t x, uint8_t y) {
  const int i = x >> 6, j = y >> 6, at = instrument * 32 + step;
  return Mix(Mix(drum_map[i][j][at], drum_map[i + 1][j][at], uint8_t(x << 2)),
             Mix(drum_map[i][j + 1][at], drum_map[i + 1][j + 1][at], uint8_t(x << 2)), uint8_t(y << 2));
}

int DrumMap::Evaluate(int step, uint8_t x, uint8_t y, uint8_t chaos, const uint8_t* fill, const uint8_t* random) {
  if (step == 0) for (int i = 0; i < 3; ++i) shake_[i] = uint8_t((random[i] * (chaos >> 2)) >> 8);
  int hits = 0;
  for (int i = 0; i < 3; ++i) {
    const int level = ReadDrumMap(step, i, x, y) + shake_[i];
    if ((level > 255 ? 255 : level) > 255 - fill[i]) hits |= (level > 192 ? 9 : 1) << i;
  }
  return hits;
}

}  // namespace xxl
