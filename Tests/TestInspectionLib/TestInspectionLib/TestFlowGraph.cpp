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
#include "CppCompilerLib/CPPPreprocessor.h"
#include "CppCompilerLib/CppTokeniser.h"
#include "CppCompilerLib/CppParser.h"
#include "CppCompilerLib/CPPSemanticPass.h"
#include "CppCompilerLib/CPPSyntaxes.h"
#include "CppCompilerLib/TranslationUnit.h"
#include "InspectionLib/FlowGraph.h"
#include "TestLib/Assert.h"


//Every function definition in a tree, in order.
class CTestFlowFunctions : public CCPPSyntaxChildVisitor
{
public:
	CArraySyntax	apcFunctions;

	void	Visit(CCPPSyntax* pcChild) override
	{
		if (pcChild->GetKind() == CPPS_FunctionDefinition)
		{
			apcFunctions.Add(pcChild);
			return;
		}
		pcChild->VisitFields(this);
	}
};


//////////////////////////////////////////////////////////////////////////
//
// szSource's first function's graph, printed (CFlowGraph::Print), with
// "falls off B<n>" if the body's end is reached.
//
//////////////////////////////////////////////////////////////////////////
static char* PrintFlowGraph(const char* szSource, CChars* pszDest)
{
	CTranslationUnit	cFile;
	CCPPPreprocessor	cPreprocessor;
	CCPPTokeniser		cTokeniser;
	CCPPSyntaxTree		cTree;
	CCPPParser			cParser;
	CCPPSemanticPass	cPass;
	CTestFlowFunctions	cFunctions;
	CFlowGraph			cGraph;

	pszDest->Init();
	cFile.Init((char*)"Output/FlowGraph/A.cpp", NULL, false);
	cFile.SetContents((char*)szSource);
	cPreprocessor.Init(NULL);
	AssertTrue(cPreprocessor.PreprocessTranslationUnit(&cFile));
	cPreprocessor.Kill();
	cTokeniser.Init();
	AssertTrue(cTokeniser.Tokenise(cFile.GetTokens()));
	cTree.Init(&cTokeniser);
	cParser.Init(&cTokeniser, &cTree);
	cParser.Parse();
	cParser.Kill();
	cPass.Init();
	cPass.Check(&cTree);

	cFunctions.apcFunctions.Init();
	cFunctions.Visit(cTree.GetRoot());
	if (cFunctions.apcFunctions.NumElements() > 0)
	{
		if (cGraph.Init((CCPPSyntaxFunctionDefinition*)cFunctions.apcFunctions.GetPtr(0), &cTokeniser))
		{
			cGraph.Print(pszDest);
			if (cGraph.GetFallsOff() >= 0)
			{
				pszDest->Append("falls off B");
				pszDest->Append(cGraph.GetFallsOff());
				pszDest->AppendNewLine();
			}
		}
		cGraph.Kill();
	}
	cFunctions.apcFunctions.Kill();

	cPass.Kill();
	cTree.Kill();
	cTokeniser.Kill();
	cFile.Kill();
	return pszDest->Text();
}


//////////////////////////////////////////////////////////////////////////
//
// An if and its else join; a return goes to the exit (B1) and what is
// after it isn't reached.
//
//////////////////////////////////////////////////////////////////////////
void TestFlowGraphIf(void)
{
	CChars	sz;

	AssertString("\
B0: -> 2\n\
B1:\n\
B2: [b] [a > 0] -> 3 4\n\
B3: [b = 1] -> 6\n\
B4: [return 0 ;] -> 1\n\
B6: [return b ;] -> 1\n", PrintFlowGraph("\
int F(int a)\n\
{\n\
	int b;\n\
\n\
	if (a > 0)\n\
	{\n\
		b = 1;\n\
	}\n\
	else\n\
	{\n\
		return 0;\n\
	}\n\
	return b;\n\
}\n", &sz));
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A while's break leaves it, its continue goes back to the test; a
// do's test is after its body; a for's increment is where continue goes.
//
//////////////////////////////////////////////////////////////////////////
void TestFlowGraphLoops(void)
{
	CChars	sz;

	AssertString("\
B0: -> 2\n\
B1:\n\
B2: [i] -> 3\n\
B3: [a > 0] -> 4 5\n\
B4: -> 10\n\
B5: [a == 5] -> 6 8\n\
B6: -> 4\n\
B8: [a --] -> 3\n\
B10: [a ++] -> 11\n\
B11: [a < 10] -> 10 12\n\
B12: [i = 0] -> 13\n\
B13: [i < a] -> 15 16\n\
B14: [i ++] -> 13\n\
B15: -> 1\n\
B16: -> 14\n\
falls off B15\n", PrintFlowGraph("\
void F(int a)\n\
{\n\
	int i;\n\
\n\
	while (a > 0)\n\
	{\n\
		if (a == 5)\n\
		{\n\
			break;\n\
		}\n\
		a--;\n\
		continue;\n\
	}\n\
	do\n\
	{\n\
		a++;\n\
	} while (a < 10);\n\
	for (i = 0; i < a; i++)\n\
	{\n\
		continue;\n\
	}\n\
}\n", &sz));
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A switch's cases are reached from its test and fall into each other;
// with no default the test goes on past it.  A goto goes to its label.
//
//////////////////////////////////////////////////////////////////////////
void TestFlowGraphSwitch(void)
{
	CChars	sz;

	AssertString("\
B0: -> 2\n\
B1:\n\
B2: [a] -> 5 6 3\n\
B3: [a == 3] -> 8 10\n\
B5: [a = 2] -> 6\n\
B6: [a = 3] -> 3\n\
B8: -> 11\n\
B10: [a = 4] -> 11\n\
B11: [return a ;] -> 1\n", PrintFlowGraph("\
int F(int a)\n\
{\n\
	switch (a)\n\
	{\n\
	case 1:\n\
		a = 2;\n\
	case 2:\n\
		a = 3;\n\
		break;\n\
	}\n\
	if (a == 3)\n\
	{\n\
		goto Done;\n\
	}\n\
	a = 4;\n\
Done:\n\
	return a;\n\
}\n", &sz));
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFlowGraph(void)
{
	BeginTests();

	TestFlowGraphIf();
	TestFlowGraphLoops();
	TestFlowGraphSwitch();

	TestStatistics();
}
