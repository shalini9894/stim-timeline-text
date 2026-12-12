"""Keep the vendored sources auditable across LF and CRLF checkouts."""

from hashlib import sha256
from pathlib import Path

VENDOR = Path(__file__).resolve().parents[1] / "cpp/vendor/stim"


def test_upstream_stim_digests():
    allowed = (VENDOR / "VENDORED_FILE_ALLOWLIST.txt").read_text().splitlines()
    sums = (VENDOR / "ORIGINAL_SHA256SUMS.txt").read_text().splitlines()
    originals = {name: digest for digest, name in (line.split() for line in sums)}
    assert len(allowed) == len(originals) == len(sums)
    assert set(allowed) == originals.keys()
    assert {path.relative_to(VENDOR).as_posix() for path in (VENDOR / "src").rglob("*") if path.is_file()} == set(allowed)
    changed = set()
    for name, digest in originals.items():
        data = (VENDOR / name).read_bytes().replace(b"\r\n", b"\n")
        if sha256(data).hexdigest() != digest:
            changed.add(name)
    assert changed == {
        "src/stim/diagram/circuit_timeline_helper.cc",
        "src/stim/diagram/circuit_timeline_helper.h",
        "src/stim/diagram/timeline/timeline_ascii_drawer.cc",
        "src/stim/diagram/timeline/timeline_svg_drawer.cc",
        "src/stim/diagram/timeline/timeline_svg_drawer.h",
    }
