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


//HCP65_IDE_EDIT's steps for Find Usages, Find Duplicates and the find tabs, the second of CIDEScript::FindEditStep's
//tables.


//////////////////////////////////////////////////////////////////////////
//
// usages:
// Alt+F7, Find Usages, and its tree printed, each node indented by its depth, in the order the tree shows them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::UsagesUsages(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetUsages()->FindUsages(false);
	PrintTree(mpcContent->GetUsages()->GetUsagesTree(), MAX_SIZE);
}


//////////////////////////////////////////////////////////////////////////
//
// references:
// Shift+F12, Find Usages with the declarations, and its tree printed as usages prints it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::UsagesReferences(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetUsages()->FindUsages(true);
	PrintTree(mpcContent->GetUsages()->GetUsagesTree(), MAX_SIZE);
}


//////////////////////////////////////////////////////////////////////////
//
// printusages:
// The Find Usages tree printed as it is, as usages prints it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::UsagesPrintusages(const char*, Ptr<CIDEEditorTab>)
{
	PrintTree(mpcContent->GetUsages()->GetUsagesTree(), MAX_SIZE);
}


//////////////////////////////////////////////////////////////////////////
//
// usagepreview:
// What the Find Usages tool window's preview shows.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::UsagesUsagepreview(const char*, Ptr<CIDEEditorTab>)
{
	PrintPanePreview(mpcContent->GetUsages()->GetResultsPane());
}


//////////////////////////////////////////////////////////////////////////
//
// usagepreview:<...>:
// usagepreview:on or :off, as the tool window's Preview: the preview shown beside the tree or not.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::UsagesUsagepreviewArg(const char* szArgument, Ptr<CIDEEditorTab>)
{
	mpcContent->GetUsages()->GetResultsPane()->SetPreviewShown(StringCompare(szArgument, "on") == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// usagesingleclick:<...>:
// usagesingleclick:on or :off, as the tool window's Navigate with Single Click.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::UsagesUsagesingleclick(const char* szArgument, Ptr<CIDEEditorTab>)
{
	mpcContent->GetUsages()->GetResultsPane()->SetNavigateOnSelect(StringCompare(szArgument, "on") == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// usagescope:<...>:
// usagescope:<scope>[:d]: Find Usages' settings' scope, as the script numbers them (GetScriptScope), with the
// declarations if :d follows; its directory is HCP65_IDE_FIND_DIRECTORY.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::UsagesUsagescope(const char* szArgument, Ptr<CIDEEditorTab>)
{
	mpcContent->GetUsages()->SetScopeSettings(GetScriptScope(szArgument), getenv("HCP65_IDE_FIND_DIRECTORY"), strstr(szArgument, ":d") != NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// duplicates:
// Find Duplicates of the active editor's selection, or of the function its caret is in, with its settings
// (searched to the end at once), and the Duplicates tree printed as usages prints Find Usages'.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::UsagesDuplicates(const char*, Ptr<CIDEEditorTab>)
{
	if (mpcContent->GetDuplicates()->TakeWhat())
	{
		mpcContent->GetDuplicates()->Start(false, true);
	}
	PrintTree(mpcContent->GetDuplicates()->GetTree(), MAX_SIZE);
}


//////////////////////////////////////////////////////////////////////////
//
// printduplicates:
// The Duplicates tree printed as it is, as duplicates prints it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::UsagesPrintduplicates(const char*, Ptr<CIDEEditorTab>)
{
	PrintTree(mpcContent->GetDuplicates()->GetTree(), MAX_SIZE);
}


//////////////////////////////////////////////////////////////////////////
//
// duplicatescope:<...>:
// duplicatescope:<scope>[:l]: Find Duplicates' scope, as the script numbers them (GetScriptScope), with literals
// that may differ if :l follows; its directory is HCP65_IDE_FIND_DIRECTORY.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::UsagesDuplicatescope(const char* szArgument, Ptr<CIDEEditorTab>)
{
	mpcContent->GetDuplicates()->SetSettings(GetScriptScope(szArgument), getenv("HCP65_IDE_FIND_DIRECTORY"), strstr(szArgument, ":l") != NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// duplicatesize:<...>:
// duplicatesize:<statements>:<tokens>: the smallest run of a function's statements Find Duplicates lists.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::UsagesDuplicatesize(const char* szArgument, Ptr<CIDEEditorTab>)
{
	mpcContent->GetDuplicates()->SetMinimums((size)atoi(szArgument), strchr(szArgument, ':') ? (size)atoi(strchr(szArgument, ':') + 1) : 1);
}


//////////////////////////////////////////////////////////////////////////
//
// printduplicatesettings:
// Find Duplicates' settings, as the Settings page and the dialog leave them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::UsagesPrintduplicatesettings(const char*, Ptr<CIDEEditorTab>)
{
	printf("Duplicates settings: %s, literals %s, at least %d statements and %d tokens\n", CIDEScope::GetScopeName(mpcContent->GetDuplicates()->GetScope()),
		   mpcContent->GetDuplicates()->IsLiteralsFree() ? "may differ" : "the same", (int)mpcContent->GetDuplicates()->GetMinimumStatements(), (int)mpcContent->GetDuplicates()->GetMinimumTokens());
}


//////////////////////////////////////////////////////////////////////////
//
// duplicateopen:
// The Duplicates tree's first place opened, as a click opens it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::UsagesDuplicateopen(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetDuplicates()->GetResultsPane()->OpenResult(mpcContent->GetDuplicates()->GetResultsPane()->FindResultNode(0), true);
}


//////////////////////////////////////////////////////////////////////////
//
// usagesonly:
// Alt+F7 itself: Find Usages with its settings (the usages step never has the declarations).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::UsagesUsagesonly(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetCommands()->Run("Navigate.FindUsages");
}


//////////////////////////////////////////////////////////////////////////
//
// usagescopemenu:
// The toolbar's Scope menu's items, after it was opened (usagetool:Scope).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::UsagesUsagescopemenu(const char*, Ptr<CIDEEditorTab>)
{
	size				i;
	Ptr<CMenuContainer>	pMenu;
	CChars				szItems;

	pMenu = mpcContent->GetUsages()->GetScopeMenu();
	szItems.Init();
	for (i = 0; pMenu.IsNotNull() && (i < pMenu->NumItems()); i++)
	{
		szItems.Append((i > 0) ? ", " : "");
		szItems.Append(pMenu->GetItem(i)->GetText());
	}
	printf("Scope menu%s: %s\n", (pMenu.IsNotNull() && pMenu->IsOpen()) ? " (open)" : "", szItems.Text());
	szItems.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// usagescopemenu:<...>:
// usagescopemenu:<n>: that item of the Scope menu clicked, from 0.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::UsagesUsagescopemenuArg(const char* szArgument, Ptr<CIDEEditorTab>)
{
	Ptr<CMenuContainer>	pMenu;

	pMenu = mpcContent->GetUsages()->GetScopeMenu();
	if (pMenu.IsNotNull() && ((size)atoi(szArgument) < pMenu->NumItems()))
	{
		mpcContent->GetUsages()->ScopeMenuClicked(&pMenu->GetItem((size)atoi(szArgument)));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// usagetabs:
// The Find Usages tool window's tabs, the chosen one after a '>': "Usage tabs: * IsParentheses, >SetExpression".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::UsagesUsagetabs(const char*, Ptr<CIDEEditorTab>)
{
	size					i;
	Ptr<CTabbedContainer>	pTabs;

	pTabs = mpcContent->GetUsages()->GetTabs();
	printf("Usage tabs:");
	for (i = 0; i < pTabs->NumTabs(); i++)
	{
		printf("%s %s%s", (i > 0) ? "," : "", (pTabs->GetTab(i) == pTabs->GetSelected()) ? ">" : "", pTabs->GetTab(i)->GetText());
	}
	printf("\n");
}


//////////////////////////////////////////////////////////////////////////
//
// findtabs:
// The Find tool window's tabs, the chosen one after a '>': "Find tabs: * Draw, >Area".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::UsagesFindtabs(const char*, Ptr<CIDEEditorTab>)
{
	size					i;
	Ptr<CTabbedContainer>	pTabs;

	pTabs = mpcContent->GetFindWindow()->GetTabs()->GetTabs();
	printf("Find tabs:");
	for (i = 0; i < pTabs->NumTabs(); i++)
	{
		printf("%s %s%s", (i > 0) ? "," : "", (pTabs->GetTab(i) == pTabs->GetSelected()) ? ">" : "", pTabs->GetTab(i)->GetText());
	}
	printf("\n");
}


//////////////////////////////////////////////////////////////////////////
//
// findtab:<...>:
// findtab:<name>: the tab of the Find tool window with that name chosen.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::UsagesFindtab(const char* szArgument, Ptr<CIDEEditorTab>)
{
	size					i;
	Ptr<CTabbedContainer>	pTabs;

	pTabs = mpcContent->GetFindWindow()->GetTabs()->GetTabs();
	for (i = 0; i < pTabs->NumTabs(); i++)
	{
		if (StringCompare(pTabs->GetTab(i)->GetText(), szArgument) == 0)
		{
			pTabs->Select(pTabs->GetTab(i));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// usagetab:<...>:
// usagetab:<name>: the tab of the Find Usages tool window with that name chosen.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::UsagesUsagetab(const char* szArgument, Ptr<CIDEEditorTab>)
{
	size					i;
	Ptr<CTabbedContainer>	pTabs;

	pTabs = mpcContent->GetUsages()->GetTabs();
	for (i = 0; i < pTabs->NumTabs(); i++)
	{
		if (StringCompare(pTabs->GetTab(i)->GetText(), szArgument) == 0)
		{
			pTabs->Select(i);
			break;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// usageclosetab:<...>:
// usageclosetab:<name>: that tab's cross pressed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::UsagesUsageclosetab(const char* szArgument, Ptr<CIDEEditorTab>)
{
	size					i;
	Ptr<CTabbedContainer>	pTabs;

	pTabs = mpcContent->GetUsages()->GetTabs();
	for (i = 0; i < pTabs->NumTabs(); i++)
	{
		if (StringCompare(pTabs->GetTab(i)->GetText(), szArgument) == 0)
		{
			pTabs->TabClosePressed(pTabs->GetTab(i));
			break;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// usagetoolbar:
// The Find Usages tool window's toolbar.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::UsagesUsagetoolbar(const char*, Ptr<CIDEEditorTab>)
{
	PrintPaneToolbar(mpcContent->GetUsages()->GetResultsPane());
}


//////////////////////////////////////////////////////////////////////////
//
// usagetool:<...>:
// usagetool:<caption>: that button of the Find Usages tool window's toolbar clicked.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::UsagesUsagetool(const char* szArgument, Ptr<CIDEEditorTab>)
{
	ClickPaneTool(mpcContent->GetUsages()->GetResultsPane(), szArgument);
}


//////////////////////////////////////////////////////////////////////////
//
// usageparts:
// The Find Usages tree's rows with their parts marked: {d:...} dim, {m:...} the text found.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::UsagesUsageparts(const char*, Ptr<CIDEEditorTab>)
{
	PrintTreeParts(mpcContent->GetUsages()->GetUsagesTree());
}


//////////////////////////////////////////////////////////////////////////
//
// usagegroups:<...>:
// Find Usages' groups, as its check boxes set them: t by usage type, p by project, c by class; none is files.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::UsagesUsagegroups(const char* szArgument, Ptr<CIDEEditorTab>)
{
	uint8	uiGrouping;

	uiGrouping = 0;
	uiGrouping |= (strchr(szArgument, 't') != NULL) ? IDE_USAGES_BY_TYPE : 0;
	uiGrouping |= (strchr(szArgument, 'p') != NULL) ? IDE_USAGES_BY_PROJECT : 0;
	uiGrouping |= (strchr(szArgument, 'c') != NULL) ? IDE_USAGES_BY_CLASS : 0;
	mpcContent->GetUsages()->SetGrouping(uiGrouping);
}


//////////////////////////////////////////////////////////////////////////
//
// focus:<...>:
// The keys given to the Build or Indexing output, Claude's request, Solution Explorer or the active document.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::UsagesFocus(const char* szArgument, Ptr<CIDEEditorTab>)
{
	if (StringCompare(szArgument, "explorer") == 0)
	{
		mpcContent->GetWindow()->GetFocus()->SetFocus(mpcContent->GetSolutions()->GetExplorer()->GetTree());
	}
	else if (StringCompare(szArgument, "build") == 0)
	{
		mpcContent->GetDock()->Show(mpcContent->GetBuilding()->GetBuildTool());
		mpcContent->GetWindow()->GetFocus()->SetFocus(mpcContent->GetBuilding()->GetBuildPane()->GetOutputArea());
	}
	else if (StringCompare(szArgument, "indexing") == 0)
	{
		mpcContent->GetDock()->Show(mpcContent->GetIndexing()->GetTool());
		mpcContent->GetWindow()->GetFocus()->SetFocus(mpcContent->GetIndexing()->GetPane()->GetOutputArea());
	}
	else if (StringCompare(szArgument, "claude") == 0)
	{
		mpcContent->GetDock()->Show(mpcContent->GetAskClaude()->GetTool());
		mpcContent->GetWindow()->GetFocus()->SetFocus(mpcContent->GetAskClaude()->GetClaudePane()->GetRequestArea());
	}
	else if (StringCompare(szArgument, "usages") == 0)
	{
		mpcContent->GetDock()->Show(mpcContent->GetUsages()->GetTool());
		mpcContent->GetWindow()->GetFocus()->SetFocus(mpcContent->GetUsages()->GetUsagesTree());
	}
	else if (FindResultsPane(szArgument).IsNotNull())
	{
		//Any results window by its name (CIDEResultsWindow::GetResultsWindowName).
		FindResultsPane(szArgument)->Focus();
	}
	else
	{
		mpcContent->GetDocuments()->FocusActiveEditor();
	}
}
