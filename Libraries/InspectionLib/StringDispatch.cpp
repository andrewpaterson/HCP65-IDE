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
#include "BaseLib/StringHelper.h"
#include "Analysis.h"
#include "StringDispatch.h"


//Whether a character can be part of a name or a number.
//The functions comparing two strings, 0 when they're equal.
static const char*	gaszStringDispatchCompares[] = { "StringCompare", "StringInsensitiveCompare", "strcmp", "stricmp", "strcasecmp", "_stricmp", NULL };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CStringDispatch::GetName(void)
{
	return "StringDispatch";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CStringDispatch::GetFinds(void)
{
	return "An if-else ladder comparing one value with four strings or more ([`StringCompare`], `#!text strcmp`, "
		"`Equals`), every branch, its `else`'s too, setting one target to a constant or returning one.  Not "
		"separate ifs, a ladder any branch of which does more or sets something else, nor one over a program's "
		"arguments.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CStringDispatch::GetDo(void)
{
	return "Put the strings and their values in a table (an array of pairs, looked up with [`FindStringInTable`], "
		"or a [`CHashMapString`]) and look the value up.";
}


//////////////////////////////////////////////////////////////////////////
//
// New: Review until a sample of its findings has been read.
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CStringDispatch::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Each statement starting "if" of each body of a file analysed: an
// if-else ladder is one statement of its block.
//
//////////////////////////////////////////////////////////////////////////
void CStringDispatch::Inspect(CAnalysis* pcAnalysis)
{
	SCPPIndexStatement*	psStatement;
	size				i;
	size				j;

	mpcAnalysis = pcAnalysis;
	mpcBodies = pcAnalysis->GetIndex()->GetBodies();
	for (i = 0; i < mpcBodies->NumBodies(); i++)
	{
		mpsBody = mpcBodies->GetBody(i);
		if (!pcAnalysis->IsAnalysed(pcAnalysis->GetIndex()->GetFileName(mpsBody->uiFile)))
		{
			continue;
		}
		for (j = 0; j < mpsBody->masStatements.NumElements(); j++)
		{
			psStatement = mpsBody->masStatements.Get(j);
			if (IsText(psStatement->iFirst, "if"))
			{
				InspectStatement(psStatement);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An if-else ladder: each rung comparing one subject with a string, each
// branch giving one target a constant.  Reported when it has
// STRING_DISPATCH_MINIMUM_RUNGS rungs or more.
//
//////////////////////////////////////////////////////////////////////////
void CStringDispatch::InspectStatement(SCPPIndexStatement* psStatement)
{
	CChars	szSubject;
	CChars	szTarget;
	CChars	szRungSubject;
	CChars	szRungTarget;
	CChars	szMessage;
	int32	iToken;
	int32	iClose;
	int32	iLast;
	int32	iRungs;
	bool	bLadder;
	bool	bSame;

	szSubject.Init();
	szTarget.Init();
	iLast = psStatement->iLast;
	iToken = psStatement->iFirst;
	iRungs = 0;
	bLadder = true;
	for (;;)
	{
		if (!IsText(iToken, "if") || !IsText(iToken + 1, "("))
		{
			bLadder = false;
			break;
		}
		iClose = FindClose(iToken + 1, iLast);
		szRungSubject.Init();
		szRungTarget.Init();
		bSame = (iClose > 0) && MatchCompare(iToken + 2, iClose - 1, &szRungSubject);
		if (bSame)
		{
			iToken = MatchBranch(iClose + 1, iLast, &szRungTarget);
			bSame = (iToken > 0);
		}
		if (bSame && (iRungs == 0))
		{
			szSubject.Append(szRungSubject);
			szTarget.Append(szRungTarget);
		}
		bSame = bSame && szSubject.Equals(szRungSubject) && szTarget.Equals(szRungTarget);
		szRungSubject.Kill();
		szRungTarget.Kill();
		if (!bSame)
		{
			bLadder = false;
			break;
		}
		iRungs++;
		if ((iToken > iLast) || !IsText(iToken, "else"))
		{
			break;
		}
		if (IsText(iToken + 1, "if"))
		{
			iToken++;
			continue;
		}
		szRungTarget.Init();
		iToken = MatchBranch(iToken + 1, iLast, &szRungTarget);
		bLadder = (iToken > 0) && szTarget.Equals(szRungTarget);
		szRungTarget.Kill();
		break;
	}

	if (bLadder && (iRungs >= STRING_DISPATCH_MINIMUM_RUNGS) && !szSubject.ContainsIgnoreCase("arg"))
	{
		szMessage.Init("An if-else ladder compares ");
		szMessage.Append(szSubject);
		szMessage.Append(" with ");
		szMessage.Append(iRungs);
		szMessage.Append(" strings, each branch ");
		if (szTarget.Equals("return"))
		{
			szMessage.Append("returning a constant");
		}
		else
		{
			szMessage.Append("setting ");
			szMessage.Append(szTarget);
			szMessage.Append(" to a constant");
		}
		szMessage.Append(": put the strings and their values in a table (an array of pairs, looked up with FindStringInTable, or a CHashMapString) and look the value up.");
		mpcAnalysis->AddFinding(this, mpcAnalysis->GetIndex()->GetFileName(mpsBody->uiFile), psStatement->iLine, psStatement->iColumn, szMessage.Text());
		szMessage.Kill();
	}
	szTarget.Kill();
	szSubject.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A branch, braced or not, of one statement giving a constant: its target
// (pszTarget, "return" for a return) and the token after it, or -1.
//
//////////////////////////////////////////////////////////////////////////
int32 CStringDispatch::MatchBranch(int32 iFirst, int32 iLast, CChars* pszTarget)
{
	int32	iClose;
	int32	iEnd;

	if (iFirst > iLast)
	{
		return -1;
	}
	if (IsText(iFirst, "{"))
	{
		iClose = FindClose(iFirst, iLast);
		if (iClose < 0)
		{
			return -1;
		}
		iEnd = MatchConstantStatement(iFirst + 1, iClose - 1, pszTarget);
		return (iEnd == iClose) ? iClose + 1 : -1;
	}
	return MatchConstantStatement(iFirst, iLast, pszTarget);
}


//////////////////////////////////////////////////////////////////////////
//
// "return constant;" or "target = constant;" from iFirst: its target and
// the token after its ";", or -1.
//
//////////////////////////////////////////////////////////////////////////
int32 CStringDispatch::MatchConstantStatement(int32 iFirst, int32 iLast, CChars* pszTarget)
{
	int32	iEnd;
	int32	iEquals;
	int32	i;

	iEnd = FindTopLevel(iFirst, iLast, ";");
	if (iEnd < 0)
	{
		return -1;
	}
	if (IsText(iFirst, "return"))
	{
		if (!IsConstant(iFirst + 1, iEnd - 1))
		{
			return -1;
		}
		pszTarget->Append("return");
		return iEnd + 1;
	}
	iEquals = FindTopLevel(iFirst, iEnd - 1, "=");
	if ((iEquals <= iFirst) || !IsConstant(iEquals + 1, iEnd - 1))
	{
		return -1;
	}
	for (i = iFirst; i < iEquals; i++)
	{
		if (IsText(i, "(") || IsText(i, "{"))
		{
			return -1;
		}
	}
	AppendTokens(iFirst, iEquals - 1, pszTarget);
	return iEnd + 1;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a condition compares a subject with one string literal:
// "StringCompare(s, "x") == 0", "!StringCompare(s, "x")", "s.Equals("x")".  Its
// subject's text in pszSubject.
//
//////////////////////////////////////////////////////////////////////////
bool CStringDispatch::MatchCompare(int32 iFirst, int32 iLast, CChars* pszSubject)
{
	int32	iClose;
	int32	iComma;
	int32	i;
	bool	bNot;
	bool	bCompare;

	if (iLast - iFirst >= 4 && IsText(iLast - 3, "Equals") && IsText(iLast - 2, "(") && (GetKind(iLast - 1) == CPPBT_String) && IsText(iLast, ")") && (IsText(iLast - 4, ".") || IsText(iLast - 4, "->")))
	{
		if (iLast - 5 < iFirst)
		{
			return false;
		}
		AppendTokens(iFirst, iLast - 5, pszSubject);
		return true;
	}

	bNot = IsText(iFirst, "!");
	if (bNot)
	{
		iFirst++;
	}
	bCompare = false;
	for (i = 0; gaszStringDispatchCompares[i] != NULL; i++)
	{
		bCompare = bCompare || IsText(iFirst, gaszStringDispatchCompares[i]);
	}
	if (!bCompare || !IsText(iFirst + 1, "("))
	{
		return false;
	}
	iClose = FindClose(iFirst + 1, iLast);
	if (iClose < 0)
	{
		return false;
	}
	if (bNot ? (iClose != iLast) : ((iClose + 2 != iLast) || !IsText(iClose + 1, "==") || !IsText(iClose + 2, "0")))
	{
		return false;
	}
	iComma = FindTopLevel(iFirst + 2, iClose - 1, ",");
	if (iComma < 0)
	{
		return false;
	}
	if ((iComma + 1 == iClose - 1) && (GetKind(iComma + 1) == CPPBT_String) && (iComma - 1 >= iFirst + 2))
	{
		AppendTokens(iFirst + 2, iComma - 1, pszSubject);
		return true;
	}
	if ((iComma - 1 == iFirst + 2) && (GetKind(iFirst + 2) == CPPBT_String) && (iComma + 1 <= iClose - 1))
	{
		AppendTokens(iComma + 1, iClose - 1, pszSubject);
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether tokens are a constant: a literal, a negative number, a name
// (an enumerator, a macro, true, NULL), or a scoped name (E::X).
//
//////////////////////////////////////////////////////////////////////////
bool CStringDispatch::IsConstant(int32 iFirst, int32 iLast)
{
	int		iKind;
	int32	i;

	if (iFirst > iLast)
	{
		return false;
	}
	if (iFirst == iLast)
	{
		iKind = GetKind(iFirst);
		return IsCPPBodyLiteral(iKind) || IsName(iFirst);
	}
	if ((iFirst + 1 == iLast) && IsText(iFirst, "-") && (GetKind(iLast) == CPPBT_Number))
	{
		return true;
	}
	for (i = iFirst; i <= iLast; i++)
	{
		if (((i - iFirst) % 2 == 0) ? !IsName(i) : !IsText(i, "::"))
		{
			return false;
		}
	}
	return ((iLast - iFirst) % 2) == 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a token is a name that isn't a local's or a keyword's that
// does work ("this", "new").
//
//////////////////////////////////////////////////////////////////////////
bool CStringDispatch::IsName(int32 iToken)
{
	const char*	szText;

	if (GetKind(iToken) != CPPBT_Fixed)
	{
		return false;
	}
	szText = GetToken(iToken);
	if (!IsAsciiNameStart(szText[0]))
	{
		return false;
	}
	return (StringCompare(szText, "this") != 0) && (StringCompare(szText, "new") != 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The bracket closing the one at iOpen ("(", "{" or "["), or -1.
//
//////////////////////////////////////////////////////////////////////////
int32 CStringDispatch::FindClose(int32 iOpen, int32 iLast)
{
	int32	i;
	int		iDepth;

	iDepth = 0;
	for (i = iOpen; i <= iLast; i++)
	{
		if (IsText(i, "(") || IsText(i, "{") || IsText(i, "["))
		{
			iDepth++;
		}
		else if (IsText(i, ")") || IsText(i, "}") || IsText(i, "]"))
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
// The first token of szText outside brackets from iFirst, or -1.
//
//////////////////////////////////////////////////////////////////////////
int32 CStringDispatch::FindTopLevel(int32 iFirst, int32 iLast, const char* szText)
{
	int32	i;
	int		iDepth;

	iDepth = 0;
	for (i = iFirst; i <= iLast; i++)
	{
		if ((iDepth == 0) && IsText(i, szText))
		{
			return i;
		}
		if (IsText(i, "(") || IsText(i, "{") || IsText(i, "["))
		{
			iDepth++;
		}
		else if (IsText(i, ")") || IsText(i, "}") || IsText(i, "]"))
		{
			iDepth--;
			if (iDepth < 0)
			{
				return -1;
			}
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Tokens' texts, a space only between two words.
//
//////////////////////////////////////////////////////////////////////////
void CStringDispatch::AppendTokens(int32 iFirst, int32 iLast, CChars* pszDest)
{
	const char*	szText;
	char		cLast;
	int32		i;

	cLast = '\0';
	for (i = iFirst; i <= iLast; i++)
	{
		szText = GetToken(i);
		if (IsAsciiNameCharacter(cLast) && IsAsciiNameCharacter(szText[0]))
		{
			pszDest->Append(' ');
		}
		pszDest->Append(szText);
		cLast = szText[0] ? szText[strlen(szText) - 1] : cLast;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A body's token's text, "" past its end.
//
//////////////////////////////////////////////////////////////////////////
const char* CStringDispatch::GetToken(int32 iToken)
{
	if ((iToken < 0) || ((size)iToken >= mpsBody->maiTokens.NumElements()))
	{
		return "";
	}
	return mpcBodies->GetText(mpsBody->maiTokens.GetValue((size)iToken));
}


//////////////////////////////////////////////////////////////////////////
//
// A body's token's kind (CPPBT_Fixed, CPPBT_String...), -1 past its end.
//
//////////////////////////////////////////////////////////////////////////
int CStringDispatch::GetKind(int32 iToken)
{
	if ((iToken < 0) || ((size)iToken >= mpsBody->maiTokens.NumElements()))
	{
		return -1;
	}
	return mpsBody->maiTokens.GetValue((size)iToken) & CPP_BODY_TOKEN_KIND_MASK;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CStringDispatch::IsText(int32 iToken, const char* szText)
{
	return StringCompare(GetToken(iToken), szText) == 0;
}

