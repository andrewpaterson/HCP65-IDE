/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela HCP65IDE

Codaphela HCP65IDE is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela HCP65IDE is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela HCP65IDE.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "IDEContent.h"
#include "IDEFeature.h"


void CIDEFeature::Class(void)
{
	U_Pointer(mpcContent);
}


void CIDEFeature::Free(void)
{
}


bool CIDEFeature::Save(CObjectWriter* pcFile) { return false; }
bool CIDEFeature::Load(CObjectReader* pcFile) { return false; }


//////////////////////////////////////////////////////////////////////////
//
// Whether a file is open and the caret is on a symbol: what most of the
// refactorings' commands need to be enabled.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFeature::IsSymbolAtCaret(void)
{
	int		iLine;
	int		iColumn;
	uint8	uiRole;

	return mpcContent->GetDocuments()->GetActiveTab().IsNotNull() && mpcContent->GetDocuments()->FindSymbolPlace(&iLine, &iColumn, &uiRole);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a file is open.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFeature::HasActiveTab(void)
{
	return mpcContent->GetDocuments()->GetActiveTab().IsNotNull();
}

