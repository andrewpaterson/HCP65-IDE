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
#include "WindowLib/ComponentInput.h"
#include "InputLib/ProgramDeviceDetail.h"
#include "WindowLib/ComponentInput.h"
#include "IDERefactorUnit.h"
#include "IDEScript.h"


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
// problems:<...>, problemsopen:<...>.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::OutputProblems(const char* szStep, Ptr<CIDEEditorTab>)
{
	RunProblemsStep(szStep);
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
// outputcaret:<...>, outputmenu:<...>, outputdoubleclick:<...>, printoutputcolours:<...>, outputappend:<...>:
// Its tab: build, indexing or run, and its line or text after a colon.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::OutputTab(const char* szStep, Ptr<CIDEEditorTab>)
{
	Ptr<CIDEBuildPane>	pPane;
	Ptr<CDockPane>		pTool;
	Ptr<CTextArea>		pOutput;
	CInt32Rect			cLine;
	STextStyle			sStyle;
	CArrayChars			aszLines;
	CChars				szText;
	size				uiStart;
	size				uiEnd;
	const char*			szTab;
	const char*			szPlace;
	const char*			szFound;
	const char*			szKind;
	size				uiLine;
	size				uiColoured;
	int32				x;
	int32				y;

	if (strncmp(szStep, "outputcaret:", 12) == 0)
	{
		szTab = &szStep[12];
	}
	else if (strncmp(szStep, "outputmenu:", 11) == 0)
	{
		szTab = &szStep[11];
	}
	else if (strncmp(szStep, "outputdoubleclick:", 18) == 0)
	{
		szTab = &szStep[18];
	}
	else if (strncmp(szStep, "printoutputcolours:", 19) == 0)
	{
		szTab = &szStep[19];
	}
	else if (strncmp(szStep, "outputappend:", 13) == 0)
	{
		szTab = &szStep[13];
	}
	else
	{
		return;
	}
	if (strncmp(szTab, "indexing", 8) == 0)
	{
		pPane = mpcContent->GetIndexing()->GetPane();
		pTool = mpcContent->GetIndexing()->GetTool();
	}
	else if (strncmp(szTab, "run", 3) == 0)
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
	pOutput = pPane->GetOutputArea();
	pOutput->GetWindow()->Layout();  //Its own, if the tab is floated.
	uiLine = 0;
	szPlace = (strchr(szTab, ':') != NULL) ? strchr(szTab, ':') + 1 : "";
	if ((szPlace[0] >= '0') && (szPlace[0] <= '9'))
	{
		uiLine = (size)(atoi(szPlace) - 1);
	}
	else if (szPlace[0] != '\0')
	{
		szFound = strstr(pOutput->GetText(), szPlace);
		uiLine = (szFound != NULL) ? pOutput->FindLine((size)(szFound - pOutput->GetText())) : MAX_SIZE;
	}

	if (strncmp(szStep, "outputappend:", 13) == 0)
	{
		aszLines.Init();
		szText.Init((strchr(szTab, ':') != NULL) ? strchr(szTab, ':') + 1 : "");
		szText.Replace(';', ',');
		aszLines.Add(szText.Text());
		pPane->AppendLines(&aszLines);
		szText.Kill();
		aszLines.Kill();
	}
	else if (strncmp(szStep, "outputcaret:", 12) == 0)
	{
		if (uiLine < pOutput->NumLines())
		{
			mpcContent->GetWindow()->GetFocus()->SetFocus(pOutput);
			pOutput->SetCaretPosition(pOutput->GetLineStart(uiLine));
		}
	}
	else if ((strncmp(szStep, "outputdoubleclick:", 18) == 0) || (strncmp(szStep, "outputmenu:", 11) == 0))
	{
		if ((uiLine < pOutput->NumLines()) && !((strncmp(szStep, "outputmenu:", 11) == 0) && pOutput->GetSelection(&uiStart, &uiEnd)))
		{
			//Scrolled into view, as the tab follows its output's end; not for the menu while there's a selection, which
			//putting the caret would lose.
			pOutput->SetCaretPosition(pOutput->GetLineStart(uiLine));
			pOutput->ShowCaret();
			pOutput->GetWindow()->Layout();
		}
		if ((uiLine < pOutput->NumLines()) && pOutput->GetLineBounds(uiLine, &cLine))
		{
			x = pOutput->GetPosition().x + pOutput->GetPositionX(pOutput->GetLineStart(uiLine) + 1, false) + 1;
			y = pOutput->GetPosition().y + (cLine.GetTop() + cLine.GetBottom()) / 2;
			pOutput->GetWindow()->PointerMoved(x, y);
			if (strncmp(szStep, "outputmenu:", 11) == 0)
			{
				pOutput->GetWindow()->InputCommand(CIC_ContextMenu, true);
			}
			else
			{
				pOutput->GetWindow()->InputCommand(CIC_ActivateComponent, true);
				pOutput->GetWindow()->InputCommand(CIC_ExecuteComponent, true);
				pOutput->GetWindow()->InputCommand(CIC_ActivateComponent, true);
				pOutput->GetWindow()->InputCommand(CIC_ExecuteComponent, true);
			}
		}
		if (strncmp(szStep, "outputmenu:", 11) == 0)
		{
			printf("Tab window: %s\n", (pOutput->GetWindow() == mpcContent->GetWindow()) ? "main" : "floated");
			PrintOpenMenu("Output", pOutput->GetContextMenu());
		}
	}
	else
	{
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
}
