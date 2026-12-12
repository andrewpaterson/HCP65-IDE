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
#include <string.h>
#include <stdlib.h>
#include "BaseLib/ArrayChars.h"
#include "WindowLib/FillContainer.h"
#include "IDEContent.h"
#include "IDEEditorPage.h"




//////////////////////////////////////////////////////////////////////////
//
// The page shows the settings as they are.
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorPage::Init(CIDEContent* pcContent, Ptr<CDialog> pDialog)
{
	Ptr<CWindow>		pWindow;
	SDialogLook*		psLook;
	Ptr<CIDESettings>	pSettings;

	PreInit();
	CSettingsPage::Init();
	mpcContent = pcContent;
	mpDialog = pDialog;
	pSettings = pcContent->GetSettings();
	pWindow = pDialog->GetWindow();
	psLook = pDialog->GetLook();

	OMallocHeld<CCheckBox>(mpBreadcrumbs, pWindow, psLook->pcTheme, "Show breadcrumbs: what the caret is in, under the code", pcContent->GetEditorSettings()->IsBreadcrumbs());
	mpBreadcrumbs->SetAlignment(CSH_Left, CSV_Center);
	OMallocHeld<CCheckBox>(mpStickyLines, pWindow, psLook->pcTheme, "Show sticky lines: the first lines of what the top of the view is in", pcContent->GetEditorSettings()->IsStickyLines());
	mpStickyLines->SetAlignment(CSH_Left, CSV_Center);
	OMallocHeld<CCheckBox>(mpToolTips, pWindow, psLook->pcTheme, "Show what a name is when the pointer rests on it", pcContent->GetEditorSettings()->IsNameToolTips());
	mpToolTips->SetAlignment(CSH_Left, CSV_Center);
	OMallocHeld<CCheckBox>(mpPreviewScrollSync, pWindow, psLook->pcTheme, "Scroll a page's preview with its editor, and its editor with its preview", pcContent->GetEditorSettings()->IsPreviewScrollSync());
	mpPreviewScrollSync->SetAlignment(CSH_Left, CSV_Center);
	OMallocHeld<CCheckBox>(mpKeyRepeat, pWindow, psLook->pcTheme, "Repeat held keys: the caret's moves, Page Up and Down, deleting and typing", pSettings->IsKeyRepeat());
	mpKeyRepeat->SetAlignment(CSH_Left, CSV_Center);
	mpRepeatDelay = CreateNumberField(pSettings->GetKeyRepeatDelay());
	mpRepeatRate = CreateNumberField(pSettings->GetKeyRepeatRate());
	mpFontSize = CreateNumberField(pSettings->GetCodeFontSize());
	OMallocHeld<CCheckBox>(mpWheelZoom, pWindow, psLook->pcTheme, "Change the font size with Control+Mouse Wheel", pSettings->IsWheelZoom());
	mpWheelZoom->SetAlignment(CSH_Left, CSV_Center);

	OMallocHeld<CForm>(mpBody, pWindow, psLook);
	mpBody->SetRowGap(SETTINGS_PAGE_ROW_GAP);
	mpBody->AddRow(NULL, mpBreadcrumbs);
	mpBody->AddRow(NULL, mpStickyLines);
	mpBody->AddRow(NULL, mpToolTips);
	mpBody->AddRow(NULL, mpPreviewScrollSync);
	mpBody->AddRow(NULL, mpKeyRepeat);
	mpBody->AddRow("Held before repeating (milliseconds):", mpRepeatDelay);
	mpBody->AddRow("Repeats a second:", mpRepeatRate);
	mpBody->AddRow("Code font size (pixels):", mpFontSize);
	mpBody->AddRow(NULL, mpWheelZoom);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorPage::Class(void)
{
	CSettingsPage::Class();
	U_Pointer(mpcContent);
	M_Pointer(mpBreadcrumbs);
	M_Pointer(mpStickyLines);
	M_Pointer(mpToolTips);
	M_Pointer(mpPreviewScrollSync);
	M_Pointer(mpKeyRepeat);
	M_Pointer(mpRepeatDelay);
	M_Pointer(mpRepeatRate);
	M_Pointer(mpFontSize);
	M_Pointer(mpWheelZoom);
	M_Pointer(mpDialog);
	M_Pointer(mpBody);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorPage::Free(void)
{
	CSettingsPage::Free();
}


Ptr<CTextField> CIDEEditorPage::CreateNumberField(uint32 uiNumber)
{
	Ptr<CTextField>	pField;
	CChars			szNumber;

	szNumber.Init();
	szNumber.Append(uiNumber);
	pField = OMalloc<CTextField>(mpDialog->GetWindow(), mpDialog->GetLook()->pcTheme, szNumber.Text());
	pField->SetAlignment(CSH_Stretch, CSV_Center);
	szNumber.Kill();
	return pField;
}


//////////////////////////////////////////////////////////////////////////
//
// The number in szText if it is from uiMinimum to uiMaximum, otherwise
// uiWas.
//
//////////////////////////////////////////////////////////////////////////
uint32 CIDEEditorPage::ReadNumber(const char* szText, uint32 uiMinimum, uint32 uiMaximum, uint32 uiWas)
{
	int	iNumber;

	iNumber = atoi(szText);
	if ((iNumber < (int)uiMinimum) || (iNumber > (int)uiMaximum))
	{
		return uiWas;
	}
	return (uint32)iNumber;
}


//////////////////////////////////////////////////////////////////////////
//
// OK: what is ticked, and the key repeat's numbers (one out of range
// keeps what there was), written to the settings once (CleanupPlan3 G12:
// each part wrote them, three times).
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorPage::Keep(void)
{
	Ptr<CIDESettings>	pSettings;

	pSettings = mpcContent->GetSettings();
	mpcContent->GetEditorSettings()->Set(mpBreadcrumbs->IsTicked(), mpStickyLines->IsTicked(), mpToolTips->IsTicked(), mpPreviewScrollSync->IsTicked());
	pSettings->SetKeyRepeat(mpKeyRepeat->IsTicked(),
							ReadNumber(mpRepeatDelay->GetText(), IDE_KEY_REPEAT_MIN_DELAY, IDE_KEY_REPEAT_MAX_DELAY, pSettings->GetKeyRepeatDelay()),
							ReadNumber(mpRepeatRate->GetText(), IDE_KEY_REPEAT_MIN_RATE, IDE_KEY_REPEAT_MAX_RATE, pSettings->GetKeyRepeatRate()));
	pSettings->SetCodeFont(ReadNumber(mpFontSize->GetText(), IDE_CODE_FONT_MIN_SIZE, IDE_CODE_FONT_MAX_SIZE, pSettings->GetCodeFontSize()), mpWheelZoom->IsTicked());
	pSettings->WriteSettings();
}


//////////////////////////////////////////////////////////////////////////
//
// The IDE's checks' edits, as if ticked or typed (HCP65_IDE_EDITOR_EDITS):
// "breadcrumbs:false;sticky:true;tooltips:false;previewsync:false;
// repeat:true;delay:300;rate:20".
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorPage::ApplyEdits(const char* szEdits)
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
		if ((szArgument = FindIDEStepArgument(sz, "breadcrumbs:")) != NULL)
		{
			mpBreadcrumbs->SetTicked(strcmp(szArgument, "true") == 0);
		}
		else if ((szArgument = FindIDEStepArgument(sz, "sticky:")) != NULL)
		{
			mpStickyLines->SetTicked(strcmp(szArgument, "true") == 0);
		}
		else if ((szArgument = FindIDEStepArgument(sz, "tooltips:")) != NULL)
		{
			mpToolTips->SetTicked(strcmp(szArgument, "true") == 0);
		}
		else if ((szArgument = FindIDEStepArgument(sz, "previewsync:")) != NULL)
		{
			mpPreviewScrollSync->SetTicked(strcmp(szArgument, "true") == 0);
		}
		else if ((szArgument = FindIDEStepArgument(sz, "repeat:")) != NULL)
		{
			mpKeyRepeat->SetTicked(strcmp(szArgument, "true") == 0);
		}
		else if ((szArgument = FindIDEStepArgument(sz, "delay:")) != NULL)
		{
			mpRepeatDelay->SetText(szArgument);
		}
		else if ((szArgument = FindIDEStepArgument(sz, "rate:")) != NULL)
		{
			mpRepeatRate->SetText(szArgument);
		}
		else if ((szArgument = FindIDEStepArgument(sz, "fontsize:")) != NULL)
		{
			mpFontSize->SetText(szArgument);
		}
		else if ((szArgument = FindIDEStepArgument(sz, "wheelzoom:")) != NULL)
		{
			mpWheelZoom->SetTicked(strcmp(szArgument, "true") == 0);
		}
	}
	aszEdits.Kill();
}


bool CIDEEditorPage::Save(CObjectWriter* pcFile) { return false; }
bool CIDEEditorPage::Load(CObjectReader* pcFile) { return false; }
const char* CIDEEditorPage::GetTitle(void) const { return "Editor"; }
Ptr<CComponent> CIDEEditorPage::GetBody(void) const { return mpBody; }
Ptr<CComponent> CIDEEditorPage::GetFirstEditor(void) const { return mpBreadcrumbs; }

