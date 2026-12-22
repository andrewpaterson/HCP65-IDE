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
#include "CharacterTest.h"


#define CHARACTER_TEST_MOST_TOKENS	400	//A statement longer than this is a block's: its own statements are read.


//The tokens a subject doesn't reach back past.
static const char* gaszCharacterTestStops[] = { "||", "&&", "!", "=", "==", "!=", ",", ";", "?", ":", "{", "}", "<", ">", "<=", ">=", "return", "if", "while", "for", "else", NULL };

//The helpers' own bodies, which are the ranges and more on purpose.
static const char* gaszCharacterTestHelpers[] = { "IsAsciiNameStart", "IsAsciiNameCharacter", NULL };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CCharacterTest::GetName(void)
{
	return "CharacterTest";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CCharacterTest::GetFinds(void)
{
	return "A letter test written out as character ranges joined by `||`: both letters' ranges and `== '_'` on one "
		"subject in one condition, the digits' range too or not.  Further terms (`$`, `.`, bytes from 0x80) "
		"don't matter.  Not a test's, nor the helpers' own.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CCharacterTest::GetDo(void)
{
	return "Call [`IsAsciiNameStart`] (a letter or `_`) or [`IsAsciiNameCharacter`] (and a digit), and keep the "
		"further terms beside it.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CCharacterTest::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Every body of the analysed files but the tests' and the helpers' own.
//
//////////////////////////////////////////////////////////////////////////
void CCharacterTest::Inspect(CAnalysis* pcAnalysis)
{
	SCPPIndexBody*	psBody;
	size			i;

	mpcAnalysis = pcAnalysis;
	//noinspection RepeatedExpression: each token check's own fields, set where it starts (RepeatedBranch's, HandLoop's).
	mpcBodies = pcAnalysis->GetIndex()->GetBodies();
	mcTokens.Init(mpcBodies);
	masFound.Init();
	for (i = 0; i < mpcBodies->NumBodies(); i++)
	{
		psBody = mpcBodies->GetBody(i);
		if (!pcAnalysis->IsAnalysedBody(psBody) || IsStringInList(psBody->szName.Text(), gaszCharacterTestHelpers))
		{
			continue;
		}
		InspectBody(psBody);
	}
	masFound.Kill();
	mcTokens.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The body's letter tests, each found in every statement holding it and
// reported once, at the innermost of them.
//
//////////////////////////////////////////////////////////////////////////
void CCharacterTest::InspectBody(SCPPIndexBody* psBody)
{
	SCPPIndexStatement*		psStatement;
	SCharacterTestFound*	psFound;
	CChars					szMessage;
	size					i;
	int32					j;

	masFound.ReInit();
	for (i = 0; i < psBody->masStatements.NumElements(); i++)
	{
		psStatement = psBody->masStatements.Get(i);
		if (psStatement->iLast - psStatement->iFirst + 1 > CHARACTER_TEST_MOST_TOKENS)
		{
			continue;
		}
		mcTokens.Gather(psBody, psStatement, true);
		InspectStatement(psStatement, i);
	}

	for (i = 0; i < masFound.NumElements(); i++)
	{
		psFound = masFound.Get(i);
		psStatement = psBody->masStatements.Get(psFound->uiStatement);
		szMessage.Init();
		szMessage.Append(psBody->szName.Text());
		szMessage.Append(" tests ");
		for (j = psFound->iSubjectFirst; j <= psFound->iSubjectLast; j++)
		{
			szMessage.Append(mpcBodies->GetText(psBody->maiTokens.GetValue((size)j)));
		}
		if (StringCompare(psFound->szHelper, "IsAsciiNameCharacter") == 0)
		{
			szMessage.Append(" for a letter, a digit or '_'");
		}
		else
		{
			szMessage.Append(" for a letter or '_'");
		}
		szMessage.Append(" with the ranges written out, as ");
		szMessage.Append(psFound->szHelper);
		szMessage.Append(" (BaseLib/StringHelper.h) does.  Call it.");
		mpcAnalysis->AddStatementFinding(this, psBody, psStatement, szMessage.Text());
		szMessage.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each "S >= 'a' && S <= 'z'" in the statement whose subject also has
// the capitals' range and an == '_' in it, each beside a || and all in
// one condition (no braces nor ; between them): a letter test,
// IsAsciiNameCharacter's if the digits' range is there too.
//
//////////////////////////////////////////////////////////////////////////
void CCharacterTest::InspectStatement(SCPPIndexStatement* psStatement, size uiStatement)
{
	size		i;
	size		uiSubjectFirst;
	size		uiLowerEnd;
	size		uiUpper;
	size		uiUpperEnd;
	size		uiUnderscore;
	size		uiUnderscoreEnd;
	size		uiDigits;
	size		uiDigitsEnd;
	size		uiFirst;
	size		uiEnd;
	const char*	szHelper;

	for (i = 1; i + 1 < mcTokens.NumTokens(); i++)
	{
		if (!mcTokens.Is(i, ">=") || !IsCharacter(i + 1, 'a'))
		{
			continue;
		}
		uiSubjectFirst = FindSubjectStart(i);
		if (uiSubjectFirst == i)
		{
			continue;
		}
		if (!MatchTerm(uiSubjectFirst, i, 'a', 'z', &uiLowerEnd) || !IsJoined(uiSubjectFirst, uiLowerEnd))
		{
			continue;
		}
		uiUpper = FindTerm(uiSubjectFirst, i, 'A', 'Z', &uiUpperEnd);
		uiUnderscore = FindTerm(uiSubjectFirst, i, '_', '\0', &uiUnderscoreEnd);
		if ((uiUpper == ARRAY_ELEMENT_NOT_FOUND) || (uiUnderscore == ARRAY_ELEMENT_NOT_FOUND) || !IsJoined(uiUpper, uiUpperEnd) || !IsJoined(uiUnderscore, uiUnderscoreEnd))
		{
			continue;
		}
		uiFirst = uiSubjectFirst;
		uiFirst = (uiUpper < uiFirst) ? uiUpper : uiFirst;
		uiFirst = (uiUnderscore < uiFirst) ? uiUnderscore : uiFirst;
		uiEnd = uiLowerEnd;
		uiEnd = (uiUpperEnd > uiEnd) ? uiUpperEnd : uiEnd;
		uiEnd = (uiUnderscoreEnd > uiEnd) ? uiUnderscoreEnd : uiEnd;
		if (!IsOneCondition(uiFirst, uiEnd))
		{
			continue;
		}

		szHelper = "IsAsciiNameStart";
		uiDigits = FindTerm(uiSubjectFirst, i, '0', '9', &uiDigitsEnd);
		if ((uiDigits != ARRAY_ELEMENT_NOT_FOUND) && IsJoined(uiDigits, uiDigitsEnd) && IsOneCondition((uiDigits < uiFirst) ? uiDigits : uiFirst, (uiDigitsEnd > uiEnd) ? uiDigitsEnd : uiEnd))
		{
			szHelper = "IsAsciiNameCharacter";
			uiFirst = (uiDigits < uiFirst) ? uiDigits : uiFirst;
		}
		AddFound(mcTokens.GetBodyIndex(uiFirst), uiStatement, psStatement->iLast - psStatement->iFirst, szHelper, uiSubjectFirst, i);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The test starting at iBodyIndex, found in the statement uiStatement of
// iSpan tokens: kept if it is new, or this statement is inside the one
// it was found in before.
//
//////////////////////////////////////////////////////////////////////////
void CCharacterTest::AddFound(int32 iBodyIndex, size uiStatement, int32 iSpan, const char* szHelper, size uiSubjectFirst, size uiSubjectEnd)
{
	SCharacterTestFound*	psFound;
	size					i;

	for (i = 0; i < masFound.NumElements(); i++)
	{
		psFound = masFound.Get(i);
		if (psFound->iBodyIndex == iBodyIndex)
		{
			if (iSpan < psFound->iSpan)
			{
				psFound->uiStatement = uiStatement;
				psFound->iSpan = iSpan;
			}
			return;
		}
	}
	psFound = masFound.Add();
	psFound->iBodyIndex = iBodyIndex;
	psFound->uiStatement = uiStatement;
	psFound->iSpan = iSpan;
	psFound->szHelper = szHelper;
	psFound->iSubjectFirst = mcTokens.GetBodyIndex(uiSubjectFirst);
	psFound->iSubjectLast = mcTokens.GetBodyIndex(uiSubjectEnd - 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Where the subject compared by the operator at uiOperator starts: back
// over its tokens to an operator that ends an operand, or an unmatched
// ( or [.  uiOperator if it has none.
//
//////////////////////////////////////////////////////////////////////////
size CCharacterTest::FindSubjectStart(size uiOperator)
{
	size		i;
	int32		iDepth;
	const char*	szText;

	iDepth = 0;
	i = uiOperator;
	while (i > 0)
	{
		szText = mcTokens.GetText(i - 1);
		if ((StringCompare(szText, ")") == 0) || (StringCompare(szText, "]") == 0))
		{
			iDepth++;
		}
		else if ((StringCompare(szText, "(") == 0) || (StringCompare(szText, "[") == 0))
		{
			if (iDepth == 0)
			{
				break;
			}
			iDepth--;
		}
		else if ((iDepth == 0) && IsStringInList(szText, gaszCharacterTestStops))
		{
			break;
		}
		i--;
	}
	return i;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether "S >= 'cLow' && S <= 'cHigh'", or "S == 'cLow'" if cHigh is
// '\0', starts at the subject S (its tokens from uiSubjectFirst to before
// uiSubjectEnd); *puiEnd is past it.
//
//////////////////////////////////////////////////////////////////////////
bool CCharacterTest::MatchTerm(size uiSubjectFirst, size uiSubjectEnd, char cLow, char cHigh, size* puiEnd)
{
	size	uiLength;
	size	uiSecond;

	if (cHigh == '\0')
	{
		if (!mcTokens.Is(uiSubjectEnd, "==") || !IsCharacter(uiSubjectEnd + 1, cLow))
		{
			return false;
		}
		*puiEnd = uiSubjectEnd + 2;
		return true;
	}
	uiLength = uiSubjectEnd - uiSubjectFirst;
	if (!mcTokens.Is(uiSubjectEnd, ">=") || !IsCharacter(uiSubjectEnd + 1, cLow) || !mcTokens.Is(uiSubjectEnd + 2, "&&"))
	{
		return false;
	}
	uiSecond = uiSubjectEnd + 3;
	if ((uiSecond + uiLength + 2 > mcTokens.NumTokens()) || !mcTokens.IsSame(uiSubjectFirst, uiSubjectEnd, uiSecond, uiSecond + uiLength))
	{
		return false;
	}
	if (!mcTokens.Is(uiSecond + uiLength, "<=") || !IsCharacter(uiSecond + uiLength + 1, cHigh))
	{
		return false;
	}
	*puiEnd = uiSecond + uiLength + 2;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The first of MatchTerm's terms in the statement with the subject from
// uiSubjectFirst to before uiSubjectEnd: where it starts, or
// ARRAY_ELEMENT_NOT_FOUND.
//
//////////////////////////////////////////////////////////////////////////
size CCharacterTest::FindTerm(size uiSubjectFirst, size uiSubjectEnd, char cLow, char cHigh, size* puiEnd)
{
	size	i;
	size	uiLength;

	uiLength = uiSubjectEnd - uiSubjectFirst;
	for (i = 0; i + uiLength < mcTokens.NumTokens(); i++)
	{
		if (mcTokens.IsSame(uiSubjectFirst, uiSubjectEnd, i, i + uiLength) && ((i == 0) || (FindSubjectStart(i + uiLength) == i)) && MatchTerm(i, i + uiLength, cLow, cHigh, puiEnd))
		{
			return i;
		}
	}
	return ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the term from uiFirst to before uiEnd is one of a run of ||s:
// a || just before it or just after it.
//
//////////////////////////////////////////////////////////////////////////
bool CCharacterTest::IsJoined(size uiFirst, size uiEnd)
{
	return ((uiFirst > 0) && mcTokens.Is(uiFirst - 1, "||")) || mcTokens.Is(uiEnd, "||");
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the tokens from uiFirst to before uiEnd are in one condition:
// no brace nor ; among them.
//
//////////////////////////////////////////////////////////////////////////
bool CCharacterTest::IsOneCondition(size uiFirst, size uiEnd)
{
	size	i;

	for (i = uiFirst; i < uiEnd; i++)
	{
		if (mcTokens.Is(i, "{") || mcTokens.Is(i, "}") || mcTokens.Is(i, ";"))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the token at uiIndex is the character literal 'c'.
//
//////////////////////////////////////////////////////////////////////////
bool CCharacterTest::IsCharacter(size uiIndex, char c)
{
	const char*	szText;

	if ((uiIndex >= mcTokens.NumTokens()) || (mcTokens.GetKind(uiIndex) != CPPBT_Character))
	{
		return false;
	}
	szText = mcTokens.GetText(uiIndex);
	return (szText[0] == '\'') && (szText[1] == c) && (szText[2] == '\'') && (szText[3] == '\0');
}

