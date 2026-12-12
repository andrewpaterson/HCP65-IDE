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
#include "WindowLib/FillContainer.h"
#include "IDEContent.h"
#include "IDEDuplicatesPage.h"




//////////////////////////////////////////////////////////////////////////
//
// The page shows Find Duplicates' settings as they are.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicatesPage::Init(CIDEContent* pcContent, Ptr<CDialog> pDialog)
{
	Ptr<CWindow>		pWindow;
	Ptr<CIDEDuplicates>	pDuplicates;
	SDialogLook*		psLook;
	CChars				szNumber;

	PreInit();
	CSettingsPage::Init();
	mpcContent = pcContent;
	mpDialog = pDialog;
	pWindow = pDialog->GetWindow();
	psLook = pDialog->GetLook();
	pDuplicates = pcContent->GetDuplicates();

	szNumber.Init();
	szNumber.Append((uint32)pDuplicates->GetMinimumStatements());
	OMallocHeld<CTextField>(mpStatements, pWindow, psLook->pcTheme, szNumber.Text());
	mpStatements->SetAlignment(CSH_Stretch, CSV_Center);
	szNumber.Clear();
	szNumber.Append((uint32)pDuplicates->GetMinimumTokens());
	OMallocHeld<CTextField>(mpTokens, pWindow, psLook->pcTheme, szNumber.Text());
	mpTokens->SetAlignment(CSH_Stretch, CSV_Center);
	szNumber.Kill();
	OMallocHeld<CCheckBox>(mpLiterals, pWindow, psLook->pcTheme, "Literals may differ");
	mpLiterals->SetAlignment(CSH_Left, CSV_Center);
	mpLiterals->SetTicked(pDuplicates->IsLiteralsFree());

	OMallocHeld<CForm>(mpBody, pWindow, psLook);
	mpBody->SetRowGap(SETTINGS_PAGE_ROW_GAP);
	mpBody->AddRow(NULL, mpBody->CreateLabel("Smallest run of a function's statements listed:", false));
	mpBody->AddRow("Statements (and those inside them):", mpStatements);
	mpBody->AddRow("Tokens:", mpTokens);
	mpBody->AddRow(NULL, mpLiterals);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicatesPage::Class(void)
{
	CSettingsPage::Class();
	U_Pointer(mpcContent);
	M_Pointer(mpDialog);
	M_Pointer(mpStatements);
	M_Pointer(mpTokens);
	M_Pointer(mpLiterals);
	M_Pointer(mpBody);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicatesPage::Free(void)
{
	CSettingsPage::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// OK: the minimums (a number that isn't one keeps what there was) and
// the tick.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicatesPage::Keep(void)
{
	Ptr<CIDEDuplicates>	pDuplicates;
	int					iStatements;
	int					iTokens;

	pDuplicates = mpcContent->GetDuplicates();
	iStatements = atoi(mpStatements->GetText());
	iTokens = atoi(mpTokens->GetText());
	pDuplicates->SetSettings(pDuplicates->GetScope(), pDuplicates->GetDirectory(), mpLiterals->IsTicked());
	pDuplicates->SetMinimums((iStatements > 0) ? (size)iStatements : pDuplicates->GetMinimumStatements(), (iTokens > 0) ? (size)iTokens : pDuplicates->GetMinimumTokens());
}


//////////////////////////////////////////////////////////////////////////
//
// The IDE's checks' edits, as if typed (HCP65_IDE_DUPLICATES_EDITS):
// "statements:4;tokens:10;literals:on".
//
//////////////////////////////////////////////////////////////////////////
void CIDEDuplicatesPage::ApplyEdits(const char* szEdits)
{
	CArrayChars	aszEdits;
	size		i;
	char*		sz;
	const char*	szArgument;

	aszEdits.Init();
	aszEdits.Split(szEdits, ';');
	for (i = 0; i < aszEdits.NumElements(); i++)
	{
		sz = aszEdits.GetText(i);
		if ((szArgument = FindIDEStepArgument(sz, "statements:")) != NULL)
		{
			mpStatements->SetText(szArgument);
		}
		else if ((szArgument = FindIDEStepArgument(sz, "tokens:")) != NULL)
		{
			mpTokens->SetText(szArgument);
		}
		else if ((szArgument = FindIDEStepArgument(sz, "literals:")) != NULL)
		{
			mpLiterals->SetTicked(strcmp(szArgument, "on") == 0);
		}
	}
	aszEdits.Kill();
}


bool CIDEDuplicatesPage::Save(CObjectWriter* pcFile) { return false; }
bool CIDEDuplicatesPage::Load(CObjectReader* pcFile) { return false; }
const char* CIDEDuplicatesPage::GetTitle(void) const { return "Find Duplicates"; }
Ptr<CComponent> CIDEDuplicatesPage::GetBody(void) const { return mpBody; }
Ptr<CComponent> CIDEDuplicatesPage::GetFirstEditor(void) const { return mpStatements; }

