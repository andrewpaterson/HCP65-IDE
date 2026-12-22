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
#include "Analysis.h"
#include "MallocObject.h"


#define MALLOC_OBJECT_MOST_TYPE_TOKENS	12	//A cast longer than this isn't to a type's pointer.


//NewMalloc's own body, and the functions the house writes beside it.
static const char* gaszMallocObjectHelpers[] = { "NewMalloc", "New", NULL };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CMallocObject::GetName(void)
{
	return "MallocObject";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CMallocObject::GetFinds(void)
{
	return "One object allocated with a cast and its size: `#!text (T*)malloc(sizeof(T))` or `#!text (T*)calloc(1, "
		"sizeof(T))`.  Not a test's, nor NewMalloc's own.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CMallocObject::GetDo(void)
{
	return "Call [`NewMalloc`]`<T>()`, which zeroes it and runs its constructor too.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CMallocObject::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Every body of the analysed files but the tests' and NewMalloc's own.
//
//////////////////////////////////////////////////////////////////////////
void CMallocObject::Inspect(CAnalysis* pcAnalysis)
{
	size		i;

	mpcAnalysis = pcAnalysis;
	mpcBodies = pcAnalysis->GetIndex()->GetBodies();
	for (i = 0; i < mpcBodies->NumBodies(); i++)
	{
		mpsBody = mpcBodies->GetBody(i);
		if (!pcAnalysis->IsAnalysedBody(mpsBody) || IsStringInList(mpsBody->szName.Text(), gaszMallocObjectHelpers))
		{
			continue;
		}
		InspectBody();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each "( T * ) malloc ( sizeof ( T ) )" or "( T * ) calloc ( 1 ,
// sizeof ( T ) )" in the body, reported at the innermost statement
// holding it.
//
//////////////////////////////////////////////////////////////////////////
void CMallocObject::InspectBody(void)
{
	int32				i;
	int32				iTypeFirst;
	int32				iTypeEnd;
	int32				iEnd;
	CChars				szMessage;

	for (i = 0; i < (int32)mpsBody->maiTokens.NumElements(); i++)
	{
		if (!Is(i, "(") || !MatchCast(i, &iTypeFirst, &iTypeEnd))
		{
			continue;
		}
		iEnd = MatchAllocation(iTypeEnd + 2, iTypeFirst, iTypeEnd);
		if (iEnd == -1)
		{
			continue;
		}
		szMessage.Init(mpsBody->szName.Text());
		szMessage.Append(" allocates one ");
		Report(i, &szMessage, iTypeFirst, iTypeEnd, " with a cast and its size, as NewMalloc<", ">() (BaseLib/ConstructorCall.h) does, which also zeroes it and runs its constructor.  Call it.");
		szMessage.Kill();
		i = iEnd;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the ( at iOpen is a cast to a type's pointer: "( T * )", T
// names and :: and < > and their arguments; the type's tokens are from
// *piTypeFirst to before *piTypeEnd (the *).
//
//////////////////////////////////////////////////////////////////////////
bool CMallocObject::MatchCast(int32 iOpen, int32* piTypeFirst, int32* piTypeEnd)
{
	int32		i;
	int32		iCount;
	const char*	szText;

	iCount = (int32)mpsBody->maiTokens.NumElements();
	for (i = iOpen + 1; (i < iCount) && (i <= iOpen + MALLOC_OBJECT_MOST_TYPE_TOKENS); i++)
	{
		szText = mpcBodies->GetText(mpsBody->maiTokens.GetValue((size)i));
		if (StringCompare(szText, "*") == 0)
		{
			if ((i == iOpen + 1) || !Is(i + 1, ")"))
			{
				return false;
			}
			*piTypeFirst = iOpen + 1;
			*piTypeEnd = i;
			return true;
		}
		if (!IsCPPNameStart(szText[0]) && (StringCompare(szText, "::") != 0) && (StringCompare(szText, "<") != 0) && (StringCompare(szText, ">") != 0) && (StringCompare(szText, ",") != 0))
		{
			return false;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// "malloc ( sizeof ( T ) )" or "calloc ( 1 , sizeof ( T ) )" from
// iFirst, T the tokens from iTypeFirst to before iTypeEnd: the last
// token's index, or -1.
//
//////////////////////////////////////////////////////////////////////////
int32 CMallocObject::MatchAllocation(int32 iFirst, int32 iTypeFirst, int32 iTypeEnd)
{
	int32	i;
	int32	iLength;

	iLength = iTypeEnd - iTypeFirst;
	if (Is(iFirst, "malloc") && Is(iFirst + 1, "("))
	{
		i = iFirst + 2;
	}
	else if (Is(iFirst, "calloc") && Is(iFirst + 1, "(") && Is(iFirst + 2, "1") && Is(iFirst + 3, ","))
	{
		i = iFirst + 4;
	}
	else
	{
		return -1;
	}
	if (!Is(i, "sizeof") || !Is(i + 1, "(") || !CAnalysis::IsSameTokens(mpsBody, i + 2, iTypeFirst, iLength) || !Is(i + 2 + iLength, ")") || !Is(i + 3 + iLength, ")"))
	{
		return -1;
	}
	return i + 3 + iLength;
}


//////////////////////////////////////////////////////////////////////////
//
// A finding at the innermost statement holding the body's token iToken,
// if there is one: pszMessage, then the type (its tokens from iTypeFirst
// to before iTypeEnd), szBetween, the type again and szAfter.
//
//////////////////////////////////////////////////////////////////////////
void CMallocObject::Report(int32 iToken, CChars* pszMessage, int32 iTypeFirst, int32 iTypeEnd, const char* szBetween, const char* szAfter)
{
	SCPPIndexStatement*	psStatement;

	AppendTokens(iTypeFirst, iTypeEnd, pszMessage);
	pszMessage->Append(szBetween);
	AppendTokens(iTypeFirst, iTypeEnd, pszMessage);
	pszMessage->Append(szAfter);
	psStatement = CAnalysis::FindInnermostStatement(mpsBody, iToken);
	if (psStatement != NULL)
	{
		mpcAnalysis->AddStatementFinding(this, mpsBody, psStatement, pszMessage->Text());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the body's token iToken (which may be past its end) is szText.
//
//////////////////////////////////////////////////////////////////////////
bool CMallocObject::Is(int32 iToken, const char* szText)
{
	if ((iToken < 0) || (iToken >= (int32)mpsBody->maiTokens.NumElements()))
	{
		return false;
	}
	return StringCompare(mpcBodies->GetText(mpsBody->maiTokens.GetValue((size)iToken)), szText) == 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The tokens from iFirst to before iEnd, as written: a space only
// between two names.
//
//////////////////////////////////////////////////////////////////////////
void CMallocObject::AppendTokens(int32 iFirst, int32 iEnd, CChars* pszDest)
{
	int32		i;
	const char*	szText;
	const char*	szPrevious;

	szPrevious = NULL;
	for (i = iFirst; i < iEnd; i++)
	{
		szText = mpcBodies->GetText(mpsBody->maiTokens.GetValue((size)i));
		if ((szPrevious != NULL) && IsCPPNameCharacter(szPrevious[StrLen(szPrevious) - 1]) && IsCPPNameStart(szText[0]))
		{
			pszDest->Append(' ');
		}
		pszDest->Append(szText);
		szPrevious = szText;
	}
}

