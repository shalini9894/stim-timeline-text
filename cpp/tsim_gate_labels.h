#ifndef _STIM_DIAGRAM_TSIM_GATE_LABELS_H
#define _STIM_DIAGRAM_TSIM_GATE_LABELS_H

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace tsim_labels {

/// A logical gate and its angles in units of pi, in theta, phi, lambda order.
/// The views borrow from the original tag, which must outlive the label.
struct GateLabel {
    std::string_view name;
    std::array<std::string_view, 3> angles{};
    std::size_t angle_count = 0;
};

/// Recognizes Tsim's positional and legacy keyword tags on their storage gates.
std::optional<GateLabel> decode_gate(std::string_view tag, std::string_view stim_gate_name);

/// Decodes a tsim metadata tag into the logical gate label it represents.
/// Returns nullopt when the tag is not tsim's, so the caller keeps Stim's
/// own gate name untouched.
std::optional<std::string> logical_label(std::string_view tag, std::string_view stim_gate_name);

}  // namespace tsim_labels

#endif
