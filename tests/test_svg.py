"""Test displayed gate semantics, layout options, and upstream SVG compatibility."""

from xml.etree import ElementTree as ET

import pytest
import stim

from stim_timeline_text import render_timeline_svg, render_timeslice_svg


@pytest.fixture(params=[render_timeline_svg, render_timeslice_svg])
def render(request):
    return request.param


def labels(root):
    return ["".join(node.itertext()) for node in root.findall(".//{*}text")]


def test_product_rotation_stays_distinct_from_spp_and_real_noise(render):
    program = "SPP X0*Z1\nTICK\nSPP[R_PAULI(0.25)] X0*Z1\nTICK\nI_ERROR(0.25) 0"
    diagram = render(program)
    assert diagram._repr_svg_() == str(diagram) == str(render(program))
    root = ET.fromstring(str(diagram))
    assert root.tag == "{http://www.w3.org/2000/svg}svg"
    assert {"SPPX", "SPPZ", "0.25"} <= set(labels(root))
    group, = root.findall(".//{*}g[@data-gate='R_PAULI']")
    assert labels(group) == ["RX", "RZ", "0.25π"]
    assert len(group.findall("{*}path")) == 1


@pytest.mark.parametrize(
    "gate,product,angle",
    [
        ("SPP", "X0*Y1", "-0.125π"),
        ("SPP", "!X0*Y1", "0.125π"),
        ("SPP", "!X0*!Y1", "-0.125π"),
        ("SPP_DAG", "X0*Y1", "0.125π"),
        ("SPP_DAG", "X0*!Y1", "-0.125π"),
    ],
)
def test_effective_angle(render, gate, product, angle):
    root = ET.fromstring(str(render(f"{gate}[R_PAULI(-0.125)] {product}")))
    assert labels(root).count(angle) == 1


def test_each_product_has_one_annotation(render):
    root = ET.fromstring(str(render("SPP[R_PAULI(0.3)] X0*Z1 !X2*Z3")))
    assert {"0.3π", "-0.3π"} <= set(labels(root))


def test_rotation_tags_and_u3_parameter_order(render):
    positional = "I[R_Y(-2.5e-7)] 0\nTICK\nI[U3(0.5, 0.25, -0.125)] 1"
    legacy = "I[R_Y(theta=-2.5e-7*pi)] 0\nTICK\nI[U3(phi=0.25*pi, theta=0.5*pi, lambda=-0.125*pi)] 1"
    assert str(render(positional)) == str(render(legacy))
    root = ET.fromstring(str(render(positional)))
    assert "-2.5e-7π" in labels(root)
    assert labels(root.find(".//{*}g[@data-gate='U3']")) == ["U3", "0.5π", "0.25π", "-0.125π"]


def test_t_family_and_user_tags(render):
    root = ET.fromstring(str(render("S[T:note] 0\nS_DAG[T] 1\nTICK\nSPP_DAG[T] X0*Z1")))
    assert {"T", "T†", "TPP†X", "TPP†Z"} <= set(labels(root))


@pytest.mark.parametrize("storage,logical", [("SPP", "TPP_DAG"), ("SPP_DAG", "TPP")])
def test_inverted_t_product(render, storage, logical):
    root = ET.fromstring(str(render(f"{storage}[T] !X0*Z1")))
    group = root.find(f".//{{*}}g[@data-gate='{logical}']")
    prefix = "TPP†" if logical == "TPP_DAG" else "TPP"
    assert labels(group) == [prefix + "X", prefix + "Z"]


def test_angle_is_below_connector_even_when_qubit_numbers_run_upwards():
    program = "QUBIT_COORDS(0,1) 0\nQUBIT_COORDS(0,0) 1\nSPP[R_PAULI(0.25)] X0*Z1"
    root = ET.fromstring(str(render_timeslice_svg(program)))
    group = root.find(".//{*}g[@data-gate='R_PAULI']")
    x, z, angle = group.findall("{*}text")
    assert angle.text == "0.25π"
    assert float(angle.get("y")) > max(float(x.get("y")), float(z.get("y")))


def test_unknown_tags_cannot_inject_markup(render):
    assert str(render("I[R_Z(<evil/>)] 0\nH[T] 1")) == str(render("I 0\nH 1"))


def test_ticks_and_rows():
    circuit = "H 0\nTICK\nS[T] 1\nTICK\nI[R_X(0.25)] 0"
    for draw in (render_timeline_svg, render_timeslice_svg):
        result = labels(ET.fromstring(str(draw(circuit, tick=1))))
        assert "T" in result and "H" not in result and "RX" not in result
    slices = ET.fromstring(str(render_timeslice_svg(circuit, tick=range(1, 3), rows=2)))
    assert {"Tick 1", "Tick 2", "T", "0.25π"} <= set(labels(slices))
    assert slices.find(".//{*}rect[@id='tick_border:1:1_0:2']") is not None


def test_repeat_blocks():
    circuit = "REPEAT 3 {\nS[T] 0\nTICK\n}"
    assert "REP3" in str(render_timeline_svg(circuit))
    result = ET.fromstring(str(render_timeslice_svg(circuit)))
    assert labels(result).count("T") == 3
    assert [p.get("data-tick") for p in result.findall("{*}g[@data-tick]")] == ["0", "1", "2"]


def test_selected_iteration_has_absolute_record_index(render):
    circuit = "REPEAT 3 {\nS[T] 0\nM 1\nTICK\n}\nH 1"
    result = labels(ET.fromstring(str(render(circuit, tick=2))))
    assert result.count("T") == result.count("M") == 1
    assert "H" not in result and "REP3" not in result
    if render is render_timeline_svg:
        assert "rec[2]" in result


def test_dense_slice_shows_successive_operations_in_separate_panels():
    program = "I[R_X(0.25)] 0\nS[T] 0\nI[U3(0.25,0.35,-0.23)] 0\nSPP[R_PAULI(0.375)] X0*Y1"
    root = ET.fromstring(str(render_timeslice_svg(program, rows=2)))
    panels = root.findall("{*}g[@data-tick='0']")
    assert len(panels) == len({p.get("transform") for p in panels}) == 4
    assert [p.find("{*}g").get("data-gate") for p in panels] == ["R_X", "T", "U3", "R_PAULI"]
    assert {"Tick 0 / 1", "Tick 0 / 4", "-0.23π", "0.375π"} <= set(labels(root))
    ids = [node.get("id") for node in root.iter() if "id" in node.attrib]
    assert len(ids) == len(set(ids))


def test_multirow_qubit_ids_follow_absolute_ticks():
    root = ET.fromstring(str(render_timeslice_svg("H 0\nTICK\nH 0\nTICK\nH 0", rows=2)))
    dots = root.findall(".//{*}circle")
    assert sorted(dot.get("id") for dot in dots) == [f"qubit_dot:0:{i}" for i in range(3)]


@pytest.mark.parametrize("program", ["", "TICK", "DETECTOR", "CZ sweep[0] sweep[1]"])
def test_no_quantum_targets(render, program):
    root = ET.fromstring(str(render(program)))
    assert all(float(n) > 0 for n in root.get("viewBox").split()[2:])


@pytest.mark.parametrize("tick", [-1, range(2, 2), range(0, 4, 2), 3])
def test_reject_invalid_tick_selection(render, tick):
    with pytest.raises(ValueError):
        render("H 0\nTICK\nM 0", tick=tick)


def test_reject_invalid_rows():
    with pytest.raises(ValueError):
        render_timeslice_svg("H 0", rows=-1)


@pytest.mark.parametrize(
    "program",
    [
        "H 0\nCX 0 1\nTICK\nM 0 1\nDETECTOR rec[-1] rec[-2]",
        "S 1\nX_ERROR(0.1) 0\nTICK\nSPP X1*Y0",
        "QUBIT_COORDS(1,2) 1\nQUBIT_COORDS(1,4) 2\nCZ 1 2\nTICK\nM 1 2",
        "REPEAT 3 {\nH 0\nM 0\nTICK\n}",
    ],
)
def test_ordinary_svg_matches_stim(render, program):
    kind = "timeline-svg" if render is render_timeline_svg else "timeslice-svg"
    # Stim 1.15 repeats dot IDs across rows. Compare single-row output here.
    options = {"rows": 1} if render is render_timeslice_svg else {}
    assert str(render(program, **options)) == str(stim.Circuit(program).diagram(kind, **options))
