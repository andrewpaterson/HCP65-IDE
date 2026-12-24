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
#include "CppCompilerLib/CppTokeniser.h"
#include "CppCompilerLib/CTIdentifier.h"
#include "BaseLib/StringHelper.h"
#include "CppCompilerLib/CPPSyntaxes.h"
#include "CppCompilerLib/CPPScope.h"
#include "UnitInspections.h"
#include "KillPaths.h"


#define KILL_PATHS_LIVE(iLocal)		((size)(iLocal) * 3)
#define KILL_PATHS_KILLED(iLocal)	((size)(iLocal) * 3 + 1)
#define KILL_PATHS_READ(iLocal)		((size)(iLocal) * 3 + 2)

#define KILL_PATHS_MAX_BASES		16		//How deep HasDestructor looks: a class's bases don't go round, but broken code's may.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CKillPaths::GetName(void)
{
	return "KillPaths";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CKillPaths::GetFinds(void)
{
	return "A local object with an Init and a Kill that a path leaves Init at a return or the end of the function, "
		"Killed twice on a path, or used after its Kill.  One passed on or returned whole isn't followed; one "
		"whose Kill is empty isn't either.  A class with a destructor cleans itself up, so one left Init isn't "
		"reported, nor is a test's assert of what a Kill leaves.  One Init under a condition on a local and Killed under the same "
		"condition again isn't reported, as UninitialisedLocal's aren't.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CKillPaths::GetDo(void)
{
	return "Kill it on every way out, once, and use it before its Kill.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CKillPaths::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// What each unit's flow found (CUnitInspections::CheckFunction).
//
//////////////////////////////////////////////////////////////////////////
void CKillPaths::Inspect(CAnalysis* pcAnalysis)
{
	CUnitInspections::ReportFindings(this, pcAnalysis);
}


//////////////////////////////////////////////////////////////////////////
//
// The name key of "Kill" in the unit's tokeniser, and the unit's record of
// which Kills do nothing, set before Init finds the locals.
//
//////////////////////////////////////////////////////////////////////////
void CKillPathsFlow::SetKillName(int64 lliKill, CArrayKillBodies* pasBodies)
{
	mlliKill = lliKill;
	mpasBodies = pasBodies;
	mbAsserting = false;
}


//////////////////////////////////////////////////////////////////////////
//
// An object (not a reference or a pointer) of a class that has a Kill,
// its own or a base's, that does something.
//
//////////////////////////////////////////////////////////////////////////
bool CKillPathsFlow::Keeps(CCPPSyntaxInitDeclarator* pcDeclarator, ELocalFlowKind eKind, CCPPSymbol* pcClass)
{
	CCPPSymbol*	pcKill;

	(void)pcDeclarator;
	if ((eKind != LFK_Class) || (pcClass == NULL) || (pcClass->mpcMembers == NULL))
	{
		return false;
	}
	pcKill = pcClass->mpcMembers->FindMember(mlliKill);
	return (pcKill != NULL) && pcKill->IsFunction() && !KillDoesNothing(pcKill);
}


//////////////////////////////////////////////////////////////////////////
//
// The Kill's body is {}: its definition in its class, or else the one
// outside it the unit's tokens have (FindKillBodies).
//
//////////////////////////////////////////////////////////////////////////
bool CKillPathsFlow::KillDoesNothing(CCPPSymbol* pcKill)
{
	CCPPSyntax*						pcNode;
	CCPPSyntaxFunctionDefinition*	pcDefinition;
	CCPPSyntaxClassSpecifier*		pcClass;
	SKillBody*						psBody;
	size							i;

	for (pcNode = pcKill->mpcDeclaration; pcNode; pcNode = pcNode->mpcParent)
	{
		if (pcNode->GetKind() == CPPS_FunctionDefinition)
		{
			pcDefinition = (CCPPSyntaxFunctionDefinition*)pcNode;
			if (pcDefinition->mpcBody)
			{
				return pcDefinition->mpcBody->miLastToken == pcDefinition->mpcBody->miFirstToken + 1;
			}
			return EmptyBraces(mpcTokeniser, pcDefinition->miFirstToken, pcDefinition->miLastToken);
		}
		if (pcNode->GetKind() == CPPS_ClassSpecifier)
		{
			pcClass = (CCPPSyntaxClassSpecifier*)pcNode;
			if (pcClass->mpcSymbol == NULL)
			{
				return false;
			}
			for (i = 0; i < mpasBodies->NumElements(); i++)
			{
				psBody = mpasBodies->Get(i);
				if (psBody->lliClass == pcClass->mpcSymbol->mlliName)
				{
					return psBody->bEmpty;
				}
			}
			return false;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Every Class[<...>]::Kill( in the unit's tokens, the first of each
// class's, and whether its body is {}: one pass, before the unit's
// functions are checked.
//
//////////////////////////////////////////////////////////////////////////
void CKillPathsFlow::FindKillBodies(CCPPTokeniser* pcTokeniser, CArrayKillBodies* pasDest)
{
	CCPPToken*	pcToken;
	SKillBody*	psBody;
	int64		lliKill;
	int64		lliClass;
	size		uiTokens;
	size		i;
	size		j;
	size		k;
	int			iDepth;
	bool		bKnown;

	lliKill = pcTokeniser->GetIdentifierID("Kill");
	uiTokens = pcTokeniser->NumTokens();
	for (i = 2; i + 1 < uiTokens; i++)
	{
		pcToken = pcTokeniser->Get(i);
		if (!pcToken->IsIdentifier() || (((CCTIdentifier*)pcToken)->miIdentifier != lliKill) || !pcTokeniser->Get(i - 1)->Is(CT_ScopeResolution) || !pcTokeniser->Get(i + 1)->Is(CT_OpenRoundBracket))
		{
			continue;
		}
		j = i - 2;
		if (pcTokeniser->Get(j)->Is(CT_GreaterThan))
		{
			//Back over the template's arguments.
			iDepth = 0;
			for (; (j > 0) && (j + 64 > i); j--)
			{
				pcToken = pcTokeniser->Get(j);
				iDepth += pcToken->Is(CT_GreaterThan) ? 1 : (pcToken->Is(CT_LessThan) ? -1 : 0);
				if (iDepth == 0)
				{
					break;
				}
			}
			if ((iDepth != 0) || (j == 0))
			{
				continue;
			}
			j--;
		}
		pcToken = pcTokeniser->Get(j);
		if (!pcToken->IsIdentifier())
		{
			continue;
		}
		lliClass = ((CCTIdentifier*)pcToken)->miIdentifier;
		bKnown = false;
		for (k = 0; k < pasDest->NumElements(); k++)
		{
			if (pasDest->Get(k)->lliClass == lliClass)
			{
				bKnown = true;
				break;
			}
		}
		if (!bKnown)
		{
			psBody = pasDest->Add();
			psBody->lliClass = lliClass;
			psBody->bEmpty = EmptyBraces(pcTokeniser, (int)(i + 1), (int)(i + 16));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The first { from iToken (before iLast, and before a ; that ends a
// declaration) is followed by }.
//
//////////////////////////////////////////////////////////////////////////
bool CKillPathsFlow::EmptyBraces(CCPPTokeniser* pcTokeniser, int iToken, int iLast)
{
	CCPPToken*	pcToken;
	int			i;

	for (i = iToken; (i < iLast) && ((size)(i + 1) < pcTokeniser->NumTokens()); i++)
	{
		pcToken = pcTokeniser->Get((size)i);
		if (pcToken->Is(CT_SemiColon))
		{
			return false;
		}
		if (pcToken->Is(CT_OpenCurlyBracket))
		{
			return pcTokeniser->Get((size)i + 1)->Is(CT_CloseCurlyBracket);
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The class, or one it derives from, has a destructor, so leaving its
// scope lets go of what it holds (a CObject on the stack Kills itself).
//
//////////////////////////////////////////////////////////////////////////
bool CKillPathsFlow::HasDestructor(CCPPSymbol* pcClass, int iDepth)
{
	CCPPSyntax*	pcDefinition;
	CCPPToken*	pcToken;
	int			i;
	size		uiBase;

	if ((pcClass == NULL) || (pcClass->mpcMembers == NULL) || (iDepth > KILL_PATHS_MAX_BASES))
	{
		return false;
	}
	pcDefinition = pcClass->mpcDeclaration;
	if (pcDefinition && (pcDefinition->GetKind() == CPPS_ClassSpecifier))
	{
		for (i = pcDefinition->miFirstToken; i < pcDefinition->miLastToken; i++)
		{
			pcToken = mpcTokeniser->Get((size)i + 1);
			if (mpcTokeniser->Get((size)i)->Is(CT_BitwiseNot) && pcToken->IsIdentifier() && (((CCTIdentifier*)pcToken)->miIdentifier == pcClass->mlliName))
			{
				return true;
			}
		}
	}
	for (uiBase = 0; uiBase < pcClass->mpcMembers->mapcBases.NumElements(); uiBase++)
	{
		if (HasDestructor(pcClass->mpcMembers->mapcBases.GetPtr(uiBase)->mpcOwner, iDepth + 1))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The kept local's class has a destructor (HasDestructor).
//
//////////////////////////////////////////////////////////////////////////
bool CKillPathsFlow::CleansItself(size uiLocal)
{
	CCPPSyntaxInitDeclarator*	pcDeclarator;
	CCPPSymbol*					pcClass;

	pcDeclarator = (CCPPSyntaxInitDeclarator*)mapcLocals.GetPtr(uiLocal)->mpcDeclaration;
	if ((pcDeclarator == NULL) || (pcDeclarator->GetKind() != CPPS_InitDeclarator) || (pcDeclarator->GetDeclaration() == NULL))
	{
		return false;
	}
	pcClass = NULL;
	DeclaredKind(pcDeclarator->GetDeclaration()->mpcSpecifiers, pcDeclarator->mpcDeclarator, &pcClass, 0);
	return HasDestructor(pcClass, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a member function of the name Kills its object: Kill, or a name
// ending in it (CreateAndKill, DumpKill), but not a question about one
// (CanKill, MustKill).
//
//////////////////////////////////////////////////////////////////////////
bool CKillPathsFlow::IsKillName(const char* szName)
{
	size	uiLength;

	uiLength = strlen(szName);
	if ((uiLength < 4) || (StringCompare(&szName[uiLength - 4], "Kill") != 0))
	{
		return false;
	}
	return !StringStartsWith(szName, "Can") && !StringStartsWith(szName, "Must") && !StringStartsWith(szName, "Is");
}


//////////////////////////////////////////////////////////////////////////
//
// A test's assert (AssertTrue, or the PrivateAssertBool its macro makes):
// what it asks of a local after its Kill is what the Kill leaves.
//
//////////////////////////////////////////////////////////////////////////
bool CKillPathsFlow::IsAssert(CCPPSyntaxCallExpression* pcCall)
{
	CCPPSyntax*	pcCallee;
	CChars		szName;
	bool		bAssert;

	pcCallee = CPPSkipParentheses(pcCall->mpcCallee);
	if ((pcCallee == NULL) || (pcCallee->GetKind() != CPPS_IdExpression))
	{
		return false;
	}
	szName.Init();
	TokenText(pcCallee->miLastToken, &szName);
	bAssert = szName.StartsWith("Assert") || szName.StartsWith("PrivateAssert");
	szName.Kill();
	return bAssert;
}


//////////////////////////////////////////////////////////////////////////
//
// The local is handed on: whatever happens to it next isn't this
// function's to follow.
//
//////////////////////////////////////////////////////////////////////////
void CKillPathsFlow::HandedOn(int iLocal, uint32* puiState)
{
	SetBits(puiState, iLocal, false, false, false);
}


//////////////////////////////////////////////////////////////////////////
//
// A use of a local that a path has Killed.
//
//////////////////////////////////////////////////////////////////////////
void CKillPathsFlow::Used(int iLocal, CCPPSyntax* pcNode, uint32* puiState, bool bReport)
{
	if (bReport && !mbAsserting && Get(puiState, KILL_PATHS_KILLED(iLocal)))
	{
		FoundLocal((size)iLocal, pcNode->miFirstToken, "", " is used after its Kill on a path to here.  Use it before the Kill, or Init it again first.");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A local's three bits: Init and not Killed, Killed, Init by a Read.
//
//////////////////////////////////////////////////////////////////////////
void CKillPathsFlow::SetBits(uint32* puiState, int iLocal, bool bLive, bool bKilled, bool bRead)
{
	Set(puiState, KILL_PATHS_LIVE(iLocal), bLive);
	Set(puiState, KILL_PATHS_KILLED(iLocal), bKilled);
	Set(puiState, KILL_PATHS_READ(iLocal), bRead);
}


//////////////////////////////////////////////////////////////////////////
//
// The local o of o.member, -1 for another object (p->member among them).
//
//////////////////////////////////////////////////////////////////////////
int CKillPathsFlow::MemberLocal(CCPPSyntaxMemberExpression* pcMember)
{
	return pcMember->mbArrow ? -1 : FindLocal(pcMember->mpcObject);
}


//////////////////////////////////////////////////////////////////////////
//
// The member a call calls (o.F() or p->F()), NULL for another callee.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxMemberExpression* CKillPathsFlow::CalledMember(CCPPSyntaxCallExpression* pcCall)
{
	CCPPSyntax*	pcCallee;

	pcCallee = CPPSkipParentheses(pcCall->mpcCallee);
	if ((pcCallee == NULL) || (pcCallee->GetKind() != CPPS_MemberExpression))
	{
		return NULL;
	}
	return (CCPPSyntaxMemberExpression*)pcCallee;
}


//////////////////////////////////////////////////////////////////////////
//
// The local is Killed at pcNode.
//
//////////////////////////////////////////////////////////////////////////
void CKillPathsFlow::Killed(int iLocal, CCPPSyntax* pcNode, uint32* puiState, bool bReport)
{
	if (bReport && Get(puiState, KILL_PATHS_KILLED(iLocal)))
	{
		FoundLocal((size)iLocal, pcNode->miFirstToken, "", " may be Killed twice: a path reaches this Kill after another with no Init between.  Kill it once.");
	}
	SetBits(puiState, iLocal, false, true, false);
}


//////////////////////////////////////////////////////////////////////////
//
// o.Init...(), o.Kill() or another member of a local o, or a call
// through what o.Init() returns: false if pcNode is no such call.
//
//////////////////////////////////////////////////////////////////////////
bool CKillPathsFlow::MemberCall(CCPPSyntax* pcNode, uint32* puiState, bool bReport)
{
	CCPPSyntaxCallExpression*	pcCall;
	CCPPSyntaxMemberExpression*	pcMember;
	CCPPSyntax*					pcObject;
	CChars						szName;
	size						i;
	int							iLocal;
	bool						bChain;

	pcCall = (CCPPSyntaxCallExpression*)pcNode;
	pcMember = CalledMember(pcCall);
	if (pcMember == NULL)
	{
		return false;
	}
	pcObject = CPPSkipParentheses(pcMember->mpcObject);
	bChain = pcMember->mbArrow && pcObject && (pcObject->GetKind() == CPPS_CallExpression);
	if (bChain)
	{
		iLocal = ChainLocal(pcObject);
	}
	else
	{
		iLocal = MemberLocal(pcMember);
	}
	if ((iLocal < 0) || (pcMember->mpcName == NULL))
	{
		return false;
	}

	if (bChain)
	{
		Walk(pcObject, puiState, bReport);
	}
	for (i = 0; i < pcCall->macpArguments.NumElements(); i++)
	{
		Walk(pcCall->macpArguments.GetPtr(i), puiState, bReport);
	}
	szName.Init();
	TokenText(pcMember->mpcName->miLastToken, &szName);
	if (!bChain && szName.StartsWith("Init"))
	{
		SetBits(puiState, iLocal, true, false, false);
	}
	else if (!bChain && (szName.StartsWith("Read") || szName.StartsWith("Load")) && !Get(puiState, KILL_PATHS_LIVE(iLocal)))
	{
		SetBits(puiState, iLocal, true, false, true);
	}
	else if (IsKillName(szName.Text()))
	{
		Killed(iLocal, pcNode, puiState, bReport);
	}
	else
	{
		Used(iLocal, pcNode, puiState, bReport);
	}
	szName.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The local o of o.Init(...)->...: what o's Init returns is o (CChars's
// is), so the calls through it are o's.  -1 for another call.
//
//////////////////////////////////////////////////////////////////////////
int CKillPathsFlow::ChainLocal(CCPPSyntax* pcExpression)
{
	CCPPSyntaxMemberExpression*	pcMember;
	CCPPSyntax*					pcCallee;
	bool						bRead;

	pcExpression = CPPSkipParentheses(pcExpression);
	while (pcExpression && (pcExpression->GetKind() == CPPS_CallExpression))
	{
		pcCallee = CPPSkipParentheses(((CCPPSyntaxCallExpression*)pcExpression)->mpcCallee);
		if ((pcCallee == NULL) || (pcCallee->GetKind() != CPPS_MemberExpression))
		{
			return -1;
		}
		pcMember = (CCPPSyntaxMemberExpression*)pcCallee;
		if (!pcMember->mbArrow)
		{
			bRead = true;
			return (StartCalled(pcExpression, &bRead) >= 0) && !bRead ? FindLocal(pcMember->mpcObject) : -1;
		}
		pcExpression = CPPSkipParentheses(pcMember->mpcObject);
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The local whose Init, Read or Load pcExpression calls (o.Init(...)),
// pbRead true for a Read or Load; -1 for another.
//
//////////////////////////////////////////////////////////////////////////
int CKillPathsFlow::StartCalled(CCPPSyntax* pcExpression, bool* pbRead)
{
	CCPPSyntaxMemberExpression*	pcMember;
	CChars						szName;
	int							iLocal;

	pcExpression = CPPSkipParentheses(pcExpression);
	if ((pcExpression == NULL) || (pcExpression->GetKind() != CPPS_CallExpression))
	{
		return -1;
	}
	pcMember = CalledMember((CCPPSyntaxCallExpression*)pcExpression);
	if (pcMember == NULL)
	{
		return -1;
	}
	iLocal = MemberLocal(pcMember);
	if ((iLocal < 0) || (pcMember->mpcName == NULL))
	{
		return -1;
	}
	szName.Init();
	TokenText(pcMember->mpcName->miLastToken, &szName);
	*pbRead = szName.StartsWith("Read") || szName.StartsWith("Load");
	if (!szName.StartsWith("Init") && !*pbRead)
	{
		iLocal = -1;
	}
	szName.Kill();
	return iLocal;
}


//////////////////////////////////////////////////////////////////////////
//
// The way an Init failed: o.Init() false, or !o.Init() true.  An Init
// that fails holds nothing to Kill, nor does a Read that was to Init it.
//
//////////////////////////////////////////////////////////////////////////
void CKillPathsFlow::EdgeWorld(CCPPSyntax* pcCondition, bool bTrue, uint32* puiState)
{
	CCPPSyntaxUnaryExpression*	pcNot;
	int							iLocal;
	bool						bRead;

	pcCondition = CPPSkipParentheses(pcCondition);
	if (pcCondition->GetKind() == CPPS_UnaryExpression)
	{
		pcNot = (CCPPSyntaxUnaryExpression*)pcCondition;
		if (pcNot->meOperator != CT_LogicalNot)
		{
			return;
		}
		pcCondition = pcNot->mpcOperand;
		bTrue = !bTrue;
	}
	bRead = false;
	iLocal = StartCalled(pcCondition, &bRead);
	if ((iLocal < 0) || bTrue)
	{
		return;
	}
	if (!bRead || Get(puiState, KILL_PATHS_READ(iLocal)))
	{
		Set(puiState, KILL_PATHS_LIVE(iLocal), false);
		Set(puiState, KILL_PATHS_READ(iLocal), false);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The function is left at iToken: each local a path leaves Init and not
// Killed.
//
//////////////////////////////////////////////////////////////////////////
void CKillPathsFlow::Leaves(int iToken, const char* szWhere, uint32* puiState)
{
	CChars	szMessage;
	size	i;

	for (i = 0; i < mapcLocals.NumElements(); i++)
	{
		if (Get(puiState, KILL_PATHS_LIVE(i)) && !CleansItself(i))
		{
			szMessage.Init(" is Init on a path to ");
			szMessage.Append(szWhere)->Append(" and isn't Killed: what it holds is lost.  Kill it first.");
			FoundLocal(i, iToken, "", szMessage.Text());
			szMessage.Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CKillPathsFlow::EndWorld(uint32* puiState)
{
	CCPPSyntax*	pcBody;

	pcBody = mpcGraph->GetFunction()->mpcBody;
	Leaves(pcBody->miLastToken, "the end of the function", puiState);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CKillPathsFlow::Walk(CCPPSyntax* pcNode, uint32* puiState, bool bReport)
{
	CCPPSyntaxInitDeclarator*	pcDeclarator;
	CCPPSyntaxMemberExpression*	pcMember;
	CCPPSyntaxReturnStatement*	pcReturn;
	CCPPSyntaxBinaryExpression*	pcBinary;
	CCPPSyntax*					pcLeft;
	int							iLocal;
	bool						bAsserting;

	if (pcNode == NULL)
	{
		return;
	}
	switch (pcNode->GetKind())
	{
	case CPPS_InitDeclarator:
		pcDeclarator = (CCPPSyntaxInitDeclarator*)pcNode;
		Walk(pcDeclarator->mpcInitializer, puiState, bReport);
		iLocal = DeclaredLocal(pcDeclarator);
		if (iLocal >= 0)
		{
			HandedOn(iLocal, puiState);
		}
		return;

	case CPPS_CallExpression:
		if (MemberCall(pcNode, puiState, bReport))
		{
			return;
		}
		if (IsAssert((CCPPSyntaxCallExpression*)pcNode))
		{
			//noinspection HiddenArgumentMember: passed, it would be a parameter of every function the walk goes through.
			bAsserting = mbAsserting;
			mbAsserting = true;
			WalkChildren(pcNode, puiState, bReport);
			mbAsserting = bAsserting;
			return;
		}
		break;

	case CPPS_BinaryExpression:
		//A member set after the Kill: the local is filled by hand again, not used.
		pcBinary = (CCPPSyntaxBinaryExpression*)pcNode;
		pcLeft = CPPSkipParentheses(pcBinary->mpcLeft);
		if ((pcBinary->meOperator != CT_Assignment) || (pcLeft == NULL) || (pcLeft->GetKind() != CPPS_MemberExpression))
		{
			break;
		}
		iLocal = MemberLocal((CCPPSyntaxMemberExpression*)pcLeft);
		if ((iLocal < 0) || !Get(puiState, KILL_PATHS_KILLED(iLocal)))
		{
			break;
		}
		Walk(pcBinary->mpcRight, puiState, bReport);
		HandedOn(iLocal, puiState);
		return;

	case CPPS_MemberExpression:
		pcMember = (CCPPSyntaxMemberExpression*)pcNode;
		iLocal = MemberLocal(pcMember);
		if (iLocal >= 0)
		{
			Used(iLocal, pcNode, puiState, bReport);
			return;
		}
		break;

	case CPPS_IdExpression:
		//The local as a whole: passed, bound, assigned, its address taken or returned.
		iLocal = FindLocal(pcNode);
		if (iLocal >= 0)
		{
			HandedOn(iLocal, puiState);
		}
		return;

	case CPPS_ReturnStatement:
		pcReturn = (CCPPSyntaxReturnStatement*)pcNode;
		Walk(pcReturn->mpcValue, puiState, bReport);
		if (bReport)
		{
			Leaves(pcNode->miFirstToken, "this return", puiState);
		}
		return;

	default:
		break;
	}
	WalkChildren(pcNode, puiState, bReport);
}
