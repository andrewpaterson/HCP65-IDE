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
#include "UnusedLibraryFunction.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnusedLibraryFunction::GetName(void)
{
	return "UnusedLibraryFunction";
}


//////////////////////////////////////////////////////////////////////////
//
// Another solution may call it (AnalysisPlan.txt question 13).
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CUnusedLibraryFunction::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CUnusedLibraryFunction::IsProgramCheck(void)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CUnusedLibraryFunction::AppendMessage(CCPPIndexSymbol* pcFunction, CChars* pszDest)
{
	pszDest->Append(pcFunction->mszKey);
	pszDest->Append(" is a library's and nothing in this solution calls it.  If no other solution does, delete it (Safe Delete).");
}

