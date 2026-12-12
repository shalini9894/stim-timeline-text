/*
 * Copyright 2021 Google LLC
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#pragma once

#include <cstdint>
#include <map>
#include <vector>

#include "stim/circuit/circuit.h"
#include "stim/diagram/coord.h"

namespace stim_draw_internal {

/// Qubit-only subset of Stim's FlattenedCoords, shared across all displayed ticks.
struct TimesliceCoords {
    std::map<uint64_t, std::vector<double>> coordinates;
    std::vector<Coord<2>> qubit_coords;
    Coord<2> size{1, 1};
    float unit_distance = 1;

    static TimesliceCoords from(const stim::Circuit &circuit, float desired_unit_distance, uint64_t start_tick = 0);
};

}  // namespace stim_draw_internal
