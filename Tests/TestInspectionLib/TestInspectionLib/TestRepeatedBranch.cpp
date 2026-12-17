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
// Four ifs one after another, an else-if chain of four and a switch of
// four cases, each the same but for names and literals and calling
// something, are reported, and a switch of two runs once, at its
// longest.  Not a switch setting values (a table), nor one whose cases
// each call and return a constant (a dispatch), nor ifs of two statements
// (guards), nor three alike.
//
//////////////////////////////////////////////////////////////////////////
void TestRepeatedBranchFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "RepeatedBranch");
	cText.Add("A.cpp", "\
int Make(const char* sz);\n\
void Add(int i);\n\
int Same(const char* sz, const char* szOther);\n\
int Boards(const char* szName)\n\
{\n\
	int	i;\n\
\n\
	if (Same(szName, \"Audio\"))\n\
	{\n\
		i = Make(\"Audio\");\n\
		Add(i);\n\
		return i;\n\
	}\n\
	if (Same(szName, \"Video\"))\n\
	{\n\
		i = Make(\"Video\");\n\
		Add(i);\n\
		return i;\n\
	}\n\
	if (Same(szName, \"Disk\"))\n\
	{\n\
		i = Make(\"Disk\");\n\
		Add(i);\n\
		return i;\n\
	}\n\
	if (Same(szName, \"Clock\"))\n\
	{\n\
		i = Make(\"Clock\");\n\
		Add(i);\n\
		return i;\n\
	}\n\
	return 0;\n\
}\n\
void Chain(int iKind)\n\
{\n\
	int	i;\n\
\n\
	if (iKind == 1)\n\
	{\n\
		i = Make(\"One\");\n\
		Add(i);\n\
		Add(1);\n\
	}\n\
	else if (iKind == 2)\n\
	{\n\
		i = Make(\"Two\");\n\
		Add(i);\n\
		Add(2);\n\
	}\n\
	else if (iKind == 3)\n\
	{\n\
		i = Make(\"Three\");\n\
		Add(i);\n\
		Add(3);\n\
	}\n\
	else if (iKind == 4)\n\
	{\n\
		i = Make(\"Four\");\n\
		Add(i);\n\
		Add(4);\n\
	}\n\
}\n\
void Cases(int iKind)\n\
{\n\
	switch (iKind)\n\
	{\n\
	case 1:\n\
		Add(Make(\"One\"));\n\
		Add(1);\n\
		break;\n\
	case 2:\n\
		Add(Make(\"Two\"));\n\
		Add(2);\n\
		break;\n\
	case 3:\n\
		Add(Make(\"Three\"));\n\
		Add(3);\n\
		break;\n\
	case 4:\n\
	case 5:\n\
		Add(Make(\"Four\"));\n\
		Add(4);\n\
		break;\n\
	}\n\
}\n\
void Table(int iKind, int* pi, int* pj)\n\
{\n\
	switch (iKind)\n\
	{\n\
	case 1: *pi = 1; *pj = 2; break;\n\
	case 2: *pi = 3; *pj = 4; break;\n\
	case 3: *pi = 5; *pj = 6; break;\n\
	case 4: *pi = 7; *pj = 8; break;\n\
	}\n\
}\n\
int Guards(int iKind)\n\
{\n\
	int	i;\n\
\n\
	if (iKind == 1) { Add(1); return 1; }\n\
	if (iKind == 2) { Add(2); return 2; }\n\
	if (iKind == 3) { Add(3); return 3; }\n\
	if (iKind == 4) { Add(4); return 4; }\n\
	if (iKind == 5) { i = Make(\"a\"); Add(i); return 5; }\n\
	if (iKind == 6) { i = Make(\"b\"); Add(i); return 6; }\n\
	if (iKind == 7) { i = Make(\"c\"); Add(i); return 7; }\n\
	return 0;\n\
}\n\
bool Dispatch(int iKind)\n\
{\n\
	switch (iKind)\n\
	{\n\
	case 1:	Add(1);	return true;\n\
	case 2:	Add(2);	return true;\n\
	case 3:	Add(3);	return true;\n\
	case 4:	Add(4);	return true;\n\
	}\n\
	return false;\n\
}\n\
void Twice(int iKind)\n\
{\n\
	switch (iKind)\n\
	{\n\
	case 1: Add(1); Add(2); break;\n\
	case 2: Add(3); Add(4); break;\n\
	case 3: Add(5); Add(6); break;\n\
	case 4: Add(7); Add(8); break;\n\
	case 5: Add(Make(\"a\")); Add(1); break;\n\
	case 6: Add(Make(\"b\")); Add(2); break;\n\
	case 7: Add(Make(\"c\")); Add(3); break;\n\
	case 8: Add(Make(\"d\")); Add(4); break;\n\
	case 9: Add(Make(\"e\")); Add(5); break;\n\
	}\n\
}\n");

	AssertString("\
A.cpp:8:2: note: [RepeatedBranch] These 4 if bodies one after another are the same but for names and literals, 3 statements each.  Write the shared part once, a function taking what differs (or a table of what differs), and call it from each.\n\
A.cpp:38:2: note: [RepeatedBranch] These 4 if bodies one after another are the same but for names and literals, 3 statements each.  Write the shared part once, a function taking what differs (or a table of what differs), and call it from each.\n\
A.cpp:65:2: note: [RepeatedBranch] These 4 case bodies one after another are the same but for names and literals, 2 statements each.  Write the shared part once, a function taking what differs (or a table of what differs), and call it from each.\n\
A.cpp:122:2: note: [RepeatedBranch] These 5 case bodies one after another are the same but for names and literals, 2 statements each.  Write the shared part once, a function taking what differs (or a table of what differs), and call it from each.\n\
Analysed 1 files: 0 warnings, 4 for review, 0 suppressed.\n\
  RepeatedBranch (review): 4\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Ifs whose bodies differ only in a label and the function (or object) a
// call standing as a statement calls each do their own thing, as fields
// printed one by one: not reported.  Ones whose differing call's value is
// passed on are one job given what differs, and are.
//
//////////////////////////////////////////////////////////////////////////
void TestRepeatedBranchActions(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "RepeatedBranch");
	cText.Add("A.cpp", "\
void Append(const char* sz);\n\
void PrintA(int i);\n\
void PrintX(int i);\n\
void PrintY(int i);\n\
void PrintS(int i);\n\
int GetA(int i);\n\
int GetX(int i);\n\
int GetY(int i);\n\
int GetS(int i);\n\
void Add(int i);\n\
class CLine\n\
{\n\
public:\n\
	void Print(int i);\n\
};\n\
CLine gcRead;\n\
CLine gcWrite;\n\
CLine gcReset;\n\
CLine gcReady;\n\
void Registers(bool bA, bool bX, bool bY, bool bS, int i)\n\
{\n\
	if (bA) { Append(\"A.\"); PrintA(i); Append(\"  \"); }\n\
	if (bX) { Append(\"X.\"); PrintX(i); Append(\"  \"); }\n\
	if (bY) { Append(\"Y.\"); PrintY(i); Append(\"  \"); }\n\
	if (bS) { Append(\"S.\"); PrintS(i); Append(\"  \"); }\n\
}\n\
void Lines(bool bRead, bool bWrite, bool bReset, bool bReady, int i)\n\
{\n\
	if (bRead) { Append(\"R\"); gcRead.Print(i); Append(\" \"); }\n\
	if (bWrite) { Append(\"W\"); gcWrite.Print(i); Append(\" \"); }\n\
	if (bReset) { Append(\"Z\"); gcReset.Print(i); Append(\" \"); }\n\
	if (bReady) { Append(\"D\"); gcReady.Print(i); Append(\" \"); }\n\
}\n\
void Values(bool bA, bool bX, bool bY, bool bS, int i)\n\
{\n\
	if (bA) { Append(\"A.\"); Add(GetA(i)); Append(\"  \"); }\n\
	if (bX) { Append(\"X.\"); Add(GetX(i)); Append(\"  \"); }\n\
	if (bY) { Append(\"Y.\"); Add(GetY(i)); Append(\"  \"); }\n\
	if (bS) { Append(\"S.\"); Add(GetS(i)); Append(\"  \"); }\n\
}\n");

	AssertString("\
A.cpp:36:2: note: [RepeatedBranch] These 4 if bodies one after another are the same but for names and literals, 3 statements each.  Write the shared part once, a function taking what differs (or a table of what differs), and call it from each.\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  RepeatedBranch (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Ifs one after another, each a statement of its own, compared by their
// own tokens: bodies the same length but an operator apart aren't a run
// (each statement's tokens are gathered over the last one's, so a body
// keeps its own).
//
//////////////////////////////////////////////////////////////////////////
void TestRepeatedBranchOwnTokens(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "RepeatedBranch");
	cText.Add("A.cpp", "\
void Add(int i);\n\
void Signs(int iKind, int i)\n\
{\n\
	if (iKind == 1) { Add(i + 1); Add(2); Add(3); }\n\
	if (iKind == 2) { Add(i - 1); Add(2); Add(3); }\n\
	if (iKind == 3) { Add(i + 1); Add(2); Add(3); }\n\
	if (iKind == 4) { Add(i - 1); Add(2); Add(3); }\n\
}\n");

	AssertString("\
Analysed 1 files: 0 warnings, 0 for review, 0 suppressed.\n\
  RepeatedBranch (review): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestRepeatedBranch(void)
{
	BeginTests();

	TestRepeatedBranchFound();
	TestRepeatedBranchActions();
	TestRepeatedBranchOwnTokens();

	TestStatistics();
}
