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
// CA::Use takes five of pcB's fields and none of its own: reported.  Not
// CA::Mixed (as many of its own), CA::Copy (its own class's fields of
// another CA), CA::Few (four of pcB's) or CA::Plain (a struct's members,
// which aren't the house's fields).
//
//////////////////////////////////////////////////////////////////////////
void TestFeatureEnvyFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "FeatureEnvy");
	cText.AddWritten("Output/FeatureEnvy/A.cpp", "\
struct SPlain { int i1; int i2; int i3; int i4; int i5; };\n\
class CB { public: int miOne; int miTwo; int miThree; int miFour; int miFive; };\n\
class CA\n\
{\n\
public:\n\
	int miA; int miB; int miC; int miD; int miE;\n\
	int Use(CB* pcB);\n\
	int Mixed(CB* pcB);\n\
	int Copy(CA* pcOther);\n\
	int Few(CB* pcB);\n\
	int Plain(SPlain* psPlain);\n\
};\n\
int CA::Use(CB* pcB)\n\
{\n\
	return pcB->miOne + pcB->miTwo + pcB->miThree + pcB->miFour + pcB->miFive;\n\
}\n\
int CA::Mixed(CB* pcB)\n\
{\n\
	return pcB->miOne + pcB->miTwo + pcB->miThree + pcB->miFour + pcB->miFive + miA + miB + miC;\n\
}\n\
int CA::Copy(CA* pcOther)\n\
{\n\
	return pcOther->miA + pcOther->miB + pcOther->miC + pcOther->miD + pcOther->miE;\n\
}\n\
int CA::Few(CB* pcB)\n\
{\n\
	return pcB->miOne + pcB->miTwo + pcB->miThree + pcB->miFour;\n\
}\n\
int CA::Plain(SPlain* psPlain)\n\
{\n\
	return psPlain->i1 + psPlain->i2 + psPlain->i3 + psPlain->i4 + psPlain->i5;\n\
}\n");

	AssertString("\
Output/FeatureEnvy/A.cpp:13:1: note: [FeatureEnvy] CA::Use uses 5 fields of pcB and 0 of CA's: the work is that object's class's.  Move it there, or the part that uses them (Move Method, Extract Method).\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  FeatureEnvy (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFeatureEnvy(void)
{
	BeginTests();

	TestFeatureEnvyFound();

	TestStatistics();
}

