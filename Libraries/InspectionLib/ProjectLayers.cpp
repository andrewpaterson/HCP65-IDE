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
#include "BaseLib/TextFile.h"
#include "IndexLib/SourceText.h"
#include "IndexLib/WorkspaceIndex.h"
#include "Analysis.h"
#include "ProjectLayers.h"


//////////////////////////////////////////////////////////////////////////
//
// pcAnalysis has a workspace and its files' texts.
//
//////////////////////////////////////////////////////////////////////////
void CProjectLayers::Init(CAnalysis* pcAnalysis)
{
	mpcAnalysis = pcAnalysis;
	mpcWorkspace = pcAnalysis->GetWorkspace();
	masEdges.Init();
	maiReached.Init();
	FindEdges();
	FindReached();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CProjectLayers::Kill(void)
{
	size	i;

	maiReached.Kill();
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
void CProjectLayers::FindEdges(void)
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
SLayerEdge* CProjectLayers::FindEdge(size uiFrom, size uiTo)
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
// Which projects each project reaches along the edges, itself with them.
//
//////////////////////////////////////////////////////////////////////////
void CProjectLayers::FindReached(void)
{
	CArrayInt	aiQueue;
	SLayerEdge*	psEdge;
	size		uiProjects;
	size		uiFrom;
	size		uiHead;
	size		i;

	uiProjects = mpcWorkspace->NumProjects();
	maiReached.Resize(uiProjects * uiProjects);
	maiReached.SetArrayValues(0);
	aiQueue.Init();
	for (uiFrom = 0; uiFrom < uiProjects; uiFrom++)
	{
		aiQueue.ReInit();
		aiQueue.Add((int)uiFrom);
		maiReached.SetValue(uiFrom * uiProjects + uiFrom, 1);
		for (uiHead = 0; uiHead < aiQueue.NumElements(); uiHead++)
		{
			for (i = 0; i < masEdges.NumElements(); i++)
			{
				psEdge = masEdges.Get(i);
				if ((psEdge->uiFrom == (size)aiQueue.GetValue(uiHead)) && !Reaches(uiFrom, psEdge->uiTo))
				{
					maiReached.SetValue(uiFrom * uiProjects + psEdge->uiTo, 1);
					aiQueue.Add((int)psEdge->uiTo);
				}
			}
		}
	}
	aiQueue.Kill();
}


size CProjectLayers::NumEdges(void) { return masEdges.NumElements(); }
SLayerEdge* CProjectLayers::GetEdge(size uiEdge) { return masEdges.Get(uiEdge); }


//////////////////////////////////////////////////////////////////////////
//
// Whether project uiFrom is uiTo, or #includes its files, through any
// others.
//
//////////////////////////////////////////////////////////////////////////
bool CProjectLayers::Reaches(size uiFrom, size uiTo)
{
	return maiReached.GetValue(uiFrom * mpcWorkspace->NumProjects() + uiTo) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the file szUser can use what szUsed has as the projects are
// now: they are of one project, or szUser's reaches szUsed's.  A file of
// no project may use, and be used by, any.
//
//////////////////////////////////////////////////////////////////////////
bool CProjectLayers::CanUse(const char* szUser, const char* szUsed)
{
	size	uiUser;
	size	uiUsed;

	uiUser = mpcWorkspace->FindProjectOfFile(szUser);
	uiUsed = mpcWorkspace->FindProjectOfFile(szUsed);
	if ((uiUser == WORKSPACE_NO_PROJECT) || (uiUsed == WORKSPACE_NO_PROJECT))
	{
		return true;
	}
	return Reaches(uiUser, uiUsed);
}

