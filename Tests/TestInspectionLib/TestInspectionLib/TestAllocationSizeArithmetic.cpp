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
// A product of two parameters allocated is reported; a sizeof times a
// count, and a product one of whose factors is tested, aren't.
//
//////////////////////////////////////////////////////////////////////////
void TestAllocationSizeArithmeticFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "AllocationSizeArithmetic");
	cText.AddWritten("Output/AllocationSizeArithmetic/A.cpp", "\
void* malloc(unsigned long ul);\n\
int* Grid(int iWidth, int iHeight)\n\
{\n\
	return (int*)malloc(iWidth * iHeight * sizeof(int));\n\
}\n\
int* Row(int iWidth)\n\
{\n\
	return (int*)malloc((unsigned long)sizeof(int) * iWidth);\n\
}\n\
int* Checked(int iWidth, int iHeight)\n\
{\n\
	if (iWidth > 1000)\n\
	{\n\
		return 0;\n\
	}\n\
	return (int*)malloc(iWidth * iHeight);\n\
}\n");

	AssertString("\
Output/AllocationSizeArithmetic/A.cpp:4:2: note: [AllocationSizeArithmetic] This allocation's size multiplies values that aren't constants, and nothing here tests that the product fits: a large count wraps to a small buffer.  Test it against SIZE_MAX / the other first.\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  AllocationSizeArithmetic (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestAllocationSizeArithmetic(void)
{
	BeginTests();

	TestAllocationSizeArithmeticFound();

	TestStatistics();
}

