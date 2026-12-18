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
// Get(i + 1) to the last of what the loop counts; j - 1 from 0.
//
//////////////////////////////////////////////////////////////////////////
void TestUnboundedIndexFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "UnboundedIndex");
	cText.AddWritten("Output/UnboundedIndex/A.cpp", "\
struct SArray\n\
{\n\
	int	ai[8];\n\
	int	NumElements(void);\n\
	int	Get(int i);\n\
};\n\
\n\
int Sum(SArray* pa, int* ai, int iCount)\n\
{\n\
	int	i;\n\
	int	iSum;\n\
\n\
	iSum = 0;\n\
	for (i = 0; i < pa->NumElements(); i++)\n\
	{\n\
		iSum += pa->Get(i + 1);\n\
	}\n\
	for (int j = 0; j < iCount; j++)\n\
	{\n\
		iSum += ai[j - 1];\n\
	}\n\
	return iSum;\n\
}\n");
	AssertString("\
Output/UnboundedIndex/A.cpp:16:19: note: [UnboundedIndex] This index is the loop's counter + 1, and the loop runs the counter to the last of what it indexes: on that pass it reads past the end.  Stop the loop sooner, or test the index first.\n\
Output/UnboundedIndex/A.cpp:20:14: note: [UnboundedIndex] This index is the loop's counter - 1, and the loop starts the counter at 0: on its first pass it reads before the start.  Start the loop later, or test the index first.\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
  UnboundedIndex (review): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A loop stopping sooner; one starting later; an array the bound doesn't
// count (a sentinel's); an address; a pair's second; accesses an if tests, round or
// before.
//
//////////////////////////////////////////////////////////////////////////
void TestUnboundedIndexNotFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "UnboundedIndex");
	cText.AddWritten("Output/UnboundedIndex/A.cpp", "\
struct SArray\n\
{\n\
	int	ai[8];\n\
	int	NumElements(void);\n\
	int	Get(int i);\n\
};\n\
\n\
int Sum(SArray* pa, int* ai, int* aiOffsets, int iCount)\n\
{\n\
	int		i;\n\
	int		iSum;\n\
	int*	pi;\n\
\n\
	iSum = 0;\n\
	for (i = 0; i < pa->NumElements() - 1; i++)\n\
	{\n\
		iSum += pa->Get(i + 1);\n\
	}\n\
	for (i = 1; i < iCount; i++)\n\
	{\n\
		iSum += ai[i - 1];\n\
	}\n\
	for (i = 0; i < iCount; i++)\n\
	{\n\
		iSum += aiOffsets[i + 1];\n\
		pi = &ai[i + 1];\n\
	}\n\
	for (i = 0; i < pa->NumElements(); i += 2)\n\
	{\n\
		iSum += pa->Get(i + 1);\n\
	}\n\
	for (i = 0; i < pa->NumElements(); i++)\n\
	{\n\
		if (i + 1 < pa->NumElements())\n\
		{\n\
			iSum += pa->Get(i + 1);\n\
		}\n\
		if (i == 0)\n\
		{\n\
			continue;\n\
		}\n\
		iSum += ai[i - 1];\n\
	}\n\
	return iSum;\n\
}\n");
	AssertString("\
Analysed 1 files: 0 warnings, 0 for review, 0 suppressed.\n\
  UnboundedIndex (review): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUnboundedIndex(void)
{
	BeginTests();

	TestUnboundedIndexFound();
	TestUnboundedIndexNotFound();

	TestStatistics();
}
