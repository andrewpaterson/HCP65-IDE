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
// The symbol named at the active editor's caret (CIDEDocuments::
// FindSymbolPlace), once the index has what was typed: its key, its kind
// and, for those given, what the name is there (puiRole) and where it is
// (piLine, piColumn).  False if none is.
// Every refactoring finds what it works on so (CleanupPlan3 A2: 11 of them
// wrote it out again).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFeature::FindCaretSymbol(CChars* pszKey, uint8* puiKind, uint8* puiRole, int* piLine, int* piColumn)
{
	Ptr<CIDEEditorTab>	pTab;
	int					iLine;
	int					iColumn;
	uint8				uiRole;

	pTab = mpcContent->GetDocuments()->GetActiveTab();
	if (pTab.IsNull())
	{
		return false;
	}
	mpcContent->GetEditedFiles()->UpdateEditedTabsNow();
	if (!mpcContent->GetDocuments()->FindSymbolPlace(&iLine, &iColumn, &uiRole) || !mpcContent->GetCodeModel()->GetSymbolAt(pTab->GetFileName(), iLine, iColumn, pszKey, puiKind))
	{
		return false;
	}
	if (puiRole)
	{
		*puiRole = uiRole;
	}
	if (piLine)
	{
		*piLine = iLine;
	}
	if (piColumn)
	{
		*piColumn = iColumn;
	}
	return true;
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


//////////////////////////////////////////////////////////////////////////
//
// Whether a tip of the pointer resting on a name (a name's tool tip, the
// debugger's data tip) may show: not while any other popup is open
// (CleanupPlan3 W12: the data tip asked none, and opened over Quick
// Documentation).  bOwnShown is whether the asker's own tip is
// one of the popups open.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFeature::CanShowRestingTip(bool bOwnShown)
{
	return mpcContent->GetWindow()->NumPopups() == (size)(bOwnShown ? 1 : 0);
}
