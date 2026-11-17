# Ringwatch concept model. Units = millimetres.
# Run: blender -b -P cad/build_watch.py   (renders to cad/renders, saves cad/ringwatch.blend)
import bpy, bmesh, math, os
from mathutils import Vector

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "renders")

# --- parameters -----------------------------------------------------------
WRIST_R   = 28.0   # wrist approximated as cylinder along X
STRAP_W   = 22.0   # Apple-Watch-ish strap width
STRAP_T   = 3.0
RING_OD, RING_ID, PCB_T = 37.0, 23.0, 1.6   # Adafruit 12-LED ring
BEZEL_OD, BEZEL_ID, BEZEL_T = 41.0, 21.0, 5.0
POD_A = dict(ang=-62, size=(24, 26, 8), label="Pod A: ESP32-C3 + mic + IMU")
POD_B = dict(ang= 62, size=(24, 30, 9), label="Pod B: LiPo + charger + amp")
TRANSDUCER_ANG = 180   # under the wrist
HOUR, MINUTE = 10, 2   # LEDs lit for 10:10

bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene

def mat(name, col, rough=0.5, metal=0.0, emit=0.0, alpha=1.0, trans=0.0):
    m = bpy.data.materials.new(name); m.use_nodes = True
    b = m.node_tree.nodes["Principled BSDF"]
    b.inputs["Base Color"].default_value = (*col, 1)
    b.inputs["Roughness"].default_value = rough
    b.inputs["Metallic"].default_value = metal
    if emit:
        b.inputs["Emission Color"].default_value = (*col, 1)
        b.inputs["Emission Strength"].default_value = emit
    if trans: b.inputs["Transmission Weight"].default_value = trans
    if alpha < 1:
        b.inputs["Alpha"].default_value = alpha
    return m

M = dict(
    strap=mat("strap", (0.04, 0.04, 0.045), 0.8),
    bezel=mat("bezel", (0.08, 0.08, 0.09), 0.35, 0.6),
    pcb=mat("pcb", (0.01, 0.01, 0.01), 0.4),
    led_off=mat("led_off", (0.8, 0.8, 0.78), 0.3),
    hour=mat("hour", (1.0, 0.45, 0.0), emit=25),
    minute=mat("minute", (0.0, 0.7, 1.0), emit=25),
    diff=mat("diffuser", (0.9, 0.9, 0.9), 0.6, alpha=0.35),
    podA=mat("podA", (0.12, 0.12, 0.13), 0.4, 0.3),
    podB=mat("podB", (0.12, 0.12, 0.13), 0.4, 0.3),
    xdcr=mat("transducer", (0.55, 0.55, 0.58), 0.25, 1.0),
    skin=mat("skin", (0.75, 0.52, 0.40), 0.6, alpha=0.25),
    floor=mat("floor", (0.18, 0.18, 0.19), 0.9),
)

def link(ob, m):
    ob.data.materials.append(m); return ob

def annulus(name, ro, ri, t, z0, m, seg=96):
    bm = bmesh.new()
    for r_, zz in ((ro, 0),):
        pass
    outer_b = [bm.verts.new((ro*math.cos(a), ro*math.sin(a), z0)) for a in [2*math.pi*i/seg for i in range(seg)]]
    outer_t = [bm.verts.new((v.co.x, v.co.y, z0+t)) for v in outer_b]
    inner_b = [bm.verts.new((ri*math.cos(a), ri*math.sin(a), z0)) for a in [2*math.pi*i/seg for i in range(seg)]]
    inner_t = [bm.verts.new((v.co.x, v.co.y, z0+t)) for v in inner_b]
    for i in range(seg):
        j = (i+1) % seg
        bm.faces.new((outer_b[i], outer_b[j], outer_t[j], outer_t[i]))
        bm.faces.new((inner_t[i], inner_t[j], inner_b[j], inner_b[i]))
        bm.faces.new((outer_t[i], outer_t[j], inner_t[j], inner_t[i]))
        bm.faces.new((inner_b[i], inner_b[j], outer_b[j], outer_b[i]))
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    ob = bpy.data.objects.new(name, me); sc.collection.objects.link(ob)
    for p in me.polygons: p.use_smooth = True
    return link(ob, m)

def band(name, a0, a1, r_in, t, w, m, seg=120):
    """Curved strap segment around X axis, angles in degrees from top (+Z)."""
    bm = bmesh.new(); rings = []
    for i in range(seg+1):
        a = math.radians(a0 + (a1-a0)*i/seg)
        ring = []
        for (r, x) in ((r_in, -w/2), (r_in, w/2), (r_in+t, w/2), (r_in+t, -w/2)):
            ring.append(bm.verts.new((x, r*math.sin(a), r*math.cos(a))))
        rings.append(ring)
    for i in range(seg):
        A, B = rings[i], rings[i+1]
        for k in range(4):
            l = (k+1) % 4
            bm.faces.new((A[k], A[l], B[l], B[k]))
    bm.faces.new(rings[0][::-1]); bm.faces.new(rings[-1])
    me = bpy.data.meshes.new(name); bm.to_mesh(me); bm.free()
    ob = bpy.data.objects.new(name, me); sc.collection.objects.link(ob)
    return link(ob, m)

def box_on_wrist(name, ang, size, m, bevel=2.0):
    sx, sy, sz = size
    bpy.ops.mesh.primitive_cube_add(size=1)
    ob = bpy.context.object; ob.name = name; ob.scale = (sx, sy, sz)
    bpy.ops.object.transform_apply(scale=True)
    md = ob.modifiers.new("bev", "BEVEL"); md.width = bevel; md.segments = 4
    a = math.radians(ang); r = WRIST_R + STRAP_T + sz/2 - 0.5
    ob.location = (0, r*math.sin(a), r*math.cos(a))
    ob.rotation_euler = (-a, 0, 0)
    bpy.ops.object.shade_smooth()
    return link(ob, m)

# --- wrist + strap --------------------------------------------------------
bpy.ops.mesh.primitive_cylinder_add(radius=WRIST_R-0.3, depth=110, rotation=(0, math.pi/2, 0), vertices=96)
wrist = bpy.context.object; wrist.name = "wrist_ref"; link(wrist, M["skin"]); bpy.ops.object.shade_smooth()
band("strap", -180, 180, WRIST_R, STRAP_T, STRAP_W, M["strap"])

# --- face: bezel + 12-LED ring + diffuser, empty centre ---------------------
top = WRIST_R + STRAP_T
face = bpy.data.objects.new("face", None); sc.collection.objects.link(face)
annulus("bezel_base", BEZEL_OD/2, BEZEL_ID/2, 1.5, top, M["bezel"])        # cup floor
annulus("bezel_outer", BEZEL_OD/2, RING_OD/2+0.3, BEZEL_T, top, M["bezel"]) # outer wall
annulus("bezel_inner", RING_ID/2-0.3, BEZEL_ID/2, BEZEL_T, top, M["bezel"]) # inner wall
annulus("ring_pcb", RING_OD/2, RING_ID/2, PCB_T, top+1.5, M["pcb"])
annulus("diffuser", RING_OD/2+0.5, RING_ID/2-0.5, 1.0, top+BEZEL_T, M["diff"])
rc = (RING_OD + RING_ID) / 4
for i in range(12):
    a = math.pi/2 - 2*math.pi*i/12          # LED 0 at 12 o'clock (+Y), clockwise
    bpy.ops.mesh.primitive_cube_add(size=1, location=(rc*math.cos(a), rc*math.sin(a), top+1.5+PCB_T+0.8))
    led = bpy.context.object; led.name = f"led_{i:02d}"; led.scale = (5, 5, 1.6)
    led.rotation_euler = (0, 0, a)
    m = M["hour"] if i == HOUR else M["minute"] if i == MINUTE else M["led_off"]
    link(led, m)
# face is rotated so 12 o'clock points toward the fingers (+X)
for ob in sc.objects:
    if ob.name.startswith(("bezel", "ring_pcb", "diffuser", "led_")):
        ob.rotation_euler.z += -math.pi/2
        ob.location = Vector((ob.location.y, -ob.location.x, ob.location.z))

# --- pods + transducer -----------------------------------------------------
box_on_wrist("podA_esp32", POD_A["ang"], POD_A["size"], M["podA"])
box_on_wrist("podB_battery", POD_B["ang"], POD_B["size"], M["podB"])
a = math.radians(TRANSDUCER_ANG); r = WRIST_R - 1.0
bpy.ops.mesh.primitive_cylinder_add(radius=7, depth=3, location=(0, r*math.sin(a), r*math.cos(a)), rotation=(-a, 0, 0))
link(bpy.context.object, M["xdcr"]); bpy.context.object.name = "bone_transducer"

# --- floor, lights, render -------------------------------------------------
bpy.ops.mesh.primitive_plane_add(size=600, location=(0, 0, -WRIST_R-STRAP_T-1))
link(bpy.context.object, M["floor"])
w = bpy.data.worlds.new("w"); sc.world = w; w.use_nodes = True
w.node_tree.nodes["Background"].inputs[0].default_value = (0.02, 0.02, 0.025, 1)
for ob in sc.objects:
    if ob.name == "diffuser": ob.hide_render = True   # concept render: show bare LEDs
for loc, e in (((-80, -90, 140), 1.5e5), ((120, 60, 90), 6e4)):
    L = bpy.data.lights.new("L", "AREA"); L.energy = e; L.size = 120
    o = bpy.data.objects.new("L", L); o.location = loc; sc.collection.objects.link(o)
    o.rotation_euler = (Vector((0, 0, 20)) - Vector(loc)).to_track_quat("-Z", "Y").to_euler()

for eng in ("BLENDER_EEVEE", "BLENDER_EEVEE_NEXT"):
    try: sc.render.engine = eng; break
    except TypeError: pass
try:
    sc.eevee.use_bloom = True
except AttributeError: pass
sc.render.resolution_x, sc.render.resolution_y = 1280, 900
sc.unit_settings.scale_length = 0.001; sc.unit_settings.length_unit = "MILLIMETERS"

cam_d = bpy.data.cameras.new("cam"); cam_d.lens = 60; cam_d.clip_start = 1; cam_d.clip_end = 5000
cam = bpy.data.objects.new("cam", cam_d); sc.collection.objects.link(cam); sc.camera = cam
def shoot(name, loc, target=(0, 0, 15)):
    cam.location = loc
    cam.rotation_euler = (Vector(target) - Vector(loc)).to_track_quat("-Z", "Y").to_euler()
    sc.render.filepath = os.path.join(OUT, name); bpy.ops.render.render(write_still=True)

os.makedirs(OUT, exist_ok=True)
shoot("hero.png", (150, -170, 170), (0, 0, 10))
shoot("top.png", (0.01, 0, 260), (0, 0, 30))
shoot("side.png", (260, 0, 20), (0, 0, 0))
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(HERE, "ringwatch.blend"))
