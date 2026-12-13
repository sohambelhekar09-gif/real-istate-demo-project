"""Build material sections for the Residence static meshes. No dependencies.

Vertices are baked in Unreal coordinates (cm), relative to the supplied pivot.
Each section contains a packed little-endian stream of position, normal and UV0
followed by clockwise triangles with zero-based section-local indices.
"""
from math import cos, sin, sqrt, radians, pi, tau, hypot
from random import Random
from struct import Struct


_I32 = Struct('<i')
_VERTEX = Struct('<8f')
_TRI = Struct('<3I')


def _basis(rotation):
    """Local X, Y, Z expressed in Unreal world space. Roll, pitch, yaw."""
    r, p, y = map(radians, rotation)
    sr, sp, sy, cr, cp, cy = sin(r), sin(p), sin(y), cos(r), cos(p), cos(y)
    return ((cp * cy, cp * sy, sp),
            (sr * sp * cy - cr * sy, sr * sp * sy + cr * cy, -sr * cp),
            (-cr * sp * cy - sr * sy, -cr * sp * sy + sr * cy, cr * cp))


def _repeat(part, width, height):
    if part.get('uv') is not None:
        return part['uv']
    mat = part['mat']
    if mat in ('Rug', 'ArtA', 'ArtB'):
        return 1., 1.
    if mat in ('Marble', 'Oak'):
        cm = 300.
    elif mat in ('Walnut', 'DarkWood'):
        cm = 150.
    elif mat in ('Sofa', 'Linen') or mat.endswith('Fabric'):
        cm = 50.
    else:
        cm = 100.
    return width / cm, height / cm


class _Section:
    def __init__(self):
        self.vertices = bytearray()
        self.triangles = bytearray()

    def begin(self, part, origin):
        self.part = part
        self.center = tuple(c - o for c, o in zip(part['center'], origin))
        self.basis = _basis(part.get('rot') or (0, 0, 0))
        self.half = tuple(d * .5 for d in part['size'])
        if len(self.half) != 3 or min(self.half) <= 0:
            raise ValueError('Invalid size for %s: %s' % (part['label'], part['size']))
        self.radius = min(min(self.half), max(0., part.get('r') or 0.))

    def count(self):
        return len(self.vertices) // _VERTEX.size

    def vertex(self, p, n, u, v):
        a, b, c = self.basis
        ox, oy, oz = self.center
        x, y, z = p
        i, j, k = n
        self.vertices.extend(_VERTEX.pack(
            ox + x*a[0] + y*b[0] + z*c[0],
            oy + x*a[1] + y*b[1] + z*c[1],
            oz + x*a[2] + y*b[2] + z*c[2],
            i*a[0] + j*b[0] + k*c[0],
            i*a[1] + j*b[1] + k*c[1],
            i*a[2] + j*b[2] + k*c[2], u, v))

    def triangle(self, a, b, c):
        self.triangles.extend(_TRI.pack(a, b, c))

    def strip(self, top, width):
        # The surface parametrizations have dP/du x dP/dv = outward.
        # Reverse the geometric cross product for UE's front face.
        for a in range(top, top + width - 1):
            b = a + width
            self.triangle(a, b, b + 1)
            self.triangle(a, b + 1, a + 1)

    def save(self, stream):
        stream.write(_I32.pack(self.count()))
        stream.write(self.vertices)
        stream.write(_I32.pack(len(self.triangles) // _TRI.size))
        stream.write(self.triangles)


def _box_grid(half, r):
    """Return (core, offset) pairs, avoiding a zero-length center interval."""
    if r <= 0:
        return [(-half, 0.), (half, 0.)]
    count = 1 if r < 1 else (2 if r < 4 else 3)
    center = half - r
    left = [(-center, -r * i / count) for i in range(count, 0, -1)]
    middle = [(-center, 0.), (center, 0.)] if center > .0001 else [(0., 0.)]
    return left + middle + [(-c, -d) for c, d in reversed(left)]


def _box(s):
    # Signed U, V, outward axis for each face. Artwork always reads
    # left to right when seen from outside. On top U=X, V=Y.
    faces = [(1, 2, 3), (-1, 2, -3), (-2, -3, 1),
             (2, -3, -1), (1, -3, 2), (-1, -3, -2)]
    r = s.radius
    group = s.part.get('group')
    center = s.part['center']
    align = (group == 'Wall' or s.part['mat'] in ('Walnut', 'DarkWood')) and s.part.get('uv') is None
    grids = [_box_grid(h, r) for h in s.half]
    for ax, ay, az in faces:
        i, j, k = abs(ax)-1, abs(ay)-1, abs(az)-1
        sx, sy, sz = (1 if t > 0 else -1 for t in (ax, ay, az))
        w, h, d = s.half[i], s.half[j], s.half[k]
        ru, rv = _repeat(s.part, 2*w, 2*h)
        # Continuous wood grain across adjacent battens and drawer fronts,
        # and uninterrupted paint across door lintels.
        if align:
            u0 = sx*sum(a*b for a,b in zip(center, s.basis[i])) * ru/(2*w)
            v0 = sy*sum(a*b for a,b in zip(center, s.basis[j])) * rv/(2*h)
        width = len(grids[i])
        p, n = [0.] * 3, [0.] * 3
        for row, (cy, dy) in enumerate(grids[j]):
            first = s.count()
            for cx, dx in grids[i]:
                # Project each edge band onto the sphere swept by the
                # smaller core box. Adjacent faces share position and normal.
                norm = hypot(dx, dy, r) if r else 1.
                nx, ny, nz = dx/norm, dy/norm, r/norm if r else 1.
                x, y = cx+r*nx, cy+r*ny
                p[i], p[j], p[k] = sx*x, sy*y, sz*(d-r+r*nz)
                n[i], n[j], n[k] = sx*nx, sy*ny, sz*nz
                if group == 'Floor' and az == 3:
                    # A single 3m grid covers every floor section, keeping
                    # board courses aligned when swapping marble for oak.
                    u = (center[0] + sum(p[t]*s.basis[t][0] for t in range(3)))/300.
                    v = (center[1] + sum(p[t]*s.basis[t][1] for t in range(3)))/300.
                elif align:
                    u, v = u0+x*ru/(2*w), v0+y*rv/(2*h)
                else:
                    u, v = (x/w+1)*.5*ru, (y/h+1)*.5*rv
                s.vertex(p, n, u, v)
            if row:
                s.strip(first-width, width)


def _circle(size):
    # Angular detail tracks the silhouette size. Repeat the first position
    # exactly at the UV seam to avoid roundoff at the weld.
    steps = 12 if size < 3 else 20 if size < 10 else 32 if size < 30 else 48
    points = [(cos(tau*i/steps), -sin(tau*i/steps)) for i in range(steps)]
    return points + points[:1]


def _perimeter(x, y):
    return pi * (3*(x+y)-sqrt((3*x+y)*(x+3*y)))


def _canopy(s, count, rows):
    """A low-detail crown for the distant garden, batched with its neighbours."""
    x, y, z = s.half
    rng = Random(str(s.part['center']))
    p, q, yaw = (rng.random()*tau for _ in range(3))
    u0, v0 = rng.random(), rng.random()
    # Rotate the tile diagonally. Integer turns make U seamless, while
    # different crowns can have a different orientation and leaf size.
    du, dv = rng.choice(((1, 1), (1, -1), (2, 0), (-1, 1)))
    scale = rng.uniform(.84, 1.04) / hypot(du, dv)

    def point(a, b, c):
        # Broad lobes and small tips disrupt the outline. Leaf clusters face
        # different directions, so their normals need not follow a smooth ball.
        lobe = .13*sin(5*a + p + 3*c)*cos(4*b - q) + .075*cos(7*b + 4*c + q)
        latitude = hypot(a, b)
        d = 1.0 + lobe + rng.uniform(-.105, .105)*latitude
        normal = [(axis + rng.uniform(-.27, .27)*latitude)/size
                  for axis, size in ((a,x), (b,y), (c,z))]
        length = hypot(*normal)
        return (a*x*d, b*y*d, c*z*d), tuple(t/length for t in normal)

    def emit(sample, u, v):
        s.vertex(*sample, u0+du*u-dv*scale*v, v0+dv*u+du*scale*v)

    first, width = s.count(), count+1
    for j in range(1, rows):
        rad, height = sin(pi*j/rows), cos(pi*j/rows)
        start = s.count()
        ring = []
        for i in range(count):
            angle = yaw - tau*(i+rng.uniform(-.17,.17))/count
            ring.append(point(rad*cos(angle), rad*sin(angle), height))
        for i in range(width):
            emit(ring[i % count], i/count, j/rows)
        if j > 1:
            s.strip(start-width, width)
    last = s.count() - width
    top, bottom = point(0,0,1), point(0,0,-1)
    for i in range(count):
        pole = s.count()
        emit(top, (i+.5)/count, 0)
        emit(bottom, (i+.5)/count, 1)
        s.triangle(pole, first+i, first+i+1)
        s.triangle(pole+1, last+i+1, last+i)


def _ball(s):
    x, y, z = s.half
    # Small leaves need fewer segments than the larger decorative pieces.
    circle = _circle(2 if s.part['label'] in ('Leaf', 'Blade') else max(s.half))
    count, width = len(circle)-1, len(circle)
    rows = count // 2
    ru, rv = _repeat(s.part, _perimeter(x, y), .5*_perimeter((x+y)*.5, z))
    first = s.count()
    for j in range(1, rows):
        rad, height = sin(pi*j/rows), cos(pi*j/rows)
        start = s.count()
        for i, (cx, cy) in enumerate(circle):
            a, b, c = rad*cx, rad*cy, height
            length = hypot(a/x, b/y, c/z)
            s.vertex((a*x, b*y, c*z), (a/x/length, b/y/length, c/z/length),
                     i*ru/count, j*rv/rows)
        if j > 1:
            s.strip(start-width, width)
    # Separate pole UVs per wedge prevent a fold across the texture seam.
    last = s.count()-width
    for i in range(count):
        u = (i+.5)*ru/count
        pole = s.count()
        s.vertex((0, 0, z), (0, 0, 1), u, 0.)
        s.vertex((0, 0, -z), (0, 0, -1), u, rv)
        s.triangle(pole, first+i, first+i+1)
        s.triangle(pole+1, last+i+1, last+i)


def _cylinder(s):
    x, y, z = s.half
    r = min(s.radius, .98*min(x,y))
    circle = _circle(max(x, y))
    count, width = len(circle)-1, len(circle)
    height = 2*(z-r)+pi*r
    ru, rv = _repeat(s.part, _perimeter(x, y), height)
    # Cross-section samples are (angle of bevel, center height, distance
    # along profile). End caps use separate planar UVs and normals.
    if r:
        steps = 2 if r < 2 else 4
        profile = [(t, z-r, t*r) for t in (pi*i/(2*steps) for i in range(steps+1))]
        for i in range(1 if z-r < .0001 else 0, steps+1):
            t = pi/2 + pi*i/(2*steps)
            profile.append((t, r-z, height-(pi-t)*r))
    else:
        profile = [(pi/2, z, 0.), (pi/2, -z, height)]
    for j, (t, cz, distance) in enumerate(profile):
        start = s.count()
        st, ct = sin(t), cos(t)
        rx, ry = x-r+r*st, y-r+r*st
        for i, (a, b) in enumerate(circle):
            nx, ny, nz = ry*a*st, rx*b*st, (rx*b*b+ry*a*a)*ct
            length = hypot(nx, ny, nz)
            s.vertex((rx*a, ry*b, cz+r*ct), (nx/length, ny/length, nz/length),
                     i*ru/count, distance*rv/height)
        if j:
            s.strip(start-width, width)
    ru, rv = _repeat(s.part, 2*(x-r), 2*(y-r))
    for side in (1, -1):
        start = s.count()
        norm = (0, 0, side)
        s.vertex((0, 0, side*z), norm, .5*ru, .5*rv)
        for i, (a, b) in enumerate(circle[:-1]):
            s.vertex((a*(x-r), b*(y-r), side*z), norm,
                     (1+a*side)*.5*ru, (1+b)*.5*rv)
            p, q = start+1+i, start+1+(i+1)%count
            if side == 1:
                s.triangle(start, p, q)
            else:
                s.triangle(start, q, p)


def write_mesh(path, parts, origin):
    """Bake one mesh, keeping one draw section per (interaction, finish)."""
    sections = {}
    build = {'box': _box, 'ball': _ball, 'cyl': _cylinder}
    crowns = sum(p['label'] == 'Canopy' for p in parts)
    # Each crown uses 2 * sides * (rings - 1) triangles. Reduce detail in
    # denser groves, keeping their total below the exterior triangle budget.
    sides = min(16, max(4, int(sqrt(54000/max(1, crowns)))))
    rings = min(10, max(3, 1 + 54000 // (2*sides*max(1, crowns))))
    for part in parts:
        key = (part.get('group') or '', part['mat'])
        if key not in sections:
            sections[key] = _Section()
        section = sections[key]
        section.begin(part, origin)
        if part['label'] == 'Canopy' and part['shape'] == 'ball':
            _canopy(section, sides, rings)
        else:
            build[part['shape']](section)

    with open(path, 'wb') as stream:
        stream.write(_I32.pack(len(sections)))
        for (group, material), section in sections.items():
            for name in (material, group):
                data = name.encode('ascii')
                stream.write(_I32.pack(len(data)))
                stream.write(data)
            section.save(stream)
