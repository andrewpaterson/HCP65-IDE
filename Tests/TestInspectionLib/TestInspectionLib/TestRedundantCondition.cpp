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
// An else if repeating its chain's if, and an if straight inside an if of
// the same condition, are reported; a test after a call isn't.
//
//////////////////////////////////////////////////////////////////////////
void TestRedundantConditionFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "RedundantCondition");
	cText.AddWritten("Output/RedundantCondition/A.cpp", "\
int Next(void);\n\
int Pick(int i)\n\
{\n\
	if (i == 1)\n\
	{\n\
		return 1;\n\
	}\n\
	else if (i == 2)\n\
	{\n\
		return 2;\n\
	}\n\
	else if (i == 1)\n\
	{\n\
		return 3;\n\
	}\n\
	if (i > 4)\n\
	{\n\
		if (i > 4)\n\
		{\n\
			return 4;\n\
		}\n\
	}\n\
	if (Next() > 4)\n\
	{\n\
		if (Next() > 4)\n\
		{\n\
			return 5;\n\
		}\n\
	}\n\
	return 0;\n\
}\n");

	AssertString("\
Output/RedundantCondition/A.cpp:4:2: note: [RedundantCondition] This chain's else if (i == 1) tests what an if before it in the chain tested: it is never true there.  Test what was meant.\n\
Output/RedundantCondition/A.cpp:18:3: note: [RedundantCondition] This if tests what the if round it tested: it is always true here.  Drop the test.\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
  RedundantCondition (review): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestRedundantCondition(void)
{
	BeginTests();

	TestRedundantConditionFound();

	TestStatistics();
}

