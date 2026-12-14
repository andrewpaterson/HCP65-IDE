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
#include "BaseLib/StringHelper.h"
#include "CppCompilerLib/CPPNameCharacters.h"
#include "StatementTokens.h"


//The keywords a ( after only groups: it isn't a call's, a condition's or a cast's.
static const char* gaszStatementTokensGroupingKeywords[] = { "return", "case", "else", "do", "throw", NULL };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStatementTokens::Init(CCPPIndexBodies* pcBodies)
{
	mpcBodies = pcBodies;
	maiTokens.Init();
	maiIndices.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStatementTokens::Kill(void)
{
	maiIndices.Kill();
	maiTokens.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The statement's tokens but its grouping parentheses: a ( after a name
// or a keyword is kept, with its ), any other dropped with its ), and
// one after return, case, else, do or throw too.  With bBraces false its
// braces are dropped too.
//
//////////////////////////////////////////////////////////////////////////
void CStatementTokens::Gather(SCPPIndexBody* psBody, SCPPIndexStatement* psStatement, bool bBraces)
{
	CArrayInt	aiKept;
	int32		i;
	int32		iToken;
	int32		iPrevious;
	int32		iPreviousKind;
	const char*	szText;
	bool		bKept;

	maiTokens.ReInit();
	maiIndices.ReInit();
	aiKept.Init();
	iPrevious = -1;
	for (i = psStatement->iFirst; i <= psStatement->iLast; i++)
	{
		iToken = psBody->maiTokens.GetValue((size)i);
		szText = mpcBodies->GetText(iToken);
		if (StringCompare(szText, "(") == 0)
		{
			bKept = false;
			if (iPrevious != -1)
			{
				iPreviousKind = iPrevious & CPP_BODY_TOKEN_KIND_MASK;
				bKept = IsCPPNameStart(mpcBodies->GetText(iPrevious)[0]) && (iPreviousKind != CPPBT_String) && (iPreviousKind != CPPBT_Character) &&
						!IsStringInList(mpcBodies->GetText(iPrevious), gaszStatementTokensGroupingKeywords);
			}
			aiKept.Add(bKept ? 1 : 0);
			if (!bKept)
			{
				iPrevious = iToken;
				continue;
			}
		}
		else if ((StringCompare(szText, ")") == 0) && (aiKept.NumElements() > 0))
		{
			bKept = aiKept.GetValue(aiKept.NumElements() - 1) != 0;
			aiKept.RemoveTail();
			if (!bKept)
			{
				iPrevious = iToken;
				continue;
			}
		}
		else if (!bBraces && ((StringCompare(szText, "{") == 0) || (StringCompare(szText, "}") == 0)))
		{
			iPrevious = iToken;
			continue;
		}
		maiTokens.Add(iToken);
		maiIndices.Add(i);
		iPrevious = iToken;
	}
	aiKept.Kill();
}


size CStatementTokens::NumTokens(void) { return maiTokens.NumElements(); }
int32 CStatementTokens::GetToken(size uiIndex) { return maiTokens.GetValue(uiIndex); }
int32 CStatementTokens::GetBodyIndex(size uiIndex) { return maiIndices.GetValue(uiIndex); }
const char* CStatementTokens::GetText(size uiIndex) { return mpcBodies->GetText(maiTokens.GetValue(uiIndex)); }
int32 CStatementTokens::GetKind(size uiIndex) { return maiTokens.GetValue(uiIndex) & CPP_BODY_TOKEN_KIND_MASK; }


//////////////////////////////////////////////////////////////////////////
//
// Whether the token at uiIndex (which may be past the end) is szText.
//
//////////////////////////////////////////////////////////////////////////
bool CStatementTokens::Is(size uiIndex, const char* szText)
{
	return (uiIndex < maiTokens.NumElements()) && (StringCompare(GetText(uiIndex), szText) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the token at uiIndex is a name: a function's, a type's, a
// field's or a local's, not a keyword's or a literal's.
//
//////////////////////////////////////////////////////////////////////////
bool CStatementTokens::IsName(size uiIndex)
{
	int32	iKind;

	if (uiIndex >= maiTokens.NumElements())
	{
		return false;
	}
	iKind = GetKind(uiIndex);
	return ((iKind == CPPBT_Fixed) || (iKind == CPPBT_Local)) && IsCPPNameStart(GetText(uiIndex)[0]);
}


//////////////////////////////////////////////////////////////////////////
//
// The ) or ] closing the ( or [ at uiOpen; ARRAY_ELEMENT_NOT_FOUND if
// none does.
//
//////////////////////////////////////////////////////////////////////////
size CStatementTokens::FindClose(size uiOpen)
{
	size		i;
	int32		iDepth;
	const char*	szText;

	iDepth = 0;
	for (i = uiOpen; i < maiTokens.NumElements(); i++)
	{
		szText = GetText(i);
		if ((StringCompare(szText, "(") == 0) || (StringCompare(szText, "[") == 0))
		{
			iDepth++;
		}
		else if ((StringCompare(szText, ")") == 0) || (StringCompare(szText, "]") == 0))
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
// The first szText from uiFrom to before uiEnd outside any brackets
// opened in that run; uiEnd if there is none.
//
//////////////////////////////////////////////////////////////////////////
size CStatementTokens::FindTopLevel(size uiFrom, size uiEnd, const char* szText)
{
	size		i;
	int32		iDepth;
	const char*	szToken;

	iDepth = 0;
	for (i = uiFrom; i < uiEnd; i++)
	{
		szToken = GetText(i);
		if ((iDepth == 0) && (StringCompare(szToken, szText) == 0))
		{
			return i;
		}
		if ((StringCompare(szToken, "(") == 0) || (StringCompare(szToken, "[") == 0))
		{
			iDepth++;
		}
		else if ((StringCompare(szToken, ")") == 0) || (StringCompare(szToken, "]") == 0))
		{
			iDepth--;
		}
	}
	return uiEnd;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the tokens from uiFirst to before uiEnd are those from
// uiOtherFirst to before uiOtherEnd.
//
//////////////////////////////////////////////////////////////////////////
bool CStatementTokens::IsSame(size uiFirst, size uiEnd, size uiOtherFirst, size uiOtherEnd)
{
	size	i;

	if ((uiEnd - uiFirst != uiOtherEnd - uiOtherFirst) || (uiEnd <= uiFirst))
	{
		return false;
	}
	for (i = 0; i < uiEnd - uiFirst; i++)
	{
		if (maiTokens.GetValue(uiFirst + i) != maiTokens.GetValue(uiOtherFirst + i))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether iToken is among the tokens from uiFirst to before uiEnd.
//
//////////////////////////////////////////////////////////////////////////
bool CStatementTokens::Mentions(size uiFirst, size uiEnd, int32 iToken)
{
	size	i;

	for (i = uiFirst; i < uiEnd; i++)
	{
		if (maiTokens.GetValue(i) == iToken)
		{
			return true;
		}
	}
	return false;
}

