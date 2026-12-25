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
#include "WindowLib/FillContainer.h"
#include "WindowLib/GridContainer.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "StandardLib/Objects.h"
#include "StandardLib/ClassDefines.h"
#include "IDEContent.h"
#include "IDEMarks.h"
#include "IDEEditorTab.h"


#define IDE_CARET_LINES_ABOVE	4		//How many lines show above a line jumped to.
#define IDE_LISTING_TEXT		Set32BitColour((uint8)0xE6, (uint8)0xDF, (uint8)0xB8)	//A line's assembly: the editor's text, a little yellow.
#define IDE_LISTING_BACKGROUND	Set32BitColour((uint8)0x14, (uint8)0x15, (uint8)0x17)	//Under a line's assembly: darker than the editor's background (the theme's editor colour, the document well's).


//////////////////////////////////////////////////////////////////////////
//
// An editor's gutter's columns before its line numbers, as every editor
// and preview of a file has them: the debugger's glyphs (breakpoints),
// then the bookmarks' column, as wide as the glyphs' for IntelliJ's
// ribbon, then the override marks'.
//
//////////////////////////////////////////////////////////////////////////
void SetIDEGutterColumns(Ptr<CCodeEditor> pEditor)
{
	pEditor->SetGlyphColumn(true);
	pEditor->SetIconColumns(IDE_GUTTER_ICON_COLUMNS);
	pEditor->SetIconColumnWidth(IDE_GUTTER_BOOKMARKS, CODE_EDITOR_GLYPH_WIDTH);
	pEditor->SetIconColumnWidth(IDE_GUTTER_OVERRIDES, CODE_EDITOR_GLYPH_WIDTH);
}


//////////////////////////////////////////////////////////////////////////
//
// How a file's text is indented and commented, by what the file is: C
// and C++ by their braces, with "//" and "/* */"; a documentation page
// with "<!-- -->"; assembly with ";"; anything else with nothing.
//
//////////////////////////////////////////////////////////////////////////
void SetIDEEditorCode(Ptr<CTextArea> pEditor, const char* szFileName)
{
	CChars	szName;

	szName.Fake(szFileName);
	if (FindSourceFileKind(szFileName) != SFK_Other)
	{
		pEditor->SetCode(true, "//", "/*", "*/");
	}
	else if (CWorkspaceIndex::IsPageFile(szFileName))
	{
		pEditor->SetCode(false, NULL, "<!--", "-->");
	}
	else if (szName.EndsWithIgnoreCase(".asm") || szName.EndsWithIgnoreCase(".inc") || szName.EndsWithIgnoreCase(".s"))
	{
		pEditor->SetCode(false, ";", NULL, NULL);
	}
	else
	{
		pEditor->SetCode(false, NULL, NULL, NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The file's text (szText, already read) in a code editor of tiles.  A
// line's code is shown under it with pTitleFont over it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorTab::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CFont> pTitleFont, Ptr<CFontFamily> pFamily, ARGB32 sColour, const char* szFileName, size uiProject, const char* szText)
{
	PreInit();

	mpWindow = pWindow;
	mcListings.Init();
	OTMallocHeld<CCodeEditor>(mpCodeEditor, pWindow, pTheme, pFamily, szText);
	SetIDEGutterColumns(mpCodeEditor);
	//The editor fills the view so a press right of the text, or below it, is in the editor: the caret goes to the
	//nearest text, the end of the line or of the last line, as IntelliJ's.
	mpCodeEditor->SetAlignment(CSH_Stretch, CSV_Stretch);
	OTMallocHeld<CLineZones>(mpZones, mpCodeEditor, pTheme, pTitleFont, pFamily, IDE_LISTING_BACKGROUND, IDE_LISTING_TEXT);
	mpEditor = mpCodeEditor->GetTextArea();
	SetIDEEditorCode(mpEditor, szFileName);
	mpEditor->SetTiledText(true);
	mpEditor->SetColour(sColour);
	//The caret's line is highlighted, as IntelliJ's caret row, so where a step or a jump went shows without the keys.
	mpEditor->SetCaretLine(true, pTheme->GetColour(TC_CaretLine));
	//The selected text's other occurrences in the file are highlighted, as IntelliJ's are.
	mpEditor->SetHighlightOccurrences(true);
	mpEditor->SetSelectionRanges(this);
	OTMallocHeld<CScrollPane>(mpPane, pWindow, pTheme);
	mpPane->SetContent(mpCodeEditor);
	mpPane->SetAlignment(CSH_Stretch, CSV_Stretch);

	//The page: a strip over the code and one under it, each no height until it is given something.
	OTMallocHeld<CFillContainer>(mpTopStrip, pWindow);
	mpTopStrip->SetAlignment(CSH_Stretch, CSV_Top);
	OTMallocHeld<CFillContainer>(mpView, pWindow);
	mpView->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpView->AddComponent(mpPane);
	OTMallocHeld<CFillContainer>(mpBottomStrip, pWindow);
	mpBottomStrip->SetAlignment(CSH_Stretch, CSV_Bottom);
	OTMallocHeld<CGridContainer>(mpHolder, pWindow);
	mpHolder->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpHolder->AddComponent(mpTopStrip, 0, 0, 1, 1, 1, 0);
	mpHolder->AddComponent(mpView, 0, 1, 1, 1, 1, 1);
	mpHolder->AddComponent(mpBottomStrip, 0, 2, 1, 1, 1, 0);
	mszFileName.Init(szFileName);
	muiProject = uiProject;
	muiSeenChanges = mpEditor->GetChangeCount();
	miChangedTime = 0;
	mbRecolour = false;
	mbRecolourNow = false;
	mbEdited = false;
	mbIndexStale = false;
	muiIndexedChanges = muiSeenChanges;
	masSyntaxRanges.Init();
	macHighlights.Init();
	muiHighlightChanges = 0;
	muiSyntaxChanges = MAX_SIZE;
	mcOutline.Init();
	muiOutlineChanges = MAX_SIZE;
	mcProblems.Init();
	muiProblemChanges = MAX_SIZE;
	muiProblemsSet = 0;
	muiErrorLayer = MAX_SIZE;
	muiWarningLayer = MAX_SIZE;
	muiKeptUsagesLayer = MAX_SIZE;
	muiLinkLayer = MAX_SIZE;
	mcSyntaxBehind.Init();
	mbCarriageReturns = UsesIDECarriageReturns(szText);
	muiSavedUndo = mpEditor->GetUndoId();
	mbShownModified = false;
	mbDeleted = false;
	mbShownDeleted = false;
	meGitState = GFS_Unmodified;
	mbBase = false;
	mszBaseText.Init();
	mszBaseHead.Init();
	muiBarChanges = MAX_SIZE;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorTab::Class(void)
{
	Transient();  //The UI is built by code: never saved.
	M_Pointer(mpWindow);
	M_Pointer(mpCodeEditor);
	M_Pointer(mpEditor);
	M_Pointer(mpPane);
	M_Pointer(mpDockPane);
	U_String(mszFileName);
	U_Data(size, muiProject);
	U_Data(size, muiSeenChanges);
	U_Data(int64, miChangedTime);
	U_Bool(mbRecolour);
	U_Bool(mbRecolourNow);
	U_Bool(mbEdited);
	U_Bool(mbIndexStale);
	U_Size(muiIndexedChanges);
	U_Unknown(CArrayTextRange, masSyntaxRanges);
	U_Unknown(CArrayHighlights, macHighlights);
	U_Size(muiHighlightChanges);
	U_Size(muiSyntaxChanges);
	U_Unknown(CIDEOutline, mcOutline);
	M_Pointer(mpHolder);
	M_Pointer(mpTopStrip);
	M_Pointer(mpView);
	M_Pointer(mpBottomStrip);
	M_Pointer(mpTopBar);
	M_Pointer(mpBottomBar);
	M_Pointer(mpOverlay);
	M_Pointer(mpBreadcrumbs);
	M_Pointer(mpStickyLines);
	M_Pointer(mpFindBar);
	M_Pointer(mpPreview);
	U_Size(muiKeptUsagesLayer);
	U_Size(muiLinkLayer);
	U_Size(muiOutlineChanges);
	U_Unknown(CIDEProblemList, mcProblems);
	U_Size(muiProblemChanges);
	U_Size(muiProblemsSet);
	U_Size(muiErrorLayer);
	U_Size(muiWarningLayer);
	U_Unknown(CComponentEvent<CIDEEditorTab>, mcSyntaxBehind);
	M_Pointer(mpZones);
	U_Unknown(CIDEListingSource, mcListings);
	U_Bool(mbCarriageReturns);
	U_Size(muiSavedUndo);
	U_Bool(mbShownModified);
	U_Bool(mbDeleted);
	U_Bool(mbShownDeleted);
	U_Enum(meGitState);
	U_Bool(mbBase);
	U_String(mszBaseText);
	U_String(mszBaseHead);
	U_Size(muiBarChanges);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorTab::Free(void)
{
	if (mpEditor.IsNotNull())
	{
		mpEditor->SetSelectionRanges(NULL);
	}
	mcSyntaxBehind.Kill();
	mcProblems.Kill();
	mcOutline.Kill();
	masSyntaxRanges.Kill();
	macHighlights.Kill();
	mszBaseHead.Kill();
	mszBaseText.Kill();
	mcListings.Kill();
	mszFileName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The editor's text coloured by what the parser found each part of it to
// be, replacing its colours.  Code skipped by conditional compilation is
// dimmed whatever is in it, comments too, so it goes last.
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorTab::SetHighlights(CArrayHighlights* pacHighlights, CIDETodo* pcTodo)
{
	size	i;

	macHighlights.ReInit();
	for (i = 0; i < pacHighlights->NumElements(); i++)
	{
		*macHighlights.Add() = *pacHighlights->Get(i);
	}
	muiHighlightChanges = mpEditor->GetChangeCount();
	ApplyIDEHighlights(mpEditor, pacHighlights, pcTodo);
}


//////////////////////////////////////////////////////////////////////////
//
// The text coloured again with the colours last given, as the TODO
// patterns changed.  Nothing if none were given, or the text has changed
// since (its next colours come soon).
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorTab::Recolour(CIDETodo* pcTodo)
{
	if ((macHighlights.NumElements() > 0) && (muiHighlightChanges == mpEditor->GetChangeCount()))
	{
		ApplyIDEHighlights(mpEditor, &macHighlights, pcTodo);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What each node of the text's syntax was parsed from (lines and columns
// from 0, sorted by start then end), parsed with the editor's text as it
// is now, at change count uiChanges, for Extend Selection to grow
// through.  They are kept as ranges of the text.
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorTab::SetSyntaxRanges(CArrayCPPSyntaxRanges* pasRanges, size uiChanges)
{
	SCPPSyntaxRange*	psSyntax;
	STextRange*			psRange;
	size				uiLines;
	size				i;

	masSyntaxRanges.ReInit();
	uiLines = mpEditor->NumLines();
	for (i = 0; i < pasRanges->NumElements(); i++)
	{
		psSyntax = pasRanges->Get(i);
		if (((size)psSyntax->iLine < uiLines) && ((size)psSyntax->iEndLine < uiLines))
		{
			psRange = masSyntaxRanges.Add();
			psRange->uiStart = FindPosition(psSyntax->iLine, psSyntax->iColumn);
			psRange->uiEnd = FindPosition(psSyntax->iEndLine, psSyntax->iEndColumn);
		}
	}
	muiSyntaxChanges = uiChanges;
}


//////////////////////////////////////////////////////////////////////////
//
// What the text declares, parsed with the editor's text as it is now at
// change count uiChanges: pcOutline's entries are taken.
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorTab::SetOutline(CIDEOutline* pcOutline, size uiChanges)
{
	mcOutline.TakeFrom(pcOutline);
	muiOutlineChanges = uiChanges;
}


//////////////////////////////////////////////////////////////////////////
//
// What the code model's check of the file found when its editor's change
// count was uiChanges (CIDECodeModel::CheckEditedFile): pcProblems' are
// taken.  The Problems pane shows them while it is the active file, and
// the editor underlines them and marks their lines beside its scroll
// bar, errors in sError and warnings in sWarning.
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorTab::SetProblems(CIDEProblemList* pcProblems, size uiChanges, ARGB32 sError, ARGB32 sWarning)
{
	mcProblems.TakeFrom(pcProblems);
	muiProblemChanges = uiChanges;
	muiProblemsSet++;
	ShowProblemMarks(false, sError);
	ShowProblemMarks(true, sWarning);
}


//////////////////////////////////////////////////////////////////////////
//
// The errors (or with bWarnings the warnings) underlined in sColour, each
// the word at its place (or the character there, if it isn't in one), and
// their lines marked beside the scroll bar, as IntelliJ IDEA marks them.
// The underlines move with the text until it is checked again.
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorTab::ShowProblemMarks(bool bWarnings, ARGB32 sColour)
{
	CArrayTemplate<STextRange>	asRanges;
	CArrayTemplate<SInt32Vec2>	asMarks;
	SIDEProblem*				psProblem;
	STextRange*					psRange;
	CInt32Rect					cLine;
	const char*					szText;
	size						uiLayer;
	size						uiStart;
	size						uiEnd;
	size						uiLineEnd;
	size						i;
	int32						iLastLine;
	char						c;

	if (bWarnings && (muiWarningLayer == MAX_SIZE))
	{
		muiWarningLayer = mpEditor->AddUnderlineLayer(sColour);
	}
	else if (!bWarnings && (muiErrorLayer == MAX_SIZE))
	{
		muiErrorLayer = mpEditor->AddUnderlineLayer(sColour);
	}
	uiLayer = bWarnings ? muiWarningLayer : muiErrorLayer;

	szText = mpEditor->GetText();
	asRanges.Init();
	asMarks.Init();
	iLastLine = -1;
	for (i = 0; i < mcProblems.NumProblems(); i++)
	{
		psProblem = mcProblems.Get(i);
		if ((psProblem->bWarning != bWarnings) || (psProblem->iLine < 0) || ((size)psProblem->iLine >= mpEditor->NumLines()))
		{
			continue;
		}
		uiLineEnd = mpEditor->GetLineEnd((size)psProblem->iLine);
		uiStart = mpEditor->GetLineStart((size)psProblem->iLine) + (size)psProblem->iColumn;
		uiStart = (uiStart > uiLineEnd) ? uiLineEnd : uiStart;
		for (uiEnd = uiStart; uiEnd < uiLineEnd; uiEnd++)
		{
			c = szText[uiEnd];
			if (!IsAsciiNameCharacter(c))
			{
				break;
			}
		}
		if ((uiEnd == uiStart) && (uiStart < uiLineEnd))
		{
			uiEnd = uiStart + 1;
		}
		if ((uiEnd > uiStart) && ((asRanges.NumElements() == 0) || (asRanges.Tail()->uiEnd <= uiStart)))
		{
			psRange = asRanges.Add();
			psRange->uiStart = uiStart;
			psRange->uiEnd = uiEnd;
		}
		if ((psProblem->iLine != iLastLine) && mpEditor->GetLineBounds((size)psProblem->iLine, &cLine))
		{
			asMarks.Add()->Init(cLine.GetTop(), cLine.GetHeight());
			iLastLine = psProblem->iLine;
		}
	}
	mpEditor->SetHighlightRanges(uiLayer, asRanges.NumElements() ? asRanges.Get(0) : NULL, asRanges.NumElements());
	mpPane->GetScrollBar(SBO_Vertical)->SetMarks(bWarnings ? IDE_PROBLEM_WARNING_MARKS : IDE_PROBLEM_ERROR_MARKS, asMarks.NumElements() ? asMarks.Get(0) : NULL, asMarks.NumElements(), sColour);
	asMarks.Kill();
	asRanges.Kill();
}


CIDEProblemList* CIDEEditorTab::GetProblems(void) { return &mcProblems; }
bool CIDEEditorTab::HasProblems(void) { return muiProblemChanges != MAX_SIZE; }  //It has been checked.
bool CIDEEditorTab::IsChecked(void) { return muiProblemChanges == GetEditor()->GetChangeCount(); }  //Its problems are of its text as it is now.


//////////////////////////////////////////////////////////////////////////
//
// Nothing of its text is still to be given to the edits thread: it has
// seen its editor's last change and given it to be highlighted and
// indexed.  A file of no project is never given.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEEditorTab::IsEditsGiven(void)
{
	return (muiProject == WORKSPACE_NO_PROJECT) || ((muiSeenChanges == GetEditor()->GetChangeCount()) && !mbRecolour && !mbIndexStale);
}
size CIDEEditorTab::GetProblemsSet(void) const { return muiProblemsSet; }
size CIDEEditorTab::GetProblemLayer(bool bWarnings) const { return bWarnings ? muiWarningLayer : muiErrorLayer; }  //MAX_SIZE until problems were first shown.


//////////////////////////////////////////////////////////////////////////
//
// What the text declares as it is now, for what goes by it (File
// Structure, Next Method): if the text has changed since it was parsed it
// is parsed now, as Extend Selection's syntax is (GetSyntaxBehindEvent).
// NULL if it couldn't be: a text that isn't C or C++, or isn't in a
// project.  GetLastOutline is what it declared when last parsed, for what
// only shows it and can wait for the edits thread.
//
//////////////////////////////////////////////////////////////////////////
CIDEOutline* CIDEEditorTab::GetOutline(void)
{
	if (muiOutlineChanges != mpEditor->GetChangeCount())
	{
		mcSyntaxBehind.Call(this);
	}
	return (muiOutlineChanges == mpEditor->GetChangeCount()) ? &mcOutline : NULL;
}


CIDEOutline* CIDEEditorTab::GetLastOutline(void) { return &mcOutline; }
bool CIDEEditorTab::IsOutlineCurrent(void) { return muiOutlineChanges == mpEditor->GetChangeCount(); }


//////////////////////////////////////////////////////////////////////////
//
// What is shown in the strip over the code (a Find bar), or under it
// (breadcrumbs): pBar takes the place of what was there; NULL for
// nothing, and the strip has no height.
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorTab::SetTopBar(Ptr<CComponent> pBar)
{
	if (mpTopBar.IsNotNull())
	{
		mpTopStrip->RemoveComponent(mpTopBar);
	}
	mpTopBar = pBar;
	if (pBar.IsNotNull())
	{
		mpTopStrip->AddComponent(pBar);
	}
	mpWindow->InvalidateLayout();
}


void CIDEEditorTab::SetBottomBar(Ptr<CComponent> pBar)
{
	if (mpBottomBar.IsNotNull())
	{
		mpBottomStrip->RemoveComponent(mpBottomBar);
	}
	mpBottomBar = pBar;
	if (pBar.IsNotNull())
	{
		mpBottomStrip->AddComponent(pBar);
	}
	mpWindow->InvalidateLayout();
}


//////////////////////////////////////////////////////////////////////////
//
// What is laid over the code, by its own alignment (sticky lines, at the
// top): pOverlay takes the place of what was there; NULL for nothing.
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorTab::SetOverlay(Ptr<CComponent> pOverlay)
{
	if (mpOverlay.IsNotNull())
	{
		mpView->RemoveComponent(mpOverlay);
	}
	mpOverlay = pOverlay;
	if (pOverlay.IsNotNull())
	{
		mpView->AddComponent(pOverlay);
	}
	mpWindow->InvalidateLayout();
}


//////////////////////////////////////////////////////////////////////////
//
// The tab's breadcrumbs, under its code, and its sticky lines, over the
// top of it, shown or not (the settings' choice): each is made when it is
// first shown, and updated by whoever ticks the tab.
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorTab::ShowBreadcrumbs(CIDEContent* pcContent, bool bShown)
{
	if (bShown && mpBreadcrumbs.IsNull())
	{
		OTMallocHeld<CIDEBreadcrumbs>(mpBreadcrumbs, pcContent, this);
		SetBottomBar(mpBreadcrumbs->GetComponent());
	}
	else if (!bShown && mpBreadcrumbs.IsNotNull())
	{
		SetBottomBar(Ptr<CComponent>());
		mpBreadcrumbs = NULL;
	}
}


void CIDEEditorTab::ShowStickyLines(CIDEContent* pcContent, bool bShown)
{
	if (bShown && mpStickyLines.IsNull())
	{
		OTMallocHeld<CIDEStickyLines>(mpStickyLines, pcContent, this);
	}
	else if (!bShown && mpStickyLines.IsNotNull())
	{
		mpStickyLines->Hide();
		mpStickyLines = NULL;
	}
}


Ptr<CComponent> CIDEEditorTab::GetHolder(void) const { return mpHolder; }
size CIDEEditorTab::GetOutlineChanges(void) const { return muiOutlineChanges; }
Ptr<CIDEBreadcrumbs> CIDEEditorTab::GetBreadcrumbs(void) const { return mpBreadcrumbs; }
Ptr<CIDEStickyLines> CIDEEditorTab::GetStickyLines(void) const { return mpStickyLines; }
void CIDEEditorTab::SetFindBar(Ptr<CIDEFindBar> pFindBar) { mpFindBar = pFindBar; }
Ptr<CIDEFindBar> CIDEEditorTab::GetFindBar(void) const { return mpFindBar; }
Ptr<CIDEMarkdownPreview> CIDEEditorTab::GetPreview(void) const { return mpPreview; }


//////////////////////////////////////////////////////////////////////////
//
// A documentation page's preview: the view (the code and what is over
// it) moves from the page's middle into a split beside the preview, under
// the preview's bar.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CIDEMarkdownPreview> CIDEEditorTab::MakePreview(CIDEContent* pcContent, EIDEPreviewLayout eLayout)
{
	if (mpPreview.IsNull())
	{
		mpHolder->RemoveComponent(mpView);
		OTMallocHeld<CIDEMarkdownPreview>(mpPreview, pcContent, mpEditor, mpPane, mpView, eLayout);
		mpHolder->AddComponent(mpPreview->GetHolder(), 0, 1, 1, 1, 1, 1);
	}
	return mpPreview;
}
size CIDEEditorTab::GetBarChanges(void) const { return muiBarChanges; }


//////////////////////////////////////////////////////////////////////////
//
// The editor's layer of highlights for the usages kept highlighted in it
// (Highlight Usages in File), made the first time it is asked for.
//
//////////////////////////////////////////////////////////////////////////
size CIDEEditorTab::GetKeptUsagesLayer(ARGB32 sColour)
{
	if (muiKeptUsagesLayer == MAX_SIZE)
	{
		muiKeptUsagesLayer = mpEditor->AddHighlightLayer(sColour, sColour);
	}
	return muiKeptUsagesLayer;
}


//////////////////////////////////////////////////////////////////////////
//
// The editor's layer for the name underlined as a link while Control is
// held over it, made when first asked for.
//
//////////////////////////////////////////////////////////////////////////
size CIDEEditorTab::GetLinkLayer(ARGB32 sColour)
{
	if (muiLinkLayer == MAX_SIZE)
	{
		muiLinkLayer = mpEditor->AddUnderlineLayer(sColour);
	}
	return muiLinkLayer;
}


//////////////////////////////////////////////////////////////////////////
//
// Called when Extend Selection wants the syntax and the ranges are behind
// the text: whoever parses the tab's text does so before it returns (the
// documents, on this thread, as the edits thread would).
//
//////////////////////////////////////////////////////////////////////////
CComponentEvent<CIDEEditorTab>* CIDEEditorTab::GetSyntaxBehindEvent(void) { return &mcSyntaxBehind; }


//////////////////////////////////////////////////////////////////////////
//
// The syntax ranges around uiStart to uiEnd, for Extend Selection to pick
// from.  When the text has changed since they were parsed it is parsed
// now (the user's choice: parse on demand; see GetSyntaxBehindEvent); a
// text that isn't C or C++, or isn't in a project, has none.
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorTab::AddSelectionRanges(size uiStart, size uiEnd, CArrayTextRange* pasDest)
{
	STextRange*	psRange;
	size		i;

	if (muiSyntaxChanges != mpEditor->GetChangeCount())
	{
		mcSyntaxBehind.Call(this);
	}
	if (muiSyntaxChanges != mpEditor->GetChangeCount())
	{
		return;
	}

	//They are sorted by start: one that starts after uiStart isn't around it, nor is any after it.
	for (i = 0; i < masSyntaxRanges.NumElements(); i++)
	{
		psRange = masSyntaxRanges.Get(i);
		if (psRange->uiStart > uiStart)
		{
			break;
		}
		if (psRange->uiEnd >= uiEnd)
		{
			*pasDest->Add() = *psRange;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pTextArea's text coloured by pacHighlights (lines and columns from 0),
// replacing its colours, as an editor tab's is: the comments' TODO items
// in their colour (pcTodo, NULL for none), then inactive code last.
//
//////////////////////////////////////////////////////////////////////////
void ApplyIDEHighlights(Ptr<CTextArea> pTextArea, CArrayHighlights* pacHighlights, CIDETodo* pcTodo)
{
	SCPPHighlight*	psHighlight;
	size			i;
	size			uiStart;
	int				iPass;

	pTextArea->ClearSpans();
	for (iPass = 0; iPass < 2; iPass++)
	{
		for (i = 0; i < pacHighlights->NumElements(); i++)
		{
			psHighlight = pacHighlights->Get(i);
			if (((psHighlight->uiKind == CPPH_Inactive) == (iPass == 1)) && (psHighlight->iLine >= 0) && ((size)psHighlight->iLine < pTextArea->NumLines()))
			{
				uiStart = pTextArea->GetLineStart((size)psHighlight->iLine) + (size)psHighlight->iColumn;
				pTextArea->AddSpan(uiStart, (size)psHighlight->iLength, GetHighlightColour((ECPPHighlight)psHighlight->uiKind));
			}
		}
		if ((iPass == 0) && (pcTodo != NULL))
		{
			pcTodo->ColourTodos(pTextArea, pacHighlights);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The caret's line and column (0 based, the column in bytes).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEEditorTab::GetCaretPlace(int* piLine, int* piColumn)
{
	size	uiCaret;
	size	uiLine;

	uiCaret = mpEditor->GetCaretPosition();
	uiLine = mpEditor->FindLine(uiCaret);
	*piLine = (int)uiLine;
	*piColumn = (int)(uiCaret - mpEditor->GetLineStart(uiLine));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The position in the text of a line and column (0 based, the column in
// bytes): the line's end if it hasn't that column, as it might not since
// the place was found.
//
//////////////////////////////////////////////////////////////////////////
size CIDEEditorTab::FindPosition(int iLine, int iColumn)
{
	size	uiPosition;
	size	uiLineEnd;

	uiPosition = mpEditor->GetLineStart((size)iLine) + (size)iColumn;
	uiLineEnd = mpEditor->GetLineEnd((size)iLine);
	return (uiPosition < uiLineEnd) ? uiPosition : uiLineEnd;
}


//////////////////////////////////////////////////////////////////////////
//
// Puts the caret at a line and column (0 based, the column in bytes; see
// FindPosition) and scrolls the editor to show it.  False if the file
// hasn't that line.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEEditorTab::SetCaretPlace(int iLine, int iColumn)
{
	CInt32Rect	cCaret;
	int32		iView;
	int32		iRight;
	int32		x;
	int32		y;

	if ((iLine < 0) || ((size)iLine >= mpEditor->NumLines()))
	{
		return false;
	}

	//Laid out so the caret has a place: its line a few lines from the top, and the text only scrolled sideways if the
	//caret is past the right of the view (a window not shown yet has no width).  The code is right of the gutter.
	mpWindow->Layout();
	mpEditor->SetCaretPosition(FindPosition(iLine, iColumn));
	mpWindow->Layout();
	mpEditor->GetCaretBounds(&cCaret);
	iView = mpPane->GetActualSize().x;
	iRight = mpCodeEditor->GetGutterWidth() + cCaret.GetRight();
	x = ((iView <= 0) || (iRight < iView)) ? 0 : iRight - iView / 2;
	y = cCaret.GetTop() - IDE_CARET_LINES_ABOVE * cCaret.GetHeight();
	mpPane->SetScrollPosition((x > 0) ? x : 0, (y > 0) ? y : 0);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What the tab wants worked out now from its text, both cleared as they
// are taken: pbHighlight, if it changed since it was last highlighted,
// and pbIndex, if it changed since it was last indexed and bCanIndex.
// Only once the text has been left alone for a moment after an edit, or
// with bNow (or after RequestRecolour) at once; until then piWait is how many milliseconds until it
// might be, -1 for never.  False if there is nothing.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEEditorTab::TakeEdits(int64 iNow, bool bNow, bool bCanIndex, bool* pbHighlight, bool* pbIndex, int64* piWait)
{
	*pbHighlight = false;
	*pbIndex = false;
	*piWait = -1;
	SeeChanges(iNow);
	if ((muiProject == WORKSPACE_NO_PROJECT) || (!mbRecolour && !mbIndexStale))
	{
		return false;
	}
	if (!bNow && !mbRecolourNow && (iNow - miChangedTime < IDE_RECOLOUR_DELAY))
	{
		*piWait = IDE_RECOLOUR_DELAY - (iNow - miChangedTime);
		return false;
	}

	*pbHighlight = mbRecolour;
	*pbIndex = mbIndexStale && bCanIndex;
	mbRecolour = false;
	mbRecolourNow = false;
	mbIndexStale = mbIndexStale && !bCanIndex;
	return *pbHighlight || *pbIndex;
}


//////////////////////////////////////////////////////////////////////////
//
// The index was built again from the files: an edited tab is indexed
// (and highlighted) again from its text.
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorTab::IndexRestarted(void)
{
	if (mbEdited)
	{
		mbIndexStale = true;
		mbRecolour = true;
		muiIndexedChanges = MAX_SIZE;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The tab has edits to index that TakeEdits would give now: it was only
// just opened, or has been left alone for long enough since the last.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEEditorTab::IsIndexDue(int64 iNow)
{
	SeeChanges(iNow);
	return (muiProject != WORKSPACE_NO_PROJECT) && mbIndexStale && (mbRecolourNow || (iNow - miChangedTime >= IDE_RECOLOUR_DELAY));
}


//////////////////////////////////////////////////////////////////////////
//
// The index was given the editor's text as it was at change count
// uiChanges.
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorTab::Indexed(size uiChanges)
{
	muiIndexedChanges = uiChanges;
}


//////////////////////////////////////////////////////////////////////////
//
// The index has the editor's text as it is now, so its places are the
// editor's: from the file, unedited since it was opened, or given since
// the last edit.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEEditorTab::IsIndexCurrent(void)
{
	return muiIndexedChanges == mpEditor->GetChangeCount();
}


//////////////////////////////////////////////////////////////////////////
//
// The tab is highlighted again from its text at the next chance, without
// waiting for typing to pause: it was opened, or the configuration or
// solutions its colours depend on changed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorTab::RequestRecolour(void)
{
	mbRecolour = true;
	mbRecolourNow = true;
}


//////////////////////////////////////////////////////////////////////////
//
// The listings of the last HCP65 build (NULL for none): each line of the
// file with code is marked, and the code shown under lines is up to date.
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorTab::SetListings(CCPP65ListingIndex* pcListings)
{
	if (pcListings)
	{
		mcListings.Set(pcListings, mszFileName.Text());
		mpZones->SetSource(&mcListings);
	}
	else
	{
		mpZones->SetSource(NULL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Shows line uiLine's code under it, or hides it, as clicking its mark
// does.  False if it has no code to show.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEEditorTab::ToggleListing(size uiLine)
{
	return mpZones->Toggle(uiLine);
}


//////////////////////////////////////////////////////////////////////////
//
// szText (uiLength bytes) is the file's text in the last commit, szHead.
// The change bars are worked out again.  An empty text marks every line
// added, as for a file added since.
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorTab::SetBaseText(const char* szText, size uiLength, const char* szHead)
{
	mbBase = true;
	mszBaseText.Clear();
	mszBaseText.Append(szText, uiLength);
	mszBaseHead.Clear();
	mszBaseHead.Append(szHead);
	muiBarChanges = MAX_SIZE;
}


//////////////////////////////////////////////////////////////////////////
//
// The file has no last commit's text (it isn't in a repository, or isn't
// tracked), so no lines are marked.
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorTab::ClearBaseText(void)
{
	mbBase = false;
	mszBaseText.Clear();
	mszBaseHead.Clear();
	muiBarChanges = MAX_SIZE;
}


//////////////////////////////////////////////////////////////////////////
//
// True if the change bars aren't of the text as it is now.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEEditorTab::NeedsChangeBars(void)
{
	return muiBarChanges != mpEditor->GetChangeCount();
}


//////////////////////////////////////////////////////////////////////////
//
// The gutter marks pcChanges (of the text now from the base text), or
// nothing if it is NULL, in IntelliJ IDEA's colours.
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorTab::SetChangeBars(CGitLineChanges* pcChanges)
{
	size			i;
	SGitLineChange*	psChange;
	ARGB32			sColour;

	mpCodeEditor->ClearChangeBars();
	if (pcChanges)
	{
		for (i = 0; i < pcChanges->NumChanges(); i++)
		{
			psChange = pcChanges->GetChange(i);
			switch (psChange->eType)
			{
			case GLC_Added:
				sColour = IDE_CHANGE_ADDED;
				break;
			case GLC_Removed:
				sColour = IDE_CHANGE_REMOVED;
				break;
			default:
				sColour = IDE_CHANGE_MODIFIED;
				break;
			}
			mpCodeEditor->AddChangeBar(psChange->uiStartLine, psChange->uiEndLine, sColour);
		}
	}
	muiBarChanges = mpEditor->GetChangeCount();
}


bool CIDEEditorTab::HasBaseText(void) const { return mbBase; }
CChars* CIDEEditorTab::GetBaseText(void) { return &mszBaseText; }
const char* CIDEEditorTab::GetBaseHead(void) const { return mszBaseHead.Text(); }
void CIDEEditorTab::SetGitState(EGitFileState eState) { meGitState = eState; }
EGitFileState CIDEEditorTab::GetGitState(void) const { return meGitState; }
//////////////////////////////////////////////////////////////////////////
//
// Writes the text to the file.  In a file whose lines ended with carriage
// returns and line feeds, line feeds on their own (typed lines) get a
// carriage return.  False if the file couldn't be written.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEEditorTab::SaveFile(void)
{
	CTextFile	cFile;
	CChars		szText;
	bool		bResult;

	szText.Init();
	AppendIDESavedText(&szText, mpEditor->GetText(), mbCarriageReturns);

	cFile.Init(szText.Text());
	bResult = cFile.Write(mszFileName.Text());
	cFile.Kill();
	szText.Kill();
	if (bResult)
	{
		muiSavedUndo = mpEditor->GetUndoId();
		mbDeleted = false;
		ShowModified();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The text is taken as saved, as it is: the tab can be closed without
// asking (its file is being taken away by an undo).
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorTab::ForgetModified(void)
{
	muiSavedUndo = mpEditor->GetUndoId();
	ShowModified();
}


//////////////////////////////////////////////////////////////////////////
//
// The file's text was changed by something else: the tab shows szText,
// the file as it is now, unmodified.  It is an edit, so the text is
// highlighted again and the lines' code and change bars are worked out
// again.  The caret stays on its line if the file still has it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorTab::Reload(const char* szText)
{
	int		iLine;
	int		iColumn;

	//Pasted over the whole text: line ends become line feeds, as they are typed.  SaveFile puts carriage returns back.
	GetCaretPlace(&iLine, &iColumn);
	mpEditor->SelectAll();
	if (szText[0] == '\0')
	{
		mpEditor->GetEditing()->Delete();
	}
	else
	{
		mpEditor->GetEditing()->Paste((char*)szText);
	}
	mbCarriageReturns = UsesIDECarriageReturns(szText);

	if ((size)iLine < mpEditor->NumLines())
	{
		mpEditor->SetCaretPosition(FindPosition(iLine, iColumn));
	}
	muiSavedUndo = mpEditor->GetUndoId();
	mbDeleted = false;
	ShowModified();
}


//////////////////////////////////////////////////////////////////////////
//
// True if the text has changed since the file was opened or saved, and
// hasn't been undone back to how it was, or the file was deleted outside
// the IDE (Save writes it back).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEEditorTab::IsModified(void)
{
	return mbDeleted || HasUnsavedEdits();
}


//////////////////////////////////////////////////////////////////////////
//
// True if the text has been edited since the file was opened, saved or
// read again, and hasn't been undone back to how it was: a file changed
// outside the IDE is read again over a tab without (a deleted one too).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEEditorTab::HasUnsavedEdits(void)
{
	return mpEditor->GetUndoId() != muiSavedUndo;
}


//////////////////////////////////////////////////////////////////////////
//
// The tab's file was deleted outside the IDE (bDeleted), or is there
// again: deleted, the tab keeps its text, unsaved, and its name says so,
// as IntelliJ IDEA's does.
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorTab::SetDeleted(bool bDeleted)
{
	mbDeleted = bDeleted;
	ShowModified();
}


bool CIDEEditorTab::IsDeleted(void) const { return mbDeleted; }


//////////////////////////////////////////////////////////////////////////
//
// The tab's name ends with a '*' if the text is modified.
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorTab::ShowModified(void)
{
	CFileUtil	cFileUtil;
	CChars		szName;
	bool		bModified;

	bModified = IsModified();
	if (((bModified == mbShownModified) && (mbDeleted == mbShownDeleted)) || mpDockPane.IsNull())
	{
		return;
	}
	szName.Init();
	cFileUtil.GetFileName(&szName, mszFileName.Text());
	if (mbDeleted)
	{
		szName.Append(" (deleted)");
	}
	if (bModified)
	{
		szName.Append('*');
	}
	mpDockPane->SetTitle(szName.Text());
	szName.Kill();
	mbShownModified = bModified;
	mbShownDeleted = mbDeleted;
}


//////////////////////////////////////////////////////////////////////////
//
// The tab's file was renamed (Rename File): it is szFileName now, and its
// pane's id and title follow it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorTab::SetFileName(const char* szFileName)
{
	CFileUtil	cFileUtil;
	CChars		szName;
	CChars		szID;

	mszFileName.Set(szFileName);
	if (mpDockPane.IsNotNull())
	{
		szID.Init(IDE_DOCUMENT_PREFIX);
		szID.Append(szFileName);
		mpDockPane->SetID(szID.Text());
		szID.Kill();
		szName.Init();
		cFileUtil.GetFileName(&szName, szFileName);
		if (IsModified())
		{
			szName.Append('*');
		}
		mpDockPane->SetTitle(szName.Text());
		szName.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// True if szText's first line ends with a carriage return and line feed.
//
//////////////////////////////////////////////////////////////////////////
bool UsesIDECarriageReturns(const char* szText)
{
	const char*	szLineFeed;

	szLineFeed = strchr(szText, '\n');
	return (szLineFeed != NULL) && (szLineFeed > szText) && (szLineFeed[-1] == '\r');
}


//////////////////////////////////////////////////////////////////////////
//
// A text as it is written to its file: with bCarriageReturns (a file
// whose lines ended with carriage returns and line feeds) a line feed on
// its own, a line typed or put in, gets a carriage return before it.
//
//////////////////////////////////////////////////////////////////////////
void AppendIDESavedText(CChars* pszDest, const char* szText, bool bCarriageReturns)
{
	size	i;

	if (!bCarriageReturns)
	{
		pszDest->Append(szText);
		return;
	}
	for (i = 0; szText[i] != '\0'; i++)
	{
		if ((szText[i] == '\n') && ((i == 0) || (szText[i - 1] != '\r')))
		{
			pszDest->Append('\r');
		}
		pszDest->Append(szText[i]);
	}
}


void CIDEEditorTab::SetDockPane(Ptr<CDockPane> pPane) { mpDockPane = pPane; }
Ptr<CTextArea> CIDEEditorTab::GetEditor(void) const { return mpEditor; }
Ptr<CCodeEditor> CIDEEditorTab::GetCodeEditor(void) const { return mpCodeEditor; }
Ptr<CScrollPane> CIDEEditorTab::GetPane(void) const { return mpPane; }
Ptr<CDockPane> CIDEEditorTab::GetDockPane(void) const { return mpDockPane; }
const char* CIDEEditorTab::GetFileName(void) const { return mszFileName.Text(); }
size CIDEEditorTab::GetProject(void) { return muiProject; }
void CIDEEditorTab::SetProject(size uiProject) { muiProject = uiProject; }
bool CIDEEditorTab::IsEdited(void) const { return mbEdited; }


//////////////////////////////////////////////////////////////////////////
//
// Notes whether the text has changed since it was last looked at: it is
// to be highlighted and indexed again.
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditorTab::SeeChanges(int64 iNow)
{
	size	uiChanges;

	uiChanges = mpEditor->GetChangeCount();
	if (uiChanges != muiSeenChanges)
	{
		muiSeenChanges = uiChanges;
		miChangedTime = iNow;
		mbRecolour = true;
		mbEdited = true;
		mbIndexStale = true;
	}
}


