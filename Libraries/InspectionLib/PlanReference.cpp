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
#include <ctype.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/StringHelper.h"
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
const char* CPlanReference::GetFinds(void)
{
	return "A comment citing a plan, any `#!text <Name>Plan.txt` or `#!text <Name>Plan<digits>.txt`, with a step or "
		"not, or a plan of the projects named without `.txt` with a step, question or item after it (`#!text "
		"ThreadsPlan T4`): a reader without the plan can't follow it, nor one who comes after it is finished.  "
		"Once a comment line, at the first.  A test's too; not a documentation page's.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CPlanReference::GetDo(void)
{
	return "Say what it means in the comment's own words, or name the design page.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CPlanReference::GetTier(void)
{
	return IT_Warning;
}


//////////////////////////////////////////////////////////////////////////
//
// The comments of every analysed file, a test's too, that isn't a page:
// a design page's decisions cite their plans as their record.
//
//////////////////////////////////////////////////////////////////////////
void CPlanReference::Inspect(CAnalysis* pcAnalysis)
{
	CCPPIndex*	pcIndex;
	const char*	szFileName;
	size		i;

	mpcAnalysis = pcAnalysis;
	mcPlans.Init();
	FindPlans(pcAnalysis, &mcPlans);
	pcIndex = pcAnalysis->GetIndex();
	for (i = 0; i < pcIndex->NumFiles(); i++)
	{
		szFileName = pcIndex->GetFileName(i);
		if (pcAnalysis->IsAnalysed(szFileName) && !CWorkspaceIndex::IsPageFile(szFileName))
		{
			InspectFileComments(szFileName);
		}
	}
	mcPlans.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The names, without ".txt", of the projects' items that are plans
// (<Name>Plan.txt or <Name>Plan<digits>.txt), whichever folder they are in.
//
//////////////////////////////////////////////////////////////////////////
void CPlanReference::FindPlans(CAnalysis* pcAnalysis, CHashSetString<>* pcDest)
{
	const char*	szItem;
	const char*	szName;
	size		uiStart;
	CChars		szPlan;
	size		i;

	for (i = 0; i < pcAnalysis->NumItems(); i++)
	{
		szItem = pcAnalysis->GetItem(i);
		szName = FindPathFileName(szItem);
		if (FindPlanName(szName, strlen(szName), &uiStart, &szPlan))
		{
			if ((uiStart == 0) && (szPlan.Length() == strlen(szName)))
			{
				szPlan.RemoveFromEnd(4);
				pcDest->FindOrAddIndex(szPlan.Text());
			}
			szPlan.Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The comment's first plan, reported where its name starts: one named
// with ".txt" (FindPlanName) or one of the projects' with a step after it
// (FindPlanCitation), whichever comes first.
//
//////////////////////////////////////////////////////////////////////////
void CPlanReference::InspectComment(const char* szFileName, int32 iLine, int32 iColumn, const char* szComment, size uiLength)
{
	size	uiStart;
	size	uiCitation;
	CChars	szName;
	CChars	szCitation;
	CChars	szMessage;
	bool	bName;
	bool	bCitation;

	bName = FindPlanName(szComment, uiLength, &uiStart, &szName);
	bCitation = FindPlanCitation(szComment, uiLength, &mcPlans, &uiCitation, &szCitation);
	if (bCitation && (!bName || (uiCitation < uiStart)))
	{
		if (bName)
		{
			szName.Kill();
		}
		szName.Init(szCitation);
		uiStart = uiCitation;
		bName = true;
	}
	if (bCitation)
	{
		szCitation.Kill();
	}
	if (!bName)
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

	uiEnd = 0;
	while (FindNextWord(szText, uiLength, uiEnd, &uiStart, &uiEnd))
	{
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
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The first word of szText's uiLength characters that is a plan of
// pcPlans named without ".txt" and followed by a step, question or item
// (IsItemAfter): "<Name>Plan T4", "<Name>Plan's step 3".  *puiStart is
// where it starts and *pszName (initialised if found) is it.
//
//////////////////////////////////////////////////////////////////////////
bool CPlanReference::FindPlanCitation(const char* szText, size uiLength, CHashSetString<>* pcPlans, size* puiStart, CChars* pszName)
{
	size	uiStart;
	size	uiEnd;

	uiEnd = 0;
	while (FindNextWord(szText, uiLength, uiEnd, &uiStart, &uiEnd))
	{
		if (pcPlans->HasKey(&szText[uiStart], uiEnd - uiStart) && IsItemAfter(szText, uiLength, uiEnd))
		{
			*puiStart = uiStart;
			pszName->Init(szText, uiStart, uiEnd);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a step, question or item of a plan follows uiAfter in szText,
// after "'s" and a space or none: the word step, question or item, or a
// label, capitals then digits ("T4", "C10", "E1a").
//
//////////////////////////////////////////////////////////////////////////
bool CPlanReference::IsItemAfter(const char* szText, size uiLength, size uiAfter)
{
	static const char*	aszWords[] = {"step", "steps", "question", "questions", "item", "items", NULL};
	size				i;
	size				uiEnd;
	size				uiCapitals;

	i = uiAfter;
	if ((i + 2 <= uiLength) && (strncmp(&szText[i], "'s", 2) == 0))
	{
		i += 2;
	}
	if ((i >= uiLength) || (szText[i] != ' '))
	{
		return false;
	}
	i++;
	for (uiEnd = i; (uiEnd < uiLength) && CTextNavigation::IsWordChar(szText[uiEnd]); uiEnd++)
	{
	}
	if (FindStringInList(&szText[i], uiEnd - i, aszWords) != ARRAY_ELEMENT_NOT_FOUND)
	{
		return true;
	}
	for (uiCapitals = i; (uiCapitals < uiEnd) && isupper((unsigned char)szText[uiCapitals]); uiCapitals++)
	{
	}
	return (uiCapitals > i) && (uiCapitals - i <= 2) && (uiCapitals < uiEnd) && isdigit((unsigned char)szText[uiCapitals]);
}


//////////////////////////////////////////////////////////////////////////
//
// The first word (letters, digits and _) of szText's uiLength characters
// from uiFrom: where it starts in *puiStart and ends in *puiEnd.  False if
// there is none.
//
//////////////////////////////////////////////////////////////////////////
bool CPlanReference::FindNextWord(const char* szText, size uiLength, size uiFrom, size* puiStart, size* puiEnd)
{
	size	uiStart;
	size	uiEnd;

	for (uiStart = uiFrom; (uiStart < uiLength) && !CTextNavigation::IsWordChar(szText[uiStart]); uiStart++)
	{
	}
	for (uiEnd = uiStart; (uiEnd < uiLength) && CTextNavigation::IsWordChar(szText[uiEnd]); uiEnd++)
	{
	}
	*puiStart = uiStart;
	*puiEnd = uiEnd;
	return uiEnd > uiStart;
}
