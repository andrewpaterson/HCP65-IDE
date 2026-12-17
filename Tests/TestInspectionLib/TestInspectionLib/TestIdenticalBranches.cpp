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
// An if whose branch and else are the same is reported; one whose branches
// differ isn't.
//
//////////////////////////////////////////////////////////////////////////
void TestIdenticalBranchesFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "IdenticalBranches");
	cText.AddWritten("Output/IdenticalBranches/A.cpp", "\
int Pick(bool b, int i)\n\
{\n\
	if (b)\n\
	{\n\
		i++;\n\
	}\n\
	else\n\
	{\n\
		i++;\n\
	}\n\
	if (b)\n\
	{\n\
		i--;\n\
	}\n\
	else\n\
	{\n\
		i++;\n\
	}\n\
	return i;\n\
}\n");

	AssertString("\
Output/IdenticalBranches/A.cpp:3:2: note: [IdenticalBranches] This if's branch and its else do the same.  Keep one without the if, or make the branch that was meant to differ do so.\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  IdenticalBranches (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIdenticalBranches(void)
{
	BeginTests();

	TestIdenticalBranchesFound();

	TestStatistics();
}

