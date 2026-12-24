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
#include <string.h>
#include "BaseLib/ArrayChars.h"
#include "BaseLib/StringHelper.h"
#include "IDEContent.h"
#include "IDEScript.h"


//////////////////////////////////////////////////////////////////////////
//
// The script's steps for the Commit and Git tool windows (see
// IDEScript.cpp's table).  gitdone, one of the debugger's waits, waits for
// what they started.
//
//////////////////////////////////////////////////////////////////////////


//////////////////////////////////////////////////////////////////////////
//
// The Commit window's row of szName, a file's or a group's, selected; or
// says it has none.
//
//////////////////////////////////////////////////////////////////////////
int32 CIDEScript::SelectCommitRow(const char* szName)
{
	Ptr<CIDECommit>	pCommit;
	int32			iNode;

	pCommit = mpcContent->GetCommit();
	pCommit->PollCommit();
	iNode = pCommit->FindNode(szName);
	if (iNode == TREE_NO_NODE)
	{
		printf("Commit: no row [%s]\n", szName);
		fflush(stdout);
		return TREE_NO_NODE;
	}
	pCommit->GetTree()->SelectNode(iNode);
	return iNode;
}


//////////////////////////////////////////////////////////////////////////
//
// committick:<name>: the row's box pressed.  commitselect:<name>: the row
// selected, with the keys in the tree.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandCommittick(const char* szArgument, Ptr<CIDEEditorTab>)
{
	int32	iNode;

	iNode = SelectCommitRow(szArgument);
	if (iNode != TREE_NO_NODE)
	{
		mpcContent->GetCommit()->GetTree()->ToggleNodeChecked(iNode);
	}
}


void CIDEScript::CommandCommitselect(const char* szArgument, Ptr<CIDEEditorTab>)
{
	if (SelectCommitRow(szArgument) != TREE_NO_NODE)
	{
		mpcContent->GetWindow()->GetFocus()->SetFocus(mpcContent->GetCommit()->GetTree());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// commitmessage:<text>: the message typed over what is there, "\n" a line
// end.  commitamend: Amend's box pressed.  commitrun: Commit clicked, if
// it can be.  commitcommand:<name>: one of the window's own commands run
// ("Commit.ShowDiff"), if it can be.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandCommitmessage(const char* szArgument, Ptr<CIDEEditorTab>)
{
	CChars	szText;

	szText.Init(szArgument);
	szText.Replace("\\n", "\n");
	mpcContent->GetCommit()->SetMessage(szText.Text());
	szText.Kill();
}


void CIDEScript::CommandCommitamend(const char*, Ptr<CIDEEditorTab>)
{
	mpcContent->GetCommit()->GetAmend()->Toggle();
}


void CIDEScript::CommandCommitrun(const char*, Ptr<CIDEEditorTab>)
{
	if (!mpcContent->GetCommit()->Commit(false))
	{
		printf("Commit: can't\n");
		fflush(stdout);
	}
}


//commitpush: Commit and Push... clicked, as commitrun does Commit.
void CIDEScript::CommandCommitpush(const char*, Ptr<CIDEEditorTab>)
{
	if (!mpcContent->GetCommit()->Commit(true))
	{
		printf("Commit: can't\n");
		fflush(stdout);
	}
}


void CIDEScript::CommandCommitcommand(const char* szArgument, Ptr<CIDEEditorTab>)
{
	RunNamedCommand("Commit", szArgument, mpcContent->GetCommit()->GetCommands());
}


//////////////////////////////////////////////////////////////////////////
//
// One of a tool window's own commands run, if it can be; or why not.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::RunNamedCommand(const char* szWindow, const char* szName, Ptr<CCommandSet> pCommands)
{
	Ptr<CCommand>	pCommand;

	pCommand = pCommands->Find(szName);
	if (pCommand.IsNull() || !pCommand->IsEnabled())
	{
		printf("%s: [%s] %s\n", szWindow, szName, pCommand.IsNull() ? "isn't a command" : "disabled");
		fflush(stdout);
		return;
	}
	pCommand->Run();
}


//////////////////////////////////////////////////////////////////////////
//
// printcommit: the Commit window as text (CIDECommit::Print), each line
// after "Commit| ".  printgitconsole: the Git window's console, after
// "Console| ", and whether its tab is shown.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintcommit(const char*, Ptr<CIDEEditorTab>)
{
	CChars	szText;

	mpcContent->GetCommit()->PollCommit();
	szText.Init();
	mpcContent->GetCommit()->Print(&szText);
	PrintPrefixedLines("Commit| ", szText.Text());
	szText.Kill();
}


void CIDEScript::CommandPrintgitconsole(const char*, Ptr<CIDEEditorTab>)
{
	printf("Console %s\n", mpcContent->GetDock()->IsPaneVisible(mpcContent->GetGitWindow()->GetTool()) ? "shown" : "hidden");
	PrintPrefixedLines("Console| ", mpcContent->GetGitCommands()->GetConsole()->GetText());
}


void CIDEScript::PrintPrefixedLines(const char* szPrefix, const char* szText)
{
	CArrayChars	aszLines;
	size		i;

	aszLines.Init();
	aszLines.Split(szText, '\n');
	for (i = 0; i < aszLines.NumElements(); i++)
	{
		if ((i + 1 < aszLines.NumElements()) || (aszLines.GetText(i)[0] != '\0'))
		{
			printf("%s%s\n", szPrefix, aszLines.GetText(i));
		}
	}
	fflush(stdout);
	aszLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// logfilter:<which>=<value>: one of the log's filters set as if by hand:
// text, user or path typed; branch or date chosen; regex or case ticked
// or not (no value).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandLogfilter(const char* szArgument, Ptr<CIDEEditorTab>)
{
	Ptr<CIDEGitLog>	pLog;
	CChars			szWhich;
	const char*		szValue;
	bool			bFound;

	pLog = mpcContent->GetGitLog();
	szValue = strchr(szArgument, '=');
	szWhich.Init();
	szWhich.Append(szArgument, szValue ? (size)(szValue - szArgument) : strlen(szArgument));
	szValue = szValue ? szValue + 1 : "";
	bFound = true;
	if (szWhich.Equals("text"))
	{
		pLog->GetTextField()->SetText(szValue);
	}
	else if (szWhich.Equals("user"))
	{
		pLog->GetAuthorField()->SetText(szValue);
	}
	else if (szWhich.Equals("path"))
	{
		pLog->GetPathField()->SetText(szValue);
	}
	else if (szWhich.Equals("branch"))
	{
		bFound = ChooseItem(pLog->GetBranchBox(), szValue);
	}
	else if (szWhich.Equals("date"))
	{
		bFound = ChooseItem(pLog->GetDateBox(), szValue);
	}
	else if (szWhich.Equals("regex"))
	{
		pLog->GetRegexBox()->Toggle();
	}
	else if (szWhich.Equals("case"))
	{
		pLog->GetMatchCaseBox()->Toggle();
	}
	else
	{
		bFound = false;
	}
	if (!bFound)
	{
		printf("Log: no filter [%s]\n", szArgument);
		fflush(stdout);
	}
	szWhich.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A combo box's item chosen from its open list.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEScript::ChooseItem(Ptr<CComboBox> pBox, const char* szText)
{
	size	i;

	for (i = 0; i < pBox->NumItems(); i++)
	{
		if (StringCompare(pBox->GetItemText(i), szText) == 0)
		{
			pBox->Open();
			pBox->GetMenu()->Click(pBox->GetMenu()->GetItem(i));
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// logselect:<text>: the first commit whose row has the text selected, as
// a click does.  logfile:<name>: the same for the files of the commit
// shown.  logcommand:<name>: a command of the log's menu ("Log.CopyHash")
// or of the files' ("Files.ShowDiff") run, if it can be.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandLogselect(const char* szArgument, Ptr<CIDEEditorTab>)
{
	SelectStartingNode("Log", szArgument, mpcContent->GetGitLog()->GetTable()->GetTree());
}


void CIDEScript::CommandLogfile(const char* szArgument, Ptr<CIDEEditorTab>)
{
	SelectStartingNode("Log files", szArgument, mpcContent->GetGitLog()->GetDetails()->GetFiles());
}


void CIDEScript::SelectStartingNode(const char* szWindow, const char* szText, Ptr<CTreeContainer> pTree)
{
	CChars	szNode;
	int32	iNode;
	bool	bFound;

	bFound = false;
	for (iNode = 0; (iNode < pTree->NumNodes()) && !bFound; iNode++)
	{
		szNode.Init();
		pTree->GetNodeText(iNode, &szNode);
		bFound = szNode.Contains(szText);
		szNode.Kill();
		if (bFound)
		{
			pTree->SelectNode(iNode);
			mpcContent->GetWindow()->GetFocus()->SetFocus(pTree);
		}
	}
	if (!bFound)
	{
		printf("%s: no row [%s]\n", szWindow, szText);
		fflush(stdout);
	}
}


void CIDEScript::CommandLogcommand(const char* szArgument, Ptr<CIDEEditorTab>)
{
	Ptr<CIDEGitLog>	pLog;

	pLog = mpcContent->GetGitLog();
	RunNamedCommand("Log", szArgument, StringStartsWith(szArgument, "Files.") ? pLog->GetDetails()->GetCommands() : pLog->GetCommands());
}


//////////////////////////////////////////////////////////////////////////
//
// printlog: the log's rows as text (CIDEGitLog::Print), each line after
// "Log| ".  printlogcommit: the commit beside it (CIDEGitCommitPane::
// Print), after "Shown| ".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandPrintlog(const char*, Ptr<CIDEEditorTab>)
{
	CChars	szText;

	szText.Init();
	mpcContent->GetGitLog()->Print(&szText);
	PrintPrefixedLines("Log| ", szText.Text());
	szText.Kill();
}


void CIDEScript::CommandPrintlogcommit(const char*, Ptr<CIDEEditorTab>)
{
	CChars	szText;

	szText.Init();
	mpcContent->GetGitLog()->GetDetails()->Print(&szText);
	PrintPrefixedLines("Shown| ", szText.Text());
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The steps of the file's history that can be seen, as the log's are:
// historyselect:<text>, historycommand:<name>, and printhistory, each line
// after "History| ".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandHistoryselect(const char* szArgument, Ptr<CIDEEditorTab>)
{
	Ptr<CIDEGitHistoryTab>	pHistory;

	pHistory = mpcContent->GetGitHistory()->GetShown();
	if (pHistory.IsNotNull())
	{
		SelectStartingNode("History", szArgument, pHistory->GetTable()->GetTree());
	}
}


void CIDEScript::CommandHistorycommand(const char* szArgument, Ptr<CIDEEditorTab>)
{
	Ptr<CIDEGitHistoryTab>	pHistory;

	pHistory = mpcContent->GetGitHistory()->GetShown();
	if (pHistory.IsNotNull())
	{
		RunNamedCommand("History", szArgument, pHistory->GetCommands());
	}
}


void CIDEScript::CommandPrinthistory(const char*, Ptr<CIDEEditorTab>)
{
	Ptr<CIDEGitHistoryTab>	pHistory;
	CChars					szText;

	szText.Init();
	pHistory = mpcContent->GetGitHistory()->GetShown();
	if (pHistory.IsNotNull())
	{
		pHistory->Print(&szText);
	}
	else
	{
		szText.Append("none shown\n");
	}
	PrintPrefixedLines("History| ", szText.Text());
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// branchselect:<text>: the first item of the open branches popup whose
// name is the text chosen, as Enter does.  branchmenu:<caption>: the item
// clicked in the branch's menu, which that opened.  printbranches: the
// popup's rows, each after "Branches| ", and its open menu's items.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandBranchselect(const char* szArgument, Ptr<CIDEEditorTab>)
{
	Ptr<CChooserPopup>	pPopup;
	size				i;

	pPopup = mpcContent->GetGitBranches()->GetPopup();
	for (i = 0; pPopup.IsNotNull() && pPopup->IsOpen() && (i < pPopup->NumRows()); i++)
	{
		if ((pPopup->GetRowItem(i)->uiData != CHOOSER_HEADING) && pPopup->GetRowItem(i)->szName.Equals(szArgument))
		{
			pPopup->SelectRow((int32)i);
			pPopup->ChooseSelected();
			return;
		}
	}
	printf("Branches: no row [%s]\n", szArgument);
	fflush(stdout);
}


Ptr<CMenuContainer> CIDEScript::FindBranchMenu(void)
{
	Ptr<CChooserPopup>	pPopup;
	Ptr<CMenuContainer>	pMenu;
	size				i;

	pPopup = mpcContent->GetGitBranches()->GetPopup();
	for (i = 0; pPopup.IsNotNull() && pPopup->IsOpen() && (i < pPopup->NumItems()); i++)
	{
		pMenu = pPopup->GetItemMenu(i);
		if (pMenu.IsNotNull() && pMenu->IsOpen())
		{
			return pMenu;
		}
	}
	return NULL;
}


void CIDEScript::CommandBranchmenu(const char* szArgument, Ptr<CIDEEditorTab>)
{
	Ptr<CMenuContainer>	pMenu;
	size				i;

	pMenu = FindBranchMenu();
	for (i = 0; pMenu.IsNotNull() && (i < pMenu->NumItems()); i++)
	{
		if (StringCompare(pMenu->GetItem(i)->GetText(), szArgument) == 0)
		{
			pMenu->Click(pMenu->GetItem(i));
			return;
		}
	}
	printf("Branches: no menu item [%s]\n", szArgument);
	fflush(stdout);
}


void CIDEScript::CommandPrintbranches(const char*, Ptr<CIDEEditorTab>)
{
	Ptr<CChooserPopup>	pPopup;
	Ptr<CMenuContainer>	pMenu;
	SGoToItem*			psItem;
	size				i;

	pPopup = mpcContent->GetGitBranches()->GetPopup();
	if (pPopup.IsNull() || !pPopup->IsOpen())
	{
		printf("Branches: closed\n");
		fflush(stdout);
		return;
	}
	printf("Branches: %s\n", pPopup->GetTitle());
	for (i = 0; i < pPopup->NumRows(); i++)
	{
		psItem = pPopup->GetRowItem(i);
		if (psItem->uiData == CHOOSER_HEADING)
		{
			printf("Branches| [%s]\n", psItem->szName.Text());
		}
		else
		{
			printf("Branches|   %s | %s\n", psItem->szName.Text(), psItem->szLocation.Text());
		}
	}
	pMenu = FindBranchMenu();
	if (pMenu.IsNotNull())
	{
		printf("Branches menu:");
		for (i = 0; i < pMenu->NumItems(); i++)
		{
			printf("%s %s", (i > 0) ? "," : "", pMenu->GetItem(i)->GetText());
		}
		printf("\n");
	}
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// The Conflicts dialog as it is answered, each line after "Conflicts| ".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::PrintConflicts(void)
{
	CChars	szText;

	szText.Init();
	mpcContent->GetGitConflicts()->Print(&szText);
	PrintPrefixedLines("Conflicts| ", szText.Text());
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The merge tool as it is answered, each line after "Merge| ".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::PrintMerge(void)
{
	CChars	szText;

	szText.Init();
	mpcContent->GetMergeTool()->Print(&szText);
	PrintPrefixedLines("Merge| ", szText.Text());
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The Push dialog as it is answered, each line after "Push| ".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::PrintPush(void)
{
	CChars	szText;

	szText.Init();
	mpcContent->GetGitPush()->Print(&szText);
	PrintPrefixedLines("Push| ", szText.Text());
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// rungit:<arguments>: git run in the first solution's folder, its
// arguments apart at spaces, and what it wrote printed after "git| ": what
// the IDE did to the repository, or something done to it from outside.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::CommandRungit(const char* szArgument, Ptr<CIDEEditorTab>)
{
	CArrayChars	aszArguments;
	CChars		szFolder;
	CChars		szOutput;
	CChars		szErrors;
	bool		bResult;

	aszArguments.Init();
	aszArguments.Split(szArgument, ' ');
	szFolder.Init();
	AppendFirstSolutionDirectory(&szFolder);
	szOutput.Init();
	szErrors.Init();
	bResult = RunGit(szFolder.Text(), &aszArguments, &szOutput, &szErrors);
	PrintPrefixedLines("git| ", bResult ? szOutput.Text() : szErrors.Text());
	szErrors.Kill();
	szOutput.Kill();
	szFolder.Kill();
	aszArguments.Kill();
}

