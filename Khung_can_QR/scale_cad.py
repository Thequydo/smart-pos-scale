"""Parametric CAD in mm. Run: python scale_cad.py. No external dependencies."""
from collections import Counter, defaultdict
from itertools import product
from pathlib import Path
from math import hypot, isclose
import struct

# Outer dimensions of the new printed enclosure and design clearances.
BOX_X, BOX_Y, BOX_Z = 200, 120, 75
WALL, LID_T, LID_LOCATOR_H, LID_CLEARANCE = 4, 3, 4, 0.5
FRONT_RECESS = 35  # front edge retreats this far from bottom to top
POST_OPENING_X, POST_OPENING_Y = 48, 36
REAR_CABLE_X, REAR_CABLE_Z = 22, 64
PLATFORM_X, PLATFORM_Y = 170, 100
PLATFORM_BOTTOM, PLATFORM_RIM, RIM_WALL = 4, 2, 2
METAL_TOP_X, METAL_TOP_Y, METAL_TOP_T = 160, 90, 4
METAL_BASE_T = 5
METAL_BASE_X, METAL_BASE_Y = 174, 94
PLATFORM_LID_GAP = 4
LCD_CENTER = (60, 40)  # x across the shell, z above the table
QR_CENTER = (144, 40)
QR_VIEW_X, QR_VIEW_Y = 30, 30  # provisional for the 1.54-inch TFT
ENCODER_CENTER = (177, 38)
ENCODER_PILOT = 7.2  # M7 shaft hole (7 mm + 0.2 mm print clearance) for KY-040
ESP_TRAY = (68, 35, 3)
HX_TRAY = (52, 31, 3)
BATTERY_HOLDER_TRAY = (82, 32, 3)
CHARGER_TRAY = (44, 26, 3)
LOADCELL_TEMPLATE = (48, 28, 3)

# Blank when unknown. Values are rectangular windows (x, y, width, height).
LCD_VIEW_X, LCD_VIEW_Y = 65.5, 17
LCD_PITCH_X, LCD_PITCH_Y = 75, 31
LCD_VIEW_OFFSET_X, LCD_VIEW_OFFSET_Y = 0, 0
ESP_PILOTS, HX_PILOTS, LOADCELL_PILOTS = (), (), ()
# Coordinates relative to the TFT window center, measured along the face.
QR_PILOTS = ()
# Rear openings (center_x, bottom_z, width, height): Type-C port & power switch.
REAR_POWER_OPENINGS = ((140, 16, 11, 5), (162, 22, 13, 8))

ROOT = Path(__file__).resolve().parent


def box(x, y, z, w, d, h):
    return (x, y, z, x + w, y + d, z + h)


def panel(size, pilots=(), windows=()):
    w, d, h = size
    cuts = [box(x, y, -1, dx, dy, h + 2) for x, y, dx, dy in windows]
    cuts += [box(x - p / 2, y - p / 2, -1, p, p, h + 2) for x, y, p in pilots]
    return [box(0, 0, 0, w, d, h)], cuts


def electronics_tray(size, pilots):
    w, d, h = size
    # Strap slots flank the board. The tray must be raised to thread straps.
    slots = [(x, y, 4, 2.6) for x in (w * .25, w * .75 - 4) for y in (1.5, d - 4.1)]
    return panel(size, pilots, slots)


def parts():
    w, d = BOX_X, BOX_Y
    h = BOX_Z - LID_T
    p, q = PLATFORM_X, PLATFORM_Y
    assert METAL_BASE_X < w - 2 * WALL and METAL_BASE_Y < d - 2 * WALL
    assert METAL_TOP_X <= p and METAL_TOP_Y <= q
    rear_x = (w - REAR_CABLE_X) / 2
    lid_depth = d - FRONT_RECESS
    post_y = d / 2 - FRONT_RECESS
    face_scale = h / hypot(h, FRONT_RECESS)

    def front_window(x, z, width, height):
        z_height = height * face_scale
        return box(x - width / 2, -1, z - z_height / 2, width, WALL + 2, z_height)

    lx, lz = LCD_CENTER
    qx, qz = QR_CENTER
    ex, ez = ENCODER_CENTER
    front_cuts = [
        front_window(lx + LCD_VIEW_OFFSET_X, lz + LCD_VIEW_OFFSET_Y * face_scale,
                     LCD_VIEW_X, LCD_VIEW_Y),
        front_window(qx, qz, QR_VIEW_X, QR_VIEW_Y),
        front_window(ex, ez, ENCODER_PILOT, ENCODER_PILOT),
    ]
    front_cuts += [
        front_window(lx + dx, lz + dz * face_scale, 2, 2)
        for dx in (-LCD_PITCH_X / 2, LCD_PITCH_X / 2)
        for dz in (-LCD_PITCH_Y / 2, LCD_PITCH_Y / 2)
    ]
    front_cuts += [front_window(qx + x, qz + z * face_scale, pilot, pilot)
                   for x, z, pilot in QR_PILOTS]
    locator_x = WALL + LID_CLEARANCE
    locator_y = 12
    locator_w = 4
    return {
        'Base_Frame': ([box(0, 0, 0, w, d, h)], [
            box(WALL, WALL, -1, w - 2 * WALL, d - 2 * WALL, h + 2),
            box(rear_x, d - WALL - 1, REAR_CABLE_Z, REAR_CABLE_X, WALL + 2, h),
        ] + front_cuts + [
            box(x - width / 2, d - WALL - 1, z, width, WALL + 2, height)
            for x, z, width, height in REAR_POWER_OPENINGS
        ]),
        'Lid': ([box(0, 0, 0, w, lid_depth, LID_T)] + [
            box(x, locator_y, LID_T, locator_w, lid_depth - 2 * locator_y, LID_LOCATOR_H)
            for x in (locator_x, w - locator_x - locator_w)
        ], [
            box((w - POST_OPENING_X) / 2, lid_depth - post_y - POST_OPENING_Y / 2, -1,
                POST_OPENING_X, POST_OPENING_Y, LID_T + 2),
            box(rear_x, -1, -1, REAR_CABLE_X, WALL + 4, LID_T + 2),
        ]),
        'Weighing_Platform': ([box(0, 0, 0, p, q, PLATFORM_BOTTOM + PLATFORM_RIM)], [
            box(RIM_WALL, RIM_WALL, PLATFORM_BOTTOM,
                p - 2 * RIM_WALL, q - 2 * RIM_WALL, PLATFORM_RIM + 1),
        ]),
        'Loadcell_Mount_Template': panel(LOADCELL_TEMPLATE, LOADCELL_PILOTS),
        'ESP32_Mount': electronics_tray(ESP_TRAY, ESP_PILOTS),
        'HX711_Mount': electronics_tray(HX_TRAY, HX_PILOTS),
        'Battery_Holder_Tray': electronics_tray(BATTERY_HOLDER_TRAY, ()),
        'Charger_Tray': electronics_tray(CHARGER_TRAY, ()),
    }


# Boundary meshing for axis-aligned solids. Shared grid lines prevent T-junctions.
FACES = (
    ((-1, 0, 0), [(0, 0, 0), (0, 0, 1), (0, 1, 1), (0, 1, 0)]),
    ((1, 0, 0), [(1, 0, 0), (1, 1, 0), (1, 1, 1), (1, 0, 1)]),
    ((0, -1, 0), [(0, 0, 0), (1, 0, 0), (1, 0, 1), (0, 0, 1)]),
    ((0, 1, 0), [(0, 1, 0), (0, 1, 1), (1, 1, 1), (1, 1, 0)]),
    ((0, 0, -1), [(0, 0, 0), (0, 1, 0), (1, 1, 0), (1, 0, 0)]),
    ((0, 0, 1), [(0, 0, 1), (1, 0, 1), (1, 1, 1), (0, 1, 1)]),
)


def contains(bounds, point):
    return all(bounds[i] < point[i] < bounds[i + 3] for i in range(3))


def mesh(additions, cuts, shell=False):
    axes = [sorted({round(b[i], 6) for b in additions + cuts for i in (a, a + 3)})
            for a in range(3)]
    filled = set()
    for cell in product(*(range(len(axis) - 1) for axis in axes)):
        mid = [(axis[i] + axis[i + 1]) / 2 for axis, i in zip(axes, cell)]
        if any(contains(b, mid) for b in additions) and not any(contains(b, mid) for b in cuts):
            filled.add(cell)
    result = []
    volume = 0
    for i, j, k in sorted(filled):
        cell_volume = (axes[0][i+1]-axes[0][i]) * (axes[1][j+1]-axes[1][j]) * (axes[2][k+1]-axes[2][k])
        if shell:
            z_mid = (axes[2][k] + axes[2][k+1]) / 2
            cell_volume *= 1 - FRONT_RECESS * z_mid / ((BOX_Z - LID_T) * BOX_Y)
        volume += cell_volume
        for normal, corners in FACES:
            nx, ny, nz = normal
            if (i + nx, j + ny, k + nz) in filled:
                continue
            a, b, c, d = [(axes[0][i+u], axes[1][j+v], axes[2][k+w]) for u, v, w in corners]
            if shell:
                a, b, c, d = map(shell_point, (a, b, c, d))
                u = [b[i] - a[i] for i in range(3)]
                v = [c[i] - a[i] for i in range(3)]
                normal = tuple(u[(i+1)%3]*v[(i+2)%3]-u[(i+2)%3]*v[(i+1)%3] for i in range(3))
                length = hypot(*normal)
                normal = tuple(n / length for n in normal)
            result.extend(((normal, a, b, c), (normal, a, c, d)))
    return result, volume


def verify(triangles, volume):
    directed = Counter()
    neighbors = defaultdict(set)
    mesh_volume = 0
    for _, a, b, c in triangles:
        for u, v in ((a, b), (b, c), (c, a)):
            directed[u, v] += 1
            neighbors[u].add(v)
        mesh_volume += sum(a[i] * (b[(i+1)%3] * c[(i+2)%3] -
                                  b[(i+2)%3] * c[(i+1)%3]) for i in range(3)) / 6
    assert directed and all(n == directed[v, u] == 1 for (u, v), n in directed.items())
    assert volume > 0 and isclose(mesh_volume, volume)
    pending = [next(iter(neighbors))]
    visited = set(pending)
    while pending:
        for vertex in neighbors[pending.pop()] - visited:
            visited.add(vertex)
            pending.append(vertex)
    assert len(visited) == len(neighbors), 'Mesh has disconnected components'
    return tuple(round(max(v[i] for v in visited) - min(v[i] for v in visited), 2) for i in range(3))


def scad_box(bounds):
    pos = bounds[:3]
    size = [round(bounds[i + 3] - bounds[i], 6) for i in range(3)]
    return f'translate({list(pos)}) cube({size});'


def shell_point(point):
    x, y, z = point
    rise = z / (BOX_Z - LID_T)
    return x, y + FRONT_RECESS * rise * (1 - y / BOX_Y), z


def shell_polyhedron(triangles):
    indices = {}
    faces = []
    for _, a, b, c in triangles:
        face = [indices.setdefault(v, len(indices)) for v in (c, b, a)]
        faces.append(face)
    return f'polyhedron(points={[list(v) for v in indices]}, faces={faces}, convexity=10);'


def write_stl(name, triangles, volume):
    dims = verify(triangles, volume)
    with (ROOT / 'STL' / f'{name}.stl').open('wb') as stream:
        stream.write(name.encode().ljust(80, b' '))
        stream.write(struct.pack('<I', len(triangles)))
        for normal, a, b, c in triangles:
            stream.write(struct.pack('<12fH', *normal, *a, *b, *c, 0))
    print(f'{name}: {dims} mm, {len(triangles)} triangles, {volume:.1f} mm3')


def export():
    (ROOT / 'STL').mkdir(exist_ok=True)
    modules = ['// Generated from scale_cad.py. Units: mm.',
               'part = "assembly"; // Select a module name below for individual export.']
    dispatch = []
    for name, (additions, cuts) in parts().items():
        shell = name == 'Base_Frame'
        triangles, volume = mesh(additions, cuts, shell=shell)
        write_stl(name, triangles, volume)
        if shell:
            modules.append(f'module {name}() {{ {shell_polyhedron(triangles)} }}')
        else:
            modules += [f'module {name}() {{', '  difference() {', '    union() {']
            modules += ['      ' + scad_box(b) for b in additions]
            modules += ['    }'] + ['    ' + scad_box(b) for b in cuts] + ['  }', '}']
        dispatch.append(f'if (part == "{name}") {name}();')
    modules += assembly_scad() + dispatch
    (ROOT / 'Assembly.scad').write_text('\n'.join(modules) + '\n', encoding='utf-8')


def assembly_scad():
    # Metal blocks and the bar are envelope references, not manufacturing drawings.
    lid = BOX_Z
    tray_z = lid + PLATFORM_LID_GAP + METAL_TOP_T
    return [
        '// Assembly preview. Gray: metal; red: load cell.',
        'if (part == "assembly") {',
        f'  color("gainsboro",0.65) translate([{-BOX_X/2}, {-BOX_Y/2}, 0]) Base_Frame();',
        f'  %translate([{-BOX_X/2}, {BOX_Y/2}, {lid}]) rotate([180,0,0]) Lid();',
        f'  color("silver") {scad_box(box(-METAL_BASE_X/2, -METAL_BASE_Y/2, 2, METAL_BASE_X, METAL_BASE_Y, METAL_BASE_T))}',
        '  color("silver") for (x=[-75,75], y=[-35,35]) translate([x-6,y-6,0]) cube([12,12,2]);',
        '  color("silver") translate([-66,-7,7]) cube([20,14,44]);',
        '  color("firebrick") translate([-66,-6,51]) cube([76,12,12]);',
        f'  color("silver") translate([-8,-6,63]) cube([16,12,{lid+PLATFORM_LID_GAP-63}]);',
        f'  color("silver") {scad_box(box(-METAL_TOP_X/2,-METAL_TOP_Y/2,tray_z-METAL_TOP_T,METAL_TOP_X,METAL_TOP_Y,METAL_TOP_T))}',
        f'  translate([{-PLATFORM_X/2},{-PLATFORM_Y/2},{tray_z}]) Weighing_Platform();',
        '  translate([-33,-34,13]) ESP32_Mount();',
        '  translate([25,10,13]) HX711_Mount();',
        '  translate([-83,17,13]) Battery_Holder_Tray();',
        '  translate([-83,-39,13]) Charger_Tray();',
        '}',
    ]


if __name__ == '__main__':
    export()
