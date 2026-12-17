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
// A body of iRows rows between its braces: an if and its call a row when
// bBranches, else a call alone (a table).
//
//////////////////////////////////////////////////////////////////////////
void AppendLongFunctionBody(CChars* psz, const char* szName, int iRows, bool bBranches)
{
	int		i;

	psz->Append("void ");
	psz->Append(szName);
	psz->Append("(int iKind)\n{\n");
	for (i = 0; i < iRows; i++)
	{
		if (bBranches)
		{
			psz->Append("\tif (iKind == ");
			psz->Append(i);
			psz->Append(") Add(");
		}
		else
		{
			psz->Append("\tAdd(");
		}
		psz->Append(i);
		psz->Append(");\n");
	}
	psz->Append("}\n");
}


//////////////////////////////////////////////////////////////////////////
//
// A body of over 150 lines with a branch for each is reported; one of 150
// isn't, nor one of 200 rows with no branch (a table).
//
//////////////////////////////////////////////////////////////////////////
void TestLongFunctionFound(void)
{
	CIndexedText	cText;
	CChars			sz;
	CChars			szSource;

	szSource.Init("void Add(int i);\n");
	AppendLongFunctionBody(&szSource, "Long", 160, true);
	AppendLongFunctionBody(&szSource, "Short", 149, true);
	AppendLongFunctionBody(&szSource, "Table", 200, false);

	cText.Init(NULL, "LongFunction");
	cText.Add("A.cpp", szSource.Text());
	AssertString("\
A.cpp:2:1: note: [LongFunction] Long is 161 lines long, with 160 branches: a reader holds all of it at once.  Split it into functions named for its steps (Extract Method).\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  LongFunction (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
	szSource.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLongFunction(void)
{
	BeginTests();

	TestLongFunctionFound();

	TestStatistics();
}
