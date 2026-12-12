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
#include <stdlib.h>
#include <string.h>
#include "BaseLib/ArrayChars.h"
#include "IDEContent.h"
#include "IDEIncludes.h"
#include "IDERefactoringPage.h"


//////////////////////////////////////////////////////////////////////////
//
// The page shows Optimise #includes' settings as they are.
//
//////////////////////////////////////////////////////////////////////////
void CIDERefactoringPage::Init(CIDEContent* pcContent, Ptr<CDialog> pDialog)
{
	Ptr<CWindow>	pWindow;
	SDialogLook*	psLook;
	CChars			szNumber;

	PreInit();
	CSettingsPage::Init();
	mpcContent = pcContent;
	mpDialog = pDialog;
	pWindow = pDialog->GetWindow();
	psLook = pDialog->GetLook();

	szNumber.Init();
	szNumber.Append((uint32)pcContent->GetIncludes()->GetUnitsChecked());
	OMallocHeld<CTextField>(mpUnits, pWindow, psLook->pcTheme, szNumber.Text());
	mpUnits->SetAlignment(CSH_Stretch, CSV_Center);
	szNumber.Kill();

	OMallocHeld<CForm>(mpBody, pWindow, psLook);
	mpBody->SetRowGap(SETTINGS_PAGE_ROW_GAP);
	mpBody->AddRow(NULL, mpBody->CreateLabel("Optimise #includes checks a header's change in the units that #include it:", false));
	mpBody->AddRow("Units checked, the nearest first (0: all):", mpUnits);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDERefactoringPage::Class(void)
{
	CSettingsPage::Class();
	U_Pointer(mpcContent);
	M_Pointer(mpDialog);
	M_Pointer(mpUnits);
	M_Pointer(mpBody);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDERefactoringPage::Free(void)
{
	CSettingsPage::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// OK: the number of units (one that isn't a number keeps what there
// was).
//
//////////////////////////////////////////////////////////////////////////
void CIDERefactoringPage::Keep(void)
{
	const char*	szUnits;
	size		i;

	szUnits = mpUnits->GetText();
	for (i = 0; (szUnits[i] >= '0') && (szUnits[i] <= '9'); i++)
	{
	}
	if ((i > 0) && (szUnits[i] == '\0'))
	{
		mpcContent->GetIncludes()->SetUnitsChecked((uint32)atoi(szUnits));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The IDE's checks' edits, as if typed (HCP65_IDE_REFACTORING_EDITS):
// "units:5".
//
//////////////////////////////////////////////////////////////////////////
void CIDERefactoringPage::ApplyEdits(const char* szEdits)
{
	CArrayChars	aszEdits;
	size		i;
	const char*	szArgument;

	aszEdits.Init();
	aszEdits.Split(szEdits, ';');
	for (i = 0; i < aszEdits.NumElements(); i++)
	{
		if ((szArgument = FindIDEStepArgument(aszEdits.GetText(i), "units:")) != NULL)
		{
			mpUnits->SetText(szArgument);
		}
	}
	aszEdits.Kill();
}


bool CIDERefactoringPage::Save(CObjectWriter* pcFile) { return false; }
bool CIDERefactoringPage::Load(CObjectReader* pcFile) { return false; }
const char* CIDERefactoringPage::GetTitle(void) const { return "Refactoring"; }
Ptr<CComponent> CIDERefactoringPage::GetBody(void) const { return mpBody; }
Ptr<CComponent> CIDERefactoringPage::GetFirstEditor(void) const { return mpUnits; }
