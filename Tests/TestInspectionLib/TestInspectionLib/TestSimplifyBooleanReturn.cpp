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
// An if returning true then false, or false then true through its else,
// is reported; one returning the same value both ways isn't.
//
//////////////////////////////////////////////////////////////////////////
void TestSimplifyBooleanReturnFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "SimplifyBooleanReturn");
	cText.AddWritten("Output/SimplifyBooleanReturn/A.cpp", "\
bool IsBig(int i)\n\
{\n\
	if (i > 10)\n\
	{\n\
		return true;\n\
	}\n\
	return false;\n\
}\n\
bool IsSmall(int i)\n\
{\n\
	if (i < 3)\n\
		return false;\n\
	else\n\
		return true;\n\
}\n\
bool IsOdd(int i)\n\
{\n\
	if (i & 1)\n\
	{\n\
		return true;\n\
	}\n\
	return true;\n\
}\n");

	AssertString("\
Output/SimplifyBooleanReturn/A.cpp:3:2: note: [SimplifyBooleanReturn] This if returns true and then false: return its condition instead.\n\
Output/SimplifyBooleanReturn/A.cpp:11:2: note: [SimplifyBooleanReturn] This if returns false and then true: return its condition negated instead.\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
  SimplifyBooleanReturn (review): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSimplifyBooleanReturn(void)
{
	BeginTests();

	TestSimplifyBooleanReturnFound();

	TestStatistics();
}

