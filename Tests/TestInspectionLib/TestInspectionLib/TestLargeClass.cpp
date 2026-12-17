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
// A class szClass of iMembers member functions, iForwards of them only
// forwarding to mpcMain, the others setting miValue.
//
//////////////////////////////////////////////////////////////////////////
void AppendLargeClass(CChars* psz, const char* szClass, int iMembers, int iForwards)
{
	int		i;

	psz->Append("class ");
	psz->Append(szClass);
	psz->Append("\n{\npublic:\n\tCMain*\tmpcMain;\n\tint\t\tmiValue;\n");
	for (i = 0; i < iMembers; i++)
	{
		psz->Append("\tint\tF");
		psz->Append(i);
		psz->Append("(void);\n");
	}
	psz->Append("};\n");
	for (i = 0; i < iMembers; i++)
	{
		psz->Append("int ");
		psz->Append(szClass);
		psz->Append("::F");
		psz->Append(i);
		if (i < iForwards)
		{
			psz->Append("(void)\n{\n\treturn mpcMain->Get(");
			psz->Append(i);
			psz->Append(");\n}\n");
		}
		else
		{
			psz->Append("(void)\n{\n\tmiValue = ");
			psz->Append(i);
			psz->Append(";\n\treturn miValue;\n}\n");
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A class of 80 member functions is reported at its declaration, with the
// six forwarding to one field; one of 79 isn't.
//
//////////////////////////////////////////////////////////////////////////
void TestLargeClassFound(void)
{
	CIndexedText	cText;
	CChars			sz;
	CChars			szSource;

	szSource.Init("class CMain\n{\npublic:\n\tint Get(int i);\n};\n");
	AppendLargeClass(&szSource, "CLarge", 80, 6);
	AppendLargeClass(&szSource, "CSmall", 79, 6);

	cText.Init(NULL, "LargeClass");
	cText.Add("A.cpp", szSource.Text());
	AssertString("\
A.cpp:6:7: note: [LargeClass] CLarge has 80 member functions: a class of many jobs, each harder to find and to change alone.  6 of them only forward to mpcMain (F0, F1, F2, F3, F4, F5): a job it could hand out whole.  Split it by its jobs, each a class it holds (Extract Class).\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  LargeClass (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
	szSource.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLargeClass(void)
{
	BeginTests();

	TestLargeClassFound();

	TestStatistics();
}
