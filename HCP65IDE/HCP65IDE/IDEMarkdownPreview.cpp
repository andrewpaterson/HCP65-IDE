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
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/PointerFunctions.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/ClassDefines.h"
#include "IndexLib/MarkdownHighlighter.h"
#include "IndexLib/MermaidFlowchart.h"
#include "IndexLib/PageDiagrams.h"
#include "IDEContent.h"
#include "IDEMarkdownPreview.h"


//The layouts' names in the per-user file.
static const char* gaszPreviewLayoutNames[IPL_Count] =
{
	"EditorOnly",
	"EditorAndPreview",
	"PreviewOnly",
};


//////////////////////////////////////////////////////////////////////////
//
// The preview of the page in pEditor (a tab's), its view pEditorView
// (pEditorPane scrolled, and what is over it) moved into the split.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreview::Init(CIDEContent* pcContent, Ptr<CTextArea> pEditor, Ptr<CScrollPane> pEditorPane, Ptr<CComponent> pEditorView, EIDEPreviewLayout eLayout)
{
	Ptr<CWindow>		pWindow;
	Ptr<CWindowTheme>	pTheme;
	Ptr<CCommand>		pCommand;

	PreInit();

	mpcContent = pcContent;
	mpEditor = pEditor;
	mpEditorPane = pEditorPane;
	mpEditorView = pEditorView;
	mpcMarkdown = NULL;
	muiChanges = 0;
	meLayout = eLayout;
	mbExpectEditor = false;
	msExpectEditor.Init(0, 0);
	mbExpectView = false;
	msExpectView.Init(0, 0);
	miPendingLine = -1;
	mbPendingFollow = false;
	mbPendingCaret = false;
	mcLayoutChanged.Init();

	pWindow = pcContent->GetWindow();
	pTheme = pcContent->GetTheme();
	OTMallocHeld<CRichView>(mpView, pWindow, pTheme, pcContent->GetPreviewFamily(), pcContent->GetCodeFamily());
	mpView->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpView->SetDiagramFonts(pcContent->GetDiagramFonts());
	OTMallocHeld<CSplitContainer>(mpSplit, pWindow, pTheme, true);
	mpSplit->SetAlignment(CSH_Stretch, CSV_Stretch);

	//The three layouts' buttons, at the right of the bar.
	OTMallocHeld<CCommandSet>(mpCommands);
	OTMallocHeld<CToolbar>(mpToolbar, pWindow, pTheme, false);
	mpToolbar->SetAlignment(CSH_Stretch, CSV_Center);
	mpToolbar->AddStretch();
	pCommand = mpCommands->Add("Preview.EditorOnly", "Editor Only", "", pcContent->GetToolIcon(ITI_EditorOnly), this, &CIDEMarkdownPreview::ShowEditorOnly);
	pCommand->SetCheckedCheck(this, &CIDEMarkdownPreview::IsEditorOnly);
	mpToolbar->AddCommand(pCommand, pcContent->GetToolIcon(ITI_EditorOnly, true));
	pCommand = mpCommands->Add("Preview.EditorAndPreview", "Editor and Preview", "", pcContent->GetToolIcon(ITI_EditorAndPreview), this, &CIDEMarkdownPreview::ShowEditorAndPreview);
	pCommand->SetCheckedCheck(this, &CIDEMarkdownPreview::IsEditorAndPreview);
	mpToolbar->AddCommand(pCommand, pcContent->GetToolIcon(ITI_EditorAndPreview, true));
	pCommand = mpCommands->Add("Preview.PreviewOnly", "Preview Only", "", pcContent->GetToolIcon(ITI_PreviewOnly), this, &CIDEMarkdownPreview::ShowPreviewOnly);
	pCommand->SetCheckedCheck(this, &CIDEMarkdownPreview::IsPreviewOnly);
	mpToolbar->AddCommand(pCommand, pcContent->GetToolIcon(ITI_PreviewOnly, true));

	OTMallocHeld<CGridContainer>(mpHolder, pWindow);
	mpHolder->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpHolder->AddComponent(mpToolbar, 0, 0, 1, 1, 1, 0);
	mpHolder->AddComponent(mpSplit, 0, 1, 1, 1, 1, 1);

	mpEditorPane->GetScrollEvent()->Add(this, &CIDEMarkdownPreview::EditorScrolled);
	mpView->GetScrollPane()->GetScrollEvent()->Add(this, &CIDEMarkdownPreview::ViewScrolled);
	PlaceComponents();
	mpToolbar->Refresh();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreview::Class(void)
{
	Transient();  //The UI is built by code: never saved.
	U_Pointer(mpcContent);
	M_Pointer(mpEditor);
	M_Pointer(mpEditorPane);
	M_Pointer(mpEditorView);
	M_Pointer(mpHolder);
	M_Pointer(mpCommands);
	M_Pointer(mpToolbar);
	M_Pointer(mpSplit);
	M_Pointer(mpView);
	U_Pointer(mpcMarkdown);
	U_Size(muiChanges);
	U_Enum(meLayout);
	U_Bool(mbExpectEditor);
	U_Unknown(SInt32Vec2, msExpectEditor);
	U_Bool(mbExpectView);
	U_Unknown(SInt32Vec2, msExpectView);
	U_Int32(miPendingLine);
	U_Bool(mbPendingFollow);
	U_Bool(mbPendingCaret);
	U_Unknown(CComponentEvent<CIDEMarkdownPreview>, mcLayoutChanged);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreview::Free(void)
{
	Detach();
	mcLayoutChanged.Kill();
	SafeKill(mpcMarkdown);
}


//////////////////////////////////////////////////////////////////////////
//
// The editor's pane, the tab's, isn't followed any more: the tab is
// closing.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreview::Detach(void)
{
	if (mpEditorPane.IsNotNull())
	{
		mpEditorPane->GetScrollEvent()->Remove(this);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The split shows the layout: the editor first with the preview beside
// it or hidden, or the preview alone.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreview::PlaceComponents(void)
{
	if (meLayout == IPL_PreviewOnly)
	{
		mpSplit->SetComponents(mpView, mpEditorView);
		mpSplit->SetSecondShown(false);
	}
	else
	{
		mpSplit->SetComponents(mpEditorView, mpView);
		mpSplit->SetSecondShown(meLayout == IPL_EditorAndPreview);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A preview shown again starts at the editor's top line.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreview::SetLayout(EIDEPreviewLayout eLayout)
{
	bool	bWasShown;

	if ((eLayout == meLayout) || (eLayout >= IPL_Count))
	{
		return;
	}
	bWasShown = IsPreviewShown();
	meLayout = eLayout;
	PlaceComponents();
	if (!bWasShown && IsPreviewShown())
	{
		miPendingLine = mpEditorPane->GetScrollPosition().y / GetEditorLineHeight();
		mbPendingFollow = false;
	}
	mpToolbar->Refresh();
	mcLayoutChanged.Call(this);
}


//////////////////////////////////////////////////////////////////////////
//
// The page parsed at the editor's change count uiChanges (taken: it is
// freed with the preview) shown.  After an edit the caret's line is kept
// in view; the first time, the preview starts at the editor's top line.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreview::SetMarkdown(CMarkdownDocument* pcDocument, size uiChanges)
{
	bool	bFirst;

	bFirst = mpcMarkdown == NULL;
	if (!bFirst && (uiChanges != muiChanges))
	{
		mbPendingCaret = true;
	}
	SafeKill(mpcMarkdown);
	mpcMarkdown = pcDocument;
	muiChanges = uiChanges;
	mpView->SetDocument(MakeRichDocument(mpcContent, pcDocument));
	if (bFirst && (miPendingLine < 0))
	{
		miPendingLine = mpEditorPane->GetScrollPosition().y / GetEditorLineHeight();
		mbPendingFollow = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The preview is scrolled to put the source line at its top, once it is
// laid out (Poll), as a link to it does: the editor follows, if they
// scroll together.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreview::ScrollToLine(int32 iLine)
{
	miPendingLine = iLine;
	mbPendingFollow = true;
}


//////////////////////////////////////////////////////////////////////////
//
// What waited for the preview to be laid out is done: called at the
// start of the IDE's tick, the window was laid out since the last.  It
// waits on while the page hasn't been parsed or the preview is hidden.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreview::Poll(void)
{
	Ptr<CScrollPane>	pPane;
	int32				y;
	int32				iMaximum;

	if (!HasPending())
	{
		return;
	}

	if (miPendingLine >= 0)
	{
		pPane = mpView->GetScrollPane();
		y = mpView->FindLineY(miPendingLine);
		iMaximum = pPane->GetMaximumScrollPosition().y;
		y = (y > iMaximum) ? iMaximum : ((y < 0) ? 0 : y);
		miPendingLine = -1;
		if (y != pPane->GetScrollPosition().y)
		{
			mbExpectView = !mbPendingFollow;
			msExpectView.Init(pPane->GetScrollPosition().x, y);
			pPane->SetScrollPosition(pPane->GetScrollPosition().x, y);
		}
	}
	if (mbPendingCaret)
	{
		mbPendingCaret = false;
		ShowCaretLine();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Something waits to be done once the preview is laid out (Poll), and
// can be: the page has been parsed and the preview is shown.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMarkdownPreview::HasPending(void) const
{
	return ((miPendingLine >= 0) || mbPendingCaret) && (mpcMarkdown != NULL) && IsPreviewShown();
}


//////////////////////////////////////////////////////////////////////////
//
// The preview is scrolled as little as puts the caret's line in view.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreview::ShowCaretLine(void)
{
	Ptr<CScrollPane>	pPane;
	int32				iLine;
	int32				iTop;
	int32				iBottom;
	int32				iHeight;
	int32				y;
	int32				iMaximum;

	pPane = mpView->GetScrollPane();
	iLine = (int32)mpEditor->FindLine(mpEditor->GetCaretPosition());
	iTop = mpView->FindLineY(iLine);
	iBottom = mpView->FindLineY(iLine + 1);
	if (iBottom < iTop)
	{
		iBottom = iTop;
	}
	iHeight = pPane->GetActualSize().y;
	y = pPane->GetScrollPosition().y;
	if (iTop < y)
	{
		y = iTop;
	}
	else if (iBottom > y + iHeight)
	{
		y = iBottom - iHeight;
		y = (y > iTop) ? iTop : y;
	}
	else
	{
		return;
	}
	iMaximum = pPane->GetMaximumScrollPosition().y;
	y = (y > iMaximum) ? iMaximum : ((y < 0) ? 0 : y);
	mbExpectView = true;
	msExpectView.Init(pPane->GetScrollPosition().x, y);
	pPane->SetScrollPosition(pPane->GetScrollPosition().x, y);
}


//////////////////////////////////////////////////////////////////////////
//
// The editor's scroll event: the preview is scrolled to the same source
// line, by the editor's top line and how far into it the top is, unless
// this is the scroll the preview gave it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreview::EditorScrolled(CScrollPane* pcPane)
{
	SInt32Vec2			sPosition;
	Ptr<CScrollPane>	pPane;
	int32				iLineHeight;
	int32				iLine;
	int32				iTop;
	int32				iNext;
	int32				y;
	int32				iMaximum;

	sPosition = mpEditorPane->GetScrollPosition();
	if (mbExpectEditor)
	{
		mbExpectEditor = false;
		if ((sPosition.x == msExpectEditor.x) && (sPosition.y == msExpectEditor.y))
		{
			return;
		}
	}
	if ((meLayout != IPL_EditorAndPreview) || (mpcMarkdown == NULL) || !IsScrollSync())
	{
		return;
	}

	iLineHeight = GetEditorLineHeight();
	iLine = sPosition.y / iLineHeight;
	iTop = mpView->FindLineY(iLine);
	iNext = mpView->FindLineY(iLine + 1);
	y = iTop + (int32)(((int64)(iNext - iTop) * (sPosition.y - iLine * iLineHeight)) / iLineHeight);

	pPane = mpView->GetScrollPane();
	iMaximum = pPane->GetMaximumScrollPosition().y;
	y = (y > iMaximum) ? iMaximum : ((y < 0) ? 0 : y);
	if (y != pPane->GetScrollPosition().y)
	{
		mbExpectView = true;
		msExpectView.Init(pPane->GetScrollPosition().x, y);
		pPane->SetScrollPosition(pPane->GetScrollPosition().x, y);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The preview's scroll event: the editor is scrolled to the source line
// at the preview's top, unless this is the scroll the editor gave it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreview::ViewScrolled(CScrollPane* pcPane)
{
	SInt32Vec2	sPosition;
	int32		iLine;
	int32		iTop;
	int32		iNext;
	int32		iLineHeight;
	int32		y;
	int32		iMaximum;

	sPosition = mpView->GetScrollPane()->GetScrollPosition();
	if (mbExpectView)
	{
		mbExpectView = false;
		if ((sPosition.x == msExpectView.x) && (sPosition.y == msExpectView.y))
		{
			return;
		}
	}
	if ((meLayout != IPL_EditorAndPreview) || (mpcMarkdown == NULL) || !IsScrollSync())
	{
		return;
	}

	iLine = mpView->FindLineAtY(sPosition.y);
	if (iLine < 0)
	{
		return;
	}
	iTop = mpView->FindLineY(iLine);
	iNext = mpView->FindLineY(iLine + 1);
	iLineHeight = GetEditorLineHeight();
	y = iLine * iLineHeight;
	if ((iNext > iTop) && (sPosition.y > iTop))
	{
		y += (int32)(((int64)iLineHeight * (sPosition.y - iTop)) / (iNext - iTop));
	}

	iMaximum = mpEditorPane->GetMaximumScrollPosition().y;
	y = (y > iMaximum) ? iMaximum : ((y < 0) ? 0 : y);
	if (y != mpEditorPane->GetScrollPosition().y)
	{
		mbExpectEditor = true;
		msExpectEditor.Init(mpEditorPane->GetScrollPosition().x, y);
		mpEditorPane->SetScrollPosition(mpEditorPane->GetScrollPosition().x, y);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMarkdownPreview::IsScrollSync(void)
{
	return mpcContent->GetEditorSettings()->IsPreviewScrollSync();
}


//////////////////////////////////////////////////////////////////////////
//
// The code isn't wrapped: every line is the font's height.
//
//////////////////////////////////////////////////////////////////////////
int32 CIDEMarkdownPreview::GetEditorLineHeight(void)
{
	int32	iHeight;

	iHeight = mpEditor->GetFont()->GetLineHeight();
	return (iHeight > 0) ? iHeight : 1;
}


//////////////////////////////////////////////////////////////////////////
//
// The rich view's document of a parsed page: a block for each of its
// blocks, and its links in the same order, each link's target its index.
//
//////////////////////////////////////////////////////////////////////////
CRichDocument* CIDEMarkdownPreview::MakeRichDocument(CIDEContent* pcContent, CMarkdownDocument* pcMarkdown)
{
	CRichDocument*	pcDocument;
	CChars			szTarget;
	size			i;

	pcDocument = NewMalloc<CRichDocument>();
	pcDocument->Init();
	szTarget.Init();
	for (i = 0; i < pcMarkdown->NumLinks(); i++)
	{
		szTarget.Clear();
		szTarget.Append((int)i);
		pcDocument->AddLink(szTarget.Text());
	}
	szTarget.Kill();
	AddChildren(pcContent, pcMarkdown, pcMarkdown->GetRoot(), pcDocument->GetRoot());
	return pcDocument;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreview::AddChildren(CIDEContent* pcContent, CMarkdownDocument* pcMarkdown, CMarkdownBlock* pcBlock, CRichBlock* pcDest)
{
	size	i;

	for (i = 0; i < pcBlock->NumChildren(); i++)
	{
		AddBlock(pcContent, pcMarkdown, pcBlock->GetChild(i), pcDest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A page's block as the rich view's.  An admonition with no title has
// its type's, capitalised, as MkDocs gives it.  Raw HTML is shown as its
// source.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreview::AddBlock(CIDEContent* pcContent, CMarkdownDocument* pcMarkdown, CMarkdownBlock* pcBlock, CRichBlock* pcParent)
{
	CRichBlock*	pcDest;

	pcDest = NULL;
	switch (pcBlock->meKind)
	{
	case MBK_Document:
		AddChildren(pcContent, pcMarkdown, pcBlock, pcParent);
		return;
	case MBK_Heading:
		pcDest = pcParent->AddChild(RBK_Heading, pcBlock->miFirstLine, pcBlock->miLastLine);
		pcDest->iLevel = pcBlock->miLevel;
		AddRuns(pcContent, pcMarkdown, pcBlock, pcDest);
		return;
	case MBK_Paragraph:
		pcDest = pcParent->AddChild(RBK_Paragraph, pcBlock->miFirstLine, pcBlock->miLastLine);
		AddRuns(pcContent, pcMarkdown, pcBlock, pcDest);
		return;
	case MBK_BulletList:
	case MBK_OrderedList:
		pcDest = pcParent->AddChild(RBK_List, pcBlock->miFirstLine, pcBlock->miLastLine);
		pcDest->iLevel = (pcBlock->meKind == MBK_OrderedList) ? pcBlock->miStart : 0;
		break;
	case MBK_ListItem:
		pcDest = pcParent->AddChild(RBK_ListItem, pcBlock->miFirstLine, pcBlock->miLastLine);
		break;
	case MBK_Table:
	case MBK_HtmlTable:
		pcDest = pcParent->AddChild(RBK_Table, pcBlock->miFirstLine, pcBlock->miLastLine);
		break;
	case MBK_TableRow:
		pcDest = pcParent->AddChild(RBK_TableRow, pcBlock->miFirstLine, pcBlock->miLastLine);
		pcDest->bHeader = pcBlock->mbHeader;
		break;
	case MBK_TableCell:
		pcDest = pcParent->AddChild(RBK_TableCell, pcBlock->miFirstLine, pcBlock->miLastLine);
		pcDest->iLevel = pcBlock->miColumnSpan;
		pcDest->bHeader = pcBlock->mbHeader;
		AddRuns(pcContent, pcMarkdown, pcBlock, pcDest);
		return;
	case MBK_Code:
		if (pcBlock->mpcFlowchart != NULL)
		{
			AddDiagram(pcBlock, pcParent);
		}
		else if (pcBlock->mpcClassDiagram != NULL)
		{
			AddClassDiagram(pcMarkdown, pcBlock, pcParent);
		}
		else
		{
			AddCode(pcBlock, pcParent);
		}
		return;
	case MBK_Html:
		AddCode(pcBlock, pcParent);
		return;
	case MBK_Quote:
		pcDest = pcParent->AddChild(RBK_Quote, pcBlock->miFirstLine, pcBlock->miLastLine);
		break;
	case MBK_Admonition:
	case MBK_Collapsible:
		pcDest = pcParent->AddChild((pcBlock->meKind == MBK_Admonition) ? RBK_Box : RBK_Collapsible, pcBlock->miFirstLine, pcBlock->miLastLine);
		pcDest->bOpen = pcBlock->mbOpen;
		pcDest->szKind.Set(pcBlock->mszType);
		if (!pcBlock->mszTitle.Empty())
		{
			pcDest->szTitle.Set(pcBlock->mszTitle);
		}
		else
		{
			pcDest->szTitle.Set(pcBlock->mszType);
			if (!pcDest->szTitle.Empty())
			{
				pcDest->szTitle.SetChar(0, ToUpper(pcDest->szTitle.GetChar(0)));
			}
		}
		break;
	case MBK_Image:
		pcDest = pcParent->AddChild(RBK_Image, pcBlock->miFirstLine, pcBlock->miLastLine);
		pcDest->szTitle.Set(pcBlock->mszFile);
		if (!pcBlock->mszAlt.Empty())
		{
			pcDest->AddText(pcBlock->mszAlt.Text());
		}
		return;
	case MBK_Rule:
		pcParent->AddChild(RBK_Rule, pcBlock->miFirstLine, pcBlock->miLastLine);
		return;
	}
	if (pcDest != NULL)
	{
		AddChildren(pcContent, pcMarkdown, pcBlock, pcDest);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A block's runs as the rich block's.  A reference to code is in the
// colour of what it names, as the editor colours it, or the error colour
// if it names nothing; a page link that names no file is in that colour
// too, when the workspace has the website's map of its pages.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreview::AddRuns(CIDEContent* pcContent, CMarkdownDocument* pcMarkdown, CMarkdownBlock* pcBlock, CRichBlock* pcDest)
{
	size					i;
	SMarkdownRun*			psRun;
	SRichRun*				psRich;
	SMarkdownLinkTarget*	psLink;
	uint8					uiStyle;
	bool					bSite;

	//Without the website's map a link to a page elsewhere in it can't be found: it isn't shown as an error.
	bSite = pcContent->GetCodeModel()->GetDocsSiteMap() != NULL;
	for (i = 0; i < pcBlock->NumRuns(); i++)
	{
		psRun = pcBlock->GetRun(i);
		uiStyle = 0;
		uiStyle |= (psRun->iStyle & MTS_Bold) ? RRS_Bold : 0;
		uiStyle |= (psRun->iStyle & MTS_Italic) ? RRS_Italic : 0;
		uiStyle |= (psRun->iStyle & MTS_Code) ? RRS_Code : 0;
		uiStyle |= (psRun->iStyle & MTS_Superscript) ? RRS_Superscript : 0;
		if (psRun->eKind == MRK_LineBreak)
		{
			psRich = pcDest->AddText("\n", 1, uiStyle, psRun->iLink);
		}
		else if (psRun->szText.Length() > 0)
		{
			psRich = pcDest->AddText(psRun->szText.Text(), psRun->szText.Length(), uiStyle, psRun->iLink);
		}
		else
		{
			continue;
		}

		if (psRun->iLink < 0)
		{
			continue;
		}
		psLink = pcMarkdown->GetLink((size)psRun->iLink);
		if ((psLink->eKind == MLK_Reference) && (psLink->eReference == MR_Link))
		{
			psRich->bColour = true;
			psRich->sColour = GetHighlightColour(CMarkdownHighlighter::GetSymbolHighlight(psLink->iSymbolKind));
		}
		else if (((psLink->eKind == MLK_Reference) && (psLink->eReference == MR_Error)) || ((psLink->eKind == MLK_Page) && !psLink->bFound && bSite))
		{
			psRich->bColour = true;
			psRich->sColour = pcContent->GetTheme()->GetColour(TC_Failure);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A code block (or raw HTML) as its lines, its language its title: C++
// coloured as the editor colours a ```cpp block, the others plain (the
// IDE doesn't colour assembly).
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreview::AddCode(CMarkdownBlock* pcBlock, CRichBlock* pcParent)
{
	CRichBlock*	pcDest;
	size		i;

	pcDest = pcParent->AddChild(RBK_Code, pcBlock->miFirstLine, pcBlock->miLastLine);
	pcDest->szTitle.Set(pcBlock->mszLanguage);
	for (i = 0; i < pcBlock->maszLines.NumElements(); i++)
	{
		if (i > 0)
		{
			pcDest->szText.Append('\n');
		}
		pcDest->szText.Append(pcBlock->maszLines.Get(i));
	}
	if ((pcBlock->meKind == MBK_Code) && CMarkdownHighlighter::IsCppFence(pcBlock->mszLanguage.Text(), (int)pcBlock->mszLanguage.Length()))
	{
		ColourCpp(pcDest, &pcBlock->maszLines);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The code's lines highlighted as C++ (CMarkdownHighlighter's, lexically:
// comments, strings, characters, numbers and keywords) in the editor's
// colours.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreview::ColourCpp(CRichBlock* pcCode, CArrayChars* paszLines)
{
	CArrayHighlights	acHighlights;
	CArrayInt			aiStarts;
	SCPPHighlight*		psHighlight;
	CChars*				pszLine;
	bool				bComment;
	size				uiStart;
	size				i;

	acHighlights.Init();
	aiStarts.Init();
	bComment = false;
	uiStart = 0;
	for (i = 0; i < paszLines->NumElements(); i++)
	{
		pszLine = paszLines->Get(i);
		aiStarts.Add((int)uiStart);
		CMarkdownHighlighter::HighlightCppLine((int)i, pszLine->Text(), (int)pszLine->Length(), &bComment, &acHighlights);
		uiStart += pszLine->Length() + 1;
	}
	for (i = 0; i < acHighlights.NumElements(); i++)
	{
		psHighlight = acHighlights.Get(i);
		if ((psHighlight->iLine >= 0) && ((size)psHighlight->iLine < aiStarts.NumElements()) && (psHighlight->iLength > 0))
		{
			pcCode->AddColour((size)aiStarts.GetValue(psHighlight->iLine) + (size)psHighlight->iColumn, (size)psHighlight->iLength, GetHighlightColour((ECPPHighlight)psHighlight->uiKind));
		}
	}
	aiStarts.Kill();
	acHighlights.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A mermaid diagram's direction as a layout's.
//
//////////////////////////////////////////////////////////////////////////
static EGraphDirection GetIDEPreviewDirection(EMermaidDirection eDirection)
{
	static const EGraphDirection	aeDirections[] = { GD_TopToBottom, GD_BottomToTop, GD_LeftToRight, GD_RightToLeft };

	return aeDirections[eDirection];
}


//////////////////////////////////////////////////////////////////////////
//
// A mermaid flowchart as a diagram: its nodes, its edges and its
// direction.  Its source is its text.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreview::AddDiagram(CMarkdownBlock* pcBlock, CRichBlock* pcParent)
{
	CRichBlock*			pcDest;
	CMermaidFlowchart*	pcChart;
	SMermaidNode*		psNode;
	SMermaidEdge*		psEdge;
	size				i;

	pcChart = pcBlock->mpcFlowchart;
	pcDest = AddDiagramBlock(pcBlock, pcParent, pcChart->GetDirection());
	for (i = 0; i < pcChart->NumNodes(); i++)
	{
		psNode = pcChart->GetNode(i);
		pcDest->AddNode(psNode->szId.Text(), psNode->szLabel.Text());
	}
	for (i = 0; i < pcChart->NumEdges(); i++)
	{
		psEdge = pcChart->GetEdge(i);
		pcDest->AddEdge((int32)psEdge->uiFrom, (int32)psEdge->uiTo);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A mermaid block's diagram child of pcParent: its lines, its source text
// (shown when it can't be drawn) and its direction.
//
//////////////////////////////////////////////////////////////////////////
CRichBlock* CIDEMarkdownPreview::AddDiagramBlock(CMarkdownBlock* pcBlock, CRichBlock* pcParent, EMermaidDirection eDirection)
{
	CRichBlock*	pcDest;
	size		i;

	pcDest = pcParent->AddChild(RBK_Diagram, pcBlock->miFirstLine, pcBlock->miLastLine);
	pcDest->szTitle.Set(pcBlock->mszLanguage);
	for (i = 0; i < pcBlock->maszLines.NumElements(); i++)
	{
		if (i > 0)
		{
			pcDest->szText.Append('\n');
		}
		pcDest->szText.Append(pcBlock->maszLines.Get(i));
	}
	pcDest->eDirection = GetIDEPreviewDirection(eDirection);
	return pcDest;
}


//////////////////////////////////////////////////////////////////////////
//
// A mermaid class diagram as a diagram the website's pages draw
// (CPageDiagrams::MakeClassDiagram), bases above, around the same class
// (CPageDiagrams::FindSubject).  Its source is its text.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMarkdownPreview::AddClassDiagram(CMarkdownDocument* pcMarkdown, CMarkdownBlock* pcBlock, CRichBlock* pcParent)
{
	CRichBlock*	pcDest;
	CChars		szSubject;

	pcDest = AddDiagramBlock(pcBlock, pcParent, pcBlock->mpcClassDiagram->GetDirection());
	szSubject.Init();
	CPageDiagrams::FindSubject(pcMarkdown, pcBlock, &szSubject);
	CPageDiagrams::MakeClassDiagram(pcBlock->mpcClassDiagram, szSubject.Text(), pcDest->AddDiagram());
	szSubject.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CIDEMarkdownPreview::GetLayoutName(EIDEPreviewLayout eLayout)
{
	return (eLayout < IPL_Count) ? gaszPreviewLayoutNames[eLayout] : "";
}


//////////////////////////////////////////////////////////////////////////
//
// IPL_Count if szName names none.
//
//////////////////////////////////////////////////////////////////////////
EIDEPreviewLayout CIDEMarkdownPreview::FindLayout(const char* szName)
{
	size	i;

	i = FindStringInList(szName, gaszPreviewLayoutNames, IPL_Count);
	return (i != ARRAY_ELEMENT_NOT_FOUND) ? (EIDEPreviewLayout)i : IPL_Count;
}


void CIDEMarkdownPreview::ShowEditorOnly(void) { SetLayout(IPL_EditorOnly); }
void CIDEMarkdownPreview::ShowEditorAndPreview(void) { SetLayout(IPL_EditorAndPreview); }
void CIDEMarkdownPreview::ShowPreviewOnly(void) { SetLayout(IPL_PreviewOnly); }
bool CIDEMarkdownPreview::IsEditorOnly(void) { return meLayout == IPL_EditorOnly; }
bool CIDEMarkdownPreview::IsEditorAndPreview(void) { return meLayout == IPL_EditorAndPreview; }
bool CIDEMarkdownPreview::IsPreviewOnly(void) { return meLayout == IPL_PreviewOnly; }
bool CIDEMarkdownPreview::IsPreviewShown(void) const { return meLayout != IPL_EditorOnly; }
bool CIDEMarkdownPreview::IsEditorShown(void) const { return meLayout != IPL_PreviewOnly; }
EIDEPreviewLayout CIDEMarkdownPreview::GetLayout(void) const { return meLayout; }
Ptr<CComponent> CIDEMarkdownPreview::GetHolder(void) const { return mpHolder; }
Ptr<CRichView> CIDEMarkdownPreview::GetView(void) const { return mpView; }
Ptr<CSplitContainer> CIDEMarkdownPreview::GetSplit(void) const { return mpSplit; }
Ptr<CToolbar> CIDEMarkdownPreview::GetToolbar(void) const { return mpToolbar; }
CMarkdownDocument* CIDEMarkdownPreview::GetMarkdown(void) { return mpcMarkdown; }
size CIDEMarkdownPreview::GetMarkdownChanges(void) const { return muiChanges; }
CComponentEvent<CIDEMarkdownPreview>* CIDEMarkdownPreview::GetLayoutEvent(void) { return &mcLayoutChanged; }
