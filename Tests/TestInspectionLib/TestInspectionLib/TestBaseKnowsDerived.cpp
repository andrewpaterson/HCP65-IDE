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
// A base's virtual returning a class derived from it, two levels down,
// is reported with its calls (its override's too).  Not one returning
// its own class, nor an unrelated one, nor a derived class by value.
//
//////////////////////////////////////////////////////////////////////////
void TestBaseKnowsDerivedReturns(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "BaseKnowsDerived");
	cText.AddWritten("Output/BaseKnowsDerived/A.cpp", "\
class CBoard;\n\
class COther\n\
{\n\
};\n\
class CDevice\n\
{\n\
public:\n\
	virtual CBoard*		AsBoard(void);\n\
	virtual CDevice*	Next(void);\n\
	virtual COther*		Other(void);\n\
	CBoard*				First(void);\n\
};\n\
class CCard : public CDevice\n\
{\n\
};\n\
class CBoard : public CCard\n\
{\n\
public:\n\
	CBoard*	AsBoard(void) override;\n\
};\n\
CBoard* CDevice::AsBoard(void) { return 0; }\n\
CBoard* CBoard::AsBoard(void) { return this; }\n\
int Use(CDevice* pc, CBoard* pcBoard)\n\
{\n\
	pc->AsBoard();\n\
	pc->Next();\n\
	pcBoard->AsBoard();\n\
	return pc->AsBoard() != 0;\n\
}\n");

	AssertString("\
Output/BaseKnowsDerived/A.cpp:8:19: note: [BaseKnowsDerived] CDevice::AsBoard() returns a CBoard, a class derived from CDevice: the base knows one of the classes derived from it, and its callers ask it what an object is (3 calls in this solution).  Make what they do with it a virtual of CDevice, or keep the derived class where its type is known.\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  BaseKnowsDerived (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestBaseKnowsDerived(void)
{
	BeginTests();

	TestBaseKnowsDerivedReturns();

	TestStatistics();
}
