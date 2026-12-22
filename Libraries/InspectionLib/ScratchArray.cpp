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
#include "ScratchArray.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CScratchArray::GetName(void)
{
	return "ScratchArray";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CScratchArray::GetFinds(void)
{
	return "An array allocated by hand and freed in the same function: a name (a local or a field) given `#!text "
		"(T*)malloc(n * sizeof(T))` or `#!text (T*)calloc(n, sizeof(T))` and freed with `#!text free` or "
		"[`SafeFree`] after it, and neither returned nor copied into anything else.  Not a test's.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CScratchArray::GetDo(void)
{
	return "Use a [`CArrayTemplate`] local: Init, Resize to the count, Kill.";
}


//////////////////////////////////////////////////////////////////////////
//
// Each "p = ( T * ) malloc ( <a count times sizeof ( T )> )" or calloc
// of a count, p one name, freed in the body after it and not handed on:
// reported at the innermost statement holding the allocation.
//
//////////////////////////////////////////////////////////////////////////
void CScratchArray::InspectBody(void)
{
	int32				i;
	int32				iTypeFirst;
	int32				iTypeEnd;
	int32				iEnd;
	int32				iName;
	CChars				szMessage;

	for (i = 2; i < (int32)mpsBody->maiTokens.NumElements(); i++)
	{
		if (!Is(i, "(") || !Is(i - 1, "=") || !MatchCast(i, &iTypeFirst, &iTypeEnd))
		{
			continue;
		}
		iName = i - 2;
		if (!IsCPPNameStart(mpcBodies->GetText(mpsBody->maiTokens.GetValue((size)iName))[0]) || Is(iName - 1, ".") || Is(iName - 1, "->") || Is(iName - 1, "*"))
		{
			continue;
		}
		iEnd = MatchArrayAllocation(iTypeEnd + 2, iTypeFirst, iTypeEnd);
		if ((iEnd == -1) || !IsFreedHere(iName, iEnd) || IsHandedOn(iName, iName))
		{
			continue;
		}
		szMessage.Init(mpsBody->szName.Text());
		szMessage.Append("'s ");
		AppendTokens(iName, iName + 1, &szMessage);
		szMessage.Append(" is an array of ");
		Report(i, &szMessage, iTypeFirst, iTypeEnd, " allocated and freed here by hand, as a CArrayTemplate<", "> local (BaseLib/ArrayTemplate.h; Init, Resize, Kill) does.  Use one.");
		szMessage.Kill();
		i = iEnd;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// "malloc ( ... )" with a count times sizeof ( T ) in it, or "calloc (
// n , sizeof ( T ) )" with n not 1, from iFirst: the last token's index
// (the call's )), or -1.
//
//////////////////////////////////////////////////////////////////////////
int32 CScratchArray::MatchArrayAllocation(int32 iFirst, int32 iTypeFirst, int32 iTypeEnd)
{
	int32	i;
	int32	iDepth;
	int32	iClose;
	int32	iComma;
	int32	iLength;

	if ((!Is(iFirst, "malloc") && !Is(iFirst, "calloc")) || !Is(iFirst + 1, "("))
	{
		return -1;
	}
	iDepth = 0;
	iClose = -1;
	iComma = -1;
	for (i = iFirst + 1; i < (int32)mpsBody->maiTokens.NumElements(); i++)
	{
		if (Is(i, "("))
		{
			iDepth++;
		}
		else if (Is(i, ")"))
		{
			iDepth--;
			if (iDepth == 0)
			{
				iClose = i;
				break;
			}
		}
		else if ((iDepth == 1) && Is(i, ","))
		{
			iComma = i;
		}
	}
	if (iClose == -1)
	{
		return -1;
	}

	iLength = iTypeEnd - iTypeFirst;
	if (Is(iFirst, "calloc"))
	{
		if ((iComma == -1) || ((iComma == iFirst + 3) && Is(iFirst + 2, "1")))
		{
			return -1;
		}
		if (!Is(iComma + 1, "sizeof") || !Is(iComma + 2, "(") || !CAnalysis::IsSameTokens(mpsBody, iComma + 3, iTypeFirst, iLength) || !Is(iComma + 3 + iLength, ")") || (iComma + 4 + iLength != iClose))
		{
			return -1;
		}
		return iClose;
	}
	return IsCounted(iFirst + 1, iClose, iTypeFirst, iTypeEnd) ? iClose : -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the size between the ( at iOpen and the ) at iClose is a
// count times sizeof ( T ): a sizeof ( T ) beside a * at the size's own
// level.
//
//////////////////////////////////////////////////////////////////////////
bool CScratchArray::IsCounted(int32 iOpen, int32 iClose, int32 iTypeFirst, int32 iTypeEnd)
{
	int32	i;
	int32	iLength;
	int32	iAfter;

	iLength = iTypeEnd - iTypeFirst;
	for (i = iOpen + 1; i < iClose; i++)
	{
		if (Is(i, "sizeof") && Is(i + 1, "(") && CAnalysis::IsSameTokens(mpsBody, i + 2, iTypeFirst, iLength) && Is(i + 2 + iLength, ")"))
		{
			iAfter = i + 3 + iLength;
			if (Is(i - 1, "*") || ((iAfter < iClose) && Is(iAfter, "*")))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether "free ( p )" or "SafeFree ( p )", p the name at iName, comes
// after iAfter in the body.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: IsHandedOn scans for the same name, for something else; the scan is all they share.
bool CScratchArray::IsFreedHere(int32 iName, int32 iAfter)
{
	int32	i;
	int32	iToken;

	iToken = mpsBody->maiTokens.GetValue((size)iName);
	for (i = iAfter + 1; i + 3 < (int32)mpsBody->maiTokens.NumElements(); i++)
	{
		if ((Is(i, "free") || Is(i, "SafeFree")) && Is(i + 1, "(") && (mpsBody->maiTokens.GetValue((size)(i + 2)) == iToken) && Is(i + 3, ")"))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the name at iName is handed on: returned, or copied into
// something else ("= p ;" or "= p ,"), anywhere in the body but where it
// is allocated (iAssigned).
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: IsFreedHere scans for the same name, for something else; the scan is all they share.
bool CScratchArray::IsHandedOn(int32 iName, int32 iAssigned)
{
	int32	i;
	int32	iToken;

	iToken = mpsBody->maiTokens.GetValue((size)iName);
	for (i = 1; i + 1 < (int32)mpsBody->maiTokens.NumElements(); i++)
	{
		if ((i == iAssigned) || (mpsBody->maiTokens.GetValue((size)i) != iToken))
		{
			continue;
		}
		if ((Is(i - 1, "return") || Is(i - 1, "=")) && (Is(i + 1, ";") || Is(i + 1, ",")))
		{
			return true;
		}
	}
	return false;
}

