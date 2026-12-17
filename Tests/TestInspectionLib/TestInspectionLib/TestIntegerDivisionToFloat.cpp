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
// Two integers divided into a float, and cast to one after, are reported;
// one operand cast first, and an integer target, aren't.
//
//////////////////////////////////////////////////////////////////////////
void TestIntegerDivisionToFloatFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "IntegerDivisionToFloat");
	cText.AddWritten("Output/IntegerDivisionToFloat/A.cpp", "\
float Ratio(int iA, int iB)\n\
{\n\
	float	fRatio;\n\
	int		iRatio;\n\
\n\
	fRatio = iA / iB;\n\
	fRatio = (float)(iA / iB);\n\
	fRatio = (float)iA / iB;\n\
	iRatio = iA / iB;\n\
	return fRatio + iRatio;\n\
}\n");

	AssertString("\
Output/IntegerDivisionToFloat/A.cpp:6:2: note: [IntegerDivisionToFloat] This divides two integers and puts the result in a float: the fraction is dropped first.  Cast an operand to the float's type.\n\
Output/IntegerDivisionToFloat/A.cpp:7:2: note: [IntegerDivisionToFloat] This divides two integers, then casts the result to a float: the fraction is dropped first.  Cast an operand instead.\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
  IntegerDivisionToFloat (review): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIntegerDivisionToFloat(void)
{
	BeginTests();

	TestIntegerDivisionToFloatFound();

	TestStatistics();
}

