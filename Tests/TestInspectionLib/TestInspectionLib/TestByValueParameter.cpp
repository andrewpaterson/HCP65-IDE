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
// A CChars and a struct of five fields, by value and never changed, are
// reported; not one changed, a reference, a pointer, a small struct, nor
// one whose member that may change it is called.
//
//////////////////////////////////////////////////////////////////////////
void TestByValueParameterFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "ByValueParameter");
	cText.AddWritten("Output/ByValueParameter/A.cpp", "\
class CChars\n\
{\n\
public:\n\
	int		Length(void);\n\
	void	Append(char c);\n\
};\n\
struct SLarge\n\
{\n\
	int	a;\n\
	int	b;\n\
	int	c;\n\
	int	d;\n\
	int	e;\n\
};\n\
struct SSmall\n\
{\n\
	int	a;\n\
};\n\
int Read(CChars sz, SLarge sLarge, SSmall sSmall)\n\
{\n\
	return sz.Length() + sLarge.a + sSmall.a;\n\
}\n\
int Changed(CChars sz,\n\
			SLarge sLarge)\n\
{\n\
	sz.Append('x');\n\
	sLarge.a = 2;\n\
	return sLarge.b;\n\
}\n\
int Referenced(const CChars& sz, SLarge* psLarge, const SLarge sLarge)\n\
{\n\
	return sLarge.c;\n\
}\n");

	AssertString("\
Output/ByValueParameter/A.cpp:19:10: note: [ByValueParameter] Parameter sz of Read is a CChars passed by value and never changed: its copy shares the caller's buffer.  Pass const CChars& instead.\n\
Output/ByValueParameter/A.cpp:19:21: note: [ByValueParameter] Parameter sLarge of Read is an SLarge (5 fields) passed by value and never changed: it is copied on every call.  Pass const SLarge& instead.\n\
Output/ByValueParameter/A.cpp:30:51: note: [ByValueParameter] Parameter sLarge of Referenced is an SLarge (5 fields) passed by value and never changed: it is copied on every call.  Pass const SLarge& instead.\n\
Analysed 1 files: 0 warnings, 3 for review, 0 suppressed.\n\
  ByValueParameter (review): 3\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestByValueParameter(void)
{
	BeginTests();

	TestByValueParameterFound();

	TestStatistics();
}

