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
#include "BaseLib/StringHelper.h"
#include "BaseLib/TextNavigation.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "Analysis.h"
#include "SupersededCall.h"


//What a comment says to mark a function not to call, in lower case ("use X instead" is matched on its own).
static const char* gaszSupersededCallMarks[] = {"not for new code", "superseded by", "do not use this", "don't use this", "shouldn't use this", "should not use this", "do not use these", "don't use these", "shouldn't use these", "should not use these", NULL};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CSupersededCall::GetName(void)
{
	return "SupersededCall";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CSupersededCall::GetFinds(void)
{
	return "A call of a function the code says not to call: its declaration's or definition's comment says \"use X "
		"instead\", \"do not use this\" (or these), \"not for new code\" or \"superseded by\", or it is marked "
		"`#!text [[deprecated]]`.  Once a calling function, at its first call.  Not from the function's own "
		"class, nor from a function of the same name (a wrapper's own `#!text Write` forwarding to it).";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CSupersededCall::GetDo(void)
{
	return "Call what the comment names; or, if the comment is wrong, change it.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CSupersededCall::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Functions.
//
//////////////////////////////////////////////////////////////////////////
bool CSupersededCall::IsInspectedKind(ECPPSymbolKind eKind)
{
	return IsCPPFunctionKind(eKind);
}


//////////////////////////////////////////////////////////////////////////
//
// pcFunction's calls reported if its declaration's comment, else its
// definition's, marks it.
//
//////////////////////////////////////////////////////////////////////////
void CSupersededCall::InspectSymbol(CCPPIndexSymbol* pcFunction)
{
	SCPPIndexLocation*	psDeclaration;
	SCPPIndexLocation*	psDefinition;
	CChars				szMark;
	bool				bMarked;

	psDeclaration = CAnalysis::GetDeclaredPlace(pcFunction);
	psDefinition = pcFunction->GetDefinition();
	bMarked = (psDeclaration != NULL) && FindMark(psDeclaration, true, &szMark);
	if (!bMarked && (psDefinition != NULL) && (psDefinition != psDeclaration))
	{
		bMarked = FindMark(psDefinition, false, &szMark);
	}
	if (bMarked)
	{
		ReportCalls(pcFunction, szMark.Text());
		szMark.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The mark on the function declared or defined at psPlace, in *pszDest:
// [[deprecated]] before its name, else the comment on its line, else the
// comment lines just above it, or (bGroup, a declaration) above the
// declarations grouped with it.
//
//////////////////////////////////////////////////////////////////////////
bool CSupersededCall::FindMark(SCPPIndexLocation* psPlace, bool bGroup, CChars* pszDest)
{
	CArrayChars*	paszLines;
	const char*		szLine;
	const char*		szComment;
	const char*		szAttribute;
	int32			iLine;
	int32			iFirst;
	int32			iUp;

	paszLines = mcLines.Get(mpcIndex->GetFileName(psPlace->uiFile));
	if ((paszLines == NULL) || (psPlace->iLine < 0) || ((size)psPlace->iLine >= paszLines->NumElements()))
	{
		return false;
	}
	szLine = paszLines->GetText((size)psPlace->iLine);
	szComment = strstr(szLine, "//");
	szAttribute = strstr(szLine, "[[deprecated");
	if ((szAttribute != NULL) && ((szComment == NULL) || (szAttribute < szComment)) && (szAttribute < szLine + psPlace->iColumn))
	{
		pszDest->Init(SUPERSEDED_CALL_ATTRIBUTE);
		return true;
	}
	if ((szComment != NULL) && IsMark(szComment))
	{
		pszDest->Init(szComment + 2);
		pszDest->StripWhitespace();
		return true;
	}
	iLine = psPlace->iLine - 1;
	for (iUp = 0; bGroup && (iUp < SUPERSEDED_CALL_MOST_LINES_UP) && (iLine >= 0); iUp++, iLine--)
	{
		szLine = SkipBlanks(paszLines->GetText((size)iLine));
		if ((*szLine == '\0') || (strncmp(szLine, "//", 2) == 0) || (*szLine == '{') || (*szLine == '}') || (strchr(szLine, ':') == szLine + strlen(szLine) - 1))
		{
			break;
		}
	}
	for (iFirst = iLine; (iFirst >= 0) && (strncmp(SkipBlanks(paszLines->GetText((size)iFirst)), "//", 2) == 0); iFirst--)
	{
	}
	pszDest->Init();
	for (iFirst++; iFirst <= iLine; iFirst++)
	{
		szLine = SkipBlanks(paszLines->GetText((size)iFirst)) + 2;
		if ((*szLine != '/') && (*SkipBlanks(szLine) != '\0'))
		{
			if (!pszDest->Empty())
			{
				pszDest->Append(' ');
			}
			pszDest->Append(SkipBlanks(szLine));
		}
	}
	if (IsMark(pszDest->Text()))
	{
		pszDest->StripWhitespace();
		return true;
	}
	pszDest->Kill();
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szComment says not to call what it is on: one of the marks, or
// "use", a few words and "instead" in one sentence.
//
//////////////////////////////////////////////////////////////////////////
bool CSupersededCall::IsMark(const char* szComment)
{
	CChars		szLower;
	const char*	szUse;
	const char*	szInstead;
	const char*	szStop;
	size		i;
	bool		bMark;

	szLower.Init(szComment);
	szLower.LowerCase();
	bMark = false;
	for (i = 0; !bMark && (gaszSupersededCallMarks[i] != NULL); i++)
	{
		bMark = strstr(szLower.Text(), gaszSupersededCallMarks[i]) != NULL;
	}
	for (szUse = strstr(szLower.Text(), "use "); !bMark && (szUse != NULL); szUse = strstr(szUse + 1, "use "))
	{
		if ((szUse > szLower.Text()) && isalpha((unsigned char)szUse[-1]))
		{
			continue;
		}
		szInstead = strstr(szUse, " instead");
		szStop = strstr(szUse, ". ");
		bMark = (szInstead != NULL) && (szInstead - szUse <= SUPERSEDED_CALL_MOST_USE_CHARACTERS) && ((szStop == NULL) || (szStop > szInstead));
	}
	szLower.Kill();
	return bMark;
}


//////////////////////////////////////////////////////////////////////////
//
// Each function calling pcFunction outside its class, once, at its first
// call in the files' order.  Not one of the same name: a class's own Write
// forwarding to the file it wraps implements it, as the comment would have.
//
//////////////////////////////////////////////////////////////////////////
void CSupersededCall::ReportCalls(CCPPIndexSymbol* pcFunction, const char* szMark)
{
	SCPPIndexLocation*	psPlace;
	SCPPIndexLocation*	psFirst;
	CCPPIndexSymbol*	pcCaller;
	CChars				szMessage;
	size				i;
	size				j;
	int32				iCaller;

	for (i = 0; i < pcFunction->NumLocations(); i++)
	{
		psPlace = pcFunction->GetLocation(i);
		iCaller = psPlace->iContainer;
		if ((psPlace->uiUsage != CPPUT_Call) || (iCaller < 0) || !mpcAnalysis->IsAnalysedCode(mpcIndex->GetFileName(psPlace->uiFile)))
		{
			continue;
		}
		pcCaller = mpcIndex->GetSymbol((size)iCaller);
		if (IsSameClass(pcCaller->mszKey.Text(), pcFunction->mszKey.Text()) || IsSameName(pcCaller->mszKey.Text(), pcFunction->mszKey.Text()))
		{
			continue;
		}
		psFirst = psPlace;
		for (j = 0; j < i; j++)
		{
			if ((pcFunction->GetLocation(j)->iContainer == iCaller) && (pcFunction->GetLocation(j)->uiUsage == CPPUT_Call))
			{
				psFirst = NULL;
				break;
			}
		}
		if (psFirst == NULL)
		{
			continue;
		}
		szMessage.Init(pcCaller->mszKey);
		szMessage.AppendList(" calls ", pcFunction->mszKey.Text(), NULL);
		if (StringCompare(szMark, SUPERSEDED_CALL_ATTRIBUTE) == 0)
		{
			szMessage.Append(", which is marked [[deprecated]].  Call what replaces it.");
		}
		else
		{
			szMessage.AppendList(", which its comment says not to call: \"", szMark, "\".  Call what it names instead.", NULL);
		}
		mpcAnalysis->AddPlaceFinding(this, psFirst, szMessage.Text());
		szMessage.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two symbols' keys have the same class: the same scope before
// their names, a class's (not empty).
//
//////////////////////////////////////////////////////////////////////////
bool CSupersededCall::IsSameClass(const char* szKey, const char* szOtherKey)
{
	size	uiScope;

	uiScope = GetScopeLength(szKey);
	return (uiScope > 0) && (uiScope == GetScopeLength(szOtherKey)) && (strncmp(szKey, szOtherKey, uiScope) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two functions' keys have the same name, less their scopes and
// parameters.
//
//////////////////////////////////////////////////////////////////////////
bool CSupersededCall::IsSameName(const char* szKey, const char* szOtherKey)
{
	size	uiOpen;
	size	uiName;
	size	uiOtherOpen;
	size	uiOtherName;

	uiName = CAnalysis::FindFunctionName(szKey, &uiOpen);
	uiOtherName = CAnalysis::FindFunctionName(szOtherKey, &uiOtherOpen);
	return ((uiOpen - uiName) == (uiOtherOpen - uiOtherName)) && (strncmp(&szKey[uiName], &szOtherKey[uiOtherName], uiOpen - uiName) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The length of szKey's scope: up to the :: before its name, 0 for none.
//
//////////////////////////////////////////////////////////////////////////
size CSupersededCall::GetScopeLength(const char* szKey)
{
	size	uiOpen;
	size	uiName;

	uiName = CAnalysis::FindFunctionName(szKey, &uiOpen);
	return (uiName >= 2) ? uiName - 2 : 0;
}

