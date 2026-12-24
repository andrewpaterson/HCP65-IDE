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
#include "BaseLib/StringHelper.h"
#include "GitGraph.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGitGraph::Init(void)
{
	maszLanes.Init();
	mauiColours.Init();
	muiNextColour = 0;
	masLines.Init();
	mauiRowStarts.Init();
	mauiRowLanes.Init();
	mauiRowColours.Init();
	mauiRowWidths.Init();
}


void CGitGraph::Kill(void)
{
	mauiRowWidths.Kill();
	mauiRowColours.Kill();
	mauiRowLanes.Kill();
	mauiRowStarts.Kill();
	masLines.Kill();
	mauiColours.Kill();
	maszLanes.Kill();
}


void CGitGraph::Clear(void)
{
	Kill();
	Init();
}


//////////////////////////////////////////////////////////////////////////
//
// The next row: the commit szHash, whose parents are szParents, their
// hashes with a space between, "" for none.
//
//////////////////////////////////////////////////////////////////////////
void CGitGraph::Add(const char* szHash, const char* szParents)
{
	CArrayChars	aszParents;
	size		uiLane;
	size		uiParentLane;
	size		uiWidth;
	uint32		uiColour;
	size		i;
	bool		bExpected;

	mauiRowStarts.Add(masLines.NumElements());
	uiLane = FindLane(szHash);
	bExpected = uiLane != MAX_SIZE;
	if (!bExpected)
	{
		uiLane = FindLane("");
		mauiColours.SetValue(uiLane, muiNextColour++);
	}
	uiColour = mauiColours.GetValue(uiLane);

	//What comes in at the top: to the commit, or past it.
	for (i = 0; i < maszLanes.NumElements(); i++)
	{
		if (StringCompare(maszLanes.GetText(i), szHash) == 0)
		{
			AddLine(GGL_In, i);
			maszLanes.Get(i)->Clear();
		}
		else if (maszLanes.GetText(i)[0] != '\0')
		{
			AddLine(GGL_Past, i);
		}
	}

	//What goes out at the bottom.
	aszParents.Init();
	if (szParents[0] != '\0')
	{
		aszParents.Split(szParents, ' ');
	}
	for (i = 0; i < aszParents.NumElements(); i++)
	{
		uiParentLane = (i == 0) ? uiLane : FindLane(aszParents.GetText(i));
		if (uiParentLane == MAX_SIZE)
		{
			uiParentLane = FindLane("");
			mauiColours.SetValue(uiParentLane, muiNextColour++);
		}
		maszLanes.Get(uiParentLane)->Set(aszParents.GetText(i));
		AddLine(GGL_Out, uiParentLane);
	}
	aszParents.Kill();

	uiWidth = uiLane + 1;
	for (i = mauiRowStarts.GetValue(mauiRowStarts.NumElements() - 1); i < masLines.NumElements(); i++)
	{
		uiWidth = (masLines.Get(i)->uiLane + 1 > uiWidth) ? masLines.Get(i)->uiLane + 1 : uiWidth;
	}
	mauiRowLanes.Add((uint32)uiLane);
	mauiRowColours.Add(uiColour);
	mauiRowWidths.Add((uint32)uiWidth);
}


//////////////////////////////////////////////////////////////////////////
//
// The first lane going to szHash, MAX_SIZE if none is; or with "" the
// first that is free, a new one if there is none.
//
//////////////////////////////////////////////////////////////////////////
size CGitGraph::FindLane(const char* szHash)
{
	size	i;

	for (i = 0; i < maszLanes.NumElements(); i++)
	{
		if (StringCompare(maszLanes.GetText(i), szHash) == 0)
		{
			return i;
		}
	}
	if (szHash[0] != '\0')
	{
		return MAX_SIZE;
	}
	maszLanes.Add("");
	mauiColours.Add(0);
	return maszLanes.NumElements() - 1;
}


void CGitGraph::AddLine(EGitGraphLine eKind, size uiLane)
{
	SGitGraphLine*	psLine;

	psLine = masLines.Add();
	psLine->eKind = eKind;
	psLine->uiLane = (uint32)uiLane;
	psLine->uiColour = mauiColours.GetValue(uiLane);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CGitGraph::NumLines(size uiRow)
{
	size	uiEnd;

	uiEnd = (uiRow + 1 < NumRows()) ? mauiRowStarts.GetValue(uiRow + 1) : masLines.NumElements();
	return uiEnd - mauiRowStarts.GetValue(uiRow);
}


size CGitGraph::NumRows(void) const { return mauiRowStarts.NumElements(); }
uint32 CGitGraph::GetLane(size uiRow) { return mauiRowLanes.GetValue(uiRow); }
uint32 CGitGraph::GetColour(size uiRow) { return mauiRowColours.GetValue(uiRow); }
uint32 CGitGraph::GetWidth(size uiRow) { return mauiRowWidths.GetValue(uiRow); }
SGitGraphLine* CGitGraph::GetLine(size uiRow, size uiLine) { return masLines.Get(mauiRowStarts.GetValue(uiRow) + uiLine); }

