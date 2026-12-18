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
// A pointer dereferenced, indexed and an integer divided by with no test
// first, each passed NULL or 0 by a call.
//
//////////////////////////////////////////////////////////////////////////
void TestUnguardedParameterFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "UnguardedParameter");
	cText.AddWritten("Output/UnguardedParameter/A.cpp", "\
#define NULL 0\n\
\n\
struct SNode\n\
{\n\
	int	iValue;\n\
	int	aiValues[4];\n\
};\n\
\n\
int Value(SNode* psNode)\n\
{\n\
	return psNode->iValue;\n\
}\n\
\n\
int First(int* piValues, int iCount)\n\
{\n\
	int	i;\n\
\n\
	i = 0;\n\
	return piValues[i];\n\
}\n\
\n\
int Ratio(int iTotal, int iCount)\n\
{\n\
	return iTotal / iCount;\n\
}\n\
\n\
void Callers(int* pi)\n\
{\n\
	Value(NULL);\n\
	First(NULL, 2);\n\
	Ratio(4, 0);\n\
}\n");
	AssertString("\
Output/UnguardedParameter/A.cpp:11:9: note: [UnguardedParameter] psNode is dereferenced here with nothing testing it first, and a call passes it NULL (Output/UnguardedParameter/A.cpp:29).  Test it first, or make the caller pass something it can use.\n\
Output/UnguardedParameter/A.cpp:19:9: note: [UnguardedParameter] piValues is dereferenced here with nothing testing it first, and a call passes it NULL (Output/UnguardedParameter/A.cpp:30).  Test it first, or make the caller pass something it can use.\n\
Output/UnguardedParameter/A.cpp:24:18: note: [UnguardedParameter] iCount is divided by here with nothing testing it first, and a call passes it 0 (Output/UnguardedParameter/A.cpp:31).  Test it first, or make the caller pass something it can use.\n\
Analysed 1 files: 0 warnings, 3 for review, 0 suppressed.\n\
  UnguardedParameter (review): 3\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each tested first (if, &&, ?:) or set; one another parameter's condition
// controls, or a copy of it; one tested through a copy; one no call passes NULL; one
// passed 0 in another argument.
//
//////////////////////////////////////////////////////////////////////////
void TestUnguardedParameterNotFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "UnguardedParameter");
	cText.AddWritten("Output/UnguardedParameter/A.cpp", "\
#define NULL 0\n\
\n\
struct SNode\n\
{\n\
	int	iValue;\n\
};\n\
\n\
int Tested(SNode* psNode)\n\
{\n\
	if (psNode == NULL)\n\
	{\n\
		return 0;\n\
	}\n\
	return psNode->iValue;\n\
}\n\
\n\
int Anded(SNode* psNode)\n\
{\n\
	return psNode && psNode->iValue;\n\
}\n\
\n\
int Chosen(SNode* psNode)\n\
{\n\
	return psNode ? psNode->iValue : 0;\n\
}\n\
\n\
int Set(SNode* psNode, SNode* psOther)\n\
{\n\
	psNode = psOther;\n\
	return 1;\n\
}\n\
\n\
int Flagged(SNode* psNode, bool bUse)\n\
{\n\
	if (bUse)\n\
	{\n\
		return psNode->iValue;\n\
	}\n\
	return 0;\n\
}\n\
\n\
int Copied(SNode* psNode, SNode* psOther)\n\
{\n\
	SNode*	ps;\n\
	bool	bOther;\n\
\n\
	ps = psNode;\n\
	bOther = psOther != NULL;\n\
	if (ps == NULL)\n\
	{\n\
		return 0;\n\
	}\n\
	if (bOther)\n\
	{\n\
		return psNode->iValue + psOther->iValue;\n\
	}\n\
	return psNode->iValue;\n\
}\n\
\n\
int Never(SNode* psNode)\n\
{\n\
	return psNode->iValue;\n\
}\n\
\n\
int Ratio(int iTotal, int iCount)\n\
{\n\
	return iTotal / iCount;\n\
}\n\
\n\
void Callers(SNode* ps)\n\
{\n\
	Tested(NULL);\n\
	Anded(NULL);\n\
	Chosen(NULL);\n\
	Set(NULL, NULL);\n\
	Flagged(NULL, false);\n\
	Copied(NULL, NULL);\n\
	Never(ps);\n\
	Ratio(0, 4);\n\
}\n");
	AssertString("\
Analysed 1 files: 0 warnings, 0 for review, 0 suppressed.\n\
  UnguardedParameter (review): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestUnguardedParameter(void)
{
	BeginTests();

	TestUnguardedParameterFound();
	TestUnguardedParameterNotFound();

	TestStatistics();
}
