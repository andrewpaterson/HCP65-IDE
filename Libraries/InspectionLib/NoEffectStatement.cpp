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
#include "NoEffectStatement.h"


//The tokens a statement with an effect has.
static const char* gaszNoEffectStatementEffects[] = { "(", "=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>=", "++", "--", "<<", ">>",
													  "new", "delete", "throw", "return", "break", "continue", "goto", "case", "default", ":", "{", "}",
													  "using", "typedef", "static_assert", "co_await", "co_yield", "co_return", "operator", "template",
													  "struct", "class", "enum", "union", "<", "const", "static", "extern", "asm", "int", "char", "unsigned",
													  "signed", "short", "long", "float", "double", "bool", "void", "auto", "volatile", "register",
													  "thread_local", "constexpr", "inline", "friend", "virtual", "mutable", NULL };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CNoEffectStatement::GetName(void)
{
	return "NoEffectStatement";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CNoEffectStatement::GetFinds(void)
{
	return "An expression statement that does nothing: a comparison (`#!text a == b;` where `=` was meant), "
		"arithmetic or a local alone.  Not one that calls, assigns, steps, shifts (a stream's `<<`) or declares.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CNoEffectStatement::GetDo(void)
{
	return "Assign, call or delete it.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CNoEffectStatement::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Each statement of the body ending in ; with nothing that has an effect.
//
//////////////////////////////////////////////////////////////////////////
void CNoEffectStatement::InspectBody(void)
{
	size				i;
	SCPPIndexStatement*	psStatement;
	CChars				szMessage;

	for (i = 0; i < mpsBody->masStatements.NumElements(); i++)
	{
		psStatement = mpsBody->masStatements.Get(i);
		if (Is(psStatement->iLast, ";") && (psStatement->iLast > psStatement->iFirst) && HasNoEffect(psStatement->iFirst, psStatement->iLast - 1))
		{
			szMessage.Init("This statement does nothing: ");
			AppendTokens(&szMessage, psStatement->iFirst, psStatement->iLast);
			szMessage.Append("  Assign, call or delete it.");
			Report(psStatement->iFirst, szMessage.Text());
			szMessage.Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the tokens from iFirst to iLast are an expression with no
// effect: none of the effects' tokens, no two names in a row (a
// declaration), no name * or & name (a pointer's declaration), and an
// operator or a local.
//
//////////////////////////////////////////////////////////////////////////
bool CNoEffectStatement::HasNoEffect(int32 iFirst, int32 iLast)
{
	int32	i;
	bool	bOperator;

	//A type's name, then a name or a pointer's or reference's mark: a declaration.
	if (IsName(iFirst) && !IsLocal(iFirst) && (IsName(iFirst + 1) || Is(iFirst + 1, "*") || Is(iFirst + 1, "&") || Is(iFirst + 1, "::")))
	{
		return false;
	}
	bOperator = false;
	for (i = iFirst; i <= iLast; i++)
	{
		if (IsStringInList(Text(i), gaszNoEffectStatementEffects))
		{
			return false;
		}
		if ((i > iFirst) && IsName(i - 1) && IsName(i))
		{
			return false;
		}
		if ((Is(i, "*") || Is(i, "&")) && IsName(i - 1) && IsName(i + 1) && (i + 1 == iLast))
		{
			return false;
		}
		if (GetRank(i) > 0)
		{
			bOperator = true;
		}
	}
	return bOperator || ((iFirst == iLast) && IsLocal(iFirst));
}

