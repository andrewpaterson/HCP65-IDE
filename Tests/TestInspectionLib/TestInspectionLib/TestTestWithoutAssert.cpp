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
// A test (what a suite's runner calls between BeginTests and
// TestStatistics) that asserts nothing is reported; one asserting itself,
// one calling a helper that asserts, and a function named Test... that the
// runner doesn't call (a helper), aren't.
//
//////////////////////////////////////////////////////////////////////////
void TestTestWithoutAssertFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "TestWithoutAssert");
	cText.AddWritten("Output/TestWithoutAssert/A.cpp", "\
void PrivateAssertInt(int iExpected, int iActual);\n\
#define AssertInt(e, a) PrivateAssertInt(e, a)\n\
int Square(int i);\n\
void CheckSquare(int i)\n\
{\n\
	AssertInt(i * i, Square(i));\n\
}\n\
void TestSquareRuns(void)\n\
{\n\
	Square(3);\n\
}\n\
void TestSquareValue(void)\n\
{\n\
	AssertInt(9, Square(3));\n\
}\n\
void TestSquareHelper(void)\n\
{\n\
	CheckSquare(4);\n\
}\n\
void TestSquareFrame(void)\n\
{\n\
	Square(5);\n\
}\n\
void BeginTests(void);\n\
void TestStatistics(void);\n\
void TestSquare(void)\n\
{\n\
	BeginTests();\n\
	TestSquareRuns();\n\
	TestSquareValue();\n\
	TestSquareHelper();\n\
	TestStatistics();\n\
}\n");

	AssertString("\
Output/TestWithoutAssert/A.cpp:8:1: note: [TestWithoutAssert] This test asserts nothing, nor does anything it calls: it passes whatever the code does.  Assert what it should find.\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  TestWithoutAssert (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTestWithoutAssert(void)
{
	BeginTests();

	TestTestWithoutAssertFound();

	TestStatistics();
}

