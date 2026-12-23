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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/Timer.h"
#include "StandardLib/ClassDefines.h"
#include "SupportLib/PNGWriter.h"
#include "WindowLib/CompletionField.h"
#include "WindowLib/TreeContainer.h"
#include "WindowLib/RichDiagram.h"
#include "IDEContent.h"
#include "IDEInspectionDetail.h"
#include "WindowLib/ComponentInput.h"
#include "InputLib/ProgramDeviceDetail.h"
#include "WindowLib/ComponentInput.h"
#include "IDERefactorUnit.h"
#include "IDEScript.h"


static void CountPreviewColours(CRichBlock* pcBlock, size* puiRuns, size* puiColours);
static void PrintPreviewDiagrams(Ptr<CComponent> pComponent);
static int32 FindPreviewLink(CRichBlock* pcBlock, const char* szText);


//HCP65_IDE_EDIT's steps the others don't take, the last of CIDEScript::FindEditStep's tables: what is printed, the
//pointer, keys and the rest.


//////////////////////////////////////////////////////////////////////////
//
// printchooser.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrintchooser(const char*, Ptr<CIDEEditorTab>)
{
	PrintChooser();
}


//////////////////////////////////////////////////////////////////////////
//
// The active editor's outline brought up to date and the window laid
// out, so its breadcrumbs and sticky lines are as they are once the
// window has ticked.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::TickEditorOutline(Ptr<CIDEEditorTab> pTab)
{
	pTab->GetOutline();
	mpcContent->GetWindow()->Layout();
	mpcContent->GetStructure()->Poll();
}


//////////////////////////////////////////////////////////////////////////
//
// printcrumbs (with a file open):
// The active editor's breadcrumbs ("Breadcrumbs: CShape > Move"), as they are once the window has ticked.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrintcrumbs(const char*, Ptr<CIDEEditorTab> pTab)
{
	CChars	szShown;

	TickEditorOutline(pTab);
	szShown.Init();
	if (pTab->GetBreadcrumbs().IsNotNull())
	{
		pTab->GetBreadcrumbs()->Print(&szShown);
	}
	printf("Breadcrumbs: %s\n", pTab->GetBreadcrumbs().IsNotNull() ? szShown.Text() : "off");
	szShown.Kill();
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// printsticky (with a file open):
// The active editor's sticky lines ("Sticky lines: [...] [...]"), as they are once the window has ticked.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrintsticky(const char*, Ptr<CIDEEditorTab> pTab)
{
	CChars	szShown;

	TickEditorOutline(pTab);
	szShown.Init();
	if (pTab->GetStickyLines().IsNotNull())
	{
		pTab->GetStickyLines()->Print(&szShown);
	}
	printf("Sticky lines: %s\n", pTab->GetStickyLines().IsNotNull() ? szShown.Text() : "off");
	szShown.Kill();
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// crumbclick:<n> (with a file open):
// The active editor's nth breadcrumb pressed, from 0.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewCrumbclick(const char* szArgument, Ptr<CIDEEditorTab> pTab)
{
	TickEditorOutline(pTab);
	if (pTab->GetBreadcrumbs().IsNotNull())
	{
		mpcContent->GetWindow()->Layout();
		pTab->GetBreadcrumbs()->Click((size)atoi(szArgument));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// stickyclick:<n> (with a file open):
// The active editor's nth sticky line pressed, from 0.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewStickyclick(const char* szArgument, Ptr<CIDEEditorTab> pTab)
{
	TickEditorOutline(pTab);
	if (pTab->GetStickyLines().IsNotNull())
	{
		pTab->GetStickyLines()->Click((size)atoi(szArgument));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The Structure tool window brought up to date with the active editor,
// if there is one, as it is once the window has ticked.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::TickStructure(Ptr<CIDEEditorTab> pTab)
{
	if (pTab.IsNotNull())
	{
		pTab->GetOutline();
	}
	mpcContent->GetWindow()->Layout();
	mpcContent->GetStructure()->Poll();
}


//////////////////////////////////////////////////////////////////////////
//
// printstructure:
// The Structure tool window's tree as it is once the window has ticked ("Structure: 3 rows" and a line for each row,
// "> " before the selected one).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrintstructure(const char*, Ptr<CIDEEditorTab> pTab)
{
	CChars	szShown;

	TickStructure(pTab);
	szShown.Init();
	mpcContent->GetStructure()->GetStructurePane()->Print(&szShown);
	printf("%s", szShown.Text());
	szShown.Kill();
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// structureclick:<row>:
// A click on the Structure tool window's row, from 0.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewStructureclick(const char* szArgument, Ptr<CIDEEditorTab> pTab)
{
	TickStructure(pTab);
	mpcContent->GetStructure()->GetStructurePane()->ActivateRow(atoi(szArgument));
}


//////////////////////////////////////////////////////////////////////////
//
// structure:sort:
// The Structure tool window's menu's Sort by Name.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewStructureSort(const char*, Ptr<CIDEEditorTab> pTab)
{
	Ptr<CIDEStructure>	pStructure;

	pStructure = mpcContent->GetStructure();
	pStructure->SetStructureSettings(!pStructure->GetStructurePane()->IsSortByName(), pStructure->GetStructurePane()->IsShowFields(), pStructure->GetStructurePane()->IsShowMacros());
	TickStructure(pTab);
}


//////////////////////////////////////////////////////////////////////////
//
// structure:fields:
// The Structure tool window's menu's Show Fields.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewStructureFields(const char*, Ptr<CIDEEditorTab> pTab)
{
	Ptr<CIDEStructure>	pStructure;

	pStructure = mpcContent->GetStructure();
	pStructure->SetStructureSettings(pStructure->GetStructurePane()->IsSortByName(), !pStructure->GetStructurePane()->IsShowFields(), pStructure->GetStructurePane()->IsShowMacros());
	TickStructure(pTab);
}


//////////////////////////////////////////////////////////////////////////
//
// structure:macros:
// The Structure tool window's menu's Show Macros.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewStructureMacros(const char*, Ptr<CIDEEditorTab> pTab)
{
	Ptr<CIDEStructure>	pStructure;

	pStructure = mpcContent->GetStructure();
	pStructure->SetStructureSettings(pStructure->GetStructurePane()->IsSortByName(), pStructure->GetStructurePane()->IsShowFields(), !pStructure->GetStructurePane()->IsShowMacros());
	TickStructure(pTab);
}


//////////////////////////////////////////////////////////////////////////
//
// The active editor's Find bar, NULL if it is closed, once the window is
// laid out and the find has caught up, as once the window has ticked.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CIDEFindBar> CIDEScript::TickFindBar(Ptr<CIDEEditorTab> pTab)
{
	Ptr<CIDEFindBar>	pBar;

	pBar = pTab->GetFindBar();
	mpcContent->GetWindow()->Layout();
	mpcContent->GetFind()->Poll();
	return pBar;
}


//////////////////////////////////////////////////////////////////////////
//
// printfindbar (with a file open):
// The active editor's Find bar as it is once the window has ticked ("Find bar: [text] 2 of 5 case", or "Find bar:
// closed"), with its marks on the scroll bar counted.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrintfindbar(const char*, Ptr<CIDEEditorTab> pTab)
{
	Ptr<CIDEFindBar>	pBar;
	CChars				szShown;

	pBar = TickFindBar(pTab);
	szShown.Init();
	if (pBar.IsNotNull())
	{
		pBar->Print(&szShown);
	}
	else
	{
		szShown.Append("Find bar: closed");
	}
	printf("%s, %d marks\n", szShown.Text(), (int)CountScrollMarks(pTab, IDE_FIND_MARKS));
	szShown.Kill();
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// findbar:<...> (with a file open):
// The active editor's Find bar, once the window has ticked: findbar:text:<text> and findbar:replace:<text> set its
// fields as if typed, findbar:case, :words, :regex and :selection click its ticks, findbar:replaceone and
// findbar:replaceall its buttons.  Nothing if it is closed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewFindbar(const char* szArgument, Ptr<CIDEEditorTab> pTab)
{
	Ptr<CIDEFindBar>	pBar;
	const char*			szText;

	pBar = TickFindBar(pTab);
	if (pBar.IsNull())
	{
		return;
	}
	if ((szText = FindIDEStepArgument(szArgument, "text:")) != NULL)
	{
		pBar->SetFindText(szText);
	}
	else if ((szText = FindIDEStepArgument(szArgument, "replace:")) != NULL)
	{
		pBar->SetReplaceText(szText);
	}
	else if (StringCompare(szArgument, "replaceone") == 0)
	{
		pBar->ReplaceCurrent();
	}
	else if (StringCompare(szArgument, "replaceall") == 0)
	{
		pBar->ReplaceAll();
	}
	else if (pBar->GetTick(szArgument).IsNotNull())
	{
		pBar->GetTick(szArgument)->Toggle();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// glyphclick:<line>[:alt]:
// A click in the line's glyph column (from 1), with Alt held if ":alt": its breakpoint put on or taken off, or
// disabled or enabled.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewGlyphclick(const char* szArgument, Ptr<CIDEEditorTab> pTab)
{
	size	uiLine;

	uiLine = (size)atoi(szArgument);
	if ((uiLine < 1) || (uiLine > pTab->GetEditor()->NumLines()))
	{
		printf("No line %d to click\n", (int)uiLine);
		fflush(stdout);
		return;
	}
	mpcContent->GetBreakpoints()->ClickGlyph(pTab, uiLine - 1, strstr(szArgument, ":alt") != NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// printglyphs (with a file open):
// The active editor's glyph column, each line that has a glyph with what is drawn there: "Glyphs: 37[circle, arrow]
// 39[circle outline] 72[diamond]".  Its background (a cell, a circle or a diamond, an outline if it isn't filled), then
// an arrow or its character if it isn't a space.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrintglyphs(const char*, Ptr<CIDEEditorTab> pTab)
{
	SCodeEditorGlyph*	psGlyph;
	size				uiLine;
	const char*			szSeparator;

	printf("Glyphs:");
	for (uiLine = 0; uiLine < pTab->GetEditor()->NumLines(); uiLine++)
	{
		psGlyph = pTab->GetCodeEditor()->GetLineGlyph(uiLine);
		if (psGlyph)
		{
			printf(" %d[", (int)uiLine + 1);
			szSeparator = "";
			if (psGlyph->bBackground)
			{
				printf("%s%s", (psGlyph->eShape == TAS_Circle) ? "circle" : ((psGlyph->eShape == TAS_Diamond) ? "diamond" : "cell"), (psGlyph->iThickness > 0) ? " outline" : "");
				szSeparator = ", ";
			}
			if (psGlyph->bArrow)
			{
				printf("%sarrow", szSeparator);
			}
			else if (psGlyph->cGlyph != ' ')
			{
				printf("%s'%c'", szSeparator, psGlyph->cGlyph);
			}
			printf("]");
		}
	}
	printf("\n");
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// printline:<...> (with a file open):
// printline:<line>: that line of the active editor's text, from 1, as "Line 23: [its text]".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrintline(const char* szArgument, Ptr<CIDEEditorTab> pTab)
{
	Ptr<CTextArea>	pEditor;
	CChars			szLine;
	size			uiLine;

	pEditor = pTab->GetEditor();
	uiLine = (size)atoi(szArgument);
	szLine.Init();
	if ((uiLine >= 1) && (uiLine <= pEditor->NumLines()))
	{
		szLine.Append(&pEditor->GetText()[pEditor->GetLineStart(uiLine - 1)], pEditor->GetLineEnd(uiLine - 1) - pEditor->GetLineStart(uiLine - 1));
	}
	printf("Line %d: [%s]\n", (int)uiLine, szLine.Text());
	szLine.Kill();
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// selectto:<...> (with a file open):
// selectto:<line>:<column>: the active editor's text selected from its caret to that place, both from 1.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewSelectto(const char* szArgument, Ptr<CIDEEditorTab> pTab)
{
	Ptr<CTextArea>	pEditor;
	size			uiLine;
	size			uiColumn;
	size			uiTo;

	if (ReadScriptPlace(szArgument, &uiLine, &uiColumn))
	{
		pEditor = pTab->GetEditor();
		uiTo = pTab->FindPosition((int)uiLine - 1, (int)uiColumn - 1);
		pEditor->Select(pEditor->GetCaretPosition(), uiTo);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// printmarks (with a file open):
// The active editor's line marks, once the window has ticked: "Marks: 3 usages kept, overrides 12[^] 23[v],
// 7 scroll marks": the usages kept highlighted, its gutter's override column and its scroll bar's marks.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrintmarks(const char*, Ptr<CIDEEditorTab> pTab)
{
	SCodeEditorGlyph*	psIcon;
	size				uiLine;

	pTab->GetOutline();
	mpcContent->GetEditedFiles()->UpdateEditedTabsNow();
	mpcContent->GetWindow()->Layout();
	mpcContent->GetMarks()->Poll();
	printf("Marks: %d usages kept, overrides", mpcContent->GetMarks()->HasKeptUsages(pTab) ? (int)mpcContent->GetMarks()->NumKeptUsages() : 0);
	for (uiLine = 0; uiLine < pTab->GetEditor()->NumLines(); uiLine++)
	{
		psIcon = pTab->GetCodeEditor()->GetLineIcon(IDE_GUTTER_OVERRIDES, uiLine);
		if (psIcon)
		{
			printf(" %d[%c]", (int)uiLine + 1, psIcon->cGlyph);
		}
	}
	printf(", %d scroll marks\n", (int)(CountScrollMarks(pTab, IDE_USAGES_MARKS) + CountScrollMarks(pTab, IDE_CHANGE_ADDED_MARKS) + CountScrollMarks(pTab, IDE_CHANGE_MODIFIED_MARKS) + CountScrollMarks(pTab, IDE_CHANGE_REMOVED_MARKS)));
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// printproblemmarks (with a file open):
// The active editor's problems' marks: "Problem marks: 2 error, 1 warning scroll marks", then "Underlined
// errors: [giMissing] [;]" and "Underlined warnings: [Get]", the text each underline is under.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrintproblemmarks(const char*, Ptr<CIDEEditorTab> pTab)
{
	Ptr<CTextArea>	pProblemEditor;
	STextRange*		psRange;
	CChars			szUnder;
	size			uiLayer;
	size			j;
	int				k;

	pProblemEditor = pTab->GetEditor();
	printf("Problem marks: %d error, %d warning scroll marks\n", (int)CountScrollMarks(pTab, IDE_PROBLEM_ERROR_MARKS), (int)CountScrollMarks(pTab, IDE_PROBLEM_WARNING_MARKS));
	for (k = 0; k < 2; k++)
	{
		printf("Underlined %s:", (k == 0) ? "errors" : "warnings");
		uiLayer = pTab->GetProblemLayer(k == 1);
		for (j = 0; (uiLayer != MAX_SIZE) && (j < pProblemEditor->NumHighlightRanges(uiLayer)); j++)
		{
			psRange = pProblemEditor->GetHighlightRange(uiLayer, j);
			szUnder.Init();
			szUnder.AppendSubString(pProblemEditor->GetText(), psRange->uiStart, psRange->uiEnd);
			printf(" [%s]", szUnder.Text());
			szUnder.Kill();
		}
		printf("\n");
	}
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// overrideclick:<...> (with a file open):
// overrideclick:<line>: as a press on the gutter's override mark beside that line, from 1.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewOverrideclick(const char* szArgument, Ptr<CIDEEditorTab> pTab)
{
	SInt32Vec2	sIcon;

	sIcon.Init(IDE_GUTTER_OVERRIDES, atoi(szArgument) - 1);
	mpcContent->GetMarks()->IconClicked(&pTab->GetCodeEditor(), sIcon);
}


//////////////////////////////////////////////////////////////////////////
//
// gotolist:<...>:
// gotolist:<tab>:<pattern>: as HCP65_IDE_GOTO, here: the Go to dialog's results for the pattern on that tab are
// printed, with what its preview shows, and the first is chosen.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewGotolist(const char* szArgument, Ptr<CIDEEditorTab>)
{
	RunGoTo(szArgument);
}


//////////////////////////////////////////////////////////////////////////
//
// printclipboard:
// What the clipboard has as text.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrintclipboard(const char*, Ptr<CIDEEditorTab>)
{
	CChars	szClip;

	szClip.Init();
	mpcContent->GetWindow()->GetClipboard()->GetText(&szClip);
	printf("Clipboard:\n%s\n", szClip.Text());
	szClip.Kill();
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// printfindselected:
// The Find tool window's selected row.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrintfindselected(const char*, Ptr<CIDEEditorTab>)
{
	CChars				szLine;
	Ptr<CTreeContainer>	pFindTree;

	pFindTree = mpcContent->GetFindWindow()->GetFindTree();
	szLine.Init();
	if (pFindTree.IsNotNull() && (pFindTree->GetSelectedNode() != TREE_NO_NODE))
	{
		pFindTree->GetNodeText(pFindTree->GetSelectedNode(), &szLine);
	}
	printf("Find selected: %s\n", szLine.Text());
	szLine.Kill();
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// printhierarchy:
// The Hierarchy tool window's chosen tab: "Hierarchy: Type: CShape (class hierarchy)" and its rows that can be
// seen, the selected one after a '>', a closed one with rows after a '+'.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrinthierarchy(const char*, Ptr<CIDEEditorTab>)
{
	CChars	szShown;

	szShown.Init();
	mpcContent->GetHierarchy()->Print(&szShown);
	printf("%s", szShown.Text());
	szShown.Kill();
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// printclassdiagram:
// The class diagram popup: "Class diagram: uses of CSquare" (or "users of"), "Centres: CSquare [CShape]" (the one
// shown in brackets), "Selected: CShape", "Hovered: CSquare" (the box under the pointer, or "(none)"), then each
// class's box, "  Ring 1: CShape"; "Class diagram: closed" if it isn't open.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrintclassdiagram(const char*, Ptr<CIDEEditorTab>)
{
	CChars	szShown;

	szShown.Init();
	mpcContent->GetClassDiagram()->Print(&szShown);
	printf("%s", szShown.Text());
	szShown.Kill();
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// classdiagramclick:<class> and classdiagramhover:<class>: the class
// diagram popup's box of the class pressed, as the pointer's button
// would, or the pointer only moved over it; the window laid out first.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewClassdiagramclick(const char* szArgument, Ptr<CIDEEditorTab>) { ClickClassDiagram(1, szArgument); }
void CIDEScript::ViewClassdiagramhover(const char* szArgument, Ptr<CIDEEditorTab>) { ClickClassDiagram(0, szArgument); }


//////////////////////////////////////////////////////////////////////////
//
// classdiagrammove:<dx>:<dy>: the class diagram popup's title bar dragged
// that far, as the pointer's button would, in four steps, the window laid
// out between them.  The first step only starts the title bar's drag, so
// the popup moves three quarters of the way.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewClassdiagrammove(const char* szArgument, Ptr<CIDEEditorTab>)
{
	int32	x;
	int32	y;
	int32	dx;
	int32	dy;
	int32	i;

	if (sscanf(szArgument, "%d:%d", &dx, &dy) != 2)
	{
		printf("Script step classdiagrammove:%s: it takes <dx>:<dy>\n", szArgument);
		fflush(stdout);
		return;
	}
	mpcContent->GetWindow()->Layout();
	if (!mpcContent->GetClassDiagram()->FindTitlePoint(&x, &y))
	{
		printf("Class diagram: no title bar\n");
		fflush(stdout);
		return;
	}
	mpcContent->GetWindow()->PointerMoved(x, y);
	mpcContent->GetWindow()->InputCommand(CIC_ActivateComponent, true);
	for (i = 1; i <= 4; i++)
	{
		mpcContent->GetWindow()->PointerMoved(x + dx * i / 4, y + dy * i / 4);
		mpcContent->GetWindow()->Layout();
	}
	//A real release of button 1 is only a click (CComponentInputDevice::InitMouse): what dragged ends its drag.
	mpcContent->GetWindow()->InputCommand(CIC_ExecuteComponent, true);
	mpcContent->GetWindow()->Layout();
}


//////////////////////////////////////////////////////////////////////////
//
// classdiagramtool:<caption>: the class diagram popup's toolbar button of
// that command clicked (Back, Forward).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewClassdiagramtool(const char* szArgument, Ptr<CIDEEditorTab>)
{
	if (mpcContent->GetClassDiagram()->GetToolbar().IsNull())
	{
		printf("Class diagram: no toolbar\n");
		fflush(stdout);
		return;
	}
	ClickToolbarButton(mpcContent->GetClassDiagram()->GetToolbar(), szArgument);
}


//////////////////////////////////////////////////////////////////////////
//
// classdiagramclose: the class diagram popup's cross clicked.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewClassdiagramclose(const char*, Ptr<CIDEEditorTab>)
{
	int32	x;
	int32	y;

	mpcContent->GetWindow()->Layout();
	if (!mpcContent->GetClassDiagram()->FindClosePoint(&x, &y))
	{
		printf("Class diagram: no close button\n");
		fflush(stdout);
		return;
	}
	mpcContent->GetWindow()->PointerMoved(x, y);
	mpcContent->GetWindow()->InputCommand(CIC_ActivateComponent, true);
	mpcContent->GetWindow()->InputCommand(CIC_ExecuteComponent, true);
}


void CIDEScript::ClickClassDiagram(int32 iClicks, const char* szKey)
{
	int32	x;
	int32	y;
	int32	i;

	if (mpcContent->GetWindow()->IsLayoutDirty())
	{
		mpcContent->GetWindow()->Layout();
	}
	if (!mpcContent->GetClassDiagram()->FindBoxPoint(szKey, &x, &y))
	{
		printf("Class diagram: no box of %s\n", szKey);
		fflush(stdout);
		return;
	}
	mpcContent->GetWindow()->PointerMoved(x, y);
	for (i = 0; i < iClicks; i++)
	{
		mpcContent->GetWindow()->InputCommand(CIC_ActivateComponent, true);
		mpcContent->GetWindow()->InputCommand(CIC_ExecuteComponent, true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// hierarchyexpand:<...>:
// hierarchyexpand:<name>: the first closed row with that name opened, as its chevron's press opens it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewHierarchyexpand(const char* szArgument, Ptr<CIDEEditorTab>)
{
	if (!mpcContent->GetHierarchy()->ExpandRow(szArgument))
	{
		printf("No hierarchy row [%s] to open.\n", szArgument);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// hierarchytool:<...>:
// hierarchytool:<caption>: that button of the Hierarchy tool window's toolbar clicked.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewHierarchytool(const char* szArgument, Ptr<CIDEEditorTab>)
{
	ClickPaneTool(mpcContent->GetHierarchy()->GetResultsPane(), szArgument);
}


//////////////////////////////////////////////////////////////////////////
//
// printhierarchytoolbar.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrinthierarchytoolbar(const char*, Ptr<CIDEEditorTab>)
{
	PrintPaneToolbar(mpcContent->GetHierarchy()->GetResultsPane());
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// hierarchyscopemenu:
// The Hierarchy toolbar's Scope menu's items, after it was opened (hierarchytool:Scope).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewHierarchyscopemenu(const char*, Ptr<CIDEEditorTab>)
{
	Ptr<CMenuContainer>	pMenu;
	CChars				szItems;
	size				i;

	pMenu = mpcContent->GetHierarchy()->GetScopeMenu();
	szItems.Init();
	for (i = 0; pMenu.IsNotNull() && (i < pMenu->NumItems()); i++)
	{
		szItems.Append((i > 0) ? ", " : "");
		szItems.Append(pMenu->GetItem(i)->GetText());
	}
	printf("Hierarchy scope menu%s: %s\n", (pMenu.IsNotNull() && pMenu->IsOpen()) ? " (open)" : "", szItems.Text());
	szItems.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// hierarchyscopemenu:<...>:
// hierarchyscopemenu:<n>: that item of the Hierarchy toolbar's Scope menu clicked, from 0.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewHierarchyscopemenuArg(const char* szArgument, Ptr<CIDEEditorTab>)
{
	Ptr<CMenuContainer>	pMenu;

	pMenu = mpcContent->GetHierarchy()->GetScopeMenu();
	if (pMenu.IsNotNull() && ((size)atoi(szArgument) < pMenu->NumItems()))
	{
		mpcContent->GetHierarchy()->ScopeMenuClicked(&pMenu->GetItem((size)atoi(szArgument)));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// hierarchytabs:
// The Hierarchy tool window's tabs, the chosen one after a '>'.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewHierarchytabs(const char*, Ptr<CIDEEditorTab>)
{
	size					i;
	Ptr<CTabbedContainer>	pTabs;

	pTabs = mpcContent->GetHierarchy()->GetTabs()->GetTabs();
	printf("Hierarchy tabs:");
	for (i = 0; i < pTabs->NumTabs(); i++)
	{
		printf("%s %s%s", (i > 0) ? "," : "", (pTabs->GetTab(i) == pTabs->GetSelected()) ? ">" : "", pTabs->GetTab(i)->GetText());
	}
	printf("\n");
}


//////////////////////////////////////////////////////////////////////////
//
// printinfo:
// The name underlined as a link with its declaration, and the popup over the caret's line: "Link: [Area] ...",
// "Info: parameters" and its rows, what is bold in square brackets; then Quick Documentation
// ("Documentation: [Area]" and its lines, what goes somewhere in square brackets) and the tool tip of the name
// the pointer rests on ("Tip: [Area] ...").
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrintinfo(const char*, Ptr<CIDEEditorTab>)
{
	CChars	szShown;

	mpcContent->GetLinkInfo()->Poll();
	mpcContent->GetParameterInfo()->Poll();
	mpcContent->GetQuickDocumentation()->Poll(GetDebugTickCount());
	szShown.Init();
	mpcContent->GetLinkInfo()->Print(&szShown);
	mpcContent->GetParameterInfo()->Print(&szShown);
	mpcContent->GetQuickDocumentation()->Print(&szShown);
	printf("%s", szShown.Text());
	szShown.Kill();
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// pointer:<...>:
// pointer:<line>:<column>, from 1: the pointer put over the active editor's character there, which should be
// in view, as a person would move it (nothing pressed).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPointer(const char* szArgument, Ptr<CIDEEditorTab>)
{
	int32	x;
	int32	y;

	if (FindEditorPoint(szArgument, false, &x, &y))
	{
		mpcContent->GetWindow()->PointerMoved(x, y);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// linkhover:<...> (with a file open):
// linkhover:<line>:<column>, from 1: as Control held with the pointer on that character; linkhover:off lets go.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewLinkhover(const char* szArgument, Ptr<CIDEEditorTab> pTab)
{
	Ptr<CTextArea>	pEditor;
	size			uiLine;
	size			uiColumn;

	if (StringCompare(szArgument, "off") == 0)
	{
		mpcContent->GetLinkInfo()->HoldLink(false);
	}
	else if (ReadScriptPlace(szArgument, &uiLine, &uiColumn))
	{
		pEditor = pTab->GetEditor();
		uiLine--;
		if (uiLine < pEditor->NumLines())
		{
			mpcContent->GetLinkInfo()->HoldLink(true);
			mpcContent->GetLinkInfo()->ShowLinkAt(pTab, pEditor->GetLineStart(uiLine) + uiColumn - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// printcompletion:
// Completion's list: "Completion: member [Get] 2 rows" and its rows, the selected one marked
// (CIDECompletion::Print), as it is once it has followed what was typed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrintcompletion(const char*, Ptr<CIDEEditorTab>)
{
	CChars	szShown;

	mpcContent->GetCompletion()->Poll();
	szShown.Init();
	mpcContent->GetCompletion()->Print(&szShown);
	printf("%s", szShown.Text());
	szShown.Kill();
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// tiphover:<...> (with a file open):
// tiphover:<line>:<column>, from 1: as the pointer resting on that character; tiphover:off takes it away.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewTiphover(const char* szArgument, Ptr<CIDEEditorTab> pTab)
{
	Ptr<CTextArea>	pEditor;
	size			uiLine;
	size			uiColumn;

	if (StringCompare(szArgument, "off") == 0)
	{
		mpcContent->GetQuickDocumentation()->HoldTip(false);
	}
	else if (ReadScriptPlace(szArgument, &uiLine, &uiColumn))
	{
		pEditor = pTab->GetEditor();
		uiLine--;
		if (uiLine < pEditor->NumLines())
		{
			mpcContent->GetQuickDocumentation()->HoldTip(true);
			mpcContent->GetQuickDocumentation()->ShowTipAt(pTab, pEditor->GetLineStart(uiLine) + uiColumn - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// docpress:<...>:
// docpress:<n>: as a press on the nth part of Quick Documentation that goes somewhere, from 0 (where the
// symbol is declared; the pages follow).  It is acted on at the next tick, as a press is.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewDocpress(const char* szArgument, Ptr<CIDEEditorTab>)
{
	if (!mpcContent->GetQuickDocumentation()->PressDocumentationLink((size)atoi(szArgument)))
	{
		printf("Quick Documentation has no part %s to press\n", szArgument);
	}
	else
	{
		mpcContent->GetQuickDocumentation()->Poll(GetDebugTickCount());
	}
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// printtoolwindows:
// The tool windows, where each is and which has the keys, the docked groups' places and sizes, the last to
// have had the keys and what Hide All Tool Windows hid (CIDEToolWindows::Print).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrinttoolwindows(const char*, Ptr<CIDEEditorTab>)
{
	CChars	szShown;

	szShown.Init();
	mpcContent->GetToolWindows()->Print(&szShown);
	printf("%s", szShown.Text());
	szShown.Kill();
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// printrecent:
// The recent files, most recent first, and the edit locations: "Recent files: Shapes.cpp, Main.cpp:1 (closed)",
// "Edit locations: 2 at 1".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrintrecent(const char*, Ptr<CIDEEditorTab>)
{
	CChars	szShown;

	szShown.Init();
	mpcContent->GetRecent()->Print(&szShown);
	mpcContent->GetNavigationHistory()->PrintEdits(&szShown);
	printf("%s", szShown.Text());
	szShown.Kill();
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// switcher:hold:
// The Switcher as Control+Tab with Control held: it stays open (command:Window.Switcher then steps it on).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewSwitcherHold(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetSwitcher()->OpenSwitcher(false, true);
}


//////////////////////////////////////////////////////////////////////////
//
// switcher:close:
// Delete in the Switcher: the selected row's file is closed (at the next tick) and the Switcher stays open.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewSwitcherClose(const char*, Ptr<CIDEEditorTab>)
{
	if (!mpcContent->GetSwitcher()->CloseSwitcherFile())
	{
		printf("Switcher: nothing to close\n");
		fflush(stdout);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// switcher:release:
// Control let go: the Switcher's selected row is chosen.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewSwitcherRelease(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetSwitcher()->ChooseSelected();
}


//////////////////////////////////////////////////////////////////////////
//
// printbookmarks:
// The bookmarks as the Bookmarks tool window lists them ("Bookmarks: 2", "  Shapes.cpp:12 [1]"), then the
// active editor's gutter's bookmark column ("Bookmark gutter: 4[ ] 12[1]") and how many marks its scroll bar has.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrintbookmarks(const char*, Ptr<CIDEEditorTab> pTab)
{
	CChars				szShown;
	SCodeEditorGlyph*	psIcon;
	size				uiLine;

	mpcContent->GetWindow()->Layout();
	mpcContent->GetBookmarks()->Poll(GetDebugTickCount());
	szShown.Init();
	mpcContent->GetBookmarks()->Print(&szShown);
	printf("%s", szShown.Text());
	szShown.Kill();
	if (pTab.IsNotNull())
	{
		printf("Bookmark gutter:");
		for (uiLine = 0; uiLine < pTab->GetEditor()->NumLines(); uiLine++)
		{
			psIcon = pTab->GetCodeEditor()->GetLineIcon(IDE_GUTTER_BOOKMARKS, uiLine);
			if (psIcon)
			{
				printf(" %d[%c]", (int)uiLine + 1, psIcon->cGlyph);
			}
		}
		printf(", %d marks\n", (int)CountScrollMarks(pTab, IDE_BOOKMARK_MARKS));
	}
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// scroll:<...>:
// scroll:<line>: the active editor's view scrolled so that line is its first, and laid out so.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewScroll(const char* szArgument, Ptr<CIDEEditorTab> pTab)
{
	CInt32Rect	cLine;

	if (pTab.IsNotNull() && pTab->GetEditor()->GetLineBounds((size)(atoi(szArgument) - 1), &cLine))
	{
		pTab->GetPane()->SetScrollPosition(0, cLine.GetTop());
		mpcContent->GetWindow()->Layout();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// printpreview:
// The active tab's preview: "Preview: <layout>, top line <n>, editor top line <n>, caret line <n>" (from 1), its
// document's blocks (CRichDocument::Print: kind, source lines from 0, level, title, runs with their style and link),
// the page's links ("Link <n>: <kind> <target> -> <file>:<line>", a reference's error, a page link's anchor) and how
// many runs and code colours are coloured, then each diagram drawn ("Diagram drawn: <boxes> boxes, <lines> lines,
// <direction>, fits|too wide"); "Preview: none" for a tab without one, "Preview: not parsed" before the edits thread
// has parsed it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrintpreview(const char*, Ptr<CIDEEditorTab> pTab)
{
	Ptr<CIDEMarkdownPreview>	pPreview;
	CMarkdownDocument*			pcMarkdown;
	CRichDocument*				pcDocument;
	SMarkdownLinkTarget*		psLink;
	CChars						szText;
	size						i;
	size						uiRuns;
	size						uiColours;
	int32						iLineHeight;
	static const char*			aszKinds[] = { "reference", "page", "anchor", "external", "image" };

	pPreview = pTab->GetPreview();
	if (pPreview.IsNull())
	{
		printf("Preview: none\n");
		fflush(stdout);
		return;
	}
	pcMarkdown = pPreview->GetMarkdown();
	pcDocument = pPreview->GetView()->GetDocument();
	if ((pcMarkdown == NULL) || (pcDocument == NULL))
	{
		printf("Preview: not parsed\n");
		fflush(stdout);
		return;
	}

	iLineHeight = pTab->GetEditor()->GetFont()->GetLineHeight();
	printf("Preview: %s, top line %d, editor top line %d, caret line %d\n", CIDEMarkdownPreview::GetLayoutName(pPreview->GetLayout()),
		   pPreview->IsPreviewShown() ? pPreview->GetView()->GetTopLine() + 1 : 0,
		   pPreview->IsEditorShown() ? (int)(pTab->GetPane()->GetScrollPosition().y / ((iLineHeight > 0) ? iLineHeight : 1)) + 1 : 0,
		   (int)pTab->GetEditor()->FindLine(pTab->GetEditor()->GetCaretPosition()) + 1);
	szText.Init();
	pcDocument->Print(&szText);
	printf("%s", szText.Text());
	szText.Kill();

	for (i = 0; i < pcMarkdown->NumLinks(); i++)
	{
		psLink = pcMarkdown->GetLink(i);
		printf("Link %d: %s %s", (int)i, aszKinds[psLink->eKind], psLink->szTarget.Text());
		if ((psLink->eKind == MLK_Reference) && (psLink->eReference == MR_Error))
		{
			printf(" error: %s", psLink->szMessage.Text());
		}
		else if ((psLink->eKind == MLK_Reference) || (psLink->eKind == MLK_Page) || (psLink->eKind == MLK_Image))
		{
			printf(" -> %s", psLink->bFound ? FindPathFileName(psLink->szFile.Text()) : "not found");
			if (psLink->eKind == MLK_Reference)
			{
				printf(":%d", psLink->iTargetLine);
			}
		}
		if (!psLink->szAnchor.Empty())
		{
			printf(" #%s", psLink->szAnchor.Text());
		}
		printf("\n");
	}

	uiRuns = 0;
	uiColours = 0;
	CountPreviewColours(pcDocument->GetRoot(), &uiRuns, &uiColours);
	printf("Preview coloured: %d runs, %d code colours\n", (int)uiRuns, (int)uiColours);
	PrintPreviewDiagrams(pPreview->GetView());
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// Each flowchart drawn in the component and its children, in order.
//
//////////////////////////////////////////////////////////////////////////
static void PrintPreviewDiagrams(Ptr<CComponent> pComponent)
{
	Ptr<CRichDiagram>		pChart;
	CDiagram*				pcDiagram;
	size					i;
	static const char*		aszDirections[] = { "left to right", "right to left", "top to bottom", "bottom to top" };

	if (StringCompare(pComponent.ClassName(), "CRichDiagram") == 0)
	{
		pChart = pComponent;
		pcDiagram = pChart->GetDiagram();
		printf("Diagram drawn: %d boxes, %d lines, %s, %s\n", (int)pcDiagram->NumBoxes(), (int)pcDiagram->NumLines(),
			   aszDirections[pChart->GetLaidOutDirection()], pChart->Fits() ? "fits" : "too wide");
		return;
	}
	for (i = 0; i < pComponent->NumComponents(); i++)
	{
		PrintPreviewDiagrams(pComponent->GetComponent(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many of a block's runs, and its children's, have colours of their
// own, and how many colours are over its code.
//
//////////////////////////////////////////////////////////////////////////
static void CountPreviewColours(CRichBlock* pcBlock, size* puiRuns, size* puiColours)
{
	size	i;

	for (i = 0; i < pcBlock->NumRuns(); i++)
	{
		if (pcBlock->GetRun(i)->bColour)
		{
			(*puiRuns)++;
		}
	}
	*puiColours += pcBlock->asColours.NumElements();
	for (i = 0; i < pcBlock->NumChildren(); i++)
	{
		CountPreviewColours(pcBlock->GetChild(i), puiRuns, puiColours);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// previewlink:<...>:
// previewlink:<text>: as a press on the active tab's preview's first link whose run's text is <text>.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPreviewlink(const char* szArgument, Ptr<CIDEEditorTab> pTab)
{
	Ptr<CIDEMarkdownPreview>	pPreview;
	CRichDocument*				pcDocument;
	int32						iLink;

	pPreview = pTab->GetPreview();
	pcDocument = pPreview.IsNotNull() ? pPreview->GetView()->GetDocument() : NULL;
	iLink = pcDocument ? FindPreviewLink(pcDocument->GetRoot(), szArgument) : -1;
	if (iLink < 0)
	{
		printf("The preview has no link %s\n", szArgument);
		fflush(stdout);
		return;
	}
	mpcContent->GetMarkdownPreviews()->LinkPressed(&pPreview->GetView(), pcDocument->GetLink(iLink));
}


//////////////////////////////////////////////////////////////////////////
//
// inspectionlink:<text>:
// As a press on the first link whose run's text is <text> in the report of
// the check selected in the Inspection Results tab.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewInspectionlink(const char* szArgument, Ptr<CIDEEditorTab>)
{
	Ptr<CRichView>	pReport;
	CRichDocument*	pcDocument;
	int32			iLink;

	pReport = mpcContent->GetInspectionResults()->GetDetail()->GetReport();
	pcDocument = pReport.IsNotNull() ? pReport->GetDocument() : NULL;
	iLink = pcDocument ? FindPreviewLink(pcDocument->GetRoot(), szArgument) : -1;
	if (iLink < 0)
	{
		printf("The report has no link %s\n", szArgument);
		fflush(stdout);
		return;
	}
	pReport->GetLinkEvent()->Call(&pReport, pcDocument->GetLink(iLink));
}


//////////////////////////////////////////////////////////////////////////
//
// inspectionlinkmenu:<text>:
// The right button on that link of the report, scrolled to, and the menu it
// opens printed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewInspectionlinkmenu(const char* szArgument, Ptr<CIDEEditorTab>)
{
	Ptr<CRichView>	pReport;
	CTextArea*		pcArea;
	CRichBlock*		pcBlock;
	SRichRun*		psRun;
	size			uiArea;
	size			uiPosition;
	size			i;
	int32			x;
	int32			y;
	CInt32Rect		cRect;

	pReport = mpcContent->GetInspectionResults()->GetDetail()->GetReport();
	mpcContent->GetWindow()->Layout();
	for (uiArea = 0; pReport.IsNotNull() && (uiArea < pReport->NumTextAreas()); uiArea++)
	{
		pcArea = pReport->GetTextArea(uiArea);
		pcBlock = pReport->GetTextAreaBlock(uiArea);
		for (i = 0; i < pcBlock->NumRuns(); i++)
		{
			psRun = pcBlock->GetRun(i);
			if ((psRun->iLink < 0) || (psRun->uiLength != strlen(szArgument)) || (memcmp(pcBlock->szText.Text() + psRun->uiStart, szArgument, psRun->uiLength) != 0))
			{
				continue;
			}
			cRect.Init(pcArea->GetPosition().x, pcArea->GetPosition().y, pcArea->GetPosition().x + pcArea->GetActualSize().x, pcArea->GetPosition().y + pcArea->GetActualSize().y);
			pReport->GetScrollPane()->ScrollToShow(&cRect);
			mpcContent->GetWindow()->Layout();
			for (y = 2; y < pcArea->GetActualSize().y; y += 4)
			{
				for (x = 2; x < pcArea->GetActualSize().x; x += 4)
				{
					if (pcArea->FindCharacterAt(x, y, &uiPosition) && (uiPosition >= psRun->uiStart) && (uiPosition < psRun->uiStart + psRun->uiLength))
					{
						mpcContent->GetWindow()->PointerMoved(pcArea->GetPosition().x + x, pcArea->GetPosition().y + y);
						mpcContent->GetWindow()->InputCommand(CIC_ContextMenu, true);
						PrintOpenMenu("Link", pReport->GetLinkMenu());
						return;
					}
				}
			}
		}
	}
	printf("The report has no link %s\n", szArgument);
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// inspectionlinkclick:<item>:
// That item of the link menu clicked.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewInspectionlinkclick(const char* szArgument, Ptr<CIDEEditorTab>)
{
	Ptr<CRichView>	pReport;

	pReport = mpcContent->GetInspectionResults()->GetDetail()->GetReport();
	if (pReport.IsNull() || !ClickMenuItem(pReport->GetLinkMenu(), szArgument))
	{
		printf("The link menu has no %s to click\n", szArgument);
		fflush(stdout);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The link of the first run in pcBlock, or its children, whose text is
// szText; -1 if none.
//
//////////////////////////////////////////////////////////////////////////
static int32 FindPreviewLink(CRichBlock* pcBlock, const char* szText)
{
	size		i;
	SRichRun*	psRun;
	int32		iLink;

	for (i = 0; i < pcBlock->NumRuns(); i++)
	{
		psRun = pcBlock->GetRun(i);
		if ((psRun->iLink >= 0) && (psRun->uiLength == strlen(szText)) && (memcmp(pcBlock->szText.Text() + psRun->uiStart, szText, psRun->uiLength) == 0))
		{
			return psRun->iLink;
		}
	}
	for (i = 0; i < pcBlock->NumChildren(); i++)
	{
		iLink = FindPreviewLink(pcBlock->GetChild(i), szText);
		if (iLink >= 0)
		{
			return iLink;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// previewscroll:<...>:
// previewscroll:<line>: the active tab's preview scrolled as the user would, putting the source line (from 1) at its
// top, and laid out so.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPreviewscroll(const char* szArgument, Ptr<CIDEEditorTab> pTab)
{
	Ptr<CIDEMarkdownPreview>	pPreview;
	Ptr<CScrollPane>			pPane;

	pPreview = pTab->GetPreview();
	if (pPreview.IsNull())
	{
		return;
	}
	pPane = pPreview->GetView()->GetScrollPane();
	pPane->SetScrollPosition(pPane->GetScrollPosition().x, pPreview->GetView()->FindLineY(atoi(szArgument) - 1));
	mpcContent->GetWindow()->Layout();
}


//////////////////////////////////////////////////////////////////////////
//
// printprompt:
// The prompt that is open, Go to Line's or a bookmark's mnemonic's: "Prompt: <caption> [<text>] <what is
// wrong>", or "Prompt: none" if neither is.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrintprompt(const char*, Ptr<CIDEEditorTab>)
{
	Ptr<CPromptPopup>	pPrompt;

	pPrompt = mpcContent->GetNavigator()->GetPrompt();
	if (pPrompt.IsNull() || !pPrompt->IsOpen())
	{
		pPrompt = mpcContent->GetBookmarks()->GetPrompt();
	}
	if (pPrompt.IsNull() || !pPrompt->IsOpen())
	{
		printf("Prompt: none\n");
	}
	else
	{
		printf("Prompt: %s [%s] %s\n", pPrompt->GetCaption(), pPrompt->GetText(), pPrompt->GetProblem());
	}
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// printoutline (with a file open):
// What the active file declares, parsed now if it has been edited: "Outline: 12 entries" and a line for each
// (CIDEOutline::Print), or "Outline: none" if it couldn't be parsed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrintoutline(const char*, Ptr<CIDEEditorTab> pTab)
{
	CIDEOutline*	pcOutline;
	CChars			szOutline;

	pcOutline = pTab->GetOutline();
	if (pcOutline == NULL)
	{
		printf("Outline: none\n");
	}
	else
	{
		szOutline.Init();
		pcOutline->Print(&szOutline);
		printf("Outline: %d entries\n%s", (int)pcOutline->NumEntries(), szOutline.Text());
		szOutline.Kill();
	}
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// chooserbutton:
// The open chooser's button clicked ("Open in Find Window").
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewChooserbutton(const char*, Ptr<CIDEEditorTab>)
{
	if (mpcChooser && mpcChooser->IsOpen() && mpcChooser->GetPopup()->GetButton().IsNotNull())
	{
		mpcChooser->GetPopup()->GetButton()->Click();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// claudeclick:<...>.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewClaudeclick(const char* szArgument, Ptr<CIDEEditorTab>)
{
	ClickClaude(szArgument);
}


//////////////////////////////////////////////////////////////////////////
//
// claudetype:<...>:
// Typed to whatever has the keys, as a keyboard types: nothing is given them first.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewClaudetype(const char* szArgument, Ptr<CIDEEditorTab>)
{
	const char*	szTyped;

	for (szTyped = szArgument; *szTyped != '\0'; szTyped++)
	{
		mpcContent->GetWindow()->InputPrintable(*szTyped, true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// printclaude.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrintclaude(const char*, Ptr<CIDEEditorTab>)
{
	PrintClaude();
}


//////////////////////////////////////////////////////////////////////////
//
// printselected:
// The Find Usages tree's selected row, as "Selected: <its text>", or "Selected: none".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrintselected(const char*, Ptr<CIDEEditorTab>)
{
	Ptr<CTreeContainer>	pTree;
	CChars				szNode;

	pTree = mpcContent->GetUsages()->GetUsagesTree();
	szNode.Init();
	if (pTree->GetSelectedNode() != TREE_NO_NODE)
	{
		pTree->GetNodeText(pTree->GetSelectedNode(), &szNode);
	}
	printf("Selected: %s\n", szNode.Empty() ? "none" : szNode.Text());
	szNode.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// presseditor (with a file open):
// The pointer moved over the active editor, near the bottom of its view and away from a popup under the caret,
// and what a press there does to the popups done (CFocus::FocusClick): "Pressed: the editor", or what else was
// under the pointer.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPresseditor(const char*, Ptr<CIDEEditorTab> pTab)
{
	CInt32Rect		cBounds;
	Ptr<CComponent>	pUnder;

	mpcContent->GetWindow()->Layout();
	pTab->GetPane()->GetActualBounds(&cBounds);
	mpcContent->GetWindow()->PointerMoved((cBounds.GetLeft() + cBounds.GetRight()) / 2, cBounds.GetBottom() - 12);
	pUnder = mpcContent->GetWindow()->GetFocus()->GetMouseOverComponent();
	printf("Pressed: %s\n", (pUnder.IsNotNull() && pUnder->IsWithin(pTab->GetEditor())) ? "the editor" : "something else");
	mpcContent->GetWindow()->ClosePopupsOutside(pUnder);
}


//////////////////////////////////////////////////////////////////////////
//
// printrows:
// How many of the Find Usages tree's nodes can be seen (those in open nodes), as "Rows: <count>".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrintrows(const char*, Ptr<CIDEEditorTab>)
{
	printf("Rows: %d\n", (int)mpcContent->GetUsages()->GetUsagesTree()->NumRows());
}


//////////////////////////////////////////////////////////////////////////
//
// timeusagetree:
// How long the Find Usages tree takes with every node open, to measure the tree by: "Usage tree: 20006 rows,
// open 1700 ms, layout 1200 ms, paint 1300 ms, scroll 900 ms": from every node closed (and painted so), every
// node opened, the window laid out, the window painted, then the last row shown (laid out and painted again).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewTimeusagetree(const char*, Ptr<CIDEEditorTab>)
{
	Ptr<CTreeContainer>	pTree;
	int64				iStart;
	int64				iOpened;
	int64				iLaidOut;
	int64				iPainted;
	int64				iScrolled;

	pTree = mpcContent->GetUsages()->GetUsagesTree();
	pTree->CollapseAll();
	mpcContent->GetWindow()->Layout();
	mpcContent->GetWindow()->PaintNow();
	iStart = GetDebugTickCount();
	pTree->ExpandAll();
	iOpened = GetDebugTickCount();
	mpcContent->GetWindow()->Layout();
	iLaidOut = GetDebugTickCount();
	mpcContent->GetWindow()->PaintNow();
	iPainted = GetDebugTickCount();
	pTree->ShowRow(pTree->NumRows() - 1);
	mpcContent->GetWindow()->Layout();
	mpcContent->GetWindow()->PaintNow();
	iScrolled = GetDebugTickCount();
	printf("Usage tree: %d rows, open %d ms, layout %d ms, paint %d ms, scroll %d ms\n", (int)pTree->NumRows(), (int)(iOpened - iStart), (int)(iLaidOut - iOpened), (int)(iPainted - iLaidOut), (int)(iScrolled - iPainted));
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// printpopup:
// Control+B's usages chooser's rows, "Popup: <title> | <File.cpp:367>  <line> | ...", with how tall its rows'
// view and its rows are; or a menu's rows (Introduce Variable's, Remove Unused Variable's, Show Context Actions', or
// the editor's right-click menu's open submenu), "Popup: <row> | <row> ..."; or "Popup: none" if none is open.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrintpopup(const char*, Ptr<CIDEEditorTab>)
{
	Ptr<CMenuContainer>	pPopup;
	Ptr<CIDEChooser>	pUsages;
	Ptr<CChooserPopup>	pChooser;
	size				i;

	pUsages = mpcContent->GetUsages()->GetUsagesPopup();
	if (pUsages.IsNotNull() && pUsages->IsOpen())
	{
		pChooser = pUsages->GetPopup();
		printf("Popup: %s", pChooser->GetTitle());
		for (i = 0; i < pChooser->NumRows(); i++)
		{
			printf(" | %s  %s", pChooser->GetRowItem(i)->szLocation.Text(), pChooser->GetRowItem(i)->szName.Text());
		}
		printf("\n");
		mpcContent->GetWindow()->Layout();
		printf("Popup height: %d %s, the rows %d\n", pChooser->GetList()->GetParent()->GetActualSize().y,
			   (pChooser->GetList()->GetParent()->GetActualSize().y < pChooser->GetList()->GetActualSize().y) ? "scrolling" : "all shown", pChooser->GetList()->GetActualSize().y);
		fflush(stdout);
		return;
	}

	//Introduce Variable's expressions.
	pPopup = mpcContent->GetIntroduceVariable()->GetChooser();
	if (pPopup.IsNull() || !pPopup->IsOpen())
	{
		//Or Remove Unused Variable's side effects.
		pPopup = mpcContent->GetRemoveVariable()->GetChooser();
	}
	if (pPopup.IsNull() || !pPopup->IsOpen())
	{
		//Or Show Context Actions' refactorings.
		pPopup = mpcContent->GetContextActions()->GetPopup();
	}
	if ((pPopup.IsNull() || !pPopup->IsOpen()) && mpcContent->GetEditorMenu()->IsOpen())
	{
		//Or the right-click menu's open submenu (contextsubmenu:).
		pPopup = mpcContent->GetEditorMenu()->GetOpenSubMenu();
	}
	if (pPopup.IsNull() || !pPopup->IsOpen())
	{
		printf("Popup: none\n");
	}
	else
	{
		printf("Popup:");
		for (i = 0; i < pPopup->NumItems(); i++)
		{
			printf("%s %s", (i > 0) ? " |" : "", pPopup->GetItem(i)->GetText());
		}
		printf("\n");
		if (pPopup->GetParent().IsNotNull())
		{
			//What holds the menu (a scroll pane once its height is limited), as the window lays it out, and the menu:
			//"Popup height: 300 scrolling, the menu 2394".
			mpcContent->GetWindow()->Layout();
			printf("Popup height: %d %s, the menu %d\n", pPopup->GetParent()->GetActualSize().y, (pPopup->GetParent()->GetActualSize().y < pPopup->GetActualSize().y) ? "scrolling" : "all shown", pPopup->GetActualSize().y);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// printhistory:
// Back and Forward's places: "History: back [Calculator.cpp:367, ...] forward [...]".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrinthistory(const char*, Ptr<CIDEEditorTab>)
{
	CChars	szHistory;

	szHistory.Init();
	mpcContent->GetNavigationHistory()->Print(&szHistory);
	printf("History: %s\n", szHistory.Text());
	szHistory.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// printoccurrences:
// The active editor's selected text's other occurrences, as they are drawn: "Occurrences: <n> at <line>:<column>
// ...", lines and columns from 1, columns in bytes.  They are found at a tick after the selection changes.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrintoccurrences(const char*, Ptr<CIDEEditorTab> pTab)
{
	Ptr<CTextArea>	pEditor;
	size			i;

	if (pTab.IsNotNull())
	{
		pEditor = pTab->GetEditor();
		printf("Occurrences: %d at", (int)pEditor->NumOccurrences());
		for (i = 0; i < pEditor->NumOccurrences(); i++)
		{
			PrintPlace(pEditor, pEditor->GetOccurrence(i)->uiStart);
		}
		printf("\n");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// press:<...>.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPress(const char* szArgument, Ptr<CIDEEditorTab>)
{
	PressKey(szArgument, true);
}


//////////////////////////////////////////////////////////////////////////
//
// release:<...>.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewRelease(const char* szArgument, Ptr<CIDEEditorTab>)
{
	PressKey(szArgument, false);
}


//////////////////////////////////////////////////////////////////////////
//
// tap:<...>.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewTap(const char* szArgument, Ptr<CIDEEditorTab>)
{
	PressKey(szArgument, true);
	PressKey(szArgument, false);
}


//////////////////////////////////////////////////////////////////////////
//
// printview (with a file open):
// The lines of the active editor that are in view, and the caret's: "View: lines <first> to <last>, caret line
// <line>", from 1.  A line is in view if any of it is.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrintview(const char*, Ptr<CIDEEditorTab> pTab)
{
	Ptr<CTextArea>	pEditor;
	size			uiLine;
	CInt32Rect		cView;
	CInt32Rect		cLine;
	size			uiFirst;
	size			uiLast;

	//Laid out as the next paint would lay it out: only if something has asked for it.
	pEditor = pTab->GetEditor();
	if (mpcContent->GetWindow()->IsLayoutDirty())
	{
		mpcContent->GetWindow()->Layout();
	}
	uiFirst = 0;
	uiLast = 0;
	if (pEditor->GetScrollView(&cView))
	{
		for (uiLine = 0; uiLine < pEditor->NumLines(); uiLine++)
		{
			if (pEditor->GetLineBounds(uiLine, &cLine) && (pEditor->GetPosition().y + cLine.GetBottom() > cView.GetTop()) && (pEditor->GetPosition().y + cLine.GetTop() < cView.GetBottom()))
			{
				uiFirst = (uiFirst == 0) ? uiLine + 1 : uiFirst;
				uiLast = uiLine + 1;
			}
		}
	}
	printf("View: lines %d to %d, caret line %d\n", (int)uiFirst, (int)uiLast, (int)pEditor->FindLine(pEditor->GetCaretPosition()) + 1);
}


//////////////////////////////////////////////////////////////////////////
//
// printclipboardhistory:
// The clipboard's history, newest first: "Clipboard history: <n>" and each entry as " [<text>]".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrintclipboardhistory(const char*, Ptr<CIDEEditorTab>)
{
	size					i;
	Ptr<CClipboardHistory>	pHistory;

	pHistory = mpcContent->GetPasteHistory()->GetHistory();
	printf("Clipboard history: %d", (int)pHistory->NumEntries());
	for (i = 0; i < pHistory->NumEntries(); i++)
	{
		printf(" [%s]", pHistory->GetText(i));
	}
	printf("\n");
}


//////////////////////////////////////////////////////////////////////////
//
// keys:<...>:
// keys:<keys>, a command's keys ("Alt+Shift+Cursor Down"), as pressing them runs what they are bound to.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewKeys(const char* szArgument, Ptr<CIDEEditorTab>)
{
	mpcContent->GetWindow()->InputKeys(szArgument);
}


//////////////////////////////////////////////////////////////////////////
//
// printbox (with a file open):
// The active editor's box selection, each row's range as "[text]", or "Box: none".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrintbox(const char*, Ptr<CIDEEditorTab> pTab)
{
	CChars			szLine;
	size			i;
	CArrayTextRange	asRanges;
	STextRange*		psRange;

	if (!pTab->GetEditor()->IsBox())
	{
		printf("Box: none\n");
	}
	else
	{
		asRanges.Init();
		pTab->GetEditor()->GetBoxRanges(&asRanges);
		printf("Box:");
		for (i = 0; i < asRanges.NumElements(); i++)
		{
			psRange = asRanges.Get(i);
			szLine.Init();
			szLine.AppendSubString(pTab->GetEditor()->GetText(), psRange->uiStart, psRange->uiEnd);
			printf(" [%s]", szLine.Text());
			szLine.Kill();
		}
		printf("\n");
		asRanges.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// extend (with a file open):
// Extend Selection in the active editor, as Control+W: with the syntax parsed now if it is behind the text.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewExtend(const char*, Ptr<CIDEEditorTab> pTab)
{
	pTab->GetEditor()->ExtendSelection();
}


//////////////////////////////////////////////////////////////////////////
//
// shrink (with a file open).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewShrink(const char*, Ptr<CIDEEditorTab> pTab)
{
	pTab->GetEditor()->ShrinkSelection();
}


//////////////////////////////////////////////////////////////////////////
//
// printcaretusages:
// The usages of the symbol at the active editor's caret highlighted in it (CIDECaretUsages): "Caret usages: <n> at
// <line>:<column> ...", lines and columns from 1, columns in bytes, "w" after where it is declared.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrintcaretusages(const char*, Ptr<CIDEEditorTab> pTab)
{
	Ptr<CTextArea>	pEditor;
	size			i;

	if (pTab.IsNotNull())
	{
		STextOccurrenceRange*	psRange;

		pEditor = pTab->GetEditor();
		printf("Caret usages: %d at", (int)pEditor->NumOccurrenceRanges());
		for (i = 0; i < pEditor->NumOccurrenceRanges(); i++)
		{
			psRange = pEditor->GetOccurrenceRange(i);
			PrintPlace(pEditor, psRange->uiStart);
			printf("%s", psRange->bWrite ? "w" : "");
		}
		printf("\n");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// printselection:
// The active editor's selected text, as "Selection: [<text>] on line <caret's line, from 1>", or
// "Selection: none", and the line its caret line highlight is on.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrintselection(const char*, Ptr<CIDEEditorTab> pTab)
{
	CChars	szSelected;
	size	uiStart;
	size	uiEnd;

	szSelected.Init();
	if (pTab.IsNotNull() && pTab->GetEditor()->GetSelection(&uiStart, &uiEnd))
	{
		szSelected.AppendSubString(pTab->GetEditor()->GetText(), uiStart, uiEnd);
		printf("Selection: [%s] on line %d, caret line %d\n", szSelected.Text(), (int)pTab->GetEditor()->FindLine(uiEnd) + 1, (int)pTab->GetEditor()->GetCaretLine() + 1);
	}
	else
	{
		printf("Selection: none\n");
	}
	szSelected.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// select:<...>:
// select:<node>, from 0 in the order "usages" prints them: that row of the Find Usages tree selected.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewSelect(const char* szArgument, Ptr<CIDEEditorTab>)
{
	mpcContent->GetUsages()->GetUsagesTree()->SelectNode(atoi(szArgument));
}


//////////////////////////////////////////////////////////////////////////
//
// key:<...>:
// key:f4, key:space, key:enter, key:escape, key:down, key:up, key:documentend or key:documenthome: what the key gives (Jump to
// Source for F4, Control+End and Control+Home in an editor) to the focussed component and its parents.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewKey(const char* szArgument, Ptr<CIDEEditorTab>)
{
	const char*	szTyped;

	if (StringCompare(szArgument, "f4") == 0)
	{
		mpcContent->GetWindow()->InputCommand(CIC_JumpToSource, true);
	}
	else if ((szTyped = FindIDEStepArgument(szArgument, "type:")) != NULL)
	{
		//key:type:<characters>, each typed as its key would.
		//Completion sees each, as it does at the tick after each key.
		for (; *szTyped != '\0'; szTyped++)
		{
			mpcContent->GetWindow()->InputPrintable(*szTyped, true);
			mpcContent->GetCompletion()->Poll();
		}
	}
	else if (StringCompare(szArgument, "space") == 0)
	{
		mpcContent->GetWindow()->InputCommand(CIC_Space, true);
	}
	else if (StringCompare(szArgument, "enter") == 0)
	{
		mpcContent->GetWindow()->InputCommand(CIC_Enter, true);
	}
	else if (StringCompare(szArgument, "backspace") == 0)
	{
		mpcContent->GetWindow()->InputCommand(CIC_Backspace, true);
	}
	else if (StringCompare(szArgument, "escape") == 0)
	{
		mpcContent->GetWindow()->InputCommand(CIC_ClearSelection, true);
	}
	else if (StringCompare(szArgument, "down") == 0)
	{
		mpcContent->GetWindow()->InputCommand(CIC_Down, true);
	}
	else if (StringCompare(szArgument, "up") == 0)
	{
		mpcContent->GetWindow()->InputCommand(CIC_Up, true);
	}
	else if (StringCompare(szArgument, "documentend") == 0)
	{
		mpcContent->GetWindow()->InputCommand(CIC_DocumentEnd, true);
	}
	else if (StringCompare(szArgument, "documenthome") == 0)
	{
		mpcContent->GetWindow()->InputCommand(CIC_DocumentHome, true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// explorer.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewExplorer(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetSolutions()->ShowActiveFileInExplorer();
}


//////////////////////////////////////////////////////////////////////////
//
// explorerselect:<...>:
// explorerselect:<text>: the first node of Solution Explorer showing it selected (a project, by its name).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewExplorerselect(const char* szArgument, Ptr<CIDEEditorTab>)
{
	int32	iNode;
	CChars	szLine;
	bool	bFound;

	for (iNode = 0; iNode < mpcContent->GetExplorer()->GetTree()->NumNodes(); iNode++)
	{
		szLine.Init();
		mpcContent->GetExplorer()->GetTree()->GetNodeText(iNode, &szLine);
		bFound = szLine.Equals(szArgument);
		szLine.Kill();
		if (bFound)
		{
			mpcContent->GetExplorer()->GetTree()->SelectNode(iNode);
			break;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// explorermenu:
// The right button on Solution Explorer's selected row: the menu that opens, which is then closed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewExplorermenu(const char*, Ptr<CIDEEditorTab>)
{
	PrintExplorerMenuAt("Explorer", mpcContent->GetExplorer()->GetTree()->GetSelected(), 0);
}


//////////////////////////////////////////////////////////////////////////
//
// explorerspacemenu:
// The right button in Solution Explorer's space below its last row: the menu that opens, which is then closed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewExplorerspacemenu(const char*, Ptr<CIDEEditorTab>)
{
	PrintExplorerMenuAt("Explorer space", mpcContent->GetExplorer()->GetTree()->NumRows() - 1, 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The right button on Solution Explorer's row iRow, or iRowsBelow rows'
// heights under it: the menu that opens printed as szName's, then closed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::PrintExplorerMenuAt(const char* szName, int32 iRow, int32 iRowsBelow)
{
	Ptr<CTreeContainer>	pTree;
	int32				iTop;
	int32				iHeight;

	pTree = mpcContent->GetExplorer()->GetTree();
	mpcContent->GetWindow()->Layout();
	if (pTree->GetRowBounds(iRow, &iTop, &iHeight))
	{
		mpcContent->GetWindow()->PointerMoved(pTree->GetPosition().x + 10, iTop + iHeight / 2 + iRowsBelow * iHeight);
		mpcContent->GetWindow()->InputCommand(CIC_ContextMenu, true);
	}
	PrintOpenMenu(szName, mpcContent->GetSolutions()->GetExplorerMenu());
	mpcContent->GetSolutions()->GetExplorerMenu()->Close();
}


//////////////////////////////////////////////////////////////////////////
//
// caret:<...>:
// caret:<line>:<column>, from 1, as HCP65_IDE_CARET.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewCaret(const char* szArgument, Ptr<CIDEEditorTab>)
{
	size	uiLine;
	size	uiColumn;

	if (ReadScriptPlace(szArgument, &uiLine, &uiColumn))
	{
		mpcContent->GetDocuments()->SetCaretPlace((int)uiLine - 1, (int)uiColumn - 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// doubleclick:<...>.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewDoubleclick(const char* szArgument, Ptr<CIDEEditorTab>)
{
	ClickEditor(2, szArgument);
}


//////////////////////////////////////////////////////////////////////////
//
// tripleclick:<...>.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewTripleclick(const char* szArgument, Ptr<CIDEEditorTab>)
{
	ClickEditor(3, szArgument);
}


//////////////////////////////////////////////////////////////////////////
//
// controlclick:<...>.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewControlclick(const char* szArgument, Ptr<CIDEEditorTab>)
{
	ControlClickEditor(szArgument);
}


//////////////////////////////////////////////////////////////////////////
//
// gutterclick:<...>.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewGutterclick(const char* szArgument, Ptr<CIDEEditorTab>)
{
	ClickGutter(false, false, szArgument);
}


//////////////////////////////////////////////////////////////////////////
//
// guttermenu:<line>, from 1: the right button pressed through the window
// over the line's number in the active editor's gutter, then the
// gutter's menu printed ("Menu Gutter: Add Bookmark [Ctrl+F11], ...").
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewGuttermenu(const char* szArgument, Ptr<CIDEEditorTab>)
{
	if (PointAtGutter(false, szArgument))
	{
		mpcContent->GetWindow()->InputCommand(CIC_ContextMenu, true);
	}
	PrintOpenMenu("Gutter", mpcContent->GetBookmarks()->GetGutterMenu());
}


//////////////////////////////////////////////////////////////////////////
//
// guttermenuclick:<item>: the open gutter menu's item called that
// clicked ("Delete Bookmark").
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewGuttermenuclick(const char* szArgument, Ptr<CIDEEditorTab>)
{
	ClickMenuItem(mpcContent->GetBookmarks()->GetGutterMenu(), szArgument);
}


//////////////////////////////////////////////////////////////////////////
//
// shiftgutterclick:<...>.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewShiftgutterclick(const char* szArgument, Ptr<CIDEEditorTab>)
{
	ClickGutter(true, false, szArgument);
}


//////////////////////////////////////////////////////////////////////////
//
// changebarclick:<...>.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewChangebarclick(const char* szArgument, Ptr<CIDEEditorTab>)
{
	ClickGutter(false, true, szArgument);
}


//////////////////////////////////////////////////////////////////////////
//
// annotationclick:<line>, from 1: the active editor's annotation of the
// line clicked through the window (its commit's diff opens).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewAnnotationclick(const char* szArgument, Ptr<CIDEEditorTab>)
{
	if (!PointAtAnnotation(szArgument))
	{
		SayScriptStepProblem(mszRunningStep ? mszRunningStep : szArgument, "the active editor has no annotation on that line");
		return;
	}
	mpcContent->GetWindow()->InputCommand(CIC_ActivateComponent, true);
}


//////////////////////////////////////////////////////////////////////////
//
// annotationtip:<line>, from 1: the pointer over the line's annotation,
// then the tool tip it would show printed on one line, its line feeds
// as " / " ("Annotation tip: Commit: 1a2b3c4d / Author: ..."), or
// "Annotation tip: none".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewAnnotationtip(const char* szArgument, Ptr<CIDEEditorTab>)
{
	CChars	szTip;

	szTip.Init();
	if (PointAtAnnotation(szArgument) && mpcContent->GetDocuments()->GetActiveTab()->GetCodeEditor()->GetToolTip(&szTip))
	{
		szTip.Replace("\n", " / ");
		printf("Annotation tip: %s\n", szTip.Text());
	}
	else
	{
		printf("Annotation tip: none\n");
	}
	szTip.Kill();
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// annotationmenu:<line>, from 1: the right button pressed through the
// window over the line's annotation, then the gutter's menu printed
// ("Menu Gutter: Close Annotations, Copy Revision Number, Show Diff").
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewAnnotationmenu(const char* szArgument, Ptr<CIDEEditorTab>)
{
	if (PointAtAnnotation(szArgument))
	{
		mpcContent->GetWindow()->InputCommand(CIC_ContextMenu, true);
	}
	PrintOpenMenu("Gutter", mpcContent->GetBookmarks()->GetGutterMenu());
}


//////////////////////////////////////////////////////////////////////////
//
// printannotations: the active editor's annotations, a line's each
// between '|'s ("Annotations: |2026-01-02 Test||"), or "Annotations:
// none" without the column.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrintannotations(const char*, Ptr<CIDEEditorTab>)
{
	Ptr<CCodeEditor>	pEditor;
	size				uiLine;
	size				uiLines;

	if (!HasActiveTab() || !mpcContent->GetDocuments()->GetActiveTab()->GetCodeEditor()->HasAnnotations())
	{
		printf("Annotations: none\n");
		fflush(stdout);
		return;
	}
	pEditor = mpcContent->GetDocuments()->GetActiveTab()->GetCodeEditor();
	uiLines = mpcContent->GetDocuments()->GetActiveTab()->GetEditor()->NumLines();
	printf("Annotations: |");
	for (uiLine = 0; uiLine < uiLines; uiLine++)
	{
		printf("%s|", pEditor->GetLineAnnotation(uiLine));
	}
	printf("\n");
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// dragtext:<...>.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewDragtext(const char* szArgument, Ptr<CIDEEditorTab>)
{
	DragText(szArgument);
}


//////////////////////////////////////////////////////////////////////////
//
// reindexall:
// As saving a header does: everything indexed again, waited for, then the open files' edits.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewReindexall(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetEditedFiles()->ReindexAll();
	mpcContent->GetCodeModel()->WaitForIndexing();
	mpcContent->GetEditedFiles()->UpdateEditedTabsNow();
}


//////////////////////////////////////////////////////////////////////////
//
// saveall:
// Every edited file saved, so printdisklines shows what the editors have.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewSaveall(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetDocuments()->SaveAllFiles();
}


//////////////////////////////////////////////////////////////////////////
//
// undoall.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewUndoall(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetEdit()->PressUndo(false);
}


//////////////////////////////////////////////////////////////////////////
//
// redoall.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewRedoall(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetEdit()->PressUndo(true);
}


//////////////////////////////////////////////////////////////////////////
//
// print.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ViewPrint(const char*, Ptr<CIDEEditorTab>)
{
	Ptr<CMenuContainer>	pMenu;
	Ptr<CTextArea>		pEditor;
	CChars				szLine;
	size				uiLine;
	size				uiEnd;
	size				i;

	pMenu = mpcContent->GetEdit()->GetEditMenu();
	printf("Edit menu:");
	for (i = 0; i < pMenu->NumItems(); i++)
	{
		if (pMenu->GetItem(i)->GetCommand().IsNotNull())
		{
			pMenu->GetItem(i)->SetEnabled(pMenu->GetItem(i)->GetCommand()->IsEnabled());
		}
		printf(" %s%s", pMenu->GetItem(i)->GetText(), pMenu->GetItem(i)->IsEnabled() ? "" : "(disabled)");
	}
	printf("\n");
	for (i = 0; i < mpcContent->GetDocuments()->NumTabs(); i++)
	{
		pEditor = mpcContent->GetDocuments()->GetTab(i)->GetEditor();
		uiLine = pEditor->FindLine(pEditor->GetCaretPosition());
		uiEnd = pEditor->GetLineEnd(uiLine);
		szLine.Init();
		szLine.AppendSubString(pEditor->GetText(), pEditor->GetLineStart(uiLine), uiEnd);
		printf("%s%s%s line %d: [%s]\n", mpcContent->GetDocuments()->GetTab(i)->GetFileName(), mpcContent->GetDocuments()->GetTab(i)->IsModified() ? " *" : "", (mpcContent->GetWindow()->GetFocus()->GetFocussedComponent() == pEditor) ? " (focus)" : "", (int)uiLine + 1, szLine.Text());
		szLine.Kill();
	}
	fflush(stdout);
}
