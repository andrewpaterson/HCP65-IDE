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
#include "BaseLib/Timer.h"
#include "StandardLib/ClassDefines.h"
#include "SupportLib/PNGWriter.h"
#include "WindowLib/CompletionField.h"
#include "WindowLib/TreeContainer.h"
#include "IDEContent.h"
#include "IDEInspectionDetail.h"
#include "WindowLib/ComponentInput.h"
#include "InputLib/ProgramDeviceDetail.h"
#include "WindowLib/ComponentInput.h"
#include "IDERefactorUnit.h"
#include "IDEScript.h"
#include "IDETodo.h"


//HCP65_IDE_EDIT's steps for the output tabs, the third of CIDEScript::FindEditStep's tables.
//The Build and Indexing tabs' messages (CIDEMessageOutput), the tab
//named build or indexing, which is shown first:
//  outputcaret:<tab>:<line>, the caret put at the start of the tab's
//    line, as a click there would: the line is its number (from 1), or
//    else the first that has the text (a build's lines come in the order
//    its units compile in);
//  outputdoubleclick:<tab>:<line>, the line scrolled into view and button
//    one pressed and released twice over its second character, through
//    the window, as a person would;
//  printoutputcolours:<tab>, "Output colour: error [<its text>]" (or
//    warning) for each line coloured as one, then "Output colours:
//    <count>";
//  outputappend:<tab>:<text>, the line appended to the tab as a build's
//    or an indexing's would be, each ';' in it a ',' (which ends a step);
//  outputmenu:<tab>:<line>, the line scrolled into view and the right
//    button pressed over its second character, then "Tab window: main"
//    (or floated) and the tab's menu printed as it opened ("Menu Output:
//    Copy [Ctrl+C], Copy All, ..."), "Menu Output: none" if it didn't;
//  outputmenuclick:<item>, the open tab menu's item clicked, as the
//    pointer would (an output tab's, the Claude tab's or a diff's);
//  claudemenu, the Claude tab's conversation's menu opened as the Menu
//    key opens it, and printed ("Menu Claude: ...").
//A tab is build, indexing or run.


//////////////////////////////////////////////////////////////////////////
//
// The Problems tool window shown on the tab szTab starts with, file
// (Current File), inspections (Inspection Results) or else project
// (Project), updated and laid out: its pane.  NULL if it has no such tab,
// as it hasn't an Inspection Results tab before a run.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CIDEResultsPane> CIDEScript::ShowProblemsTab(const char* szTab)
{
	Ptr<CIDEProblems>	pProblems;
	bool				bFile;

	pProblems = mpcContent->GetProblems();
	bFile = FindIDEStepArgument(szTab, "file") != NULL;
	mpcContent->GetDock()->Show(pProblems->GetTool());
	if (FindIDEStepArgument(szTab, "inspections") != NULL)
	{
		if (!pProblems->HasInspectionsTab())
		{
			return NULL;
		}
		pProblems->ShowInspections();
		mpcContent->GetWindow()->Layout();
		return mpcContent->GetInspectionResults()->GetResultsPane();
	}
	pProblems->ShowFileTab(bFile);
	pProblems->Update();
	mpcContent->GetWindow()->Layout();
	return bFile ? pProblems->GetFilePane() : pProblems->GetProjectPane();
}


//////////////////////////////////////////////////////////////////////////
//
// The tree's selected row, if it has one, as szTool's; and all printed sent.
//
//////////////////////////////////////////////////////////////////////////
static void PrintSelected(Ptr<CTreeContainer> pTree, const char* szTool)
{
	CChars	szNode;

	if (pTree->GetSelectedNode() != TREE_NO_NODE)
	{
		szNode.Init();
		pTree->GetNodeText(pTree->GetSelectedNode(), &szNode);
		printf("%s selected: %s\n", szTool, szNode.Text());
		szNode.Kill();
	}
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// problems:<tab>:
// The Problems tool window's tab (file: Current File, project: Project, inspections: Inspection Results) shown, its
// tree printed, each row indented by its depth, after "Problems tab: <tab>", and the row selected; "Problems tab: none"
// if it hasn't that tab.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::OutputProblems(const char* szArgument, Ptr<CIDEEditorTab>)
{
	Ptr<CIDEResultsPane>	pPane;
	Ptr<CTreeContainer>		pTree;

	pPane = ShowProblemsTab(szArgument);
	if (pPane.IsNull())
	{
		printf("Problems tab: none\n");
		fflush(stdout);
		return;
	}
	pTree = pPane->GetTree();
	printf("Problems tab: %s\n", mpcContent->GetProblems()->IsInspectionsTabShown() ? "Inspection Results" : (mpcContent->GetProblems()->IsFileTabShown() ? "Current File" : "Project"));
	PrintTree(pTree, MAX_SIZE);
	PrintSelected(pTree, "Problems");
}


//////////////////////////////////////////////////////////////////////////
//
// todo:<tab>:
// The TODO tool window's tab (file: Current File, project: Project) shown and searched to its end, its tree printed
// after "TODO tab: <tab>", each row indented by its depth, the item's part {m:marked}, and the row selected.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::OutputTodo(const char* szArgument, Ptr<CIDEEditorTab>)
{
	Ptr<CIDETodo>			pTodo;
	Ptr<CTreeContainer>		pTree;
	bool					bFile;

	pTodo = mpcContent->GetTodo();
	bFile = FindIDEStepArgument(szArgument, "file") != NULL;
	mpcContent->GetDock()->Show(pTodo->GetTool());
	pTodo->ShowFileTab(bFile);
	while (pTodo->Update())
	{
	}
	mpcContent->GetWindow()->Layout();
	pTree = (bFile ? pTodo->GetFilePane() : pTodo->GetProjectPane())->GetTree();
	printf("TODO tab: %s\n", bFile ? "Current File" : "Project");
	PrintTreeParts(pTree);
	PrintSelected(pTree, "TODO");
}


//////////////////////////////////////////////////////////////////////////
//
// printtodocolours:
// The active editor's runs of text in the TODO colour, each "TODO colour: <line>:<column> [<text>]" (from 1), or
// "TODO colour: none".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::OutputPrinttodocolours(const char*, Ptr<CIDEEditorTab>)
{
	Ptr<CTextArea>	pEditor;
	const char*		szText;
	CChars			szRun;
	size			uiLength;
	size			uiPosition;
	size			uiStart;
	size			uiLine;
	size			uiRuns;
	ARGB32			sTodo;

	if (!HasActiveTab())
	{
		return;
	}
	pEditor = mpcContent->GetDocuments()->GetEditor();
	mpcContent->GetWindow()->Layout();
	szText = pEditor->GetText();
	uiLength = strlen(szText);
	sTodo = GetIDETodoColour();
	uiRuns = 0;
	uiPosition = 0;
	while (uiPosition < uiLength)
	{
		if ((szText[uiPosition] == '\n') || (pEditor->GetColourAt(uiPosition) != sTodo))
		{
			uiPosition++;
			continue;
		}
		uiStart = uiPosition;
		while ((uiPosition < uiLength) && (szText[uiPosition] != '\n') && (pEditor->GetColourAt(uiPosition) == sTodo))
		{
			uiPosition++;
		}
		uiLine = pEditor->FindLine(uiStart);
		szRun.Init();
		szRun.AppendSubString(szText, uiStart, uiPosition);
		printf("TODO colour: %d:%d [%s]\n", (int)uiLine + 1, (int)(uiStart - pEditor->GetLineStart(uiLine)) + 1, szRun.Text());
		szRun.Kill();
		uiRuns++;
	}
	if (uiRuns == 0)
	{
		printf("TODO colour: none\n");
	}
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// problemsopen:<tab>:<n>:
// The Problems tool window's tab shown, as problems: shows it, and its nth problem (from 1) selected and opened, as a
// double click does.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::OutputProblemsopen(const char* szArgument, Ptr<CIDEEditorTab>)
{
	Ptr<CIDEResultsPane>	pPane;
	int32					iNode;

	pPane = ShowProblemsTab(szArgument);
	iNode = (pPane.IsNotNull() && (strchr(szArgument, ':') != NULL)) ? pPane->FindResultNode((int64)atoi(strchr(szArgument, ':') + 1)) : -1;
	if (iNode >= 0)
	{
		pPane->GetTree()->SelectNode(iNode);  //A double click's first press selects the row.
		pPane->OpenResult(iNode, true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// inspectionsclose:
// The Problems tool window's Inspection Results tab closed, as its cross closes it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::OutputInspectionsclose(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetProblems()->CloseInspections();
}


//////////////////////////////////////////////////////////////////////////
//
// printinspectiondetail:
// The Inspection Results tab's right side: its buttons and its message.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::OutputPrintinspectiondetail(const char*, Ptr<CIDEEditorTab>)
{
	CChars	szText;

	szText.Init();
	mpcContent->GetInspectionResults()->GetDetail()->Print(&szText);
	printf("%s", szText.Text());
	fflush(stdout);
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// inspectionfix:
// The fix's button there pressed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::OutputInspectionfix(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetInspectionResults()->GetDetail()->GetFixButton()->Click();
}


//////////////////////////////////////////////////////////////////////////
//
// inspectionsuppress:
// Its Suppress button pressed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::OutputInspectionsuppress(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetInspectionResults()->GetDetail()->GetSuppressButton()->Click();
}


//////////////////////////////////////////////////////////////////////////
//
// analysisdelay:<ms>:
// The next Analyse Solution waits this long, the index held, before its checks, as HCP65_IDE_ANALYSIS_DELAY has the
// first wait.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::OutputAnalysisdelay(const char* szArgument, Ptr<CIDEEditorTab>)
{
	mpcContent->GetCodeModel()->SetAnalysisDelay(atoi(szArgument));
}


//////////////////////////////////////////////////////////////////////////
//
// outputmenuclick:<...>:
// Whichever tab's menu is open: an output tab's, the Claude tab's or a diff's.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::OutputOutputmenuclick(const char* szArgument, Ptr<CIDEEditorTab>)
{
	Ptr<CMenuContainer>	apMenus[5];
	size				i;

	apMenus[0] = mpcContent->GetBuilding()->GetMessages()->GetMenu()->GetMenu();
	apMenus[1] = mpcContent->GetIndexing()->GetMessages()->GetMenu()->GetMenu();
	apMenus[2] = mpcContent->GetRunning()->GetRunMenu()->GetMenu();
	apMenus[3] = mpcContent->GetAskClaude()->GetClaudeMenu()->GetMenu();
	apMenus[4] = mpcContent->GetDiffs()->GetDiffMenu();
	for (i = 0; i < 5; i++)
	{
		if (ClickMenuItem(apMenus[i], szArgument))
		{
			break;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// claudemenu:
// The Claude tab's conversation's context menu opened as the Menu key opens it, and printed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::OutputClaudemenu(const char*, Ptr<CIDEEditorTab>)
{
	Ptr<CTextArea>	pConversation;

	pConversation = mpcContent->GetAskClaude()->GetClaudePane()->GetConversationArea();
	mpcContent->GetDock()->Show(mpcContent->GetAskClaude()->GetTool());
	mpcContent->GetWindow()->Layout();
	mpcContent->GetWindow()->GetFocus()->SetFocus(pConversation);
	pConversation->OpenContextMenu(pConversation->GetContextMenuPosition());
	PrintOpenMenu("Claude", pConversation->GetContextMenu());
}


//////////////////////////////////////////////////////////////////////////
//
// The output tab szTab starts with (build, indexing or run) shown and
// laid out, its output's window too if the tab is floated: its pane.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CIDEBuildPane> CIDEScript::ShowOutputTab(const char* szTab)
{
	Ptr<CIDEBuildPane>	pPane;
	Ptr<CDockPane>		pTool;

	if (FindIDEStepArgument(szTab, "indexing") != NULL)
	{
		pPane = mpcContent->GetIndexing()->GetPane();
		pTool = mpcContent->GetIndexing()->GetTool();
	}
	else if (FindIDEStepArgument(szTab, "run") != NULL)
	{
		pPane = mpcContent->GetRunning()->GetRunPane();
		pTool = mpcContent->GetRunning()->GetRunTool();
	}
	else
	{
		pPane = mpcContent->GetBuilding()->GetBuildPane();
		pTool = mpcContent->GetBuilding()->GetBuildTool();
	}
	mpcContent->GetDock()->Show(pTool);
	mpcContent->GetWindow()->Layout();
	pPane->GetOutputArea()->GetWindow()->Layout();  //Its own, if the tab is floated.
	return pPane;
}


//////////////////////////////////////////////////////////////////////////
//
// The line of pOutput that szTab names after its colon: a number (from
// 1), or else the first line that has the text; MAX_SIZE if none has it,
// 0 if szTab names none.
//
//////////////////////////////////////////////////////////////////////////
size CIDEScript::FindOutputLine(Ptr<CTextArea> pOutput, const char* szTab)
{
	const char*	szPlace;
	const char*	szFound;

	szPlace = (strchr(szTab, ':') != NULL) ? strchr(szTab, ':') + 1 : "";
	if ((szPlace[0] >= '0') && (szPlace[0] <= '9'))
	{
		return (size)(atoi(szPlace) - 1);
	}
	else if (szPlace[0] != '\0')
	{
		szFound = strstr(pOutput->GetText(), szPlace);
		return (szFound != NULL) ? pOutput->FindLine((size)(szFound - pOutput->GetText())) : MAX_SIZE;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The pointer moved over the second character of pOutput's line uiLine,
// scrolled into view first (bScroll) as the tab follows its output's end;
// false if there is no such line.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEScript::PointAtOutputLine(Ptr<CTextArea> pOutput, size uiLine, bool bScroll)
{
	CInt32Rect	cLine;
	int32		x;
	int32		y;

	if ((uiLine < pOutput->NumLines()) && bScroll)
	{
		pOutput->SetCaretPosition(pOutput->GetLineStart(uiLine));
		pOutput->ShowCaret();
		pOutput->GetWindow()->Layout();
	}
	if ((uiLine < pOutput->NumLines()) && pOutput->GetLineBounds(uiLine, &cLine))
	{
		x = pOutput->GetPosition().x + pOutput->GetPositionX(pOutput->GetLineStart(uiLine) + 1, false) + 1;
		y = pOutput->GetPosition().y + (cLine.GetTop() + cLine.GetBottom()) / 2;
		pOutput->GetWindow()->PointerMoved(x, y);
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// outputcaret:<tab>:<line>:
// The caret put at the start of the tab's line, as a click there would (FindOutputLine).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::OutputOutputcaret(const char* szArgument, Ptr<CIDEEditorTab>)
{
	Ptr<CTextArea>	pOutput;
	size			uiLine;

	pOutput = ShowOutputTab(szArgument)->GetOutputArea();
	uiLine = FindOutputLine(pOutput, szArgument);
	if (uiLine < pOutput->NumLines())
	{
		mpcContent->GetWindow()->GetFocus()->SetFocus(pOutput);
		pOutput->SetCaretPosition(pOutput->GetLineStart(uiLine));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// outputdoubleclick:<tab>:<line>:
// The line scrolled into view and button one pressed and released twice over its second character, through the
// window, as a person would.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::OutputOutputdoubleclick(const char* szArgument, Ptr<CIDEEditorTab>)
{
	Ptr<CTextArea>	pOutput;

	pOutput = ShowOutputTab(szArgument)->GetOutputArea();
	if (PointAtOutputLine(pOutput, FindOutputLine(pOutput, szArgument), true))
	{
		pOutput->GetWindow()->InputCommand(CIC_ActivateComponent, true);
		pOutput->GetWindow()->InputCommand(CIC_ExecuteComponent, true);
		pOutput->GetWindow()->InputCommand(CIC_ActivateComponent, true);
		pOutput->GetWindow()->InputCommand(CIC_ExecuteComponent, true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// outputmenu:<tab>:<line>:
// The line scrolled into view and the right button pressed over its second character, then "Tab window: main" (or
// floated) and the tab's menu printed as it opened.  Not scrolled while there's a selection, which putting the caret
// would lose.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::OutputOutputmenu(const char* szArgument, Ptr<CIDEEditorTab>)
{
	Ptr<CTextArea>	pOutput;
	size			uiStart;
	size			uiEnd;

	pOutput = ShowOutputTab(szArgument)->GetOutputArea();
	if (PointAtOutputLine(pOutput, FindOutputLine(pOutput, szArgument), !pOutput->GetSelection(&uiStart, &uiEnd)))
	{
		pOutput->GetWindow()->InputCommand(CIC_ContextMenu, true);
	}
	printf("Tab window: %s\n", (pOutput->GetWindow() == mpcContent->GetWindow()) ? "main" : "floated");
	PrintOpenMenu("Output", pOutput->GetContextMenu());
}


//////////////////////////////////////////////////////////////////////////
//
// outputappend:<tab>:<text>:
// The line appended to the tab as a build's or an indexing's would be, each ';' in it a ',' (which ends a step).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::OutputOutputappend(const char* szArgument, Ptr<CIDEEditorTab>)
{
	CArrayChars	aszLines;
	CChars		szText;

	aszLines.Init();
	szText.Init((strchr(szArgument, ':') != NULL) ? strchr(szArgument, ':') + 1 : "");
	szText.Replace(';', ',');
	aszLines.Add(szText.Text());
	ShowOutputTab(szArgument)->AppendLines(&aszLines);
	szText.Kill();
	aszLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// printoutputcolours:<tab>:
// "Output colour: error [<its text>]" (or warning) for each line of the tab coloured as one, then "Output colours:
// <count>".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::OutputPrintoutputcolours(const char* szArgument, Ptr<CIDEEditorTab>)
{
	Ptr<CTextArea>	pOutput;
	STextStyle		sStyle;
	CChars			szText;
	const char*		szKind;
	size			uiLine;
	size			uiColoured;

	pOutput = ShowOutputTab(szArgument)->GetOutputArea();
	uiColoured = 0;
	for (uiLine = 0; uiLine < pOutput->NumLines(); uiLine++)
	{
		if (pOutput->GetLineEnd(uiLine) == pOutput->GetLineStart(uiLine))
		{
			continue;
		}
		sStyle.Init();
		pOutput->GetStyleAt(pOutput->GetLineStart(uiLine), &sStyle);
		szKind = NULL;
		if (sStyle.sColour == mpcContent->GetTheme()->GetColour(TC_Failure))
		{
			szKind = "error";
		}
		else if (sStyle.sColour == mpcContent->GetTheme()->GetColour(TC_Warning))
		{
			szKind = "warning";
		}
		if (szKind)
		{
			szText.Init();
			szText.AppendSubString(pOutput->GetText(), pOutput->GetLineStart(uiLine), pOutput->GetLineEnd(uiLine));
			printf("Output colour: %s [%s]\n", szKind, szText.Text());
			szText.Kill();
			uiColoured++;
		}
	}
	printf("Output colours: %d\n", (int)uiColoured);
}
