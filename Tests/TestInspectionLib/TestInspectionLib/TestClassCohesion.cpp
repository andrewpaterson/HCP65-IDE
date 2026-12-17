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
// A class of iGroups groups of member functions, aiSizes[g] in group g: in
// each group the i'th uses its group's fields i and i + 1, so a group is
// joined by a chain of fields and the groups share none.  When bTied,
// every function also calls the one before it, joining the groups.  Init
// and Kill use every group's first field.
//
//////////////////////////////////////////////////////////////////////////
void AppendCohesionClass(CChars* psz, const char* szClass, const int* aiSizes, int iGroups, bool bTied)
{
	int		i;
	int		j;
	int		iFunction;

	psz->Append("class ");
	psz->Append(szClass);
	psz->Append("\n{\npublic:\n");
	for (i = 0; i < iGroups; i++)
	{
		for (j = 0; j <= aiSizes[i]; j++)
		{
			psz->Append("\tint\tmi");
			psz->Append((char)('A' + i));
			psz->Append(j);
			psz->Append(";\n");
		}
	}
	psz->Append("\tvoid\tInit(void);\n\tvoid\tKill(void);\n");
	iFunction = 0;
	for (i = 0; i < iGroups; i++)
	{
		for (j = 0; j < aiSizes[i]; j++)
		{
			psz->Append("\tint\tF");
			psz->Append(iFunction);
			psz->Append("(void);\n");
			iFunction++;
		}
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
	iFunction = 0;
	for (i = 0; i < iGroups; i++)
	{
		for (j = 0; j < aiSizes[i]; j++)
		{
			psz->Append("int ");
			psz->Append(szClass);
			psz->Append("::F");
			psz->Append(iFunction);
			psz->Append("(void)\n{\n");
			if (bTied && (iFunction > 0))
			{
				psz->Append("\tF");
				psz->Append(iFunction - 1);
				psz->Append("();\n");
			}
			psz->Append("\treturn mi");
			psz->Append((char)('A' + i));
			psz->Append(j);
			psz->Append(" + mi");
			psz->Append((char)('A' + i));
			psz->Append(j + 1);
			psz->Append(";\n}\n");
			iFunction++;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A class of 42 member functions (and Init and Kill) in three groups of
// 14 sharing no field is reported; the same class with each function
// calling the one before isn't, nor one of two groups.  One whose second
// group has fewer than five (one job and small trios beside it) isn't;
// one whose second has five is.
//
//////////////////////////////////////////////////////////////////////////
void TestClassCohesionFound(void)
{
	CIndexedText	cText;
	CChars			sz;
	CChars			szSource;
	int				aiThree[3] = { 14, 14, 14 };
	int				aiTwo[2] = { 21, 21 };
	int				aiSmall[3] = { 34, 4, 4 };
	int				aiFive[3] = { 30, 5, 5 };

	szSource.Init();
	AppendCohesionClass(&szSource, "CJobs", aiThree, 3, false);
	AppendCohesionClass(&szSource, "CTied", aiThree, 3, true);
	AppendCohesionClass(&szSource, "CTwo", aiTwo, 2, false);
	AppendCohesionClass(&szSource, "CSmall", aiSmall, 3, false);
	AppendCohesionClass(&szSource, "CFive", aiFive, 3, false);

	cText.Init(NULL, "ClassCohesion");
	cText.Add("A.cpp", szSource.Text());
	AssertString("\
A.cpp:1:7: note: [ClassCohesion] CJobs's 44 member functions fall into 3 groups that use no field in common and don't call each other: 14 (F0, F1, F2, F3, ...); 14 (F14, F15, F16, F17, ...); 14 (F28, F29, F30, F31, ...).  Each group may be a class of its own (Extract Class).\n\
A.cpp:1131:7: note: [ClassCohesion] CFive's 42 member functions fall into 3 groups that use no field in common and don't call each other: 30 (F0, F1, F2, F3, ...); 5 (F30, F31, F32, F33, ...); 5 (F35, F36, F37, F38, ...).  Each group may be a class of its own (Extract Class).\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
  ClassCohesion (review): 2\n", cText.Run(&sz));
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
