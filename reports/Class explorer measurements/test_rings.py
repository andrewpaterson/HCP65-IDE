#!/usr/bin/env python3
"""Tests rings.py's rules on a small graph: python3 test_rings.py"""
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

    def test_pick_ties_by_name(self):
        self.assertEqual(['A', 'B'], rings.pick({'C': 1, 'B': 2, 'A': 2}, 2))

    def test_percentile(self):
        self.assertEqual(3, rings.percentile([5, 1, 3, 2, 4], 0.5))
        self.assertEqual(0, rings.percentile([], 0.5))


if __name__ == '__main__':
    unittest.main()
