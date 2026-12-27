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
#include "BaseLib/FileUtil.h"
#include "WindowLib/Canvas.h"
#include "WindowLib/ClearCanvasDraw.h"
#include "IDEContent.h"
#include "IDERename.h"
#include "IDEText.h"
#include "IDEFeature.h"


void CIDEFeature::Class(void)
{
	Transient();  //The UI is built by code: never saved.
	U_Pointer(mpcContent);
}


void CIDEFeature::Free(void)
{
}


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
// Every refactoring finds what it works on so (before, 11 of them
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
// The places the units whose last parse had errors name the symbol in
// their code, as text: the index has no place for what the parser didn't
// read, so a function such a unit defines and calls looks unused (Safe
// Delete took CCPPTokeniser::Floating's declaration and left its
// definition).  Each is added to pasDest, a reference, and counted; the
// units' names are added to pszUnits ("Broken.cpp and Other.cpp").  A
// place the index has is left out: it is this symbol's, found already, or
// another's.  Nothing for a local, a parameter or a macro (a local's name
// is in every unit; a macro's uses are the preprocessor's), nor for a
// name that isn't one word (an operator, a destructor).
//
//////////////////////////////////////////////////////////////////////////
size CIDEFeature::FindUnparsedOccurrences(const char* szKey, CArrayIDELocations* pasDest, CChars* pszUnits)
{
	CIDECodeModel*				pcModel;
	CArrayChars					aszUnits;
	CArrayChars					aszNamed;
	CArrayIDENameOccurrences	asOccurrences;
	SIDENameOccurrence*			psOccurrence;
	SIDELineCounter				sLines;
	SIDELocation*				psLocation;
	CTextFile					cFile;
	CChars						szName;
	const char*					szFileName;
	const char*					szText;
	size						uiLength;
	size						uiFound;
	size						uiInUnit;
	uint8						uiRole;
	size						i;
	size						j;

	if ((szKey[0] == '@') || (szKey[0] == '#'))
	{
		return 0;
	}
	szName.Init();
	GetIDESymbolName(szKey, &szName);
	if (!IsIDEIdentifier(szName.Text()))
	{
		szName.Kill();
		return 0;
	}

	pcModel = mpcContent->GetCodeModel();
	aszUnits.Init();
	aszNamed.Init();
	pcModel->GetUnparsedUnits(&aszUnits);
	uiFound = 0;
	for (i = 0; i < aszUnits.NumElements(); i++)
	{
		szFileName = aszUnits.GetText(i);
		cFile.Init();
		asOccurrences.Init();
		if (mpcContent->GetDocuments()->GetFileText(szFileName, &cFile, &szText, &uiLength))
		{
			sLines.Init(szText);
			FindIDECppOccurrences(szText, uiLength, szName.Text(), true, false, &sLines, &asOccurrences);
		}
		uiInUnit = 0;
		for (j = 0; j < asOccurrences.NumElements(); j++)
		{
			psOccurrence = asOccurrences.Get(j);
			if (psOccurrence->bComment || pcModel->FindRoleAt(szFileName, psOccurrence->iLine, psOccurrence->iColumn, &uiRole))
			{
				continue;
			}
			psLocation = pasDest->Add();
			if (psLocation == NULL)
			{
				break;  //No memory for more.
			}
			psLocation->Init(szFileName);
			psLocation->iLine = psOccurrence->iLine;
			psLocation->iColumn = psOccurrence->iColumn;
			psLocation->iLength = (int32)szName.Length();
			psLocation->uiRole = CPPIR_Reference;
			uiInUnit++;
		}
		if (uiInUnit > 0)
		{
			aszNamed.Add(FindPathFileName(szFileName));
		}
		uiFound += uiInUnit;
		asOccurrences.Kill();
		cFile.Kill();
	}
	aszNamed.Join(pszUnits, ", ", " and ");
	aszNamed.Kill();
	aszUnits.Kill();
	szName.Kill();
	return uiFound;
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
// The active file's editor, if something is selected in it (NULL if not), with
// its name and the range.  The files edited are up to date in the code model.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CTextArea> CIDEFeature::FindSelection(CChars* pszFileName, size* puiStart, size* puiEnd)
{
	Ptr<CIDEEditorTab>	pTab;

	pTab = mpcContent->GetDocuments()->GetActiveTab();
	if (pTab.IsNull() || !pTab->GetEditor()->GetSelection(puiStart, puiEnd))
	{
		return NULL;
	}
	pszFileName->Set(pTab->GetFileName());
	mpcContent->GetEditedFiles()->UpdateEditedTabsNow();
	return pTab->GetEditor();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a tip of the pointer resting on a name (a name's tool tip, the
// debugger's data tip) may show: not while any other popup is open
// (before, the data tip asked none, and opened over Quick
// Documentation).  bOwnShown is whether the asker's own tip is
// one of the popups open.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFeature::CanShowRestingTip(bool bOwnShown)
{
	return mpcContent->GetWindow()->NumPopups() == (size)(bOwnShown ? 1 : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// pTabs, the feature's field, made a tabbed container in the content's
// window and theme that fills its space: held by the feature from the
// start.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFeature::CreateTabs(Ptr<CTabbedContainer>& pTabs)
{
	OTMallocHeld<CTabbedContainer>(pTabs, mpcContent->GetWindow(), mpcContent->GetTheme());
	pTabs->SetAlignment(CSH_Stretch, CSV_Stretch);
}


//////////////////////////////////////////////////////////////////////////
//
// pMenu, the feature's field, made an empty menu in the content's window
// and theme, held by the feature from the start: the caller adds its
// items.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFeature::CreateMenu(Ptr<CMenuContainer>& pMenu)
{
	OTMallocHeld<CMenuContainer>(pMenu, mpcContent->GetWindow(), mpcContent->GetTheme());
}


//////////////////////////////////////////////////////////////////////////
//
// A line across, one pixel high in the theme's separator colour, for
// where two parts of a pane are the same colour.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CComponent> CIDEFeature::CreateLine(void) { return CreateLine(mpcContent->GetWindow()); }


Ptr<CComponent> CIDEFeature::CreateLine(Ptr<CWindow> pWindow)
{
	Ptr<CCanvas>	pLine;

	pLine = OTMalloc<CCanvas>(pWindow, OTMalloc<CClearCanvasDraw>(mpcContent->GetTheme()->GetColour(TC_Separator)));
	pLine->SetDesiredSize(-1, 1);
	pLine->SetAlignment(CSH_Stretch, CSV_Stretch);
	return pLine;
}

