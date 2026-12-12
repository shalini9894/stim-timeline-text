# Modifications to vendored Stim sources

Vendored from Stim v1.15.0 (commit 42e0b9e099180e8570407c33f87b4683cac00d81).

The allowlist contains 66 paths. The five files below differ from upstream.
To verify both the allowlist and the other 61 files, run
`python -m pytest tests/test_vendor.py` from the repository root. The
original file digests are in `ORIGINAL_SHA256SUMS.txt` with LF line endings.

## src/stim/diagram/circuit_timeline_helper.h and .cc

The resolver keeps the instruction tag on each resolved operation. When a
selected SVG range requires expansion, the resolver visits actual loop
iterations up to the last requested tick and uses absolute measurement
indices. The normal folded timeline retains symbolic loop indices.

## src/stim/diagram/timeline/timeline_ascii_drawer.cc

The single-qubit and Pauli-product paths call `tsim_labels::logical_label`
before layout so column widths account for logical gate labels.

## src/stim/diagram/timeline/timeline_svg_drawer.h and .cc

The drawer supports circuit timelines and spatial timeslices. It calls
`tsim_labels::draw_logical_gate` before dispatching to ordinary Stim gates.
Logical gate groups include all endpoints and the connector. Tagged
timeslices place successive operations sharing qubits in separate panels.
Qubit dot IDs use the actual tick and distinguish successive layers.

The drawer checks tick bounds before computing the grid, handles vacuous
detectors, and skips purely classical CZ pairs. The detector-slice mode
and its simulation dependencies are omitted. The geometry used for
timeslices is adapted from upstream's
`src/stim/diagram/detector_slice/detector_slice_set.cc` in
`cpp/timeslice_coords.cc` outside the vendored tree.
