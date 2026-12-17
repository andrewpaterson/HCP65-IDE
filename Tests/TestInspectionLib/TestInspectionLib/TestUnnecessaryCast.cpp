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
// A cast to bool of a comparison and the same cast twice are reported; a
// cast to bool of an int, and two different casts, aren't.
//
//////////////////////////////////////////////////////////////////////////
void TestUnnecessaryCastFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "UnnecessaryCast");
	cText.AddWritten("Output/UnnecessaryCast/A.cpp", "\
bool Test(int i, long l)\n\
{\n\
	bool	b;\n\
\n\
	b = (bool)(i == 3);\n\
	b = (bool)i;\n\
	i = (int)(int)l;\n\
	i = (int)(short)l;\n\
	return b;\n\
}\n");

	AssertString("\
Output/UnnecessaryCast/A.cpp:5:2: note: [UnnecessaryCast] This casts to bool a comparison or a logical expression, which is a bool already.  Drop the cast.\n\
Output/UnnecessaryCast/A.cpp:7:2: note: [UnnecessaryCast] This casts to int what a cast to it straight after already made one.  Drop one cast.\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
  UnnecessaryCast (review): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUnnecessaryCast(void)
{
	BeginTests();

	TestUnnecessaryCastFound();

	TestStatistics();
}

