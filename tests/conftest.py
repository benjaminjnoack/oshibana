"""What oshibana's tests start from (flowerbox/docs/testing.md)."""

import pytest


@pytest.fixture
def baseline():
    """Compressed signal only, 4:1 at half sustain, medium attack (3.9 ms)
    and release (245 ms), tone open, level at noon (0 dB),
    detector high-pass off."""
    return {"fx": "on", "ratio": "4", "schpf": "off",
            "level": 0.5, "mix": 1.0, "sustain": 0.5, "attack": 0.5, "release": 0.5, "tone": 1.0}
