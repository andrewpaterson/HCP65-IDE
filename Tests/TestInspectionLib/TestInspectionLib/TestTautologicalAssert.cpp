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
// TestLib's asserts (macros expanding to PrivateAssert...) of a value with
// itself, of a literal with itself and AssertTrue(true) are reported; an
// assert of a computed value, and AssertTrue(false) (a test's "not
// reached"), aren't.  Nor is a vector's assert whose expected x and y are
// the same: its first two arguments are both expected, its third the
// actual.
//
//////////////////////////////////////////////////////////////////////////
void TestTautologicalAssertFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "TautologicalAssert");
	cText.AddWritten("Output/TautologicalAssert/Tests/A.cpp", "\
void PrivateAssertInt(int iExpected, int iActual);\n\
void PrivateAssertBool(bool bExpected, bool bActual);\n\
#define AssertInt(e, a) PrivateAssertInt(e, a)\n\
#define AssertTrue(a) PrivateAssertBool(true, a)\n\
int Square(int i);\n\
void TestSquare(void)\n\
{\n\
	int	i;\n\
\n\
	i = Square(3);\n\
	AssertInt(i, i);\n\
	AssertInt(9, 9);\n\
	AssertTrue(true);\n\
	AssertInt(9, i);\n\
	AssertTrue(false);\n\
}\n\
struct SInt32Vec2 { int x; int y; };\n\
void PrivateAssertInt32Vec2(int iExpectedX, int iExpectedY, SInt32Vec2* psActual);\n\
#define AssertInt32Vec2(ex, ey, a) PrivateAssertInt32Vec2(ex, ey, a)\n\
void Size(SInt32Vec2* psSize);\n\
void TestSize(void)\n\
{\n\
	SInt32Vec2	sSize;\n\
\n\
	Size(&sSize);\n\
	AssertInt32Vec2(16, 16, &sSize);\n\
}\n");

	AssertString("\
Output/TautologicalAssert/Tests/A.cpp:11:2: note: [TautologicalAssert] This assert compares i with itself: it can't fail.  Compare what the test computed with what it should be.\n\
Output/TautologicalAssert/Tests/A.cpp:12:2: note: [TautologicalAssert] This assert compares 9 with itself: it can't fail.  Compare what the test computed with what it should be.\n\
Output/TautologicalAssert/Tests/A.cpp:13:2: note: [TautologicalAssert] This assert compares true with itself: it can't fail.  Compare what the test computed with what it should be.\n\
Analysed 1 files: 0 warnings, 3 for review, 0 suppressed.\n\
  TautologicalAssert (review): 3\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTautologicalAssert(void)
{
	BeginTests();

	TestTautologicalAssertFound();

	TestStatistics();
}

