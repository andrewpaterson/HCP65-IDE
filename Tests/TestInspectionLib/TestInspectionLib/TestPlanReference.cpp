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
#include "InspectionLib/PlanReference.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A plan named in a // comment, with a step, and on a block comment's
// second line, with digits, is reported where its name starts; once for
// a line naming two.  A plan of the projects named without ".txt" with
// an item after it, and one in a test's file.  Not one in a string, the
// word plan, Plan.txt alone, a .txt that isn't a plan's, a plan without
// ".txt" and no item, one the projects haven't, one in a string's text
// spliced onto lines of its own (a test's input), nor one in a page.
//
//////////////////////////////////////////////////////////////////////////
void TestPlanReferenceFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "PlanReference");
	cText.mcAnalysis.AddItem("Output/PlanReference/Kernal/ThreadsPlan.txt");
	cText.mcAnalysis.AddItem("Output/PlanReference/Kernal/Threads.txt");
	cText.AddWritten("Output/PlanReference/A.cpp", "\
//The boards' threads, as MultiprocessingPlan.txt B8 has them.\n\
int Boards(void);\n\
/* The cards' images\n\
   (CardsPlan2.txt step 4, and DocsPlan.txt).  */\n\
const char* Name(void) { return \"KernalPlan.txt\"; }\n\
//The plan says so; Plan.txt; Notes.txt; PlanB.txt; DocsPlan.txtx.\n\
int Cards(void);\n\
//Waiting on a word (ThreadsPlan's T4: a futex), as ThreadsPlan step 2 says.\n\
int Wait(void);\n\
//ThreadsPlan alone; ThreadsPlan.cpp; OtherPlan step 2; ThreadsPlan t4; Threads T4.\n\
int Alone(void);\n\
const char* gszText = \"\\\n\
//As SplicedPlan.txt says.\\n\\\n\
\";\n\
int After(void);  //As AfterPlan.txt says.\n");
	cText.AddWritten("Output/PlanReference/Tests/B.cpp", "\
//As TestsPlan.txt asks.\n\
int Tests(void);\n");
	cText.AddWrittenPage("Output/PlanReference/Docs/design.md", "\
# Design\n\
\n\
- [`Boards`] kept (2026-12-11, // `DesignPlan.txt` Q1).\n", "Boards", CPPSK_Function);

	AssertString("\
Output/PlanReference/A.cpp:1:27: warning: [PlanReference] The comment cites MultiprocessingPlan.txt, a plan: a reader without it can't follow the comment, nor one who comes after it is finished.  Say what it means in the comment's own words, or name the design page.\n\
Output/PlanReference/A.cpp:4:5: warning: [PlanReference] The comment cites CardsPlan2.txt, a plan: a reader without it can't follow the comment, nor one who comes after it is finished.  Say what it means in the comment's own words, or name the design page.\n\
Output/PlanReference/A.cpp:8:22: warning: [PlanReference] The comment cites ThreadsPlan, a plan: a reader without it can't follow the comment, nor one who comes after it is finished.  Say what it means in the comment's own words, or name the design page.\n\
Output/PlanReference/A.cpp:15:24: warning: [PlanReference] The comment cites AfterPlan.txt, a plan: a reader without it can't follow the comment, nor one who comes after it is finished.  Say what it means in the comment's own words, or name the design page.\n\
Output/PlanReference/Tests/B.cpp:1:6: warning: [PlanReference] The comment cites TestsPlan.txt, a plan: a reader without it can't follow the comment, nor one who comes after it is finished.  Say what it means in the comment's own words, or name the design page.\n\
Analysed 3 files: 5 warnings, 0 for review, 0 suppressed.\n\
  PlanReference (warning): 5\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The words FindPlanName takes for a plan's name, and what it doesn't.
//
//////////////////////////////////////////////////////////////////////////
void TestPlanReferenceFindPlanName(void)
{
	CChars	sz;
	size	uiStart;
	char	szAtEnd[] = "In CodePlan.txt";

	AssertTrue(CPlanReference::FindPlanName("As W65Plan12.txt says", 21, &uiStart, &sz));
	AssertString("W65Plan12.txt", sz.Text());
	AssertSize(3, uiStart);
	sz.Kill();
	AssertTrue(CPlanReference::FindPlanName(szAtEnd, 15, &uiStart, &sz));
	AssertString("CodePlan.txt", sz.Text());
	sz.Kill();
	AssertFalse(CPlanReference::FindPlanName("In CodePlan.txt", 14, &uiStart, &sz));
	AssertFalse(CPlanReference::FindPlanName("Plan.txt", 8, &uiStart, &sz));
	AssertFalse(CPlanReference::FindPlanName("CodePlan.cpp", 12, &uiStart, &sz));
	AssertFalse(CPlanReference::FindPlanName("CodePlans.txt", 13, &uiStart, &sz));
	AssertFalse(CPlanReference::FindPlanName("the plan.txt", 12, &uiStart, &sz));
}


//////////////////////////////////////////////////////////////////////////
//
// What IsItemAfter takes for a plan's step, question or item after a
// plan's name, and what it doesn't.
//
//////////////////////////////////////////////////////////////////////////
void TestPlanReferenceIsItemAfter(void)
{
	AssertTrue(CPlanReference::IsItemAfter("Plan T4", 7, 4));
	AssertTrue(CPlanReference::IsItemAfter("Plan's E1a", 10, 4));
	AssertTrue(CPlanReference::IsItemAfter("Plan step 3", 11, 4));
	AssertTrue(CPlanReference::IsItemAfter("Plan questions", 14, 4));
	AssertFalse(CPlanReference::IsItemAfter("Plan", 4, 4));
	AssertFalse(CPlanReference::IsItemAfter("Plan T", 6, 4));
	AssertFalse(CPlanReference::IsItemAfter("Plan ABC1", 9, 4));
	AssertFalse(CPlanReference::IsItemAfter("Plan t4", 7, 4));
	AssertFalse(CPlanReference::IsItemAfter("Plan  T4", 8, 4));
	AssertFalse(CPlanReference::IsItemAfter("Plan stepping", 13, 4));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPlanReference(void)
{
	BeginTests();

	TestPlanReferenceFound();
	TestPlanReferenceFindPlanName();
	TestPlanReferenceIsItemAfter();

	TestStatistics();
}
