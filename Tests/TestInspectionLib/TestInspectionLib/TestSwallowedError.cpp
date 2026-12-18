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
// A failed call returning true where its other failures return false.
//
//////////////////////////////////////////////////////////////////////////
void TestSwallowedErrorFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "SwallowedError");
	cText.AddWritten("Output/SwallowedError/A.cpp", "\
bool Open(int i);\n\
bool Read(int i);\n\
bool Clip(int i);\n\
void Log(int i);\n\
\n\
bool A(int i)\n\
{\n\
	if (!Read(i))\n\
	{\n\
		return false;\n\
	}\n\
	return true;\n\
}\n\
\n\
bool B(int i)\n\
{\n\
	if (!Read(i))\n\
		return false;\n\
	return Open(i);\n\
}\n\
\n\
bool C(int i)\n\
{\n\
	if (!Read(i))\n\
	{\n\
		Log(i);\n\
		return false;\n\
	}\n\
	return true;\n\
}\n\
\n\
bool D(int i)\n\
{\n\
	if (!Read(i))\n\
	{\n\
		return true;\n\
	}\n\
	return Open(i);\n\
}\n\
\n\
bool E(int i)\n\
{\n\
	if (!Read(i + 1))\n\
		return false;\n\
	return true;\n\
}\n");
	AssertString("\
Output/SwallowedError/A.cpp:34:2: note: [SwallowedError] A failed call of Read returns true here, where 4 of its 5 failures that return a bool return false: this function's caller is told it worked.  Return false, or say why this failure doesn't matter.\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  SwallowedError (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A question's failures (Clip: none return false; Read: tested both ways); a call whose failures
// return false too seldom for a rule (Open: 3 false, 1 true).
//
//////////////////////////////////////////////////////////////////////////
void TestSwallowedErrorNotFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "SwallowedError");
	cText.AddWritten("Output/SwallowedError/A.cpp", "\
bool Open(int i);\n\
bool Read(int i);\n\
bool Clip(int i);\n\
void Log(int i);\n\
\n\
bool A(int i)\n\
{\n\
	if (!Clip(i))\n\
	{\n\
		return true;\n\
	}\n\
	return Open(i);\n\
}\n\
\n\
bool B(int i)\n\
{\n\
	if (!Clip(i))\n\
		return true;\n\
	if (!Open(i))\n\
		return false;\n\
	return true;\n\
}\n\
\n\
bool C(int i)\n\
{\n\
	if (!Clip(i))\n\
	{\n\
		Log(i);\n\
		return true;\n\
	}\n\
	if (!Open(i))\n\
	{\n\
		return false;\n\
	}\n\
	return true;\n\
}\n\
\n\
bool Q(int i)\n\
{\n\
	if (!Read(i))\n\
		return false;\n\
	if (!Read(i + 1))\n\
		return false;\n\
	if (!Read(i + 2))\n\
		return false;\n\
	if (Read(i + 3))\n\
		Log(i);\n\
	if (Read(i + 4))\n\
		Log(i);\n\
	if (!Read(i + 5))\n\
		return true;\n\
	return true;\n\
}\n\
\n\
bool D(int i)\n\
{\n\
	if (!Open(i))\n\
	{\n\
		return false;\n\
	}\n\
	if (!Open(i + 1))\n\
	{\n\
		return true;\n\
	}\n\
	return true;\n\
}\n");
	AssertString("\
Analysed 1 files: 0 warnings, 0 for review, 0 suppressed.\n\
  SwallowedError (review): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSwallowedError(void)
{
	BeginTests();

	TestSwallowedErrorFound();
	TestSwallowedErrorNotFound();

	TestStatistics();
}
