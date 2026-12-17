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
// An empty function and one only returning a constant are reported; a
// virtual one, a constructor, an empty Init and one that does something
// aren't.
//
//////////////////////////////////////////////////////////////////////////
void TestStubBodyFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "StubBody");
	cText.AddWritten("Output/StubBody/A.cpp", "\
class CShape\n\
{\n\
public:\n\
	CShape() {}\n\
	virtual int Sides(void) { return 0; }\n\
	int Corners(void);\n\
	void Draw(void);\n\
	void Init(void);\n\
	int Area(int i);\n\
};\n\
int CShape::Corners(void)\n\
{\n\
	return 0;\n\
}\n\
void CShape::Draw(void)\n\
{\n\
}\n\
void CShape::Init(void)\n\
{\n\
}\n\
int CShape::Area(int i)\n\
{\n\
	return i * i;\n\
}\n");

	AssertString("\
Output/StubBody/A.cpp:11:1: note: [StubBody] This function only returns 0: a placeholder.  Write it, or delete it and its calls.\n\
Output/StubBody/A.cpp:15:1: note: [StubBody] This function's body is empty: a placeholder.  Write it, or delete it and its calls.\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
  StubBody (review): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestStubBody(void)
{
	BeginTests();

	TestStubBodyFound();

	TestStatistics();
}

