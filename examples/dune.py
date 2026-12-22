"""A five-metre dune. The wind runs along +x. All distances are in metres."""

from axiom import Surface


def dune(x, y):
    v = y / 30
    d = x - 18*v*v
    u = d / (40 if d < 0 else 14)
    return 5 * max(0, 1 - u*u - v*v)**2


landscape = Surface(dune, (-45, 28), (-36, 36))

if __name__ == "__main__":
    landscape.render("build/dune.png", size=1280, azimuth=-58, elevation=24,
                     light=(-1, -0.35, 0.42), color=(255, 207, 140))
