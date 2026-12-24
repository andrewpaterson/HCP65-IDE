/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela GitLib

Codaphela GitLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela GitLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela GitLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "GitLib/GitGraph.h"
#include "GitLib/GitLog.h"
#include "TestLib/Assert.h"
#include "TestGitFixture.h"


//////////////////////////////////////////////////////////////////////////
//
// A row as text: its lanes, "*" the commit's, then its lines, each what it
// does and its lane: "| in", "past", "out".  "0* i0 o0 o1" is a merge in
// lane 0 that a line comes down to, its parents' lines leaving in lanes 0
// and 1.
//
//////////////////////////////////////////////////////////////////////////
static void AssertGraphRow(const char* szExpected, CGitGraph* pcGraph, size uiRow)
{
	CChars			sz;
	SGitGraphLine*	psLine;
	size			i;

	sz.Init();
	sz.Append(pcGraph->GetLane(uiRow))->Append('*');
	for (i = 0; i < pcGraph->NumLines(uiRow); i++)
	{
		psLine = pcGraph->GetLine(uiRow, i);
		sz.Append((psLine->eKind == GGL_Past) ? " p" : ((psLine->eKind == GGL_In) ? " i" : " o"))->Append(psLine->uiLane);
	}
	AssertString(szExpected, sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A straight history, then nothing left going on.
//
//////////////////////////////////////////////////////////////////////////
void TestGitGraphStraight(void)
{
	CGitGraph	cGraph;

	cGraph.Init();
	cGraph.Add("c", "b");
	cGraph.Add("b", "a");
	cGraph.Add("a", "");
	AssertSize(3, cGraph.NumRows());
	AssertGraphRow("0* o0", &cGraph, 0);
	AssertGraphRow("0* i0 o0", &cGraph, 1);
	AssertGraphRow("0* i0", &cGraph, 2);
	AssertInt(1, cGraph.GetWidth(1));
	AssertInt(cGraph.GetColour(0), cGraph.GetColour(2));

	//Another history after it, in the lane left free, a line of its own.
	cGraph.Add("z", "y");
	AssertGraphRow("0* o0", &cGraph, 3);
	AssertTrue(cGraph.GetColour(3) != cGraph.GetColour(2));

	cGraph.Clear();
	AssertSize(0, cGraph.NumRows());
	cGraph.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// m merges t into main (m b, a): t's line leaves to the right and joins
// a, which both were made from.
//
//////////////////////////////////////////////////////////////////////////
void TestGitGraphMerge(void)
{
	CGitGraph	cGraph;

	cGraph.Init();
	cGraph.Add("m", "b t");
	cGraph.Add("b", "a");
	cGraph.Add("t", "a");
	cGraph.Add("a", "");
	AssertGraphRow("0* o0 o1", &cGraph, 0);
	AssertInt(2, cGraph.GetWidth(0));
	AssertGraphRow("0* i0 p1 o0", &cGraph, 1);
	AssertGraphRow("1* p0 i1 o1", &cGraph, 2);
	AssertGraphRow("0* i0 i1", &cGraph, 3);
	AssertInt(cGraph.GetColour(0), cGraph.GetColour(1));
	AssertTrue(cGraph.GetColour(2) != cGraph.GetColour(1));
	AssertInt(cGraph.GetColour(2), cGraph.GetLine(3, 1)->uiColour);
	cGraph.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Two branches side by side, neither merged; a merge whose other parent
// has a lane already; and an octopus of three.
//
//////////////////////////////////////////////////////////////////////////
void TestGitGraphLanes(void)
{
	CGitGraph	cGraph;

	cGraph.Init();
	cGraph.Add("x", "a");
	cGraph.Add("y", "a");
	cGraph.Add("a", "");
	AssertGraphRow("0* o0", &cGraph, 0);
	AssertGraphRow("1* p0 o1", &cGraph, 1);
	AssertGraphRow("0* i0 i1", &cGraph, 2);

	cGraph.Clear();
	cGraph.Add("x", "a");
	cGraph.Add("m", "b a");
	cGraph.Add("b", "a");
	cGraph.Add("a", "");
	AssertGraphRow("1* p0 o1 o0", &cGraph, 1);
	AssertGraphRow("1* p0 i1 o1", &cGraph, 2);
	AssertGraphRow("0* i0 i1", &cGraph, 3);

	cGraph.Clear();
	cGraph.Add("o", "p q r");
	cGraph.Add("q", "");
	cGraph.Add("n", "p");
	cGraph.Add("r", "p");
	cGraph.Add("p", "");
	AssertGraphRow("0* o0 o1 o2", &cGraph, 0);
	AssertInt(3, cGraph.GetWidth(0));
	AssertGraphRow("1* p0 i1 p2", &cGraph, 1);
	AssertGraphRow("1* p0 p2 o1", &cGraph, 2);
	AssertGraphRow("2* p0 p1 i2 o2", &cGraph, 3);
	AssertGraphRow("0* i0 i1 i2", &cGraph, 4);
	cGraph.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever a log lists, a line that leaves a row at the bottom comes in at
// the top of the next in its lane and colour, and no lane has two.
//
//////////////////////////////////////////////////////////////////////////
void TestGitGraphJoins(void)
{
	CGitLog			cLog;
	SGitLogFilter	sFilter;
	CGitGraph		cGraph;
	SGitGraphLine*	psLine;
	CChars			szRoot;
	CChars			szName;
	int32			aiBottom[32];
	int32			aiNext[32];
	size			i;
	size			j;

	szRoot.Init();
	MakeTestGitRepository(&szRoot, "GitGraph");
	CommitTestGitFile(szRoot.Text(), "A.txt", "a\n", "First");
	for (i = 0; i < 4; i++)
	{
		szName.Init("topic");
		szName.Append((uint32)i);
		AssertTrue(RunTestGit(szRoot.Text(), "checkout", "-q", "-b", szName.Text(), NULL));
		CommitTestGitFile(szRoot.Text(), szName.Text(), "t\n", "Topic");
		AssertTrue(RunTestGit(szRoot.Text(), "checkout", "-q", "master", NULL));
		CommitTestGitFile(szRoot.Text(), "A.txt", szName.Text(), "Main");
		if (i != 2)
		{
			AssertTrue(RunTestGit(szRoot.Text(), "merge", "-q", "-m", "Merge", szName.Text(), NULL));
		}
		szName.Kill();
	}

	sFilter.Init();
	cLog.Init();
	AssertTrue(cLog.Run(szRoot.Text(), &sFilter));
	AssertSize(12, cLog.NumCommits());
	cGraph.Init();
	memset(aiBottom, -1, sizeof(aiBottom));
	for (i = 0; i < cLog.NumCommits(); i++)
	{
		cGraph.Add(cLog.GetCommit(i)->szHash.Text(), cLog.GetCommit(i)->szParents.Text());
		memset(aiNext, -1, sizeof(aiNext));
		for (j = 0; j < cGraph.NumLines(i); j++)
		{
			psLine = cGraph.GetLine(i, j);
			if (psLine->eKind != GGL_Out)
			{
				AssertInt(aiBottom[psLine->uiLane], (int32)psLine->uiColour);
				aiBottom[psLine->uiLane] = -1;
			}
			if (psLine->eKind != GGL_In)
			{
				aiNext[psLine->uiLane] = (int32)psLine->uiColour;
			}
		}
		for (j = 0; j < 32; j++)
		{
			AssertInt(-1, aiBottom[j]);
			aiBottom[j] = aiNext[j];
		}
	}
	for (j = 0; j < 32; j++)
	{
		AssertInt(-1, aiBottom[j]);
	}
	cGraph.Kill();
	cLog.Kill();
	sFilter.Kill();
	RemoveTestGitFolder(&szRoot);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestGitGraph(void)
{
	BeginTests();

	TestGitGraphStraight();
	TestGitGraphMerge();
	TestGitGraphLanes();
	TestGitGraphJoins();

	TestStatistics();
}

