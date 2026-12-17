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
// A field assigned to itself is reported; a copy from another and an
// assignment of an expression aren't.
//
//////////////////////////////////////////////////////////////////////////
void TestSelfAssignmentFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "SelfAssignment");
	cText.AddWritten("Output/SelfAssignment/A.cpp", "\
struct SVec { int x; int w; };\n\
void Copy(SVec* psDest, SVec* psSource)\n\
{\n\
	psDest->x = psSource->x;\n\
	psDest->w = psDest->w;\n\
	psDest->x = psDest->x + 1;\n\
}\n");

	AssertString("\
Output/SelfAssignment/A.cpp:5:2: note: [SelfAssignment] psDest->w is assigned to itself.  Assign what was meant, or delete the statement.\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  SelfAssignment (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSelfAssignment(void)
{
	BeginTests();

	TestSelfAssignmentFound();

	TestStatistics();
}

