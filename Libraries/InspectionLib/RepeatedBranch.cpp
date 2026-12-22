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
#include "BaseLib/StringHelper.h"
#include "CppCompilerLib/CppTokeniser.h"
#include "Analysis.h"
#include "RepeatedBranch.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CRepeatedBranch::GetName(void)
{
	return "RepeatedBranch";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CRepeatedBranch::GetFinds(void)
{
	return "Four branches or more one after another the same but for names and literals, each calling something: "
		"the bodies of an if-else chain and the ifs straight after it, of three statements or more each, or a "
		"switch's case bodies of two or more besides a break or a return of a constant.  Reported once a "
		"statement, its longest run.  Not a table (cases setting values, calling nothing), a dispatch (each case "
		"one call and a return), guards of two statements, nor branches that differ only in labels and in the "
		"function (or object) a call standing as a statement calls, each doing its own thing.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CRepeatedBranch::GetDo(void)
{
	return "Write the shared part once, a function taking what differs, or a table of what differs, and call it "
		"from each.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CRepeatedBranch::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Each analysed body's blocks, their statements in order, and each of
// its switches.
//
//////////////////////////////////////////////////////////////////////////
void CRepeatedBranch::Inspect(CAnalysis* pcAnalysis)
{
	CArrayInt				aiBlock;
	SCPPIndexStatement*		psStatement;
	size					i;
	size					j;
	int32					iBlock;
	int32					iBlocks;

	mpcAnalysis = pcAnalysis;
	mpcBodies = pcAnalysis->GetIndex()->GetBodies();
	mcTokens.Init(mpcBodies);
	masBodyTokens.Init();
	aiBlock.Init();
	for (i = 0; i < mpcBodies->NumBodies(); i++)
	{
		mpsBody = mpcBodies->GetBody(i);
		if (!pcAnalysis->IsAnalysedBody(mpsBody))
		{
			continue;
		}
		masBodyTokens.ReInit();
		iBlocks = 0;
		for (j = 0; j < mpsBody->masStatements.NumElements(); j++)
		{
			psStatement = mpsBody->masStatements.Get(j);
			if (psStatement->iBlock >= iBlocks)
			{
				iBlocks = psStatement->iBlock + 1;
			}
			if (StringCompare(mpcBodies->GetText(mpsBody->maiTokens.GetValue((size)psStatement->iFirst)), "switch") == 0)
			{
				InspectSwitch(psStatement);
			}
		}
		for (iBlock = 0; iBlock < iBlocks; iBlock++)
		{
			aiBlock.ReInit();
			for (j = 0; j < mpsBody->masStatements.NumElements(); j++)
			{
				if (mpsBody->masStatements.Get(j)->iBlock == iBlock)
				{
					aiBlock.Add((int32)j);
				}
			}
			InspectBlock(&aiBlock);
		}
	}
	aiBlock.Kill();
	masBodyTokens.Kill();
	mcTokens.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A block's statements, in order: each run of if statements one after
// another, their chains' bodies together.
//
//////////////////////////////////////////////////////////////////////////
void CRepeatedBranch::InspectBlock(CArrayInt* paiStatements)
{
	CArrayRepeatedBranchBodies	asBodies;
	SCPPIndexStatement*			psStatement;
	SCPPIndexStatement*			psFirst;
	size						i;

	asBodies.Init();
	psFirst = NULL;
	for (i = 0; i <= paiStatements->NumElements(); i++)
	{
		psStatement = (i < paiStatements->NumElements()) ? mpsBody->masStatements.Get((size)paiStatements->GetValue(i)) : NULL;
		if ((psStatement != NULL) && IsAfterElse(psStatement))
		{
			continue;
		}
		if (psStatement != NULL)
		{
			mcTokens.Gather(mpsBody, psStatement, true);
			if (mcTokens.Is(0, "if"))
			{
				if (psFirst == NULL)
				{
					psFirst = psStatement;
				}
				if (AddChain(&asBodies))
				{
					continue;
				}
			}
		}
		if (psFirst != NULL)
		{
			ReportRuns(psFirst, &asBodies, "if", REPEATED_BRANCH_FEWEST_IF);
		}
		asBodies.ReInit();
		psFirst = NULL;
	}
	asBodies.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the statement is an else's (an else if's if): its chain's
// first if has its bodies.
//
//////////////////////////////////////////////////////////////////////////
bool CRepeatedBranch::IsAfterElse(SCPPIndexStatement* psStatement)
{
	return (psStatement->iFirst > 0) && (StringCompare(mpcBodies->GetText(mpsBody->maiTokens.GetValue((size)(psStatement->iFirst - 1))), "else") == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The bodies of the if-else chain in mcTokens, added to pasBodies; false
// if it isn't one the tokens read (a macro's).  An else's own body isn't
// a branch of the run.
//
//////////////////////////////////////////////////////////////////////////
bool CRepeatedBranch::AddChain(CArrayRepeatedBranchBodies* pasBodies)
{
	size	uiAt;
	size	uiClose;

	uiAt = 0;
	for (;;)
	{
		if (!mcTokens.Is(uiAt, "if") || !mcTokens.Is(uiAt + 1, "("))
		{
			return false;
		}
		uiClose = mcTokens.FindClose(uiAt + 1);
		if (uiClose == ARRAY_ELEMENT_NOT_FOUND)
		{
			return false;
		}
		uiAt = AddBranch(uiClose + 1, pasBodies, true);
		if ((uiAt == ARRAY_ELEMENT_NOT_FOUND) || !mcTokens.Is(uiAt, "else"))
		{
			return uiAt != ARRAY_ELEMENT_NOT_FOUND;
		}
		if (!mcTokens.Is(uiAt + 1, "if"))
		{
			return AddBranch(uiAt + 1, pasBodies, false) != ARRAY_ELEMENT_NOT_FOUND;
		}
		uiAt++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The branch starting at uiFrom, a braced block or one statement, added
// if bAdd; the token after it, or ARRAY_ELEMENT_NOT_FOUND.
//
//////////////////////////////////////////////////////////////////////////
size CRepeatedBranch::AddBranch(size uiFrom, CArrayRepeatedBranchBodies* pasBodies, bool bAdd)
{
	size	uiEnd;

	if (mcTokens.Is(uiFrom, "{"))
	{
		uiEnd = FindBraceClose(uiFrom);
		if (uiEnd == ARRAY_ELEMENT_NOT_FOUND)
		{
			return ARRAY_ELEMENT_NOT_FOUND;
		}
		if (bAdd)
		{
			AddBody(uiFrom + 1, uiEnd, pasBodies);
		}
		return uiEnd + 1;
	}
	uiEnd = FindStatementEnd(uiFrom);
	if (uiEnd == ARRAY_ELEMENT_NOT_FOUND)
	{
		return ARRAY_ELEMENT_NOT_FOUND;
	}
	if (bAdd)
	{
		AddBody(uiFrom, uiEnd + 1, pasBodies);
	}
	return uiEnd + 1;
}


//////////////////////////////////////////////////////////////////////////
//
// A body of the tokens uiFirst to uiEnd (not included), with its
// statements counted (its ;s, but a jump's: IsJump) and whether it calls
// something, its tokens copied to masBodyTokens.  An empty one (a case
// falling through) isn't added.
//
//////////////////////////////////////////////////////////////////////////
void CRepeatedBranch::AddBody(size uiFirst, size uiEnd, CArrayRepeatedBranchBodies* pasBodies)
{
	SRepeatedBranchBody*	psBody;
	const char*				szText;
	size					i;

	if (uiFirst >= uiEnd)
	{
		return;
	}
	psBody = pasBodies->Add();
	psBody->uiFirst = masBodyTokens.NumElements();
	AddBodyTokens(uiFirst, uiEnd);
	psBody->uiEnd = masBodyTokens.NumElements();
	psBody->uiStatements = 0;
	psBody->bCalls = false;
	for (i = uiFirst; i < uiEnd; i++)
	{
		if (mcTokens.Is(i, ";") && !IsJump(uiFirst, i))
		{
			psBody->uiStatements++;
		}
		if (mcTokens.IsName(i) && mcTokens.Is(i + 1, "(") && (i + 1 < uiEnd))
		{
			szText = mcTokens.GetText(i);
			if (!IsCPPKeyword(szText, StrLen(szText), false))
			{
				psBody->bCalls = true;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the ; at uiSemicolon ends a jump out: a break, a continue, or
// a return of nothing or of a constant (a case's "return true;" is its
// break).
//
//////////////////////////////////////////////////////////////////////////
bool CRepeatedBranch::IsJump(size uiFirst, size uiSemicolon)
{
	size	uiValue;

	if (uiSemicolon == uiFirst)
	{
		return false;
	}
	if (mcTokens.Is(uiSemicolon - 1, "break") || mcTokens.Is(uiSemicolon - 1, "continue") || mcTokens.Is(uiSemicolon - 1, "return"))
	{
		return true;
	}
	if ((uiSemicolon - 1 == uiFirst) || !mcTokens.Is(uiSemicolon - 2, "return"))
	{
		return false;
	}
	uiValue = uiSemicolon - 1;
	return IsCPPBodyLiteral(mcTokens.GetKind(uiValue)) || mcTokens.Is(uiValue, "true") || mcTokens.Is(uiValue, "false") || mcTokens.Is(uiValue, "NULL");
}


//////////////////////////////////////////////////////////////////////////
//
// A switch's case bodies, in order.
//
//////////////////////////////////////////////////////////////////////////
void CRepeatedBranch::InspectSwitch(SCPPIndexStatement* psStatement)
{
	CArrayRepeatedBranchBodies	asBodies;
	size						uiOpen;
	size						uiClose;
	size						uiColon;
	size						uiStart;
	size						i;
	int32						iDepth;
	const char*					szText;

	mcTokens.Gather(mpsBody, psStatement, true);
	if (!mcTokens.Is(1, "("))
	{
		return;
	}
	uiOpen = mcTokens.FindClose(1);
	if ((uiOpen == ARRAY_ELEMENT_NOT_FOUND) || !mcTokens.Is(uiOpen + 1, "{"))
	{
		return;
	}
	uiOpen++;
	uiClose = FindBraceClose(uiOpen);
	if (uiClose == ARRAY_ELEMENT_NOT_FOUND)
	{
		return;
	}
	asBodies.Init();
	uiStart = ARRAY_ELEMENT_NOT_FOUND;
	iDepth = 0;
	for (i = uiOpen + 1; i < uiClose; i++)
	{
		if ((iDepth == 0) && IsLabel(i, &uiColon))
		{
			if (uiStart != ARRAY_ELEMENT_NOT_FOUND)
			{
				AddBody(uiStart, i, &asBodies);
			}
			uiStart = uiColon + 1;
			i = uiColon;
			continue;
		}
		szText = mcTokens.GetText(i);
		if ((StringCompare(szText, "{") == 0) || (StringCompare(szText, "(") == 0) || (StringCompare(szText, "[") == 0))
		{
			iDepth++;
		}
		else if ((StringCompare(szText, "}") == 0) || (StringCompare(szText, ")") == 0) || (StringCompare(szText, "]") == 0))
		{
			iDepth--;
		}
	}
	if (uiStart != ARRAY_ELEMENT_NOT_FOUND)
	{
		AddBody(uiStart, uiClose, &asBodies);
	}
	ReportRuns(psStatement, &asBodies, "case", REPEATED_BRANCH_FEWEST_CASE);
	asBodies.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a case or default label starts at uiIndex; *puiColon is its :.
//
//////////////////////////////////////////////////////////////////////////
bool CRepeatedBranch::IsLabel(size uiIndex, size* puiColon)
{
	size	i;

	if (mcTokens.Is(uiIndex, "default") && mcTokens.Is(uiIndex + 1, ":"))
	{
		*puiColon = uiIndex + 1;
		return true;
	}
	if (!mcTokens.Is(uiIndex, "case"))
	{
		return false;
	}
	for (i = uiIndex + 1; i < mcTokens.NumTokens(); i++)
	{
		if (mcTokens.Is(i, ":"))
		{
			*puiColon = i;
			return true;
		}
		if (mcTokens.Is(i, ";") || mcTokens.Is(i, "{"))
		{
			return false;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The longest run of REPEATED_BRANCH_FEWEST_BODIES bodies or more one
// after another the same shape, each calling something and of uiFewest
// statements or more, reported at the statement holding them: once, as
// a switch may have two.  Not a run whose bodies each do their own thing
// (DifferInActionsOnly).
//
//////////////////////////////////////////////////////////////////////////
void CRepeatedBranch::ReportRuns(SCPPIndexStatement* psStatement, CArrayRepeatedBranchBodies* pasBodies, const char* szKind, size uiFewest)
{
	SRepeatedBranchBody*	psFirst;
	SRepeatedBranchBody*	psLongest;
	size					uiStart;
	size					uiEnd;
	size					uiLongest;
	CChars					szMessage;

	psLongest = NULL;
	uiLongest = 0;
	uiStart = 0;
	while (uiStart < pasBodies->NumElements())
	{
		psFirst = pasBodies->Get(uiStart);
		uiEnd = uiStart + 1;
		while ((uiEnd < pasBodies->NumElements()) && IsSameShape(psFirst, pasBodies->Get(uiEnd)))
		{
			uiEnd++;
		}
		if ((uiEnd - uiStart > uiLongest) && (uiEnd - uiStart >= REPEATED_BRANCH_FEWEST_BODIES) && psFirst->bCalls && (psFirst->uiStatements >= uiFewest) && !DifferInActionsOnly(pasBodies, uiStart, uiEnd))
		{
			psLongest = psFirst;
			uiLongest = uiEnd - uiStart;
		}
		uiStart = uiEnd;
	}
	if (psLongest == NULL)
	{
		return;
	}
	szMessage.Init("These ");
	szMessage.Append((int32)uiLongest);
	szMessage.Append(" ");
	szMessage.Append(szKind);
	szMessage.Append(" bodies one after another are the same but for names and literals, ");
	szMessage.Append((int32)psLongest->uiStatements);
	szMessage.Append(" statements each.  Write the shared part once, a function taking what differs (or a table of what differs), and call it from each.");
	mpcAnalysis->AddBodyFinding(this, mpsBody, psStatement->iLine, psStatement->iColumn, szMessage.Text());
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two bodies are the same token for token, each name, local and
// literal standing for any of its kind.
//
//////////////////////////////////////////////////////////////////////////
bool CRepeatedBranch::IsSameShape(SRepeatedBranchBody* psBody, SRepeatedBranchBody* psOther)
{
	size	i;

	if ((psBody->uiEnd - psBody->uiFirst) != (psOther->uiEnd - psOther->uiFirst))
	{
		return false;
	}
	for (i = 0; i < psBody->uiEnd - psBody->uiFirst; i++)
	{
		if (masBodyTokens.Get(psBody->uiFirst + i)->iShape != masBodyTokens.Get(psOther->uiFirst + i)->iShape)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the bodies uiStart to uiEnd (not included), the same shape,
// differ only in literals and in what calls standing as statements call
// (the function, or the object it is called on), a name differing: each
// branch does its own thing, as fields printed one by one, a label and a
// getter each, do.  A differing call whose value is used (assigned,
// returned, tested or passed on) is one job given what differs, and the
// run is reported.
//
//////////////////////////////////////////////////////////////////////////
bool CRepeatedBranch::DifferInActionsOnly(CArrayRepeatedBranchBodies* pasBodies, size uiStart, size uiEnd)
{
	SRepeatedBranchBody*	psFirst;
	SRepeatedBranchToken*	psToken;
	size					i;
	size					j;
	bool					bName;
	bool					bDiffers;

	psFirst = pasBodies->Get(uiStart);
	bName = false;
	for (i = psFirst->uiFirst; i < psFirst->uiEnd; i++)
	{
		psToken = masBodyTokens.Get(i);
		bDiffers = false;
		for (j = uiStart + 1; j < uiEnd; j++)
		{
			if (psToken->iToken != masBodyTokens.Get(pasBodies->Get(j)->uiFirst + i - psFirst->uiFirst)->iToken)
			{
				bDiffers = true;
			}
		}
		if (bDiffers && !psToken->bLiteral)
		{
			if (!psToken->bCallee)
			{
				return false;
			}
			bName = true;
		}
	}
	return bName;
}


//////////////////////////////////////////////////////////////////////////
//
// The tokens uiFirst to uiEnd (not included) of mcTokens added to
// masBodyTokens: each one's shape, and whether it is a literal or a name
// in what a call standing as a statement calls.
//
//////////////////////////////////////////////////////////////////////////
void CRepeatedBranch::AddBodyTokens(size uiFirst, size uiEnd)
{
	SRepeatedBranchToken*	psToken;
	size					i;
	size					uiStatement;
	size					uiCalleeEnd;

	uiStatement = uiFirst;
	uiCalleeEnd = uiFirst;
	for (i = uiFirst; i < uiEnd; i++)
	{
		if ((i == uiFirst) || mcTokens.Is(i - 1, ";") || mcTokens.Is(i - 1, "{") || mcTokens.Is(i - 1, "}"))
		{
			uiStatement = i;
			uiCalleeEnd = FindCalleeEnd(i, uiEnd);
		}
		psToken = masBodyTokens.Add();
		psToken->iShape = GetShape(i);
		psToken->iToken = mcTokens.GetToken(i);
		psToken->bLiteral = IsCPPBodyLiteral(mcTokens.GetKind(i));
		psToken->bCallee = (i >= uiStatement) && (i < uiCalleeEnd);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The ( of the call standing as the statement starting at uiFrom (its
// callee a name, or names joined by ., -> or ::; its value unused), or
// uiFrom if the statement isn't one.
//
//////////////////////////////////////////////////////////////////////////
size CRepeatedBranch::FindCalleeEnd(size uiFrom, size uiEnd)
{
	const char*	szText;
	size		i;
	size		uiClose;

	if (!mcTokens.IsName(uiFrom))
	{
		return uiFrom;
	}
	szText = mcTokens.GetText(uiFrom);
	if (IsCPPKeyword(szText, StrLen(szText), false))
	{
		return uiFrom;
	}
	i = uiFrom + 1;
	while ((mcTokens.Is(i, ".") || mcTokens.Is(i, "->") || mcTokens.Is(i, "::")) && mcTokens.IsName(i + 1))
	{
		i += 2;
	}
	if ((i >= uiEnd) || !mcTokens.Is(i, "("))
	{
		return uiFrom;
	}
	uiClose = mcTokens.FindClose(i);
	if ((uiClose == ARRAY_ELEMENT_NOT_FOUND) || (uiClose + 1 >= uiEnd) || !mcTokens.Is(uiClose + 1, ";"))
	{
		return uiFrom;
	}
	return i;
}


//////////////////////////////////////////////////////////////////////////
//
// A token as a shape compares it: a name (not a keyword) or a local -1, a
// literal its kind negated, anything else its text.
//
//////////////////////////////////////////////////////////////////////////
int32 CRepeatedBranch::GetShape(size uiIndex)
{
	int32		iKind;
	const char*	szText;

	iKind = mcTokens.GetKind(uiIndex);
	if (IsCPPBodyLiteral(iKind))
	{
		return -2 - iKind;
	}
	if (mcTokens.IsName(uiIndex))
	{
		szText = mcTokens.GetText(uiIndex);
		if (!IsCPPKeyword(szText, StrLen(szText), false))
		{
			return -1;
		}
	}
	return mcTokens.GetToken(uiIndex) >> CPP_BODY_TOKEN_KIND_BITS;
}


//////////////////////////////////////////////////////////////////////////
//
// The } closing the { at uiOpen, or ARRAY_ELEMENT_NOT_FOUND.
//
//////////////////////////////////////////////////////////////////////////
size CRepeatedBranch::FindBraceClose(size uiOpen)
{
	size	i;
	int32	iDepth;

	iDepth = 0;
	for (i = uiOpen; i < mcTokens.NumTokens(); i++)
	{
		if (mcTokens.Is(i, "{"))
		{
			iDepth++;
		}
		else if (mcTokens.Is(i, "}"))
		{
			iDepth--;
			if (iDepth == 0)
			{
				return i;
			}
		}
	}
	return ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
// The ; ending the statement starting at uiFrom, outside brackets and
// braces, or ARRAY_ELEMENT_NOT_FOUND.  An if, for or while inside it is
// read through: its ; is the statement's.
//
//////////////////////////////////////////////////////////////////////////
size CRepeatedBranch::FindStatementEnd(size uiFrom)
{
	size	i;
	int32	iDepth;

	iDepth = 0;
	for (i = uiFrom; i < mcTokens.NumTokens(); i++)
	{
		if (mcTokens.Is(i, "{") || mcTokens.Is(i, "(") || mcTokens.Is(i, "["))
		{
			iDepth++;
		}
		else if (mcTokens.Is(i, "}") || mcTokens.Is(i, ")") || mcTokens.Is(i, "]"))
		{
			iDepth--;
			if ((iDepth == 0) && mcTokens.Is(i, "}"))
			{
				return i;
			}
		}
		else if ((iDepth == 0) && mcTokens.Is(i, ";"))
		{
			return i;
		}
	}
	return ARRAY_ELEMENT_NOT_FOUND;
}
