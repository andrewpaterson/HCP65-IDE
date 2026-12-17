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
// A call passing a field and a local each named as the other's parameter
// is reported; arguments in order, unnamed ones, and two objects' members,
// aren't.
//
//////////////////////////////////////////////////////////////////////////
void TestSwappedArgumentsFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "SwappedArguments");
	cText.AddWritten("Output/SwappedArguments/A.cpp", "\
void Copy(char* szDest, char* szSource)\n\
{\n\
}\n\
class CFile\n\
{\n\
public:\n\
	char*	mszSource;\n\
	CFile*	mpcOther;\n\
	char*	mszDest;\n\
	void	Save(char* szDest);\n\
};\n\
void CFile::Save(char* szDest)\n\
{\n\
	Copy(mszSource, szDest);\n\
	Copy(szDest, mszSource);\n\
	Copy(szDest, 0);\n\
	Copy(mpcOther->mszSource, mszDest);\n\
}\n");

	AssertString("\
Output/SwappedArguments/A.cpp:14:2: note: [SwappedArguments] The arguments szSource and szDest look swapped: Copy's parameters there are szDest and szSource.  Swap them, or rename what was named for the other.\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  SwappedArguments (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSwappedArguments(void)
{
	BeginTests();

	TestSwappedArgumentsFound();

	TestStatistics();
}

