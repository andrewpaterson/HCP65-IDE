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
#include "BaseLib/TextNavigation.h"
#include "CppCompilerLib/CPPNameCharacters.h"
#include "Analysis.h"
#include "BodyPattern.h"


//The words that look like names but aren't an operand's (IsName).
static const char* gaszBodyPatternKeywords[] = { "return", "case", "else", "do", "throw", "new", "delete", "sizeof", "if", "while", "for", "switch",
												 "const", "static", "int", "char", "unsigned", "signed", "short", "long", "float", "double", "bool",
												 "void", "auto", "static_cast", "reinterpret_cast", "const_cast", "dynamic_cast", "goto", "break",
												 "continue", "struct", "class", "enum", "union", "typename", "template", "operator", NULL };

//Binary operators, looser first, and their ranks (GetRank): ? 1, || 2 ... * / % 11.
static const char* gaszBodyPatternRanks[] = { "?", "||", "&&", "|", "^", "&", "==", "!=", "<", ">", "<=", ">=", "<<", ">>", "+", "-", "*", "/", "%", NULL };
static const int32 gaiBodyPatternRanks[] = { 1, 2, 3, 4, 5, 6, 7, 7, 8, 8, 8, 8, 9, 9, 10, 10, 11, 11, 11 };

//What may come before a ( that isn't a cast's: a call's name, a condition's keyword.
static const char* gaszBodyPatternNotCast[] = { ")", "]", ">", "sizeof", "alignof", "decltype", "if", "while", "for", "switch", "catch", "return", NULL };

//The words a cast's type may have besides names.
static const char* gaszBodyPatternTypeWords[] = { "*", "&", "::", "<", ">", ",", NULL };

//The prefix operators an operand may start with.
static const char* gaszBodyPatternPrefixes[] = { "*", "&", "!", "-", "~", "++", "--", "+", NULL };


//////////////////////////////////////////////////////////////////////////
//
// Each analysed body (or each test's, IsForTests), given to InspectBody.
//
//////////////////////////////////////////////////////////////////////////
void CBodyPattern::Inspect(CAnalysis* pcAnalysis)
{
	size	i;
	bool	bTests;

	mpcAnalysis = pcAnalysis;
	mpcBodies = pcAnalysis->GetIndex()->GetBodies();
	bTests = IsForTests();
	for (i = 0; i < mpcBodies->NumBodies(); i++)
	{
		mpsBody = mpcBodies->GetBody(i);
		if (bTests ? (pcAnalysis->IsAnalysed(pcAnalysis->GetIndex()->GetFileName(mpsBody->uiFile)) && !pcAnalysis->IsAnalysedBody(mpsBody)) : pcAnalysis->IsAnalysedBody(mpsBody))
		{
			miTokens = (int32)mpsBody->maiTokens.NumElements();
			miReported = -1;
			InspectBody();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the check reads the tests' bodies, and only theirs.
//
//////////////////////////////////////////////////////////////////////////
bool CBodyPattern::IsForTests(void)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Each of the body's tokens given to InspectToken.
//
//////////////////////////////////////////////////////////////////////////
void CBodyPattern::InspectBody(void)
{
	int32	i;

	for (i = 0; i < miTokens; i++)
	{
		InspectToken(i);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBodyPattern::InspectToken(int32 iToken)
{
}


//////////////////////////////////////////////////////////////////////////
//
// The token's text, "" outside the body.
//
//////////////////////////////////////////////////////////////////////////
const char* CBodyPattern::Text(int32 iToken)
{
	return mpcBodies->GetTokenText(mpsBody, iToken);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the token is the keyword, name or punctuation szText (not a
// literal or a local written so).
//
//////////////////////////////////////////////////////////////////////////
bool CBodyPattern::Is(int32 iToken, const char* szText)
{
	return mpcBodies->IsFixedToken(mpsBody, iToken, szText);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the token is a name an operand may be: a local, or a name that
// isn't a keyword.
//
//////////////////////////////////////////////////////////////////////////
bool CBodyPattern::IsName(int32 iToken)
{
	const char*	szText;

	if ((iToken < 0) || (iToken >= miTokens))
	{
		return false;
	}
	if (IsLocal(iToken))
	{
		return true;
	}
	szText = Text(iToken);
	return ((mpsBody->maiTokens.GetValue((size)iToken) & CPP_BODY_TOKEN_KIND_MASK) == CPPBT_Fixed) && IsAsciiNameStart(szText[0]) && !IsStringInList(szText, gaszBodyPatternKeywords);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the token is a name the function declares (a parameter or a
// local variable).
//
//////////////////////////////////////////////////////////////////////////
bool CBodyPattern::IsLocal(int32 iToken)
{
	return (iToken >= 0) && (iToken < miTokens) && ((mpsBody->maiTokens.GetValue((size)iToken) & CPP_BODY_TOKEN_KIND_MASK) == CPPBT_Local);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CBodyPattern::IsLiteral(int32 iToken)
{
	if ((iToken < 0) || (iToken >= miTokens))
	{
		return false;
	}
	return IsCPPBodyLiteral(mpsBody->maiTokens.GetValue((size)iToken) & CPP_BODY_TOKEN_KIND_MASK) || Is(iToken, "true") || Is(iToken, "false") || Is(iToken, "NULL") || Is(iToken, "nullptr");
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the token is the number literal szText.
//
//////////////////////////////////////////////////////////////////////////
bool CBodyPattern::IsNumber(int32 iToken, const char* szText)
{
	if ((iToken < 0) || (iToken >= miTokens) || ((mpsBody->maiTokens.GetValue((size)iToken) & CPP_BODY_TOKEN_KIND_MASK) != CPPBT_Number))
	{
		return false;
	}
	return StringCompare(Text(iToken), szText) == 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the token is a call of the free function szName: the name, then
// (, not after . -> or ::.
//
//////////////////////////////////////////////////////////////////////////
bool CBodyPattern::IsCall(int32 iToken, const char* szName)
{
	return Is(iToken, szName) && Is(iToken + 1, "(") && !Is(iToken - 1, ".") && !Is(iToken - 1, "->") && !Is(iToken - 1, "::");
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an operand can end at the token: a name, a literal, a closing
// bracket.  An operator after it is binary.
//
//////////////////////////////////////////////////////////////////////////
bool CBodyPattern::IsOperandEnd(int32 iToken)
{
	return IsName(iToken) || IsLiteral(iToken) || (Is(iToken, ")") && !IsCastClose(iToken)) || Is(iToken, "]") || Is(iToken, "this");
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the ) at iClose ends a C cast, (T*)x: its ( isn't a call's or a
// condition's, it holds only a type's words (no local, no literal), ends
// with a name, * , & or >, and an operand starts after it.
//
//////////////////////////////////////////////////////////////////////////
bool CBodyPattern::IsCastClose(int32 iClose)
{
	int32		iOpen;
	int32		i;
	const char*	szText;

	if (!Is(iClose, ")"))
	{
		return false;
	}
	iOpen = FindOpen(iClose);
	if ((iOpen < 0) || (iClose == iOpen + 1) || IsName(iOpen - 1) || IsStringInList(Text(iOpen - 1), gaszBodyPatternNotCast))
	{
		return false;
	}
	for (i = iOpen + 1; i < iClose; i++)
	{
		szText = Text(i);
		if (IsLocal(i) || IsLiteral(i) || !(IsAsciiNameStart(szText[0]) || IsStringInList(szText, gaszBodyPatternTypeWords)))
		{
			return false;
		}
	}
	szText = Text(iClose - 1);
	if (!(IsAsciiNameStart(szText[0]) || Is(iClose - 1, "*") || Is(iClose - 1, "&") || Is(iClose - 1, ">")))
	{
		return false;
	}
	return IsName(iClose + 1) || IsLiteral(iClose + 1) || Is(iClose + 1, "(") || Is(iClose + 1, "this") || Is(iClose + 1, "sizeof") || IsStringInList(Text(iClose + 1), gaszBodyPatternPrefixes);
}


//////////////////////////////////////////////////////////////////////////
//
// The first token after the casts starting at iFirst, iFirst if none
// does.
//
//////////////////////////////////////////////////////////////////////////
int32 CBodyPattern::SkipCasts(int32 iFirst)
{
	int32	iClose;

	while (Is(iFirst, "("))
	{
		iClose = FindClose(iFirst);
		if (!IsCastClose(iClose))
		{
			break;
		}
		iFirst = iClose + 1;
	}
	return iFirst;
}


//////////////////////////////////////////////////////////////////////////
//
// A binary operator's rank, looser low: ? 1, || 2 ... * / % 11; 0 for
// another token, or one that isn't binary there (nothing an operand ends
// with before it).
//
//////////////////////////////////////////////////////////////////////////
int32 CBodyPattern::GetRank(int32 iToken)
{
	size	i;

	if ((iToken < 0) || (iToken >= miTokens) || ((mpsBody->maiTokens.GetValue((size)iToken) & CPP_BODY_TOKEN_KIND_MASK) != CPPBT_Fixed) || !IsOperandEnd(iToken - 1))
	{
		return 0;
	}
	i = FindStringInList(Text(iToken), gaszBodyPatternRanks);
	return (i != ARRAY_ELEMENT_NOT_FOUND) ? gaiBodyPatternRanks[i] : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The bracket that closes the (, [ or { at iOpen, -1 if none.
//
//////////////////////////////////////////////////////////////////////////
int32 CBodyPattern::FindClose(int32 iOpen)
{
	int32	i;
	int32	iDepth;

	iDepth = 0;
	for (i = iOpen; i < miTokens; i++)
	{
		if (Is(i, "(") || Is(i, "[") || Is(i, "{"))
		{
			iDepth++;
		}
		else if (Is(i, ")") || Is(i, "]") || Is(i, "}"))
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
// The bracket that opens the ), ] or } at iClose, -1 if none.
//
//////////////////////////////////////////////////////////////////////////
int32 CBodyPattern::FindOpen(int32 iClose)
{
	int32	i;
	int32	iDepth;

	iDepth = 0;
	for (i = iClose; i >= 0; i--)
	{
		if (Is(i, ")") || Is(i, "]") || Is(i, "}"))
		{
			iDepth++;
		}
		else if (Is(i, "(") || Is(i, "[") || Is(i, "{"))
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
// The first token of the operand ending at iLast: a name or literal, or a
// bracket's group, with what it is a member, call or element of, and its
// prefix operators.  -1 if none ends there.
//
//////////////////////////////////////////////////////////////////////////
int32 CBodyPattern::FindOperandStart(int32 iLast)
{
	int32	i;

	i = iLast;
	for (;;)
	{
		if (Is(i, ")") || Is(i, "]"))
		{
			i = FindOpen(i);
			if (i < 0)
			{
				return -1;
			}
			if (IsName(i - 1) || Is(i - 1, ")") || Is(i - 1, "]") || Is(i - 1, ">"))
			{
				i--;
				continue;
			}
		}
		else if (!IsName(i) && !IsLiteral(i) && !Is(i, "this"))
		{
			return -1;
		}
		if (Is(i - 1, ".") || Is(i - 1, "->") || Is(i - 1, "::"))
		{
			i -= 2;
			continue;
		}
		break;
	}
	for (;;)
	{
		if ((i > 0) && IsStringInList(Text(i - 1), gaszBodyPatternPrefixes) && !IsOperandEnd(i - 2))
		{
			i--;
		}
		else if (IsCastClose(i - 1))
		{
			i = FindOpen(i - 1);
		}
		else
		{
			break;
		}
	}
	return i;
}


//////////////////////////////////////////////////////////////////////////
//
// The last token of the operand starting at iFirst: its prefix operators,
// a name, a literal or a bracket's group, then its members, calls and
// elements.  -1 if no operand starts there.
//
//////////////////////////////////////////////////////////////////////////
int32 CBodyPattern::FindOperandEnd(int32 iFirst)
{
	int32	i;

	i = iFirst;
	for (;;)
	{
		if ((i < miTokens) && IsStringInList(Text(i), gaszBodyPatternPrefixes))
		{
			i++;
		}
		else if (Is(i, "(") && IsCastClose(FindClose(i)))
		{
			i = FindClose(i) + 1;
		}
		else
		{
			break;
		}
	}
	if (Is(i, "("))
	{
		i = FindClose(i);
	}
	else if (!IsName(i) && !IsLiteral(i) && !Is(i, "this"))
	{
		return -1;
	}
	while (i >= 0)
	{
		if (Is(i + 1, "(") || Is(i + 1, "["))
		{
			i = FindClose(i + 1);
		}
		else if ((Is(i + 1, ".") || Is(i + 1, "->") || Is(i + 1, "::")) && IsName(i + 2))
		{
			i += 2;
		}
		else
		{
			break;
		}
	}
	return i;
}


//////////////////////////////////////////////////////////////////////////
//
// The first token of argument iArgument (from 0) of the call whose ( is at
// iOpen, its last in *piLast; -1 if it hasn't so many.
//
//////////////////////////////////////////////////////////////////////////
int32 CBodyPattern::FindArgument(int32 iOpen, int32 iArgument, int32* piLast)
{
	int32	i;
	int32	iClose;
	int32	iStart;
	int32	iCount;

	iClose = FindClose(iOpen);
	if (iClose < 0)
	{
		return -1;
	}
	iStart = iOpen + 1;
	iCount = 0;
	for (i = iOpen + 1; i <= iClose; i++)
	{
		if (Is(i, "(") || Is(i, "[") || Is(i, "{"))
		{
			i = FindClose(i);
			if (i < 0)
			{
				return -1;
			}
		}
		else if (Is(i, ",") || (i == iClose))
		{
			if (iCount == iArgument)
			{
				*piLast = i - 1;
				return (i > iStart) ? iStart : -1;
			}
			iCount++;
			iStart = i + 1;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the tokens from iFirst to iLast are those from iOtherFirst to
// iOtherLast, each the same.
//
//////////////////////////////////////////////////////////////////////////
bool CBodyPattern::IsSame(int32 iFirst, int32 iLast, int32 iOtherFirst, int32 iOtherLast)
{
	int32	i;

	if ((iFirst < 0) || (iOtherFirst < 0) || (iLast < iFirst) || (iLast - iFirst != iOtherLast - iOtherFirst))
	{
		return false;
	}
	for (i = 0; i <= iLast - iFirst; i++)
	{
		if (mpsBody->maiTokens.GetValue((size)(iFirst + i)) != mpsBody->maiTokens.GetValue((size)(iOtherFirst + i)))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a token from iFirst to iLast is szText.
//
//////////////////////////////////////////////////////////////////////////
bool CBodyPattern::Mentions(int32 iFirst, int32 iLast, const char* szText)
{
	int32	i;

	for (i = iFirst; i <= iLast; i++)
	{
		if (StringCompare(Text(i), szText) == 0)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The tokens from iFirst to iLast, a space between two words.
//
//////////////////////////////////////////////////////////////////////////
void CBodyPattern::AppendTokens(CChars* pszDest, int32 iFirst, int32 iLast)
{
	int32		i;
	const char*	szText;
	const char*	szPrevious;

	szPrevious = "";
	for (i = iFirst; i <= iLast; i++)
	{
		szText = Text(i);
		if ((i > iFirst) && ((IsCPPNameCharacter(szPrevious[0]) && IsCPPNameCharacter(szText[0])) || ((GetRank(i) > 0) || (GetRank(i - 1) > 0) || Is(i, "=") || Is(i - 1, "=") || Is(i - 1, ","))))
		{
			pszDest->Append(' ');
		}
		pszDest->Append(szText);
		szPrevious = szText;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A finding at the innermost statement holding the token, once a
// statement.
//
//////////////////////////////////////////////////////////////////////////
void CBodyPattern::Report(int32 iToken, const char* szMessage)
{
	SCPPIndexStatement*	psStatement;
	const char*			szFileName;

	psStatement = mpcAnalysis->FindInnermostStatement(mpsBody, iToken);
	if ((psStatement == NULL) || (psStatement->iFirst == miReported))
	{
		return;
	}
	miReported = psStatement->iFirst;
	szFileName = mpcAnalysis->GetIndex()->GetFileName(mpsBody->uiFile);
	if (CAnalysis::IsConditional(szFileName, psStatement->iLine, psStatement->iLastLine))
	{
		return;
	}
	mpcAnalysis->AddFinding(this, szFileName, psStatement->iLine, psStatement->iColumn, szMessage);
}
