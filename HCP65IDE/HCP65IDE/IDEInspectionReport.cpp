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
#include "BaseLib/FileUtil.h"
#include "StandardLib/ClassDefines.h"
#include "ThreadLib/ProcessFork.h"
#include "IndexLib/MarkdownDocument.h"
#include "IndexLib/MarkdownParser.h"
#include "InspectionLib/Inspection.h"
#include "IDEContent.h"
#include "IDEInspectionReport.h"


#define IDE_INSPECTION_PAGE	"Docs/ide/analysis.md"	//The page the checks are listed on, whose links theirs are.
#define IDE_PAGES_FOLDER	"Docs"					//The IDE's pages, laid out as they are on the website.
#define IDE_WEBSITE			"https://hcp65.co.za/"
#define IDE_PAGE_EXTENSION	".md"
#define IDE_INDEX_PAGE		"index"					//A folder's own page.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionReport::Init(CIDEContent* pcContent, Ptr<CWindow> pWindow, bool bLinks)
{
	PreInit();
	mpcContent = pcContent;
	mpcMarkdown = NULL;
	mbLinks = bLinks;
	OTMallocHeld<CRichView>(mpView, pWindow, pcContent->GetTheme(), pcContent->GetPreviewFamily(), pcContent->GetCodeFamily());
	mpView->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpView->GetLinkEvent()->Add(this, &CIDEInspectionReport::LinkPressed);
	if (bLinks)
	{
		OTMallocHeld<CMenuContainer>(mpLinkMenu, pWindow, pcContent->GetTheme());
		mpLinkMenu->AddItem("Open on Website");
		mpLinkMenu->GetOpeningEvent()->Add(this, &CIDEInspectionReport::LinkMenuOpening);
		mpLinkMenu->GetItemClickEvent()->Add(this, &CIDEInspectionReport::OpenOnWebsite);
		mpView->SetLinkMenu(mpLinkMenu);
	}
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionReport::Class(void)
{
	CIDEFeature::Class();
	M_Pointer(mpView);
	U_Pointer(mpcMarkdown);
	U_Bool(mbLinks);
	M_Pointer(mpLinkMenu);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionReport::Free(void)
{
	if (mpView.IsNotNull())
	{
		mpView->GetLinkEvent()->Remove(this);
	}
	if (mpLinkMenu.IsNotNull())
	{
		mpLinkMenu->GetOpeningEvent()->Remove(this);
		mpLinkMenu->GetItemClickEvent()->Remove(this);
	}
	SafeKill(mpcMarkdown);
}
Ptr<CRichView> CIDEInspectionReport::GetView(void) const { return mpView; }
const char* CIDEInspectionReport::GetTierName(EInspectionTier eTier) { return (eTier == IT_Warning) ? "Warning" : "For review"; }


//////////////////////////////////////////////////////////////////////////
//
// A check's report parsed as a page is, and its links found.  eTier is its
// findings' tier: the check's own is said too if that is the other.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionReport::ShowCheck(CInspection* pcInspection, EInspectionTier eTier)
{
	CMarkdownParser	cParser;
	CFileUtil		cFileUtil;
	CChars			szPage;
	CChars			szText;

	szPage.Init(IDE_INSPECTION_PAGE);
	cFileUtil.FullPath(&szPage);
	szText.Init("# ");
	szText.Append(pcInspection->GetName())->Append("\n\n*")->Append(GetTierName(eTier));
	if (eTier != pcInspection->GetTier())
	{
		szText.Append(" (built in: ")->Append(GetTierName(pcInspection->GetTier()))->Append(")");
	}
	szText.Append("*\n\n");
	szText.Append(pcInspection->GetFinds())->Append("\n\n**What to do:** ")->Append(pcInspection->GetDo())->Append("\n");
	SafeKill(mpcMarkdown);
	mpcMarkdown = NewMalloc<CMarkdownDocument>();
	mpcMarkdown->Init();
	cParser.Init(NULL, NULL);
	cParser.Parse(szText.Text(), szPage.Text(), mpcMarkdown);
	cParser.Kill();
	FindLinks(mpcMarkdown->GetRoot());
	mpView->SetDocument(CIDEMarkdownPreview::MakeRichDocument(mpcContent, mpcMarkdown));
	szText.Kill();
	szPage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The runs of a block, and of those in it, whose link can't be followed
// made plain text.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionReport::FindLinks(CMarkdownBlock* pcBlock)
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
bool CIDEInspectionReport::FindLink(size uiLink)
{
	SMarkdownLinkTarget*	psLink;
	SIDELocation			sLocation;
	CFileUtil				cFileUtil;

	if (!mbLinks)
	{
		return false;
	}
	psLink = mpcMarkdown->GetLink(uiLink);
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
void CIDEInspectionReport::LinkPressed(CRichView* pcView, const char* szTarget)
{
	SMarkdownLinkTarget*	psLink;

	psLink = GetLink(szTarget);
	if (psLink)
	{
		mpcContent->GetMarkdownPreviews()->FollowLink(psLink);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The report's link that szTarget, one of the view's targets, is the index
// of; NULL if it hasn't it.
//
//////////////////////////////////////////////////////////////////////////
SMarkdownLinkTarget* CIDEInspectionReport::GetLink(const char* szTarget)
{
	size	uiLink;

	uiLink = (size)atoi(szTarget);
	return (mpcMarkdown && (uiLink < mpcMarkdown->NumLinks())) ? mpcMarkdown->GetLink(uiLink) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The link menu opening: its item is dim on a link that is to no page of
// the website.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionReport::LinkMenuOpening(CMenuContainer* pcMenu)
{
	CChars	szAddress;

	szAddress.Init();
	pcMenu->GetItem(0)->SetEnabled(AppendAddress(mpView->GetMenuLink(), &szAddress));
	szAddress.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Open on Website: the page the link the menu was opened on is to, as it is
// published, in the program the system has for a web address, or the one
// HCP65_IDE_SYSTEM_OPEN names (the checks' stand-in).
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionReport::OpenOnWebsite(CMenuItem* pcItem)
{
	CChars	szAddress;
	CChars	szStatus;

	szAddress.Init();
	if (AppendAddress(mpView->GetMenuLink(), &szAddress))
	{
		szStatus.Init(OpenFileWithSystemProgram(szAddress.Text(), mpcContent->GetScript()->GetVariables()->szSystemOpen) ? "Opened " : "Couldn't open ");
		szStatus.Append(szAddress);
		szStatus.Append(" in the browser.");
		mpcContent->ShowStatus(szStatus.Text());
		szStatus.Kill();
	}
	szAddress.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where a link is on the website: the IDE's Docs folder is laid out as the
// site is, a page's address its path there without its extension.  False
// for a link to no page of it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEInspectionReport::AppendAddress(const char* szTarget, CChars* pszDest)
{
	SMarkdownLinkTarget*	psLink;
	CFileUtil				cFileUtil;
	CChars					szFolder;
	CChars					szPage;
	bool					bPage;

	psLink = GetLink(szTarget);
	if ((psLink == NULL) || (psLink->eKind != MLK_Page))
	{
		return false;
	}
	szFolder.Init(IDE_PAGES_FOLDER);
	cFileUtil.FullPath(&szFolder);
	szFolder.Append(FILE_SEPARATOR);
	bPage = psLink->szFile.StartsWith(szFolder.Text()) && psLink->szFile.EndsWith(IDE_PAGE_EXTENSION);
	if (bPage)
	{
		szPage.Init(psLink->szFile.Text() + szFolder.Length());
		szPage.RemoveFromEnd(strlen(IDE_PAGE_EXTENSION));
		szPage.Replace('\\', '/');
		if (StringCompare(FindPathFileName(szPage.Text()), IDE_INDEX_PAGE) == 0)
		{
			szPage.RemoveFromEnd(strlen(IDE_INDEX_PAGE));
		}
		else
		{
			szPage.Append('/');
		}
		pszDest->Append(IDE_WEBSITE)->Append(szPage);
		if (!psLink->szAnchor.Empty())
		{
			pszDest->Append('#')->Append(psLink->szAnchor);
		}
		szPage.Kill();
	}
	szFolder.Kill();
	return bPage;
}
