"""由重开实体核对表冠、压片和闭盖干涉。"""

from itertools import combinations, pairwise

from review_revision import Part, V, block, gap, hit, section, shifted
from center_fit import shaft

TOL = 1e-5
PRESS = 0.25
PRESS_PARTS = ("Crown", "CrownShaft", "SwitchFollower")
# 推件在转子的方孔中导向，可以轴向滑动，按名义装配随转子转动。
ROTATING = ("Crown", "CrownShaft", "EncoderRotor", "SwitchFollower")
# 装配模型中的一体搭接、扣合与导线端部插入。保留旧值并逐对核对。
MATES = {
    frozenset(("Frame", n)) for n in ("LugShortL", "LugShortR", "LugLongL", "LugLongR")
} | {
    frozenset(pair) for pair in (
        ("Motor", "MotorWire0"), ("Motor", "MotorWire1"), ("BarShort", "ReleaseShort"),
        ("BarLong", "ReleaseLong"), ("BandTailShort", "Buckle"), ("BandTailShort", "BuckleTongue"),
        ("Buckle", "BuckleTongue"), ("BatHeader", "BatPlug"), ("BatPlug", "Lead0"), ("BatPlug", "Lead2"),
    )
}


def collisions(pairs):
    found = {}
    for a, s, b, t in pairs:
        volume = hit(s, t)
        if volume > TOL:
            found[f"{a}/{b}"] = round(volume, 7)
    return found


def axial_sections(shape):
    """还原 X 向等截面零件的各段，同时核对还原实体。"""
    stations = sorted({round(v.Point.x, 8) for v in shape.Vertexes})
    sections = []
    for x0, x1 in pairwise(stations):
        x = (x0 + x1) / 2
        plane = Part.Face(Part.makePolygon([
            V(x, y, z) for y, z in [(-8, -4), (8, -4), (8, 18), (-8, 18), (-8, -4)]
        ]))
        middle = shape.common(plane)
        for face in middle.Faces:
            sections.append((face.translated(V(x0 - x, 0, 0)), x1 - x0))
    rebuilt = Part.makeCompound([f.extrude(V(length, 0, 0)) for f, length in sections])
    assert abs(rebuilt.Volume - shape.Volume) < TOL and abs(hit(rebuilt, shape) - shape.Volume) < TOL
    return sections


def verify_closed(before, shapes):
    pairs, mates = [], {}
    for a, b in combinations(shapes, 2):
        s, t = shapes[a], shapes[b]
        if frozenset((a, b)) in MATES:
            actual = hit(s, t)
            assert abs(actual - hit(before[a], before[b])) < TOL, (a, b, actual)
            mates[f"{a}/{b}"] = round(actual, 7)
        else:
            pairs.append((a, s, b, t))
    closed = collisions(pairs)
    assert not closed, closed
    return {
        "closed_pairs": len(pairs),
        "closed_collisions_mm3": closed,
        "unchanged_mating_overlaps_mm3": mates,
    }


def verify_press(shapes):

    press_gaps = {}
    for a in PRESS_PARTS:
        sweep = Part.makeCompound([
            face.translated(V(-PRESS, 0, 0)).extrude(V(length + PRESS, 0, 0))
            for face, length in axial_sections(shapes[a])
        ])
        # 各拉伸段可相互重叠，统一成单个扫掠体，避免重复计体积。
        sweep = sweep.Solids[0].multiFuse(sweep.Solids[1:]) if len(sweep.Solids) > 1 else sweep.Solids[0]
        overlaps = collisions((a, sweep, b, t) for b, t in shapes.items() if b not in PRESS_PARTS)
        assert not overlaps, overlaps
        end = shapes[a].translated(V(-PRESS, 0, 0))
        press_gaps[a] = {b: round(gap(end, shapes[b]), 5)
                         for b in ("Frame", "GuideSleeve", "EncoderBody", "EncoderRotor")}

    return {
        "press_travel_mm": PRESS,
        "press_sweep_collisions_mm3": {},
        "press_end_clearance_mm": press_gaps,
    }


def verify_rotation(shapes, z, travel=0):
    rotation = {}
    for a in ROTATING:
        for i, (face, length) in enumerate(axial_sections(shapes[a])):
            # 含方榫的段按真实角点半径扩成整圆，其余段按外圆取界。
            x = face.BoundBox.XMin
            radii = [math_radius(v.Point, z) for v in face.Vertexes]
            radii.extend(e.Curve.Radius for e in face.Edges if hasattr(e.Curve, "Radius"))
            start = x - travel if a in PRESS_PARTS else x
            depth = x + length - start
            envelope = shaft(start, depth, max(radii), z=z)
            inner = gap(face, Part.Vertex(V(x, 0, z)))
            if inner > TOL:
                envelope = envelope.cut(shaft(start, depth, inner, z=z))
            contacts = [(b, t) for b, t in shapes.items() if b not in ROTATING]
            overlaps = collisions((a, envelope, b, t) for b, t in contacts)
            assert not overlaps, (a, i, overlaps)
            for b in ("Frame", "GuideSleeve", "EncoderBody"):
                distance = round(gap(envelope, shapes[b]), 5)
                rotation[f"{a}/{b}"] = min(distance, rotation.get(f"{a}/{b}", distance))

    return rotation


def verify_contacts(before, shapes, *, engagement_start=15.92):
    support_pairs = (
        ("CrownShaft", "SwitchFollower"),
        ("EncoderBody", "Daughter"),
        ("Daughter", "Retainer"),
        ("Retainer", "RetainerScrews"),
        ("CrownBridge", "Frame"),
        ("GuideSleeve", "Frame"),
    )
    contacts = {f"{a}/{b}": round(gap(shapes[a], shapes[b]), 6) for a, b in support_pairs}
    assert all(v < TOL for v in contacts.values()), contacts
    bearing = {}
    for a, b in support_pairs[:4]:
        area = hit(shapes[a].translated(V(-0.001, 0, 0)), shapes[b]) / 0.001
        assert area > 0.01, (a, b, area)
        bearing[f"{a}/{b}"] = round(area, 5)
    screw_engagement = []
    for screw in shapes["RetainerScrews"].Solids:
        b = screw.BoundBox
        y = (b.YMin + b.YMax) / 2
        z_screw = (b.ZMin + b.ZMax) / 2
        if b.XMin < 15.6:  # 沉头单独建模，无螺纹。
            continue
        # 在螺杆长度上检验固定中框仍有连续包围的承力环。
        length = b.XMax - engagement_start
        ring = shaft(engagement_start, length, 0.53, y, z_screw).cut(
            shaft(engagement_start, length, 0.43, y, z_screw)
        )
        base = hit(ring, before["Frame"])
        actual = hit(ring, shapes["Frame"])
        assert base > 0 and actual >= base - TOL, (y, base, actual)
        screw_engagement.append(round(actual / ring.Volume, 5))
    assert len(screw_engagement) == 2, screw_engagement

    return {
        "load_path_contacts_mm": contacts,
        "axial_bearing_area_mm2": bearing,
        "screw_support_ring_fraction": screw_engagement,
    }


def verify_removal(before, shapes, crown_parts):
    # 用原拆板方向贯穿扫过装配与中框。
    board = shapes["Board"]
    b = board.BoundBox
    board_sweep = section(board, (b.ZMin + b.ZMax) / 2).translated(
        V(0, 0, b.ZLength / 2)).extrude(V(0, 0, -(16 + b.ZLength)))
    removal = [("Board", board_sweep, n, shapes[n]) for n in crown_parts]
    for i in range(4):
        name = f"CrownLeaf{i}"
        b = shapes[name].BoundBox
        envelope = block(b.XMin, b.YMin, b.ZMin - 16, b.XLength, b.YLength, b.ZLength + 16)
        removal.extend((name, envelope, n, shapes[n]) for n in crown_parts)
    blocked = collisions(removal)
    assert not blocked, blocked
    assert hit(board_sweep, shapes["Frame"]) <= hit(board_sweep, before["Frame"]) + TOL
    return {
        "board_and_leaves_removal_mm": 16,
        "board_and_leaves_removal_collisions_mm3": blocked,
    }


def seat_ligament(stock, z):
    # 检验沉孔周围的最小连续环宽。
    root = shaft(20.54, 0.01, 1.55, z=z)
    good, bad = 0.0, 8.0
    for _ in range(12):
        width = (good + bad) / 2
        ring = shaft(20.54, 0.01, 1.55 + width, z=z).cut(root)
        if abs(hit(stock, ring) - ring.Volume) < 1e-7:
            good = width
        else:
            bad = width
    return round(good, 3)


def verify_crown(before, shapes, old_z, lift, moved):
    closed = verify_closed(before, shapes)
    faulty = collisions((a, shapes[a], "Frame", before["Frame"]) for a in moved)
    assert faulty, "沿用旧中框时应检出碰撞"
    faulty_holes = collisions([
        ("EncoderPins", shapes["EncoderPins"], "Daughter", before["Daughter"])
    ])
    assert faulty_holes, "沿用旧定位孔时应检出碰撞"
    press = verify_press(shapes)
    rotation = verify_rotation(shapes, old_z + lift)
    contacts = verify_contacts(before, shapes)

    old_frame, frame = before["Frame"], shapes["Frame"]
    changed = block(16.45, -3.28, 0, 4.10, 6.56, 15.505)
    added, removed = frame.cut(old_frame), old_frame.cut(frame)
    assert added.cut(changed).Volume < TOL and removed.cut(changed).Volume < TOL
    # 排除 FreeCAD 视图网格离散误差，直接读 BRep 的实体边界。
    old_bounds, bounds = old_frame.optimalBoundingBox(False), frame.optimalBoundingBox(False)
    for ax in "XYZ":
        for side in ("Min", "Max"):
            datum = ax + side
            assert abs(getattr(old_bounds, datum) - getattr(bounds, datum)) < TOL, (datum, old_bounds, bounds)
    old_hole = shaft(20.54, 0.01, 1.55, z=old_z)
    new_hole = shifted(old_hole, lift)
    closed_old_only = old_hole.cut(new_hole)
    assert abs(hit(frame, closed_old_only) - closed_old_only.Volume) < TOL
    assert hit(frame, new_hole) < TOL
    removal = verify_removal(before, shapes, (*moved, "Daughter", "Retainer", "RetainerScrews", "CrownBridge"))
    wall = [seat_ligament(stock, z) for stock, z in ((old_frame, old_z), (frame, old_z + lift))]
    assert wall[1] >= wall[0] > 0, wall
    backstop = shaft(19.75, 0.74, 1.48, z=old_z + lift).cut(shaft(19.75, 0.74, 1.18, z=old_z + lift))
    assert abs(hit(backstop, frame) - backstop.Volume) < TOL

    return {
        **closed,
        **press,
        "full_revolution_clearance_mm": rotation,
        **contacts,
        "guide_mouth_continuous_radial_ligament_before_after_mm": wall,
        "guide_bore_support_axial_mm": 0.74,
        **removal,
        "frame_refill_mm3": round(added.Volume, 5),
        "frame_recut_mm3": round(removed.Volume, 5),
        "old_only_outer_mouth_refill_mm3": round(closed_old_only.Volume, 6),
        "negative_old_frame_mm3": faulty,
        "negative_old_peg_holes_mm3": faulty_holes,
    }


def math_radius(point, z):
    return ((point.z - z) ** 2 + point.y ** 2) ** 0.5


def compare(shapes):
    cap = shapes["Crown"].BoundBox
    axis = (cap.ZMax + cap.ZMin) / 2
    body = shapes["Frame"].optimalBoundingBox(False).ZMax - shapes["Back"].optimalBoundingBox(False).ZMin
    return {
        "axis_z_mm": round(axis, 5),
        "axis_offset_from_midline_mm": round(axis - body / 2, 5),
        "crown_z_span_mm": [round(cap.ZMin, 5), round(cap.ZMax, 5)],
        "encoder_to_bridge_mm": round(gap(shapes["EncoderBody"], shapes["CrownBridge"]), 5),
        "encoder_to_board_mm": round(gap(shapes["EncoderBody"], shapes["Board"]), 5),
        "cap_to_screen_mm": round(gap(shapes["Crown"], shapes["Screen"]), 5),
        "cap_to_sleeve_pressed_mm": round(gap(
            shapes["Crown"].translated(V(-PRESS, 0, 0)), shapes["GuideSleeve"]
        ), 5),
    }
