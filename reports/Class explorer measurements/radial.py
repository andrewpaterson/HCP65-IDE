"""Prototype of the class explorer's ring layout (ClassExplorerPlan.txt step 3), from the repositories' folder (the
relations' -root):

    FONTCONFIG_FILE=<a fonts.conf adding HCP65IDE/HCP65IDE/Resources> \
        python3 radial.py <relations.txt> <centre> <out.svg> out|in

One side of the class: out, what it derives from, holds and uses; in, what derives from, holds and uses it.  Ring 0
in the middle, the same box on both sides: its fields not drawn as lines, the everyday classes listed small and a
count of the ring 1 classes not shown.  Ring 1 (rings.side: at most SIDE_BUDGET, and its everyday ancestors) on an
ellipse around it, each line labelled (headers.py): a field, the functions declaring or using it, or those overriding
its virtuals.  Ring 2 (importance's best HANDCHECK_BUDGET reached on that side, everyday classes left out) beside the
ring 1 class adding most to its importance.  A key to the lines under it, as the website draws it.  Text is measured
with cairo in Inter and JetBrains Mono; the SVG names the fonts, so render it with the same fonts.conf."""
import html
import math
import os
import re
import sys

import cairo

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import headers  # noqa: E402
import rings  # noqa: E402

FONT = 16.0          # px: the site's text
PAD_X = 10.0
BOX_H = 28.0
GAP = 14.0           # least space between two boxes on a ring
RING_GAP = 70.0      # between the rings
MARGIN = 20.0
SMALL = 12.0
HEAD = 13.0          # px: both heads' length and width, the filled arrow and the hollow triangle

MONO = 13.0          # px: fields and functions, in JetBrains Mono
LINE = SMALL * 1.35
MONO_LINE = MONO * 1.4
# The centre's plain fields shown, in their order; the rest are summed up in one line (the user, 2026-12-19: "The user
# can navigate to the source code if they want to see more").
FIELD_BUDGET = 8
LINE_CLEAR = 4.0     # least space between a ring 2 line and a box it passes
RING2_STEP = 12.0    # px a ring 2 box may move away from its ring 1 class at a time, RING2_STEPS times
RING2_STEPS = 50
RING2_TURN = 0.04    # radians it may turn at a time from facing away from the centre, up to RING2_MOST_TURN: ring 2
RING2_MOST_TURN = math.radians(100)      # stays on the outer side of its ring 1 class
RING2_TRIES = 8
LABEL_GAP = 8.0      # least space round a line's label
# Where a line's label may sit along it, from the centre's edge (0) to its box's (1): six tenths first, then nearer
# and further in turn (the user, 2026-12-19: kept close to its line, the drawing made bigger only if none is free).
SPOTS = [0.6] + [0.6 + sign * step / 20 for step in range(1, 7) for sign in (-1, 1)]

surface = cairo.ImageSurface(cairo.FORMAT_ARGB32, 10, 10)
measure = cairo.Context(surface)


def text_width(text, size=FONT, bold=False, font='Inter Variable'):
    measure.select_font_face(font, cairo.FONT_SLANT_NORMAL,
                             cairo.FONT_WEIGHT_BOLD if bold else cairo.FONT_WEIGHT_NORMAL)
    measure.set_font_size(size)
    return measure.text_extents(text).x_advance


class Box:
    def __init__(self, name, ring, kind='', outgoing=True, lines=None, members=None):
        self.name = name
        self.ring = ring
        self.kind = kind
        self.outgoing = outgoing
        self.lines = lines or []
        self.members = members or []
        self.label = []
        self.spot = 0.6
        self.head = 'a'           # a: an arrow; tri: a hollow triangle (a base, or an ancestor whose virtuals it
        #                           overrides)
        self.realises = False     # only overrides an ancestor's virtuals: drawn dashed
        self.type_w = max([text_width(kind + ' ', MONO, font='JetBrains Mono NL') for kind, _ in self.members] or [0])
        self.w = max([text_width(name, bold=ring == 0)] + [text_width(line, SMALL) for line in self.lines] +
                     [self.type_w + text_width(field, MONO, font='JetBrains Mono NL') for _, field in self.members]) + \
            2 * PAD_X
        self.members_h = len(self.members) * MONO_LINE + 8 if self.members else 0
        self.h = BOX_H + self.members_h + len(self.lines) * LINE + (6 if self.lines else 0)
        self.x = self.y = 0.0
        self.angle = 0.0
        self.via = None

    def overlaps(self, other, gap=GAP):
        return (abs(self.x - other.x) * 2 < self.w + other.w + 2 * gap and
                abs(self.y - other.y) * 2 < self.h + other.h + 2 * gap)

    def edge(self, tx, ty):
        """Where the line from the box's centre towards (tx, ty) leaves the box."""
        dx, dy = tx - self.x, ty - self.y
        if dx == 0 and dy == 0:
            return self.x, self.y
        scale = min((self.w / 2) / abs(dx) if dx else math.inf, (self.h / 2) / abs(dy) if dy else math.inf)
        return self.x + dx * scale, self.y + dy * scale


def crosses(x1, y1, x2, y2, box, margin=LINE_CLEAR):
    """Whether the line from (x1, y1) to (x2, y2) passes within margin of box (Liang-Barsky clipping)."""
    low, high = 0.0, 1.0
    dx, dy = x2 - x1, y2 - y1
    half_w, half_h = box.w / 2 + margin, box.h / 2 + margin
    for p, q in ((-dx, x1 - (box.x - half_w)), (dx, box.x + half_w - x1),
                 (-dy, y1 - (box.y - half_h)), (dy, box.y + half_h - y1)):
        if p == 0:
            if q < 0:
                return False
        else:
            r = q / p
            if p < 0:
                low = max(low, r)
            else:
                high = min(high, r)
            if low > high:
                return False
    return True


def lines_cross(a, b):
    """Whether two lines, (x1, y1, x2, y2) each, cross (touching at an end isn't crossing)."""
    def side(x1, y1, x2, y2, x, y):
        return (x2 - x1) * (y - y1) - (y2 - y1) * (x - x1)
    d1, d2 = side(*a, *b[:2]), side(*a, *b[2:])
    d3, d4 = side(*b, *a[:2]), side(*b, *a[2:])
    return d1 * d2 < 0 and d3 * d4 < 0


def more_fields(folded):
    """The line summing up the fields not shown: how many, and their commonest types (at most 3)."""
    counts = {}
    for kind, _ in folded:
        counts[kind] = counts.get(kind, 0) + 1
    kinds = sorted(counts, key=lambda kind: (-counts[kind], kind))
    text = ', '.join(f'{counts[kind]} {kind}' for kind in kinds[:3]) + (', ...' if len(kinds) > 3 else '')
    return f'+{len(folded)} more fields: {text}'


def holds_pointers(named):
    """Whether a field of this type points to what it names: a pointer, a Ptr, BaseLib's pointer collections
    (CArrayTemplatePtr<X>) or StandardLib's object collections, which hold Ptrs (CArray<X>, CSet<X>, CIndex<X>)."""
    return '*' in named or re.match(r'(Ptr|\w+Ptr|CArray|CSet|CIndex)<', named) is not None


def build(graph, centre, direction, root):
    """One side's boxes, before they are laid out: (middle, ring1, ring2, held_by_value).  root is the repositories'
    folder, the relations' -root, which the headers' paths are from."""
    globals_ = {'everyday': rings.everyday(graph)}
    groups = globals_['everyday']

    def side_of(way):
        """The side's ring 1: (shown, common, hidden).  An everyday class it derives from, or whose virtuals it
        overrides, gets its own box (and triangle) all the same, beyond the side's budget (the user, 2026-12-19)."""
        shown, common, hidden = rings.side(graph, centre, way, groups)
        links = graph.out.get(centre, {}) if way == 'out' else graph.into.get(centre, {})
        ancestors = {name for name in common if set(links[name]) & {'base', 'overrides'}}
        return list(shown) + sorted(ancestors), common - ancestors, hidden

    shown, common, hidden = side_of(direction)
    side_links = graph.out.get(centre, {}) if direction == 'out' else graph.into.get(centre, {})
    first = frozenset(shown) | common
    onward = graph.out if direction == 'out' else graph.into    # ring 2 follows the diagram's direction

    def paths_of(name):
        """importance's paths to name, only through ring 1 classes linking to it in the diagram's direction."""
        return {via: weight for via, weight in rings.importance_paths(graph, centre, first, name, globals_).items()
                if name in onward.get(via, {})}

    second = set()
    for name in first:
        second |= set(onward.get(name, {}))
    whole = graph.neighbours(centre)
    # Everyday classes (counting down to the centre) are left out of ring 2 (the user, 2026-12-19).
    second = {name for name in second - whole - {centre}
              if graph.files[name] != graph.files[centre] and not rings.counts_down(graph, centre, name, groups)}
    scores = {name: sum(paths_of(name).values()) * (rings.DOWN if rings.counts_down(graph, centre, name, groups) else 1)
              for name in second}
    picks = rings.pick(scores, rings.HANDCHECK_BUDGET)

    # The centre's box is the same in both diagrams: its fields not drawn as lines on the out side, then that side's
    # everyday classes and count (the user, 2026-12-19); the in side adds its own after.
    out_shown, out_common, out_hidden = side_of('out') if direction == 'in' else (shown, common, hidden)
    members = []
    labels = {}
    held_by_value = set()
    header = os.path.join(root, graph.files[centre])
    aliases = {}
    for name in [centre] + list(out_shown):        # typedefs from the centre's header and its ring 1's
        aliases.update(headers.typedefs(os.path.join(root, graph.files[name])))
    aliases.update(headers.typedefs(header))
    for kind, field in headers.fields(header, centre):
        named = aliases.get(kind, kind)      # through the header's typedefs (CArrayIndexSymbols)
        held = next((n for n in re.findall(r'[A-Za-z_]\w*', named) if n in out_shown), None)
        if not held:
            members.append((kind, field))     # in the box
        elif direction == 'out':
            # On the line to the box: drawn heavy when held by value.
            labels.setdefault(held, []).append(field)
            if not holds_pointers(named):
                held_by_value.add(held)

    def side_lines(way, common, hidden):
        lines = []
        if common:
            lines = ['also uses:' if way == 'out' else 'also used by:']
            row = ''
            for name in sorted(common):
                add = (', ' if row else '') + name
                if text_width(row + add, SMALL) > 260 and row:
                    lines.append(row + ',')
                    row = name
                else:
                    row += add
            lines.append(row)
        if hidden:
            counts = {level: sum(1 for name in hidden if rings.strength(graph, centre, name) == level)
                      for level in ('strong', 'uses', 'body')}
            lines.append(f'+{len(hidden)} more ' + ('used' if way == 'out' else 'users') +
                         f': {counts["strong"]} strong, {counts["uses"]} uses, {counts["body"]} body')
        return lines

    lines = []
    if len(members) > FIELD_BUDGET:
        lines.append(more_fields(members[FIELD_BUDGET:]))
        members = members[:FIELD_BUDGET]
    lines += side_lines('out', out_common, out_hidden)
    if direction == 'in':
        lines += side_lines('in', common, hidden)
    middle = Box(centre, 0, lines=lines, members=members)

    # Ring 1: round the whole ellipse from the top, by strength then name.
    order = {'strong': 0, 'uses': 1, 'body': 2}
    ring1 = [Box(name, 1, rings.strength(graph, centre, name), outgoing=(direction == 'out'))
             for name in sorted(shown, key=lambda n: (order[rings.strength(graph, centre, n)], n))]
    by_name = {box.name: box for box in ring1}
    def class_files(name):
        header = os.path.join(root, graph.files[name])
        return [os.path.splitext(header)[0] + '.cpp', header]

    def fields_naming(user, used):
        """user's own fields whose type names used, those holding it by value first: ([field], any by value)."""
        header = os.path.join(root, graph.files[user])
        aliases = headers.typedefs(os.path.join(root, graph.files[used]))
        aliases.update(headers.typedefs(header))
        found = []
        for kind, field in headers.fields(header, user):
            named = aliases.get(kind, kind)
            if used in re.findall(r'[A-Za-z_]\w*', named):
                pointer = holds_pointers(named)
                found.append((pointer, field))
        found.sort(key=lambda item: item[0])          # stable: by value first, then as declared
        return [field for _, field in found], any(not pointer for pointer, _ in found)

    for box in ring1:
        box.label = [', '.join(labels[box.name])] if box.name in labels else []
        kinds = set(side_links[box.name])
        derived, ancestor = (centre, box.name) if direction == 'out' else (box.name, centre)
        if 'base' in kinds:
            box.head = 'tri'
        elif 'overrides' in kinds and not kinds & {'value', 'pointer', 'contains'}:
            # Up to 3 of the functions overriding the ancestor's virtuals.
            box.head, box.realises = 'tri', True
            box.label = headers.overriders(class_files(derived)[1], derived, class_files(ancestor)[1], ancestor)
            continue
        if box.head == 'tri':
            continue
        if direction == 'in' and box.kind == 'strong':
            # Its top 3 fields holding the centre.
            names, by_value = fields_naming(box.name, centre)
            box.label = names[:3]
            if by_value:
                held_by_value.add(box.name)
        if box.kind == 'body':
            # Its top 3 callers: the member functions whose bodies name the other class most.
            user, used = (centre, box.name) if direction == 'out' else (box.name, centre)
            box.label = [function for function, _ in headers.callers(class_files(user), user, used)]
        elif box.kind == 'uses':
            # Its top 3 declarers: the member functions whose declarations name the other class most.
            user, used = (centre, box.name) if direction == 'out' else (box.name, centre)
            box.label = [function for function, _ in headers.declarers(class_files(user)[1], user, used)]

    # Ring 2: beside the ring 1 class adding the most to its importance (one shown).
    ring2 = []
    for name in picks:
        paths = paths_of(name)
        vias = sorted((v for v in paths if v in by_name),
                      key=lambda v: (-round(paths[v], 6), order[rings.strength(graph, v, name)], v))
        if not vias:
            continue
        box = Box(name, 2)
        box.via = by_name[vias[0]]
        ring2.append(box)
    return middle, ring1, ring2, held_by_value


def main():
    if len(sys.argv) != 5 or sys.argv[4] not in ('out', 'in'):
        print(__doc__)
        return
    relations, centre, target, direction = sys.argv[1:5]
    with open(relations, encoding='utf-8') as file:
        graph = rings.read_relations(file)
    middle, ring1, ring2, held_by_value = build(graph, centre, direction, os.getcwd())
    ratio = 0.6

    def at(box, angle, radius):
        box.angle = angle
        box.x = math.cos(angle) * radius
        box.y = math.sin(angle) * radius * ratio

    def ring_one(radius):
        start, end = -math.pi / 2, 1.5 * math.pi
        if ring1:
            # Find the least step that packs the ring, then spread it evenly round it.
            angles = []
            angle = start
            prev = None
            for box in ring1:
                while True:
                    at(box, angle, radius)
                    if prev is None or not box.overlaps(prev):
                        break
                    angle += 0.002
                    if angle > end:
                        return False
                angles.append(angle)
                prev = box
            spare = (end - start) - (angles[-1] - angles[0])
            if spare < 0:
                return False
            # Even spacing: the packed gaps widened by the spare share.
            step = spare / len(ring1)
            for i, box in enumerate(ring1):
                at(box, angles[i] + step * (i + 0.5), radius)
        if any(a.overlaps(b) for i, a in enumerate(ring1) for b in ring1[i + 1:]):
            return False
        return not any(b.overlaps(middle, RING_GAP / 2) for b in ring1)

    class Rect:
        def __init__(self, x, y, w, h):
            self.x, self.y, self.w, self.h = x, y, w, h

        overlaps = Box.overlaps

    def label_rect(box, spot):
        x1, y1 = middle.edge(box.x, box.y)
        x2, y2 = box.edge(middle.x, middle.y)
        w = max(text_width(text, MONO, font='JetBrains Mono NL') for text in box.label)
        return Rect(x1 + (x2 - x1) * spot, y1 + (y2 - y1) * spot, w, len(box.label) * MONO_LINE)

    def place_labels():
        """Each label at the first spot along its line clear of the boxes and the labels already placed; False if
        one has none (the ring must grow)."""
        placed = []
        for box in ring1:
            if not box.label:
                continue
            for spot in SPOTS:
                rect = label_rect(box, spot)
                if not any(rect.overlaps(o, LABEL_GAP) for o in ring1 + [middle] + placed):
                    box.spot = spot
                    placed.append(rect)
                    break
            else:
                return False
        return True

    radius1 = 80.0
    while not ring_one(radius1) or not place_labels():
        radius1 += 4

    # Ring 2: each round the ring 1 class leading to it, facing away from the centre first, then turning (on its
    # outer side) and moving further out, at the first spot where it overlaps no box or label, covers no line drawn,
    # and its own line crosses no box, label or line (the user, 2026-12-19); if none is clear, the one crossing least.
    # Placed most important first; then again with those left crossing first (the boxes near a busy ring 1 class
    # block the lines to those placed after them), RING2_TRIES times, keeping the order crossing least.
    labels_at = [label_rect(box, box.spot) for box in ring1 if box.label]
    ring1_lines = [(*middle.edge(box.x, box.y), *box.edge(middle.x, middle.y)) for box in ring1]
    # (how far from the ring 1 class, how far turned from facing away from the centre), the nearest first: a turn
    # of a radian costs as much as moving its own distance out again.
    spots = sorted(((RING_GAP + step * RING2_STEP, turn * RING2_TURN * sign) for step in range(RING2_STEPS)
                    for turn in range(int(RING2_MOST_TURN / RING2_TURN) + 1) for sign in ((1, -1) if turn else (1,))),
                   key=lambda spot: spot[0] * (1 + abs(spot[1])))

    def place_ring2(order):
        """Places order's boxes in turn: ({box: crossings}, their total)."""
        placed = []
        drawn = list(ring1_lines)
        crossings = {}
        for box in order:
            best = None
            away = math.atan2(box.via.y, box.via.x)
            for distance, turn in spots:
                box.x = box.via.x + math.cos(away + turn) * distance
                box.y = box.via.y + math.sin(away + turn) * distance * ratio
                if any(box.overlaps(o, RING_GAP / 3) for o in ring1 + [middle]) or \
                        any(box.overlaps(o) for o in placed + labels_at):
                    continue
                edge = (*box.via.edge(box.x, box.y), *box.edge(box.via.x, box.via.y))
                # Boxes and labels its line crosses or it covers count most, then lines crossed.
                crossed = 10 * (sum(crosses(*edge, o) for o in [middle] + ring1 + placed + labels_at
                                    if o is not box.via) + sum(crosses(*line, box) for line in drawn)) + \
                    sum(lines_cross(edge, line) for line in drawn)
                if best is None or crossed < best[0]:
                    best = (crossed, box.x, box.y)
                    if not crossed:
                        break
            crossed, box.x, box.y = best
            crossings[box.name] = crossed
            placed.append(box)
            drawn.append((*box.via.edge(box.x, box.y), *box.edge(box.via.x, box.via.y)))
        return crossings, sum(crossings.values())

    order = list(ring2)
    best = None
    for _ in range(RING2_TRIES):
        crossings, total = place_ring2(order)
        if best is None or total < best[0]:
            best = (total, {box.name: (box.x, box.y) for box in ring2}, crossings)
        if not total:
            break
        order = [box for box in order if crossings[box.name]] + [box for box in order if not crossings[box.name]]
    total, where, crossings = best
    for box in ring2:
        box.x, box.y = where[box.name]
    crossing = sum(1 for value in crossings.values() if value)
    if crossing:
        print(f'{crossing} ring 2 lines cross a box or line: no spot was clear', file=sys.stderr)

    boxes = [middle] + ring1 + ring2
    left = min(b.x - b.w / 2 for b in boxes) - MARGIN
    top = min(b.y - b.h / 2 for b in boxes) - MARGIN
    width = max(b.x + b.w / 2 for b in boxes) + MARGIN - left
    height = max(b.y + b.h / 2 for b in boxes) + MARGIN - top

    out = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="{left:.1f} {top:.1f} {width:.1f} {height:.1f}" '
           f'width="{width:.0f}" height="{height:.0f}" font-family="Inter Variable" font-size="{FONT}">',
           f'<defs><marker id="a" viewBox="0 0 10 10" refX="10" refY="5" markerUnits="userSpaceOnUse" '
           f'markerWidth="{HEAD}" markerHeight="{HEAD}" '
           'orient="auto-start-reverse"><path d="M0 0L10 5L0 10z" fill="#616161"/></marker>'
           '<marker id="tri" viewBox="-1 -1 12 12" refX="10" refY="5" markerUnits="userSpaceOnUse" '
           f'markerWidth="{HEAD * 1.2}" markerHeight="{HEAD * 1.2}" orient="auto"><path d="M0 0L10 5L0 10z" '
           'fill="#ffffff" stroke="#616161" stroke-width="1.2"/></marker></defs>',
           f'<rect x="{left}" y="{top}" width="{width}" height="{height}" fill="#ffffff"/>']

    labels_out = []
    heads = []         # the heads again, over the boxes, so that a box beside a line's end doesn't hide part of one

    styles = {'strong': '', 'uses': ' stroke-dasharray="7 4"',
              'body': ' stroke-dasharray="0.1 4" stroke-linecap="round"'}

    def line(a, b, kind, colour, outgoing, label=(), heavy=False, spot=0.6, head='a', realises=False):
        x1, y1 = a.edge(b.x, b.y)
        x2, y2 = b.edge(a.x, a.y)
        # spot of the way from a, whichever way the arrow points (as place_labels places it).
        lx, ly = x1 + (x2 - x1) * spot, y1 + (y2 - y1) * spot
        if not outgoing:
            x1, y1, x2, y2 = x2, y2, x1, y1
        width = 3.5 if heavy else 2.2 if kind == 'body' else 1.5     # a dotted line's dots need weight
        out.append(f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}" stroke="{colour}" '
                   f'stroke-width="{width}"{styles["uses"] if realises else styles[kind]} marker-end="url(#{head})"/>')
        heads.append(f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}" stroke="none" '
                     f'marker-end="url(#{head})"/>')
        # One above the other, over a white halo.
        for i, text in enumerate(label):
            row = ly + 4 + (i - (len(label) - 1) / 2) * MONO_LINE
            labels_out.append(f'<text x="{lx:.1f}" y="{row:.1f}" text-anchor="middle" font-family="JetBrains Mono NL" '
                              f'font-size="{MONO}" fill="#3949ab" stroke="#ffffff" stroke-width="4" '
                              f'paint-order="stroke">{html.escape(text)}</text>')

    for box in ring1:
        line(middle, box, box.kind, '#616161', box.outgoing, box.label, box.name in held_by_value, box.spot,
             box.head, box.realises)
    for box in ring2:
        line(box.via, box, 'strong', '#bdbdbd', direction == 'out')
    for box in boxes:
        x, y = box.x - box.w / 2, box.y - box.h / 2
        fill = {0: '#e8eaf6', 1: '#ffffff', 2: '#fafafa'}[box.ring]
        border = {0: '#3949ab', 1: '#5c6bc0', 2: '#9e9e9e'}[box.ring]
        width_line = {0: 2.5, 1: 1.5, 2: 1.0}[box.ring]
        dash = {'uses': ' stroke-dasharray="6 3"', 'body': ' stroke-dasharray="0.1 3.5" stroke-linecap="round"'}.get(
            box.kind, '')
        out.append(f'<rect x="{x:.1f}" y="{y:.1f}" width="{box.w:.1f}" height="{box.h:.1f}" rx="6" fill="{fill}" '
                   f'stroke="{border}" stroke-width="{width_line}"{dash}/>')
        weight = ' font-weight="700"' if box.ring == 0 else ''
        colour = '#616161' if box.ring == 2 else '#212121'
        out.append(f'<text x="{box.x:.1f}" y="{y + 19:.1f}" text-anchor="middle" fill="{colour}"{weight}>'
                   f'{box.name}</text>')
        if box.members:
            out.append(f'<line x1="{x:.1f}" y1="{y + BOX_H:.1f}" x2="{x + box.w:.1f}" y2="{y + BOX_H:.1f}" '
                       f'stroke="{border}" stroke-width="1"/>')
            for i, (kind, field) in enumerate(box.members):
                row = y + BOX_H + 4 + MONO + i * MONO_LINE
                for at_x, text in ((x + PAD_X, kind), (x + PAD_X + box.type_w, field)):
                    out.append(f'<text x="{at_x:.1f}" y="{row:.1f}" font-family="JetBrains Mono NL" font-size="{MONO}" '
                               f'fill="#212121">{html.escape(text)}</text>')
        for i, text in enumerate(box.lines):
            out.append(f'<text x="{box.x:.1f}" y="{y + BOX_H + box.members_h + 6 + i * LINE:.1f}" '
                       f'text-anchor="middle" font-size="{SMALL}" fill="#757575">{html.escape(text)}</text>')
    out.extend(heads)
    out.extend(labels_out)
    # The key: a sample of each line and what it means, two columns under the drawing.
    keys = [('base', 'derives from it'),
            ('realises', 'overrides the virtuals of an ancestor further up: the functions'),
            ('value', 'held by value: the field'), ('strong', 'a pointer (*, Ptr, a collection of them): the field'),
            ('uses', 'named in declarations: the functions declaring it'),
            ('body', 'named only in bodies: the functions using it'), ('ring2', 'one step further out')]
    column = width / 2
    key_top = top + height
    for i, (kind, text) in enumerate(keys):
        kx = left + MARGIN + (i % 2) * column
        ky = key_top + 14 + (i // 2) * 26
        style = styles['uses'] if kind == 'realises' else styles.get(kind, '')
        head = 'tri' if kind in ('base', 'realises') else 'a'
        weight = 3.5 if kind == 'value' else 2.2 if kind == 'body' else 1.5
        colour = '#bdbdbd' if kind == 'ring2' else '#616161'
        out.append(f'<line x1="{kx:.1f}" y1="{ky:.1f}" x2="{kx + 50:.1f}" y2="{ky:.1f}" stroke="{colour}" '
                   f'stroke-width="{weight}"{style} marker-end="url(#{head})"/>')
        out.append(f'<text x="{kx + 62:.1f}" y="{ky + 5:.1f}" font-size="{SMALL + 1}" fill="#424242">'
                   f'{html.escape(text)}</text>')
    extra = 14 + (len(keys) + 1) // 2 * 26
    out[0] = out[0].replace(f'{width:.1f} {height:.1f}"', f'{width:.1f} {height + extra:.1f}"').replace(
        f'height="{height:.0f}"', f'height="{height + extra:.0f}"')
    out[2] = out[2].replace(f'height="{height}"', f'height="{height + extra}"')
    height += extra
    out.append('</svg>')
    with open(target, 'w', encoding='utf-8') as file:
        file.write('\n'.join(out))
    print(target, f'{width:.0f} x {height:.0f} px = {width / FONT:.1f} x {height / FONT:.1f} em')


if __name__ == '__main__':
    main()
