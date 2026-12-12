#pragma once

#include "stim/diagram/timeline/timeline_svg_drawer.h"

namespace tsim_labels {

/// Returns false when the ordinary Stim drawer should handle the operation.
bool draw_logical_gate(
    stim_draw_internal::DiagramTimelineSvgDrawer &drawer,
    const stim_draw_internal::ResolvedTimelineOperation &op);

}  // namespace tsim_labels
