/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela HCP65IDE

Codaphela HCP65IDE is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela HCP65IDE is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela HCP65IDE.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "StandardLib/ClassDefines.h"
#include "IDEGitGraphDraw.h"


#define IDE_GIT_GRAPH_LANE			14		//Pixels across a lane, its line down the middle.
#define IDE_GIT_GRAPH_MOST_LANES	20		//Those further right aren't drawn, so the subjects can be read.
#define IDE_GIT_GRAPH_GAP			4		//After the last lane.
#define IDE_GIT_GRAPH_LINE			2.0
#define IDE_GIT_GRAPH_DOT			4.0		//A commit's radius.


//A branch's line takes the next of them.
static const uint32 gauiIDEGitGraphColours[] =
{
	0x5C96F2, 0x6AAB73, 0xE0A04A, 0xB389C5, 0xD9615D, 0x4DB6AC, 0xC9B458, 0x9AA7B8,
};


#define IDE_GIT_GRAPH_NUM_COLOURS	(sizeof(gauiIDEGitGraphColours) / sizeof(gauiIDEGitGraphColours[0]))


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitGraphDraw::Init(void)
{
	PreInit();
	CTreeRowDraw::Init();
	mcGraph.Init();
	PostInit();
}


void CIDEGitGraphDraw::Class(void)
{
	CTreeRowDraw::Class();
	U_Unknown(CGitGraph, mcGraph);
}


void CIDEGitGraphDraw::Free(void) { mcGraph.Kill(); }
CGitGraph* CIDEGitGraphDraw::GetGraph(void) { return &mcGraph; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CIDEGitGraphDraw::GetRowDrawWidth(int32 iNode)
{
	uint32	uiLanes;

	if ((size)iNode >= mcGraph.NumRows())
	{
		return 0;
	}
	uiLanes = mcGraph.GetWidth((size)iNode);
	uiLanes = (uiLanes > IDE_GIT_GRAPH_MOST_LANES) ? IDE_GIT_GRAPH_MOST_LANES : uiLanes;
	return (int32)uiLanes * IDE_GIT_GRAPH_LANE + IDE_GIT_GRAPH_GAP;
}


//////////////////////////////////////////////////////////////////////////
//
// The lines, then the commit's dot over them.  A line to the commit or
// from it is straight, so in another lane it slants.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitGraphDraw::DrawRow(int32 iNode, CImageDraw* pcDraw, SInt32Vec2 sOrigin, int32 iHeight)
{
	SGitGraphLine*	psLine;
	float64			fCommitX;
	float64			fCommitY;
	float64			fX;
	size			uiRow;
	size			i;

	uiRow = (size)iNode;
	if (uiRow >= mcGraph.NumRows())
	{
		return;
	}
	fCommitX = sOrigin.x + (mcGraph.GetLane(uiRow) + 0.5) * IDE_GIT_GRAPH_LANE;
	fCommitY = sOrigin.y + iHeight * 0.5;
	for (i = 0; i < mcGraph.NumLines(uiRow); i++)
	{
		psLine = mcGraph.GetLine(uiRow, i);
		fX = sOrigin.x + (psLine->uiLane + 0.5) * IDE_GIT_GRAPH_LANE;
		SetLineColour(pcDraw, psLine->uiColour);
		if (psLine->eKind == GGL_Past)
		{
			pcDraw->DrawStroke(fX, sOrigin.y, fX, sOrigin.y + iHeight, IDE_GIT_GRAPH_LINE);
		}
		else if (psLine->eKind == GGL_In)
		{
			pcDraw->DrawStroke(fX, sOrigin.y, fCommitX, fCommitY, IDE_GIT_GRAPH_LINE);
		}
		else
		{
			pcDraw->DrawStroke(fCommitX, fCommitY, fX, sOrigin.y + iHeight, IDE_GIT_GRAPH_LINE);
		}
	}
	SetLineColour(pcDraw, mcGraph.GetColour(uiRow));
	pcDraw->DrawCircle(fCommitX, fCommitY, IDE_GIT_GRAPH_DOT);
}


void CIDEGitGraphDraw::SetLineColour(CImageDraw* pcDraw, uint32 uiColour)
{
	uint32	uiRGB;

	uiRGB = gauiIDEGitGraphColours[uiColour % IDE_GIT_GRAPH_NUM_COLOURS];
	pcDraw->SetColour(Set32BitColour((uint8)(uiRGB >> 16), (uint8)(uiRGB >> 8), (uint8)uiRGB, (uint8)0xFF));
}

