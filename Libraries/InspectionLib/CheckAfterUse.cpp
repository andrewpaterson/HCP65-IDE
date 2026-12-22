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
#include "CheckAfterUse.h"


//What a statement may start with that makes the rest of it conditional or not one statement.
static const char* gaszCheckAfterUseCompound[] = { "if", "while", "for", "switch", "do", "try", "{", "else", "case", "default", NULL };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CCheckAfterUse::GetName(void)
{
	return "CheckAfterUse";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CCheckAfterUse::GetFinds(void)
{
	return "A local pointer tested for NULL by an if after a statement before it in its block used it (`->`) "
		"unconditionally: the test is too late, or isn't needed.  Straight-line code only: nothing between "
		"assigning it, stepping it, taking its address or passing it to a `#!text Safe` call or a macro, and no "
		"`case` between.  Not a test whose branch sets it to NULL (SafeKill's expansion), nor a while's.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CCheckAfterUse::GetDo(void)
{
	return "Test it before its first use, or drop the test.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CCheckAfterUse::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Each local dereferenced by -> in a plain statement, and a test of it for
// NULL later in the block.
//
//////////////////////////////////////////////////////////////////////////
void CCheckAfterUse::InspectBody(void)
{
	size				i;
	int32				j;
	SCPPIndexStatement*	psStatement;
	SCPPIndexStatement*	psTest;
	int32				iTest;
	CChars				szMessage;

	for (i = 0; i < mpsBody->masStatements.NumElements(); i++)
	{
		psStatement = mpsBody->masStatements.Get(i);
		if (!IsUnconditional(psStatement))
		{
			continue;
		}
		for (j = psStatement->iFirst; j <= psStatement->iLast; j++)
		{
			if (!IsLocal(j) || !Is(j + 1, "->"))
			{
				continue;
			}
			iTest = FindLaterTest(psStatement, j);
			if (iTest >= 0)
			{
				psTest = mpsBody->masStatements.Get((size)iTest);
				szMessage.Init(Text(j));
				szMessage.Append(" is tested for NULL here after line ");
				szMessage.Append(psStatement->iLine + 1);
				szMessage.Append(" used it (->) without a test: the test is too late, or isn't needed.  Test it before its first use, or drop the test.");
				Report(psTest->iFirst, szMessage.Text());
				szMessage.Kill();
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether every token of the statement runs when it does: not a compound
// statement, no && || or ?.
//
//////////////////////////////////////////////////////////////////////////
bool CCheckAfterUse::IsUnconditional(SCPPIndexStatement* psStatement)
{
	if (IsStringInList(Text(psStatement->iFirst), gaszCheckAfterUseCompound))
	{
		return false;
	}
	return !Mentions(psStatement->iFirst, psStatement->iLast, "&&") && !Mentions(psStatement->iFirst, psStatement->iLast, "||") && !Mentions(psStatement->iFirst, psStatement->iLast, "?");
}


//////////////////////////////////////////////////////////////////////////
//
// The index of a later statement in psStatement's block that is an if
// testing the local at iPointer for NULL, nothing between changing it; -1
// if none.  Not a while's test: the loop moves the pointer, and the test
// guards its later turns.
//
//////////////////////////////////////////////////////////////////////////
int32 CCheckAfterUse::FindLaterTest(SCPPIndexStatement* psStatement, int32 iPointer)
{
	size				i;
	SCPPIndexStatement*	psLater;
	int32				iFrom;
	int32				iClose;
	const char*			szPointer;

	szPointer = Text(iPointer);
	iFrom = psStatement->iLast + 1;
	if (IsChanged(psStatement->iFirst, psStatement->iLast, szPointer))
	{
		return -1;
	}
	for (i = 0; i < mpsBody->masStatements.NumElements(); i++)
	{
		psLater = mpsBody->masStatements.Get(i);
		if ((psLater->iBlock != psStatement->iBlock) || (psLater->iFirst <= psStatement->iLast))
		{
			continue;
		}
		if (Is(psLater->iFirst, "case") || Is(psLater->iFirst, "default") || Mentions(iFrom, psLater->iFirst, "case") || Mentions(iFrom, psLater->iFirst, "default"))
		{
			return -1;
		}
		if (Is(psLater->iFirst, "if") && Is(psLater->iFirst + 1, "("))
		{
			iClose = FindClose(psLater->iFirst + 1);
			if ((iClose > 0) && !IsChanged(iFrom, iClose, szPointer) && IsNullTest(psLater->iFirst + 2, iClose - 1, szPointer))
			{
				//if (p) { ...; p = NULL; } frees what is set: SafeKill's and SafeFree's expansion.
				return IsSetNull(iClose + 1, psLater->iLast, szPointer) ? -1 : (int32)i;
			}
		}
		if (IsChanged(iFrom, psLater->iLast, szPointer))
		{
			return -1;
		}
		iFrom = psLater->iLast + 1;
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a token from iFirst to iLast may change the local: assigns it,
// steps it, takes its address, or passes it to a macro or a Safe call
// (SafeKill sets it to NULL).
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: both walk the local's places (FindLocal); what each tests at one is its own, unlike IsNullTest's.
bool CCheckAfterUse::IsChanged(int32 iFirst, int32 iLast, const char* szPointer)
{
	int32		i;
	int32		iOpen;
	const char*	szCall;

	for (i = FindLocal(iFirst, iLast, szPointer); i >= 0; i = FindLocal(i + 1, iLast, szPointer))
	{
		if (Is(i + 1, "=") || Is(i + 1, "++") || Is(i + 1, "--") || Is(i + 1, "+=") || Is(i + 1, "-=") || Is(i - 1, "&") || Is(i - 1, "++") || Is(i - 1, "--"))
		{
			return true;
		}
		if ((Is(i - 1, "(") || Is(i - 1, ",")) && (Is(i + 1, ")") || Is(i + 1, ",")))
		{
			iOpen = FindOpen(FindArgumentClose(i));
			szCall = (iOpen > 0) ? Text(iOpen - 1) : "";
			if (StringStartsWith(szCall, "Safe") || IsCapitals(szCall))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the condition's tokens from iFirst to iLast test the local for
// NULL: alone between ( ! && || and ) && ||, or compared with NULL,
// nullptr or 0.
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: both walk the local's places (FindLocal); what each tests at one is its own, unlike IsChanged's.
bool CCheckAfterUse::IsNullTest(int32 iFirst, int32 iLast, const char* szPointer)
{
	int32	i;

	for (i = FindLocal(iFirst, iLast, szPointer); i >= 0; i = FindLocal(i + 1, iLast, szPointer))
	{
		if (((Is(i - 1, "(") && !IsName(i - 2) && !Is(i - 2, ")") && !Is(i - 2, ">") && !Is(i - 2, "]")) || Is(i - 1, "!") || Is(i - 1, "&&") || Is(i - 1, "||")) && (Is(i + 1, ")") || Is(i + 1, "&&") || Is(i + 1, "||")))
		{
			return true;
		}
		if ((Is(i + 1, "==") || Is(i + 1, "!=")) && IsNull(i + 2) && !Is(i + 3, "->") && !Is(i + 3, "."))
		{
			return true;
		}
		if ((Is(i - 1, "==") || Is(i - 1, "!=")) && IsNull(i - 2))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the tokens from iFirst to iLast set the local to NULL.
//
//////////////////////////////////////////////////////////////////////////
bool CCheckAfterUse::IsSetNull(int32 iFirst, int32 iLast, const char* szPointer)
{
	int32	i;

	for (i = FindLocal(iFirst, iLast - 1, szPointer); i >= 0; i = FindLocal(i + 1, iLast - 1, szPointer))
	{
		if (Is(i + 1, "=") && IsNull(i + 2))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the token is NULL, nullptr or 0 (or GCC's __null, which NULL is
// in a macro's expansion: SafeKill's p = NULL).
//
//////////////////////////////////////////////////////////////////////////
bool CCheckAfterUse::IsNull(int32 iToken)
{
	return Is(iToken, "NULL") || Is(iToken, "__null") || Is(iToken, "nullptr") || IsNumber(iToken, "0");
}

