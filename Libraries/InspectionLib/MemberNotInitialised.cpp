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
#include "BaseLib/Chars.h"
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/StringHelper.h"
#include "Analysis.h"
#include "MemberPrefix.h"
#include "MemberNotInitialised.h"


//The calls that clear a whole object given this: an Init making them sets every field.
static const char* gaszMemberNotInitialisedClears[] = { "memset", "memcpy", "memset_fast", NULL };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CMemberNotInitialised::GetName(void)
{
	return "MemberNotInitialised";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CMemberNotInitialised::GetFinds(void)
{
	return "A field an `#!text Init` never names, nor any member function it calls.  [`NewMalloc`] zeroes a heap "
		"object, but one on the stack, embedded in one that isn't, or inited again after `#!text Kill` keeps "
		"what its memory held.  Not a static, a constant, a reference, a field with its own initialiser, an "
		"array or a `#!text Ptr`, nor an `#!text Init` that clears the object with `#!text memset(this, ...)`; nor an "
		"object another function of the class inits later (`#!text mcClient.Init()` in Connect), unless `#!text Kill` "
		"kills it whether that ran or not.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CMemberNotInitialised::GetDo(void)
{
	return "Set it in `#!text Init`.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CMemberNotInitialised::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMemberNotInitialised::Start(void)
{
	mcFields.Init(mpcIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMemberNotInitialised::Stop(void)
{
	mcFields.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each of the class's Init bodies, if it has fields.
//
//////////////////////////////////////////////////////////////////////////
void CMemberNotInitialised::InspectClass(void)
{
	int		iFirstField;
	size	i;

	iFirstField = mcFields.GetFirst(mpsClass->szClass.Text());
	if (iFirstField < 0)
	{
		return;
	}
	for (i = 0; i < maiInits.NumElements(); i++)
	{
		InspectInit(maiInits.GetValue(i), iFirstField);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The fields from iFirstField on that the Init iInit (as SClassBodies
// numbers it) never names, nor the member functions it calls.
//
//////////////////////////////////////////////////////////////////////////
void CMemberNotInitialised::InspectInit(int iInit, int iFirstField)
{
	CArrayInt			aiStart;
	CArrayInt			aiReached;
	CArrayInt			aiMissing;
	CMapStringInt		cNamed;
	CCPPIndexSymbol*	pcField;
	int					iField;

	aiStart.Init();
	aiReached.Init();
	aiStart.Add(iInit);
	FindReached(&aiStart, &aiReached);
	if (!IsClearedWhole(&aiReached))
	{
		cNamed.Init();
		aiMissing.Init();
		AddNames(&aiReached, &cNamed);
		for (iField = iFirstField; iField >= 0; iField = mcFields.GetNext(iField))
		{
			pcField = mpcIndex->GetSymbol((size)iField);
			if ((cNamed.Get(CAnalysis::GetLocalName(pcField), 0) == 0) && IsSettable(pcField) && !IsInitedLater(pcField))
			{
				aiMissing.Add(iField);
			}
		}
		if (aiMissing.NumElements() > 0)
		{
			Report(mpsClass->GetBody((size)iInit), &aiMissing);
		}
		aiMissing.Kill();
		cNamed.Kill();
	}
	aiReached.Kill();
	aiStart.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one of the bodies clears the object whole: memset(this, ...).
//
//////////////////////////////////////////////////////////////////////////
bool CMemberNotInitialised::IsClearedWhole(CArrayInt* paiBodies)
{
	SCPPIndexBody*	psBody;
	size			j;
	int32			i;

	for (j = 0; j < paiBodies->NumElements(); j++)
	{
		psBody = GetListedBody(paiBodies, j);
		for (i = 0; i + 2 < (int32)psBody->maiTokens.NumElements(); i++)
		{
			if (IsStringInList(mpcBodies->GetTokenText(psBody, i), gaszMemberNotInitialisedClears) && (StringCompare(mpcBodies->GetTokenText(psBody, i + 1), "(") == 0) && (StringCompare(mpcBodies->GetTokenText(psBody, i + 2), "this") == 0))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether Init is where pcField is set, read from its declaration: not a
// static, a constexpr, a const value or a reference, nor a field given
// its value where it is declared (= or {); not an array (a buffer its
// counts guard) nor a Ptr or a Weak (their constructors set them).
//
//////////////////////////////////////////////////////////////////////////
bool CMemberNotInitialised::IsSettable(CCPPIndexSymbol* pcField)
{
	SMemberDeclaration	sDeclaration;
	SCPPIndexLocation*	psPlace;
	const char*			szLine;
	const char*			szAfter;
	CChars				szBefore;
	bool				bSettable;

	psPlace = CAnalysis::GetFirstPlace(pcField);
	szLine = mcLines.GetPlaceLine(mpcIndex, psPlace);
	if ((szLine == NULL) || (psPlace->iColumn < 0) || ((size)psPlace->iColumn > strlen(szLine)) || !CMemberPrefix::ReadDeclaration(szLine, psPlace->iColumn, &sDeclaration))
	{
		return false;
	}
	bSettable = (sDeclaration.iArrays == 0) && !sDeclaration.szType.StartsWith("Ptr<") && !sDeclaration.szType.StartsWith("Weak<");
	sDeclaration.szType.Kill();
	szBefore.Init(szLine, 0, (size)psPlace->iColumn);
	szBefore.StripWhitespace();
	if (bSettable && (szBefore.Contains("static") || szBefore.Contains("constexpr") || szBefore.EndsWith("&") || (StartsWithWholeWord(szBefore.Text(), "const") && !szBefore.Contains('*'))))
	{
		bSettable = false;
	}
	for (szAfter = &szLine[psPlace->iColumn]; bSettable && (*szAfter != '\0') && (*szAfter != ';'); szAfter++)
	{
		if ((*szAfter == '=') || (*szAfter == '{'))
		{
			bSettable = false;
		}
	}
	szBefore.Kill();
	return bSettable;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcField is an object another of the class's functions inits (a
// client, as it connects).  Not one a Kill of the class kills in its own
// block: that runs whether the other function did or not.
//
//////////////////////////////////////////////////////////////////////////
bool CMemberNotInitialised::IsInitedLater(CCPPIndexSymbol* pcField)
{
	SCPPIndexBody*	psBody;
	size			j;
	int32			i;
	bool			bInited;
	bool			bKill;

	bInited = false;
	for (j = 0; j < mpsClass->NumBodies(); j++)
	{
		psBody = mpsClass->GetBody(j);
		bKill = IsKillBody(j);
		for (i = 0; i + 3 < (int32)psBody->maiTokens.NumElements(); i++)
		{
			if (FindFieldCall(psBody, i, "Init") == pcField)
			{
				bInited = true;
			}
			else if (bKill && (FindFieldCall(psBody, i, "Kill") == pcField) && IsTopStatement(psBody, i))
			{
				return false;
			}
		}
	}
	return bInited;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the class's body uiBody ends the object: Kill, or an object's
// Free.
//
//////////////////////////////////////////////////////////////////////////
bool CMemberNotInitialised::IsKillBody(size uiBody)
{
	const char*	szName;

	szName = CClassBodies::GetLocalName(mpsClass->GetBody(uiBody));
	return (StringCompare(szName, "Kill") == 0) || (StringCompare(szName, "Free") == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The finding at psBody, an Init, naming the fields paiFields it misses.
//
//////////////////////////////////////////////////////////////////////////
void CMemberNotInitialised::Report(SCPPIndexBody* psBody, CArrayInt* paiFields)
{
	CChars	szMessage;
	size	i;
	size	uiNamed;

	szMessage.Init(psBody->szName);
	szMessage.Append(" doesn't set ");
	uiNamed = Min(paiFields->NumElements(), MEMBER_NOT_INITIALISED_MOST_NAMED);
	for (i = 0; i < uiNamed; i++)
	{
		if (i > 0)
		{
			szMessage.Append((i + 1 == uiNamed) && (uiNamed == paiFields->NumElements()) ? " or " : ", ");
		}
		szMessage.Append(CAnalysis::GetLocalName(mpcIndex->GetSymbol((size)paiFields->GetValue(i))));
	}
	if (uiNamed < paiFields->NumElements())
	{
		szMessage.Append(" and ");
		szMessage.Append(paiFields->NumElements() - uiNamed);
		szMessage.Append(" more");
	}
	szMessage.Append(", nor does anything it calls: NewMalloc zeroes a heap object, but one on the stack, embedded in one that isn't, or inited again after Kill keeps what its memory held.  ");
	szMessage.Append((paiFields->NumElements() == 1) ? "Set it in Init." : "Set them in Init.");
	mpcAnalysis->AddBodyFinding(this, psBody, psBody->iLine, psBody->iColumn, szMessage.Text());
	szMessage.Kill();
}

