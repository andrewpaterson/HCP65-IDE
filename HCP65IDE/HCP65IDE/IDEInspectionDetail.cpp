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
#include "BaseLib/StringHelper.h"
#include "StandardLib/ClassDefines.h"
#include "IDEContent.h"
#include "IDEInspectionDetail.h"


#define IDE_INSPECTION_CAPTION_LENGTH	60	//Of a fix's button: a fix of several symbols names them all in its tool tip.


//////////////////////////////////////////////////////////////////////////
//
// The commands are run by the strip's buttons: the tab's Apply Fix and its
// Suppress.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionDetail::Init(CIDEContent* pcContent, Ptr<CCommand> pFixCommand, Ptr<CCommand> pSuppressCommand)
{
	Ptr<CWindow>		pWindow;
	Ptr<CWindowTheme>	pTheme;

	PreInit();
	mpcContent = pcContent;
	mbStrip = false;
	mbMessage = false;
	mbFix = false;
	mbFixEnabled = true;
	mbSuppressEnabled = true;
	pWindow = pcContent->GetWindow();
	pTheme = pcContent->GetTheme();

	OTMallocHeld<CButtonBar>(mpStrip, pWindow);
	mpStrip->SetButtonAlignment(CSH_Left);
	mpStrip->SetAlignment(CSH_Stretch, CSV_Top);
	mpStrip->SetInsets(4, 8, 4, 8);
	OTMallocHeld<CButton>(mpFix, pWindow, pTheme, "");
	mpFix->SetCommand(pFixCommand);
	OTMallocHeld<CButton>(mpSuppress, pWindow, pTheme, pSuppressCommand->GetCaption());
	mpSuppress->SetCommand(pSuppressCommand);
	mpStrip->AddComponent(mpSuppress);

	//Wrapped to the width the split gives it, so as tall as its lines.  Its text can be selected and copied.
	OTMallocHeld<CTextArea>(mpMessage, pWindow, pTheme, pTheme->GetFont(), "");
	mpMessage->SetWordWrap(true);
	mpMessage->SetEditable(false);
	mpMessage->SetAlignment(CSH_Stretch, CSV_Top);
	OTMallocHeld<CGridContainer>(mpMessageHolder, pWindow);
	mpMessageHolder->SetAlignment(CSH_Stretch, CSV_Top);
	mpMessageHolder->SetInsets(4, 8, 6, 8);
	mpMessageHolder->AddComponent(mpMessage, 0, 0, 1, 1, 1, 0);

	OTMallocHeld<CGridContainer>(mpHolder, pWindow);
	mpHolder->SetAlignment(CSH_Stretch, CSV_Stretch);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionDetail::Class(void)
{
	CIDEFeature::Class();
	M_Pointer(mpHolder);
	M_Pointer(mpStrip);
	M_Pointer(mpFix);
	M_Pointer(mpSuppress);
	M_Pointer(mpMessage);
	M_Pointer(mpMessageHolder);
	U_Bool(mbStrip);
	U_Bool(mbMessage);
	U_Bool(mbFix);
	U_Bool(mbFixEnabled);
	U_Bool(mbSuppressEnabled);
}


void CIDEInspectionDetail::Free(void) {}
Ptr<CComponent> CIDEInspectionDetail::GetHolder(void) const { return mpHolder; }
Ptr<CButton> CIDEInspectionDetail::GetFixButton(void) const { return mpFix; }
Ptr<CButton> CIDEInspectionDetail::GetSuppressButton(void) const { return mpSuppress; }


//////////////////////////////////////////////////////////////////////////
//
// The code under the message.  Added once it has been taken out of where
// it was (CIDEResultsPane::SetPreviewHolder): a component is in one
// container.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionDetail::AddPreview(Ptr<CComponent> pPreview)
{
	pPreview->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpHolder->AddComponent(pPreview, 0, 2, 1, 1, 1, 1);
}


//////////////////////////////////////////////////////////////////////////
//
// A finding's message over the code, and over that its fix's button, dim if
// the fix can't be made (with no szFix the finding has none), and Suppress.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionDetail::ShowFinding(const char* szFix, bool bFixEnabled, bool bSuppressEnabled, const char* szMessage)
{
	CChars	szCaption;

	if (szFix[0] != '\0')
	{
		szCaption.Init(szFix);
		if (szCaption.Length() > IDE_INSPECTION_CAPTION_LENGTH)
		{
			szCaption.RemoveEnd(IDE_INSPECTION_CAPTION_LENGTH);
			szCaption.Append("...");
		}
		mpFix->SetCaption(szCaption.Text());
		mpFix->SetToolTip(szFix);
		szCaption.Kill();
		SetEnabled(mpFix, &mbFixEnabled, bFixEnabled);
	}
	SetEnabled(mpSuppress, &mbSuppressEnabled, bSuppressEnabled);
	if (mbFix != (szFix[0] != '\0'))
	{
		//The fix goes before Suppress, so both are put in again.
		mbFix = !mbFix;
		mpStrip->RemoveAllComponents();
		if (mbFix)
		{
			mpStrip->AddComponent(mpFix);
		}
		mpStrip->AddComponent(mpSuppress);
	}
	if (StringCompare(mpMessage->GetText(), szMessage) != 0)
	{
		mpMessage->SetText(szMessage);
	}
	SetShown(mpStrip, &mbStrip, true, 0);
	SetShown(mpMessageHolder, &mbMessage, true, 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Only the preview, for a row that is no finding.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionDetail::Clear(void)
{
	SetShown(mpStrip, &mbStrip, false, 0);
	SetShown(mpMessageHolder, &mbMessage, false, 1);
}


//////////////////////////////////////////////////////////////////////////
//
// A button has no dim look of its own: its caption is in the dim font.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionDetail::SetEnabled(Ptr<CButton> pButton, bool* pbEnabled, bool bEnabled)
{
	if (*pbEnabled != bEnabled)
	{
		*pbEnabled = bEnabled;
		pButton->GetCaptionLabel()->SetFont(bEnabled ? mpcContent->GetTheme()->GetFont() : mpcContent->GetDimFont());
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionDetail::SetShown(Ptr<CComponent> pComponent, bool* pbShown, bool bShow, int iRow)
{
	if (*pbShown == bShow)
	{
		return;
	}
	*pbShown = bShow;
	if (bShow)
	{
		mpHolder->AddComponent(pComponent, 0, iRow, 1, 1, 1, 0);
	}
	else
	{
		mpHolder->RemoveComponent(pComponent);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What it shows, for a script: a line for the strip's buttons, those that
// are dim marked, and one for the message.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionDetail::Print(CChars* pszDest)
{
	pszDest->Append("Buttons:");
	if (mbStrip && mbFix)
	{
		pszDest->Append(" [")->Append(mpFix->GetCaption())->Append("]")->Append(mbFixEnabled ? "" : "(disabled)");
	}
	if (mbStrip)
	{
		pszDest->Append(" [")->Append(mpSuppress->GetCaption())->Append("]")->Append(mbSuppressEnabled ? "" : "(disabled)");
	}
	pszDest->Append("\nMessage: ")->Append(mbMessage ? mpMessage->GetText() : "")->Append("\n");
}
