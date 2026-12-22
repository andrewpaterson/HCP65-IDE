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
#include "BaseLib/StringHelper.h"
#include "CppCompilerLib/CPPNameCharacters.h"
#include "Analysis.h"
#include "MemberPrefix.h"
#include "SymbolInspection.h"
#include "InitKillMembers.h"


//The words before a ( that aren't a call.
static const char* gaszInitKillMembersKeywords[] = { "if", "while", "for", "switch", "return", "sizeof", NULL };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CInitKillMembers::GetName(void)
{
	return "InitKillMembers";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CInitKillMembers::GetFinds(void)
{
	return "A field an `#!text Init` inits (`#!text mcList.Init()`) whose type's `#!text Kill` releases something, "
		"which nothing the class's `#!text Kill` runs names; a field inited twice in `#!text Init`'s own block; "
		"`#!text Kill` killing a field before another whose `#!text Init` was given its address (`#!text "
		"mcB.Init(&mcA)`).";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CInitKillMembers::GetDo(void)
{
	return "Kill it in `#!text Kill`; init it once; kill the field given the address first.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CInitKillMembers::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// The class's Init bodies against what its Kill bodies, and the bodies
// they call, name.  A class with no Kill isn't looked at.
//
//////////////////////////////////////////////////////////////////////////
void CInitKillMembers::InspectClass(void)
{
	CArrayInt		aiReached;
	CArrayInt		aiOrder;
	CMapStringInt	cKilled;
	CMapStringInt	cReported;
	SCPPIndexBody*	psInit;
	size			i;
	bool			bOrdered;

	if (maiKills.NumElements() == 0)
	{
		return;
	}
	aiReached.Init();
	cKilled.Init();
	cReported.Init();
	FindReached(&maiKills, &aiReached);
	AddNames(&aiReached, &cKilled);
	bOrdered = false;
	for (i = 0; i < maiInits.NumElements(); i++)
	{
		psInit = GetListedBody(&maiInits, i);
		aiOrder.Init();
		InspectInit(psInit, &cKilled, &cReported, &aiOrder);
		if (!bOrdered)
		{
			bOrdered = InspectOrder(psInit, &aiOrder);
		}
		aiOrder.Kill();
	}
	cReported.Kill();
	cKilled.Kill();
	aiReached.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The fields psBody, an Init, inits: those Kill never names, those inited
// twice in its own block.  The tokens of the fields its own block inits,
// the first time each, go in paiOrder.
//
//////////////////////////////////////////////////////////////////////////
void CInitKillMembers::InspectInit(SCPPIndexBody* psBody, CMapStringInt* pcKilled, CMapStringInt* pcReported, CArrayInt* paiOrder)
{
	CCPPIndexSymbol*	pcField;
	CMapStringInt		cSeen;
	const char*			szName;
	CChars				szMessage;
	int32				i;
	int					iReported;

	cSeen.Init();
	for (i = 1; i < (int32)psBody->maiTokens.NumElements(); i++)
	{
		pcField = FindFieldCall(psBody, i, "Init");
		if (pcField == NULL)
		{
			continue;
		}
		szName = mpcBodies->GetTokenText(psBody, i);
		iReported = pcReported->Get(szName, 0);
		if (IsTopStatement(psBody, i))
		{
			if (cSeen.Get(szName, 0) == 0)
			{
				cSeen.Put(szName, 1);
				paiOrder->Add(i);
			}
			else if (!(iReported & INIT_KILL_REPORTED_TWICE))
			{
				iReported |= INIT_KILL_REPORTED_TWICE;
				szMessage.Init(psBody->szName);
				szMessage.AppendList(" inits ", szName, " twice, every time it runs: what the first Init made is leaked, or the second is a slip for another field.  Init it once.", NULL);
				Report(psBody, i, szMessage.Text());
				szMessage.Kill();
			}
		}
		if ((pcKilled->Get(szName, 0) == 0) && !(iReported & INIT_KILL_REPORTED_NOT_KILLED) && HasKill(pcField))
		{
			iReported |= INIT_KILL_REPORTED_NOT_KILLED;
			szMessage.Init(psBody->szName);
			szMessage.AppendList(" inits ", szName, ", which has a Kill, but nothing ", GetClassName(), "::Kill runs names it: what it holds is leaked when a ", GetClassName(), " is killed.  Kill it in Kill.", NULL);
			Report(psBody, i, szMessage.Text());
			szMessage.Kill();
		}
		pcReported->Put(szName, iReported);
	}
	cSeen.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The class's one Kill against the fields psInit gives to another's Init
// (paiOrder, the tokens of its own block's field Inits) by its address:
// "mcB.Init(&mcA)" lets mcB use mcA, so Kill kills mcB first.  Reported at the first field
// killed before one inited with it; true once reported, or if the class
// hasn't one Kill.
//
//////////////////////////////////////////////////////////////////////////
bool CInitKillMembers::InspectOrder(SCPPIndexBody* psInit, CArrayInt* paiOrder)
{
	SCPPIndexBody*	psKill;
	CChars			szMessage;
	const char*		szUsed;
	const char*		szUser;
	int32			iUsed;
	int32			iUser;
	size			i;
	int32			iToken;
	int32			iDepth;

	if (maiKills.NumElements() != 1)
	{
		return true;
	}
	psKill = GetListedBody(&maiKills, 0);
	for (i = 0; i < paiOrder->NumElements(); i++)
	{
		szUser = mpcBodies->GetTokenText(psInit, paiOrder->GetValue(i));
		iDepth = 0;
		for (iToken = paiOrder->GetValue(i) + 3; iToken < (int32)psInit->maiTokens.NumElements(); iToken++)
		{
			szUsed = mpcBodies->GetTokenText(psInit, iToken);
			iDepth += (StringCompare(szUsed, "(") == 0) ? 1 : ((StringCompare(szUsed, ")") == 0) ? -1 : 0);
			if (iDepth == 0)
			{
				break;
			}
			if ((StringCompare(mpcBodies->GetTokenText(psInit, iToken - 1), "&") != 0) || (StringCompare(szUsed, szUser) == 0) || (FindField(szUsed) == NULL))
			{
				continue;
			}
			iUsed = FindKill(psKill, szUsed);
			iUser = FindKill(psKill, szUser);
			if ((iUsed >= 0) && (iUser > iUsed))
			{
				szMessage.Init(psKill->szName);
				szMessage.AppendList(" kills ", szUsed, " before ", szUser, ", whose Init ", psInit->szName.Text(), " gives it to: ", szUser, " may still use it as it is killed.  Kill ", szUser, " first.", NULL);
				Report(psKill, iUsed, szMessage.Text());
				szMessage.Kill();
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The token of psKill's first "szName.Kill(", -1 if it has none.
//
//////////////////////////////////////////////////////////////////////////
int32 CInitKillMembers::FindKill(SCPPIndexBody* psKill, const char* szName)
{
	int32	i;

	for (i = 1; i < (int32)psKill->maiTokens.NumElements(); i++)
	{
		if ((StringCompare(mpcBodies->GetTokenText(psKill, i), szName) == 0) && (FindFieldCall(psKill, i, "Kill") != NULL))
		{
			return i;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcField's type, a class it holds by value, or one of its bases,
// has a Kill(): a field of a type with no Kill (a vector's Init) needs
// none.
//
//////////////////////////////////////////////////////////////////////////
bool CInitKillMembers::HasKill(CCPPIndexSymbol* pcField)
{
	SMemberDeclaration	sDeclaration;
	SCPPIndexLocation*	psPlace;
	CCPPIndexSymbol*	pcType;
	const char*			szLine;
	bool				bKill;

	psPlace = CAnalysis::GetFirstPlace(pcField);
	szLine = mcLines.GetPlaceLine(mpcIndex, psPlace);
	if ((szLine == NULL) || !CMemberPrefix::ReadDeclaration(szLine, psPlace->iColumn, &sDeclaration))
	{
		return false;
	}
	bKill = false;
	if ((sDeclaration.iPointers == 0) && (sDeclaration.iArrays == 0))
	{
		pcType = CSymbolInspection::FindDeclaredClass(mpcIndex, &mcLines, pcField, sDeclaration.szType.Text());
		bKill = (pcType != NULL) && IsReleasingClass(pcType);
	}
	sDeclaration.szType.Kill();
	return bKill;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcClass's Kill(void) releases something: its own, if it
// declares one, else the first a base declares.  A Kill releases if its
// body (as the bodies name it, template arguments dropped) calls a
// function or deletes, or the analysed code doesn't have its body; an
// empty one, or one only setting fields, needs no call.
//
//////////////////////////////////////////////////////////////////////////
bool CInitKillMembers::IsReleasingClass(CCPPIndexSymbol* pcClass)
{
	if (IsKillClass(pcClass, this))
	{
		return mcKillBodies.Get(pcClass->mszKey.Text(), INIT_KILL_RELEASES) == INIT_KILL_RELEASES;
	}
	return mpcIndex->AnyBase(pcClass, IsReleasingKillClass, this);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcClass declares Kill(void); pvThis is the inspection.
//
//////////////////////////////////////////////////////////////////////////
bool CInitKillMembers::IsKillClass(CCPPIndexSymbol* pcClass, const void* pvThis)
{
	return CAnalysis::FindScopedSymbolIndex(((CInitKillMembers*)pvThis)->mpcIndex, pcClass->mszKey.Text(), pcClass->mszKey.Length(), "Kill()") >= 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcClass declares a Kill(void) that releases something, for a
// base's; pvThis is the inspection.
//
//////////////////////////////////////////////////////////////////////////
bool CInitKillMembers::IsReleasingKillClass(CCPPIndexSymbol* pcClass, const void* pvThis)
{
	return IsKillClass(pcClass, pvThis) && (((CInitKillMembers*)pvThis)->mcKillBodies.Get(pcClass->mszKey.Text(), INIT_KILL_RELEASES) == INIT_KILL_RELEASES);
}


//////////////////////////////////////////////////////////////////////////
//
// Each class's Kill bodies, whether one releases something, by the class's
// name (its template arguments dropped).
//
//////////////////////////////////////////////////////////////////////////
void CInitKillMembers::Start(void)
{
	SCPPIndexBody*	psBody;
	CChars			szClass;
	size			i;
	int				iScope;
	int				iOpen;

	mcKillBodies.Init();
	for (i = 0; i < mpcBodies->NumBodies(); i++)
	{
		psBody = mpcBodies->GetBody(i);
		iScope = (int)psBody->szName.FindFromEnd("::");
		if ((iScope <= 0) || (StringCompare(CClassBodies::GetLocalName(psBody), "Kill") != 0))
		{
			continue;
		}
		szClass.Init(psBody->szName.Text(), 0, (size)iScope);
		iOpen = (int)szClass.Find('<');
		if (iOpen >= 0)
		{
			szClass.SetLength((size)iOpen);
		}
		if (mcKillBodies.Get(szClass.Text(), 0) != INIT_KILL_RELEASES)
		{
			mcKillBodies.Put(szClass.Text(), IsReleasing(psBody) ? INIT_KILL_RELEASES : INIT_KILL_KEEPS);
		}
		szClass.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CInitKillMembers::Stop(void)
{
	mcKillBodies.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether psBody calls a function or deletes: a name before a ( that
// isn't a statement's keyword, or delete.
//
//////////////////////////////////////////////////////////////////////////
bool CInitKillMembers::IsReleasing(SCPPIndexBody* psBody)
{
	const char*	szText;
	const char*	szBefore;
	int32		i;

	for (i = 0; i < (int32)psBody->maiTokens.NumElements(); i++)
	{
		szText = mpcBodies->GetTokenText(psBody, i);
		if (StringCompare(szText, "delete") == 0)
		{
			return true;
		}
		szBefore = mpcBodies->GetTokenText(psBody, i - 1);
		if ((StringCompare(szText, "(") == 0) && IsCPPNameStart(szBefore[0]) && !IsStringInList(szBefore, gaszInitKillMembersKeywords))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A finding at iToken's statement in psBody, else at the body.
//
//////////////////////////////////////////////////////////////////////////
void CInitKillMembers::Report(SCPPIndexBody* psBody, int32 iToken, const char* szMessage)
{
	SCPPIndexStatement*	psStatement;

	psStatement = CAnalysis::FindInnermostStatement(psBody, iToken);
	if (psStatement != NULL)
	{
		mpcAnalysis->AddStatementFinding(this, psBody, psStatement, szMessage);
	}
	else
	{
		mpcAnalysis->AddBodyFinding(this, psBody, psBody->iLine, psBody->iColumn, szMessage);
	}
}

