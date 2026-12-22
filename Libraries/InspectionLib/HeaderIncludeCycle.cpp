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
#include "BaseLib/StringHelper.h"
#include "IndexLib/SourceText.h"
#include "IndexLib/WorkspaceIndex.h"
#include "Analysis.h"
#include "HeaderIncludeCycle.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CHeaderIncludeCycle::GetName(void)
{
	return "HeaderIncludeCycle";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CHeaderIncludeCycle::GetFinds(void)
{
	return "Headers that #include each other, through any others, or a header that #includes itself: their include "
		"guards make them compile, but which comes first decides what each sees.  Once a cycle, at its first "
		"header's #include.  Every #include counts, whatever #if it is in; a <> one isn't followed.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CHeaderIncludeCycle::GetDo(void)
{
	return "Break the cycle with a forward declaration, or move what the headers share into a header of its own; "
		"remove a header's #include of itself.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CHeaderIncludeCycle::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Each analysed header of the projects' (whether a unit #includes it or
// not) its shortest way round back to itself, if it has one.
//
//////////////////////////////////////////////////////////////////////////
void CHeaderIncludeCycle::Inspect(CAnalysis* pcAnalysis)
{
	CWorkspaceIndex*	pcWorkspace;
	CArrayInt			aiCycle;
	const char*			szFileName;
	size				i;

	mpcAnalysis = pcAnalysis;
	mpcGraph = pcAnalysis->GetIncludeGraph();
	if (!mpcGraph)
	{
		return;
	}
	pcWorkspace = pcAnalysis->GetWorkspace();
	mcReported.Init();
	for (i = 0; i < pcWorkspace->NumProjectFiles(); i++)
	{
		if (pcAnalysis->IsCancelled())
		{
			break;
		}
		szFileName = pcWorkspace->GetProjectFile(i);
		if (!pcAnalysis->IsAnalysed(szFileName) || !IsSourceHeaderFile(szFileName))
		{
			continue;
		}
		aiCycle.Init();
		if (FindCycle(mpcGraph->Get(szFileName), &aiCycle))
		{
			Report(&aiCycle);
		}
		aiCycle.Kill();
	}
	mcReported.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The shortest way from iFile through its #includes back to it (a
// breadth first search), its files from iFile on.  False if there is
// none.
//
//////////////////////////////////////////////////////////////////////////
bool CHeaderIncludeCycle::FindCycle(int iFile, CArrayInt* paiDest)
{
	CArrayInt	aiQueue;
	CArrayInt	aiParent;		//Each file's file before it on the way, -2 if not reached.
	size		uiHead;
	size		i;
	int			iAt;
	int			iNext;
	int			iLast;
	bool		bFound;

	aiQueue.Init();
	aiParent.Init();
	aiQueue.Add(iFile);
	iLast = -1;
	bFound = false;
	for (uiHead = 0; (uiHead < aiQueue.NumElements()) && !bFound; uiHead++)
	{
		iAt = aiQueue.GetValue(uiHead);
		if (mpcGraph->IsOpaque(iAt))
		{
			continue;
		}
		for (i = 0; (i < mpcGraph->NumIncludes(iAt)) && !bFound; i++)
		{
			iNext = mpcGraph->GetInclude(iAt, i);
			while (aiParent.NumElements() < mpcGraph->NumFiles())
			{
				aiParent.Add(-2);
			}
			if (iNext == iFile)
			{
				iLast = iAt;
				bFound = true;
			}
			else if (aiParent.GetValue((size)iNext) == -2)
			{
				aiParent.SetValue((size)iNext, iAt);
				aiQueue.Add(iNext);
			}
		}
	}
	if (bFound)
	{
		//From the last file back to iFile, then turned round.
		for (iAt = iLast; iAt != iFile; iAt = aiParent.GetValue((size)iAt))
		{
			paiDest->InsertAt(iAt, 0);
		}
		paiDest->InsertAt(iFile, 0);
	}
	aiParent.Kill();
	aiQueue.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The cycle, once whichever of its headers finds it, at the #include of
// its first header that goes on round it.
//
//////////////////////////////////////////////////////////////////////////
void CHeaderIncludeCycle::Report(CArrayInt* paiCycle)
{
	CArrayInt	aiSorted;
	CChars		szKey;
	CChars		szMessage;
	CFileUtil	cFileUtil;
	CChars		szName;
	size		i;
	const char*	szFirst;
	const char*	szNext;
	int32		iLine;

	aiSorted.Init();
	for (i = 0; i < paiCycle->NumElements(); i++)
	{
		aiSorted.Add(paiCycle->GetValue(i));
	}
	aiSorted.QuickSort();
	szKey.Init();
	for (i = 0; i < aiSorted.NumElements(); i++)
	{
		szKey.Append(aiSorted.GetValue(i))->Append(',');
	}
	aiSorted.Kill();
	if (mcReported.Get(szKey.Text(), 0) != 0)
	{
		szKey.Kill();
		return;
	}
	mcReported.Put(szKey.Text(), 1);
	szKey.Kill();

	szFirst = mpcGraph->GetFileName(paiCycle->GetValue(0));
	szNext = mpcGraph->GetFileName(paiCycle->GetValue((paiCycle->NumElements() > 1) ? 1 : 0));
	iLine = FindIncludeLine(szFirst, szNext);
	szMessage.Init();
	if (paiCycle->NumElements() == 1)
	{
		szName.Init();
		cFileUtil.GetFileName(&szName, szFirst);
		szMessage.Append(szName)->Append(" #includes itself: its include guard makes the #include do nothing.  Remove it.");
		szName.Kill();
	}
	else
	{
		for (i = 0; i <= paiCycle->NumElements(); i++)
		{
			szName.Init();
			cFileUtil.GetFileName(&szName, mpcGraph->GetFileName(paiCycle->GetValue(i % paiCycle->NumElements())));
			if (i > 0)
			{
				szMessage.Append((i == paiCycle->NumElements()) ? " and back to " : ", ");
			}
			szMessage.Append(szName);
			szName.Kill();
		}
		szMessage.Append(" #include each other in turn: which comes first decides what each sees.  Break the cycle with a forward declaration, or move what they share into a header of its own.");
	}
	mpcAnalysis->AddFinding(this, szFirst, (iLine >= 0) ? iLine : 0, 0, szMessage.Text());
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The line (from 0) of szFileName's first #include that finds
// szIncluded; -1 if none does.
//
//////////////////////////////////////////////////////////////////////////
int32 CHeaderIncludeCycle::FindIncludeLine(const char* szFileName, const char* szIncluded)
{
	CTextFile				cFile;
	CArrayWorkspaceIncludes	asIncludes;
	const char*				szText;
	size					uiLength;
	size					i;
	int32					iLine;

	iLine = -1;
	cFile.Init();
	if (mpcAnalysis->GetFileTexts()->GetFileText(szFileName, &cFile, &szText, &uiLength))
	{
		asIncludes.Init();
		mpcAnalysis->GetWorkspace()->FindIncludesInHeld(szFileName, szText, &asIncludes);
		for (i = 0; (i < asIncludes.NumElements()) && (iLine == -1); i++)
		{
			if (StringInsensitiveCompare(asIncludes.Get(i)->szFileName.Text(), szIncluded) == 0)
			{
				iLine = asIncludes.Get(i)->iLine;
			}
		}
		KillWorkspaceIncludes(&asIncludes);
	}
	cFile.Kill();
	return iLine;
}
