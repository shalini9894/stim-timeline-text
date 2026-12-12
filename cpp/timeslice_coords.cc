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

// Adapted from Stim v1.15.0, src/stim/diagram/detector_slice/detector_slice_set.cc.
// Time slices only need qubit geometry, so there is no detector simulation here.
#include "timeslice_coords.h"

#include <algorithm>
#include <cmath>

namespace stim_draw_internal {

// Stim shows all explicitly located qubits plus the qubits used from the first
// requested tick through the end of the circuit, including later slices.
static void collect_qubits(
    const stim::Circuit &circuit, std::map<uint64_t, std::vector<double>> &coordinates, uint64_t ticks_to_skip) {
    for (const auto &op : circuit.operations) {
        if (op.gate_type == stim::GateType::REPEAT) {
            const auto &body = op.repeat_block_body(circuit);
            if (ticks_to_skip) {
                const auto ticks = body.count_ticks();
                if (ticks == 0) {
                    continue;
                }
                const auto repeats = op.repeat_block_rep_count();
                // Include operations after the last TICK of the selected iteration.
                const auto skipped = (ticks_to_skip - 1) / ticks;
                if (skipped >= repeats) {
                    ticks_to_skip -= ticks * repeats;
                    continue;
                }
                // A single full iteration covers every qubit used by the body.
                ticks_to_skip = skipped + 1 < repeats ? 0 : ticks_to_skip - ticks * skipped;
            }
            collect_qubits(body, coordinates, ticks_to_skip);
            ticks_to_skip = 0;
            continue;
        }
        if (ticks_to_skip) {
            if (op.gate_type == stim::GateType::TICK) {
                ticks_to_skip--;
            }
            continue;
        }
        for (auto target : op.targets) {
            if (target.has_qubit_value()) {
                coordinates.try_emplace(target.qubit_value());
            }
        }
    }
}

static Coord<2> project(const std::vector<double> &coords) {
    float x = static_cast<float>(coords[0]);
    float y = coords.size() < 2 ? 0 : static_cast<float>(coords[1]);
    for (size_t k = 2; k < coords.size(); k++) {
        x += static_cast<float>(coords[k]) / k;
        y += static_cast<float>(coords[k]) / (k * k);
    }
    return {x, y};
}

TimesliceCoords TimesliceCoords::from(const stim::Circuit &circuit, float desired_unit_distance, uint64_t start_tick) {
    TimesliceCoords result;
    result.unit_distance = desired_unit_distance;
    result.coordinates = circuit.get_final_qubit_coords();
    collect_qubits(circuit, result.coordinates, start_tick);
    const size_t count = circuit.count_qubits();
    result.qubit_coords.reserve(count);
    for (size_t q = 0; q < count; q++) {
        auto it = result.coordinates.find(q);
        if (it == result.coordinates.end() || it->second.empty()) {
            result.qubit_coords.push_back({static_cast<float>(q), 0});
        } else {
            result.qubit_coords.push_back(project(it->second));
        }
    }
    if (result.coordinates.empty()) {
        return result;
    }

    // Stim chooses the rightmost used point and measures to its nearest distinct
    // neighbor, including default positions for gaps in the qubit numbering.
    Coord<2> biggest{-INFINITY, -INFINITY};
    for (const auto &entry : result.coordinates) {
        biggest = std::max(biggest, result.qubit_coords[entry.first]);
    }
    float closest_squared = INFINITY;
    for (const auto &point : result.qubit_coords) {
        if (point != biggest) {
            closest_squared = std::min(closest_squared, (biggest - point).norm2());
        }
    }
    const float distance = closest_squared == INFINITY ? 1 : std::sqrt(closest_squared);
    const float scale = desired_unit_distance / distance;
    for (auto &point : result.qubit_coords) {
        point *= scale;
    }
    std::vector<Coord<2>> used;
    used.reserve(result.coordinates.size());
    for (const auto &entry : result.coordinates) {
        used.push_back(result.qubit_coords[entry.first]);
    }
    auto [low, high] = Coord<2>::min_max(used);
    const auto offset = Coord<2>{16, 16} - low;
    for (auto &point : result.qubit_coords) {
        point += offset;
    }
    result.size = high - low + Coord<2>{32, 32};
    return result;
}

}  // namespace stim_draw_internal
