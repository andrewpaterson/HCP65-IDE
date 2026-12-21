/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TestInspectionLib

Codaphela TestInspectionLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TestInspectionLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TestInspectionLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A Ptr, a Weak and an object (a CObject, a collection) held by a class
// or struct that isn't an object are reported; held by an object they are
// not, nor a pointer to an object, nor an int.
//
//////////////////////////////////////////////////////////////////////////
void TestObjectRulesFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "ObjectRules");
	cText.AddWritten("Output/ObjectRules/A.cpp", "\
template<class M> class Ptr {};\n\
template<class M> class Weak {};\n\
class CEmbeddedObject {};\n\
class CBaseObject : public CEmbeddedObject {};\n\
class CObject : public CBaseObject {};\n\
class CArrayObject : public CBaseObject {};\n\
class CThing : public CObject\n\
{\n\
public:\n\
	Ptr<CThing>		mpGood;\n\
	CArrayObject	maGood;\n\
};\n\
class CPlain\n\
{\n\
public:\n\
	Ptr<CThing>		mpBad;\n\
	Weak<CThing>	mwBad;\n\
	CArrayObject	maBad;\n\
	CThing			mcBad;\n\
	CThing*			mpcFine;\n\
	int				miFine;\n\
};\n\
struct SStops\n\
{\n\
	Ptr<CThing>	pFirst;\n\
};\n");

	AssertString("\
Output/ObjectRules/A.cpp:16:15: warning: [ObjectRules] CPlain::mpBad holds a Ptr in CPlain, which isn't an object (no CObject or collection is its base): the object system sees a Ptr only in an object's Class(), so it records no heap from on what this one points at, which may be freed while it is held.  Make CPlain an object (OPMalloc'd or OTMalloc'd, its Ptrs in Class()), or hold a plain pointer.\n\
Output/ObjectRules/A.cpp:17:15: warning: [ObjectRules] CPlain::mwBad holds a Weak in CPlain, which isn't an object (no CObject or collection is its base): the object system sees a Ptr only in an object's Class(), so it records no heap from on what this one points at, which may be freed while it is held.  Make CPlain an object (OPMalloc'd or OTMalloc'd, its Ptrs in Class()), or hold a plain pointer.\n\
Output/ObjectRules/A.cpp:18:15: warning: [ObjectRules] CPlain::maBad holds an object in CPlain, which isn't an object (no CObject or collection is its base): the object system knows an object only in its heap or embedded in another, so nothing reaches this one from the root, and what its Ptrs point at may be freed under it.  Make CPlain an object (OPMalloc'd or OTMalloc'd, its Ptrs in Class()), or hold a plain pointer.\n\
Output/ObjectRules/A.cpp:19:11: warning: [ObjectRules] CPlain::mcBad holds an object in CPlain, which isn't an object (no CObject or collection is its base): the object system knows an object only in its heap or embedded in another, so nothing reaches this one from the root, and what its Ptrs point at may be freed under it.  Make CPlain an object (OPMalloc'd or OTMalloc'd, its Ptrs in Class()), or hold a plain pointer.\n\
Output/ObjectRules/A.cpp:25:14: warning: [ObjectRules] SStops::pFirst holds a Ptr in SStops, which isn't an object (no CObject or collection is its base): the object system sees a Ptr only in an object's Class(), so it records no heap from on what this one points at, which may be freed while it is held.  Make SStops an object (OPMalloc'd or OTMalloc'd, its Ptrs in Class()), or hold a plain pointer.\n\
Analysed 1 files: 5 warnings, 0 for review, 0 suppressed.\n\
  ObjectRules (warning): 5\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestObjectRules(void)
{
	BeginTests();

	TestObjectRulesFound();

	TestStatistics();
}

