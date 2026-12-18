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
// A local set on one path and read after both: found at the read.  Set on
// every path, its address taken, passed to a reference, or only in
// sizeof: not.  Passed by value: a read, found once.  A loop that may
// not run leaves it unset.  A read in the right of || or an arm of ?:
// isn't reported, but the loop's leaves it unset after.
//
//////////////////////////////////////////////////////////////////////////
void TestUninitialisedLocalPaths(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "UninitialisedLocal");
	cText.AddWritten("Output/UninitialisedLocal/A.cpp", "\
int Found(int a)\n\
{\n\
	int	b;\n\
\n\
	if (a > 0)\n\
	{\n\
		b = 1;\n\
	}\n\
	return b;\n\
}\n\
\n\
int BothSet(int a)\n\
{\n\
	int	b;\n\
\n\
	if (a > 0)\n\
	{\n\
		b = 1;\n\
	}\n\
	else\n\
	{\n\
		b = 2;\n\
	}\n\
	return b;\n\
}\n\
\n\
void Out(int* pi);\n\
int Address(void)\n\
{\n\
	int	c;\n\
\n\
	Out(&c);\n\
	return c;\n\
}\n\
\n\
void Reference(int& i);\n\
int ByReference(void)\n\
{\n\
	int	d;\n\
\n\
	Reference(d);\n\
	return d;\n\
}\n\
\n\
void Value(int i);\n\
int ByValue(void)\n\
{\n\
	int	e;\n\
\n\
	Value(e);\n\
	return e;\n\
}\n\
\n\
int Loop(int n)\n\
{\n\
	int	f;\n\
	int	i;\n\
\n\
	for (i = 0; i < n; i++)\n\
	{\n\
		f = i;\n\
	}\n\
	return f;\n\
}\n\
\n\
int Sized(void)\n\
{\n\
	int	g;\n\
\n\
	return (int)sizeof(g);\n\
}\n\
float Least(float* pf, int n)\n\
{\n\
	float	fMin;\n\
	int		i;\n\
\n\
	for (i = 0; i < n; i++)\n\
	{\n\
		fMin = ((i == 0) || (pf[i] < fMin)) ? pf[i] : fMin;\n\
	}\n\
	return fMin;\n\
}\n");
	AssertString("\
Output/UninitialisedLocal/A.cpp:9:9: note: [UninitialisedLocal] b may be read before it is set: a path from its declaration reaches here with nothing assigning it.  Initialise it where it is declared, or set it on every path.\n\
Output/UninitialisedLocal/A.cpp:50:8: note: [UninitialisedLocal] e may be read before it is set: a path from its declaration reaches here with nothing assigning it.  Initialise it where it is declared, or set it on every path.\n\
Output/UninitialisedLocal/A.cpp:63:9: note: [UninitialisedLocal] f may be read before it is set: a path from its declaration reaches here with nothing assigning it.  Initialise it where it is declared, or set it on every path.\n\
Output/UninitialisedLocal/A.cpp:81:9: note: [UninitialisedLocal] fMin may be read before it is set: a path from its declaration reaches here with nothing assigning it.  Initialise it where it is declared, or set it on every path.\n\
Analysed 1 files: 0 warnings, 4 for review, 0 suppressed.\n\
  UninitialisedLocal (review): 4\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Only a scalar declared with no initialiser is followed: an array, a
// struct and a static aren't.
//
//////////////////////////////////////////////////////////////////////////
void TestUninitialisedLocalKinds(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "UninitialisedLocal");
	cText.AddWritten("Output/UninitialisedLocal/A.cpp", "\
struct SPoint\n\
{\n\
	int	x;\n\
	int	y;\n\
};\n\
\n\
int Kinds(void)\n\
{\n\
	int			aiValues[4];\n\
	SPoint		sPoint;\n\
	static int	iCount;\n\
	int*		pi;\n\
\n\
	pi = &aiValues[0];\n\
	return aiValues[1] + sPoint.x + iCount + *pi;\n\
}\n");
	AssertString("\
Analysed 1 files: 0 warnings, 0 for review, 0 suppressed.\n\
  UninitialisedLocal (review): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A local set under a condition and read under it again isn't: the
// condition repeated, a flag set with the value, == then !=, an
// enumerator, &&, !, a first pass.  It is if the condition's local is
// written between, if there are more conditions than the flow keeps, or
// if its address is taken.
//
//////////////////////////////////////////////////////////////////////////
void TestUninitialisedLocalConditions(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "UninitialisedLocal");
	cText.AddWritten("Output/UninitialisedLocal/A.cpp", "\
void Work(void);\n\
bool Get(void);\n\
enum ETri { T_True, T_False };\n\
\n\
int Repeated(bool bLeft)\n\
{\n\
	int	b;\n\
\n\
	if (bLeft)\n\
	{\n\
		b = 1;\n\
	}\n\
	Work();\n\
	if (bLeft)\n\
	{\n\
		return b;\n\
	}\n\
	return 0;\n\
}\n\
\n\
int Flag(int* pi, int n)\n\
{\n\
	int		b;\n\
	bool	bFound;\n\
	int		i;\n\
\n\
	bFound = false;\n\
	for (i = 0; i < n; i++)\n\
	{\n\
		if (pi[i] > 0)\n\
		{\n\
			b = pi[i];\n\
			bFound = true;\n\
		}\n\
	}\n\
	if (bFound)\n\
	{\n\
		return b;\n\
	}\n\
	return 0;\n\
}\n\
\n\
int Equal(int x)\n\
{\n\
	int	b;\n\
\n\
	if (x == 0)\n\
	{\n\
		b = 1;\n\
	}\n\
	if (x != 0)\n\
	{\n\
		return 0;\n\
	}\n\
	return b;\n\
}\n\
\n\
int Enumerator(ETri e)\n\
{\n\
	int	b;\n\
\n\
	if (e == T_True)\n\
	{\n\
		b = 1;\n\
	}\n\
	if (e != T_True)\n\
	{\n\
		return 0;\n\
	}\n\
	return b;\n\
}\n\
\n\
int And(bool p, bool q)\n\
{\n\
	int	b;\n\
\n\
	if (p && q)\n\
	{\n\
		b = 1;\n\
	}\n\
	if (p && q)\n\
	{\n\
		return b;\n\
	}\n\
	return 0;\n\
}\n\
\n\
int Not(bool p, float f)\n\
{\n\
	int	b;\n\
	int	c;\n\
\n\
	if (!p)\n\
	{\n\
		b = 1;\n\
	}\n\
	if (f > 64)\n\
	{\n\
		c = 2;\n\
	}\n\
	if (p)\n\
	{\n\
		return 0;\n\
	}\n\
	if (f > 64)\n\
	{\n\
		return b + c;\n\
	}\n\
	return b;\n\
}\n\
\n\
int First(int* pi, int n)\n\
{\n\
	int		iPrevious;\n\
	bool	bFirst;\n\
	int		iSum;\n\
	int		i;\n\
\n\
	bFirst = true;\n\
	iSum = 0;\n\
	for (i = 0; i < n; i++)\n\
	{\n\
		if (bFirst)\n\
		{\n\
			bFirst = false;\n\
		}\n\
		else\n\
		{\n\
			iSum += pi[i] - iPrevious;\n\
		}\n\
		iPrevious = pi[i];\n\
	}\n\
	return iSum;\n\
}\n\
\n\
int Written(bool p)\n\
{\n\
	int	b;\n\
\n\
	if (p)\n\
	{\n\
		b = 1;\n\
	}\n\
	p = Get();\n\
	if (p)\n\
	{\n\
		return b;\n\
	}\n\
	return 0;\n\
}\n\
\n\
int Many(bool p, bool q, bool r, bool s)\n\
{\n\
	int	b;\n\
\n\
	if (p) Work();\n\
	if (q) Work();\n\
	if (r) Work();\n\
	if (s) b = 1;\n\
	if (p) Work();\n\
	if (q) Work();\n\
	if (r) Work();\n\
	if (s) return b;\n\
	return 0;\n\
}\n\
\n\
int Address(bool p)\n\
{\n\
	int		b;\n\
	bool*	pb;\n\
\n\
	pb = &p;\n\
	if (p)\n\
	{\n\
		b = 1;\n\
	}\n\
	*pb = false;\n\
	if (p)\n\
	{\n\
		return b;\n\
	}\n\
	return 0;\n\
}\n\
");
	AssertString("\
Output/UninitialisedLocal/A.cpp:147:10: note: [UninitialisedLocal] b may be read before it is set: a path from its declaration reaches here with nothing assigning it.  Initialise it where it is declared, or set it on every path.\n\
Output/UninitialisedLocal/A.cpp:163:16: note: [UninitialisedLocal] b may be read before it is set: a path from its declaration reaches here with nothing assigning it.  Initialise it where it is declared, or set it on every path.\n\
Output/UninitialisedLocal/A.cpp:180:10: note: [UninitialisedLocal] b may be read before it is set: a path from its declaration reaches here with nothing assigning it.  Initialise it where it is declared, or set it on every path.\n\
Analysed 1 files: 0 warnings, 3 for review, 0 suppressed.\n\
  UninitialisedLocal (review): 3\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUninitialisedLocal(void)
{
	BeginTests();

	TestUninitialisedLocalPaths();
	TestUninitialisedLocalKinds();
	TestUninitialisedLocalConditions();

	TestStatistics();
}
