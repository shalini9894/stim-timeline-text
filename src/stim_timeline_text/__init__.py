"""Native, tag-aware timeline and timeslice diagrams for Stim circuits."""

from __future__ import annotations

import html as _html

from stim_timeline_text._native import render_svg as _render_svg
from stim_timeline_text._native import render_timeline_text as _render

__version__ = "0.2.0"
__all__ = [
    "SvgDiagram",
    "TimelineTextDiagram",
    "render_timeline_svg",
    "render_timeline_text",
    "render_timeslice_svg",
]


class TimelineTextDiagram:
    """An ASCII timeline diagram. Renders as plain text, or as HTML in notebooks."""

    def __init__(self, text: str) -> None:
        self._text = text

    def __str__(self) -> str:
        return self._text

    def __repr__(self) -> str:
        return f"TimelineTextDiagram({self._text!r})"

    def _repr_html_(self) -> str:
        return f"<pre>{_html.escape(self._text)}</pre>"


def render_timeline_text(stim_program: str) -> TimelineTextDiagram:
    """Render a Stim circuit program as a tag-aware ASCII timeline diagram."""
    return TimelineTextDiagram(_render(stim_program))


class SvgDiagram:
    """A standalone SVG document that also displays inline in notebooks."""

    def __init__(self, svg: str) -> None:
        self._svg = svg

    def __str__(self) -> str:
        return self._svg

    def _repr_svg_(self) -> str:
        return self._svg


def _tick_bounds(tick: int | range | None) -> tuple[int, int]:
    if tick is None:
        return 0, 2**64 - 1
    if isinstance(tick, range):
        if tick.step != 1 or tick.stop <= tick.start:
            raise ValueError("tick must be a nonempty range with step 1")
        start, stop = tick.start, tick.stop
    elif isinstance(tick, int):
        start, stop = tick, tick + 1
    else:
        raise TypeError("tick must be an integer, a range, or None")
    if start < 0 or stop >= 2**64:
        raise ValueError("tick is outside the supported unsigned 64-bit range")
    return start, stop - start


def render_timeline_svg(stim_program: str, *, tick: int | range | None = None) -> SvgDiagram:
    """Draw wires, operations, repeat blocks and measurement annotations over time.

    Tick 0 is the region preceding the first TICK. A range excludes its stop.
    """
    start, count = _tick_bounds(tick)
    return SvgDiagram(_render_svg(stim_program, False, start, count, 0))


def render_timeslice_svg(
    stim_program: str, *, tick: int | range | None = None, rows: int | None = None
) -> SvgDiagram:
    """Draw selected tick regions on the qubit coordinate grid.

    Tick 0 precedes the first TICK. By default all regions are arranged in
    a roughly square grid. Set rows to choose the number of panel rows.
    """
    start, count = _tick_bounds(tick)
    if rows is not None and (not isinstance(rows, int) or rows < 1):
        raise ValueError("rows must be a positive integer or None")
    return SvgDiagram(_render_svg(stim_program, True, start, count, rows or 0))
