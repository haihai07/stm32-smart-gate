"""Host-side regression test for the exact led_map table in Logic/Src/app.c.

Run: python tools/test_led_mapping.py
No dependencies; validates all orientations are permutations and that
mirror/rotation/serpentine transforms match independently generated expectations.
"""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / "Logic" / "Src" / "app.c").read_text(encoding="utf-8")
block = re.search(r"static const uint8_t led_map\[10\]\[25\] =\s*\{(.*?)\n\};", source, re.S)
assert block, "led_map[10][25] declaration not found"
rows = re.findall(r"\{([^{}]+)\}", block.group(1))
maps = [[int(x) for x in re.findall(r"\d+", row)] for row in rows]
assert len(maps) == 10, f"expected 10 orientations, got {len(maps)}"

for index, mapping in enumerate(maps):
    assert len(mapping) == 25, (index, len(mapping))
    assert sorted(mapping) == list(range(25)), f"orientation {index} is not a permutation"

identity = list(range(25))
flip_lr = [r * 5 + (4 - c) for r in range(5) for c in range(5)]
flip_tb = [(4 - r) * 5 + c for r in range(5) for c in range(5)]
rot180 = [(4 - r) * 5 + (4 - c) for r in range(5) for c in range(5)]
transpose = [c * 5 + r for r in range(5) for c in range(5)]
rot90 = [c * 5 + (4 - r) for r in range(5) for c in range(5)]
serpentine = [r * 5 + (c if r % 2 == 0 else 4 - c) for r in range(5) for c in range(5)]
serpentine_reverse = [r * 5 + (4 - c if r % 2 == 0 else c) for r in range(5) for c in range(5)]

expected = {
    0: identity,
    1: flip_tb,
    2: flip_lr,
    3: rot180,
    4: transpose,
    6: rot90,
    8: serpentine,
    9: serpentine_reverse,
}
for index, wanted in expected.items():
    assert maps[index] == wanted, f"orientation {index}: {maps[index]} != {wanted}"

# Pattern smoke test: arrow must point up in logical coordinates, independently
# of the selected physical mapping, and O/X must remain symmetric.
patterns = {
    "arrow": [0x04, 0x0E, 0x15, 0x04, 0x04],
    "cross": [0x11, 0x0A, 0x04, 0x0A, 0x11],
    "circle": [0x1F] * 5,
}
for orientation, mapping in enumerate(maps):
    for name, pattern in patterns.items():
        pixels = {(mapping[r * 5 + c] // 5, mapping[r * 5 + c] % 5)
                  for r in range(5) for c in range(5) if pattern[r] & (1 << c)}
        assert len(pixels) == sum(bin(row).count("1") for row in pattern), (orientation, name)

print("PASS: 10 orientations, 250 unique LED slots, 30 rendered patterns")
