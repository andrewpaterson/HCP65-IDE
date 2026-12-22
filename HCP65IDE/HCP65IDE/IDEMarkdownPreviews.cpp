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
#include "BaseLib/TextFile.h"
#include "BaseLib/XMLWriter.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/MarkupTag.h"
#include "StandardLib/ClassDefines.h"
#include "IndexLib/MarkdownParser.h"
#include "IDEContent.h"
#include "IDEMarkdownPreviews.h"


#define IDE_PREVIEW_LAYOUT_TAG	"PreviewLayout"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreviews::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mcLayouts.Init();
	mbReading = false;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreviews::Class(void)
{
	CIDEFeature::Class();
	U_Unknown(CMapStringInt, mcLayouts);
	U_Bool(mbReading);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreviews::Free(void)
{
	mcLayouts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The layouts, in the View menu with no keys, as IntelliJ IDEA's.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreviews::AddCommands(Ptr<CCommandSet> pCommands)
{
	Ptr<CCommand>	pCommand;

	pCommand = pCommands->Add("View.EditorOnly", "Editor Only", "", Ptr<CImageCel>(), this, &CIDEMarkdownPreviews::ShowEditorOnly);
	pCommand->SetEnabledCheck(this, &CIDEMarkdownPreviews::HasActivePreview);
	pCommand->SetCheckedCheck(this, &CIDEMarkdownPreviews::IsEditorOnly);
	pCommand = pCommands->Add("View.EditorAndPreview", "Editor and Preview", "", Ptr<CImageCel>(), this, &CIDEMarkdownPreviews::ShowEditorAndPreview);
	pCommand->SetEnabledCheck(this, &CIDEMarkdownPreviews::HasActivePreview);
	pCommand->SetCheckedCheck(this, &CIDEMarkdownPreviews::IsEditorAndPreview);
	pCommand = pCommands->Add("View.PreviewOnly", "Preview Only", "", Ptr<CImageCel>(), this, &CIDEMarkdownPreviews::ShowPreviewOnly);
	pCommand->SetEnabledCheck(this, &CIDEMarkdownPreviews::HasActivePreview);
	pCommand->SetCheckedCheck(this, &CIDEMarkdownPreviews::IsPreviewOnly);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreviews::AddViewItems(Ptr<CMenuContainer> pMenu)
{
	pMenu->AddSeparator();
	pMenu->AddItem(mpcContent->GetCommands()->Find("View.EditorOnly"));
	pMenu->AddItem(mpcContent->GetCommands()->Find("View.EditorAndPreview"));
	pMenu->AddItem(mpcContent->GetCommands()->Find("View.PreviewOnly"));
}


//////////////////////////////////////////////////////////////////////////
//
// A page's tab is given its preview, in the layout it was left in.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreviews::TabOpened(Ptr<CIDEEditorTab> pTab)
{
	Ptr<CIDEMarkdownPreview>	pPreview;

	if (!CWorkspaceIndex::IsPageFile(pTab->GetFileName()))
	{
		return;
	}
	pPreview = pTab->MakePreview(mpcContent, GetPageLayout(pTab->GetFileName()));
	pPreview->GetLayoutEvent()->Add(this, &CIDEMarkdownPreviews::LayoutChanged);
	pPreview->GetView()->GetLinkEvent()->Add(this, &CIDEMarkdownPreviews::LinkPressed);
}


//////////////////////////////////////////////////////////////////////////
//
// Its preview no longer follows its editor.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreviews::TabClosed(Ptr<CIDEEditorTab> pTab)
{
	Ptr<CIDEMarkdownPreview>	pPreview;

	pPreview = pTab->GetPreview();
	if (pPreview.IsNotNull())
	{
		pPreview->Detach();
		pPreview->GetLayoutEvent()->Remove(this);
		pPreview->GetView()->GetLinkEvent()->Remove(this);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The edits thread parsed the page in pTab's editor as it is now: its
// preview takes the page.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreviews::PageParsed(Ptr<CIDEEditorTab> pTab, SIDEEditedFile* psFile)
{
	Ptr<CIDEMarkdownPreview>	pPreview;

	pPreview = pTab->GetPreview();
	if (pPreview.IsNotNull() && (psFile->pcMarkdown != NULL))
	{
		pPreview->SetMarkdown(psFile->pcMarkdown, psFile->uiChanges);
		psFile->pcMarkdown = NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// At the start of the IDE's tick: each preview does what waited for it
// to be laid out.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreviews::Poll(void)
{
	Ptr<CIDEEditorTab>			pTab;
	Ptr<CIDEMarkdownPreview>	pPreview;
	size						i;

	for (i = 0; i < mpcContent->GetDocuments()->NumTabs(); i++)
	{
		pTab = mpcContent->GetDocuments()->GetTab(i);
		pPreview = pTab->GetPreview();
		if (pPreview.IsNotNull())
		{
			pPreview->Poll();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// 0 if a preview waits to be laid out, so the window ticks again once it
// is; -1 otherwise.
//
//////////////////////////////////////////////////////////////////////////
int64 CIDEMarkdownPreviews::GetWait(void)
{
	Ptr<CIDEEditorTab>			pTab;
	Ptr<CIDEMarkdownPreview>	pPreview;
	size						i;

	for (i = 0; i < mpcContent->GetDocuments()->NumTabs(); i++)
	{
		pTab = mpcContent->GetDocuments()->GetTab(i);
		pPreview = pTab->GetPreview();
		if (pPreview.IsNotNull() && pPreview->HasPending())
		{
			return 0;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// A preview's link was pressed: szTarget is its index among its page's
// links.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreviews::LinkPressed(CRichView* pcView, const char* szTarget)
{
	Ptr<CIDEEditorTab>			pTab;
	Ptr<CIDEMarkdownPreview>	pPreview;
	CMarkdownDocument*			pcMarkdown;
	SMarkdownLinkTarget*		psLink;
	int							iLink;

	pTab = FindViewTab(pcView);
	if (pTab.IsNull())
	{
		return;
	}
	pPreview = pTab->GetPreview();
	pcMarkdown = pPreview->GetMarkdown();
	iLink = atoi(szTarget);
	if ((pcMarkdown == NULL) || (iLink < 0) || ((size)iLink >= pcMarkdown->NumLinks()))
	{
		return;
	}

	psLink = pcMarkdown->GetLink((size)iLink);
	if (psLink->eKind == MLK_Anchor)
	{
		GoToAnchor(pPreview, psLink->szAnchor.Text());
	}
	else
	{
		FollowLink(psLink);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where a page's link goes, shown: the code a reference names, another
// page, or another website's address, which is shown and copied as the IDE
// opens no browser.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreviews::FollowLink(SMarkdownLinkTarget* psLink)
{
	CChars	szStatus;

	switch (psLink->eKind)
	{
	case MLK_Reference:
		GoToReference(psLink);
		break;
	case MLK_Page:
		OpenPage(psLink);
		break;
	default:
		mpcContent->GetWindow()->GetClipboard()->SetText(psLink->szTarget.Text());
		szStatus.Init(psLink->szTarget.Text());
		szStatus.Append(" (copied)");
		mpcContent->ShowStatus(szStatus.Text());
		szStatus.Kill();
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A reference to code: where what it names is declared (its file's first
// line for a file), as a jump Back returns from.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreviews::GoToReference(SMarkdownLinkTarget* psLink)
{
	SIDELocation	sLocation;
	CChars			szStatus;

	if ((psLink->eReference != MR_Link) || psLink->szFile.Empty())
	{
		szStatus.Init("[`");
		szStatus.Append(psLink->szTarget);
		szStatus.Append("`]: ");
		szStatus.Append(psLink->szMessage.Empty() ? "names nothing the index has." : psLink->szMessage.Text());
		mpcContent->ShowStatus(szStatus.Text());
		szStatus.Kill();
		return;
	}
	sLocation.Init(psLink->szFile.Text());
	sLocation.iLine = (psLink->iTargetLine > 0) ? psLink->iTargetLine - 1 : 0;
	mpcContent->GetDocuments()->OpenLocation(&sLocation);
	sLocation.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A link to another page (or file) of the site: it is opened in its own
// tab at its anchor's heading, its preview scrolled there too.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreviews::OpenPage(SMarkdownLinkTarget* psLink)
{
	SIDELocation				sLocation;
	CChars						szStatus;
	int32						iLine;
	Ptr<CIDEEditorTab>			pTab;

	if (!psLink->bFound || psLink->szFile.Empty())
	{
		szStatus.Init(psLink->szTarget.Text());
		szStatus.Append(": the link names no file.");
		mpcContent->ShowStatus(szStatus.Text());
		szStatus.Kill();
		return;
	}

	iLine = 0;
	if (!psLink->szAnchor.Empty() && CWorkspaceIndex::IsPageFile(psLink->szFile.Text()))
	{
		iLine = FindAnchorLine(psLink->szFile.Text(), psLink->szAnchor.Text());
		if (iLine < 0)
		{
			szStatus.Init(psLink->szTarget.Text());
			szStatus.Append(": the page has no such heading.");
			mpcContent->ShowStatus(szStatus.Text());
			szStatus.Kill();
			iLine = 0;
		}
	}
	sLocation.Init(psLink->szFile.Text());
	sLocation.iLine = iLine;
	if (mpcContent->GetDocuments()->OpenLocation(&sLocation))
	{
		pTab = mpcContent->GetDocuments()->FindTab(psLink->szFile.Text());
		if (pTab.IsNotNull() && pTab->GetPreview().IsNotNull())
		{
			pTab->GetPreview()->ScrollToLine(iLine);
		}
	}
	sLocation.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A link to a heading of the same page: the preview is scrolled to it
// (and its editor with it, if they scroll together).
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreviews::GoToAnchor(Ptr<CIDEMarkdownPreview> pPreview, const char* szAnchor)
{
	CMarkdownBlock*	pcHeading;
	CChars			szStatus;

	pcHeading = pPreview->GetMarkdown()->FindHeading(szAnchor);
	if (pcHeading == NULL)
	{
		szStatus.Init("#");
		szStatus.Append(szAnchor);
		szStatus.Append(": the page has no such heading.");
		mpcContent->ShowStatus(szStatus.Text());
		szStatus.Kill();
		return;
	}
	pPreview->ScrollToLine(pcHeading->miFirstLine);
}


//////////////////////////////////////////////////////////////////////////
//
// The line of a page's heading whose anchor is szAnchor, from its open
// tab's preview if it has one parsed, else from its file.  -1 if it has
// none.
//
//////////////////////////////////////////////////////////////////////////
int32 CIDEMarkdownPreviews::FindAnchorLine(const char* szFileName, const char* szAnchor)
{
	Ptr<CIDEEditorTab>	pTab;
	CMarkdownDocument*	pcMarkdown;
	CMarkdownDocument	cDocument;
	CMarkdownParser		cParser;
	CMarkdownBlock*		pcHeading;
	CTextFile			cFile;
	int32				iLine;

	pTab = mpcContent->GetDocuments()->FindTab(szFileName);
	pcMarkdown = (pTab.IsNotNull() && pTab->GetPreview().IsNotNull()) ? pTab->GetPreview()->GetMarkdown() : NULL;
	if (pcMarkdown != NULL)
	{
		pcHeading = pcMarkdown->FindHeading(szAnchor);
		return pcHeading ? pcHeading->miFirstLine : -1;
	}

	iLine = -1;
	cFile.Init();
	if (cFile.Read(szFileName))
	{
		cDocument.Init();
		cParser.Init(mpcContent->GetCodeModel()->GetDocsSiteMap(), NULL);
		cParser.Parse(cFile.Text(), szFileName, &cDocument);
		cParser.Kill();
		pcHeading = cDocument.FindHeading(szAnchor);
		iLine = pcHeading ? pcHeading->miFirstLine : -1;
		cDocument.Kill();
	}
	cFile.Kill();
	return iLine;
}


//////////////////////////////////////////////////////////////////////////
//
// A preview's layout was changed: its page keeps it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreviews::LayoutChanged(CIDEMarkdownPreview* pcPreview)
{
	Ptr<CIDEEditorTab>	pTab;

	if (mbReading)
	{
		return;
	}
	pTab = FindPreviewTab(pcPreview);
	if (pTab.IsNull())
	{
		return;
	}
	if (pcPreview->GetLayout() == IDE_PREVIEW_LAYOUT_DEFAULT)
	{
		mcLayouts.Remove(pTab->GetFileName());
	}
	else
	{
		mcLayouts.Put(pTab->GetFileName(), (int32)pcPreview->GetLayout());
	}
	mpcContent->GetUserFile()->Changed();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EIDEPreviewLayout CIDEMarkdownPreviews::GetPageLayout(const char* szFileName)
{
	int32	iLayout;

	iLayout = mcLayouts.Get(szFileName, (int32)IDE_PREVIEW_LAYOUT_DEFAULT);
	return ((iLayout >= 0) && (iLayout < IPL_Count)) ? (EIDEPreviewLayout)iLayout : IDE_PREVIEW_LAYOUT_DEFAULT;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CIDEEditorTab> CIDEMarkdownPreviews::FindViewTab(CRichView* pcView)
{
	Ptr<CIDEEditorTab>	pTab;
	size				i;

	for (i = 0; i < mpcContent->GetDocuments()->NumTabs(); i++)
	{
		pTab = mpcContent->GetDocuments()->GetTab(i);
		if (pTab->GetPreview().IsNotNull() && (&pTab->GetPreview()->GetView() == pcView))
		{
			return pTab;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CIDEEditorTab> CIDEMarkdownPreviews::FindPreviewTab(CIDEMarkdownPreview* pcPreview)
{
	Ptr<CIDEEditorTab>	pTab;
	size				i;

	for (i = 0; i < mpcContent->GetDocuments()->NumTabs(); i++)
	{
		pTab = mpcContent->GetDocuments()->GetTab(i);
		if (&pTab->GetPreview() == pcPreview)
		{
			return pTab;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The active tab's preview, NULL if it isn't a page's.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CIDEMarkdownPreview> CIDEMarkdownPreviews::GetActivePreview(void)
{
	Ptr<CIDEEditorTab>	pTab;

	pTab = mpcContent->GetDocuments()->GetActiveTab();
	return pTab.IsNotNull() ? pTab->GetPreview() : Ptr<CIDEMarkdownPreview>();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreviews::SetActiveLayout(EIDEPreviewLayout eLayout)
{
	Ptr<CIDEMarkdownPreview>	pPreview;

	pPreview = GetActivePreview();
	if (pPreview.IsNotNull())
	{
		pPreview->SetLayout(eLayout);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// <PreviewLayout File="..." Layout="PreviewOnly"/> for each page not in
// the default layout.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreviews::WriteUser(CXMLWriter* pcWriter)
{
	SMapIterator	sIterator;
	char*			szFile;
	int32*			piLayout;
	bool			bMore;

	bMore = mcLayouts.StartIteration(&sIterator, (void**)&szFile, NULL, (void**)&piLayout, NULL);
	while (bMore)
	{
		pcWriter->Begin(IDE_PREVIEW_LAYOUT_TAG);
		pcWriter->Attribute("File", szFile);
		pcWriter->Attribute("Layout", CIDEMarkdownPreview::GetLayoutName((EIDEPreviewLayout)*piLayout));
		pcWriter->End();
		bMore = mcLayouts.Iterate(&sIterator, (void**)&szFile, NULL, (void**)&piLayout, NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The pages' layouts, and the open pages' tabs shown in them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreviews::ReadUser(CMarkupTag* pcRoot)
{
	CMarkupTag*					pcTag;
	STagIterator				sIterator;
	char*						szFile;
	EIDEPreviewLayout			eLayout;
	Ptr<CIDEEditorTab>			pTab;
	CChars						szPath;
	CFileUtil					cFileUtil;
	size						i;

	mcLayouts.Kill();
	mcLayouts.Init();
	for (pcTag = pcRoot ? pcRoot->GetTag(&sIterator) : NULL; pcTag; pcTag = pcRoot->GetNextTag(&sIterator))
	{
		if (StringCompare(pcTag->GetName(), IDE_PREVIEW_LAYOUT_TAG) != 0)
		{
			continue;
		}
		szFile = pcTag->GetStringAttribute("File");
		eLayout = CIDEMarkdownPreview::FindLayout(pcTag->GetStringAttribute("Layout"));
		if (szFile && (eLayout != IPL_Count) && (eLayout != IDE_PREVIEW_LAYOUT_DEFAULT))
		{
			//A file written elsewhere, or by hand, may separate its folders otherwise than the open files are.
			szPath.Init(szFile);
			cFileUtil.FixSeparators(&szPath);
			mcLayouts.Put(szPath.Text(), (int32)eLayout);
			szPath.Kill();
		}
	}

	mbReading = true;
	for (i = 0; i < mpcContent->GetDocuments()->NumTabs(); i++)
	{
		pTab = mpcContent->GetDocuments()->GetTab(i);
		if (pTab->GetPreview().IsNotNull())
		{
			pTab->GetPreview()->SetLayout(GetPageLayout(pTab->GetFileName()));
		}
	}
	mbReading = false;
}


bool CIDEMarkdownPreviews::HasActivePreview(void) { return GetActivePreview().IsNotNull(); }
void CIDEMarkdownPreviews::ShowEditorOnly(void) { SetActiveLayout(IPL_EditorOnly); }
void CIDEMarkdownPreviews::ShowEditorAndPreview(void) { SetActiveLayout(IPL_EditorAndPreview); }
void CIDEMarkdownPreviews::ShowPreviewOnly(void) { SetActiveLayout(IPL_PreviewOnly); }
bool CIDEMarkdownPreviews::IsEditorOnly(void) { return HasActivePreview() && GetActivePreview()->IsEditorOnly(); }
bool CIDEMarkdownPreviews::IsEditorAndPreview(void) { return HasActivePreview() && GetActivePreview()->IsEditorAndPreview(); }
bool CIDEMarkdownPreviews::IsPreviewOnly(void) { return HasActivePreview() && GetActivePreview()->IsPreviewOnly(); }
