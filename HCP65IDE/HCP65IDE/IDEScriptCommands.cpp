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
#include "BaseLib/FileUtil.h"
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


#define IDE_SCRIPT_EXTERNAL_WAIT	5000	//Milliseconds a script waits for the watcher.


//The IDE's debug script commands (CIDEScript::RunCommand), each a row of FindCommandStep's table in IDEScript.cpp,
//done at once: a dialog one shows is shown from the tick the script is run in.


//////////////////////////////////////////////////////////////////////////
//
// edit:<...>:
// One of HCP65_IDE_EDIT's steps, after the commands before it (a file closed, say).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandEdit(const char* szArgument, Ptr<CIDEEditorTab>)
{
	RunEditStep(szArgument);
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// goto:<...>:
// Navigate's Go to dialog shown on that tab, from a tick as it must be.
// goto:<tab>:<pattern> types the pattern too.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandGoto(const char* szArgument, Ptr<CIDEEditorTab>)
{
	size	uiTab;

	uiTab = (size)atoi(szArgument);
	if (strchr(szArgument, ':') != NULL)
	{
		mpcContent->GetNavigator()->mszGoToPattern.Set(strchr(szArgument, ':') + 1);
	}
	mpcContent->GetNavigator()->ShowGoTo(uiTab);
}


//////////////////////////////////////////////////////////////////////////
//
// find:<...>:
// Find in Files' dialog shown on that scope, from a tick as it must be.  find:<scope>:<text> types the text too.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandFind(const char* szArgument, Ptr<CIDEEditorTab>)
{
	mpcContent->GetFindInFiles()->meScope = GetScriptScope(szArgument);
	if (strchr(szArgument, ':') != NULL)
	{
		mpcContent->GetFindInFiles()->msQuery.szText.Set(strchr(szArgument, ':') + 1);
	}
	if (getenv("HCP65_IDE_FIND_DIRECTORY") != NULL)
	{
		mpcContent->GetFindInFiles()->mszDirectory.Set(getenv("HCP65_IDE_FIND_DIRECTORY"));
	}
	mpcContent->GetFindInFiles()->msQuery.szFileMask.Set((getenv("HCP65_IDE_FIND_MASK") != NULL) ? getenv("HCP65_IDE_FIND_MASK") : "");
	mpcContent->GetFindInFiles()->ShowFind();
}


//////////////////////////////////////////////////////////////////////////
//
// replace:<...>:
// Replace in Files' dialog shown on that scope, as find: shows Find in Files': replace:<scope>:<text>, replacing
// with HCP65_IDE_FIND_REPLACE in the files of HCP65_IDE_FIND_MASK.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandReplace(const char* szArgument, Ptr<CIDEEditorTab>)
{
	mpcContent->GetFindInFiles()->meScope = GetScriptScope(szArgument);
	if (strchr(szArgument, ':') != NULL)
	{
		mpcContent->GetFindInFiles()->msQuery.szText.Set(strchr(szArgument, ':') + 1);
	}
	mpcContent->GetFindInFiles()->mszReplace.Set((getenv("HCP65_IDE_FIND_REPLACE") != NULL) ? getenv("HCP65_IDE_FIND_REPLACE") : "");
	mpcContent->GetFindInFiles()->msQuery.szFileMask.Set((getenv("HCP65_IDE_FIND_MASK") != NULL) ? getenv("HCP65_IDE_FIND_MASK") : "");
	mpcContent->GetFindInFiles()->ShowFind(true);
}


//////////////////////////////////////////////////////////////////////////
//
// finddialogopen:<...>:
// Find in Files' dialog made and searched, but not shown, and left open while the steps after it run (as the Find tool
// window can be used while the dialog is shown): finddialogopen:<scope>:<text>.  "Find dialog: [<text>] <status>".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandFinddialogopen(const char* szArgument, Ptr<CIDEEditorTab>)
{
	Ptr<CIDEFindInFiles>	pFindInFiles;
	Ptr<CFindInFilesDialog>	pFind;

	pFindInFiles = mpcContent->GetFindInFiles();
	pFindInFiles->meScope = GetScriptScope(szArgument);
	if (strchr(szArgument, ':') != NULL)
	{
		pFindInFiles->msQuery.szText.Set(strchr(szArgument, ':') + 1);
	}
	pFindInFiles->CreateFind(false);
	pFind = pFindInFiles->GetFind();
	pFind->Finish();
	printf("Find dialog: [%s] %s\n", pFind->GetText(), pFind->GetStatus());
}


//////////////////////////////////////////////////////////////////////////
//
// finddialogclose:
// finddialogopen's dialog approved: its chosen result is opened, "Opened <file> <line>:<column>", and the dialog goes.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandFinddialogclose(const char*, Ptr<CIDEEditorTab>)
{
	Ptr<CIDEFindInFiles>	pFindInFiles;
	Ptr<CFindInFilesDialog>	pFind;
	int						iLine;
	int						iColumn;

	pFindInFiles = mpcContent->GetFindInFiles();
	pFind = pFindInFiles->GetFind();
	if (pFind.IsNull())
	{
		printf("No Find dialog.\n");
		return;
	}
	if (pFind->Approve() && pFindInFiles->OpenFindChoice() && mpcContent->GetDocuments()->GetCaretPlace(&iLine, &iColumn))
	{
		printf("Opened %s %d:%d\n", FindPathFileName(mpcContent->GetDocuments()->GetActiveTab()->GetFileName()), iLine + 1, iColumn + 1);
	}
	pFindInFiles->mpDialog = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// printreplacequestion:
// What the Find tool window's Replace All would ask: "Replace question: <question>".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintreplacequestion(const char*, Ptr<CIDEEditorTab>)
{
	CChars	szQuestion;

	szQuestion.Init();
	mpcContent->GetFindWindow()->AppendReplaceQuestion(&szQuestion);
	printf("Replace question: %s\n", szQuestion.Text());
	szQuestion.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// findoptions:<...>:
// findoptions:<letters>: Find in Files' Match case (c), Words (w) and Regex (r) as the letters say, - for none.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandFindoptions(const char* szArgument, Ptr<CIDEEditorTab>)
{
	mpcContent->GetFindInFiles()->msQuery.bMatchCase = strchr(szArgument, 'c') != NULL;
	mpcContent->GetFindInFiles()->msQuery.bWholeWords = strchr(szArgument, 'w') != NULL;
	mpcContent->GetFindInFiles()->msQuery.bRegex = strchr(szArgument, 'r') != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// findselect:<...>:
// findselect:<row>: that row of the Find tool window's tree selected, from 0 as printfind prints them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandFindselect(const char* szArgument, Ptr<CIDEEditorTab>)
{
	mpcContent->GetFindWindow()->GetFindTree()->Select(atoi(szArgument));
}


//////////////////////////////////////////////////////////////////////////
//
// printstartup:
// Each solution's startup project, and what Start would run.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintstartup(const char*, Ptr<CIDEEditorTab>)
{
	PrintStartupProjects();
}


//////////////////////////////////////////////////////////////////////////
//
// printuserfile:
// The workspace's per-user file, as it is on the disk.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintuserfile(const char*, Ptr<CIDEEditorTab>)
{
	CTextFile	cUserFile;
	CChars		szUserFile;

	//The user's file is written a while after its parts change: now, for the check (when settings are kept).
	mpcContent->GetRecent()->Poll(GetDebugTickCount() + IDE_RECENT_WRITE);
	mpcContent->GetUserFile()->LetGo();
	szUserFile.Init();
	mpcContent->GetUserFile()->GetFileName(&szUserFile);
	cUserFile.Init();
	if (!szUserFile.Empty() && cUserFile.Read(szUserFile.Text()))
	{
		printf("User file:\n%s\n", cUserFile.Text());
	}
	else
	{
		printf("User file: none\n");
	}
	cUserFile.Kill();
	szUserFile.Kill();
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// printworkspace:
// The workspace's file, as it is on the disk.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintworkspace(const char*, Ptr<CIDEEditorTab>)
{
	CTextFile	cFile;

	cFile.Init();
	printf("Workspace file:\n%s\n", cFile.Read(mpcContent->GetWorkspace()->GetFile()) ? cFile.Text() : "(none)");
	cFile.Kill();
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// printfindpreview:
// What the Find tool window's preview shows.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintfindpreview(const char*, Ptr<CIDEEditorTab>)
{
	PrintPanePreview(mpcContent->GetFindWindow()->GetResultsPane());
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// printfindtoolbar:
// The Find tool window's toolbar.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintfindtoolbar(const char*, Ptr<CIDEEditorTab>)
{
	PrintPaneToolbar(mpcContent->GetFindWindow()->GetResultsPane());
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// findtool:<...>:
// findtool:<caption>: that button of the Find tool window's toolbar clicked.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandFindtool(const char* szArgument, Ptr<CIDEEditorTab>)
{
	ClickPaneTool(mpcContent->GetFindWindow()->GetResultsPane(), szArgument);
}


//////////////////////////////////////////////////////////////////////////
//
// resultsmenu:<...>:
// resultsmenu:<window>: the context menu of that tool window's results tree (usages, find, duplicates, hierarchy,
// bookmarks, problems) opened at its selected row, as the Menu key opens it, and printed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandResultsmenu(const char* szArgument, Ptr<CIDEEditorTab>)
{
	Ptr<CIDEResultsPane>	pPane;

	pPane = FindResultsPane(szArgument);
	if (pPane.IsNotNull())
	{
		mpcContent->GetWindow()->Layout();
		pPane->GetTree()->OpenContextMenu(pPane->GetTree()->GetContextMenuPosition());
		PrintOpenMenu("Results", pPane->GetMenu());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// resultsselect:<...>:
// resultsselect:<window>:<row>: that row (from 0) of the window's results tree selected and scrolled into view, as
// the keys would, the keys in the tree.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandResultsselect(const char* szArgument, Ptr<CIDEEditorTab>)
{
	Ptr<CIDEResultsPane>	pPane;

	pPane = FindResultsPane(szArgument);
	if (pPane.IsNotNull() && (strchr(szArgument, ':') != NULL))
	{
		pPane->Focus();
		pPane->GetTree()->UpdateRows();
		pPane->GetTree()->SelectNode(pPane->GetTree()->GetRowNode(atoi(strchr(szArgument, ':') + 1)));
		pPane->ShowSelected();
		mpcContent->GetWindow()->Layout();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// resultstool:<...>:
// resultstool:<window>:<caption>: that button of the window's results toolbar clicked (Rerun, Expand All...).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandResultstool(const char* szArgument, Ptr<CIDEEditorTab>)
{
	Ptr<CIDEResultsPane>	pPane;

	pPane = FindResultsPane(szArgument);
	if (pPane.IsNotNull() && (strchr(szArgument, ':') != NULL))
	{
		ClickPaneTool(pPane, strchr(szArgument, ':') + 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// resultstoolbar:<...>:
// resultstoolbar:<window>: the window's results toolbar's buttons printed, (disabled) and (on) marked.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandResultstoolbar(const char* szArgument, Ptr<CIDEEditorTab>)
{
	Ptr<CIDEResultsPane>	pPane;

	pPane = FindResultsPane(szArgument);
	if (pPane.IsNotNull())
	{
		PrintPaneToolbar(pPane);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// resultsempty:<...>:
// resultsempty:<window>: the dim line the window shows before its first results, as "Results empty: <text>", or
// "Results empty: none" while it shows its tree and preview.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandResultsempty(const char* szArgument, Ptr<CIDEEditorTab>)
{
	Ptr<CIDEResultsPane>	pPane;
	const char*				szText;

	pPane = FindResultsPane(szArgument);
	if (pPane.IsNotNull())
	{
		szText = pPane->GetShownEmptyText();
		printf("Results empty: %s\n", szText ? szText : "none");
		fflush(stdout);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// resultsmenuclick:<...>:
// resultsmenuclick:<window>:<item>: that item of the window's open results menu clicked, one in a sub menu by
// <sub menu>/<item>.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandResultsmenuclick(const char* szArgument, Ptr<CIDEEditorTab>)
{
	Ptr<CIDEResultsPane>	pPane;

	pPane = FindResultsPane(szArgument);
	if (pPane.IsNotNull() && (strchr(szArgument, ':') != NULL))
	{
		ClickMenuItem(pPane->GetMenu(), strchr(szArgument, ':') + 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// printresults:<...>:
// printresults:<window>: the window's results tree, each node indented by its depth, an excluded one marked.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintresults(const char* szArgument, Ptr<CIDEEditorTab>)
{
	Ptr<CIDEResultsPane>	pPane;

	pPane = FindResultsPane(szArgument);
	if (pPane.IsNotNull())
	{
		PrintTree(pPane->GetTree(), MAX_SIZE);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// printshownresults:<...>:
// printshownresults:<window>: the rows of the window's results tree that can be seen, the open nodes', as Export writes
// them, then the selected one as "Results selected: <text>" (none, if none is).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintshownresults(const char* szArgument, Ptr<CIDEEditorTab>)
{
	Ptr<CIDEResultsPane>	pPane;
	CChars					szText;

	pPane = FindResultsPane(szArgument);
	if (pPane.IsNotNull())
	{
		szText.Init();
		pPane->AppendShownText(&szText);
		printf("%s", szText.Text());
		szText.Set("none");
		if (pPane->GetTree()->GetSelectedNode() != TREE_NO_NODE)
		{
			szText.Clear();
			pPane->GetTree()->GetNodeText(pPane->GetTree()->GetSelectedNode(), &szText);
		}
		printf("Results selected: %s\n", szText.Text());
		fflush(stdout);
		szText.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// printfindparts:
// The Find tool window's rows with their parts marked, as the usageparts step's.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintfindparts(const char*, Ptr<CIDEEditorTab>)
{
	PrintTreeParts(mpcContent->GetFindWindow()->GetFindTree());
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// printfind:
// The Find tool window's tree, each node indented by its depth.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintfind(const char*, Ptr<CIDEEditorTab>)
{
	PrintTree(mpcContent->GetFindWindow()->GetFindTree(), MAX_SIZE);
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// rename:
// Rename's dialog for what is at the caret, from a tick as it must be.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandRename(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetRename()->ShowRename();
}


//////////////////////////////////////////////////////////////////////////
//
// safedelete:
// Safe Delete's dialogs for what is at the caret.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandSafedelete(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetSafeDelete()->ShowSafeDelete();
}


//////////////////////////////////////////////////////////////////////////
//
// introducefield:
// Introduce Field's dialog for the selection.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandIntroducefield(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetIntroduceVariable()->ShowIntroduce(IDE_INTRODUCE_FIELD);
}


//////////////////////////////////////////////////////////////////////////
//
// introduceconstant:
// Introduce Constant's dialog for the selection.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandIntroduceconstant(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetIntroduceVariable()->ShowIntroduce(IDE_INTRODUCE_CONSTANT);
}


//////////////////////////////////////////////////////////////////////////
//
// introduceparameter:
// Introduce Parameter's dialog for the selection.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandIntroduceparameter(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetIntroduceVariable()->ShowIntroduce(IDE_INTRODUCE_PARAMETER);
}


//////////////////////////////////////////////////////////////////////////
//
// introducevariable:
// Introduce Variable's dialog for the selection.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandIntroducevariable(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetIntroduceVariable()->ShowIntroduce();
}


//////////////////////////////////////////////////////////////////////////
//
// pullmembersup:
// Pull Members Up's dialog for the class at the caret.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPullmembersup(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetMoveMembers()->ShowMove(true);
}


//////////////////////////////////////////////////////////////////////////
//
// pushmembersdown:
// Push Members Down's dialog for the class at the caret.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPushmembersdown(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetMoveMembers()->ShowMove(false);
}


//////////////////////////////////////////////////////////////////////////
//
// extractsuperclass:
// Extract Superclass's dialog for the class at the caret.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandExtractsuperclass(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetExtractClass()->ShowExtract(IDE_EXTRACT_SUPERCLASS);
}


//////////////////////////////////////////////////////////////////////////
//
// extractinterface:
// Extract Interface's dialog for the class at the caret.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandExtractinterface(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetExtractClass()->ShowExtract(IDE_EXTRACT_INTERFACE);
}


//////////////////////////////////////////////////////////////////////////
//
// extractclass:
// Extract Class's dialog for the class at the caret.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandExtractclass(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetExtractClass()->ShowExtract(IDE_EXTRACT_DELEGATE);
}


//////////////////////////////////////////////////////////////////////////
//
// extracttemplateparameter:
// Extract Template Parameter's dialog for the type at the caret.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandExtracttemplateparameter(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetTemplateParameter()->ShowExtract();
}


//////////////////////////////////////////////////////////////////////////
//
// convertmacro:
// Convert Macro's dialog for the macro at the caret.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandConvertmacro(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetConvertMacro()->ShowConvert();
}


//////////////////////////////////////////////////////////////////////////
//
// encapsulatefield:
// Encapsulate Field's dialog for the field at the caret.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandEncapsulatefield(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetEncapsulateField()->ShowEncapsulate();
}


//////////////////////////////////////////////////////////////////////////
//
// extractmethod:
// Extract Method's dialog for the selection.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandExtractmethod(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetExtractMethod()->ShowExtract();
}


//////////////////////////////////////////////////////////////////////////
//
// introducetypedef:
// Introduce Typedef's dialog for the selection.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandIntroducetypedef(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetIntroduceTypedef()->ShowIntroduce();
}


//////////////////////////////////////////////////////////////////////////
//
// inlinevariable:
// Inline Variable for the variable at the caret, with Problems Detected if anything is in the way.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandInlinevariable(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetInlineVariable()->ShowInline();
}


//////////////////////////////////////////////////////////////////////////
//
// copyclass:
// Copy Class's dialog for the class at the caret.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandCopyclass(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetMoveClass()->ShowCopy();
}


//////////////////////////////////////////////////////////////////////////
//
// moveclass:
// Move Class to Its Own Files' dialog for the class at the caret.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandMoveclass(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetMoveClass()->ShowMove();
}


//////////////////////////////////////////////////////////////////////////
//
// changesignature:
// Change Signature's dialogs for the function at the caret (HCP65_IDE_SIGNATURE_EDITS is what is done in the first).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandChangesignature(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetChangeSignature()->ShowChangeSignature();
}


//////////////////////////////////////////////////////////////////////////
//
// closetab:
// The active document closed, as its tab's cross does.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandClosetab(const char*, Ptr<CIDEEditorTab>)
{
	if (HasActiveTab())
	{
		mpcContent->GetDock()->Close(mpcContent->GetDocuments()->GetActiveTab()->GetDockPane());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// closeall:
// Window, Close All Documents.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandCloseall(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetDocuments()->CloseAllFiles();
}


//////////////////////////////////////////////////////////////////////////
//
// exit:
// File, Exit.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandExit(const char*, Ptr<CIDEEditorTab>)
{
	if (mpcContent->GetCloseGuard()->RequestExit())
	{
		mpcContent->GetWindow()->Stop();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// gotosource:
// Control+B.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandGotosource(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetNavigator()->GoToSource();
}


//////////////////////////////////////////////////////////////////////////
//
// switchfile:
// Alt+O.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandSwitchfile(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetNavigator()->SwitchHeaderSource();
}


//////////////////////////////////////////////////////////////////////////
//
// printmenus:
// Every menu, as it is when it opens: the menu bar's, the editors' and Solution Explorer's.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintmenus(const char*, Ptr<CIDEEditorTab>)
{
	size	i;

	for (i = 0; i < mpcContent->GetMenuBar()->NumMenus(); i++)
	{
		PrintMenu(mpcContent->GetMenuBar()->GetItem(i)->GetCaption(), mpcContent->GetMenuBar()->GetItem(i)->GetMenu());
	}
	PrintMenu("Editor", mpcContent->GetEditorMenu());
	PrintMenu("Explorer", mpcContent->GetSolutions()->GetExplorerMenu());
	PrintMenu("New", mpcContent->GetNewFile()->GetPopupMenu());
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// printkeys:
// Every command with keys, and whether the keyboard gives them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintkeys(const char*, Ptr<CIDEEditorTab>)
{
	size				i;
	size				j;
	Ptr<CCommand>		pCommand;
	CComponentInput*	pcInput;

	pcInput = mpcContent->GetWindow()->GetComponentInput();
	for (i = 0; i < mpcContent->GetCommands()->NumCommands(); i++)
	{
		pCommand = mpcContent->GetCommands()->GetCommand(i);
		for (j = 0; j < pCommand->NumKeys(); j++)
		{
			printf("Keys: %s %s %s\n", pCommand->GetName(), pCommand->GetKeys(j), ((pcInput != NULL) && pcInput->IsBound(pCommand->GetKeys(j), pCommand->GetKeysContext(j))) ? "bound" : "NOT BOUND");
		}
	}
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// printbuttons:
// The toolbar's buttons' commands.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintbuttons(const char*, Ptr<CIDEEditorTab>)
{
	printf("Buttons: Run [%s] Debug [%s] Profile [%s]\n", GetCommandName(mpcContent->GetRunning()->GetStartButton()), GetCommandName(mpcContent->GetDebugging()->GetDebugButton()),
		   GetCommandName(mpcContent->GetDebugging()->GetProfileButton()));
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// command:<...>:
// command:<name>, the window's command run by name (Debug.StepOver), as its keys would.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandCommand(const char* szArgument, Ptr<CIDEEditorTab>)
{
	if (!mpcContent->GetCommands()->Run(szArgument))
	{
		printf("Command [%s] not found, not enabled or did nothing.\n", szArgument);
		fflush(stdout);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// clickmenu:<...>:
// clickmenu:<menu>/<item>[/<item>], a menu bar menu's (or Editor's or Explorer's) item clicked.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandClickmenu(const char* szArgument, Ptr<CIDEEditorTab>)
{
	ClickMenu(szArgument);
}


//////////////////////////////////////////////////////////////////////////
//
// printdiffs:
// Each diff's tab, '>' before the active one.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintdiffs(const char*, Ptr<CIDEEditorTab>)
{
	size	i;

	printf("Diffs:");
	for (i = 0; i < mpcContent->GetDiffs()->NumDiffs(); i++)
	{
		printf(" [%s%s]", (mpcContent->GetDiffs()->GetDiff(i) == mpcContent->GetDiffs()->GetActiveDiff()) ? ">" : "", mpcContent->GetDiffs()->GetDiff(i)->GetDockPane()->GetTitle());
	}
	printf("\n");
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// printdifftext:
// The active diff's sides: each one's title, then its text, and which of its blocks the view is at.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintdifftext(const char*, Ptr<CIDEEditorTab>)
{
	if (mpcContent->GetDiffs()->GetActiveDiff().IsNotNull())
	{
		Ptr<CDiffView>	pView;

		pView = mpcContent->GetDiffs()->GetActiveDiff()->GetView();
		printf("Diff left [%s]:\n%s\n", pView->GetTitle(TDS_Left)->GetText(), pView->GetDiff()->GetContent1()->Text());
		printf("Diff right [%s]:\n%s\n", pView->GetTitle(TDS_Right)->GetText(), pView->GetDiff()->GetContent2()->Text());
		printf("Diff block: %d of %d\n", (int)pView->GetCurrentBlock() + 1, (int)pView->GetDiff()->NumBlocks());
	}
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// The first solution's directory, with a separator after it, appended to
// pszDest: what printprojectfiles, printdiskfile: and printdisklines:
// name files from.  Nothing if no solution is open.
//
//////////////////////////////////////////////////////////////////////////
CChars* CIDEScript::AppendFirstSolutionDirectory(CChars* pszDest)
{
	if (mpcContent->GetWorkspace()->NumProjects() > 0)
	{
		pszDest->Append(mpcContent->GetWorkspace()->GetProjectSolution(0)->GetDirectory());
		if (!pszDest->EndsWith(FILE_SEPARATOR[0]))
		{
			pszDest->Append(FILE_SEPARATOR[0]);
		}
	}
	return pszDest;
}


//////////////////////////////////////////////////////////////////////////
//
// printprojectfiles:
// The projects' files, named from the first solution's directory.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintprojectfiles(const char*, Ptr<CIDEEditorTab>)
{
	CChars		szDirectory;
	const char*	szFile;
	size		i;

	szDirectory.Init();
	AppendFirstSolutionDirectory(&szDirectory);
	printf("Project files:");
	for (i = 0; i < mpcContent->GetCodeModel()->NumProjectFiles(); i++)
	{
		szFile = mpcContent->GetCodeModel()->GetProjectFile(i);
		if (strncmp(szFile, szDirectory.Text(), szDirectory.Length()) == 0)
		{
			szFile += szDirectory.Length();
		}
		printf(" %s", szFile);
	}
	printf("\n");
	szDirectory.Kill();
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// printdiskfile:<file>:
// One file's text as it is on the disk, named from the first solution's directory.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintdiskfile(const char* szArgument, Ptr<CIDEEditorTab>)
{
	CTextFile	cFile;
	CChars		szPath;

	szPath.Init();
	AppendFirstSolutionDirectory(&szPath)->Append(szArgument);
	cFile.Init();
	printf("Disk file %s:\n%s\n", szArgument, cFile.Read(szPath.Text()) ? cFile.Text() : "(none)");
	cFile.Kill();
	szPath.Kill();
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// printdisklines:<...>:
// One file's text as it is on the disk, each line after its number ("12|	int	miCount;"), so a check can say
// which line something is on, and that a line is blank.  Named from the first solution's directory.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintdisklines(const char* szArgument, Ptr<CIDEEditorTab>)
{
	CTextFile	cFile;
	CChars		szPath;
	char*		szText;
	char*		szEnd;
	int			iLine;

	szPath.Init();
	AppendFirstSolutionDirectory(&szPath)->Append(szArgument);
	cFile.Init();
	printf("Disk lines %s:\n", szArgument);
	if (cFile.Read(szPath.Text()))
	{
		iLine = 1;
		for (szText = cFile.Text(); *szText != '\0'; iLine++)
		{
			for (szEnd = szText; (*szEnd != '\0') && (*szEnd != '\n'); szEnd++)
			{
			}
			printf("%d|%.*s\n", iLine, (int)(((szEnd > szText) && (szEnd[-1] == '\r')) ? (szEnd - szText - 1) : (szEnd - szText)), szText);
			szText = (*szEnd == '\n') ? szEnd + 1 : szEnd;
		}
		printf("%d lines\n", iLine - 1);
	}
	else
	{
		printf("(none)\n");
	}
	cFile.Kill();
	szPath.Kill();
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// diskwrite:<file>|<text>
// Writes the text (\n in it a line's end) to the file, named from the
// first solution's directory, as another program would: not through the
// IDE.  The watcher is waited for first, so the write is told.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandDiskwrite(const char* szArgument, Ptr<CIDEEditorTab>)
{
	CTextFile	cFile;
	CChars		szPath;
	CChars		szText;
	const char*	szBar;

	szBar = strchr(szArgument, '|');
	if (szBar == NULL)
	{
		printf("diskwrite: [%s] has no |\n", szArgument);
		fflush(stdout);
		return;
	}
	szPath.Init();
	AppendFirstSolutionDirectory(&szPath)->Append(szArgument, (size)(szBar - szArgument));
	szText.Init(szBar + 1);
	szText.Replace("\\n", "\n");
	mpcContent->GetExternalChanges()->WaitUntilWatching(IDE_SCRIPT_EXTERNAL_WAIT);
	mpcContent->GetExternalChanges()->ExpectChange();
	cFile.Init(szText.Text());
	if (!cFile.Write(szPath.Text()))
	{
		printf("diskwrite: could not write [%s]\n", szPath.Text());
		fflush(stdout);
	}
	cFile.Kill();
	szText.Kill();
	szPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// diskdelete:<file>
// Deletes the file, named from the first solution's directory, as another
// program would.  The watcher is waited for first, so it is told.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandDiskdelete(const char* szArgument, Ptr<CIDEEditorTab>)
{
	CFileUtil	cFileUtil;
	CChars		szPath;

	szPath.Init();
	AppendFirstSolutionDirectory(&szPath)->Append(szArgument);
	mpcContent->GetExternalChanges()->WaitUntilWatching(IDE_SCRIPT_EXTERNAL_WAIT);
	mpcContent->GetExternalChanges()->ExpectChange();
	if (!cFileUtil.Delete(szPath.Text()))
	{
		printf("diskdelete: could not delete [%s]\n", szPath.Text());
		fflush(stdout);
	}
	szPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// diskreplace:<file>|<old>|<new>
// The file's text with its first <old> made <new> (\n in either a line's
// end), as another program would change it; named from the first
// solution's directory.  The watcher is waited for first, so it is told.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandDiskreplace(const char* szArgument, Ptr<CIDEEditorTab>)
{
	CTextFile	cFile;
	CChars		szPath;
	CChars		szOld;
	CChars		szNew;
	CChars		szText;
	const char*	szBar;
	const char*	szSecond;
	const char*	szFound;
	size		uiAt;
	bool		bReplaced;

	szBar = strchr(szArgument, '|');
	szSecond = (szBar != NULL) ? strchr(szBar + 1, '|') : NULL;
	if (szSecond == NULL)
	{
		printf("diskreplace: [%s] isn't <file>|<old>|<new>\n", szArgument);
		fflush(stdout);
		return;
	}
	szPath.Init();
	AppendFirstSolutionDirectory(&szPath)->Append(szArgument, (size)(szBar - szArgument));
	szOld.Init();
	szOld.Append(szBar + 1, (size)(szSecond - szBar - 1));
	szOld.Replace("\\n", "\n");
	szNew.Init(szSecond + 1);
	szNew.Replace("\\n", "\n");
	cFile.Init();
	bReplaced = false;
	if (cFile.Read(szPath.Text()))
	{
		szText.Init(cFile.Text());
		szFound = strstr(szText.Text(), szOld.Text());
		if (szFound != NULL)
		{
			uiAt = (size)(szFound - szText.Text());
			szText.Remove(uiAt, uiAt + szOld.Length());
			szText.Insert(uiAt, szNew.Text());
			bReplaced = true;
			mpcContent->GetExternalChanges()->WaitUntilWatching(IDE_SCRIPT_EXTERNAL_WAIT);
			mpcContent->GetExternalChanges()->ExpectChange();
			cFile.Kill();
			cFile.Init(szText.Text());
			cFile.Write(szPath.Text());
		}
		szText.Kill();
	}
	if (!bReplaced)
	{
		printf("diskreplace: [%s] isn't in [%s]\n", szOld.Text(), szPath.Text());
		fflush(stdout);
	}
	cFile.Kill();
	szNew.Kill();
	szOld.Kill();
	szPath.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// waitexternal
// Waits for a change from outside to be noticed since the last diskwrite
// or diskdelete (a few seconds at most), and prints "External: noticed"
// or "External: nothing noticed", once the index has what following it
// gave it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandWaitexternal(const char*, Ptr<CIDEEditorTab>)
{
	bool	bNoticed;

	bNoticed = mpcContent->GetExternalChanges()->WaitForChange(IDE_SCRIPT_EXTERNAL_WAIT);

	//What following it gave the index is in it before the next step.
	mpcContent->GetCodeModel()->WaitForIndexing();
	mpcContent->GetCodeModel()->WaitForEditsThread();
	printf("External: %s\n", bNoticed ? "noticed" : "nothing noticed");
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// waitcompare
// Waits (a few seconds at most) for the compare asked for (File | Reload
// All from Disk) to be done, then does what the tick does with it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandWaitcompare(const char*, Ptr<CIDEEditorTab>)
{
	if (!mpcContent->GetExternalChanges()->WaitForCompare(IDE_SCRIPT_EXTERNAL_WAIT))
	{
		printf("External: the compare wasn't made\n");
		fflush(stdout);
	}
	mpcContent->GetExternalChanges()->PollExternalChanges();
}


//////////////////////////////////////////////////////////////////////////
//
// compareexternal
// Every file held is compared again, as activating the window does, and
// what the compare found taken.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandCompareexternal(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetExternalChanges()->WaitUntilWatching(IDE_SCRIPT_EXTERNAL_WAIT);
	mpcContent->GetExternalChanges()->CompareAll();
	if (!mpcContent->GetExternalChanges()->WaitForCompare(IDE_SCRIPT_EXTERNAL_WAIT))
	{
		printf("External: the compare wasn't made\n");
		fflush(stdout);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// printexternal
// "External: watching 6 files in 1 folders, 2 noticed" (the changes
// noticed in all), then each file noticed and not yet taken, by name, in
// order: "External noticed: Library.cpp".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintexternal(const char*, Ptr<CIDEEditorTab>)
{
	Ptr<CIDEExternalChanges>	pExternal;
	CArrayChars					aszNames;
	CChars						szName;
	size						i;

	pExternal = mpcContent->GetExternalChanges();
	if (!pExternal->IsWatching())
	{
		printf("External: not watching\n");
		fflush(stdout);
		return;
	}
	pExternal->WaitUntilWatching(IDE_SCRIPT_EXTERNAL_WAIT);
	printf("External: watching %d files in %d folders, %d noticed\n", (int)pExternal->NumHeld(), (int)pExternal->NumWatched(), (int)pExternal->NumNoticed());
	aszNames.Init();
	for (i = 0; i < pExternal->GetNoticed()->NumElements(); i++)
	{
		szName.Init(FindPathFileName(pExternal->GetNoticed()->GetKey(i)));
		aszNames.InsertIntoSorted(&szName);
		szName.Kill();
	}
	for (i = 0; i < aszNames.NumElements(); i++)
	{
		printf("External noticed: %s\n", aszNames.GetText(i));
	}
	aszNames.Kill();
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// printgit.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintgit(const char*, Ptr<CIDEEditorTab>)
{
	printf("Git: branch [%s] change popup %s\n", mpcContent->GetGitStatus()->GetBranchButton()->GetCaption(), mpcContent->GetGitStatus()->GetChangePopup().IsNotNull() ? "open" : "closed");
	if (mpcContent->GetGitStatus()->GetChangePopup().IsNotNull() && HasActiveTab())
	{
		//"Git: change popup 0 right of the code's left": the popup's left less the gutter's right, which stays at
		//the view's left when the code is scrolled sideways.
		Ptr<CTextArea>	pGutter;

		pGutter = mpcContent->GetDocuments()->GetActiveTab()->GetCodeEditor()->GetGutter();
		printf("Git: change popup %d right of the code's left\n", (int)(mpcContent->GetGitStatus()->GetChangePopup()->GetParent()->GetPosition().x - pGutter->GetPosition().x - pGutter->GetActualSize().x));
	}
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// printedits:
// Whether the code model's edits thread is working out edited files.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintedits(const char*, Ptr<CIDEEditorTab>)
{
	printf("Edits thread: %s\n", mpcContent->GetCodeModel()->IsProcessingEditedFiles() ? "busy" : "idle");
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// printspans:
// Whether the active editor's coloured spans changed since printspans last looked: when highlights are shown.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintspans(const char*, Ptr<CIDEEditorTab>)
{
	size	uiSpans;

	if (HasActiveTab())
	{
		uiSpans = mpcContent->GetDocuments()->GetEditor()->NumSpans();
		printf("Spans: %s\n", (uiSpans == muiSpans) ? "same" : "changed");
		muiSpans = uiSpans;
		fflush(stdout);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// configuration:<...>:
// As a build configuration chosen in the toolbar: the solutions are indexed again with it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandConfiguration(const char* szArgument, Ptr<CIDEEditorTab>)
{
	mpcContent->GetBuildConfigurations()->SetConfiguration(szArgument);
}


//////////////////////////////////////////////////////////////////////////
//
// waitindex.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandWaitindex(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetCodeModel()->WaitForIndexing();
}


//////////////////////////////////////////////////////////////////////////
//
// printconfig:
// The toolbar's configuration and platform, the run configuration that runs them and the build configuration
// chosen, then each item of the configuration box and, after a bar, of the platform box, then "(open)" if either's
// list is open (configurationbox).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintconfig(const char*, Ptr<CIDEEditorTab>)
{
	Ptr<CComboBox>	pConfigurations;
	Ptr<CComboBox>	pPlatforms;
	size			i;

	pConfigurations = mpcContent->GetBuildConfigurations()->GetConfigurationBox();
	pPlatforms = mpcContent->GetBuildConfigurations()->GetPlatformBox();
	printf("Configuration: [%s|%s] [%s] [%s]:", pConfigurations->GetSelectedText() ? pConfigurations->GetSelectedText() : "", pPlatforms->GetSelectedText() ? pPlatforms->GetSelectedText() : "",
		   mpcContent->GetBuildConfigurations()->GetRunConfigurationName(), mpcContent->GetBuildConfigurations()->GetConfigurationName());
	for (i = 0; i < pConfigurations->NumItems(); i++)
	{
		printf(" %s,", pConfigurations->GetItemText(i));
	}
	printf(" |");
	for (i = 0; i < pPlatforms->NumItems(); i++)
	{
		printf(" %s,", pPlatforms->GetItemText(i));
	}
	printf((pConfigurations->IsOpen() || pPlatforms->IsOpen()) ? " (open)\n" : "\n");
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// configurationbox:
// The toolbar's configuration box opened, as a click on it opens it: its
// list under it (the pictures' building.md).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandConfigurationbox(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetBuildConfigurations()->GetConfigurationBox()->Open();
}


//////////////////////////////////////////////////////////////////////////
//
// toolbarchoose:<configuration|platform>:<item>
// The item of the toolbar's configuration or platform box chosen, as a
// click on it in the box's list chooses it (its selection event).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandToolbarchoose(const char* szArgument, Ptr<CIDEEditorTab>)
{
	Ptr<CComboBox>	pBox;
	const char*		szItem;

	szItem = strchr(szArgument, ':');
	if (szItem == NULL)
	{
		printf("toolbarchoose wants <configuration|platform>:<item>\n");
		fflush(stdout);
		return;
	}
	pBox = (strncmp(szArgument, "platform:", 9) == 0) ? mpcContent->GetBuildConfigurations()->GetPlatformBox() : mpcContent->GetBuildConfigurations()->GetConfigurationBox();
	szItem++;
	if (pBox->SelectText(szItem))
	{
		pBox->GetSelectionEvent()->Call(pBox.operator->());
		return;
	}
	printf("The toolbar has no item [%s]\n", szItem);
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// contextsubmenu:<caption>
// The editor's right-click menu opened, then its submenu captioned so, as
// moving onto it opens it (the pictures' refactoring/index.md).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandContextsubmenu(const char* szArgument, Ptr<CIDEEditorTab>)
{
	Ptr<CMenuContainer>	pMenu;
	size				i;

	if (!HasActiveTab())
	{
		return;
	}
	mpcContent->GetDocuments()->GetEditor()->OpenContextMenu(mpcContent->GetDocuments()->GetEditor()->GetContextMenuPosition());
	pMenu = mpcContent->GetEditorMenu();
	for (i = 0; i < pMenu->NumItems(); i++)
	{
		if (pMenu->GetItem(i)->HasSubMenu() && (StringCompare(pMenu->GetItem(i)->GetText(), szArgument) == 0))
		{
			mpcContent->GetWindow()->Layout();
			pMenu->OpenSubMenu(pMenu->GetItemRow(pMenu->GetItem(i)), false);
			return;
		}
	}
	printf("No submenu [%s].\n", szArgument);
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// dock:<move>
// One of HCP65_IDE_DOCK's moves (RunDockMove) made now: for a tool window
// placed after the script starts (the debugger's, when debugging starts).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandDock(const char* szArgument, Ptr<CIDEEditorTab>)
{
	RunDockMove(szArgument);
}


//////////////////////////////////////////////////////////////////////////
//
// printkeymap:
// The user's keys, as they're kept.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintkeymap(const char*, Ptr<CIDEEditorTab>)
{
	CTextFile	cFile;

	cFile.Init();
	printf("Keymap file:\n%s\n", cFile.Read(mpcContent->GetSettings()->GetKeymapFile()) ? cFile.Text() : "(none)");
	fflush(stdout);
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// printproblems:
// The active editor's problems, as the code model's check last found them: "Problems: <file name> 2 errors, 1
// warning", then each "  <line>:<column> error|warning: <message>"; "Problems: not checked" before it was.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintproblems(const char*, Ptr<CIDEEditorTab>)
{
	Ptr<CIDEEditorTab>	pProblemsTab;
	CIDEProblemList*	pcProblems;
	SIDEProblem*		psProblem;
	size				i;

	pProblemsTab = mpcContent->GetDocuments()->GetActiveTab();
	if (pProblemsTab.IsNull() || !pProblemsTab->HasProblems())
	{
		printf("Problems: not checked\n");
	}
	else
	{
		pcProblems = pProblemsTab->GetProblems();
		printf("Problems: %s %d errors, %d warnings\n", FindPathFileName(pProblemsTab->GetFileName()), (int)pcProblems->NumErrors(), (int)pcProblems->NumWarnings());
		for (i = 0; i < pcProblems->NumProblems(); i++)
		{
			psProblem = pcProblems->Get(i);
			printf("  %d:%d %s: %s\n", (int)psProblem->iLine + 1, (int)psProblem->iColumn + 1, psProblem->bWarning ? "warning" : "error", psProblem->szMessage.Text());
		}
	}
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// printindexing:
// How long the index took to build, and how many units couldn't include something: "Indexing: 5230 ms, 2 units
// with problems", -1 ms while it is still being built; then the Indexing tab's text, which says what they were.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintindexing(const char*, Ptr<CIDEEditorTab>)
{
	printf("Indexing: %d ms, %d units with problems\n", (int)mpcContent->GetCodeModel()->GetIndexingMilliseconds(), (int)mpcContent->GetCodeModel()->NumIndexingProblemUnits());
	printf("Indexing pane:\n%s\n", mpcContent->GetIndexing()->GetPane()->GetOutputArea()->GetText());
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// printindexingthreads:
// The threads Settings' Indexing page has, and those the last indexing ran: "Indexing threads: 0 set, 3 used".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintindexingthreads(const char*, Ptr<CIDEEditorTab>)
{
	printf("Indexing threads: %u set, %d used\n", (unsigned)mpcContent->GetIndexing()->GetThreads(), mpcContent->GetCodeModel()->GetThreads());
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// printfontsize:
// The code's font, once the window has laid it out: "Font size: 14, editor lines 17 pixels, wheel zoom on".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintfontsize(const char*, Ptr<CIDEEditorTab>)
{
	Ptr<CIDEEditorTab>	pSizeTab;
	CInt32Rect			cLine;

	mpcContent->GetWindow()->Layout();
	pSizeTab = mpcContent->GetDocuments()->GetActiveTab();
	cLine.Init(0, 0, 0, 0);
	if (pSizeTab.IsNotNull())
	{
		pSizeTab->GetEditor()->GetLineBounds(0, &cLine);
	}
	printf("Font size: %d, editor lines %d pixels, wheel zoom %s\n", (int)mpcContent->GetSettings()->GetCodeFontSize(), (int)cLine.GetHeight(), mpcContent->GetSettings()->IsWheelZoom() ? "on" : "off");
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// printkeyrepeat:
// What the window's input repeats held keys as: "Key repeat: 500 ms, every 33 ms", or "Key repeat: off".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintkeyrepeat(const char*, Ptr<CIDEEditorTab>)
{
	if ((mpcContent->GetWindow()->GetComponentInput() == NULL) || (mpcContent->GetWindow()->GetComponentInput()->GetRepeatDelay() == 0))
	{
		printf("Key repeat: off\n");
	}
	else
	{
		printf("Key repeat: %d ms, every %d ms\n", (int)mpcContent->GetWindow()->GetComponentInput()->GetRepeatDelay(), (int)mpcContent->GetWindow()->GetComponentInput()->GetRepeatPeriod());
	}
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// printsettings:
// How the user left the IDE, as it's kept.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintsettings(const char*, Ptr<CIDEEditorTab>)
{
	CTextFile	cFile;

	cFile.Init();
	printf("Settings file:\n%s\n", cFile.Read(mpcContent->GetSettings()->GetSettingsFile()) ? cFile.Text() : "(none)");
	fflush(stdout);
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// printbuild:
// What the Build tab shows.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintbuild(const char*, Ptr<CIDEEditorTab>)
{
	printf("Build tab:\n%s\n", mpcContent->GetBuilding()->GetBuildPane()->GetOutput());
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// printanalysis:
// Whether Analyse Solution's run is going on its thread, and whether Analyse Solution and Build > Cancel are offered:
// "Analysis: running, Analyse off, Cancel on".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintanalysis(const char*, Ptr<CIDEEditorTab>)
{
	printf("Analysis: %s, Analyse %s, Cancel %s\n", mpcContent->GetCodeModel()->IsAnalysing() ? "running" : "idle",
		mpcContent->GetBuilding()->CanAnalyse() ? "on" : "off", mpcContent->GetBuilding()->CanCancel() ? "on" : "off");
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// printstatus:
// What the status line shows, as ShowStatus prints it only for a run that keeps no settings.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintstatus(const char*, Ptr<CIDEEditorTab>)
{
	printf("Status line: %s\n", mpcContent->GetStatusBar()->GetMessage());
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// printpath:<path>
// How the IDE shows the path (CIDEPaths), a file's or a folder's, full or
// from the IDE's folder.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintpath(const char* szArgument, Ptr<CIDEEditorTab>)
{
	CChars	szShown;

	szShown.Init();
	mpcContent->GetPaths()->AppendShown(&szShown, szArgument);
	printf("Path shown: %s\n", szShown.Text());
	fflush(stdout);
	szShown.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// printrunconfigurations:
// What each of the workspace's run configurations builds.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintrunconfigurations(const char*, Ptr<CIDEEditorTab>)
{
	size	i;

	for (i = 0; i < mpcContent->GetWorkspace()->NumRunConfigurations(); i++)
	{
		printf("Run configuration: %s builds %s\n", mpcContent->GetWorkspace()->GetRunConfiguration(i)->GetName(), mpcContent->GetWorkspace()->GetRunConfiguration(i)->GetConfiguration());
	}
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// printsystem:
// Where the code model looks for the compiler's own headers.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintsystem(const char*, Ptr<CIDEEditorTab>)
{
	CArrayChars*	paszDirectories;
	size			i;

	paszDirectories = mpcContent->GetCodeModel()->GetSystemDirectories();
	printf("System directories:");
	for (i = 0; i < paszDirectories->NumElements(); i++)
	{
		printf(" %s,", paszDirectories->GetText(i));
	}
	printf("\n");
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// printrun:
// Whether the tool is running, the Run button's icon (Run, or Stop while it runs), and what the Run tab shows.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintrun(const char*, Ptr<CIDEEditorTab>)
{
	printf("Run: %s [%s]\n%s\n", mpcContent->GetRunning()->IsRunning() ? "running" : "not running", mpcContent->GetRunning()->IsStopShown() ? "Stop" : "Run", mpcContent->GetRunning()->GetRunPane()->GetOutput());
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// printexplorer.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintexplorer(const char*, Ptr<CIDEEditorTab>)
{
	CChars	szPath;

	szPath.Init();
	mpcContent->GetSolutions()->GetExplorer()->GetSelectedFilePath(&szPath);
	printf("Explorer: [%s]\n", szPath.Text());
	if (mpcContent->GetSolutions()->IsAlwaysSelect() || mpcContent->GetSolutions()->IsSingleClick())
	{
		printf("Explorer options:%s%s\n", mpcContent->GetSolutions()->IsAlwaysSelect() ? " always select" : "", !mpcContent->GetSolutions()->GetExplorer()->GetTree()->IsDoubleClickActivates() ? " single click" : "");
	}
	szPath.Kill();
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// printtabs:
// Each open file, '>' before the active one, " (deleted)" after one whose
// file was deleted outside the IDE and '*' after one with changes.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrinttabs(const char*, Ptr<CIDEEditorTab>)
{
	size	i;

	printf("Tabs:");
	for (i = 0; i < mpcContent->GetDocuments()->NumTabs(); i++)
	{
		printf(" %s%s%s%s", (mpcContent->GetDocuments()->GetTab(i) == mpcContent->GetDocuments()->GetActiveTab()) ? ">" : "", FindPathFileName(mpcContent->GetDocuments()->GetTab(i)->GetFileName()),
			   mpcContent->GetDocuments()->GetTab(i)->IsDeleted() ? " (deleted)" : "", mpcContent->GetDocuments()->GetTab(i)->IsModified() ? "*" : "");
	}
	printf("\n");
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// tabmenu:
// The active document tab's menu opened under the tab, with Close Multiple's sub menu.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandTabmenu(const char*, Ptr<CIDEEditorTab> pTab)
{
	if (HasActiveTab() && mpcContent->GetDocuments()->GetActiveTab()->GetDockPane()->GetGroup().IsNotNull())
	{
		Ptr<CDockGroup>		pGroup;
		Ptr<CTabComponent>	pTab;
		Ptr<CMenuContainer>	pMenu;
		size				i;

		pGroup = mpcContent->GetDocuments()->GetActiveTab()->GetDockPane()->GetGroup();
		pTab = pGroup->GetTab(mpcContent->GetDocuments()->GetActiveTab()->GetDockPane());
		pGroup->OpenMenu(mpcContent->GetDocuments()->GetActiveTab()->GetDockPane(), SInt32Vec2(pTab->GetPosition().x + 10, pTab->GetPosition().y + pTab->GetActualSize().y));
		pMenu = pGroup->GetMenu(mpcContent->GetDocuments()->GetActiveTab()->GetDockPane());
		for (i = 0; i < pMenu->NumItems(); i++)
		{
			if (pMenu->GetItem(i)->HasSubMenu())
			{
				mpcContent->GetWindow()->Layout();
				pMenu->OpenSubMenu(pMenu->GetItemRow(pMenu->GetItem(i)), false);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// diffmenu:
// The active diff tab's context menu opened as the Menu key opens it, and printed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandDiffmenu(const char*, Ptr<CIDEEditorTab>)
{
	if (mpcContent->GetDiffs()->GetActiveDiff().IsNotNull())
	{
		Ptr<CDiffView>	pView;

		pView = mpcContent->GetDiffs()->GetActiveDiff()->GetView();
		mpcContent->GetWindow()->Layout();
		pView->OpenContextMenu(pView->GetContextMenuPosition());
		PrintOpenMenu("Diff", pView->GetContextMenu());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// contextmenu:
// The active editor's context menu opened at its caret, as the Menu key does.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandContextmenu(const char*, Ptr<CIDEEditorTab>)
{
	if (HasActiveTab())
	{
		mpcContent->GetDocuments()->GetEditor()->OpenContextMenu(mpcContent->GetDocuments()->GetEditor()->GetContextMenuPosition());
	}
}
