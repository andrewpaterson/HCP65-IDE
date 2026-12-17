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
// malloc(strlen(s)), strncpy given its destination's sizeof and new
// char[strlen(s)] are reported; malloc(strlen(s) + 1) isn't.
//
//////////////////////////////////////////////////////////////////////////
void TestTerminatorRoomFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "TerminatorRoom");
	cText.AddWritten("Output/TerminatorRoom/A.cpp", "\
void* malloc(unsigned long ul);\n\
unsigned long strlen(const char* sz);\n\
char* strncpy(char* szDest, const char* szSource, unsigned long ul);\n\
char* Copy(const char* sz)\n\
{\n\
	char*	szCopy;\n\
	char	szName[8];\n\
\n\
	szCopy = (char*)malloc(strlen(sz));\n\
	strncpy(szName, sz, sizeof(szName));\n\
	szCopy = new char[strlen(sz)];\n\
	szCopy = (char*)malloc(strlen(sz) + 1);\n\
	return szCopy;\n\
}\n");

	AssertString("\
Output/TerminatorRoom/A.cpp:9:2: note: [TerminatorRoom] This allocation is the text's length, with no room for its terminator.  Allocate strlen(s) + 1.\n\
Output/TerminatorRoom/A.cpp:10:2: note: [TerminatorRoom] strncpy given the destination's whole size leaves it unterminated when the text is as long.  Use StrCpySafe, or copy one less and set the last character to 0.\n\
Output/TerminatorRoom/A.cpp:11:2: note: [TerminatorRoom] This array is the text's length, with no room for its terminator.  Make it strlen(s) + 1.\n\
Analysed 1 files: 0 warnings, 3 for review, 0 suppressed.\n\
  TerminatorRoom (review): 3\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTerminatorRoom(void)
{
	BeginTests();

	TestTerminatorRoomFound();

	TestStatistics();
}

