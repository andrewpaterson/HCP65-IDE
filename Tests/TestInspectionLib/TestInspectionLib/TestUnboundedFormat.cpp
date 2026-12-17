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
// strcpy of a parameter and sprintf with %s are reported; strcpy of a
// literal and sprintf of a number alone aren't.
//
//////////////////////////////////////////////////////////////////////////
void TestUnboundedFormatFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "UnboundedFormat");
	cText.AddWritten("Output/UnboundedFormat/A.cpp", "\
char* strcpy(char* szDest, const char* szSource);\n\
int sprintf(char* szDest, const char* szFormat, ...);\n\
void Name(char* szDest, const char* szName, int i)\n\
{\n\
	strcpy(szDest, szName);\n\
	strcpy(szDest, \"Fixed\");\n\
	sprintf(szDest, \"%i\", i);\n\
	sprintf(szDest, \"%s\", szName);\n\
}\n");

	AssertString("\
Output/UnboundedFormat/A.cpp:5:2: note: [UnboundedFormat] strcpy writes with no bound on its destination's size: a longer text overruns it.  Use StrCpySafe, or a CChars.\n\
Output/UnboundedFormat/A.cpp:8:2: note: [UnboundedFormat] sprintf writes with no bound on its destination's size: a longer text overruns it.  Use snprintf with the buffer's size, or a CChars.\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
  UnboundedFormat (review): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUnboundedFormat(void)
{
	BeginTests();

	TestUnboundedFormatFound();

	TestStatistics();
}

