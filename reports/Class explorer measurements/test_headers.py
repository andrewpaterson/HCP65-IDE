#!/usr/bin/env python3
"""Tests headers.py's readers on a small header and source: python3 test_headers.py"""
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import headers  # noqa: E402

# A map deriving from a base map, holding a viewport by pointer, a size by value and cels in a typedef'd collection.
HEADER = """#include "BaseMap.h"
typedef CArrayTemplatePtr<CCel> CArrayCels;
class CSpriteMap : public CBaseMap
{
CONSTRUCTABLE(CSpriteMap);
protected:
    CImage*     mpViewport;   // what it draws into
    SInt32Vec2  msSize;
    CArrayCels  macCels;
    static int  siCount;
public:
    void        Init(CImage* pcViewport);
    void        Free(void);
    CSubImage*  FindSubImage(int i) { return NULL; }
    void        SetViewport(CImage* pcViewport);
    bool        BlitClipped(CImage* pcDest, CSubImage* pcSub);
};
"""

BASE = """class CBaseMap
{
public:
    virtual void SetViewport(CImage* pcViewport) = 0;
    virtual bool BlitClipped(CImage* pcDest, CSubImage* pcSub);
            void Draw(void);
    virtual     ~CBaseMap();
};
"""

SOURCE = """void CSpriteMap::Init(CImage* pcViewport)
{
    CSubImage   cSub;
    mpViewport = pcViewport;
}

bool CSpriteMap::BlitClipped(CImage* pcDest, CSubImage* pcSub)
{
    CSubImage   cClipped;
    CSubImage   cOther;  /* "CSubImage" in a string isn't a naming */
    return true;
}
"""


class Test(unittest.TestCase):
    def setUp(self):
        self.folder = tempfile.TemporaryDirectory()
        self.header = self.write('SpriteMap.h', HEADER)
        self.base = self.write('BaseMap.h', BASE)
        self.source = self.write('SpriteMap.cpp', SOURCE)

    def tearDown(self):
        self.folder.cleanup()

    def write(self, name, text):
        path = os.path.join(self.folder.name, name)
        with open(path, 'w', encoding='utf-8') as file:
            file.write(text)
        return path

    def test_fields(self):
        # Its own fields, not the static one, nor functions, nor the macro.
        self.assertEqual([('CImage*', 'mpViewport'), ('SInt32Vec2', 'msSize'), ('CArrayCels', 'macCels')],
                         headers.fields(self.header, 'CSpriteMap'))
        self.assertEqual([], headers.fields(self.header, 'CMissing'))

    def test_typedefs(self):
        self.assertEqual({'CArrayCels': 'CArrayTemplatePtr<CCel>'}, headers.typedefs(self.header))

    def test_callers(self):
        # Bodies naming CSubImage, the most namings first; Init's parameter CImage isn't in a body.
        self.assertEqual([('BlitClipped()', 2), ('Init()', 1)],
                         headers.callers([self.source], 'CSpriteMap', 'CSubImage'))
        self.assertEqual([], headers.callers([self.source], 'CSpriteMap', 'CImage'))
        self.assertEqual([('BlitClipped()', 2)], headers.callers([self.source], 'CSpriteMap', 'CSubImage', most=1))

    def test_declarers(self):
        # Declarations naming CImage, the most first then by name; the comment's text isn't one.
        self.assertEqual([('BlitClipped()', 1), ('Init()', 1), ('SetViewport()', 1)],
                         headers.declarers(self.header, 'CSpriteMap', 'CImage'))
        self.assertEqual([('BlitClipped()', 1), ('FindSubImage()', 1)],
                         headers.declarers(self.header, 'CSpriteMap', 'CSubImage'))

    def test_declared_functions(self):
        # In order, the macro left out; only the virtual ones when asked.
        self.assertEqual(['Init', 'Free', 'FindSubImage', 'SetViewport', 'BlitClipped'],
                         headers.declared_functions(self.header, 'CSpriteMap'))
        self.assertEqual(['SetViewport', 'BlitClipped', '~CBaseMap'],
                         headers.declared_functions(self.base, 'CBaseMap', True))

    def test_overriders(self):
        # Its functions the ancestor declares virtual (not Draw, not the destructor), in its own order.
        self.assertEqual(['SetViewport()', 'BlitClipped()'],
                         headers.overriders(self.header, 'CSpriteMap', self.base, 'CBaseMap'))
        self.assertEqual(['SetViewport()'],
                         headers.overriders(self.header, 'CSpriteMap', self.base, 'CBaseMap', most=1))


if __name__ == '__main__':
    unittest.main()
