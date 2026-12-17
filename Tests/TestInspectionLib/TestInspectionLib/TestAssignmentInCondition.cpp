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
// An if whose condition assigns is reported; an assignment inside the
// condition's own parentheses, the idiom, isn't.
//
//////////////////////////////////////////////////////////////////////////
void TestAssignmentInConditionFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "AssignmentInCondition");
	cText.AddWritten("Output/AssignmentInCondition/A.cpp", "\
int Count(int i, int j)\n\
{\n\
	if (i = j)\n\
	{\n\
		return 1;\n\
	}\n\
	while ((i = j) != 0)\n\
	{\n\
		j--;\n\
	}\n\
	return 0;\n\
}\n");

	AssertString("\
Output/AssignmentInCondition/A.cpp:3:2: note: [AssignmentInCondition] This if's condition assigns (=), where == compares.  Write ==, or assign before the if.\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  AssignmentInCondition (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestAssignmentInCondition(void)
{
	BeginTests();

	TestAssignmentInConditionFound();

	TestStatistics();
}

