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
// A class of iGroups groups of iEach member functions: in each group the
// i'th uses its group's fields i and i + 1, so a group is joined by a
// chain of fields and the groups share none.  When bTied, every function
// also calls the one before it, joining the groups.  Init and Kill use
// every field.
//
//////////////////////////////////////////////////////////////////////////
void AppendCohesionClass(CChars* psz, const char* szClass, int iGroups, int iEach, bool bTied)
{
	int		i;
	int		j;
	char	cGroup;

	psz->Append("class ");
	psz->Append(szClass);
	psz->Append("\n{\npublic:\n");
	for (i = 0; i < iGroups; i++)
	{
		for (j = 0; j <= iEach; j++)
		{
			psz->Append("\tint\tmi");
			psz->Append((char)('A' + i));
			psz->Append(j);
			psz->Append(";\n");
		}
	}
	psz->Append("\tvoid\tInit(void);\n\tvoid\tKill(void);\n");
	for (i = 0; i < iGroups * iEach; i++)
	{
		psz->Append("\tint\tF");
		psz->Append(i);
		psz->Append("(void);\n");
	}
	psz->Append("};\n");
	for (j = 0; j < 2; j++)
	{
		psz->Append("void ");
		psz->Append(szClass);
		psz->Append((j == 0) ? "::Init(void)\n{\n" : "::Kill(void)\n{\n");
		for (i = 0; i < iGroups; i++)
		{
			psz->Append("\tmi");
			psz->Append((char)('A' + i));
			psz->Append("0 = 0;\n");
		}
		psz->Append("}\n");
	}
	for (i = 0; i < iGroups * iEach; i++)
	{
		cGroup = (char)('A' + i / iEach);
		psz->Append("int ");
		psz->Append(szClass);
		psz->Append("::F");
		psz->Append(i);
		psz->Append("(void)\n{\n");
		if (bTied && (i > 0))
		{
			psz->Append("\tF");
			psz->Append(i - 1);
			psz->Append("();\n");
		}
		psz->Append("\treturn mi");
		psz->Append(cGroup);
		psz->Append(i % iEach);
		psz->Append(" + mi");
		psz->Append(cGroup);
		psz->Append(i % iEach + 1);
		psz->Append(";\n}\n");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A class of 42 member functions (and Init and Kill) in three groups of
// 14 sharing no field is reported; the same class with each function
// calling the one before isn't, nor one of two groups.
//
//////////////////////////////////////////////////////////////////////////
void TestClassCohesionFound(void)
{
	CIndexedText	cText;
	CChars			sz;
	CChars			szSource;

	szSource.Init();
	AppendCohesionClass(&szSource, "CJobs", 3, 14, false);
	AppendCohesionClass(&szSource, "CTied", 3, 14, true);
	AppendCohesionClass(&szSource, "CTwo", 2, 21, false);

	cText.Init(NULL, "ClassCohesion");
	cText.Add("A.cpp", szSource.Text());
	AssertString("\
A.cpp:1:7: note: [ClassCohesion] CJobs's 44 member functions fall into 3 groups that use no field in common and don't call each other: 14 (F0, F1, F2, F3, ...); 14 (F14, F15, F16, F17, ...); 14 (F28, F29, F30, F31, ...).  Each group may be a class of its own (Extract Class).\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  ClassCohesion (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
	szSource.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestClassCohesion(void)
{
	BeginTests();

	TestClassCohesionFound();

	TestStatistics();
}
