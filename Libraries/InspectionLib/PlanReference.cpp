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
#include <string.h>
#include "BaseLib/TextNavigation.h"
#include "CppCompilerLib/CPPIndex.h"
#include "IndexLib/WorkspaceIndex.h"
#include "Analysis.h"
#include "PlanReference.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CPlanReference::GetName(void)
{
	return "PlanReference";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CPlanReference::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// The comments of every analysed file that isn't a test's nor a page: a
// design page's decisions cite their plans as their record.
//
//////////////////////////////////////////////////////////////////////////
void CPlanReference::Inspect(CAnalysis* pcAnalysis)
{
	CCPPIndex*	pcIndex;
	const char*	szFileName;
	size		i;

	mpcAnalysis = pcAnalysis;
	pcIndex = pcAnalysis->GetIndex();
	for (i = 0; i < pcIndex->NumFiles(); i++)
	{
		szFileName = pcIndex->GetFileName(i);
		if (pcAnalysis->IsAnalysedCode(szFileName) && !CWorkspaceIndex::IsPageFile(szFileName))
		{
			InspectFileComments(szFileName);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The comment's first plan, reported where its name starts.
//
//////////////////////////////////////////////////////////////////////////
void CPlanReference::InspectComment(const char* szFileName, int32 iLine, int32 iColumn, const char* szComment, size uiLength)
{
	size	uiStart;
	CChars	szName;
	CChars	szMessage;

	if (!FindPlanName(szComment, uiLength, &uiStart, &szName))
	{
		return;
	}
	szMessage.Init("The comment cites ");
	szMessage.Append(szName);
	szMessage.Append(", a plan: a reader without it can't follow the comment, nor one who comes after it is finished.  Say what it means in the comment's own words, or name the design page.");
	mpcAnalysis->AddFinding(this, szFileName, iLine, iColumn + (int32)uiStart, szMessage.Text());
	szMessage.Kill();
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The first word of szText's uiLength characters that names a plan:
// letters, digits or _ ending "Plan", then digits or none, then ".txt",
// with a letter before "Plan".  *puiStart is where it starts and
// *pszName (initialised if found) is it.
//
//////////////////////////////////////////////////////////////////////////
bool CPlanReference::FindPlanName(const char* szText, size uiLength, size* puiStart, CChars* pszName)
{
	size	uiStart;
	size	uiEnd;
	size	uiPlan;

	uiStart = 0;
	while (uiStart < uiLength)
	{
		if (!CTextNavigation::IsWordChar(szText[uiStart]))
		{
			uiStart++;
			continue;
		}
		uiEnd = uiStart;
		while ((uiEnd < uiLength) && CTextNavigation::IsWordChar(szText[uiEnd]))
		{
			uiEnd++;
		}
		uiPlan = uiEnd;
		while ((uiPlan > uiStart) && (szText[uiPlan - 1] >= '0') && (szText[uiPlan - 1] <= '9'))
		{
			uiPlan--;
		}
		if ((uiPlan >= uiStart + 5) && (strncmp(&szText[uiPlan - 4], "Plan", 4) == 0) && (uiEnd + 4 <= uiLength) && (strncmp(&szText[uiEnd], ".txt", 4) == 0) && ((uiEnd + 4 == uiLength) || !CTextNavigation::IsWordChar(szText[uiEnd + 4])))
		{
			*puiStart = uiStart;
			pszName->Init(szText, uiStart, uiEnd + 4);
			return true;
		}
		uiStart = uiEnd;
	}
	return false;
}
