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
#include <string.h>
#include <stdlib.h>
#include "BaseLib/StringHelper.h"
#include "BaseLib/ArrayChars.h"
#include "IndexLib/WorkspaceIndex.h"
#include "IDEMessageOutput.h"
#include "IDEProblemList.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEProblemList::Init(void)
{
	masProblems.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEProblemList::Kill(void)
{
	Clear();
	masProblems.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEProblemList::Clear(void)
{
	size	i;

	for (i = 0; i < masProblems.NumElements(); i++)
	{
		masProblems.Get(i)->szMessage.Kill();
	}
	masProblems.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// The problems become pcSource's, which is left empty.
//
//////////////////////////////////////////////////////////////////////////
void CIDEProblemList::TakeFrom(CIDEProblemList* pcSource)
{
	size			i;
	SIDEProblem*	psProblem;

	Clear();
	for (i = 0; i < pcSource->NumProblems(); i++)
	{
		psProblem = pcSource->Get(i);
		Add(psProblem->iLine, psProblem->iColumn, psProblem->bWarning, psProblem->szMessage.Text());
	}
	pcSource->Clear();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEProblemList::Add(int32 iLine, int32 iColumn, bool bWarning, const char* szMessage)
{
	SIDEProblem*	psProblem;

	psProblem = masProblems.Add();
	psProblem->iLine = iLine;
	psProblem->iColumn = iColumn;
	psProblem->bWarning = bWarning;
	psProblem->szMessage.Init(szMessage);
}


//////////////////////////////////////////////////////////////////////////
//
// A unit's problems in one file (CParsedUnit::FindProblems), added.
//
//////////////////////////////////////////////////////////////////////////
void CIDEProblemList::AddUnitProblems(CArrayUnitProblems* pasProblems)
{
	SUnitProblem*	psProblem;
	size			i;

	for (i = 0; i < pasProblems->NumElements(); i++)
	{
		psProblem = pasProblems->Get(i);
		Add(psProblem->iLine, psProblem->iColumn, psProblem->bWarning, psProblem->szMessage.Text());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Errors first, then warnings; each in the order they are in the file.
//
//////////////////////////////////////////////////////////////////////////
static int CompareIDEProblems(const void* pv1, const void* pv2)
{
	SIDEProblem*	ps1;
	SIDEProblem*	ps2;

	ps1 = (SIDEProblem*)pv1;
	ps2 = (SIDEProblem*)pv2;
	if (ps1->bWarning != ps2->bWarning)
	{
		return ps1->bWarning ? 1 : -1;
	}
	if (ps1->iLine != ps2->iLine)
	{
		return (ps1->iLine < ps2->iLine) ? -1 : 1;
	}
	if (ps1->iColumn != ps2->iColumn)
	{
		return (ps1->iColumn < ps2->iColumn) ? -1 : 1;
	}
	return 0;
}


void CIDEProblemList::Sort(void)
{
	masProblems.QuickSort(CompareIDEProblems);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CIDEProblemList::NumProblems(void) const { return masProblems.NumElements(); }
SIDEProblem* CIDEProblemList::Get(size uiIndex) { return masProblems.Get(uiIndex); }


size CIDEProblemList::NumErrors(void)
{
	size	i;
	size	uiErrors;

	uiErrors = 0;
	for (i = 0; i < masProblems.NumElements(); i++)
	{
		uiErrors += masProblems.Get(i)->bWarning ? 0 : 1;
	}
	return uiErrors;
}


size CIDEProblemList::NumWarnings(void) { return NumProblems() - NumErrors(); }


