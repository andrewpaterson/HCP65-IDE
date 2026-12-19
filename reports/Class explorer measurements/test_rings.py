#!/usr/bin/env python3
"""Tests rings.py's rules on a small graph: python3 test_rings.py"""
import math
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rings  # noqa: E402

# A map holding images and cels; the cel and the font use the image; a hub (CChars) every one uses; a test's class;
# the map's body names a glyph, and the font overrides the map's virtuals.
RELATIONS = """class\tCMap\tLib/Map.h\t10\t0
class\tCImage\tLib/Image.h\t5\t0
class\tCCel\tLib/Cel.h\t5\t0
class\tCFont\tFonts/Font.h\t5\t0
class\tCGlyph\tFonts/Glyph.h\t5\t0
class\tCChars\tBase/Chars.h\t5\t0
class\tCTestMap\tTests/TestMap.h\t5\t1
link\tCMap\tCImage\tvalue\t1
link\tCMap\tCCel\tcontains\t2
link\tCCel\tCImage\tpointer\t1
link\tCFont\tCImage\tuses\t3
link\tCFont\tCGlyph\tcontains\t1
link\tCMap\tCChars\tvalue\t1
link\tCFont\tCChars\tvalue\t1
link\tCGlyph\tCChars\tvalue\t1
link\tCTestMap\tCMap\tvalue\t1
link\tCMap\tCGlyph\tbody\t1
link\tCFont\tCMap\toverrides\t1
""".splitlines(True)


class TestRings(unittest.TestCase):
    def setUp(self):
        self.graph = rings.read_relations(RELATIONS)

    def test_tests_left_out(self):
        self.assertNotIn('CTestMap', self.graph.files)
        self.assertNotIn('CTestMap', self.graph.neighbours('CMap'))

    def test_rings(self):
        first, second = rings.rings(self.graph, 'CMap')
        self.assertEqual({'CImage', 'CCel', 'CChars', 'CGlyph', 'CFont'}, first)
        self.assertEqual(set(), second)

    def test_strong_rings(self):
        first, second = rings.rings(self.graph, 'CMap', rings.STRONG)
        self.assertEqual({'CImage', 'CCel', 'CChars', 'CFont'}, first)   # overrides is strong
        self.assertEqual({'CGlyph'}, second)              # through CChars or CFont, not the body link
        first, second = rings.rings(self.graph, 'CMap', {'value'})
        self.assertEqual({'CImage', 'CChars'}, first)

    def test_interface_rings(self):
        first, second = rings.rings(self.graph, 'CImage', rings.INTERFACE)
        self.assertEqual({'CMap', 'CCel', 'CFont'}, first)
        first, second = rings.rings(self.graph, 'CImage', rings.STRONG)
        self.assertEqual({'CMap', 'CCel'}, first)         # CFont only uses it

    def test_strength(self):
        self.assertEqual('strong', rings.strength(self.graph, 'CMap', 'CImage'))
        self.assertEqual('strong', rings.strength(self.graph, 'CMap', 'CFont'))     # the font's link, the other way
        self.assertEqual('uses', rings.strength(self.graph, 'CImage', 'CFont'))
        self.assertEqual('body', rings.strength(self.graph, 'CMap', 'CGlyph'))
        self.assertIsNone(rings.strength(self.graph, 'CCel', 'CGlyph'))

    def test_not_through_hubs(self):
        first, second = rings.rings(self.graph, 'CImage', rings.STRONG, hubs=frozenset({'CMap'}))
        self.assertEqual({'CMap', 'CCel'}, first)
        self.assertEqual(set(), second)                   # CChars and CFont only through CMap
        first, second = rings.rings(self.graph, 'CImage', rings.STRONG)
        self.assertEqual({'CChars', 'CFont'}, second)     # not CGlyph: only CMap's body names it

    def test_measures(self):
        first, second = rings.rings(self.graph, 'CCel', rings.INTERFACE)
        self.assertEqual({'CChars', 'CFont'}, second)
        globals_ = {'files': {'CFont': 7, 'CChars': 2}, 'pagerank': rings.pagerank(self.graph)}
        scores = rings.measure_scores(self.graph, 'CCel', first, second, globals_)
        self.assertEqual({'CFont': 2, 'CChars': 1}, scores['shared'])         # CMap and CImage; CMap
        self.assertEqual({'CFont': 0, 'CChars': 0}, scores['folder'])
        self.assertEqual(['CFont'], rings.pick(scores['files'], 1))
        self.assertGreater(scores['adamic-adar']['CFont'], scores['adamic-adar']['CChars'])
        self.assertAlmostEqual(1.0, sum(rings.pagerank(self.graph).values()))

    def test_everyday(self):
        self.assertEqual({'CChars': 'text'}, rings.everyday(self.graph))
        graph = rings.read_relations(['class\tSInt32Vec2\tCommonLibraries/Libraries/BaseLib/Int32Vec2.h\t5\t0\n',
                                      'class\tCArrayInt\tCommonLibraries/Libraries/BaseLib/ArrayInt.h\t5\t0\n',
                                      'class\tCLineSegment\tCommonLibraries/Libraries/SupportLib/LineSegment.h\t5\t0\n',
                                      'class\tCArrayInt\tLogiCim/ArrayInt.h\t5\t0\n',
                                      'class\tCObject\tCommonLibraries/Libraries/StandardLib/Object.h\t5\t0\n',
                                      'class\tSFixed\tCommonLibraries/Libraries/BaseLib/FixedPoint.h\t50\t0\n'])
        self.assertEqual({'SInt32Vec2': 'geometric', 'CObject': 'objects', 'SFixed': 'numbers'},
                         rings.everyday(graph))   # not LogiCim's

    def test_counts_down(self):
        graph = rings.read_relations(['class\tCObject\tLib/Standard/Object.h\t5\t0\n',
                                      'class\tCPointer\tLib/Standard/PointerObject.h\t5\t0\n',
                                      'class\tCArrayObject\tLib/Standard/ArrayObject.h\t5\t0\n',
                                      'class\tCArrayInt\tLib/Base/ArrayInt.h\t5\t0\n',
                                      'class\tCSprite\tLib/Support/Sprite.h\t5\t0\n'])
        groups = {'CObject': 'objects', 'CPointer': 'objects', 'CArrayObject': 'collections',
                  'CArrayInt': 'collections'}
        self.assertTrue(rings.counts_down(graph, 'CSprite', 'CObject', groups))
        self.assertFalse(rings.counts_down(graph, 'CSprite', 'CSprite', groups))      # not everyday
        self.assertFalse(rings.counts_down(graph, 'CPointer', 'CObject', groups))     # its group
        self.assertFalse(rings.counts_down(graph, 'CArrayObject', 'CObject', groups)) # its folder
        self.assertFalse(rings.counts_down(graph, 'CArrayObject', 'CArrayInt', groups))   # its group
        self.assertTrue(rings.counts_down(graph, 'CObject', 'CArrayInt', groups))

    def test_importance(self):
        first, second = rings.rings(self.graph, 'CCel')
        globals_ = {'everyday': rings.everyday(self.graph)}
        paths = rings.importance_paths(self.graph, 'CCel', first, 'CFont', globals_)
        # Each times its ring 1 class's share of links among the centre and its ring 1 (CCel's: CMap, CImage).
        self.assertAlmostEqual(2 / 5 / math.log(5), paths['CMap'])        # strong both ways: CMap holds the cel,
        self.assertAlmostEqual(2 / 3 * 0.5 / math.log(3), paths['CImage'])    # and the font overrides it; it uses
        self.assertAlmostEqual(sum(paths.values()), rings.importance(self.graph, 'CCel', first, 'CFont', globals_))
        first, second = rings.rings(self.graph, 'CImage')
        self.assertAlmostEqual(0.1 * (3 / 5 / math.log(5) + 2 / 4 * 0.5 / math.log(4)),
                               rings.importance(self.graph, 'CImage', first, 'CChars', globals_))   # everyday, x0.1
        paths = rings.importance_paths(self.graph, 'CImage', first, 'CChars', {'everyday': {'CFont': 'collections',
                                                                                         'CMap': 'collections'}})
        self.assertAlmostEqual(0.1 * 2 / 4 * 0.5 / math.log(4), paths['CFont'])   # an everyday class on the way,
        self.assertAlmostEqual(3 / 5 / math.log(5), paths['CMap'])        # x0.1, but not one in the centre's folder

    def test_importance_hubs(self):
        first, second = rings.rings(self.graph, 'CCel')
        hub = rings.HUB
        rings.HUB = 2                                                     # CImage, linked to by 3, is a hub
        try:
            paths = rings.importance_paths(self.graph, 'CCel', first, 'CFont', {})
        finally:
            rings.HUB = hub
        self.assertAlmostEqual(2 / 3 * 2 / 3 * 0.5 / math.log(3), paths['CImage'])
        self.assertAlmostEqual(2 / 5 / math.log(5), paths['CMap'])        # CMap, linked to by 1, isn't

    def test_importance_world(self):
        # A ring 1 class linked mostly outside the centre's world counts less: five more classes beside CMap take its
        # share among CCel and its ring 1 from 2 / 5 to 2 / 10.
        relations = RELATIONS + ['link\tCMap\tCOther{}\tvalue\t1\n'.format(i) for i in range(5)] + \
            ['class\tCOther{}\tElse/Other.h\t5\t0\n'.format(i) for i in range(5)]
        graph = rings.read_relations(relations)
        first, second = rings.rings(graph, 'CCel')
        self.assertAlmostEqual(2 / 10 / math.log(10), rings.importance_paths(graph, 'CCel', first, 'CFont', {})['CMap'])

    def test_neighbours_kept(self):
        self.assertIs(self.graph.neighbours('CMap'), self.graph.neighbours('CMap'))
        self.assertEqual({'CImage', 'CChars'}, self.graph.neighbours('CMap', {'value'}))

    def test_side(self):
        groups = rings.everyday(self.graph)
        self.assertEqual((['CMap', 'CCel'], set(), ['CFont']), rings.side(self.graph, 'CImage', 'in', groups, 2))
        shown, common, hidden = rings.side(self.graph, 'CMap', 'out', groups)
        self.assertEqual(['CImage', 'CCel', 'CGlyph'], shown)         # value, contains, body
        self.assertEqual({'CChars'}, common)                          # everyday, from outside its folder
        self.assertEqual([], hidden)
        self.assertEqual(['CGlyph', 'CMap', 'CImage'], rings.side(self.graph, 'CFont', 'out', groups)[0])
        # Of two pointers to CImage, the one with more of its links among CImage and its ring 1 first.
        relations = RELATIONS + ['class\tCTile\tLib/Tile.h\t5\t0\n', 'link\tCTile\tCImage\tpointer\t1\n'] + \
            ['class\tCOther{}\tElse/Other.h\t5\t0\n'.format(i) for i in range(3)] + \
            ['link\tCTile\tCOther{}\tvalue\t1\n'.format(i) for i in range(3)]
        graph = rings.read_relations(relations)
        self.assertEqual(['CMap', 'CCel', 'CTile', 'CFont'], rings.side(graph, 'CImage', 'in', {})[0])

    def test_pick_ties_by_name(self):
        self.assertEqual(['A', 'B'], rings.pick({'C': 1, 'B': 2, 'A': 2}, 2))

    def test_percentile(self):
        self.assertEqual(3, rings.percentile([5, 1, 3, 2, 4], 0.5))
        self.assertEqual(0, rings.percentile([], 0.5))


if __name__ == '__main__':
    unittest.main()
