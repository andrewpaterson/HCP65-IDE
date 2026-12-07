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
#include "FieldNeverWrittenAfterInit.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CFieldNeverWrittenAfterInit::GetName(void)
{
	return "FieldNeverWrittenAfterInit";
}


//////////////////////////////////////////////////////////////////////////
//
// Any type but DeadOption's, bool and the enums.
//
//////////////////////////////////////////////////////////////////////////
bool CFieldNeverWrittenAfterInit::IsOptionType(CChars* pszType)
{
	return !CDeadOption::IsOptionType(pszType);
}


//////////////////////////////////////////////////////////////////////////
//
// Every write is where the object starts.
//
//////////////////////////////////////////////////////////////////////////
bool CFieldNeverWrittenAfterInit::IsOnlyInInit(void)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFieldNeverWrittenAfterInit::AppendMessage(CCPPIndexSymbol* pcField, CChars* pszValue, size uiWrites, CChars* pszDest)
{
	pszDest->Append(pcField->mszKey);
	pszDest->Append(" is only set where its object starts, always to ");
	pszDest->Append(*pszValue);
	pszDest->Append(", and never changes.  Make it a constant (static const or #define) and delete the field.");
}
