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
#include "BaseLib/MapStringInt.h"
#include "BaseLib/StringHelper.h"
#include "CppCompilerLib/CPPNameCharacters.h"
#include "CppCompilerLib/CppTokeniser.h"
#include "Analysis.h"
#include "OptionalCollaborator.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* COptionalCollaborator::GetName(void)
{
	return "OptionalCollaborator";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* COptionalCollaborator::GetFinds(void)
{
	return "A pointer tested for NULL where the branch it is set in calls one of its members and the other the same "
		"member of another object (`#!text p ? p->M() : q->M()`, or an if-else on `#!text p` or `#!text !p`), "
		"three times or more over pointers to one class (a field's type read from its declaration).  Reported "
		"once a class, at its first, naming the members.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* COptionalCollaborator::GetDo(void)
{
	return "Choose the object once and call the one chosen: an interface both implement, or a stand-in for the "
		"missing one.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier COptionalCollaborator::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Each analysed body's branches over an optional pointer, then those of
// each class reported together.
//
//////////////////////////////////////////////////////////////////////////
void COptionalCollaborator::Inspect(CAnalysis* pcAnalysis)
{
	size	i;

	mpcAnalysis = pcAnalysis;
	mpcIndex = pcAnalysis->GetIndex();
	mpcBodies = mpcIndex->GetBodies();
	mcLines.Init();
	masBranches.Init();
	for (muiBody = 0; muiBody < mpcBodies->NumBodies(); muiBody++)
	{
		mpsBody = mpcBodies->GetBody(muiBody);
		if (pcAnalysis->IsAnalysedBody(mpsBody))
		{
			InspectBody();
		}
	}
	Report();
	for (i = 0; i < masBranches.NumElements(); i++)
	{
		masBranches.Get(i)->szType.Kill();
		masBranches.Get(i)->szPointer.Kill();
		masBranches.Get(i)->szMember.Kill();
	}
	masBranches.Kill();
	mcLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The body's ternaries (p ? p->M() : q->M()) and if-elses (if (p) or
// if (!p), both branches braced).
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: a walk over the body's tokens, as FindClose's; what each does with a token differs.
void COptionalCollaborator::InspectBody(void)
{
	int32	i;
	int32	iTokens;

	iTokens = (int32)mpsBody->maiTokens.NumElements();
	for (i = 0; i < iTokens; i++)
	{
		if (IsText(i, "?"))
		{
			MatchTernary(i);
		}
		else if (IsText(i, "if"))
		{
			MatchIf(i);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// p ? p->M(...) : q->M(...), the ? at iToken: q any object but p.
//
//////////////////////////////////////////////////////////////////////////
void COptionalCollaborator::MatchTernary(int32 iToken)
{
	int32	iPointer;
	int32	iClose;
	int32	iColon;

	iPointer = iToken - 1;
	if ((iPointer < 0) || !IsName(iPointer) || !IsText(iToken + 1, GetText(iPointer)) || !IsText(iToken + 2, "->") || !IsName(iToken + 3) || !IsText(iToken + 4, "("))
	{
		return;
	}
	iClose = FindClose(iToken + 4, "(", ")");
	iColon = iClose + 1;
	if ((iClose < 0) || !IsText(iColon, ":"))
	{
		return;
	}
	if (CallsOnOther(iPointer, GetText(iToken + 3), iColon + 1, iColon + 1))
	{
		AddBranch(iPointer, GetText(iToken + 3));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// if (p) { ... } else { ... } or if (!p), the if at iToken: the branch
// where p is set calls p->M(, the other another's M.
//
//////////////////////////////////////////////////////////////////////////
void COptionalCollaborator::MatchIf(int32 iToken)
{
	int32	iPointer;
	int32	iFirstOpen;
	int32	iFirstClose;
	int32	iSecondOpen;
	int32	iSecondClose;
	bool	bNot;

	if (!IsText(iToken + 1, "("))
	{
		return;
	}
	bNot = IsText(iToken + 2, "!");
	iPointer = bNot ? iToken + 3 : iToken + 2;
	if (!IsName(iPointer) || !IsText(iPointer + 1, ")") || !IsText(iPointer + 2, "{"))
	{
		return;
	}
	iFirstOpen = iPointer + 2;
	iFirstClose = FindClose(iFirstOpen, "{", "}");
	if ((iFirstClose < 0) || !IsText(iFirstClose + 1, "else") || !IsText(iFirstClose + 2, "{"))
	{
		return;
	}
	iSecondOpen = iFirstClose + 2;
	iSecondClose = FindClose(iSecondOpen, "{", "}");
	if (iSecondClose < 0)
	{
		return;
	}
	if (bNot)
	{
		MatchCalls(iPointer, iSecondOpen + 1, iSecondClose - 1, iFirstOpen + 1, iFirstClose - 1);
	}
	else
	{
		MatchCalls(iPointer, iFirstOpen + 1, iFirstClose - 1, iSecondOpen + 1, iSecondClose - 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each p->M( in the own branch whose M another object's call in the
// other branch has too, added once.
//
//////////////////////////////////////////////////////////////////////////
void COptionalCollaborator::MatchCalls(int32 iPointer, int32 iOwnFirst, int32 iOwnLast, int32 iOtherFirst, int32 iOtherLast)
{
	int32	i;

	for (i = iOwnFirst; i + 3 <= iOwnLast; i++)
	{
		if (IsText(i, GetText(iPointer)) && IsText(i + 1, "->") && IsName(i + 2) && IsText(i + 3, "("))
		{
			if (CallsOnOther(iPointer, GetText(i + 2), iOtherFirst, iOtherLast))
			{
				AddBranch(iPointer, GetText(i + 2));
				return;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the tokens from iFirst (to iLast, or the first object's call,
// when iLast is iFirst) call szMember of an object that isn't p: q->M( or
// q.M(, q a name, a call's result or an element.
//
//////////////////////////////////////////////////////////////////////////
bool COptionalCollaborator::CallsOnOther(int32 iPointer, const char* szMember, int32 iFirst, int32 iLast)
{
	int32	i;
	int32	iEnd;
	int32	iTokens;

	iTokens = (int32)mpsBody->maiTokens.NumElements();
	iEnd = (iLast == iFirst) ? iTokens - 1 : iLast;
	for (i = iFirst + 1; i + 1 <= iEnd; i++)
	{
		if ((IsText(i - 1, "->") || IsText(i - 1, ".")) && IsText(i, szMember) && IsText(i + 1, "("))
		{
			return (i - 2 >= iFirst) && !(IsText(i - 2, GetText(iPointer)) && ((i - 3 < iFirst) || (!IsText(i - 3, "->") && !IsText(i - 3, "."))));
		}
		if ((iLast == iFirst) && (IsText(i, ";") || IsText(i, ",") || IsText(i, ")")))
		{
			return false;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A branch over the pointer at iPointer calling szMember, at the
// statement holding the pointer.  A function's branches over one pointer
// and one member are added once.
//
//////////////////////////////////////////////////////////////////////////
void COptionalCollaborator::AddBranch(int32 iPointer, const char* szMember)
{
	SOptionalBranch*		psBranch;
	SCPPIndexStatement*		psStatement;
	size					i;

	for (i = 0; i < masBranches.NumElements(); i++)
	{
		psBranch = masBranches.Get(i);
		if ((psBranch->uiBody == muiBody) && psBranch->szPointer.Equals(GetText(iPointer)) && psBranch->szMember.Equals(szMember))
		{
			return;
		}
	}
	psStatement = CAnalysis::FindInnermostStatement(mpsBody, iPointer);
	psBranch = masBranches.Add();
	psBranch->szType.Init();
	GetPointerType(GetText(iPointer), &psBranch->szType);
	psBranch->szPointer.Init(GetText(iPointer));
	psBranch->szMember.Init(szMember);
	psBranch->uiBody = muiBody;
	psBranch->iLine = (psStatement != NULL) ? psStatement->iLine : mpsBody->iLine;
	psBranch->iColumn = (psStatement != NULL) ? psStatement->iColumn : mpsBody->iColumn;
}


//////////////////////////////////////////////////////////////////////////
//
// The class a field of the body's class points at, read from its
// declaration; the pointer's own name if it isn't a field or its type
// can't be read.
//
//////////////////////////////////////////////////////////////////////////
void COptionalCollaborator::GetPointerType(const char* szPointer, CChars* pszDest)
{
	CChars				szType;
	CCPPIndexSymbol*	pcField;
	SCPPIndexLocation*	psPlace;
	const char*			szLine;
	int					iScope;
	int					iField;
	bool				bIndirect;

	iScope = (int)mpsBody->szName.FindFromEnd("::");
	iField = (iScope >= 0) ? CAnalysis::FindScopedSymbolIndex(mpcIndex, mpsBody->szName.Text(), (size)iScope, szPointer) : -1;
	pcField = (iField >= 0) ? mpcIndex->GetSymbol((size)iField) : NULL;
	psPlace = ((pcField != NULL) && (pcField->meKind == CPPSK_Field)) ? CAnalysis::GetFirstPlace(pcField) : NULL;
	szLine = mcLines.GetPlaceLine(mpcIndex, psPlace);
	if ((szLine != NULL) && CSourceLines::ReadTypeBefore(szLine, psPlace->iColumn, &szType, &bIndirect))
	{
		pszDest->Append(szType);
		szType.Kill();
		return;
	}
	pszDest->Append(szPointer);
}


//////////////////////////////////////////////////////////////////////////
//
// Each class with OPTIONAL_COLLABORATOR_FEWEST branches or more, reported
// at its first, naming its pointers' members.
//
//////////////////////////////////////////////////////////////////////////
void COptionalCollaborator::Report(void)
{
	CMapStringInt		cCounts;
	CArrayChars			aszMembers;
	SOptionalBranch*	psBranch;
	SOptionalBranch*	psFirst;
	SCPPIndexBody*		psBody;
	CChars				szMessage;
	size				i;
	size				j;
	int32				iCount;

	cCounts.Init();
	for (i = 0; i < masBranches.NumElements(); i++)
	{
		psBranch = masBranches.Get(i);
		cCounts.Put(psBranch->szType.Text(), cCounts.Get(psBranch->szType.Text(), 0) + 1);
	}
	for (i = 0; i < masBranches.NumElements(); i++)
	{
		psFirst = masBranches.Get(i);
		iCount = cCounts.Get(psFirst->szType.Text(), 0);
		if (iCount < OPTIONAL_COLLABORATOR_FEWEST)
		{
			continue;
		}
		cCounts.Put(psFirst->szType.Text(), 0);
		aszMembers.Init();
		for (j = i; j < masBranches.NumElements(); j++)
		{
			psBranch = masBranches.Get(j);
			if (psBranch->szType.Equals(psFirst->szType) && !aszMembers.Contains(psBranch->szMember.Text()))
			{
				aszMembers.Add(psBranch->szMember.Text());
			}
		}
		szMessage.Init(psFirst->szType.Text());
		szMessage.Append(" is optional in ");
		szMessage.Append(iCount);
		szMessage.Append(" branches: each tests a pointer to it (");
		szMessage.Append(psFirst->szPointer);
		szMessage.Append(") for NULL and calls its member or the same member of another object (");
		for (j = 0; (j < aszMembers.NumElements()) && (j < OPTIONAL_COLLABORATOR_NAMED); j++)
		{
			if (j > 0)
			{
				szMessage.Append(", ");
			}
			szMessage.Append(aszMembers.GetText(j));
		}
		if (aszMembers.NumElements() > OPTIONAL_COLLABORATOR_NAMED)
		{
			szMessage.Append(" and ");
			szMessage.Append((int32)(aszMembers.NumElements() - OPTIONAL_COLLABORATOR_NAMED));
			szMessage.Append(" more");
		}
		szMessage.Append(").  Choose the object once, and call the one chosen: an interface both implement, or a stand-in for the missing one.");
		psBody = mpcBodies->GetBody(psFirst->uiBody);
		mpcAnalysis->AddBodyFinding(this, psBody, psFirst->iLine, psFirst->iColumn, szMessage.Text());
		szMessage.Kill();
		aszMembers.Kill();
	}
	cCounts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The token closing the one at iOpen, or -1.
//
//////////////////////////////////////////////////////////////////////////
int32 COptionalCollaborator::FindClose(int32 iOpen, const char* szOpen, const char* szClose)
{
	int32	i;
	int32	iDepth;
	int32	iTokens;

	iTokens = (int32)mpsBody->maiTokens.NumElements();
	iDepth = 0;
	for (i = iOpen; i < iTokens; i++)
	{
		if (IsText(i, szOpen))
		{
			iDepth++;
		}
		else if (IsText(i, szClose))
		{
			iDepth--;
			if (iDepth == 0)
			{
				return i;
			}
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* COptionalCollaborator::GetText(int32 iToken)
{
	return mpcBodies->GetTokenText(mpsBody, iToken);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool COptionalCollaborator::IsText(int32 iToken, const char* szText)
{
	if ((iToken < 0) || (iToken >= (int32)mpsBody->maiTokens.NumElements()))
	{
		return false;
	}
	return StringCompare(GetText(iToken), szText) == 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the token is a name: a local or another, not a literal or a
// keyword.
//
//////////////////////////////////////////////////////////////////////////
bool COptionalCollaborator::IsName(int32 iToken)
{
	int32		iKind;
	const char*	szText;

	if ((iToken < 0) || (iToken >= (int32)mpsBody->maiTokens.NumElements()))
	{
		return false;
	}
	iKind = mpsBody->maiTokens.GetValue((size)iToken) & CPP_BODY_TOKEN_KIND_MASK;
	szText = GetText(iToken);
	return ((iKind == CPPBT_Fixed) || (iKind == CPPBT_Local)) && IsCPPNameStart(szText[0]) && !IsCPPKeyword(szText, StrLen(szText), false);
}
