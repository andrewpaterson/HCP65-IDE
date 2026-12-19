#!/usr/bin/env python3
"""Tests radial.py's rules that don't need a drawing: python3 test_radial.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import radial  # noqa: E402


class Test(unittest.TestCase):
    def test_more_fields(self):
        # How many, then the commonest types first (a tie by name), at most 3 of them.
        self.assertEqual('+4 more fields: 2 int, 1 bool, 1 lsize',
                         radial.more_fields([('int', 'a'), ('lsize', 'b'), ('int', 'c'), ('bool', 'd')]))
        self.assertEqual('+5 more fields: 2 int, 1 bool, 1 lsize, ...',
                         radial.more_fields([('int', 'a'), ('lsize', 'b'), ('int', 'c'), ('bool', 'd'),
                                             ('uint8*', 'e')]))

    def test_holds_pointers(self):
        # Pointers, Ptrs, BaseLib's pointer collections and StandardLib's object collections; not values.
        for named in ('CImage*', 'Ptr<CImage>', 'CArrayTemplatePtr<CCel>', 'CArray<CImage>', 'CSet<CImage>',
                      'CIndex<CImage>'):
            self.assertTrue(radial.holds_pointers(named), named)
        for named in ('CChannels', 'CArrayTemplate<SSprite>', 'SInt32Vec2'):
            self.assertFalse(radial.holds_pointers(named), named)

    def test_crosses(self):
        # A line through a box, one passing within the margin, one clear of it, and one stopping short of it.
        box = radial.Box('CBox', 2)
        box.x, box.y = 100.0, 50.0
        self.assertTrue(radial.crosses(0, 50, 200, 50, box))
        self.assertTrue(radial.crosses(0, 50 - box.h / 2 - 2, 200, 50 - box.h / 2 - 2, box))
        self.assertFalse(radial.crosses(0, 50 - box.h / 2 - 10, 200, 50 - box.h / 2 - 10, box))
        self.assertFalse(radial.crosses(0, 50, box.x - box.w / 2 - 10, 50, box))

    def test_lines_cross(self):
        # Crossing, apart, and touching at an end (lines from one box) aren't the same.
        self.assertTrue(radial.lines_cross((0, 0, 10, 10), (0, 10, 10, 0)))
        self.assertFalse(radial.lines_cross((0, 0, 10, 0), (0, 5, 10, 5)))
        self.assertFalse(radial.lines_cross((0, 0, 10, 10), (0, 0, 10, -10)))


if __name__ == '__main__':
    unittest.main()
