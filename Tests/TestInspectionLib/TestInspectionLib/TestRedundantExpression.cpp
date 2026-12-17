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
// An || with the same operand each side is reported; the NaN test f != f
// and two different operands aren't.
//
//////////////////////////////////////////////////////////////////////////
void TestRedundantExpressionFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "RedundantExpression");
	cText.AddWritten("Output/RedundantExpression/A.cpp", "\
bool Test(bool bA, bool bB, float f)\n\
{\n\
	if (bA || bA)\n\
	{\n\
		return true;\n\
	}\n\
	if (f != f)\n\
	{\n\
		return false;\n\
	}\n\
	return bA && bB;\n\
}\n");

	AssertString("\
Output/RedundantExpression/A.cpp:3:2: note: [RedundantExpression] bA || bA has the same operand each side of its ||, so is always one value.  Write the other operand meant, or the value.\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  RedundantExpression (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestRedundantExpression(void)
{
	BeginTests();

	TestRedundantExpressionFound();

	TestStatistics();
}

