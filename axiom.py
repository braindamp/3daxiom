"""Use a Python function as a continuous 3daxiom surface."""

import ctypes as ct
from array import array
from math import hypot
from numbers import Real
from os import fsencode
from pathlib import Path


class _Point(ct.Structure):
    _fields_ = [("x", ct.c_double), ("y", ct.c_double), ("z", ct.c_double)]


def _write_png(samples, steps, size, azimuth, elevation, light, color, path):
    # One call per frame. The native viewer borrows the packed samples.
    library = Path(__file__).resolve().parent / "build" / "lib3daxiom.so"
    write = ct.CDLL(str(library)).ax_surface_png
    write.argtypes = (ct.POINTER(ct.c_double), ct.c_uint, ct.c_uint,
                      ct.c_double, ct.c_double, _Point, _Point, ct.c_char_p)
    write.restype = ct.c_int
    xyz = (ct.c_double * len(samples)).from_buffer(samples)
    if not write(xyz, steps, size, azimuth, elevation,
                 _Point(*light), _Point(*color), fsencode(path)):
        raise OSError(f"Could not render surface to {path}")


def _axis(bounds, steps):
    lo, hi = bounds
    return [lo + (hi - lo) * (i / steps) for i in range(steps)] + [hi]


class Surface:
    """A height z = f(x, y) or a parametric point (x, y, z) = f(u, v)."""

    def __init__(self, function, u=(0, 1), v=(0, 1)):
        self.function = function
        self.u = u
        self.v = v

    def __call__(self, u, v):
        """Evaluate the authored function at the supplied domain coordinates."""
        value = self.function(u, v)
        if isinstance(value, Real):
            return (u, v, value)
        x, y, z = value
        return (x, y, z)

    def normal(self, u, v):
        """Estimate the oriented unit normal from the function, independent of the view."""
        du = (self.u[1] - self.u[0]) * 1e-5
        dv = (self.v[1] - self.v[0]) * 1e-5
        left = self(max(self.u[0], u - du), v)
        right = self(min(self.u[1], u + du), v)
        lower = self(u, max(self.v[0], v - dv))
        upper = self(u, min(self.v[1], v + dv))
        a, b, c = (r - l for r, l in zip(right, left))
        d, e, f = (r - l for r, l in zip(upper, lower))
        n = (b*f - c*e, c*d - a*f, a*e - b*d)
        length = hypot(*n)
        if not length:
            raise ValueError("Surface normal is undefined at this address")
        return tuple(component / length for component in n)

    def render(self, path, *, size=1024, steps=192, azimuth=35, elevation=25,
               light=(-1, -0.5, 1), color=(207, 220, 232)):
        """Render the current definition to a square PNG. Camera angles are degrees."""
        if not 128 <= size <= 2048 or steps < 1:
            raise ValueError("Expected size 128..2048 and positive steps")
        samples = array("d")
        vs = _axis(self.v, steps)
        for u in _axis(self.u, steps):
            for v in vs:
                samples.extend(self(u, v))
        _write_png(samples, steps, size, azimuth, elevation, light, color, path)
