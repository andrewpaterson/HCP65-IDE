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
// A comparison and a local alone as statements are reported; declarations,
// assignments, a step and a call aren't.
//
//////////////////////////////////////////////////////////////////////////
void TestNoEffectStatementFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "NoEffectStatement");
	cText.AddWritten("Output/NoEffectStatement/A.cpp", "\
int giCount;\n\
void Step(int i)\n\
{\n\
	int		j;\n\
	int*	pi;\n\
\n\
	j = 0;\n\
	i == j;\n\
	i;\n\
	pi = &j;\n\
	giCount++;\n\
	*pi = i + j;\n\
}\n");

	AssertString("\
Output/NoEffectStatement/A.cpp:8:2: note: [NoEffectStatement] This statement does nothing: i == j;  Assign, call or delete it.\n\
Output/NoEffectStatement/A.cpp:9:2: note: [NoEffectStatement] This statement does nothing: i;  Assign, call or delete it.\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
  NoEffectStatement (review): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNoEffectStatement(void)
{
	BeginTests();

	TestNoEffectStatementFound();

	TestStatistics();
}

