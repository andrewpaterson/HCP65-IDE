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
// A memset whose size is 0 is reported; one with its value 0 isn't.
//
//////////////////////////////////////////////////////////////////////////
void TestSuspiciousMemsetFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "SuspiciousMemset");
	cText.AddWritten("Output/SuspiciousMemset/A.cpp", "\
void* memset(void* pv, int i, unsigned long ul);\n\
void Clear(char* sz, int iLength)\n\
{\n\
	memset(sz, iLength, 0);\n\
	memset(sz, 0, iLength);\n\
}\n");

	AssertString("\
Output/SuspiciousMemset/A.cpp:4:2: note: [SuspiciousMemset] This memset's value and size look swapped: it is memset(destination, value, size), and a size of 0 sets nothing.\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  SuspiciousMemset (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSuspiciousMemset(void)
{
	BeginTests();

	TestSuspiciousMemsetFound();

	TestStatistics();
}

