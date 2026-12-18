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
#include "CppCompiler65Lib/CPPTargetW65C816.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A file checked for the W65C816, whose int is 16 bits: the compiler's
// width warnings in it, each where the compiler gives it (a constant that
// doesn't fit and a shift by the width).  Checked for the host, whose int
// is 32 bits, it has none.
//
//////////////////////////////////////////////////////////////////////////
void TestIntegerWidthFound(void)
{
	CIndexedText		cText;
	CCPPTargetW65C816	cTarget;
	CChars				sz;
	const char*			szSource;

	szSource = "\
int Shifted(int i)\n\
{\n\
	int	iBig;\n\
\n\
	iBig = 70000;\n\
	return (i >> 16) + iBig;\n\
}\n";

	cText.Init(NULL, "IntegerWidth");
	cText.mpcTarget = &cTarget;
	cText.AddWritten("Output/IntegerWidth/A.cpp", szSource);
	AssertString("\
Output/IntegerWidth/A.cpp:5:9: note: [IntegerWidth] Integer conversion overflow: the constant 70000 doesn't fit the 16 bit type it is converted to and is truncated.\n\
Output/IntegerWidth/A.cpp:6:10: note: [IntegerWidth] Shift count 16 is not less than the 16 bit width of the value shifted, so the result is undefined.  Convert the operand first to shift in a wider type.\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
  IntegerWidth (review): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();

	cText.Init(NULL, "IntegerWidth");
	cText.AddWritten("Output/IntegerWidth/A.cpp", szSource);
	AssertString("\
Analysed 1 files: 0 warnings, 0 for review, 0 suppressed.\n\
  IntegerWidth (review): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A warning in a macro's body is where the macro was used, each use its
// own: a body in a header is indexed once, by the first unit to include
// it, but each use is the using unit's (CIntegerWidth::CheckUnit).
//
//////////////////////////////////////////////////////////////////////////
void TestIntegerWidthMacro(void)
{
	CIndexedText		cText;
	CCPPTargetW65C816	cTarget;
	CChars				sz;

	cText.Init(NULL, "IntegerWidth");
	cText.mpcTarget = &cTarget;
	cText.AddWritten("Output/IntegerWidth/A.cpp", "\
#define HIGH_WORD(x)	((x) >> 16)\n\
\n\
int High(int i)\n\
{\n\
	return HIGH_WORD(i);\n\
}\n\
\n\
int Higher(int i)\n\
{\n\
	return 1 + HIGH_WORD(i);\n\
}\n");
	AssertString("\
Output/IntegerWidth/A.cpp:5:9: note: [IntegerWidth] Shift count 16 is not less than the 16 bit width of the value shifted, so the result is undefined.  Convert the operand first to shift in a wider type. (in HIGH_WORD)\n\
Output/IntegerWidth/A.cpp:10:13: note: [IntegerWidth] Shift count 16 is not less than the 16 bit width of the value shifted, so the result is undefined.  Convert the operand first to shift in a wider type. (in HIGH_WORD)\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
  IntegerWidth (review): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIntegerWidth(void)
{
	BeginTests();

	TestIntegerWidthFound();
	TestIntegerWidthMacro();

	TestStatistics();
}
