#!/usr/bin/env python3
"""Tests rings.py's rules on a small graph: python3 test_rings.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rings  # noqa: E402

# A map holding images and cels; the cel and the font use the image; a hub (CChars) every one uses; a test's class.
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
""".splitlines(True)


class TestRings(unittest.TestCase):
    def setUp(self):
        self.graph = rings.read_relations(RELATIONS)

    def test_tests_left_out(self):
        self.assertNotIn('CTestMap', self.graph.files)
        self.assertNotIn('CTestMap', self.graph.neighbours('CMap'))

    def test_rings(self):
        first, second = rings.rings(self.graph, 'CMap')
        self.assertEqual({'CImage', 'CCel', 'CChars'}, first)
        self.assertEqual({'CFont', 'CGlyph'}, second)

    def test_structural_rings(self):
        first, second = rings.rings(self.graph, 'CMap', rings.STRUCTURAL)
        self.assertEqual({'CImage', 'CCel', 'CChars'}, first)
        self.assertEqual({'CFont', 'CGlyph'}, second)     # CFont through CChars, not through its uses of CImage
        first, second = rings.rings(self.graph, 'CMap', {'value'})
        self.assertEqual({'CImage', 'CChars'}, first)

    def test_not_through_hubs(self):
        first, second = rings.rings(self.graph, 'CMap', hubs=frozenset({'CChars'}))
        self.assertEqual({'CFont'}, second)               # only through CImage

    def test_measures(self):
        first, second = rings.rings(self.graph, 'CMap')
        globals_ = {'files': {'CFont': 7, 'CGlyph': 2}, 'pagerank': rings.pagerank(self.graph)}
        scores = rings.measure_scores(self.graph, 'CMap', first, second, globals_)
        self.assertEqual({'CFont': 2, 'CGlyph': 1}, scores['shared'])         # CImage and CChars; CChars
        self.assertEqual({'CFont': 0, 'CGlyph': 0}, scores['folder'])
        self.assertEqual(['CFont'], rings.pick(scores['files'], 1))
        self.assertGreater(scores['adamic-adar']['CFont'], scores['adamic-adar']['CGlyph'])
        self.assertAlmostEqual(1.0, sum(rings.pagerank(self.graph).values()))

    def test_pick_ties_by_name(self):
        self.assertEqual(['A', 'B'], rings.pick({'C': 1, 'B': 2, 'A': 2}, 2))

    def test_percentile(self):
        self.assertEqual(3, rings.percentile([5, 1, 3, 2, 4], 0.5))
        self.assertEqual(0, rings.percentile([], 0.5))


if __name__ == '__main__':
    unittest.main()
