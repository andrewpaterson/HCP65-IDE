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


//The strip's buttons, in their order.
#define IDE_INSPECTION_FIX			0x01
#define IDE_INSPECTION_SUPPRESS		0x02
#define IDE_INSPECTION_FIX_ALL		0x04
#define IDE_INSPECTION_DISABLE		0x08

#define IDE_INSPECTION_CAPTION_LENGTH	60	//Of a fix's button: a fix of several symbols names them all in its tool tip.


//////////////////////////////////////////////////////////////////////////
//
// The commands are run by the strip's buttons: the tab's Apply Fix, its
// Suppress, its Fix All of This Check and its Disable Inspection.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionDetail::Init(CIDEContent* pcContent, Ptr<CCommand> pFixCommand, Ptr<CCommand> pSuppressCommand, Ptr<CCommand> pFixAllCommand, Ptr<CCommand> pDisableCommand)
{
	Ptr<CWindow>		pWindow;
	Ptr<CWindowTheme>	pTheme;

	PreInit();
	mpcContent = pcContent;
	mbStrip = false;
	mbMessage = false;
	mbReport = false;
	muiButtons = 0;
	mbFixEnabled = true;
	mbSuppressEnabled = true;
	mbFixAllEnabled = true;
	mbDisableEnabled = true;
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
	OTMallocHeld<CButton>(mpFixAll, pWindow, pTheme, pFixAllCommand->GetCaption());
	mpFixAll->SetCommand(pFixAllCommand);
	OTMallocHeld<CButton>(mpDisable, pWindow, pTheme, pDisableCommand->GetCaption());
	mpDisable->SetCommand(pDisableCommand);

	OTMallocHeld<CIDEInspectionReport>(mpReport, pcContent, pcContent->GetWindow(), true);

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
	M_Pointer(mpFixAll);
	M_Pointer(mpDisable);
	M_Pointer(mpPreview);
	M_Pointer(mpReport);
	M_Pointer(mpMessage);
	M_Pointer(mpMessageHolder);
	U_Bool(mbStrip);
	U_Bool(mbMessage);
	U_Bool(mbReport);
	U_UInt8(muiButtons);
	U_Bool(mbFixEnabled);
	U_Bool(mbSuppressEnabled);
	U_Bool(mbFixAllEnabled);
	U_Bool(mbDisableEnabled);
}


void CIDEInspectionDetail::Free(void) {}
Ptr<CRichView> CIDEInspectionDetail::GetReport(void) { return mbReport ? mpReport->GetView() : Ptr<CRichView>(); }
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
	mpPreview = pPreview;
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
	if (StringCompare(mpMessage->GetText(), szMessage) != 0)
	{
		mpMessage->SetText(szMessage);
	}
	SetButtons((szFix[0] != '\0') ? (IDE_INSPECTION_FIX | IDE_INSPECTION_SUPPRESS) : IDE_INSPECTION_SUPPRESS);
	SetShown(mpMessageHolder, &mbMessage, true, 1);
	ShowReport(false);
}


//////////////////////////////////////////////////////////////////////////
//
// A check's report, with the tier the root's .inspections file gives it, and
// over it Fix All of This Check, if its findings have fixes, and Disable
// Inspection.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionDetail::ShowCheck(CInspection* pcInspection, EInspectionTier eTier, bool bFixes, bool bFixAllEnabled, bool bDisableEnabled)
{
	SetEnabled(mpFixAll, &mbFixAllEnabled, bFixAllEnabled);
	SetEnabled(mpDisable, &mbDisableEnabled, bDisableEnabled);
	SetButtons(bFixes ? (IDE_INSPECTION_FIX_ALL | IDE_INSPECTION_DISABLE) : IDE_INSPECTION_DISABLE);
	SetShown(mpMessageHolder, &mbMessage, false, 1);
	mpReport->ShowCheck(pcInspection, eTier);
	ShowReport(true);
}


//////////////////////////////////////////////////////////////////////////
//
// Only the preview, for a row that is neither a finding nor a check.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionDetail::Clear(void)
{
	SetButtons(0);
	SetShown(mpMessageHolder, &mbMessage, false, 1);
	ShowReport(false);
}


//////////////////////////////////////////////////////////////////////////
//
// The buttons the strip has; it is there only if it has one.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionDetail::SetButtons(uint8 uiButtons)
{
	if (muiButtons != uiButtons)
	{
		muiButtons = uiButtons;
		mpStrip->RemoveAllComponents();
		if (uiButtons & IDE_INSPECTION_FIX)
		{
			mpStrip->AddComponent(mpFix);
		}
		if (uiButtons & IDE_INSPECTION_SUPPRESS)
		{
			mpStrip->AddComponent(mpSuppress);
		}
		if (uiButtons & IDE_INSPECTION_FIX_ALL)
		{
			mpStrip->AddComponent(mpFixAll);
		}
		if (uiButtons & IDE_INSPECTION_DISABLE)
		{
			mpStrip->AddComponent(mpDisable);
		}
	}
	SetShown(mpStrip, &mbStrip, uiButtons != 0, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The report in the preview's place, or the preview in its.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionDetail::ShowReport(bool bShow)
{
	if (mbReport == bShow)
	{
		return;
	}
	mbReport = bShow;
	mpHolder->RemoveComponent(bShow ? mpPreview : (Ptr<CComponent>)mpReport->GetView());
	mpHolder->AddComponent(bShow ? (Ptr<CComponent>)mpReport->GetView() : mpPreview, 0, 2, 1, 1, 1, 1);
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
// are dim marked, and the message or the report.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionDetail::Print(CChars* pszDest)
{
	pszDest->Append("Buttons:");
	if (muiButtons & IDE_INSPECTION_FIX)
	{
		pszDest->Append(" [")->Append(mpFix->GetCaption())->Append("]")->Append(mbFixEnabled ? "" : "(disabled)");
	}
	if (muiButtons & IDE_INSPECTION_SUPPRESS)
	{
		pszDest->Append(" [")->Append(mpSuppress->GetCaption())->Append("]")->Append(mbSuppressEnabled ? "" : "(disabled)");
	}
	if (muiButtons & IDE_INSPECTION_FIX_ALL)
	{
		pszDest->Append(" [")->Append(mpFixAll->GetCaption())->Append("]")->Append(mbFixAllEnabled ? "" : "(disabled)");
	}
	if (muiButtons & IDE_INSPECTION_DISABLE)
	{
		pszDest->Append(" [")->Append(mpDisable->GetCaption())->Append("]")->Append(mbDisableEnabled ? "" : "(disabled)");
	}
	pszDest->Append("\n");
	if (mbMessage)
	{
		pszDest->Append("Message: ")->Append(mpMessage->GetText())->Append("\n");
	}
	if (mbReport)
	{
		mpReport->GetView()->GetDocument()->Print(pszDest);
	}
}
