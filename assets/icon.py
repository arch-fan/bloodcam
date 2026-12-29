"""The icon of Bloodcam, in 3D: a drop of blood that watches, with the lens of a camera for a pupil.

    blender --background --python assets/icon.py -- FOLDER [SIZE…]

writes `FOLDER/hicolor/SIZExSIZE/apps/bloodcam.png`, and for the tray `bloodcam-off.png`, with the eye closed, and
`bloodcam-mute.png` and `bloodcam-off-mute.png`, with a point that says that the microphone is off.
Then `oxipng -o max --strip all` on them. A few pixels have no room for the drop of the large sizes, so
those have shapes of their own: a shorter drop and a larger eye.

The drop and its red are those of blood-lang.org: straight sides, and more light than shine.

The camera looks along +Y, Z goes up, and the belly of the drop is a sphere of radius 1 around the origin.
"""

import math
import os
import sys
import tempfile
from types import SimpleNamespace

import bpy
import numpy as np
from mathutils import Vector

# What changes from one size to another. `px` is what is rendered, a multiple of every size it is reduced to.
LARGE = dict(
    px=1024, sizes=(512, 256, 128, 64), closed=False, cell=.012,
    tip=1.74, tip_radius=.11,  # the drop: height and roundness of its tip
    eye=(-.27, .84), width=.75, upper=.33, lower=.40,  # the ball (depth, radius) and the opening of the lids
    iris=.40, pupil=.215, glow=.65, white=.6, through=.9,  # radii, and the light that each part gives by itself
    exposure=0,
)
SMALL = LARGE | dict(
    px=384, sizes=(48, 32), cell=.018, tip=1.56, tip_radius=.12,
    eye=(-.18, .95), width=.82, upper=.44, lower=.44, iris=.42, pupil=.26, glow=1.2, white=.8, through=1.2,
    exposure=.1,
)
TINY = SMALL | dict(px=528, sizes=(24, 22, 16), tip=1.46, upper=.48, lower=.48, iris=.44, pupil=.33, glow=1.6, white=1.6)
SMALL_OFF = SMALL | dict(closed=True, sizes=(48, 32), width=.72, upper=.30, lower=.30, line=.05, lash=.24, through=.25)
TINY_OFF = SMALL_OFF | dict(px=528, sizes=(24, 22, 16), tip=1.46, line=.075, lash=.30)

RED, GREY = (.86, .012, .045), (.33, .31, .32)
# The point of `mute`, as it is seen.
AMBER, EDGE = np.array((1, .76, .30)), np.array((.08, .07, .08))


# The shape of the drop: a function that is negative inside, made into a mesh.

def length(*v):
    return np.sqrt(sum(q * q for q in v))


def smooth_min(a, b, k):
    h = np.clip(.5 + .5 * (b - a) / k, 0, 1)
    return b * (1 - h) + a * h - k * h * (1 - h)


def smooth_max(a, b, k):
    return -smooth_min(-a, -b, k)


def fade(x, edge, soft):
    """1 below the edge, 0 above it."""
    return 1 / (1 + np.exp(np.clip((x - edge) / soft, -40, 40)))


def lid_edges(s, x, z):
    """The arcs of the two lids: each is negative on the side of the eye."""
    def arc(z, h):
        r = (s.width**2 + h * h) / (2 * h)
        return length(x, z - h + r) - r
    return arc(z, s.upper), arc(-z, s.lower)


def closed_line(s, x, y, z):
    """How much a point is of the line where the closed lids meet, or of its lashes."""
    _, out = lid_edges(s, x, z)
    line = np.exp(-(out / s.line)**4) * fade(np.abs(x), s.width, .03)
    r = (s.width**2 + s.lower**2) / (2 * s.lower)
    around = np.arctan2(x, r - s.lower - z)
    for at in (-.42, 0, .42):
        line = np.maximum(line, np.exp(-((around - at) * r / s.line)**4) * fade(np.abs(out - s.lash / 2), s.lash / 2, .02))
    return line * fade(y, -.3, .05) * fade(z, .1, .03)


def body(s, x, y, z):
    r = length(x, y)
    # The belly and the tip are balls, and the sides go straight from one to the other.
    h = s.tip - s.tip_radius
    b = (1 - s.tip_radius) / h
    a = math.sqrt(1 - b * b)
    k = z * a - r * b
    d = np.where(k < 0, length(r, z) - 1, np.where(k > a * h, length(r, z - h) - s.tip_radius, r * a + z * b - 1))
    # The lids go over the ball of the eye.
    depth, radius = s.eye
    d = smooth_min(d, length(x, y - depth, z) - radius - .06, .12)
    if s.closed:
        return d + .05 * closed_line(s, x, y, z)
    opening = smooth_max(*lid_edges(s, x, z), .03)
    d = d - .03 * np.exp(-(opening / .07)**2) * fade(y, -.3, .05)
    return smooth_max(d, -np.maximum(opening, y + .2), .045)


def surface(f, low, high, cell):
    """Surface nets: a vertex in each cell that the surface crosses, moved then onto the surface itself."""
    axes = [np.arange(a, b, cell, dtype=np.float32) for a, b in zip(low, high)]
    v = f(*np.meshgrid(*axes, indexing="ij")).astype(np.float32)
    n, cells = v.shape, tuple(k - 1 for k in v.shape)
    total, count = np.zeros((*cells, 3), np.float32), np.zeros(cells, np.float32)
    for a in range(3):
        b, c = (a + 1) % 3, (a + 2) % 3
        for i in (0, 1):
            for j in (0, 1):
                at = [slice(None)] * 3
                at[b], at[c] = slice(i, n[b] - 1 + i), slice(j, n[c] - 1 + j)
                at[a] = slice(0, -1)
                v0 = v[tuple(at)]
                at[a] = slice(1, None)
                v1 = v[tuple(at)]
                cross = (v0 < 0) != (v1 < 0)
                total[..., a] += np.where(cross, v0 / np.where(cross, v0 - v1, 1), 0)
                total[..., b] += cross * i
                total[..., c] += cross * j
                count += cross
    used = count > 0
    index = np.full(cells, -1)
    index[used] = np.arange(used.sum())
    points = (np.argwhere(used) + total[used] / count[used][:, None]) * cell + np.array(low)

    faces = []
    for a in range(3):
        b, c = (a + 1) % 3, (a + 2) % 3
        cross = np.diff((v < 0).astype(np.int8), axis=a) != 0
        e = np.argwhere(cross)
        e = e[(e[:, b] > 0) & (e[:, c] > 0) & (e[:, b] < n[b] - 1) & (e[:, c] < n[c] - 1)]
        step_b, step_c = np.eye(3, dtype=int)[b], np.eye(3, dtype=int)[c]
        quad = np.stack([index[tuple((e - p * step_b - q * step_c).T)] for p, q in ((1, 1), (0, 1), (0, 0), (1, 0))], 1)
        outside = v[tuple(e.T)] >= 0
        quad[outside] = quad[outside][:, ::-1]
        faces.append(quad)

    e = 1e-3 * np.eye(3)[:, :, None]
    for _ in range(3):
        p = points.T
        slope = np.stack([(f(*(p + e[k])) - f(*(p - e[k]))) / 2e-3 for k in range(3)], 1)
        far = f(*p) / np.maximum((slope**2).sum(1), .05)
        points = points - np.clip(far, -cell, cell)[:, None] * slope
    return points, np.concatenate(faces)


# Meshes and materials.

def add(name, points, faces, material, **attributes):
    m = bpy.data.meshes.new(name)
    m.from_pydata(points.tolist(), [], faces.tolist())
    m.polygons.foreach_set("use_smooth", [True] * len(m.polygons))
    m.materials.append(material)
    for key, value in attributes.items():
        m.attributes.new(key, "FLOAT", "POINT").data.foreach_set("value", value.astype(np.float32))
    o = bpy.data.objects.new(name, m)
    bpy.context.collection.objects.link(o)
    return o


def turned(profile, n=384):
    """What a lathe makes of a profile of (radius, distance towards the camera)."""
    t = np.linspace(0, 2 * np.pi, n, endpoint=False)
    points = np.concatenate([np.stack([r * np.cos(t), np.full(n, -d), r * np.sin(t)], 1) for r, d in profile])
    j, i = np.meshgrid(np.arange(n), np.arange(len(profile) - 1))
    i, j, k = i.ravel() * n, j.ravel(), (j.ravel() + 1) % n
    return points, np.stack([i + j, i + k, i + n + k, i + n + j], 1)


def dome(radius, depth, curve):
    """A cap of glass: `curve` is the radius of its sphere, in radii of the cap."""
    r = radius * curve
    base = depth - math.sqrt(r * r - radius * radius)
    return turned([(radius * math.cos(a), base + math.sqrt(r * r - (radius * math.cos(a))**2)) for a in np.linspace(0, math.pi / 2 - .002, 32)])


class Shader:
    """A material by its nodes. Every method gives back the output of a new one."""

    def __init__(self, name):
        self.material = bpy.data.materials.new(name)
        self.material.use_nodes = True
        self.nodes, self.links = self.material.node_tree.nodes, self.material.node_tree.links
        self.nodes.clear()

    def node(self, kind, *inputs, out=0, options={}, **named):
        n = self.nodes.new("ShaderNode" + kind)
        for key, value in options.items():
            setattr(n, key, value)
        for key, value in [*enumerate(inputs), *((k.replace("_", " "), v) for k, v in named.items())]:
            if isinstance(value, bpy.types.NodeSocket):
                self.links.new(value, n.inputs[key])
            elif value is not None:
                n.inputs[key].default_value = (*value, 1) if n.inputs[key].type == "RGBA" else value
        return n.outputs[out] if n.outputs else None

    def math(self, operation, *values):
        return self.node("Math", *values, options={"operation": operation})

    def smooth(self, x, low, high):
        """0 at `low`, 1 at `high`."""
        return self.node("MapRange", x, low, high, 0, 1, options={"interpolation_type": "SMOOTHSTEP"})

    def attribute(self, name):
        return self.node("Attribute", out="Fac", options={"attribute_name": name})

    def blend(self, factor, a, b, kind="MIX"):
        n = self.nodes.new("ShaderNodeMix")
        n.data_type, n.blend_type = "RGBA", kind
        for key, value in ((0, factor), (6, a), (7, b)):
            if isinstance(value, bpy.types.NodeSocket):
                self.links.new(value, n.inputs[key])
            else:
                n.inputs[key].default_value = (*value, 1) if key else value
        return n.outputs[2]

    def ramp(self, x, *stops):
        n = self.nodes.new("ShaderNodeValToRGB")
        self.links.new(x, n.inputs[0])
        elements = n.color_ramp.elements
        while len(elements) < len(stops):
            elements.new(.5)
        for element, (position, color) in zip(elements, stops):
            element.position, element.color = position, (*color, 1)
        return n.outputs[0]

    def position(self):
        return self.node("TexCoord", out="Object")

    def done(self, surface, volume=None):
        self.node("OutputMaterial", surface, volume)
        return self.material


def solid(name, color, **k):
    m = Shader(name)
    return m.done(m.node("BsdfPrincipled", Base_Color=color, **k))


def blood(s):
    """Thick blood: most of the light comes back from its surface, and the rest goes through it."""
    m = Shader("blood")
    color = GREY if s.closed else RED
    # The light of behind comes out below, on the side away from the lamp.
    towards = m.node("VectorMath", m.position(), tuple(Vector((.45, -.15, -.85)).normalized()), out="Value", options={"operation": "DOT_PRODUCT"})
    through = m.math("MULTIPLY", m.smooth(towards, .35, 1), s.through)
    if s.closed:
        line = m.attribute("line")
        color = m.blend(line, color, (.004, .003, .004))
        through = m.math("MULTIPLY", through, m.math("SUBTRACT", 1, line))
    thick = m.node("BsdfPrincipled", Base_Color=color, Roughness=.26, Coat_Weight=.6, Coat_Roughness=.1,
                   Emission_Color=(.5, .48, .5) if s.closed else (1, .005, .05), Emission_Strength=through)
    if s.closed:
        return m.done(thick)
    glass = m.node("BsdfPrincipled", Base_Color=(1, 1, 1), Roughness=.2, IOR=1.36, Transmission_Weight=1, Coat_Weight=.4, Coat_Roughness=.16)
    return m.done(m.node("MixShader", .3, thick, glass), m.node("VolumeAbsorption", Color=(1, 0, .015), Density=6))


def eye(s):
    depth, radius = s.eye
    flat = math.sqrt(radius**2 - s.iris**2)  # where the iris begins
    parts = []

    m = Shader("white")
    seen = m.attribute("seen")
    points, faces = turned([(radius * math.sin(a), radius * math.cos(a)) for a in np.linspace(math.pi - .05, math.asin(s.iris / radius), 160)])
    x, y, z = points.T
    # Under the lids it is dark, or it would shine through them.
    between = np.clip((.05 - np.maximum(*lid_edges(s, x, z))) / .04, 0, 1) * (y < 0)
    parts.append(add("white", points, faces, m.done(
        m.node("BsdfPrincipled", Base_Color=m.blend(seen, (.12, 0, .004), (.95, .90, .87)), Roughness=.18, Coat_Weight=1, Coat_Roughness=.02,
               Subsurface_Weight=.25, Subsurface_Radius=(.12, .04, .03), Subsurface_Scale=.4,
               Emission_Color=(1, .93, .9), Emission_Strength=m.math("MULTIPLY", seen, s.white))), seen=between))

    m = Shader("iris")
    x, y, z = (m.node("SeparateXYZ", m.position(), out=k) for k in range(3))
    r = m.math("SQRT", m.math("ADD", m.math("MULTIPLY", x, x), m.math("MULTIPLY", z, z)))
    # The fibres: noise that changes around the pupil and hardly along the radius.
    fibres = m.node("TexNoise", m.node("CombineXYZ", m.math("DIVIDE", x, r), m.math("DIVIDE", z, r), r), Scale=9, Detail=5, Roughness=.6)
    color = m.blend(.8, m.ramp(m.node("MapRange", r, s.pupil, s.iris), (0, (.05, 0, .004)), (.12, (1, .06, .09)), (.45, (.8, .008, .03)), (.8, (.25, .002, .01)), (1, (.04, 0, .003))),
                    m.ramp(fibres, (.32, (.12, .12, .12)), (.52, (.8, .8, .8)), (.7, (1.9, 1.9, 1.9))), "MULTIPLY")
    t = np.linspace(0, 1, 13)
    parts.append(add("iris", *turned([(s.iris + (s.pupil - s.iris) * k, flat - .02 - .05 * math.sin(k * math.pi / 2)) for k in t]), m.done(
        m.node("BsdfPrincipled", Base_Color=color, Roughness=.35, Emission_Color=color, Emission_Strength=s.glow,
               Normal=m.node("Bump", Strength=.5, Distance=.02, Height=fibres)))))

    # The pupil is a lens: its ring, the steps of its barrel and its glass.
    front = flat - .07
    parts.append(add("ring", *turned([(s.pupil * (1 + .09 * math.cos(a)), front + .004 + s.pupil * .09 * math.sin(a)) for a in np.linspace(0, math.pi, 13)]), solid("ring", (.35, .27, .27), Roughness=.22, Metallic=1)))
    steps = [(s.pupil * q, front - .03 * (j + k)) for j, q in enumerate((1, .86, .72, .58)) for k in (0, 1)]
    parts.append(add("barrel", *turned([*steps, (.0005, steps[-1][1])]), solid("barrel", (.10, .085, .09), Roughness=.32, Metallic=1)))
    parts[-1].data.polygons.foreach_set("use_smooth", [False] * len(parts[-1].data.polygons))
    parts.append(add("glass", *dome(s.pupil * .74, front + .02, 1.5), solid("glass", (.004, .001, .006), Roughness=.02, Specular_IOR_Level=1, Specular_Tint=(1, .35, .75))))

    # The cornea only reflects: glass here would take the light from the iris.
    m = Shader("cornea")
    wide = s.iris * 1.04
    parts.append(add("cornea", *dome(wide, math.sqrt(radius**2 - wide**2), 1.25), m.done(
        m.node("MixShader", m.node("Fresnel", 1.5), m.node("BsdfTransparent"), m.node("BsdfGlossy", Roughness=.015)))))
    for part in parts:
        part.location.y = depth


# Light and camera.

def lamp(at, size, power, color=(1, 1, 1), soft=(.15, .15), glossy=True):
    """A panel of light with soft edges, that is seen only in reflections."""
    m = Shader("lamp")
    x, y = (m.math("ABSOLUTE", m.node("SeparateXYZ", m.position(), out=k)) for k in (0, 1))
    shape = m.math("MULTIPLY", m.smooth(x, .5, .5 - soft[0] / 2), m.smooth(y, .5, .5 - soft[1] / 2))
    square = np.array([(-.5, -.5, 0), (.5, -.5, 0), (.5, .5, 0), (-.5, .5, 0)])
    o = add("lamp", square, np.array([(0, 1, 2, 3)]), m.done(m.node("MixShader", shape, m.node("BsdfTransparent"), m.node("Emission", color, power))))
    o.location, o.scale = at, (*size, 1)
    o.rotation_euler = (Vector((0, 0, .2)) - Vector(at)).to_track_quat("Z", "Y").to_euler()
    o.visible_camera, o.visible_glossy = False, glossy


def scene(s):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    points, faces = surface(lambda *p: body(s, *p), (-1.3, -1.3, -1.15), (1.3, 1.3, s.tip + .15), s.cell)
    if s.closed:
        add("drop", points, faces, blood(s), line=closed_line(s, *points.T))
    else:
        add("drop", points, faces, blood(s))
        eye(s)
    tint = (lambda *c: (1, 1, 1)) if s.closed else (lambda *c: c)
    lamp((-2.6, -5.2, 3.6), (2.0, 2.6), 20)
    lamp((-4.2, 1.5, 3.6), (1.7, 4.6), 55, tint(1, .5, .56), (.5, .9))
    lamp((4.5, -4, .5), (1.5, 4), 1.5, tint(1, .75, .75))
    lamp((-1, -4.5, -4.5), (5, 3), 3, tint(1, .8, .8), (1, 1), glossy=False)
    lamp((3.4, 2.6, 1.6), (1.2, 5.5), 10, tint(1, .3, .36), (.5, 1))
    lamp((-3.6, 2.8, -.6), (.9, 4.5), 8, tint(1, .4, .4), (.5, 1))
    lamp((1.0, 3.6, -2.6), (3.6, 2.6), 7, tint(1, .2, .17), (1, 1))

    c = bpy.context.scene
    c.world = bpy.data.worlds.new("world")
    c.world.color = (.05, .04, .045)
    c.camera = bpy.data.objects.new("camera", bpy.data.cameras.new("camera"))
    c.collection.objects.link(c.camera)
    c.camera.data.lens = 110
    tall = 1.03 * (s.tip + 1)
    c.camera.location = (0, -tall * 110 / 36, (s.tip - 1) / 2)
    c.camera.rotation_euler = (math.pi / 2, 0, 0)

    c.render.engine = "CYCLES"
    c.cycles.samples = 64
    c.cycles.use_denoising = True
    c.cycles.sample_clamp_indirect = 8
    c.render.film_transparent = True
    c.render.resolution_x = c.render.resolution_y = s.px
    c.render.image_settings.color_mode = "RGBA"
    c.view_settings.view_transform = "Standard"
    c.view_settings.exposure = s.exposure


def pixels(path):
    image = bpy.data.images.load(path)
    p = np.array(image.pixels[:], np.float32).reshape(image.size[1], image.size[0], 4)
    bpy.data.images.remove(image)
    return p


def reduce(p, size):
    """Each pixel is the mean of those that it covers, and the clear ones give no colour."""
    k = p.shape[0] // size
    p = np.concatenate([p[..., :3] * p[..., 3:], p[..., 3:]], 2).reshape(size, k, size, k, 4).mean((1, 3))
    return np.concatenate([p[..., :3] / np.maximum(p[..., 3:], 1e-6), p[..., 3:]], 2)


def mute(p):
    """`p` with a point in a corner, which says that the microphone is off: an eye cannot say it."""
    n, k = p.shape[0], 8
    radius, edge = .19 * n, max(1, .04 * n)
    x, y = (np.mgrid[0:n * k, 0:n * k][::-1] + .5) / k
    d = length(x - (n - radius - edge), y - (radius + edge))
    inside, whole = ((d < q).reshape(n, k, n, k).mean((1, 3))[..., None] for q in (radius, radius + edge))
    # The edge is dark, for the point to be seen on any colour.
    under = p[..., 3:] * (1 - whole)
    alpha = whole + under
    color = inside * AMBER + (whole - inside) * EDGE + under * p[..., :3]
    return np.concatenate([color / np.maximum(alpha, 1e-6), alpha], 2)


def write(p, path):
    image = bpy.data.images.new("icon", p.shape[1], p.shape[0], alpha=True)
    image.pixels.foreach_set(p.astype(np.float32).ravel())
    image.file_format = "PNG"
    os.makedirs(os.path.dirname(path), exist_ok=True)
    image.save(filepath=path)


def main(folder, *wanted):
    for shape in (LARGE, SMALL, TINY, SMALL_OFF, TINY_OFF):
        s = SimpleNamespace(**shape)
        sizes = [n for n in s.sizes if not wanted or str(n) in wanted]
        if not sizes:
            continue
        scene(s)
        with tempfile.TemporaryDirectory() as work:
            bpy.context.scene.render.filepath = os.path.join(work, "icon.png")
            bpy.ops.render.render(write_still=True)
            whole = pixels(bpy.context.scene.render.filepath)
        for n in sizes:
            name = os.path.join(folder, "hicolor", f"{n}x{n}", "apps", "bloodcam-off" if s.closed else "bloodcam")
            icon = reduce(whole, n)
            write(icon, name + ".png")
            if n <= 48:
                write(mute(icon), name + "-mute.png")


main(*sys.argv[sys.argv.index("--") + 1:])
