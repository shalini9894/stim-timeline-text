#include "tsim_gate_labels.h"

#include <algorithm>

namespace tsim_labels {

static std::string_view trim(std::string_view s) {
    size_t b = 0, e = s.size();
    while (b < e && (s[b] == ' ' || s[b] == '\t')) b++;
    while (e > b && (s[e - 1] == ' ' || s[e - 1] == '\t')) e--;
    return s.substr(b, e - b);
}

// Validate the decimal syntax without rounding the original angle for display.
static bool is_angle(std::string_view value) {
    auto skip_sign = [&]() {
        if (value.starts_with('+') || value.starts_with('-')) value.remove_prefix(1);
    };
    auto digits = [&]() {
        const auto count = std::min(value.find_first_not_of("0123456789"), value.size());
        value.remove_prefix(count);
        return count;
    };
    skip_sign();
    size_t mantissa_digits = digits();
    if (value.starts_with('.')) {
        value.remove_prefix(1);
        mantissa_digits += digits();
    }
    if (!mantissa_digits) return false;
    if (value.starts_with('e') || value.starts_with('E')) {
        value.remove_prefix(1);
        skip_sign();
        if (!digits()) return false;
    }
    return value.empty();
}

std::optional<GateLabel> decode_gate(std::string_view tag, std::string_view stim_gate_name) {
    if (tag == "T" || tag.starts_with("T:")) {
        if (stim_gate_name == "S") return GateLabel{"T"};
        if (stim_gate_name == "S_DAG") return GateLabel{"T_DAG"};
        if (stim_gate_name == "SPP") return GateLabel{"TPP"};
        if (stim_gate_name == "SPP_DAG") return GateLabel{"TPP_DAG"};
        return std::nullopt;
    }

    size_t open = tag.find('(');
    if (open == std::string_view::npos || tag.back() != ')') {
        return std::nullopt;
    }
    std::string_view name = tag.substr(0, open);
    if (name == "R_PAULI") {
        if (stim_gate_name != "SPP" && stim_gate_name != "SPP_DAG") return std::nullopt;
    } else if (stim_gate_name != "I" || (name != "R_X" && name != "R_Y" && name != "R_Z" && name != "U3")) {
        return std::nullopt;
    }
    GateLabel label{name};
    label.angle_count = name == "U3" ? 3 : 1;
    constexpr std::array<std::string_view, 3> keys{"theta", "phi", "lambda"};
    auto body = tag.substr(open + 1, tag.size() - open - 2);
    const bool keyword = body.find('=') != std::string_view::npos;
    for (size_t i = 0; i < label.angle_count; i++) {
        const auto comma = body.find(',');
        if ((comma == std::string_view::npos) != (i + 1 == label.angle_count)) return std::nullopt;
        auto value = trim(body.substr(0, comma));
        if (comma != std::string_view::npos) body.remove_prefix(comma + 1);
        size_t slot = i;
        if (keyword) {
            const auto eq = value.find('=');
            if (eq == std::string_view::npos || !value.ends_with("*pi")) return std::nullopt;
            const auto key = value.substr(0, eq);
            slot = std::find(keys.begin(), keys.end(), key) - keys.begin();
            if (slot >= label.angle_count || !label.angles[slot].empty()) return std::nullopt;
            value.remove_prefix(eq + 1);
            value.remove_suffix(3);
        }
        if (!is_angle(value)) return std::nullopt;
        label.angles[slot] = value;
    }
    return label;
}

std::optional<std::string> logical_label(std::string_view tag, std::string_view stim_gate_name) {
    auto label = decode_gate(tag, stim_gate_name);
    if (!label) return std::nullopt;
    std::string out(label->name);
    if (!label->angle_count) return out;
    out += "(";
    for (size_t k = 0; k < label->angle_count; k++) {
        if (k > 0) out += ",";
        out.append(label->angles[k]);
    }
    out += ")";
    return out;
}

}  // namespace tsim_labels
