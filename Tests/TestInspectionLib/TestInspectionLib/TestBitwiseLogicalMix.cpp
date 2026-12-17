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
// A & with == after it and no parentheses is reported; one in parentheses,
// and an address taken after a cast, aren't.
//
//////////////////////////////////////////////////////////////////////////
void TestBitwiseLogicalMixFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "BitwiseLogicalMix");
	cText.AddWritten("Output/BitwiseLogicalMix/A.cpp", "\
int Flags(int i, int j)\n\
{\n\
	int*	pi;\n\
\n\
	if (i & 4 == 4)\n\
	{\n\
		return 1;\n\
	}\n\
	if ((i & 4) == 4)\n\
	{\n\
		return 2;\n\
	}\n\
	pi = (int*)&j;\n\
	return (pi == &j) ? 3 : 0;\n\
}\n");

	AssertString("\
Output/BitwiseLogicalMix/A.cpp:5:2: note: [BitwiseLogicalMix] The == is worked out before the & (it binds tighter), so this compares, then masks the result.  Put the & in parentheses: (a & b) == c.\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  BitwiseLogicalMix (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestBitwiseLogicalMix(void)
{
	BeginTests();

	TestBitwiseLogicalMixFound();

	TestStatistics();
}

