#include <pybind11/pybind11.h>

#include <sstream>
#include <stdexcept>

#include "render_timeline_text.h"
#include "stim/diagram/timeline/timeline_svg_drawer.h"

namespace py = pybind11;

PYBIND11_MODULE(_native, m) {
    m.doc() = "Tag-aware timeline and timeslice diagrams for Stim circuits.";
    m.def(
        "render_svg",
        [](const std::string &program, bool timeslice, uint64_t start, uint64_t count, size_t rows) {
            using namespace stim_draw_internal;
            using Mode = DiagramTimelineSvgDrawerMode;
            stim::Circuit circuit(program.c_str());
            std::ostringstream out;
            DiagramTimelineSvgDrawer::make_diagram_write_to(
                circuit, out, start, count, timeslice ? Mode::SVG_MODE_TIME_SLICE : Mode::SVG_MODE_TIMELINE, rows);
            return out.str();
        },
        py::arg("program"), py::arg("timeslice"), py::arg("start"), py::arg("count"), py::arg("rows"),
        py::call_guard<py::gil_scoped_release>());
    m.def(
        "render_timeline_text",
        [](const std::string &stim_program) -> std::string {
            try {
                return stim_timeline_text::render_timeline_text(stim_program);
            } catch (const std::invalid_argument &e) {
                throw py::value_error(e.what());
            }
        },
        py::arg("stim_program"),
        "Render a Stim circuit program as an ASCII timeline diagram.");
}
