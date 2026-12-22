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
#include "IndexLib/MarkdownDocument.h"
#include "IndexLib/MarkdownParser.h"
#include "InspectionLib/Inspection.h"
#include "IDEContent.h"
#include "IDEInspectionReport.h"


#define IDE_INSPECTION_PAGE	"Docs/ide/analysis.md"	//The page the checks are listed on, whose links theirs are.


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
	SafeKill(mpcMarkdown);
}
Ptr<CRichView> CIDEInspectionReport::GetView(void) const { return mpView; }


//////////////////////////////////////////////////////////////////////////
//
// A check's report parsed as a page is, and its links found.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionReport::ShowCheck(CInspection* pcInspection)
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
	size	uiLink;

	uiLink = (size)atoi(szTarget);
	if (mpcMarkdown && (uiLink < mpcMarkdown->NumLinks()))
	{
		mpcContent->GetMarkdownPreviews()->FollowLink(mpcMarkdown->GetLink(uiLink));
	}
}
