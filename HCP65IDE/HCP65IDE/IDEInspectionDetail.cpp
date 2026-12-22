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
#include "BaseLib/StringHelper.h"
#include "BaseLib/FileUtil.h"
#include "StandardLib/ClassDefines.h"
#include "IndexLib/MarkdownDocument.h"
#include "IndexLib/MarkdownParser.h"
#include "InspectionLib/Inspection.h"
#include "IDEContent.h"
#include "IDEInspectionDetail.h"


#define IDE_INSPECTION_PAGE			"Docs/ide/analysis.md"	//The page the checks are listed on, whose links theirs are.

//The strip's buttons, in their order.
#define IDE_INSPECTION_FIX			0x01
#define IDE_INSPECTION_SUPPRESS		0x02
#define IDE_INSPECTION_FIX_ALL		0x04

#define IDE_INSPECTION_CAPTION_LENGTH	60	//Of a fix's button: a fix of several symbols names them all in its tool tip.


//////////////////////////////////////////////////////////////////////////
//
// The commands are run by the strip's buttons: the tab's Apply Fix, its
// Suppress and its Fix All of This Check.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionDetail::Init(CIDEContent* pcContent, Ptr<CCommand> pFixCommand, Ptr<CCommand> pSuppressCommand, Ptr<CCommand> pFixAllCommand)
{
	Ptr<CWindow>		pWindow;
	Ptr<CWindowTheme>	pTheme;

	PreInit();
	mpcContent = pcContent;
	mbStrip = false;
	mbMessage = false;
	mbReport = false;
	muiButtons = 0;
	mpcReport = NULL;
	mbFixEnabled = true;
	mbSuppressEnabled = true;
	mbFixAllEnabled = true;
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

	OTMallocHeld<CRichView>(mpReport, pWindow, pTheme, pcContent->GetPreviewFamily(), pcContent->GetCodeFamily());
	mpReport->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpReport->GetLinkEvent()->Add(this, &CIDEInspectionDetail::LinkPressed);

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
	M_Pointer(mpPreview);
	M_Pointer(mpReport);
	U_Pointer(mpcReport);
	M_Pointer(mpMessage);
	M_Pointer(mpMessageHolder);
	U_Bool(mbStrip);
	U_Bool(mbMessage);
	U_Bool(mbReport);
	U_UInt8(muiButtons);
	U_Bool(mbFixEnabled);
	U_Bool(mbSuppressEnabled);
	U_Bool(mbFixAllEnabled);
}


void CIDEInspectionDetail::Free(void)
{
	if (mpReport.IsNotNull())
	{
		mpReport->GetLinkEvent()->Remove(this);
	}
	SafeKill(mpcReport);
}
Ptr<CRichView> CIDEInspectionDetail::GetReport(void) const { return mbReport ? mpReport : Ptr<CRichView>(); }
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
// A check's report, over it Fix All of This Check if its findings have
// fixes.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionDetail::ShowCheck(CInspection* pcInspection, bool bFixes, bool bFixAllEnabled)
{
	SetEnabled(mpFixAll, &mbFixAllEnabled, bFixAllEnabled);
	SetButtons(bFixes ? IDE_INSPECTION_FIX_ALL : 0);
	SetShown(mpMessageHolder, &mbMessage, false, 1);
	MakeReport(pcInspection);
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
	mpHolder->RemoveComponent(bShow ? mpPreview : (Ptr<CComponent>)mpReport);
	mpHolder->AddComponent(bShow ? (Ptr<CComponent>)mpReport : mpPreview, 0, 2, 1, 1, 1, 1);
}


//////////////////////////////////////////////////////////////////////////
//
// A check's report parsed as a page is, and its links found.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionDetail::MakeReport(CInspection* pcInspection)
{
	CMarkdownParser	cParser;
	CFileUtil		cFileUtil;
	CChars			szPage;
	CChars			szText;

	szPage.Init(IDE_INSPECTION_PAGE);
	cFileUtil.FullPath(&szPage);
	szText.Init("# ");
	szText.Append(pcInspection->GetName())->Append((pcInspection->GetTier() == IT_Warning) ? "\n\n*Warning*\n\n" : "\n\n*For review*\n\n");
	szText.Append(pcInspection->GetFinds())->Append("\n\n**What to do:** ")->Append(pcInspection->GetDo())->Append("\n");
	SafeKill(mpcReport);
	mpcReport = NewMalloc<CMarkdownDocument>();
	mpcReport->Init();
	cParser.Init(NULL, NULL);
	cParser.Parse(szText.Text(), szPage.Text(), mpcReport);
	cParser.Kill();
	FindLinks(mpcReport->GetRoot());
	mpReport->SetDocument(CIDEMarkdownPreview::MakeRichDocument(mpcContent, mpcReport));
	szText.Kill();
	szPage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The runs of a block, and of those in it, whose link can't be followed
// made plain text.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionDetail::FindLinks(CMarkdownBlock* pcBlock)
{
	SMarkdownRun*	psRun;
	size			i;

	for (i = 0; i < pcBlock->NumRuns(); i++)
	{
		psRun = pcBlock->GetRun(i);
		if ((psRun->iLink >= 0) && !FindLink((size)psRun->iLink))
		{
			psRun->iLink = -1;
		}
	}
	for (i = 0; i < pcBlock->NumChildren(); i++)
	{
		FindLinks(pcBlock->GetChild(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a link of the report can be followed, and to where: a
// reference by the index, and a place in the page the checks are listed on
// as a link to that page.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEInspectionDetail::FindLink(size uiLink)
{
	SMarkdownLinkTarget*	psLink;
	SIDELocation			sLocation;
	CFileUtil				cFileUtil;

	psLink = mpcReport->GetLink(uiLink);
	switch (psLink->eKind)
	{
	case MLK_Reference:
		if (!psLink->bFound && mpcContent->GetCodeModel()->FindDefinition(psLink->szTarget.Text(), &sLocation, true))
		{
			psLink->eReference = MR_Link;
			psLink->bFound = true;
			psLink->szFile.Set(sLocation.szFileName);
			psLink->iTargetLine = sLocation.iLine + 1;
			sLocation.Kill();
		}
		return psLink->bFound;
	case MLK_Anchor:
		psLink->eKind = MLK_Page;
		psLink->szFile.Set(IDE_INSPECTION_PAGE);
		cFileUtil.FullPath(&psLink->szFile);
		psLink->bFound = cFileUtil.Exists(psLink->szFile.Text());
		return psLink->bFound;
	case MLK_Page:
		return psLink->bFound;
	default:
		return true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionDetail::LinkPressed(CRichView* pcView, const char* szTarget)
{
	size	uiLink;

	uiLink = (size)atoi(szTarget);
	if (mpcReport && (uiLink < mpcReport->NumLinks()))
	{
		mpcContent->GetMarkdownPreviews()->FollowLink(mpcReport->GetLink(uiLink));
	}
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
	pszDest->Append("\n");
	if (mbMessage)
	{
		pszDest->Append("Message: ")->Append(mpMessage->GetText())->Append("\n");
	}
	if (mbReport)
	{
		mpReport->GetDocument()->Print(pszDest);
	}
}
