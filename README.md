# stim-timeline-text

Render [Stim](https://github.com/quantumlib/Stim) circuit programs as text
timelines, SVG timelines or SVG timeslices. The C++ renderer reads
[Tsim](https://github.com/QuEraComputing/tsim) tags while laying out each
operation. A tagged `S[T]` becomes a T gate, and a tagged Pauli rotation
keeps its angle even when an ordinary `SPP` acts on the same qubits.

## Install and run

To build this checkout with Python 3.10+ and a C++20 compiler, run
`python -m pip install .` from the repository root. A compatible prebuilt
wheel can also be installed directly with `python -m pip install path/to/file.whl`.

```python
from pathlib import Path
from stim_timeline_text import (
    render_timeline_text,
    render_timeline_svg,
    render_timeslice_svg,
)

program = """S[T] 0
I[R_X(-0.125)] 1
TICK
SPP[R_PAULI(0.25)] X0*Z1
TICK
M 0 1
"""
print(render_timeline_text(program))
timeline = render_timeline_svg(program)
slices = render_timeslice_svg(program, tick=range(0, 3), rows=1)
Path("timeline.svg").write_text(str(timeline), encoding="utf-8")
Path("timeslice.svg").write_text(str(slices), encoding="utf-8")
```

Both SVG objects display directly in Jupyter. Pass a Stim program string
or `str(stim_circuit)`. In a Tsim checkout that uses this renderer, call
`circuit.diagram("timeline-svg")` or `circuit.diagram("timeslice-svg")`
on a Tsim circuit using its usual gate syntax.

## Reading the SVGs

- Timelines run left to right. Full timelines fold repeat blocks.
- Both SVG functions accept `tick=None` (all), an integer, or a nonempty
  unit-step range. Tick 0 comes before the first `TICK`. Selecting a tick
  within a repeat shows that iteration with absolute measurement indices.
- Timeslices use `QUBIT_COORDS` or the qubit number along the horizontal
  axis. Set `rows` to arrange the panels. When a circuit contains Tsim gates
  and operations reuse a qubit in a tick, the renderer shows successive
  layers as separate panels. “Tick 0 / 2” means the second layer of tick 0.
- Blue rotation labels use multiples of π. A Pauli product has an axis on
  each wire and **one shared signed angle**. A dagger or an inverted Pauli
  factor reverses its sign. U₃ lists θ, φ, λ from top to bottom.
- Purple labels mark the T family. Each logical gate and its connector
  form one SVG group with a `data-gate` attribute.

| Stim program fragment | Logical SVG content |
|---|---|
| `S[T] 0`, `S_DAG[T] 1` | T, T† |
| `SPP[T] X0*Z1`, `SPP_DAG[T] Y2` | TPP with X and Z subscripts, TPP† with a Y subscript |
| `I[R_X(0.125)] 0` | R with an X subscript and 0.125π, likewise for Y and Z |
| `I[U3(0.5,0.25,-0.125)] 1` | U₃ and the angles 0.5π, 0.25π, −0.125π |
| `SPP[R_PAULI(0.25)] X0*Z1` | Connected X and Z rotations sharing 0.25π |

Both current positional tags and older keyword tags such as
`I[R_Z(theta=0.25*pi)]` are supported. User notes such as the suffix in
`S[T:note]` stay out of the diagram. Unrecognized tags fall back to Stim's
ordinary gate. Tsim stores `R_XX`, `R_YY` and `R_ZZ` as `R_PAULI`, so each
shows its two axes and angle. The original spelling cannot be recovered.

## Development

```sh
python -m pip install -e ".[test]"
python -m pytest tests
```

Tests compare each renderer against Stim 1.15.0 on 500 generated untagged
circuits. SVG tests also check tick selection, effective angles, U₃ parameter
order, Pauli products, unique qubit IDs, and tagged panel layout.

## Vendored Stim sources

The package includes 66 files from Stim v1.15.0 at commit
`42e0b9e099180e8570407c33f87b4683cac00d81`. The tag is needed before
Stim's native drawer builds its labels. Of the vendored files, 61 match
upstream and five contain the changes described in
[MODIFICATIONS.md](cpp/vendor/stim/MODIFICATIONS.md). The original Apache-2.0
licence is retained alongside the sources.

## Licence

Apache-2.0. Independent project with no affiliation to QuEra Computing or Google.
