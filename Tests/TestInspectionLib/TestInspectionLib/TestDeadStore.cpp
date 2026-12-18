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
// A value overwritten before it is read; one never read; an initialiser
// both branches overwrite.
//
//////////////////////////////////////////////////////////////////////////
void TestDeadStoreFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "DeadStore");
	cText.AddWritten("Output/DeadStore/A.cpp", "\
int Compute(int i);\n\
\n\
int Overwritten(int a)\n\
{\n\
	int	b;\n\
\n\
	b = Compute(a);\n\
	b = Compute(a + 1);\n\
	return b;\n\
}\n\
\n\
int Unread(int a)\n\
{\n\
	int	c;\n\
	int	d;\n\
\n\
	c = Compute(a);\n\
	d = Compute(c);\n\
	return a;\n\
}\n\
\n\
int Initialised(int a)\n\
{\n\
	int	e = Compute(a);\n\
\n\
	if (a > 0)\n\
	{\n\
		e = 2;\n\
	}\n\
	else\n\
	{\n\
		e = 3;\n\
	}\n\
	return e;\n\
}\n");
	AssertString("\
Output/DeadStore/A.cpp:7:2: warning: [DeadStore] The value stored to b here is never read: every path from here sets it again or leaves the function first.  Remove the store, or use what it holds.\n\
Output/DeadStore/A.cpp:18:2: warning: [DeadStore] The value stored to d here is never read: every path from here sets it again or leaves the function first.  Remove the store, or use what it holds.\n\
Output/DeadStore/A.cpp:24:6: warning: [DeadStore] The value stored to e here is never read: every path from here sets it again or leaves the function first.  Remove the store, or use what it holds.\n\
Analysed 1 files: 3 warnings, 0 for review, 0 suppressed.\n\
  DeadStore (warning): 3\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Read on one path; read by the loop's next pass; its address taken; a
// reference set; an assignment nested in a condition; a lambda's.
//
//////////////////////////////////////////////////////////////////////////
void TestDeadStoreNotFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "DeadStore");
	cText.AddWritten("Output/DeadStore/A.cpp", "\
int Compute(int i);\n\
void Out(int* pi);\n\
void Reference(int& i);\n\
\n\
int Branch(int a)\n\
{\n\
	int	b;\n\
\n\
	b = Compute(a);\n\
	if (a > 0)\n\
	{\n\
		b = Compute(b);\n\
	}\n\
	return b;\n\
}\n\
\n\
int Loop(int n)\n\
{\n\
	int	iTotal;\n\
	int	i;\n\
\n\
	iTotal = 0;\n\
	for (i = 0; i < n; i++)\n\
	{\n\
		iTotal = iTotal + Compute(i);\n\
	}\n\
	return iTotal;\n\
}\n\
\n\
int Reset(int a)\n\
{\n\
	int	c;\n\
\n\
	c = Compute(a);\n\
	Out(&c);\n\
	c = 0;\n\
	return a;\n\
}\n\
\n\
int Referenced(int a)\n\
{\n\
	int	d;\n\
\n\
	d = Compute(a);\n\
	Reference(d);\n\
	return d;\n\
}\n\
\n\
int Nested(int a)\n\
{\n\
	int	e;\n\
\n\
	if ((e = Compute(a)) != 0)\n\
	{\n\
		return 1;\n\
	}\n\
	return 0;\n\
}\n\
\n\
int Lambda(int a)\n\
{\n\
	int	f;\n\
\n\
	f = Compute(a);\n\
	auto	fRead = [&]() { return f; };\n\
	f = Compute(a + 1);\n\
	return fRead();\n\
}\n");
	AssertString("\
Analysed 1 files: 0 warnings, 0 for review, 0 suppressed.\n\
  DeadStore (warning): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestDeadStore(void)
{
	BeginTests();

	TestDeadStoreFound();
	TestDeadStoreNotFound();

	TestStatistics();
}
