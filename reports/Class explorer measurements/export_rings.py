"""Writes the prototype's ring diagrams as boxes and lines, before they are laid out, for TestSupportLib's ring layout
tests (CommonLibraries' DiagramPlan.txt C5: tested against the prototype's classes), from the repositories' folder (the
relations' -root):

    FONTCONFIG_FILE=<a fonts.conf adding HCP65IDE/HCP65IDE/Resources> \\
        python3 export_rings.py <relations.txt> <Rings.txt> <centre>...

Each centre's out and in diagrams, as radial.py chooses them (its build), in the format TestDiagramRings.cpp reads:

    diagram <centre> out|in
    box <ring> <solid|dashed|dotted> <name>
    field <type>\\t<name>          (the box before's)
    note <text>
    line <from> <to> <style> <head>     (boxes by their place, from 0)
    label <row>                   (the line before's)

Styles are EDiagramLineStyle's (holds, value, uses, body, base, overrides, outer); heads triangle or hollow."""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import radial  # noqa: E402
import rings  # noqa: E402


BORDERS = {'uses': 'dashed', 'body': 'dotted'}


def ring1_style(box, held_by_value):
    """A ring 1 line's style and head, as radial.py draws it."""
    if box.head == 'tri':
        return ('overrides' if box.realises else 'base'), 'hollow'
    if box.kind == 'strong':
        return ('value' if box.name in held_by_value else 'holds'), 'triangle'
    return box.kind, 'triangle'


def export(graph, centre, direction, root, out):
    middle, ring1, ring2, held_by_value = radial.build(graph, centre, direction, root)
    out.append(f'diagram {centre} {direction}')
    out.append(f'box 0 solid {centre}')
    for kind, field in middle.members:
        out.append(f'field {kind}\t{field}')
    for line in middle.lines:
        out.append(f'note {line}')
    place = {}
    for i, box in enumerate(ring1):
        place[box.name] = i + 1
        out.append(f'box 1 {BORDERS.get(box.kind, "solid")} {box.name}')
    for i, box in enumerate(ring2):
        place[box.name] = len(ring1) + 1 + i
        out.append(f'box 2 solid {box.name}')
    for box in ring1:
        style, head = ring1_style(box, held_by_value)
        ends = (0, place[box.name]) if direction == 'out' else (place[box.name], 0)
        out.append(f'line {ends[0]} {ends[1]} {style} {head}')
        for row in box.label:
            out.append(f'label {row}')
    for box in ring2:
        ends = (place[box.via.name], place[box.name]) if direction == 'out' else (place[box.name], place[box.via.name])
        out.append(f'line {ends[0]} {ends[1]} outer triangle')


def main():
    if len(sys.argv) < 4:
        print(__doc__)
        return
    relations, target = sys.argv[1:3]
    with open(relations, encoding='utf-8') as file:
        graph = rings.read_relations(file)
    out = []
    for centre in sys.argv[3:]:
        for direction in ('out', 'in'):
            export(graph, centre, direction, os.getcwd(), out)
    with open(target, 'w', encoding='utf-8', newline='\n') as file:
        file.write('\n'.join(out) + '\n')
    print(target, len(out), 'lines')


if __name__ == '__main__':
    main()
