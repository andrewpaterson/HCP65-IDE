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
// A pointer tested for NULL after a statement used it is reported; one
// tested before, one assigned between, one passed to a call in a
// condition, and one a test sets to NULL (SafeKill's expansion), aren't.
//
//////////////////////////////////////////////////////////////////////////
void TestCheckAfterUseFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "CheckAfterUse");
	cText.AddWritten("Output/CheckAfterUse/A.cpp", "\
struct SNode { int i; SNode* psNext; };\n\
int Use(SNode* psNode);\n\
int Count(SNode* psNode, SNode* psOther)\n\
{\n\
	int	i;\n\
\n\
	i = psNode->i;\n\
	if (psNode == NULL)\n\
	{\n\
		return 0;\n\
	}\n\
	if (psOther)\n\
	{\n\
		i += psOther->i;\n\
	}\n\
	i += psOther->i;\n\
	if (Use(psOther))\n\
	{\n\
		i++;\n\
	}\n\
	psOther = psOther->psNext;\n\
	if (!psOther)\n\
	{\n\
		return i;\n\
	}\n\
	i += psOther->i;\n\
	if (psOther)\n\
	{\n\
		psOther = NULL;\n\
	}\n\
	return i;\n\
}\n");

	AssertString("\
Output/CheckAfterUse/A.cpp:8:2: note: [CheckAfterUse] psNode is tested for NULL here after line 7 used it (->) without a test: the test is too late, or isn't needed.  Test it before its first use, or drop the test.\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  CheckAfterUse (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCheckAfterUse(void)
{
	BeginTests();

	TestCheckAfterUseFound();

	TestStatistics();
}

