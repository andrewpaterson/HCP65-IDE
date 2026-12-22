/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela InspectionLib

Codaphela InspectionLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela InspectionLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela InspectionLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/Chars.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "IndexLib/SourceText.h"
#include "IndexLib/WorkspaceIndex.h"
#include "Analysis.h"
#include "LayerViolation.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CLayerViolation::GetName(void)
{
	return "LayerViolation";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CLayerViolation::GetFinds(void)
{
	return "Projects whose files #include each other's headers, through any others: neither is below the other.  "
		"Each cycle is reported where it has the fewest #includes (the one project's #includes of the other's), "
		"at the first of them, with the way back round.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CLayerViolation::GetDo(void)
{
	return "Move what those #includes need into the project that has them, or into a project below both.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CLayerViolation::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// The projects' #includes of each other's files, then each cycle among
// them broken at its edge of fewest #includes, until none is left.
//
//////////////////////////////////////////////////////////////////////////
void CLayerViolation::Inspect(CAnalysis* pcAnalysis)
{
	SLayerEdge*	psEdge;
	SLayerEdge*	psFewest;
	CArrayInt	aiPath;
	CArrayInt	aiFewestPath;
	size		i;
	size		j;

	mpcAnalysis = pcAnalysis;
	mpcWorkspace = pcAnalysis->GetWorkspace();
	if (!mpcWorkspace || !pcAnalysis->GetFileTexts())
	{
		return;
	}
	masEdges.Init();
	FindEdges();
	for (;;)
	{
		if (mpcAnalysis->IsCancelled())
		{
			break;
		}
		//The edge with the fewest #includes of those in a cycle: its far project reaches back to its near one.
		psFewest = NULL;
		aiFewestPath.Init();
		for (i = 0; i < masEdges.NumElements(); i++)
		{
			psEdge = masEdges.Get(i);
			if (psEdge->bBroken || (psFewest && (psEdge->uiCount >= psFewest->uiCount)))
			{
				continue;
			}
			aiPath.Init();
			if (FindPath(psEdge->uiTo, psEdge->uiFrom, &aiPath))
			{
				psFewest = psEdge;
				aiFewestPath.ReInit();
				for (j = 0; j < aiPath.NumElements(); j++)
				{
					aiFewestPath.Add(aiPath.GetValue(j));
				}
			}
			aiPath.Kill();
		}
		if (!psFewest)
		{
			aiFewestPath.Kill();
			break;
		}
		Report(psFewest, &aiFewestPath);
		psFewest->bBroken = true;
		aiFewestPath.Kill();
	}
	for (i = 0; i < masEdges.NumElements(); i++)
	{
		masEdges.Get(i)->szFile.Kill();
		masEdges.Get(i)->szIncluded.Kill();
	}
	masEdges.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each #include in a project's file (an item of a project) of another
// project's file: one edge from the one project to the other, with its
// first #include and how many there are.  <> #includes, and those that
// find nothing or a file of no project, aren't edges.
//
//////////////////////////////////////////////////////////////////////////
void CLayerViolation::FindEdges(void)
{
	CTextFile				cFile;
	CArrayWorkspaceIncludes	asIncludes;
	SWorkspaceInclude*		psInclude;
	SLayerEdge*				psEdge;
	const char*				szFileName;
	const char*				szText;
	size					uiLength;
	size					uiFrom;
	size					uiTo;
	size					i;
	size					j;

	for (i = 0; i < mpcWorkspace->NumProjectFiles(); i++)
	{
		if (mpcAnalysis->IsCancelled())
		{
			break;
		}
		szFileName = mpcWorkspace->GetProjectFile(i);
		if (FindSourceFileKind(szFileName) == SFK_Other)
		{
			continue;
		}
		uiFrom = mpcWorkspace->FindProjectOfFile(szFileName);
		cFile.Init();
		if ((uiFrom != WORKSPACE_NO_PROJECT) && mpcAnalysis->GetFileTexts()->GetFileText(szFileName, &cFile, &szText, &uiLength))
		{
			asIncludes.Init();
			mpcWorkspace->FindIncludesInHeld(szFileName, szText, &asIncludes);
			for (j = 0; j < asIncludes.NumElements(); j++)
			{
				psInclude = asIncludes.Get(j);
				if (psInclude->bSystem || psInclude->szFileName.Empty())
				{
					continue;
				}
				uiTo = mpcWorkspace->FindProjectOfFile(psInclude->szFileName.Text());
				if ((uiTo == WORKSPACE_NO_PROJECT) || (uiTo == uiFrom))
				{
					continue;
				}
				psEdge = FindEdge(uiFrom, uiTo);
				if (!psEdge)
				{
					psEdge = masEdges.Add();
					psEdge->uiFrom = uiFrom;
					psEdge->uiTo = uiTo;
					psEdge->uiCount = 0;
					psEdge->szFile.Init(szFileName);
					psEdge->iLine = psInclude->iLine;
					psEdge->iColumn = (int32)(psInclude->uiNameStart - psInclude->uiLineStart);
					psEdge->szIncluded.Init(psInclude->szFileName);
					psEdge->bBroken = false;
				}
				psEdge->uiCount++;
			}
			KillWorkspaceIncludes(&asIncludes);
		}
		cFile.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SLayerEdge* CLayerViolation::FindEdge(size uiFrom, size uiTo)
{
	SLayerEdge*	psEdge;
	size		i;

	for (i = 0; i < masEdges.NumElements(); i++)
	{
		psEdge = masEdges.Get(i);
		if ((psEdge->uiFrom == uiFrom) && (psEdge->uiTo == uiTo))
		{
			return psEdge;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The shortest way from project uiFrom to uiTo along the edges not yet
// broken (breadth first), its projects from uiFrom to uiTo.  False if
// there is none.
//
//////////////////////////////////////////////////////////////////////////
bool CLayerViolation::FindPath(size uiFrom, size uiTo, CArrayInt* paiDest)
{
	CArrayInt	aiQueue;
	CArrayInt	aiParent;		//Each project's project before it on the way, -2 if not reached.
	SLayerEdge*	psEdge;
	size		uiHead;
	size		i;
	int			iAt;
	bool		bFound;

	aiQueue.Init();
	aiParent.Init();
	for (i = 0; i < mpcWorkspace->NumProjects(); i++)
	{
		aiParent.Add(-2);
	}
	aiQueue.Add((int)uiFrom);
	aiParent.SetValue(uiFrom, -1);
	bFound = (uiFrom == uiTo);
	for (uiHead = 0; (uiHead < aiQueue.NumElements()) && !bFound; uiHead++)
	{
		iAt = aiQueue.GetValue(uiHead);
		for (i = 0; (i < masEdges.NumElements()) && !bFound; i++)
		{
			psEdge = masEdges.Get(i);
			if (psEdge->bBroken || (psEdge->uiFrom != (size)iAt) || (aiParent.GetValue(psEdge->uiTo) != -2))
			{
				continue;
			}
			aiParent.SetValue(psEdge->uiTo, iAt);
			aiQueue.Add((int)psEdge->uiTo);
			bFound = (psEdge->uiTo == uiTo);
		}
	}
	if (bFound)
	{
		for (iAt = (int)uiTo; iAt != -1; iAt = aiParent.GetValue((size)iAt))
		{
			paiDest->InsertAt(iAt, 0);
		}
	}
	aiParent.Kill();
	aiQueue.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The edge that breaks a cycle, at its first #include, with the way back
// round (paiPath, from the edge's far project to its near one).
//
//////////////////////////////////////////////////////////////////////////
void CLayerViolation::Report(SLayerEdge* psEdge, CArrayInt* paiPath)
{
	CFileUtil	cFileUtil;
	CChars		szMessage;
	CChars		szName;
	size		i;

	szName.Init();
	cFileUtil.GetFileName(&szName, psEdge->szIncluded.Text());
	szMessage.Init();
	szMessage.Append(mpcWorkspace->GetProjectName(psEdge->uiFrom))->Append(" #includes ")->Append(mpcWorkspace->GetProjectName(psEdge->uiTo));
	szMessage.Append("'s ")->Append(szName);
	if (psEdge->uiCount > 1)
	{
		szMessage.Append(" here and in ")->Append((int32)(psEdge->uiCount - 1))->Append((psEdge->uiCount == 2) ? " more #include" : " more #includes");
	}
	szMessage.Append(", but ")->Append(mpcWorkspace->GetProjectName(psEdge->uiTo))->Append(" reaches ")->Append(mpcWorkspace->GetProjectName(psEdge->uiFrom));
	szMessage.Append(" too (");
	for (i = 0; i < paiPath->NumElements(); i++)
	{
		if (i > 0)
		{
			szMessage.Append(" > ");
		}
		szMessage.Append(mpcWorkspace->GetProjectName((size)paiPath->GetValue(i)));
	}
	szMessage.Append("): neither is below the other.  Of the cycle's #includes these are the fewest: move what they need into ");
	szMessage.Append(mpcWorkspace->GetProjectName(psEdge->uiFrom))->Append(", or below both.");
	mpcAnalysis->AddFinding(this, psEdge->szFile.Text(), psEdge->iLine, psEdge->iColumn, szMessage.Text());
	szMessage.Kill();
	szName.Kill();
}
