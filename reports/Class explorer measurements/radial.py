"""Prototype of the class explorer's ring layout (ClassExplorerPlan.txt step 3):

    FONTCONFIG_FILE=<a fonts.conf adding HCP65IDE/HCP65IDE/Resources> \
        python3 radial.py <relations.txt> <centre> <out.svg> [fold]

Ring 0 in the middle, ring 1 on an ellipse around it (the classes using the centre on the top half, those it uses on
the bottom), ring 2 (importance's best HANDCHECK_BUDGET) beside the ring 1 class adding most to its importance.  With
fold, ring 1's everyday classes are listed in the centre box instead of on the ring.  Text is measured with cairo in
Inter; the SVG names the font, so render it with the same fonts.conf."""
import math
import os
import sys

import cairo

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rings  # noqa: E402

FONT = 16.0          # px: the site's text
PAD_X = 10.0
BOX_H = 28.0
GAP = 14.0           # least space between two boxes on a ring
RING_GAP = 70.0      # between the rings
MARGIN = 20.0
SMALL = 12.0

surface = cairo.ImageSurface(cairo.FORMAT_ARGB32, 10, 10)
measure = cairo.Context(surface)


def text_width(text, size=FONT, bold=False):
    measure.select_font_face('Inter Variable', cairo.FONT_SLANT_NORMAL,
                             cairo.FONT_WEIGHT_BOLD if bold else cairo.FONT_WEIGHT_NORMAL)
    measure.set_font_size(size)
    return measure.text_extents(text).x_advance


class Box:
    def __init__(self, name, ring, kind='', outgoing=True, lines=None):
        self.name = name
        self.ring = ring
        self.kind = kind
        self.outgoing = outgoing
        self.lines = lines or []
        self.w = max([text_width(name, bold=ring == 0)] + [text_width(line, SMALL) for line in self.lines]) + 2 * PAD_X
        self.h = BOX_H + len(self.lines) * (SMALL * 1.35) + (6 if self.lines else 0)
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


def main():
    if len(sys.argv) not in (4, 5):
        print(__doc__)
        return
    relations, centre, target = sys.argv[1:4]
    fold = len(sys.argv) > 4 and sys.argv[4] == 'fold'
    with open(relations, encoding='utf-8') as file:
        graph = rings.read_relations(file)
    globals_ = {'everyday': rings.everyday(graph)}
    groups = globals_['everyday']
    first, second = rings.rings(graph, centre)
    second = {name for name in second if graph.files[name] != graph.files[centre]}
    scores = {name: rings.importance(graph, centre, first, name, globals_) for name in second}
    picks = rings.pick(scores, rings.HANDCHECK_BUDGET)

    everyday = sorted(name for name in first if rings.counts_down(graph, centre, name, groups))
    shown = sorted(first - set(everyday)) if fold else sorted(first)
    lines = []
    if fold and everyday:
        lines = ['also uses:']
        row = ''
        for name in everyday:
            add = (', ' if row else '') + name
            if text_width(row + add, SMALL) > 260 and row:
                lines.append(row + ',')
                row = name
            else:
                row += add
        lines.append(row)
    middle = Box(centre, 0, lines=lines)

    # Ring 1: the classes using the centre on the top half, those it uses on the bottom, strong nearest the sides'
    # middles.  A class both ways counts as used.
    order = {'strong': 0, 'uses': 1, 'body': 2}
    users = [n for n in shown if n not in graph.out.get(centre, {})]
    used = [n for n in shown if n in graph.out.get(centre, {})]
    users.sort(key=lambda n: (order[rings.strength(graph, centre, n)], n))
    used.sort(key=lambda n: (order[rings.strength(graph, centre, n)], n))
    ring1 = []
    for side, names, start, end in (('users', users, math.pi, 2 * math.pi), ('used', used, 0, math.pi)):
        for i, name in enumerate(names):
            box = Box(name, 1, rings.strength(graph, centre, name), outgoing=(side == 'used'))
            box.angle = start + (end - start) * (i + 0.5) / len(names)
            ring1.append(box)
    by_name = {box.name: box for box in ring1}

    # Ring 2: beside the ring 1 class adding the most to its importance (one shown).
    ring2 = []
    for name in picks:
        paths = rings.importance_paths(graph, centre, first, name, globals_)
        vias = sorted((v for v in paths if v in by_name),
                      key=lambda v: (-round(paths[v], 6), order[rings.strength(graph, v, name)], v))
        if not vias:
            continue
        box = Box(name, 2)
        box.via = by_name[vias[0]]
        ring2.append(box)

    ratio = 0.6

    def at(box, angle, radius):
        box.angle = angle
        box.x = math.cos(angle) * radius
        box.y = math.sin(angle) * radius * ratio

    def ring_one(radius):
        users = [b for b in ring1 if not b.outgoing]
        used = [b for b in ring1 if b.outgoing]
        for half, start, end in ((users, math.pi, 2 * math.pi), (used, 0.0, math.pi)):
            if not half:
                continue
            # Find the least step that packs the half, then spread it evenly over the half.
            angles = []
            angle = start
            prev = None
            for box in half:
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
            # Even spacing over the half: centred in it, the packed gaps widened by the spare share.
            step = spare / len(half)
            for i, box in enumerate(half):
                at(box, angles[i] + step * (i + 0.5), radius)
        if any(a.overlaps(b) for i, a in enumerate(ring1) for b in ring1[i + 1:]):
            return False
        return not any(b.overlaps(middle, RING_GAP / 2) for b in ring1)

    radius1 = 80.0
    while not ring_one(radius1):
        radius1 += 4

    # Ring 2: each starts at the angle of the ring 1 class leading to it, just outside ring 1; overlapping ones are
    # nudged apart round the ring, and one overlapping ring 1 moves outwards, a step at a time.
    radius2 = {}
    for box in ring2:
        radius2[box.name] = radius1 + RING_GAP
        at(box, box.via.angle, radius2[box.name])
    for _ in range(5000):
        moved = False
        for i, a in enumerate(ring2):
            for b in ring2[i + 1:]:
                if a.overlaps(b):
                    turn = (b.angle - a.angle + math.pi) % (2 * math.pi) - math.pi
                    side = 1 if turn > 0 or (turn == 0 and a.name < b.name) else -1
                    at(a, a.angle - side * 0.004, radius2[a.name])
                    at(b, b.angle + side * 0.004, radius2[b.name])
                    moved = True
            if any(a.overlaps(o, RING_GAP / 3) for o in ring1 + [middle]):
                radius2[a.name] += 3
                at(a, a.angle, radius2[a.name])
                moved = True
        if not moved:
            break

    boxes = [middle] + ring1 + ring2
    left = min(b.x - b.w / 2 for b in boxes) - MARGIN
    top = min(b.y - b.h / 2 for b in boxes) - MARGIN
    width = max(b.x + b.w / 2 for b in boxes) + MARGIN - left
    height = max(b.y + b.h / 2 for b in boxes) + MARGIN - top

    out = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="{left:.1f} {top:.1f} {width:.1f} {height:.1f}" '
           f'width="{width:.0f}" height="{height:.0f}" font-family="Inter Variable" font-size="{FONT}">',
           '<defs><marker id="a" viewBox="0 0 10 10" refX="10" refY="5" markerWidth="7" markerHeight="7" '
           'orient="auto-start-reverse"><path d="M0 0L10 5L0 10z" fill="#616161"/></marker></defs>',
           f'<rect x="{left}" y="{top}" width="{width}" height="{height}" fill="#ffffff"/>']

    def line(a, b, dashed, colour, outgoing):
        x1, y1 = a.edge(b.x, b.y)
        x2, y2 = b.edge(a.x, a.y)
        if not outgoing:
            x1, y1, x2, y2 = x2, y2, x1, y1
        dash = ' stroke-dasharray="5 4"' if dashed else ''
        out.append(f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}" stroke="{colour}" '
                   f'stroke-width="1.5"{dash} marker-end="url(#a)"/>')

    for box in ring1:
        line(middle, box, box.kind == 'body', '#616161', box.outgoing)
    for box in ring2:
        line(box.via, box, False, '#bdbdbd', True)
    for box in boxes:
        x, y = box.x - box.w / 2, box.y - box.h / 2
        fill = {0: '#e8eaf6', 1: '#ffffff', 2: '#fafafa'}[box.ring]
        border = {0: '#3949ab', 1: '#5c6bc0', 2: '#9e9e9e'}[box.ring]
        width_line = {0: 2.5, 1: 1.5, 2: 1.0}[box.ring]
        dash = ' stroke-dasharray="4 3"' if box.kind == 'body' else ''
        out.append(f'<rect x="{x:.1f}" y="{y:.1f}" width="{box.w:.1f}" height="{box.h:.1f}" rx="6" fill="{fill}" '
                   f'stroke="{border}" stroke-width="{width_line}"{dash}/>')
        weight = ' font-weight="700"' if box.ring == 0 else ''
        colour = '#616161' if box.ring == 2 else '#212121'
        out.append(f'<text x="{box.x:.1f}" y="{y + 19:.1f}" text-anchor="middle" fill="{colour}"{weight}>'
                   f'{box.name}</text>')
        for i, text in enumerate(box.lines):
            out.append(f'<text x="{box.x:.1f}" y="{y + BOX_H + 6 + i * SMALL * 1.35:.1f}" text-anchor="middle" '
                       f'font-size="{SMALL}" fill="#757575">{text}</text>')
    out.append('</svg>')
    with open(target, 'w', encoding='utf-8') as file:
        file.write('\n'.join(out))
    print(target, f'{width:.0f} x {height:.0f} px = {width / FONT:.1f} x {height / FONT:.1f} em')


if __name__ == '__main__':
    main()
