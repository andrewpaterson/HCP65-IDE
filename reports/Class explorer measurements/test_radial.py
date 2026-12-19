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


if __name__ == '__main__':
    unittest.main()
