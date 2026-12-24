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
#include "BaseLib/ArrayChars.h"
#include "IDEContent.h"
#include "IDEGitPage.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitPage::Init(CIDEContent* pcContent, Ptr<CDialog> pDialog)
{
	Ptr<CWindow>	pWindow;
	SDialogLook*	psLook;
	size			i;

	PreInit();
	CSettingsPage::Init();
	mpcContent = pcContent;
	pWindow = pDialog->GetWindow();
	psLook = pDialog->GetLook();

	OTMallocHeld<CComboBox>(mpUpdate, pWindow, psLook->pcTheme);
	for (i = 0; i < IGU_NumMethods; i++)
	{
		mpUpdate->AddItem(GetIDEGitUpdateMethodText((EIDEGitUpdateMethod)i));
	}
	mpUpdate->Select((int32)pcContent->GetGitUpdate()->GetMethod());
	mpUpdate->SetAlignment(CSH_Stretch, CSV_Center);

	CreateForm(mpBody, pWindow, psLook);
	mpBody->AddRow("Update Project, with the remote's commits:", mpUpdate);
	PostInit();
}


void CIDEGitPage::Class(void)
{
	CSettingsPage::Class();
	U_Pointer(mpcContent);
	M_Pointer(mpUpdate);
	M_Pointer(mpBody);
}


void CIDEGitPage::Free(void)
{
	CSettingsPage::Free();
}


void CIDEGitPage::Keep(void)
{
	mpcContent->GetGitUpdate()->SetMethod((EIDEGitUpdateMethod)mpUpdate->GetSelected());
}


//////////////////////////////////////////////////////////////////////////
//
// The IDE's checks' edits, as if chosen (HCP65_IDE_GIT_EDITS):
// "update:Rebase", by its name in the settings file.
//
//////////////////////////////////////////////////////////////////////////
void CIDEGitPage::ApplyEdits(const char* szEdits)
{
	EIDEGitUpdateMethod	eMethod;

	if (FindIDEGitUpdateMethod(FindIDEStepArgument(szEdits, "update:"), &eMethod))
	{
		mpUpdate->Select((int32)eMethod);
	}
}


const char* CIDEGitPage::GetTitle(void) const { return "Git"; }
Ptr<CComponent> CIDEGitPage::GetBody(void) const { return mpBody; }
Ptr<CComponent> CIDEGitPage::GetFirstEditor(void) const { return mpUpdate; }

