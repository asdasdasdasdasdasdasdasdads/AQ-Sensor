"""
Air Quality Monitor enclosure - Autodesk Fusion script
=======================================================
Builds the enclosure as solid bodies in a NEW design:
  Front shell  (bezel, display snap hooks, your SEN66 retainer, sensor
                compartment, board pegs, vents, USB-C / RESET openings)
  Back cover   (snaps in; kickstand hinge blocks + angle rack)
  Leg, Brace   (all-printed kickstand)

Run:  Utilities > Add-Ins > Scripts and Add-Ins > Scripts tab > "+" (or the
green plus) > pick the folder containing this file > select it > Run.
It asks for SEN6x_Example_Retainer.STEP, then takes ~30-60 s.

All sizes are millimetres and live in the VALUES section below. To change the
design, edit them and run the script again (it always makes a new design).
"""
import adsk.core, adsk.fusion, traceback, math, os

# =============================================================================
#  VALUES (mm)
# =============================================================================
wall, front_t, cover_t, cover_recess, D, corner_r = 2.2, 2.0, 2.4, 1.0, 30.0, 6.0
clr, cov_clr, peg_clr = 0.4, 0.25, 0.10
grove_hole, ada_hole = 2.0, 2.5

# Waveshare board (from its STEP model)
pcb_w, pcb_h = 106.02, 68.02
glass_dx, glass_dz = -0.04, 0.21
glass_to_pcb_back = 8.5
usb_uart_v, usb_usb_v, usb_depth = 55.04, 35.07, 10.12   # depth +0.4 (test fit)
reset_u, reset_depth = 46.46, 10.3

# Screen visible area (measured)
aa_left, aa_bottom, aa_w, aa_h = 5.23, 9.09, 95.54, 54.36
win_margin = 0.8

# Layout
left_margin, chin_h = 0.4, 36.0   # board centred: same 0.4 mm gap both sides
part_wall, part_gap, hook_room = 1.6, 3.0, 2.6

# Display hooks
hook_w, hook_t, hook_lip, hook_gap = 6.0, 1.2, 0.9, 0.15
hooks_top_u, hooks_bottom_u, left_ribs_v = [12, 92], [20, 94], []   # left wall now locates the board

# Sensor + retainer (retainer frame: sensor X 0..55.2, Y 0..25.6, plate Z 1..3)
sen_w, sen_h = 55.2, 25.6
ret_fx1 = 58.01            # finger extent (retainer X)
finger_room = 1.6

# Small boards (screw bosses for self-tapping screws)
boss_h, boss_d = 4.0, 5.0
ada_pilot, grove_pilot = 1.8, 1.6     # M2.3 x5 / M2 x5 self-tappers
ada_rotated = True                    # breakout turned 90 deg to fit the narrower case

# Display support posts on the back cover (press on the board's M2.5 standoffs)
glass_to_standoff_end = 12.5
support_gap, support_d, support_pin_d, support_pin_l = 0.3, 5.0, 2.0, 1.5
hole_inset = 4.01

# Cover snaps
tab_w, tab_len, tab_slit, tab_lip = 9.0, 15.0, 0.8, 1.2
tab_len_R = 12.5   # right wall: shorter so the slits clear the USB-C recesses
ledge_len, ledge_in, ledge_d = 8.0, 1.4, 1.6

# Kickstand
z_h, hinge_e = 72.0, 6.0
barrel_r, barrel_len, axle_d, hb_t, hb_hz = 5.0, 40.0, 5.0, 5.0, 6.0
axle_len = hb_t
leg_w, leg_t, leg_L, leg_b, lug_o, lug_t, lug_gap = 40.0, 4.0, 70.0, 28.0, 2.8, 3.0, 0.3
brace_w, brace_arm, brace_c, pin_d, peg_d = 22.0, 3.0, 38.0, 3.0, 4.0
rail_off, rail_w, rail_h = 15.0, 3.0, 3.5
notch_angles = [40, 50, 60, 70]

# Stand bracket: separate part carrying the hinge blocks + rack, screwed to the
# cover from inside (so both parts print flat without supports)
bracket_t = 3.0
bracket_half_w = 28.5
brk_boss_d, brk_boss_h = 7.0, 2.0
brk_pilot = 2.5          # M3 self-tapper pilot (use 2.2 for M2.6)
cover_screw_clear = 3.4  # M3 clearance hole in the cover
show_angle = 50

# =============================================================================
#  Derived
# =============================================================================
part_t = 2 * part_wall + part_gap
x0b = wall + left_margin
z_part0 = wall + chin_h
z_part1 = z_part0 + part_t
z0b = z_part1 + hook_room
W = x0b + pcb_w + clr + wall
H = z0b + pcb_h + hook_room + wall
y_pcb_back = front_t + glass_to_pcb_back
y_cover_in = D - cover_recess - cover_t
y_cover_out = D - cover_recess
sx = W - wall - finger_room - ret_fx1
sz = wall + (chin_h - sen_h) / 2
grove_x, grove_z = wall + 10.2, wall + chin_h / 2
ada_x, ada_z = wall + 23.0 + 17.78 / 2, wall + chin_h / 2   # rotated breakout, 2.8 mm from the Grove board
y_brk_out = y_cover_out + bracket_t
y_ax = y_brk_out + hinge_e
y_peg = y_brk_out + rail_h

tabs = {"L": [z0b + 12, z0b + 58], "R": [z0b + 10, z0b + 45], "T": [W / 2], "B": [25, W - 25]}
ledges = {"L": [12, 30, 80], "R": [12, 30, 72, 108], "T": [14, W - 14], "B": [12, W / 2, W - 12]}

def legB(a):
    r = math.radians(a)
    return (y_ax + leg_b * math.sin(r) - lug_o * math.cos(r),
            z_h - leg_b * math.cos(r) - lug_o * math.sin(r))

def notchZ(a):
    by, bz = legB(a)
    dy = by - y_peg
    return bz - math.sqrt(brace_c ** 2 - dy ** 2)

def tilt(a):
    r = math.radians(a)
    fy = y_ax + 3 * math.cos(r) + leg_L * math.sin(r)
    fz = z_h + 3 * math.sin(r) - leg_L * math.cos(r)
    return math.degrees(math.atan2(fz, fy - D))

_nz = [notchZ(a) for a in notch_angles]
brk_z0 = min(_nz) - 6
brk_z1 = z_h + hb_hz + 2
brk_screws = [(W / 2 + sx_, z_) for sx_ in (-22.0, 22.0) for z_ in (brk_z0 + 5, z_h - 11)]

# =============================================================================
#  Geometry helpers (TemporaryBRepManager, mm in / cm internally)
# =============================================================================
T = None
V = adsk.core.Vector3D.create
def cm(v): return v / 10.0
def P(x, y, z): return adsk.core.Point3D.create(cm(x), cm(y), cm(z))

def box(x0, y0, z0, x1, y1, z1):
    xa, xb = min(x0, x1), max(x0, x1)
    ya, yb = min(y0, y1), max(y0, y1)
    za, zb = min(z0, z1), max(z0, z1)
    obb = adsk.core.OrientedBoundingBox3D.create(
        P((xa + xb) / 2, (ya + yb) / 2, (za + zb) / 2), V(1, 0, 0), V(0, 1, 0),
        cm(xb - xa), cm(yb - ya), cm(zb - za))
    return T.createBox(obb)

def cyl(p1, p2, r):
    return T.createCylinderOrCone(P(*p1), cm(r), P(*p2), cm(r))

def cone(p1, r1, p2, r2):
    return T.createCylinderOrCone(P(*p1), cm(r1), P(*p2), cm(r2))

def union(a, b):
    T.booleanOperation(a, b, adsk.fusion.BooleanTypes.UnionBooleanType); return a
def cut(a, b):
    T.booleanOperation(a, b, adsk.fusion.BooleanTypes.DifferenceBooleanType); return a
def inter(a, b):
    T.booleanOperation(a, b, adsk.fusion.BooleanTypes.IntersectionBooleanType); return a

def cut_half(body, pt, n):
    """Remove everything on the +n side of the plane through pt."""
    n = V(*n); n.normalize()
    a = V(1, 0, 0)
    if abs(n.dotProduct(a)) > 0.9: a = V(0, 1, 0)
    l = a.crossProduct(n); l.normalize()
    w = n.crossProduct(l); w.normalize()           # l x w = n
    big = 400.0
    c = P(*pt)
    off = n.copy(); off.scaleBy(cm(big / 2)); c.translateBy(off)
    obb = adsk.core.OrientedBoundingBox3D.create(c, l, w, cm(big), cm(big), cm(big))
    return cut(body, T.createBox(obb))

def tri_prism(axis, a0, a1, pts):
    """Triangular prism along axis (0=x,1=y,2=z) from a0 to a1. pts are 3 (i, j)
    pairs in the other two axes, in increasing axis order."""
    ij = [k for k in range(3) if k != axis]
    def p3(a, i, j):
        v = [0, 0, 0]; v[axis] = a; v[ij[0]] = i; v[ij[1]] = j; return v
    lo = p3(a0, min(p[0] for p in pts), min(p[1] for p in pts))
    hi = p3(a1, max(p[0] for p in pts), max(p[1] for p in pts))
    b = box(*lo, *hi)
    for k in range(3):
        p, q, r = pts[k], pts[(k + 1) % 3], pts[(k + 2) % 3]
        e = (q[0] - p[0], q[1] - p[1])
        n = (e[1], -e[0])
        if n[0] * (r[0] - p[0]) + n[1] * (r[1] - p[1]) > 0: n = (-n[0], -n[1])
        cut_half(b, p3((a0 + a1) / 2, p[0], p[1]), p3(0, n[0], n[1]))
    return b

def rr(x0, z0, w, h, r, y0, y1):
    """Rounded rectangle (in XZ) extruded along Y."""
    r = max(0.05, min(r, w / 2 - 0.01, h / 2 - 0.01))
    b = box(x0 + r, y0, z0, x0 + w - r, y1, z0 + h)
    union(b, box(x0, y0, z0 + r, x0 + w, y1, z0 + h - r))
    for x in (x0 + r, x0 + w - r):
        for z in (z0 + r, z0 + h - r):
            union(b, cyl((x, y0, z), (x, y1, z), r))
    return b

# --- wall frames: s = along the wall from pos, y = depth, k = inwards ---
def wpt(w, pos, s, y, k):
    if w == "L": return (wall + k, y, pos + s)
    if w == "R": return (W - wall - k, y, pos + s)
    if w == "B": return (pos + s, y, wall + k)
    if w == "T": return (pos + s, y, H - wall - k)

def wbox(w, pos, s0, s1, y0, y1, k0, k1):
    return box(*wpt(w, pos, s0, y0, k0), *wpt(w, pos, s1, y1, k1))

def wprism(w, pos, s0, s1, yk_pts):
    """Prism along the wall with a profile given as (y, k) points."""
    if w in ("L", "R"):         # axis z, profile in (x, y)
        pts = [(wpt(w, pos, 0, y, k)[0], y) for (y, k) in yk_pts]
        return tri_prism(2, pos + s0, pos + s1, pts)
    else:                       # axis x, profile in (y, z)
        pts = [(y, wpt(w, pos, 0, y, k)[2]) for (y, k) in yk_pts]
        return tri_prism(0, pos + s0, pos + s1, pts)

# =============================================================================
#  FRONT SHELL
# =============================================================================
def hook(xc, zi, dirz):
    """Display snap hook rooted on the front plate. dirz = lip direction."""
    yp = y_pcb_back
    b = box(xc - hook_w / 2, front_t - 0.01, zi, xc + hook_w / 2, yp + 2.7, zi - dirz * hook_t)
    zl = zi + dirz * hook_lip
    union(b, tri_prism(0, xc - hook_w / 2, xc + hook_w / 2, [(yp + 0.1, zi), (yp + 0.1, zl), (yp + 1.1, zl)]))
    union(b, tri_prism(0, xc - hook_w / 2, xc + hook_w / 2, [(yp + 0.1, zi), (yp + 1.1, zl), (yp + 2.7, zi)]))
    return b

def boss(x, z, pilot):
    b = cyl((x, front_t - 0.01, z), (x, front_t + boss_h, z), boss_d / 2)
    cut(b, cyl((x, front_t + 0.01, z), (x, front_t + boss_h + 1, z), pilot / 2))
    return b

def make_tab_lip(w, pos):
    a = wprism(w, pos, -tab_w / 2, tab_w / 2, [(y_cover_out, 0), (y_cover_out, tab_lip), (D, 0.15)])
    union(a, wprism(w, pos, -tab_w / 2, tab_w / 2, [(y_cover_out, 0), (D, 0.15), (D, 0)]))
    return a

def build_front(retainer_bodies):
    s = rr(0, 0, W, H, corner_r, 0, D)
    cut(s, rr(wall, wall, W - 2 * wall, H - 2 * wall, corner_r - wall, front_t, D + 1))

    # partition (two walls, air gap)
    for z0 in (z_part0, z_part1 - part_wall):
        union(s, box(wall - 0.01, front_t - 0.01, z0, W - wall + 0.01, y_cover_in - 0.3, z0 + part_wall))

    # display hooks + locating ribs
    for u in hooks_top_u:
        union(s, hook(x0b + u, z0b + pcb_h + hook_gap, -1))
    for u in hooks_bottom_u:
        union(s, hook(x0b + u, z0b - hook_gap, +1))
    for v in left_ribs_v:
        xr = x0b + glass_dx - 0.25
        union(s, box(xr - 1.2, front_t - 0.01, z0b + v - 3, xr, front_t + 8, z0b + v + 3))

    # screw bosses for the Grove board and the (rotated) breakout
    for dz in (-10, 10):
        union(s, boss(grove_x, grove_z + dz, grove_pilot))
    hx, hz = (6.35, 10.16) if ada_rotated else (10.16, 6.35)
    for dx in (-hx, hx):
        for dz in (-hz, hz):
            union(s, boss(ada_x + dx, ada_z + dz, ada_pilot))

    # cover catches + ledges
    for w, ps in tabs.items():
        for p in ps: union(s, make_tab_lip(w, p))
    for w, ps in ledges.items():
        for p in ps: union(s, wbox(w, p, -ledge_len / 2, ledge_len / 2, y_cover_in - ledge_d, y_cover_in, -0.01, ledge_in))

    # SEN66 retainer: replace the front plate over its faceplate, trimmed to the chin
    x_lo = max(wall, sx - 9.9)
    cut(s, box(x_lo, -1, wall, W - wall, front_t, z_part0))
    trim = box(x_lo, -1, wall, W - wall, D, z_part0)
    for rb in retainer_bodies:
        inter(rb, trim)
        union(s, rb)

    # --- openings ---
    win_x = x0b + glass_dx + aa_left - win_margin
    win_z = z0b + glass_dz + aa_bottom - win_margin
    cut(s, rr(win_x, win_z, aa_w + 2 * win_margin, aa_h + 2 * win_margin, 1.0, -1, front_t + 0.5))

    for v in (usb_uart_v, usb_usb_v):
        zc, yc = z0b + v, front_t + usb_depth
        cut(s, box(W - wall - 1, yc - 2.2, zc - 5.0, W + 1, yc + 2.2, zc + 5.0))
        cut(s, box(W - (wall - 0.9), yc - 3.8, zc - 6.5, W + 1, yc + 3.8, zc + 6.5))

    rx, ry = x0b + reset_u, front_t + reset_depth
    cut(s, cyl((rx, ry, H - wall - 1), (rx, ry, H + 1), 1.1))
    cut(s, cone((rx, ry, H - 0.8), 1.1, (rx, ry, H + 0.01), 1.9))

    # vents: top (display exhaust), chin side walls
    x = 14.0
    while x <= W - 14:
        if abs(x - rx) > 4 and abs(x - W / 2) > 7:
            cut(s, box(x - 0.9, 15, H - wall - 1, x + 0.9, 25, H + 1))
        x += 4
    for z in range(8, 33, 4):
        cut(s, box(-1, 6, z - 0.9, wall + 1, 22, z + 0.9))
        cut(s, box(W - wall - 1, 6, z - 0.9, W + 1, 22, z + 0.9))

    # cover tab slits
    for w, ps in tabs.items():
        for p in ps:
            tl = tab_len_R if w == "R" else tab_len
            cut(s, wbox(w, p, -tab_w / 2 - tab_slit, -tab_w / 2, D - tl, D + 1, -wall - 1, 1))
            cut(s, wbox(w, p, tab_w / 2, tab_w / 2 + tab_slit, D - tl, D + 1, -wall - 1, 1))

    # cable pass-through in the partition
    cut(s, box(wall - 0.1, y_cover_in - 10, z_part0 - 0.1, wall + 10, y_cover_in + 1, z_part1 + 0.1))
    return s

# =============================================================================
#  BACK COVER
# =============================================================================
def hinge_block(xc):
    b = box(xc - hb_t / 2, y_brk_out - 0.01, z_h - hb_hz, xc + hb_t / 2, y_ax + barrel_r, z_h + hb_hz)
    cut(b, cyl((xc - hb_t, y_ax, z_h), (xc + hb_t, y_ax, z_h), (axle_d + 0.3) / 2))
    sw = axle_d - 0.5
    cut(b, box(xc - hb_t, y_ax, z_h - sw / 2, xc + hb_t, y_ax + barrel_r + 1, z_h + sw / 2))
    # lead-in chamfers at the slot mouth
    ye = y_ax + barrel_r + 0.01
    for d in (1, -1):
        cut(b, tri_prism(0, xc - hb_t, xc + hb_t,
                         [(ye, z_h + d * sw / 2), (ye - 1.3, z_h + d * sw / 2), (ye, z_h + d * (sw / 2 + 0.9))]))
    return b

def under_bracket(x0, x1, z0, z1):
    return x1 > W / 2 - bracket_half_w - 1 and x0 < W / 2 + bracket_half_w + 1 and z1 > brk_z0 - 1 and z0 < brk_z1 + 1

def build_cover():
    c0 = wall + cov_clr
    c = rr(c0, c0, W - 2 * c0, H - 2 * c0, corner_r - wall - cov_clr, y_cover_in, y_cover_out)
    # vents (skipped where the stand bracket covers the cover)
    x = W / 2 - 44
    while x <= W / 2 + 44 + 0.01:
        if not under_bracket(x - 0.9, x + 0.9, z_part1 + 3, z_part1 + 17):
            cut(c, box(x - 0.9, y_cover_in - 1, z_part1 + 3, x + 0.9, y_cover_out + 1, z_part1 + 17))
        x += 4
    xs = [12 + 4 * i for i in range(int((W / 2 - 24 - 12) // 4) + 1)]
    xs += [W / 2 + 24 + 4 * i for i in range(int((W - 12 - (W / 2 + 24)) // 4) + 1)]
    for x in xs:
        if not under_bracket(x - 0.9, x + 0.9, 8, 34):
            cut(c, box(x - 0.9, y_cover_in - 1, 8, x + 0.9, y_cover_out + 1, 34))
    # bracket screw clearance holes
    for (bx, bz) in brk_screws:
        cut(c, cyl((bx, y_cover_in - 1, bz), (bx, y_cover_out + 1, bz), cover_screw_clear / 2))
    # display support posts: run through the cover (fills any vent slot under them)
    y_end = front_t + glass_to_standoff_end + support_gap
    for u in (hole_inset, pcb_w - hole_inset):
        for v in (hole_inset, pcb_h - hole_inset):
            px, pz = x0b + u, z0b + v
            union(c, cyl((px, y_cover_out, pz), (px, y_end, pz), support_d / 2))
            union(c, cyl((px, y_end + 0.01, pz), (px, y_end - support_pin_l, pz), support_pin_d / 2))
    return c

def build_bracket():
    b = rr(W / 2 - bracket_half_w, brk_z0, 2 * bracket_half_w, brk_z1 - brk_z0, 4.0, y_cover_out, y_brk_out)
    for sgn in (-1, 1):
        union(b, hinge_block(W / 2 + sgn * (barrel_len / 2 + 0.4 + hb_t / 2)))
    for sgn in (-1, 1):
        xr = W / 2 + sgn * rail_off
        r = box(xr - rail_w / 2, y_brk_out - 0.01, min(_nz) - 4, xr + rail_w / 2, y_peg, max(_nz) + 4)
        for z in _nz:
            cut(r, cyl((xr - rail_w, y_peg, z), (xr + rail_w, y_peg, z), peg_d / 2 + 0.2))
        union(b, r)
    # screw bosses on the outside + pilot holes (screws come from inside the case)
    for (bx, bz) in brk_screws:
        union(b, cyl((bx, y_brk_out - 0.01, bz), (bx, y_brk_out + brk_boss_h, bz), brk_boss_d / 2))
        cut(b, cyl((bx, y_cover_out - 0.01, bz), (bx, y_brk_out + brk_boss_h - 0.6, bz), brk_pilot / 2))
    return b

# =============================================================================
#  KICKSTAND (local frames, hinge/pivot axis = X through the origin)
# =============================================================================
def build_leg():
    l = cyl((-barrel_len / 2, 0, 0), (barrel_len / 2, 0, 0), barrel_r)
    for sgn in (-1, 1):
        union(l, cyl((sgn * (barrel_len / 2 - 0.5), 0, 0), (sgn * (barrel_len / 2 + axle_len), 0, 0), axle_d / 2))
    union(l, box(-leg_w / 2, barrel_r - leg_t, -leg_L, leg_w / 2, barrel_r, 0))
    union(l, box(-leg_w / 2, barrel_r - leg_t - 2, -leg_L, leg_w / 2, barrel_r, -leg_L + 6))
    for x0 in (brace_w / 2 + lug_gap, -(brace_w / 2 + lug_gap + lug_t)):
        union(l, box(x0, -lug_o - 2.5, -leg_b - 3.5, x0 + lug_t, barrel_r - leg_t + 0.01, -leg_b + 3.5))
    cut(l, cyl((-leg_w / 2 - 1, -lug_o, -leg_b), (leg_w / 2 + 1, -lug_o, -leg_b), (pin_d + 0.35) / 2))
    return l

def build_brace():
    a = brace_arm
    b = box(brace_w / 2 - a, -a / 2, -brace_c, brace_w / 2, a / 2, 0)
    union(b, box(-brace_w / 2, -a / 2, -brace_c, -brace_w / 2 + a, a / 2, 0))
    for sgn in (-1, 1):
        union(b, cyl((sgn * (brace_w / 2 - 0.5), 0, 0), (sgn * (brace_w / 2 + lug_gap + lug_t + 0.6), 0, 0), pin_d / 2))
    hl = rail_off + rail_w / 2 + 1.5
    union(b, cyl((-hl, 0.5, -brace_c), (hl, 0.5, -brace_c), peg_d / 2))
    return b

def place(body, angle_deg, x, y, z):
    m = adsk.core.Matrix3D.create()
    m.setToRotation(math.radians(angle_deg), V(1, 0, 0), adsk.core.Point3D.create(0, 0, 0))
    m.translation = V(cm(x), cm(y), cm(z))
    T.transform(body, m)
    return body

# =============================================================================
#  Fusion plumbing
# =============================================================================
def add_component(root, name, body, colour=None):
    occ = root.occurrences.addNewComponent(adsk.core.Matrix3D.create())
    comp = occ.component
    comp.name = name
    bf = comp.features.baseFeatures.add()
    bf.startEdit()
    b = comp.bRepBodies.add(body, bf)
    bf.finishEdit()
    try:
        comp.bRepBodies.item(0).name = name
    except Exception:
        pass
    return occ

def import_retainer(app, root, path):
    im = app.importManager
    opts = im.createSTEPImportOptions(path)
    tmp = root.occurrences.addNewComponent(adsk.core.Matrix3D.create())
    im.importToTarget(opts, tmp.component)
    bodies = []
    for b in tmp.component.bRepBodies:
        bodies.append(T.copy(b))
    for occ in tmp.component.allOccurrences:
        for b in occ.bRepBodies:            # proxies: geometry in assembly context
            bodies.append(T.copy(b))
    tmp.deleteMe()
    # retainer frame -> case: x = xr + sx, y = 3 - zr, z = yr + sz
    m = adsk.core.Matrix3D.create()
    m.setWithCoordinateSystem(P(sx, 3, sz), V(1, 0, 0), V(0, 0, 1), V(0, -1, 0))
    for b in bodies:
        T.transform(b, m)
    return bodies

def run(context):
    global T
    ui = None
    try:
        app = adsk.core.Application.get()
        ui = app.userInterface
        T = adsk.fusion.TemporaryBRepManager.get()

        ret_path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "SEN6x_Example_Retainer.STEP")
        if not os.path.exists(ret_path):
            dlg = ui.createFileDialog()
            dlg.title = "Select SEN6x_Example_Retainer.STEP"
            dlg.filter = "STEP files (*.step;*.stp;*.STEP;*.STP)"
            if dlg.showOpen() != adsk.core.DialogResults.DialogOK:
                return
            ret_path = dlg.filename

        doc = app.documents.add(adsk.core.DocumentTypes.FusionDesignDocumentType)
        design = adsk.fusion.Design.cast(app.activeProduct)
        design.designType = adsk.fusion.DesignTypes.ParametricDesignType
        design.fusionUnitsManager.distanceDisplayUnits = adsk.fusion.DistanceUnits.MillimeterDistanceUnits
        root = design.rootComponent

        ret = import_retainer(app, root, ret_path)
        if not ret:
            ui.messageBox("No solid found in the retainer STEP file.")
            return

        add_component(root, "Front shell", build_front(ret))
        add_component(root, "Back cover", build_cover())
        add_component(root, "Stand bracket", build_bracket())
        by, bz = legB(show_angle)
        ny, nz = y_peg, notchZ(show_angle)
        th = math.degrees(math.atan2(ny - by, -(nz - bz)))
        add_component(root, "Leg", place(build_leg(), show_angle, W / 2, y_ax, z_h))
        add_component(root, "Brace", place(build_brace(), th, W / 2, by, bz))

        app.activeViewport.fit()
        lines = ["Enclosure built: %.1f x %.1f x %.1f mm (W x H x D)" % (W, H, D), "",
                 "Stand positions (brace notch, lowest first):"]
        for a in notch_angles:
            lines.append("  leg %d deg -> screen leans back %.0f deg" % (a, tilt(a)))
        lines += ["", "Export each body: right-click it > Save As Mesh (STL, mm)."]
        ui.messageBox("\n".join(lines))
    except Exception:
        if ui:
            ui.messageBox("Failed:\n{}".format(traceback.format_exc()))
