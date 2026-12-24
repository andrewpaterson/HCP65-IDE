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
	if (!mpcContent->GetCommit()->Commit())
	{
		printf("Commit: can't\n");
		fflush(stdout);
	}
}


void CIDEScript::CommandCommitcommand(const char* szArgument, Ptr<CIDEEditorTab>)
{
	Ptr<CCommand>	pCommand;

	pCommand = mpcContent->GetCommit()->GetCommands()->Find(szArgument);
	if (pCommand.IsNull() || !pCommand->IsEnabled())
	{
		printf("Commit: [%s] %s\n", szArgument, pCommand.IsNull() ? "isn't a command" : "disabled");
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

