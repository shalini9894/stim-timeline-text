#include "svg_gate_labels.h"

#include <string>
#include <string_view>

#include "stim/diagram/diagram_util.h"
#include "tsim_gate_labels.h"

namespace tsim_labels {

using namespace stim_draw_internal;

// A dagger and each inverted Pauli factor reverse the rotation independently.
static std::string signed_angle(std::string_view value, bool reverse) {
    if (!reverse) return std::string(value);
    if (value.starts_with('-')) return std::string(value.substr(1));
    if (value.starts_with('+')) value.remove_prefix(1);
    return "-" + std::string(value);
}

static void write_angle(std::ostream &out, float x, float y, std::string_view angle) {
    out << R"(<text text-anchor="middle" font-family="monospace" font-size="11" fill="#17365c" x=")"
        << x << "\" y=\"" << y << "\"";
    if (utf8_char_count(angle) > 8) {
        out << R"( textLength="55" lengthAdjust="spacingAndGlyphs")";
    }
    out << ">" << angle << "</text>\n";
}

bool draw_logical_gate(DiagramTimelineSvgDrawer &drawer, const ResolvedTimelineOperation &op) {
    const auto gate = decode_gate(op.tag, stim::GATE_DATA[op.gate_type].name);
    if (!gate) return false;

    bool reverse = op.gate_type == stim::GateType::SPP_DAG;
    for (const auto &target : op.targets) {
        if (target.is_combiner()) continue;
        reverse ^= target.is_inverted_result_target();
    }
    const bool product = op.gate_type == stim::GateType::SPP || op.gate_type == stim::GateType::SPP_DAG;
    const bool u3 = gate->name == "U3";
    const bool dagger = product ? reverse : gate->name == "T_DAG";
    auto &out = drawer.svg_out;
    // Only validated numeric literals and fixed gate names enter the SVG.
    std::string_view name = gate->name;
    if (product && !gate->angle_count) name = dagger ? "TPP_DAG" : "TPP";
    drawer.reserve_drawing_room_for_targets(op.targets, name);
    // Spatial qubit order can differ from wire order. Place the shared angle
    // below the lowest endpoint, clear of the connector, with a rightward tie break.
    auto anchor = drawer.q2xy(op.targets.front().qubit_value()).xyz;
    for (const auto &target : op.targets) {
        if (target.is_combiner()) continue;
        const auto [x, y] = drawer.q2xy(target.qubit_value()).xyz;
        if (u3) {
            // Stack the parameters so a U3 fits in a single lattice cell.
            out << "<rect x=\"" << x - 29 << "\" y=\"" << y - 27
                << "\" width=\"58\" height=\"54\" rx=\"4\" fill=\"#eef5ff\" stroke=\"#17365c\"/>\n";
            out << "<text text-anchor=\"middle\" font-family=\"monospace\" font-size=\"15\" x=\""
                << x << "\" y=\"" << y - 12
                << "\">U<tspan baseline-shift=\"sub\" font-size=\"10\">3</tspan></text>\n";
            for (size_t k = 0; k < gate->angle_count; ++k) {
                write_angle(out, x, y + 12 * k, std::string(gate->angles[k]) + "π");
            }
            continue;
        }
        std::string subscript;
        if (product) subscript = target.pauli_type();
        else if (gate->angle_count) subscript = gate->name.back();

        SvgGateData data{1, "R", subscript, "", "#e0efff", "#17365c", 21, 11, 0};
        if (!gate->angle_count) {
            data.body = product ? "TPP" : "T";
            data.font_size = product ? 10 : 22;
            data.sub_font_size = product ? 8 : 11;
            if (dagger) data.body += "†";
            data.fill = "#ede6ff";
            data.text_color = "#492486";
        }
        drawer.draw_annotated_gate(x, y, data, {});
        if (y > anchor[1] || (y == anchor[1] && x > anchor[0])) anchor = {x, y};
    }
    if (gate->angle_count == 1) {
        write_angle(out, anchor[0], anchor[1] + 29, signed_angle(gate->angles[0], product && reverse) + "π");
    }
    out << "</g>\n";
    return true;
}

}  // namespace tsim_labels
