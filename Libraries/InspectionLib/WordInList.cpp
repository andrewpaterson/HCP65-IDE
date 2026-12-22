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
#include "Analysis.h"
#include "WordInList.h"


#define WORD_IN_LIST_MOST_TOKENS	80	//A loop longer than this does more than look.


//The compares, letters' case counted and ignored, and BaseLib's helpers, whose own loops are these.
static const char* gaszWordInListCompares[] = { "StringCompare", "strcmp", NULL };
static const char* gaszWordInListCaseCompares[] = { "StringInsensitiveCompare", "stricmp", "_stricmp", "strcasecmp", "strcmpi", NULL };
static const char* gaszWordInListHelpers[] = { "FindStringInList", "FindStringInListIgnoreCase", "FindPrefixInList", "FindSuffixInList", "FindStringInTable", NULL };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CWordInList::GetName(void)
{
	return "WordInList";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CWordInList::GetFinds(void)
{
	return "A for loop looking for a text in a list of texts: its body one if comparing the list's text at the "
		"loop's index (`aszList[i]`, or a field of `asRows[i]`) with something that doesn't use the index, for "
		"equality ([`StringCompare`], `#!text strcmp`, or one ignoring letters' case), and returning or "
		"breaking.  Not a test's, nor the helper's own.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CWordInList::GetDo(void)
{
	return "Call [`FindStringInList`], [`FindStringInListIgnoreCase`] or [`FindStringInTable`] (the finding names "
		"which).";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CWordInList::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Every for statement of the analysed files' bodies but the tests' and
// BaseLib's helpers' own.
//
//////////////////////////////////////////////////////////////////////////
void CWordInList::Inspect(CAnalysis* pcAnalysis)
{
	SCPPIndexBody*		psBody;
	SCPPIndexStatement*	psStatement;
	size				i;
	size				j;

	mpcAnalysis = pcAnalysis;
	mpcBodies = pcAnalysis->GetIndex()->GetBodies();
	mcTokens.Init(mpcBodies);
	for (i = 0; i < mpcBodies->NumBodies(); i++)
	{
		psBody = mpcBodies->GetBody(i);
		if (!pcAnalysis->IsAnalysedBody(psBody) || IsStringInList(psBody->szName.Text(), gaszWordInListHelpers))
		{
			continue;
		}
		for (j = 0; j < psBody->masStatements.NumElements(); j++)
		{
			psStatement = psBody->masStatements.Get(j);
			if ((psStatement->iLast - psStatement->iFirst + 1 <= WORD_IN_LIST_MOST_TOKENS) && (StringCompare(mpcBodies->GetText(psBody->maiTokens.GetValue((size)psStatement->iFirst)), "for") == 0))
			{
				InspectStatement(psBody, psStatement);
			}
		}
	}
	mcTokens.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The for statement, if it looks for a text in a list, reported with
// the helper that does.
//
//////////////////////////////////////////////////////////////////////////
void CWordInList::InspectStatement(SCPPIndexBody* psBody, SCPPIndexStatement* psStatement)
{
	const char*	szHelper;
	CChars		szMessage;

	mcTokens.Gather(psBody, psStatement, false);
	szHelper = MatchLoop();
	if (szHelper == NULL)
	{
		return;
	}
	szMessage.Init();
	szMessage.Append(psBody->szName.Text());
	szMessage.Append("'s loop looks for a text in a list of texts by hand, as ");
	szMessage.Append(szHelper);
	szMessage.Append(" (BaseLib/StringHelper.h) does.  Call it.");
	mpcAnalysis->AddStatementFinding(this, psBody, psStatement, szMessage.Text());
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// "for ( i = ... ; ... ; i ++ ) if ( <compare> ) <leave>", braces and
// grouping parentheses left out, where the compare is of the list's
// text at i (aszList[i], or a field of asRows[i]) with something not at
// i, and the leave returns or breaks.  The helper to call, or NULL.
//
//////////////////////////////////////////////////////////////////////////
const char* CWordInList::MatchLoop(void)
{
	size	uiOpen;
	size	uiClose;
	size	uiFirstSemicolon;
	size	uiSecondSemicolon;
	size	uiIfClose;
	size	uiEnd;
	int32	iIndex;
	bool	bIgnoreCase;
	bool	bField;

	//for ( i = ... ; ... ; i ++ ) or ++ i, i declared there or not.
	if (!mcTokens.Is(1, "(") || !mcTokens.IsName(2))
	{
		return NULL;
	}
	if (mcTokens.Is(3, "="))
	{
		iIndex = mcTokens.GetToken(2);
	}
	else if (mcTokens.IsName(3) && mcTokens.Is(4, "="))
	{
		iIndex = mcTokens.GetToken(3);
	}
	else
	{
		return NULL;
	}
	uiOpen = 1;
	uiClose = mcTokens.FindClose(uiOpen);
	if (uiClose == ARRAY_ELEMENT_NOT_FOUND)
	{
		return NULL;
	}
	uiFirstSemicolon = mcTokens.FindTopLevel(uiOpen + 1, uiClose, ";");
	uiSecondSemicolon = (uiFirstSemicolon < uiClose) ? mcTokens.FindTopLevel(uiFirstSemicolon + 1, uiClose, ";") : uiClose;
	if (uiSecondSemicolon + 3 != uiClose)
	{
		return NULL;
	}
	if (!((mcTokens.GetToken(uiSecondSemicolon + 1) == iIndex) && mcTokens.Is(uiSecondSemicolon + 2, "++")) &&
		!(mcTokens.Is(uiSecondSemicolon + 1, "++") && (mcTokens.GetToken(uiSecondSemicolon + 2) == iIndex)))
	{
		return NULL;
	}

	//if ( <compare> ) <leave>, and nothing after it.
	if (!mcTokens.Is(uiClose + 1, "if") || !mcTokens.Is(uiClose + 2, "("))
	{
		return NULL;
	}
	uiIfClose = mcTokens.FindClose(uiClose + 2);
	if (uiIfClose == ARRAY_ELEMENT_NOT_FOUND)
	{
		return NULL;
	}
	if (MatchCompare(uiClose + 3, uiIfClose, iIndex, &bIgnoreCase, &bField) != uiIfClose)
	{
		return NULL;
	}
	uiEnd = MatchLeave(uiIfClose + 1);
	if (uiEnd != mcTokens.NumTokens())
	{
		return NULL;
	}

	if (bField)
	{
		return "FindStringInTable";
	}
	return bIgnoreCase ? "FindStringInListIgnoreCase" : "FindStringInList";
}


//////////////////////////////////////////////////////////////////////////
//
// A compare from uiFirst of the list's text at iIndex with something not
// at it, equal: "compare ( a , b ) == 0", "0 == compare ( a , b )" or
// "! compare ( a , b )".  Where it ends (uiEnd if it is all of the run),
// or ARRAY_ELEMENT_NOT_FOUND if it isn't one.
//
//////////////////////////////////////////////////////////////////////////
size CWordInList::MatchCompare(size uiFirst, size uiEnd, int32 iIndex, bool* pbIgnoreCase, bool* pbField)
{
	size	uiCall;
	size	uiClose;
	size	uiComma;
	bool	bNot;
	bool	bZeroFirst;
	bool	bFirstIndexed;
	bool	bSecondIndexed;

	bNot = mcTokens.Is(uiFirst, "!");
	bZeroFirst = mcTokens.Is(uiFirst, "0") && mcTokens.Is(uiFirst + 1, "==");
	uiCall = uiFirst + (bNot ? 1 : 0) + (bZeroFirst ? 2 : 0);
	if (uiCall + 1 >= uiEnd)
	{
		return ARRAY_ELEMENT_NOT_FOUND;
	}
	if (IsStringInList(mcTokens.GetText(uiCall), gaszWordInListCompares))
	{
		*pbIgnoreCase = false;
	}
	else if (IsStringInList(mcTokens.GetText(uiCall), gaszWordInListCaseCompares))
	{
		*pbIgnoreCase = true;
	}
	else
	{
		return ARRAY_ELEMENT_NOT_FOUND;
	}
	if (!mcTokens.Is(uiCall + 1, "("))
	{
		return ARRAY_ELEMENT_NOT_FOUND;
	}
	uiClose = mcTokens.FindClose(uiCall + 1);
	if ((uiClose == ARRAY_ELEMENT_NOT_FOUND) || (uiClose >= uiEnd))
	{
		return ARRAY_ELEMENT_NOT_FOUND;
	}
	uiComma = mcTokens.FindTopLevel(uiCall + 2, uiClose, ",");
	if (uiComma == uiClose)
	{
		return ARRAY_ELEMENT_NOT_FOUND;
	}

	//One side the list's text at the index, the other not mentioning it.
	bFirstIndexed = IsIndexed(uiCall + 2, uiComma, iIndex, pbField);
	bSecondIndexed = !bFirstIndexed && IsIndexed(uiComma + 1, uiClose, iIndex, pbField);
	if (bFirstIndexed && mcTokens.Mentions(uiComma + 1, uiClose, iIndex))
	{
		return ARRAY_ELEMENT_NOT_FOUND;
	}
	if (bSecondIndexed && mcTokens.Mentions(uiCall + 2, uiComma, iIndex))
	{
		return ARRAY_ELEMENT_NOT_FOUND;
	}
	if (!bFirstIndexed && !bSecondIndexed)
	{
		return ARRAY_ELEMENT_NOT_FOUND;
	}

	if (bNot || bZeroFirst)
	{
		return uiClose + 1;
	}
	if (mcTokens.Is(uiClose + 1, "==") && mcTokens.Is(uiClose + 2, "0"))
	{
		return uiClose + 3;
	}
	return ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the tokens from uiFirst to before uiEnd are "list [ index ]",
// or a field of it ("rows [ index ] . name" or "->"), the list a name;
// pbField says which.
//
//////////////////////////////////////////////////////////////////////////
bool CWordInList::IsIndexed(size uiFirst, size uiEnd, int32 iIndex, bool* pbField)
{
	if ((uiEnd < uiFirst + 4) || !mcTokens.IsName(uiFirst) || !mcTokens.Is(uiFirst + 1, "[") || (mcTokens.GetToken(uiFirst + 2) != iIndex) || !mcTokens.Is(uiFirst + 3, "]"))
	{
		return false;
	}
	if (uiEnd == uiFirst + 4)
	{
		*pbField = false;
		return true;
	}
	if ((uiEnd == uiFirst + 6) && (mcTokens.Is(uiFirst + 4, ".") || mcTokens.Is(uiFirst + 4, "->")) && mcTokens.IsName(uiFirst + 5))
	{
		*pbField = true;
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// "return ... ;" or "break ;" from uiFirst: where it ends, or
// ARRAY_ELEMENT_NOT_FOUND.
//
//////////////////////////////////////////////////////////////////////////
size CWordInList::MatchLeave(size uiFirst)
{
	size	uiSemicolon;

	if (mcTokens.Is(uiFirst, "break") && mcTokens.Is(uiFirst + 1, ";"))
	{
		return uiFirst + 2;
	}
	if (!mcTokens.Is(uiFirst, "return"))
	{
		return ARRAY_ELEMENT_NOT_FOUND;
	}
	uiSemicolon = mcTokens.FindTopLevel(uiFirst + 1, mcTokens.NumTokens(), ";");
	if (uiSemicolon == mcTokens.NumTokens())
	{
		return ARRAY_ELEMENT_NOT_FOUND;
	}
	return uiSemicolon + 1;
}

