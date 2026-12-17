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
// memset given its pointer's sizeof is reported; an array's sizeof and
// sizeof(*p) aren't.
//
//////////////////////////////////////////////////////////////////////////
void TestSizeofPointerFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "SizeofPointer");
	cText.AddWritten("Output/SizeofPointer/A.cpp", "\
void* memset(void* pv, int i, unsigned long ul);\n\
struct SPoint { int x; int y; };\n\
void Clear(SPoint* psPoint)\n\
{\n\
	SPoint	asPoints[2];\n\
\n\
	memset(psPoint, 0, sizeof(psPoint));\n\
	memset(asPoints, 0, sizeof(asPoints));\n\
	memset(psPoint, 0, sizeof(*psPoint));\n\
}\n");

	AssertString("\
Output/SizeofPointer/A.cpp:7:2: note: [SizeofPointer] sizeof(psPoint) is the pointer's size, not what it points at.  Write sizeof(*psPoint) or the count's size.\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  SizeofPointer (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSizeofPointer(void)
{
	BeginTests();

	TestSizeofPointerFound();

	TestStatistics();
}

