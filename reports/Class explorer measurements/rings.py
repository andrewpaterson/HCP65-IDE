#!/usr/bin/env python3
"""Measures the class explorer's rings and scores measures of importance (HCP65IDE/HCP65IDE/ClassExplorerPlan.txt
steps 0b and 0c):

    HCP65-IDE/build/HCP65IDERelease/hcp65index -relations -root . <the site's five solutions> > relations.txt
    python3 "HCP65-IDE/reports/Class explorer measurements/rings.py" relations.txt <report.md> [<handcheck.md>]

Run from the folder holding the checkouts.  relations.txt is hcp65index -relations' output: its classes (key, file,
line, whether a test's) and the links between them (from, to, kind, places).  Tests' classes are left out.

0b, the rings: a class's ring 1 is every class linked to it either way, by any kind; its ring 2 the classes linked
to ring 1 that aren't in it (nor the centre).  The kinds by strength: strong (base, overrides, value, pointer,
contains: what a class is and holds), uses (its member functions' declarations: its interface) and body (its member
functions' bodies: its implementation, the weakest).  The rings' sizes are given over every class (median, 90th
percentile, the largest) at each strength (the strong kinds; with uses; with body too), and the hubs: the classes
most others link to.

0c, the measures: each picks a centre's ring 2 classes, the best k of them, k in BUDGETS:
  fan-in       how many classes link to it (the whole graph's: the same for every centre)
  files        how many of the repositories' .h and .cpp files name it
  pagerank     PageRank over the links, from user to used (how much else depends on it, through anything)
  shared       how many of the centre's ring 1 classes link to it
  specificity  shared, over how many classes it is linked to: linked to the centre's neighbours but few others
  adamic-adar  each ring 1 class linking to it counts 1 / log(its links): a link through a hub says less
  importance   adamic-adar, each path weighted by its links' strengths and by how much of its ring 1 class's links
               stay among the centre and its ring 1, hubs and the everyday types counting less (the everyday types
               only from a centre outside their group and folder)
  folder       a control: 1 if it is in the centre's folder, else 0 (do the others only find the centre's folder?)
  random       the base: ring 2 in a random order (the mean of RANDOM_RUNS)
and each pick is scored by co-change: whether a commit changed both the centre's files and the pick's (its header and
the .cpp of the same name beside it), commits changing more than MOST_FILES files (sweeps, renames) left out.  A pick
defined in the centre's own file is left out of ring 2: it would co-change always.  Only centres whose ring 2 is
larger than k are scored at k, or every measure would pick the same classes.  The last table scores ring 2 without
the centre's folder: what a measure finds beyond it.

With <handcheck.md>, step 0d's sheet: for each of HANDCHECK's classes, its ring 1 by strength and its best
HANDCHECK_BUDGET ring 2 classes by importance (the user's rules, 2026-12-19: see STRENGTH_WEIGHTS, DOWN), each
with what made its importance, for the user to mark the ones wanted.
"""
import collections
import math
import os
import random
import re
import subprocess
import sys

REPOSITORIES = ['CommonLibraries', 'HCP65', 'HCP65-IDE', 'LogiCim', 'HCP65-Sculpt']
BUDGETS = [3, 5, 8, 12]
MOST_FILES = 20
RANDOM_RUNS = 20
SEED = 20261218
KINDS = ['base', 'overrides', 'value', 'pointer', 'contains', 'uses', 'body']
STRONG = {'base', 'overrides', 'value', 'pointer', 'contains'}
INTERFACE = STRONG | {'uses'}
STRENGTHS = [('strong', STRONG), ('strong and uses', INTERFACE), ('every kind (with body)', None)]
MEASURES = ['fan-in', 'files', 'pagerank', 'shared', 'specificity', 'adamic-adar', 'importance', 'folder', 'random']
HUB = 50                # a class this many link to is a hub (0b: ring 2 not reached through hubs)
HANDCHECK = ['CSpriteMap', 'CImage', 'CTrueTypeFont', 'CGraphLayout', 'CRichFlowchart', 'CTextArea', 'CCPPIndex',
             'CWorkspaceIndex', 'CIDECodeModel', 'CBuildWorkspace', 'CMarkdownDocument', 'CW65C816']
HANDCHECK_BUDGET = 12
# The explorer's two diagrams (the user, 2026-12-19): one side each, what a class derives from, holds and uses ('out')
# and what derives from, holds and uses it ('in'), at most SIDE_BUDGET of its ring 1 on each, ranked by their link's
# best kind in SIDE_KINDS' order, then by their share of links among the centre and its ring 1.
SIDE_BUDGET = 16
SIDE_KINDS = ['base', 'value', 'contains', 'pointer', 'overrides', 'uses', 'body']
NAME = re.compile(r'[A-Za-z_]\w*')
# importance (the user, 2026-12-19): Adamic-Adar, each path weighted by its two links' strengths and by its ring 1
# class's share of links among the centre and its ring 1 (one living in the centre's world says more), a hub counting
# HUB / its fan-in, and the everyday types (geometric, collections, text, numbers, the object system) counting DOWN,
# as a pick and as a neighbour on the way to one, but only from a centre outside their group and their folder:
# browsing the object system or the collections doesn't crush them.
STRENGTH_WEIGHTS = {'strong': 1, 'uses': 0.5, 'body': 0.25}
DOWN = 0.1
GEOMETRIC = re.compile(r'^S(Int16|Int32|Int64|Int|UInt32|Size|Float32|Float64|Double|Float)?(Vec[234]|[34]x[34]|'
                       r'Symmetric3x3|Bounds|Box|Plane|Ray|RayHit|Sphere|Triangle)$')
GEOMETRIC_CLASSES = {'SQuaternion', 'CInt32Rect', 'CFloat64Rect', 'CRectangle', 'CRay', 'SBoundsTemplate'}
COLLECTION_FOLDERS = ('CommonLibraries/Libraries/BaseLib/', 'CommonLibraries/Libraries/StandardLib/',
                      'CommonLibraries/Libraries/MicroprocessorLib/ArrayOwnedPtr')
COLLECTION_FILES = re.compile(r'/(Array\w*|HashMap\w*|HashSet\w*|HashBlock|Map(Block|String\w*|Int\w*|Long\w*|PtrPtr|'
                              r'Primitive\w*|TemplateTemplate|Node|Object|CommonUnknown|Unknown\w*|Entry)|'
                              r'Set(Block|String|Template|Node|Object|Unknown|Type)?|List(Block|Template\w*|'
                              r'CharsMinimal|Variable)|LinkedList\w*|BaseLinkedListBlock|SafeArrayBlock|'
                              r'SafeLinkedListBlock|Tree(Block|Template)|RedBlackTree|QueueTemplate|CircularMemoryList|'
                              r'UnionFind)\.h$')
OBJECT_CLASSES = {'CConstructable', 'CBaseObject', 'CKillable', 'CEmbeddedObject', 'CObject', 'CUnknown',
                  'CObjectReader', 'CObjectWriter', 'CPointer', 'Ptr', '_CForceVirtualSuper1', '_CForceVirtualSuper2'}
TEXT_CLASSES = {'CChars'}
# BaseLib's fixed-point number (the user, 2026-12-19: everyday, its own group): sharing it says as little as sharing a
# vector type (CRasterCamera came into CTrueTypeFont's 12 through it alone).
NUMBER_CLASSES = {'SFixed'}


class Graph:
    """The classes and their links, tests' left out."""

    def __init__(self):
        self.files = {}                                  # class -> its file, relative to the checkouts' folder
        self.out = collections.defaultdict(dict)         # class -> {class it links to: {kind: places}}
        self.into = collections.defaultdict(dict)        # class -> {class linking to it: {kind: places}}
        self.found = {}                                  # (class, kinds) -> its neighbours

    def neighbours(self, name, kinds=None):
        """Every class linked to name either way, by one of kinds (any if None).  Kept: the graph doesn't change once
        read."""
        key = (name, None if kinds is None else frozenset(kinds))
        if key not in self.found:
            self.found[key] = frozenset(self.find_neighbours(name, kinds))
        return self.found[key]

    def find_neighbours(self, name, kinds):
        found = set()
        for links in (self.out.get(name, {}), self.into.get(name, {})):
            for other, by in links.items():
                if kinds is None or kinds & set(by):
                    found.add(other)
        return found


def read_relations(lines):
    """The graph of hcp65index -relations' lines."""
    graph = Graph()
    tests = set()
    links = []
    for line in lines:
        fields = line.rstrip('\n').split('\t')
        if fields[0] == 'class' and len(fields) == 5:
            if fields[4] == '1':
                tests.add(fields[1])
            else:
                graph.files[fields[1]] = fields[2]
        elif fields[0] == 'link' and len(fields) == 5:
            links.append((fields[1], fields[2], fields[3], int(fields[4])))
    for source, target, kind, places in links:
        if source in graph.files and target in graph.files:
            graph.out[source].setdefault(target, {})[kind] = places
            graph.into[target].setdefault(source, {})[kind] = places
    return graph


def rings(graph, centre, kinds=None, hubs=frozenset()):
    """The centre's ring 1 and ring 2, ring 2 not reached through hubs."""
    first = graph.neighbours(centre, kinds)
    second = set()
    for name in first - hubs:
        second |= graph.neighbours(name, kinds)
    second -= first
    second.discard(centre)
    return first, second


def strength(graph, centre, other):
    """How strongly centre and other are linked, either way: 'strong', 'uses' or 'body' (None if not)."""
    kinds = set(graph.out.get(centre, {}).get(other, {})) | set(graph.into.get(centre, {}).get(other, {}))
    if kinds & STRONG:
        return 'strong'
    if 'uses' in kinds:
        return 'uses'
    return 'body' if kinds else None


def everyday(graph):
    """The everyday types importance counts down, each to its group: objects, text, numbers, geometric or
    collections."""
    groups = {}
    for name, path in graph.files.items():
        if name in OBJECT_CLASSES:
            groups[name] = 'objects'
        elif name in TEXT_CLASSES:
            groups[name] = 'text'
        elif name in NUMBER_CLASSES:
            groups[name] = 'numbers'
        elif GEOMETRIC.match(name) or name in GEOMETRIC_CLASSES:
            groups[name] = 'geometric'
        elif path.startswith(COLLECTION_FOLDERS) and COLLECTION_FILES.search(path):
            groups[name] = 'collections'
    return groups


def counts_down(graph, centre, name, groups):
    """Whether name counts DOWN to centre: it is everyday, and centre is in neither its group nor its folder."""
    group = groups.get(name)
    if group is None or groups.get(centre) == group:
        return False
    return os.path.dirname(graph.files[centre]) != os.path.dirname(graph.files[name])


def side(graph, centre, direction, groups, budget=SIDE_BUDGET):
    """One side of centre's ring 1, 'out' or 'in' (SIDE_BUDGET): (shown, common, hidden).  common is its everyday
    classes (those counting down to centre), set apart; the rest are ranked, the first budget shown."""
    links = graph.out.get(centre, {}) if direction == 'out' else graph.into.get(centre, {})
    world = graph.neighbours(centre) | {centre}
    common = {name for name in links if counts_down(graph, centre, name, groups)}

    def rank(name):
        theirs = graph.neighbours(name)
        return min(SIDE_KINDS.index(kind) for kind in links[name]), -len(theirs & world) / len(theirs), name
    ranked = sorted(set(links) - common, key=rank)
    return ranked[:budget], common, ranked[budget:]


def importance_paths(graph, centre, first, name, globals_):
    """Each ring 1 class by which name is reached from centre, with what it adds to name's importance (before name's
    own scaling): 1 / log(its links), times its two links' strengths, its share of links among the centre and its
    ring 1, HUB / its fan-in if a hub, DOWN if everyday."""
    groups = globals_.get('everyday', {})
    world = first | {centre}
    paths = {}
    for via in graph.neighbours(name) & first:
        links = graph.neighbours(via)
        fan_in = len(graph.into.get(via, {}))
        weight = STRENGTH_WEIGHTS[strength(graph, centre, via)] * STRENGTH_WEIGHTS[strength(graph, via, name)]
        weight *= min(1.0, HUB / fan_in) if fan_in else 1.0
        weight *= len(links & world) / len(links)
        weight *= DOWN if counts_down(graph, centre, via, groups) else 1.0
        paths[via] = weight / math.log(max(2, len(links)))
    return paths


def importance(graph, centre, first, name, globals_):
    """name's importance to centre: its paths' sum, times DOWN if it counts down to centre."""
    total = sum(importance_paths(graph, centre, first, name, globals_).values())
    return total * (DOWN if counts_down(graph, centre, name, globals_.get('everyday', {})) else 1.0)


def percentile(values, fraction):
    ordered = sorted(values)
    return ordered[min(len(ordered) - 1, int(fraction * len(ordered)))] if ordered else 0


def pagerank(graph, damping=0.85, rounds=50):
    """PageRank from user to used, a class linking to none spreading its rank over all."""
    names = list(graph.files)
    rank = {name: 1.0 / len(names) for name in names}
    for _ in range(rounds):
        spread = sum(rank[name] for name in names if not graph.out.get(name)) / len(names)
        new = {name: (1 - damping) / len(names) + damping * spread for name in names}
        for name in names:
            targets = graph.out.get(name)
            if targets:
                share = damping * rank[name] / len(targets)
                for target in targets:
                    new[target] += share
        rank = new
    return rank


def files_naming(root, names):
    """How many tracked .h and .cpp files of the repositories name each class."""
    counts = collections.Counter()
    for repository in REPOSITORIES:
        listed = subprocess.run(['git', '-C', os.path.join(root, repository), 'ls-files', '*.h', '*.cpp'],
                                capture_output=True, text=True, check=True).stdout.split('\n')
        for path in filter(None, listed):
            try:
                with open(os.path.join(root, repository, path), encoding='latin-1') as file:
                    found = set(NAME.findall(file.read())) & names
            except OSError:
                continue
            counts.update(found)
    return counts


def class_files(root, graph):
    """Each class's files: its own and the .cpp of the same name beside a header."""
    files = {}
    for name, path in graph.files.items():
        own = [path]
        stem, extension = os.path.splitext(path)
        if extension == '.h' and os.path.exists(os.path.join(root, stem + '.cpp')):
            own.append(stem + '.cpp')
        files[name] = own
    return files


def read_commits(root):
    """Each commit's files, relative to the checkouts' folder, commits of more than MOST_FILES left out."""
    commits = []
    for repository in REPOSITORIES:
        log = subprocess.run(['git', '-C', os.path.join(root, repository), 'log', '--no-merges', '--name-only',
                              '--format=format:@commit'], capture_output=True, text=True, check=True).stdout
        for block in log.split('@commit')[1:]:
            changed = [repository + '/' + line for line in block.split('\n') if line]
            if 0 < len(changed) <= MOST_FILES:
                commits.append(changed)
    return commits


def commits_of(commits, files):
    """Each class's commits, as a set of commit numbers."""
    by_file = collections.defaultdict(set)
    for number, changed in enumerate(commits):
        for path in changed:
            by_file[path].add(number)
    return {name: set().union(*(by_file.get(path, set()) for path in own)) for name, own in files.items()}


def measure_scores(graph, centre, first, second, globals_):
    """Each measure's score of each ring 2 class (higher is more important)."""
    degree = {name: len(graph.neighbours(name)) for name in second | first}
    shared = {name: len(graph.neighbours(name) & first) for name in second}
    scores = {
        'fan-in': {name: len(graph.into.get(name, {})) for name in second},
        'files': {name: globals_['files'].get(name, 0) for name in second},
        'pagerank': {name: globals_['pagerank'][name] for name in second},
        'shared': shared,
        'specificity': {name: shared[name] / max(1, degree[name]) for name in second},
        'adamic-adar': {name: sum(1 / math.log(max(2, degree[via])) for via in graph.neighbours(name) & first)
                        for name in second},
        'importance': {name: importance(graph, centre, first, name, globals_) for name in second},
        'folder': {name: int(os.path.dirname(graph.files[name]) == os.path.dirname(graph.files[centre]))
                   for name in second},
    }
    return scores


def pick(scores, k):
    """The k best, ties broken by name so that runs agree."""
    return [name for name, _ in sorted(scores.items(), key=lambda item: (-item[1], item[0]))[:k]]


def score_measures(graph, commits_by_class, globals_, kinds=None, other_folders=False):
    """For each budget, each measure's share of picks that co-changed with their centre, and how many centres; with
    other_folders, ring 2 without the classes in the centre's folder."""
    generator = random.Random(SEED)
    hits = {k: collections.Counter() for k in BUDGETS}
    picks = {k: collections.Counter() for k in BUDGETS}
    centres = collections.Counter()
    for centre in sorted(graph.files):
        first, second = rings(graph, centre, kinds)
        second = {name for name in second if graph.files[name] != graph.files[centre]}
        if other_folders:
            folder = os.path.dirname(graph.files[centre])
            second = {name for name in second if os.path.dirname(graph.files[name]) != folder}
        own = commits_by_class[centre]
        if not own:
            continue
        scores = measure_scores(graph, centre, first, second, globals_)
        together = {name: bool(own & commits_by_class[name]) for name in second}
        for k in BUDGETS:
            if len(second) <= k:
                continue
            centres[k] += 1
            for measure, by in scores.items():
                chosen = pick(by, k)
                hits[k][measure] += sum(together[name] for name in chosen)
                picks[k][measure] += len(chosen)
            ordered = sorted(second)
            for _ in range(RANDOM_RUNS):
                chosen = generator.sample(ordered, k)
                hits[k]['random'] += sum(together[name] for name in chosen) / RANDOM_RUNS
            picks[k]['random'] += k
    return {k: {measure: hits[k][measure] / picks[k][measure] if picks[k][measure] else 0 for measure in MEASURES}
            for k in BUDGETS}, centres


def ring_report(graph, kinds, title, hubs=frozenset()):
    """0b's table for one set of kinds."""
    firsts = []
    seconds = []
    for centre in graph.files:
        first, second = rings(graph, centre, kinds, hubs)
        firsts.append((len(first), centre))
        seconds.append((len(second), centre))
    lines = [f'### {title}', '', '| | median | 90th percentile | largest |', '|---|---|---|---|']
    for name, values in (('ring 1', firsts), ('ring 2', seconds)):
        sizes = [size for size, _ in values]
        worst = ', '.join(f'{centre} {size}' for size, centre in sorted(values, reverse=True)[:5])
        lines.append(f'| {name} | {percentile(sizes, 0.5)} | {percentile(sizes, 0.9)} | {worst} |')
    lines.append('')
    return lines


def kind_report(graph):
    """Ring 1's size by kind, both ways: the median and 90th percentile over the classes having any."""
    lines = ['### Ring 1 by kind', '', '| kind | classes having one | median | 90th percentile | largest |',
             '|---|---|---|---|---|']
    for kind in KINDS:
        sizes = []
        for centre in graph.files:
            size = len(graph.neighbours(centre, {kind}))
            if size:
                sizes.append((size, centre))
        values = [size for size, _ in sizes]
        worst = ', '.join(f'{centre} {size}' for size, centre in sorted(sizes, reverse=True)[:3])
        lines.append(f'| {kind} | {len(values)} | {percentile(values, 0.5)} | {percentile(values, 0.9)} | {worst} |')
    lines.append('')
    return lines


def hub_report(graph):
    lines = ['### Hubs (the most classes linking to them)', '']
    hubs = sorted(graph.files, key=lambda name: (-len(graph.into.get(name, {})), name))[:20]
    lines.append(', '.join(f'{name} {len(graph.into.get(name, {}))}' for name in hubs))
    lines.append('')
    return lines


def measure_report(results, centres, title):
    lines = [f'### {title}', '', '| measure | ' + ' | '.join(f'k={k} ({centres[k]} centres)' for k in BUDGETS) + ' |',
             '|---|' + '---|' * len(BUDGETS)]
    for measure in MEASURES:
        lines.append(f'| {measure} | ' + ' | '.join(f'{results[k][measure]:.1%}' for k in BUDGETS) + ' |')
    lines.append('')
    return lines


def describe_paths(paths, down):
    """What made a pick's importance, the largest first: each ring 1 class it was reached by and what it added (down:
    those counted down)."""
    ordered = sorted(paths.items(), key=lambda item: (-item[1], item[0]))
    named = [f'{via}{" (everyday)" if via in down else ""} {value:.2f}' for via, value in ordered[:3]]
    if len(ordered) > 3:
        named.append(f'{len(ordered) - 3} more {sum(value for _, value in ordered[3:]):.2f}')
    return '; '.join(named)


def handcheck_sheet(graph, globals_):
    groups = globals_.get('everyday', {})
    lines = ['# Class explorer: the hand check (ClassExplorerPlan.txt 0d)', '',
             'For each class: its ring 1 by its strongest link (strong: base, overrides, value, pointer, contains; '
             'uses: its member functions\' declarations; body: its member functions\' bodies only), then the best '
             f'{HANDCHECK_BUDGET} of its ring 2 by importance: Adamic-Adar, each path weighted by its two links\' '
             f'strengths ({", ".join(f"{k} {v}" for k, v in STRENGTH_WEIGHTS.items())}) and by its ring 1 class\'s '
             f'share of links among the centre and its ring 1, a hub ({HUB} or more classes '
             f'link to it) counting {HUB} / its fan-in, and the everyday types (the object system, CChars, '
             f'SFixed, geometric types, collections) counting {DOWN}, as a pick and on the way to one, unless the '
             'class is in their group or their folder.  Mark the ring 2 classes you would want to see around it.', '']
    for centre in HANDCHECK:
        if centre not in graph.files:
            lines += [f'## {centre}', '', '(not one of the classes)', '']
            continue
        first, second = rings(graph, centre)
        second = {name for name in second if graph.files[name] != graph.files[centre]}
        lines += [f'## {centre}', '', f'`{graph.files[centre]}`; ring 1 ({len(first)}):', '']
        for level in ('strong', 'uses', 'body'):
            named = sorted(name for name in first if strength(graph, centre, name) == level)
            lines.append(f'- {level} ({len(named)}): ' + (', '.join(named) if named else '(none)'))
        scores = {name: importance(graph, centre, first, name, globals_) for name in second}
        lines += ['', f'Ring 2: {len(second)} classes.', '', '| Class | Importance | What contributed |',
                  '|---|---|---|']
        for name in pick(scores, HANDCHECK_BUDGET):
            paths = importance_paths(graph, centre, first, name, globals_)
            down = {via for via in paths if counts_down(graph, centre, via, groups)}
            mark = ' (everyday: x' + str(DOWN) + ')' if counts_down(graph, centre, name, groups) else ''
            lines.append(f'| {name}{mark} | {scores[name]:.2f} | {describe_paths(paths, down)} |')
        lines.append('')
    return lines


def main(arguments):
    if len(arguments) not in (2, 3):
        print(__doc__)
        return 2
    root = os.getcwd()
    with open(arguments[0], encoding='utf-8') as file:
        graph = read_relations(file)
    globals_ = {'files': files_naming(root, set(graph.files)), 'pagerank': pagerank(graph), 'everyday': everyday(graph)}
    commits = read_commits(root)
    commits_by_class = commits_of(commits, class_files(root, graph))
    links = sum(len(targets) for targets in graph.out.values())
    lines = ['# Class explorer measurements (ClassExplorerPlan.txt 0b, 0c)', '',
             f'{len(graph.files)} classes, {links} linked pairs (tests\' left out); {len(commits)} commits of at most '
             f'{MOST_FILES} files.', '', '## 0b: the rings', '']
    hubs = frozenset(name for name in graph.files if len(graph.into.get(name, {})) >= HUB)
    for title, kinds in STRENGTHS:
        lines += ring_report(graph, kinds, f'Links: {title}')
    for title, kinds in STRENGTHS:
        lines += ring_report(graph, kinds, f'Links: {title}; ring 2 not reached through the {len(hubs)} hubs ({HUB} or '
                             'more classes link to each)', hubs)
    lines += kind_report(graph)
    lines += hub_report(graph)
    lines += ['## 0c: the measures, by the share of their picks that changed in a commit with the centre', '']
    for title, kinds in STRENGTHS:
        results, centres = score_measures(graph, commits_by_class, globals_, kinds)
        lines += measure_report(results, centres, f'Rings by links: {title}')
    results, centres = score_measures(graph, commits_by_class, globals_, None, True)
    lines += measure_report(results, centres, 'Every kind, ring 2 outside the centre\'s folder only (folder is '
                            'then the order of the names)')
    with open(arguments[1], 'w', encoding='utf-8') as file:
        file.write('\n'.join(lines))
    if len(arguments) == 3:
        with open(arguments[2], 'w', encoding='utf-8') as file:
            file.write('\n'.join(handcheck_sheet(graph, globals_)))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
