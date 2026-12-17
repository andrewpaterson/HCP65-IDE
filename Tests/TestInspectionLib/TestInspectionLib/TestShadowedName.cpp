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
// A local declared again in an inner block, and one named as a parameter,
// are reported; two loops' i in sibling scopes, and a product written as a
// statement (a * b; looks as T* p; does), aren't.
//
//////////////////////////////////////////////////////////////////////////
void TestShadowedNameFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "ShadowedName");
	cText.AddWritten("Output/ShadowedName/A.cpp", "\
int Sum(int iCount)\n\
{\n\
	int	iTotal;\n\
	int	i;\n\
\n\
	iTotal = 0;\n\
	iTotal * i;\n\
	for (i = 0; i < iCount; i++)\n\
	{\n\
		int	iTotal;\n\
\n\
		iTotal = i;\n\
	}\n\
	for (int j = 0; j < 2; j++)\n\
	{\n\
		iTotal += j;\n\
	}\n\
	for (int j = 0; j < 2; j++)\n\
	{\n\
		int	iCount;\n\
\n\
		iCount = j;\n\
		iTotal += iCount;\n\
	}\n\
	return iTotal;\n\
}\n");

	AssertString("\
Output/ShadowedName/A.cpp:10:3: note: [ShadowedName] iTotal is declared again inside the scope of the iTotal above it, which it hides.  Rename one.\n\
Output/ShadowedName/A.cpp:20:3: note: [ShadowedName] iCount is declared with the name of a parameter of its function, which it hides.  Rename it.\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
  ShadowedName (review): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestShadowedName(void)
{
	BeginTests();

	TestShadowedNameFound();

	TestStatistics();
}

