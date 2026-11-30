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


//The debug script's commands that are the IDE's (RunCommand); "goto:" takes what follows it.
//The searches of the script's renamefile steps (renamefilesearch).
static bool			gbIDEScriptFileComments = false;
static bool			gbIDEScriptFileText = false;
static bool			gbIDEScriptRenameSaves = false;  //rename: saves what it edited (renamesearch's s): a symbol's rename alone leaves it unsaved.
static bool			gbIDEScriptClassFiles = false;  //rename: renames a type's files too (renamesearch's f), never from the settings.


static const char*	gaszIDEScriptCommands[] = { "goto:", "find:", "printfind", "printfindparts", "printfindpreview", "printfindtoolbar", "findtool:", "resultsmenu:", "resultsmenuclick:", "resultsselect:", "claudemenu", "diffmenu", "printdifftext", "replace:", "findoptions:", "findselect:", "printstartup", "printworkspace", "printuserfile", "rename", "safedelete", "introducevariable", "introducefield", "introduceconstant", "introduceparameter", "changesignature", "pullmembersup", "pushmembersdown", "moveclass", "copyclass", "inlinevariable", "introducetypedef", "extractmethod", "extractsuperclass", "extractinterface", "extractclass", "encapsulatefield", "convertmacro", "extracttemplateparameter", "closetab", "closeall", "exit", "gotosource", "switchfile", "printtabs", "tabmenu", "contextmenu", "edit:", "printmenus", "clickmenu:", "command:", "printkeys", "printbuttons", "printdiffs", "printgit", "printconfig", "printrun", "printsystem", "printkeymap", "printkeyrepeat", "printfontsize", "printsettings", "printproblems", "printindexing", "printbuild", "printstatus", "printrunconfigurations", "printexplorer", "printprojectfiles", "printdiskfile:", "printdisklines:", "printedits", "printspans", "configuration:", "waitindex" };


//Every environment variable the IDE reads for checking it, and whether it scripts a run (IsIDEScriptedRun): a run
//scripted takes no native input, keeps its window active and its clipboard to itself, and doesn't save its layout.
//The last 18 don't: they name a file or a program, change what a script step does, or check drawing, and none drives
//a run alone (CleanupPlan2.txt question 6).
struct SIDEScriptVariable
{
	const char*	szName;
	bool		bScripts;
};
static const SIDEScriptVariable	gasIDEScriptVariables[] =
{
	{ "HCP65_IDE_ADD", true },
	{ "HCP65_IDE_KEYMAP_EDITS", true },
	{ "HCP65_IDE_ATTACH", true },
	{ "HCP65_IDE_BUILD", true },
	{ "HCP65_IDE_BUILD_EDITS", true },
	{ "HCP65_IDE_SIGNATURE_EDITS", true },
	{ "HCP65_IDE_CARET", true },
	{ "HCP65_IDE_CHANGE", true },
	{ "HCP65_IDE_CLAUDE", true },
	{ "HCP65_IDE_CLAUDE_EDITS", true },
	{ "HCP65_IDE_CLAUDE_EXECUTABLE", true },
	{ "HCP65_IDE_CLOSE", true },
	{ "HCP65_IDE_CLOSE_SOLUTION", true },
	{ "HCP65_IDE_COMPARE", true },
	{ "HCP65_IDE_CONFIGURATION", true },
	{ "HCP65_IDE_DEBUG", true },
	{ "HCP65_IDE_DEFINITION", true },
	{ "HCP65_IDE_DIALOG_ANSWER", true },
	{ "HCP65_IDE_DIALOG_KEYS", true },
	{ "HCP65_IDE_DIALOG_SNAPSHOT", true },
	{ "HCP65_IDE_DOCK", true },
	{ "HCP65_IDE_EDIT", true },
	{ "HCP65_IDE_EDITOR_EDITS", true },
	{ "HCP65_IDE_EXPAND", true },
	{ "HCP65_IDE_GOTO", true },
	{ "HCP65_IDE_STARTUP_PROJECT", true },
	{ "HCP65_IDE_FIND", true },
	{ "HCP65_IDE_FIND_MASK", true },
	{ "HCP65_IDE_FIND_REPLACE", true },
	{ "HCP65_IDE_LISTING", true },
	{ "HCP65_IDE_OPEN", true },
	{ "HCP65_IDE_RECENT", true },
	{ "HCP65_IDE_RECENT_OPEN", true },
	{ "HCP65_IDE_REFERENCES", true },
	{ "HCP65_IDE_EDITS_DELAY", true },
	{ "HCP65_IDE_REMOVE", true },
	{ "HCP65_IDE_REOPEN", true },
	{ "HCP65_IDE_RUN_EDITS", true },
	{ "HCP65_IDE_SAVE", true },
	{ "HCP65_IDE_SCROLL", true },
	{ "HCP65_IDE_SNAPSHOT", true },
	{ "HCP65_IDE_SNAPSHOT_TICKS", true },
	{ "HCP65_IDE_STARTUP", true },
	{ "HCP65_IDE_SYSTEM_ROOT", true },
	{ "HCP65_IDE_TYPE", true },
	{ "HCP65_IDE_TYPE_AFTER", true },
	{ "HCP65_IDE_WAIT_INDEX", true },
	{ "HCP65_IDE_EMULATOR", false },			//which emulator runs a W65C816 program
	{ "HCP65_IDE_65C64_EMULATOR", false },		//and a 65C64 one
	{ "HCP65_IDE_SETTINGS", false },			//a settings file in the user's place
	{ "HCP65_IDE_KEYMAP", false },				//a keymap file in the user's place
	{ "HCP65_IDE_SAVE_LAYOUT", false },			//a scripted run saves its layout after all
	{ "HCP65_IDE_SYSTEM_OPEN", false },			//the program Open with System Program runs
	{ "HCP65_IDE_CLEANUP", false },				//Clean Up's boxes printed, and all ticked: a script step's
	{ "HCP65_IDE_DUPLICATES_EDITS", false },	//the Duplicates page's edits: a script step's
	{ "HCP65_IDE_TEMPLATE_EDITS", false },		//the File Templates page's edits: a script step's
	{ "HCP65_IDE_FIND_DIRECTORY", false },		//Find in Files' directory: a script step's
	{ "HCP65_IDE_VERIFY_REDRAW", false },		//partial paints checked against whole ones
	{ "HCP65_IDE_VERIFY_LAYOUT", false },		//layouts checked every paint
	{ "HCP65_IDE_VERIFY_PRESENT", false },		//the reference screen's presents checked (HCP65IDERef.cpp)
	{ "HCP65_IDE_PRESENT_HASH", false },		//the reference screen's presents hashed
	{ "HCP65_IDE_PRESENT_HASH_AREA", false },	//within an area
	{ "HCP65_IDE_CONTINUOUS", false },			//the reference screen drawing without stopping
	{ "HCP65_IDE_FRAMES", false },				//for so many frames
	{ "HCP65_IDE_FRAME_INTERVAL", false },		//so far apart
};


//////////////////////////////////////////////////////////////////////////
//
// Whether the IDE is being scripted for checking: one of the variables
// that script a run is set.
//
//////////////////////////////////////////////////////////////////////////
bool IsIDEScriptedRun(void)
{
	size	i;

	for (i = 0; i < sizeof(gasIDEScriptVariables) / sizeof(SIDEScriptVariable); i++)
	{
		if (gasIDEScriptVariables[i].bScripts && (getenv(gasIDEScriptVariables[i].szName) != NULL))
		{
			return true;
		}
	}
	return false;
}

//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mpDialog = NULL;
	mpOuterDialog = NULL;
	miDialogTicks = 0;
	mbDialogKeyed = false;
	mbDialogWaited = false;
	mbOuterKeyed = false;
	mbOuterWaited = false;
	mpcKeyboard = NULL;
	mpcKeyboardInput = NULL;
	muiSpans = 0;
	mpcChooser = NULL;
	muiAnswered = 0;
	muiKeyed = 0;
	msDialogDrawn.Clear();
	PostInit();
	ReadVariables();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::Class(void)
{
	CIDEFeature::Class();
	M_Pointer(mpDialog);
	M_Pointer(mpOuterDialog);
	U_Int32(miDialogTicks);
	U_Bool(mbDialogKeyed);
	U_Bool(mbDialogWaited);
	U_Bool(mbOuterKeyed);
	U_Bool(mbOuterWaited);
	U_Pointer(mpcKeyboard);
	U_Pointer(mpcKeyboardInput);
	U_Size(muiSpans);
	U_Pointer(mpcChooser);
	U_Size(muiAnswered);
	U_Size(muiKeyed);
	U_Unknown(SMemberCall, msDialogDrawn);
	U_Unknown(SIDEScriptVariables, msVariables);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::Free(void)
{
	StopWatchingDialog();
}


//////////////////////////////////////////////////////////////////////////
//
// The environment's variables the features ask the script for, read
// once: they don't change during a run.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ReadVariables(void)
{
	msVariables.szKeymapEdits = getenv("HCP65_IDE_KEYMAP_EDITS");
	msVariables.szTemplateEdits = getenv("HCP65_IDE_TEMPLATE_EDITS");
	msVariables.szDuplicatesEdits = getenv("HCP65_IDE_DUPLICATES_EDITS");
	msVariables.szClaudeEdits = getenv("HCP65_IDE_CLAUDE_EDITS");
	msVariables.szEditorEdits = getenv("HCP65_IDE_EDITOR_EDITS");
	msVariables.szBuildEdits = getenv("HCP65_IDE_BUILD_EDITS");
	msVariables.szSignatureEdits = getenv("HCP65_IDE_SIGNATURE_EDITS");
	msVariables.szRunEdits = getenv("HCP65_IDE_RUN_EDITS");
	msVariables.szCleanup = getenv("HCP65_IDE_CLEANUP");
	msVariables.szRecent = getenv("HCP65_IDE_RECENT");
	msVariables.szSystemOpen = getenv("HCP65_IDE_SYSTEM_OPEN");
}


SIDEScriptVariables* CIDEScript::GetVariables(void) { return &msVariables; }


//////////////////////////////////////////////////////////////////////////
//
// Whether a debug script command is one of the IDE's (RunCommand).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEScript::IsCommand(const char* szCommand)
{
	size	i;
	size	uiLength;

	for (i = 0; i < sizeof(gaszIDEScriptCommands) / sizeof(char*); i++)
	{
		uiLength = strlen(gaszIDEScriptCommands[i]);
		if ((gaszIDEScriptCommands[i][uiLength - 1] == ':') ? (strncmp(szCommand, gaszIDEScriptCommands[i], uiLength) == 0) : (strcmp(szCommand, gaszIDEScriptCommands[i]) == 0))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The run's start, once the content is set up, its settings read and its
// window sized (CIDEApp::Setup): paszSolutions open (or the recent one
// HCP65_IDE_RECENT_OPEN names, from 0 the latest, or with none named the
// one open when the IDE was last closed), then what a scripted run's
// environment asks for, in this order:
// HCP65_IDE_ADD (a solution added), HCP65_IDE_STARTUP and HCP65_IDE_REMOVE
// (a solution made the startup one, or removed, by its place),
// HCP65_IDE_STARTUP_PROJECT, HCP65_IDE_CONFIGURATION,
// HCP65_IDE_EDITS_DELAY (milliseconds the thread working out edits waits
// before each start, to check what waits for it), HCP65_IDE_WAIT_INDEX
// (the indexing finished), HCP65_IDE_EXPAND (every folder expanded),
// HCP65_IDE_OPEN (files opened, a comma separated list, each in a tab),
// HCP65_IDE_DOCK, HCP65_IDE_CLOSE, HCP65_IDE_CLOSE_SOLUTION (the solution
// of the file named closed, as File, Close Solution with it selected),
// HCP65_IDE_CARET=line:column (1 based), HCP65_IDE_TYPE (its text typed
// there), HCP65_IDE_CLAUDE_EXECUTABLE (a program run in Claude Code's
// place), HCP65_IDE_EDIT, HCP65_IDE_GOTO, HCP65_IDE_FIND,
// HCP65_IDE_CHANGE, HCP65_IDE_SAVE (every file saved), HCP65_IDE_COMPARE
// (with HCP65_IDE_TYPE_AFTER), HCP65_IDE_REFERENCES (Find All
// References), HCP65_IDE_DEFINITION (Go to Definition), HCP65_IDE_REOPEN
// (another solution or project opened), HCP65_IDE_SCROLL (the editor
// scrolled down that many pixels), HCP65_IDE_LISTING, HCP65_IDE_BUILD,
// HCP65_IDE_ATTACH (a port to attach the debugger to), HCP65_IDE_DEBUG
// (CIDEDebugging::SetDebugScript's commands) and HCP65_IDE_CLAUDE (a
// request sent to Claude Code).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::RunStartup(CArrayChars* paszSolutions)
{
	int32					iNode;
	int						iLine;
	int						iColumn;
	const char*				szTyped;
	const char*				szCompare;
	Ptr<CIDEDiffTab>		pDiff;
	CArrayChars				aszOpen;
	CChars					szPath;
	size					i;

	if (getenv("HCP65_IDE_RECENT_OPEN") != NULL)
	{
		//As File, Recent Solutions: the one of that number (0 the latest), opened at the first tick.
		mpcContent->GetSolutions()->OpenRecentSolution((size)atoi(getenv("HCP65_IDE_RECENT_OPEN")));
	}
	//With no solution named, the one open when the IDE was last closed.
	if (mpcContent->GetSolutions()->OpenSolutions(paszSolutions) || ((paszSolutions->NumElements() == 0) && (getenv("HCP65_IDE_RECENT_OPEN") == NULL) && mpcContent->GetSolutions()->OpenLastSolution()))
	{
		if (getenv("HCP65_IDE_ADD") != NULL)
		{
			//As File, Add Solution: another solution opened with those open.
			mpcContent->GetSolutions()->AddSolution(getenv("HCP65_IDE_ADD"));
		}
		if (getenv("HCP65_IDE_STARTUP") != NULL)
		{
			//As a solution's Set as Startup Solution, by its place in Solution Explorer (0 based).
			mpcContent->GetSolutions()->SetStartupSolution((size)atoi(getenv("HCP65_IDE_STARTUP")));
		}
		if (getenv("HCP65_IDE_STARTUP_PROJECT") != NULL)
		{
			//As a project's Set as Startup Project: <solution>:<project>, the solution by its place in Solution
			//Explorer (0 based) and the project by its name.  Each solution's startup project is printed.
			mpcContent->GetScript()->SetStartupProject(getenv("HCP65_IDE_STARTUP_PROJECT"));
		}
		if (getenv("HCP65_IDE_REMOVE") != NULL)
		{
			//As a solution's Remove Solution.
			mpcContent->GetSolutions()->RemoveSolution((size)atoi(getenv("HCP65_IDE_REMOVE")));
		}
		if (getenv("HCP65_IDE_CONFIGURATION") != NULL)
		{
			mpcContent->GetBuildConfigurations()->SetConfiguration(getenv("HCP65_IDE_CONFIGURATION"));
		}
		if (getenv("HCP65_IDE_EDITS_DELAY") != NULL)
		{
			mpcContent->GetCodeModel()->SetEditsDelay(atoi(getenv("HCP65_IDE_EDITS_DELAY")));
		}
		if (getenv("HCP65_IDE_WAIT_INDEX") != NULL)
		{
			mpcContent->GetCodeModel()->WaitForIndexing();
		}
		if (getenv("HCP65_IDE_EXPAND") != NULL)
		{
			mpcContent->GetExplorer()->GetTree()->ExpandAll();
		}
		if (getenv("HCP65_IDE_OPEN") != NULL)
		{
			//Each of a comma separated list, in its own tab; the last stays selected.
			aszOpen.Init();
			aszOpen.Split(getenv("HCP65_IDE_OPEN"), ',');
			for (i = 0; i < aszOpen.NumElements(); i++)
			{
				iNode = mpcContent->GetExplorer()->FindFileNode(aszOpen.GetText(i));
				if (iNode != TREE_NO_NODE)
				{
					mpcContent->GetExplorer()->GetTree()->SelectNode(iNode);
					mpcContent->GetSolutions()->ExplorerActivated();
				}
			}
			aszOpen.Kill();
		}
		if (getenv("HCP65_IDE_DOCK") != NULL)
		{
			//A comma separated list of moves, each as a pane's window position menu does it: float:<pane>,
			//dock:<pane>, autohide:<pane>, hide:<pane>, document:<pane>, show:<pane>, and reset.  Panes are named
			//by their IDs in the layout file (SolutionExplorer, FindUsages, Build, Indexing, Debug, Claude).
			aszOpen.Init();
			aszOpen.Split(getenv("HCP65_IDE_DOCK"), ',');
			for (i = 0; i < aszOpen.NumElements(); i++)
			{
				mpcContent->GetScript()->RunDockMove(aszOpen.GetText(i));
			}
			aszOpen.Kill();
		}
		if (getenv("HCP65_IDE_CLOSE") != NULL)
		{
			//Each of a comma separated list of open files' names is closed, as its tab's cross does.
			aszOpen.Init();
			aszOpen.Split(getenv("HCP65_IDE_CLOSE"), ',');
			for (i = 0; i < aszOpen.NumElements(); i++)
			{
				iNode = mpcContent->GetExplorer()->FindFileNode(aszOpen.GetText(i));
				szPath.Init();
				if ((iNode != TREE_NO_NODE) && mpcContent->GetExplorer()->GetNodeFilePath(iNode, &szPath))
				{
					mpcContent->GetDocuments()->CloseFile(szPath.Text());
				}
				szPath.Kill();
			}
			aszOpen.Kill();
		}
		if (getenv("HCP65_IDE_CLOSE_SOLUTION") != NULL)
		{
			//As File, Close Solution with a file's node selected in Solution Explorer: its solution is closed.
			iNode = mpcContent->GetExplorer()->FindFileNode(getenv("HCP65_IDE_CLOSE_SOLUTION"));
			if (iNode != TREE_NO_NODE)
			{
				mpcContent->GetExplorer()->GetTree()->SelectNode(iNode);
				mpcContent->GetSolutions()->CloseSelectedSolution();
			}
		}
		if ((getenv("HCP65_IDE_CARET") != NULL) && (sscanf(getenv("HCP65_IDE_CARET"), "%d:%d", &iLine, &iColumn) == 2))
		{
			mpcContent->GetDocuments()->SetCaretPlace(iLine - 1, iColumn - 1);
		}
		if ((getenv("HCP65_IDE_TYPE") != NULL) && mpcContent->GetDocuments()->FocusActiveEditor())
		{
			for (szTyped = getenv("HCP65_IDE_TYPE"); *szTyped != '\0'; szTyped++)
			{
				mpcContent->GetWindow()->InputPrintable(*szTyped, true);
			}
		}
		if (getenv("HCP65_IDE_CLAUDE_EXECUTABLE") != NULL)
		{
			//A stand-in for Claude Code, so the Claude tab is checked without asking Claude anything.
			SetClaudeExecutable(getenv("HCP65_IDE_CLAUDE_EXECUTABLE"));
		}
		if (getenv("HCP65_IDE_EDIT") != NULL)
		{
			//A comma separated list of edits: open:<file>, type:<text>, undo, redo (Edit, Undo and Redo),
			//undoall, redoall (Ctrl+Z and Ctrl+Shift+Z in an editor, across files),
			//explorer (Alt+1, the active file selected in Solution Explorer), renamable (what
			//Rename would rename at the caret), rename:<name> (renamed, without its dialog), renamesearch:<c|-><t|-> (its
			//searches in comments and for text), printincludes (the #includes that find the active file), printcheckerrors (the
			//active file checked as a refactoring checks it, and the check's errors),
			//renamefile:<name> and renamefilerelated:<name> (Rename File on the active file, with its related files), usages (Alt+F7, the tree printed), usagegroups:<tpc> (Find Usages grouped by usage type, project and class, or none of them),
			//focus:usages (its tree focussed), select:<node> (its row of that node selected), printselected (the
			//selected row printed), printselection (the active editor's selected text and caret line), printhistory
			//(Back and Forward's places), printpopup (Control+B's usages popup), key:<f4|space|enter|escape|documentend|documenthome> (what the key
			//gives, Jump to Source for F4), claudeclick:<request|conversation|send|stop|new> (that part of the Claude
			//tab pressed, through the window), claudetype:<text> (typed to whatever has the keys), printclaude (where
			//the Claude tab's parts are, which has the keys, and its texts) and printchooser (the open chooser of
			//places: its title, its rows with the selected one marked, its filter and its preview's file).
			//What each open file's caret line then is is printed.
			aszOpen.Init();
			aszOpen.Split(getenv("HCP65_IDE_EDIT"), ',');
			for (i = 0; i < aszOpen.NumElements(); i++)
			{
				mpcContent->GetScript()->RunEditStep(aszOpen.GetText(i));
			}
			aszOpen.Kill();
			mpcContent->GetScript()->RunEditStep("print");
		}
		if (getenv("HCP65_IDE_GOTO") != NULL)
		{
			//<tab>:<pattern>, as Navigate's Class (0), File (1) or Symbol (2) with the pattern typed: the best
			//results are printed and the first opened.
			mpcContent->GetScript()->RunGoTo(getenv("HCP65_IDE_GOTO"));
		}
		if (getenv("HCP65_IDE_FIND") != NULL)
		{
			//<scope>:<options>:<text>, as Find in Files in the solution (0), the active file's project (1),
			//HCP65_IDE_FIND_DIRECTORY (2), the startup solution (3), the current file (4) or the open files (5), with Match case (c), Words (w)
			//and Regex (r) or none (-), HCP65_IDE_FIND_MASK the file mask, and with HCP65_IDE_FIND_REPLACE as Replace in Files: the first results and
			//the preview are printed, the first opened, and all of them listed in the Find tool window.
			mpcContent->GetScript()->RunFind(getenv("HCP65_IDE_FIND"));
		}
		if ((getenv("HCP65_IDE_CHANGE") != NULL) && mpcContent->GetDocuments()->GetActiveTab().IsNotNull())
		{
			//The change at the line (from 1) shown, as clicking its change bar does; ",rollback" or ",diff" then
			//presses its button.
			szCompare = getenv("HCP65_IDE_CHANGE");
			mpcContent->GetGitStatus()->QueueChange((size)(atoi(szCompare) - 1), (strstr(szCompare, ",rollback") != NULL) ? 1 : ((strstr(szCompare, ",diff") != NULL) ? 2 : 0));
		}
		if (getenv("HCP65_IDE_SAVE") != NULL)
		{
			//As Control+Shift+S: every changed file is saved.
			mpcContent->GetDocuments()->SaveAllFiles();
		}
		if (getenv("HCP65_IDE_COMPARE") != NULL)
		{
			//As Git, Compare with HEAD (or "revision:<revision>", or "file:<path>" as File, Compare with File): the
			//selected file's changes in a tab of their own.
			szCompare = getenv("HCP65_IDE_COMPARE");
			if (strncmp(szCompare, "revision:", 9) == 0)
			{
				mpcContent->GetDiffs()->CompareWithRevision(&szCompare[9]);
			}
			else if (strncmp(szCompare, "file:", 5) == 0)
			{
				mpcContent->GetDiffs()->CompareWithFile(&szCompare[5]);
			}
			else
			{
				mpcContent->GetDiffs()->CompareWithHead();
			}

			//HCP65_IDE_TYPE_AFTER's text typed into the compared file's editor, then the diff selected again: the
			//diff follows the edit.
			pDiff = mpcContent->GetDiffs()->GetActiveDiff();
			if ((getenv("HCP65_IDE_TYPE_AFTER") != NULL) && pDiff.IsNotNull())
			{
				mpcContent->GetDocuments()->OpenFile(pDiff->GetSide(TDS_Right)->mszFile.Text());
				mpcContent->GetDocuments()->FocusActiveEditor();
				for (szTyped = getenv("HCP65_IDE_TYPE_AFTER"); *szTyped != '\0'; szTyped++)
				{
					mpcContent->GetWindow()->InputPrintable(*szTyped, true);
				}
				mpcContent->GetDock()->Show(pDiff->GetDockPane());
			}
		}
		if (getenv("HCP65_IDE_REFERENCES") != NULL)
		{
			mpcContent->FindReferences();
		}
		if (getenv("HCP65_IDE_DEFINITION") != NULL)
		{
			mpcContent->GoToDefinition();
		}
		if (getenv("HCP65_IDE_REOPEN") != NULL)
		{
			//Another solution or project opened, as File, Open Project/Solution does: the open files are closed.
			mpcContent->GetSolutions()->OpenSolution(getenv("HCP65_IDE_REOPEN"));
		}
		if ((getenv("HCP65_IDE_SCROLL") != NULL) && mpcContent->GetDocuments()->GetEditorPane().IsNotNull())
		{
			mpcContent->GetDocuments()->GetEditorPane()->SetScrollPosition(0, atoi(getenv("HCP65_IDE_SCROLL")));
		}
		if (getenv("HCP65_IDE_LISTING") != NULL)
		{
			//The code of the line (from 1) of the selected file is shown once it is built, as clicking its mark does.
			mpcContent->GetBuilding()->ShowListingAfterBuild((size)(atoi(getenv("HCP65_IDE_LISTING")) - 1));
		}
		if (getenv("HCP65_IDE_BUILD") != NULL)
		{
			//As Control+F9: the chosen configuration is built, its output in the Build tab.
			mpcContent->GetBuilding()->Build();
		}
		if (getenv("HCP65_IDE_ATTACH") != NULL)
		{
			mpcContent->GetDebugging()->AttachDebugger(atoi(getenv("HCP65_IDE_ATTACH")));
		}
		if (getenv("HCP65_IDE_DEBUG") != NULL)
		{
			mpcContent->GetDebugging()->SetDebugScript(getenv("HCP65_IDE_DEBUG"));
		}
		if (getenv("HCP65_IDE_CLAUDE") != NULL)
		{
			//As typed in the Claude tab and sent, from where the caret and selection are.
			mpcContent->GetAskClaude()->AskClaude(getenv("HCP65_IDE_CLAUDE"));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A scripted run prints what a refactoring found standing in its way,
// which its Problems Detected dialog shows a user.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::PrintConflict(const char* szConflict)
{
	if (getenv("HCP65_IDE_DEBUG") != NULL)
	{
		printf("Conflict: %s\n", szConflict);
		fflush(stdout);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A scripted run ending with files changed and not saved says so: a
// script's edits (a symbol's rename: without s, say) are lost when it
// exits, which is easily missed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::WarnUnsaved(void)
{
	CChars	szFiles;
	size	i;
	size	uiUnsaved;

	szFiles.Init();
	uiUnsaved = 0;
	for (i = 0; i < mpcContent->GetDocuments()->NumTabs(); i++)
	{
		if (mpcContent->GetDocuments()->GetTab(i)->IsModified())
		{
			szFiles.Append(' ');
			szFiles.Append(mpcContent->GetDocuments()->GetTab(i)->GetFileName());
			uiUnsaved++;
		}
	}
	if (uiUnsaved > 0)
	{
		printf("Unsaved at exit: %d %s:%s\n", (int)uiUnsaved, (uiUnsaved == 1) ? "file" : "files", szFiles.Text());
		fflush(stdout);
	}
	szFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// One of the IDE's debug script commands, done at once.  A dialog it
// shows is shown here, from the tick the script is run in.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::RunCommand(const char* szCommand)
{
	size	uiTab;

	if (strncmp(szCommand, "edit:", 5) == 0)
	{
		//One of HCP65_IDE_EDIT's steps, after the commands before it (a file closed, say).
		RunEditStep(&szCommand[5]);
		fflush(stdout);
	}
	else if (strncmp(szCommand, "goto:", 5) == 0)
	{
		//Navigate's Go to dialog shown on that tab, from a tick as it must be.
		//goto:<tab>:<pattern> types the pattern too.
		uiTab = (size)atoi(&szCommand[5]);
		if (strchr(&szCommand[5], ':') != NULL)
		{
			mpcContent->GetNavigator()->mszGoToPattern.Set(strchr(&szCommand[5], ':') + 1);
		}
		mpcContent->GetNavigator()->ShowGoTo(uiTab);
	}
	else if (strncmp(szCommand, "find:", 5) == 0)
	{
		//Find in Files' dialog shown on that scope, from a tick as it must be.  find:<scope>:<text> types the text too.
		mpcContent->GetFindInFiles()->meScope = GetScriptScope(&szCommand[5]);
		if (strchr(&szCommand[5], ':') != NULL)
		{
			mpcContent->GetFindInFiles()->mszText.Set(strchr(&szCommand[5], ':') + 1);
		}
		if (getenv("HCP65_IDE_FIND_DIRECTORY") != NULL)
		{
			mpcContent->GetFindInFiles()->mszDirectory.Set(getenv("HCP65_IDE_FIND_DIRECTORY"));
		}
		mpcContent->GetFindInFiles()->mszFileMask.Set((getenv("HCP65_IDE_FIND_MASK") != NULL) ? getenv("HCP65_IDE_FIND_MASK") : "");
		mpcContent->GetFindInFiles()->ShowFind();
	}
	else if (strncmp(szCommand, "replace:", 8) == 0)
	{
		//Replace in Files' dialog shown on that scope, as find: shows Find in Files': replace:<scope>:<text>, replacing
		//with HCP65_IDE_FIND_REPLACE in the files of HCP65_IDE_FIND_MASK.
		mpcContent->GetFindInFiles()->meScope = GetScriptScope(&szCommand[8]);
		if (strchr(&szCommand[8], ':') != NULL)
		{
			mpcContent->GetFindInFiles()->mszText.Set(strchr(&szCommand[8], ':') + 1);
		}
		mpcContent->GetFindInFiles()->mszReplace.Set((getenv("HCP65_IDE_FIND_REPLACE") != NULL) ? getenv("HCP65_IDE_FIND_REPLACE") : "");
		mpcContent->GetFindInFiles()->mszFileMask.Set((getenv("HCP65_IDE_FIND_MASK") != NULL) ? getenv("HCP65_IDE_FIND_MASK") : "");
		mpcContent->GetFindInFiles()->ShowFind(true);
	}
	else if (strncmp(szCommand, "findoptions:", 12) == 0)
	{
		//findoptions:<letters>: Find in Files' Match case (c), Words (w) and Regex (r) as the letters say, - for none.
		mpcContent->GetFindInFiles()->mbMatchCase = strchr(&szCommand[12], 'c') != NULL;
		mpcContent->GetFindInFiles()->mbWholeWords = strchr(&szCommand[12], 'w') != NULL;
		mpcContent->GetFindInFiles()->mbRegex = strchr(&szCommand[12], 'r') != NULL;
	}
	else if (strncmp(szCommand, "findselect:", 11) == 0)
	{
		//findselect:<row>: that row of the Find tool window's tree selected, from 0 as printfind prints them.
		mpcContent->GetFindInFiles()->GetFindTree()->Select(atoi(&szCommand[11]));
	}
	else if (strcmp(szCommand, "printstartup") == 0)
	{
		//Each solution's startup project, and what Start would run.
		PrintStartupProjects();
	}
	else if (strcmp(szCommand, "printuserfile") == 0)
	{
		//The workspace's per-user file, as it is on the disk.
		CTextFile	cUserFile;
		CChars		szUserFile;

		//The recent files are written a while after they change: now, for the check.
		mpcContent->GetRecent()->Poll(GetDebugTickCount() + IDE_RECENT_WRITE);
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
	else if (strcmp(szCommand, "printworkspace") == 0)
	{
		//The workspace's file, as it is on the disk.
		CTextFile	cFile;

		cFile.Init();
		printf("Workspace file:\n%s\n", cFile.Read(mpcContent->GetWorkspace()->GetFile()) ? cFile.Text() : "(none)");
		cFile.Kill();
		fflush(stdout);
	}
	else if (strcmp(szCommand, "printfindpreview") == 0)
	{
		//What the Find tool window's preview shows.
		PrintPanePreview(mpcContent->GetFindInFiles()->GetResultsPane());
		fflush(stdout);
	}
	else if (strcmp(szCommand, "printfindtoolbar") == 0)
	{
		//The Find tool window's toolbar.
		PrintPaneToolbar(mpcContent->GetFindInFiles()->GetResultsPane());
		fflush(stdout);
	}
	else if (strncmp(szCommand, "findtool:", 9) == 0)
	{
		//findtool:<caption>: that button of the Find tool window's toolbar clicked.
		ClickPaneTool(mpcContent->GetFindInFiles()->GetResultsPane(), &szCommand[9]);
	}
	else if (strncmp(szCommand, "resultsmenu:", 12) == 0)
	{
		//resultsmenu:<window>: the context menu of that tool window's results tree (usages, find, duplicates, hierarchy,
		//bookmarks, problems) opened at its selected row, as the Menu key opens it, and printed.
		Ptr<CIDEResultsPane>	pPane;

		pPane = FindResultsPane(&szCommand[12]);
		if (pPane.IsNotNull())
		{
			mpcContent->GetWindow()->Layout();
			pPane->GetTree()->OpenContextMenu(pPane->GetTree()->GetContextMenuPosition());
			PrintOpenMenu("Results", pPane->GetMenu());
		}
	}
	else if (strncmp(szCommand, "resultsselect:", 14) == 0)
	{
		//resultsselect:<window>:<row>: that row (from 0) of the window's results tree selected, the keys in the tree.
		Ptr<CIDEResultsPane>	pPane;

		pPane = FindResultsPane(&szCommand[14]);
		if (pPane.IsNotNull() && (strchr(&szCommand[14], ':') != NULL))
		{
			pPane->Focus();
			pPane->GetTree()->UpdateRows();
			pPane->GetTree()->SelectNode(pPane->GetTree()->GetRowNode(atoi(strchr(&szCommand[14], ':') + 1)));
		}
	}
	else if (strncmp(szCommand, "resultsmenuclick:", 17) == 0)
	{
		//resultsmenuclick:<window>:<item>: that item of the window's open results menu clicked.
		Ptr<CIDEResultsPane>	pPane;

		pPane = FindResultsPane(&szCommand[17]);
		if (pPane.IsNotNull() && (strchr(&szCommand[17], ':') != NULL))
		{
			ClickMenuItem(pPane->GetMenu(), strchr(&szCommand[17], ':') + 1);
		}
	}
	else if (strcmp(szCommand, "printfindparts") == 0)
	{
		//The Find tool window's rows with their parts marked, as the usageparts step's.
		PrintTreeParts(mpcContent->GetFindInFiles()->GetFindTree());
		fflush(stdout);
	}
	else if (strcmp(szCommand, "printfind") == 0)
	{
		//The Find tool window's tree, each node indented by its depth.
		PrintFindTree(MAX_SIZE);
		fflush(stdout);
	}
	else if (strcmp(szCommand, "rename") == 0)
	{
		//Rename's dialog for what is at the caret, from a tick as it must be.
		mpcContent->GetRename()->ShowRename();
	}
	else if (strcmp(szCommand, "safedelete") == 0)
	{
		//Safe Delete's dialogs for what is at the caret.
		mpcContent->GetSafeDelete()->ShowSafeDelete();
	}
	else if ((strcmp(szCommand, "introducefield") == 0) || (strcmp(szCommand, "introduceconstant") == 0) || (strcmp(szCommand, "introduceparameter") == 0))
	{
		//Introduce Field's, Constant's or Parameter's dialog for the selection.
		mpcContent->GetIntroduceVariable()->ShowIntroduce((szCommand[9] == 'f') ? IDE_INTRODUCE_FIELD : ((szCommand[9] == 'c') ? IDE_INTRODUCE_CONSTANT : IDE_INTRODUCE_PARAMETER));
	}
	else if (strcmp(szCommand, "introducevariable") == 0)
	{
		//Introduce Variable's dialog for the selection.
		mpcContent->GetIntroduceVariable()->ShowIntroduce();
	}
	else if ((strcmp(szCommand, "pullmembersup") == 0) || (strcmp(szCommand, "pushmembersdown") == 0))
	{
		//Pull Members Up's or Push Members Down's dialogs for the class at the caret.
		mpcContent->GetMoveMembers()->ShowMove(strcmp(szCommand, "pullmembersup") == 0);
	}
	else if ((strcmp(szCommand, "extractsuperclass") == 0) || (strcmp(szCommand, "extractinterface") == 0) || (strcmp(szCommand, "extractclass") == 0))
	{
		//Extract Superclass's, Interface's or Class's dialog for the class at the caret.
		mpcContent->GetExtractClass()->ShowExtract((szCommand[7] == 's') ? IDE_EXTRACT_SUPERCLASS : ((szCommand[7] == 'i') ? IDE_EXTRACT_INTERFACE : IDE_EXTRACT_DELEGATE));
	}
	else if (strcmp(szCommand, "extracttemplateparameter") == 0)
	{
		//Extract Template Parameter's dialog for the type at the caret.
		mpcContent->GetTemplateParameter()->ShowExtract();
	}
	else if (strcmp(szCommand, "convertmacro") == 0)
	{
		//Convert Macro's dialog for the macro at the caret.
		mpcContent->GetConvertMacro()->ShowConvert();
	}
	else if (strcmp(szCommand, "encapsulatefield") == 0)
	{
		//Encapsulate Field's dialog for the field at the caret.
		mpcContent->GetEncapsulateField()->ShowEncapsulate();
	}
	else if (strcmp(szCommand, "extractmethod") == 0)
	{
		//Extract Method's dialog for the selection.
		mpcContent->GetExtractMethod()->ShowExtract();
	}
	else if (strcmp(szCommand, "introducetypedef") == 0)
	{
		//Introduce Typedef's dialog for the selection.
		mpcContent->GetIntroduceTypedef()->ShowIntroduce();
	}
	else if (strcmp(szCommand, "inlinevariable") == 0)
	{
		//Inline Variable for the variable at the caret, with Problems Detected if anything is in the way.
		mpcContent->GetInlineVariable()->ShowInline();
	}
	else if (strcmp(szCommand, "copyclass") == 0)
	{
		//Copy Class's dialog for the class at the caret.
		mpcContent->GetMoveClass()->ShowCopy();
	}
	else if (strcmp(szCommand, "moveclass") == 0)
	{
		//Move Class to Its Own Files' dialog for the class at the caret.
		mpcContent->GetMoveClass()->ShowMove();
	}
	else if (strcmp(szCommand, "changesignature") == 0)
	{
		//Change Signature's dialogs for the function at the caret (HCP65_IDE_SIGNATURE_EDITS is what is done in the first).
		mpcContent->GetChangeSignature()->ShowChangeSignature();
	}
	else if (strcmp(szCommand, "closetab") == 0)
	{
		//The active document closed, as its tab's cross does.
		if (mpcContent->GetDocuments()->GetActiveTab().IsNotNull())
		{
			mpcContent->GetDock()->Close(mpcContent->GetDocuments()->GetActiveTab()->GetDockPane());
		}
	}
	else if (strcmp(szCommand, "closeall") == 0)
	{
		//Window, Close All Documents.
		mpcContent->GetDocuments()->CloseAllFiles();
	}
	else if (strcmp(szCommand, "exit") == 0)
	{
		//File, Exit.
		if (mpcContent->GetCloseGuard()->RequestExit())
		{
			mpcContent->GetWindow()->Stop();
		}
	}
	else if (strcmp(szCommand, "gotosource") == 0)
	{
		//Control+B.
		mpcContent->GetNavigator()->GoToSource();
	}
	else if (strcmp(szCommand, "switchfile") == 0)
	{
		//Alt+O.
		mpcContent->GetNavigator()->SwitchHeaderSource();
	}
	else if (strcmp(szCommand, "printmenus") == 0)
	{
		//Every menu, as it is when it opens: the menu bar's, the editors' and Solution Explorer's.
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
	else if (strcmp(szCommand, "printkeys") == 0)
	{
		//Every command with keys, and whether the keyboard gives them.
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
	else if (strcmp(szCommand, "printbuttons") == 0)
	{
		//The toolbar's buttons' commands.
		printf("Buttons: Start [%s]\n", GetCommandName(mpcContent->GetRunning()->GetStartButton()));
		fflush(stdout);
	}
	else if (strncmp(szCommand, "command:", 8) == 0)
	{
		//command:<name>, the window's command run by name (Debug.StepOver), as its keys would.
		if (!mpcContent->GetCommands()->Run(&szCommand[8]))
		{
			printf("Command [%s] not found, not enabled or did nothing.\n", &szCommand[8]);
			fflush(stdout);
		}
	}
	else if (strncmp(szCommand, "clickmenu:", 10) == 0)
	{
		//clickmenu:<menu>/<item>[/<item>], a menu bar menu's (or Editor's or Explorer's) item clicked.
		ClickMenu(&szCommand[10]);
	}
	else if (strcmp(szCommand, "printdiffs") == 0)
	{
		//Each diff's tab, '>' before the active one.
		size	i;

		printf("Diffs:");
		for (i = 0; i < mpcContent->GetDiffs()->NumDiffs(); i++)
		{
			printf(" [%s%s]", (mpcContent->GetDiffs()->GetDiff(i) == mpcContent->GetDiffs()->GetActiveDiff()) ? ">" : "", mpcContent->GetDiffs()->GetDiff(i)->GetDockPane()->GetTitle());
		}
		printf("\n");
		fflush(stdout);
	}
	else if (strcmp(szCommand, "printdifftext") == 0)
	{
		//The active diff's sides: each one's title, then its text, and which of its blocks the view is at.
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
	else if ((strcmp(szCommand, "printprojectfiles") == 0) || (strncmp(szCommand, "printdiskfile:", 14) == 0))
	{
		//The projects' files, or one file's text as it is on the disk, named from the first solution's directory.
		CTextFile	cFile;
		CChars		szDirectory;
		CChars		szPath;
		const char*	szFile;
		size		i;

		szDirectory.Init();
		if (mpcContent->GetWorkspace()->NumProjects() > 0)
		{
			szDirectory.Set(mpcContent->GetWorkspace()->GetProjectSolution(0)->GetDirectory());
			if (!szDirectory.EndsWith(FILE_SEPARATOR[0]))
			{
				szDirectory.Append(FILE_SEPARATOR[0]);
			}
		}
		if (szCommand[5] == 'p')
		{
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
		}
		else
		{
			szPath.Init(szDirectory);
			szPath.Append(&szCommand[14]);
			cFile.Init();
			printf("Disk file %s:\n%s\n", &szCommand[14], cFile.Read(szPath.Text()) ? cFile.Text() : "(none)");
			cFile.Kill();
			szPath.Kill();
		}
		szDirectory.Kill();
		fflush(stdout);
	}
	else if (strncmp(szCommand, "printdisklines:", 15) == 0)
	{
		//One file's text as it is on the disk, each line after its number ("12|	int	miCount;"), so a check can say
		//which line something is on, and that a line is blank.  Named from the first solution's directory.
		CTextFile	cFile;
		CChars		szPath;
		char*		szText;
		char*		szEnd;
		int			iLine;

		szPath.Init();
		if (mpcContent->GetWorkspace()->NumProjects() > 0)
		{
			szPath.Set(mpcContent->GetWorkspace()->GetProjectSolution(0)->GetDirectory());
			if (!szPath.EndsWith(FILE_SEPARATOR[0]))
			{
				szPath.Append(FILE_SEPARATOR[0]);
			}
		}
		szPath.Append(&szCommand[15]);
		cFile.Init();
		printf("Disk lines %s:\n", &szCommand[15]);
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
	else if (strcmp(szCommand, "printgit") == 0)
	{
		printf("Git: branch [%s] change popup %s\n", mpcContent->GetGitStatus()->GetBranchLabel()->GetText(), mpcContent->GetGitStatus()->GetChangePopup().IsNotNull() ? "open" : "closed");
		if (mpcContent->GetGitStatus()->GetChangePopup().IsNotNull() && mpcContent->GetDocuments()->GetActiveTab().IsNotNull())
		{
			//"Git: change popup 0 right of the code's left": the popup's left less the gutter's right, which stays at
			//the view's left when the code is scrolled sideways.
			Ptr<CTextArea>	pGutter;

			pGutter = mpcContent->GetDocuments()->GetActiveTab()->GetCodeEditor()->GetGutter();
			printf("Git: change popup %d right of the code's left\n", (int)(mpcContent->GetGitStatus()->GetChangePopup()->GetParent()->GetPosition().x - pGutter->GetPosition().x - pGutter->GetActualSize().x));
		}
		fflush(stdout);
	}
	else if (strcmp(szCommand, "printedits") == 0)
	{
		//Whether the code model's edits thread is working out edited files.
		printf("Edits thread: %s\n", mpcContent->GetCodeModel()->IsProcessingEditedFiles() ? "busy" : "idle");
		fflush(stdout);
	}
	else if (strcmp(szCommand, "printspans") == 0)
	{
		//Whether the active editor's coloured spans changed since printspans last looked: when highlights are shown.
		size	uiSpans;

		if (mpcContent->GetDocuments()->GetActiveTab().IsNotNull())
		{
			uiSpans = mpcContent->GetDocuments()->GetActiveTab()->GetEditor()->NumSpans();
			printf("Spans: %s\n", (uiSpans == muiSpans) ? "same" : "changed");
			muiSpans = uiSpans;
			fflush(stdout);
		}
	}
	else if (strncmp(szCommand, "configuration:", 14) == 0)
	{
		//As a build configuration chosen in the toolbar: the solutions are indexed again with it.
		mpcContent->GetBuildConfigurations()->SetConfiguration(&szCommand[14]);
	}
	else if (strcmp(szCommand, "waitindex") == 0)
	{
		mpcContent->GetCodeModel()->WaitForIndexing();
	}
	else if (strcmp(szCommand, "printconfig") == 0)
	{
		//The toolbar's run configuration, the build configuration it builds and each it can choose.
		Ptr<CComboBox>	pBox;
		size			i;

		pBox = mpcContent->GetBuildConfigurations()->GetRunConfigurationBox();
		printf("Configuration: [%s] [%s]:", pBox->GetSelectedText(), mpcContent->GetBuildConfigurations()->GetConfigurationName());
		for (i = 0; i < pBox->NumItems(); i++)
		{
			printf(" %s,", pBox->GetItemText(i));
		}
		printf("\n");
		fflush(stdout);
	}
	else if (strcmp(szCommand, "printkeymap") == 0)
	{
		//The user's keys, as they're kept.
		CTextFile	cFile;

		cFile.Init();
		printf("Keymap file:\n%s\n", cFile.Read(mpcContent->GetSettings()->GetKeymapFile()) ? cFile.Text() : "(none)");
		fflush(stdout);
		cFile.Kill();
	}
	else if (strcmp(szCommand, "printproblems") == 0)
	{
		//The active editor's problems, as the code model's check last found them: "Problems: <file name> 2 errors, 1
		//warning", then each "  <line>:<column> error|warning: <message>"; "Problems: not checked" before it was.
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
			printf("Problems: %s %d errors, %d warnings\n", GetIDEFileNamePart(pProblemsTab->GetFileName()), (int)pcProblems->NumErrors(), (int)pcProblems->NumWarnings());
			for (i = 0; i < pcProblems->NumProblems(); i++)
			{
				psProblem = pcProblems->Get(i);
				printf("  %d:%d %s: %s\n", (int)psProblem->iLine + 1, (int)psProblem->iColumn + 1, psProblem->bWarning ? "warning" : "error", psProblem->szMessage.Text());
			}
		}
		fflush(stdout);
	}
	else if (strcmp(szCommand, "printindexing") == 0)
	{
		//How long the index took to build, and how many units couldn't include something: "Indexing: 5230 ms, 2 units
		//with problems", -1 ms while it is still being built; then the Indexing tab's text, which says what they were.
		printf("Indexing: %d ms, %d units with problems\n", (int)mpcContent->GetCodeModel()->GetIndexingMilliseconds(), (int)mpcContent->GetCodeModel()->NumIndexingProblemUnits());
		printf("Indexing pane:\n%s\n", mpcContent->GetIndexing()->GetPane()->GetOutputArea()->GetText());
		fflush(stdout);
	}
	else if (strcmp(szCommand, "printfontsize") == 0)
	{
		//The code's font, once the window has laid it out: "Font size: 14, editor lines 17 pixels, wheel zoom on".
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
	else if (strcmp(szCommand, "printkeyrepeat") == 0)
	{
		//What the window's input repeats held keys as: "Key repeat: 500 ms, every 33 ms", or "Key repeat: off".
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
	else if (strcmp(szCommand, "printsettings") == 0)
	{
		//How the user left the IDE, as it's kept.
		CTextFile	cFile;

		cFile.Init();
		printf("Settings file:\n%s\n", cFile.Read(mpcContent->GetSettings()->GetSettingsFile()) ? cFile.Text() : "(none)");
		fflush(stdout);
		cFile.Kill();
	}
	else if (strcmp(szCommand, "printbuild") == 0)
	{
		//What the Build tab shows.
		printf("Build tab:\n%s\n", mpcContent->GetBuilding()->GetBuildPane()->GetOutput());
		fflush(stdout);
	}
	else if (strcmp(szCommand, "printstatus") == 0)
	{
		//What the status line shows, as ShowStatus prints it only for a run that keeps no settings.
		printf("Status line: %s\n", mpcContent->GetStatusBar()->GetMessage());
		fflush(stdout);
	}
	else if (strcmp(szCommand, "printrunconfigurations") == 0)
	{
		//What each of the workspace's run configurations builds.
		size	i;

		for (i = 0; i < mpcContent->GetWorkspace()->NumRunConfigurations(); i++)
		{
			printf("Run configuration: %s builds %s\n", mpcContent->GetWorkspace()->GetRunConfiguration(i)->GetName(), mpcContent->GetWorkspace()->GetRunConfiguration(i)->GetConfiguration());
		}
		fflush(stdout);
	}
	else if (strcmp(szCommand, "printsystem") == 0)
	{
		//Where the code model looks for the compiler's own headers.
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
	else if (strcmp(szCommand, "printrun") == 0)
	{
		//Whether the tool is running, the Start button's caption, and what the Run tab shows.
		printf("Run: %s [%s]\n%s\n", mpcContent->GetRunning()->IsRunning() ? "running" : "not running", mpcContent->GetRunning()->GetStartButton()->GetCaption(), mpcContent->GetRunning()->GetRunPane()->GetOutput());
		fflush(stdout);
	}
	else if (strcmp(szCommand, "printexplorer") == 0)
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
	else if (strcmp(szCommand, "printtabs") == 0)
	{
		//Each open file, '>' before the active one, '*' after one with changes.
		size	i;

		printf("Tabs:");
		for (i = 0; i < mpcContent->GetDocuments()->NumTabs(); i++)
		{
			printf(" %s%s%s", (mpcContent->GetDocuments()->GetTab(i) == mpcContent->GetDocuments()->GetActiveTab()) ? ">" : "", GetIDEFileNamePart(mpcContent->GetDocuments()->GetTab(i)->GetFileName()), mpcContent->GetDocuments()->GetTab(i)->IsModified() ? "*" : "");
		}
		printf("\n");
		fflush(stdout);
	}
	else if (strcmp(szCommand, "tabmenu") == 0)
	{
		//The active document tab's menu opened under the tab, with Close Multiple's sub menu.
		if (mpcContent->GetDocuments()->GetActiveTab().IsNotNull() && mpcContent->GetDocuments()->GetActiveTab()->GetDockPane()->GetGroup().IsNotNull())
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
	else if (strcmp(szCommand, "diffmenu") == 0)
	{
		//The active diff tab's context menu opened as the Menu key opens it, and printed.
		if (mpcContent->GetDiffs()->GetActiveDiff().IsNotNull())
		{
			Ptr<CDiffView>	pView;

			pView = mpcContent->GetDiffs()->GetActiveDiff()->GetView();
			mpcContent->GetWindow()->Layout();
			pView->OpenContextMenu(pView->GetContextMenuPosition());
			PrintOpenMenu("Diff", pView->GetContextMenu());
		}
	}
	else if (strcmp(szCommand, "contextmenu") == 0)
	{
		//The active editor's context menu opened at its caret, as the Menu key does.
		if (mpcContent->GetDocuments()->GetActiveTab().IsNotNull())
		{
			mpcContent->GetDocuments()->GetActiveTab()->GetEditor()->OpenContextMenu(mpcContent->GetDocuments()->GetActiveTab()->GetEditor()->GetContextMenuPosition());
		}
	}
}



//////////////////////////////////////////////////////////////////////////
//
// A menu that should be open, printed as PrintMenu prints it; "Menu
// <szName>: none" if it isn't.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::PrintOpenMenu(const char* szName, Ptr<CMenuContainer> pMenu)
{
	if (pMenu.IsNotNull() && pMenu->IsOpen())
	{
		PrintMenu(szName, pMenu);
	}
	else
	{
		printf("Menu %s: none\n", szName);
	}
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// The item called szItem of an open menu clicked, if it is enabled.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEScript::ClickMenuItem(Ptr<CMenuContainer> pMenu, const char* szItem)
{
	size	i;

	if (pMenu.IsNull() || !pMenu->IsOpen())
	{
		return false;
	}
	for (i = 0; i < pMenu->NumItems(); i++)
	{
		if (pMenu->GetItem(i).IsNotNull() && (strcmp(pMenu->GetItem(i)->GetText(), szItem) == 0) && pMenu->GetItem(i)->IsEnabled())
		{
			pMenu->Click(pMenu->GetItem(i));
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The results pane of the tool window a step names before its ':' or its
// end: usages, find, duplicates, hierarchy, bookmarks or problems.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CIDEResultsPane> CIDEScript::FindResultsPane(const char* szWindow)
{
	if (strncmp(szWindow, "usages", 6) == 0)
	{
		return mpcContent->GetUsages()->GetResultsPane();
	}
	if (strncmp(szWindow, "find", 4) == 0)
	{
		return mpcContent->GetFindInFiles()->GetResultsPane();
	}
	if (strncmp(szWindow, "duplicates", 10) == 0)
	{
		return mpcContent->GetDuplicates()->GetResultsPane();
	}
	if (strncmp(szWindow, "hierarchy", 9) == 0)
	{
		return mpcContent->GetHierarchy()->GetResultsPane();
	}
	if (strncmp(szWindow, "bookmarks", 9) == 0)
	{
		return mpcContent->GetBookmarks()->GetResultsPane();
	}
	if (strncmp(szWindow, "problems", 8) == 0)
	{
		return mpcContent->GetProblems()->GetFilePane();
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The name of the command a button runs, "none" if it runs none.
//
//////////////////////////////////////////////////////////////////////////
const char* CIDEScript::GetCommandName(Ptr<CButton> pButton)
{
	if (pButton.IsNull() || pButton->GetCommand().IsNull())
	{
		return "none";
	}
	return pButton->GetCommand()->GetName();
}


//////////////////////////////////////////////////////////////////////////
//
// "<szName>: item, item(disabled), item>" for the menu as it is when it
// opens, then each of its sub menus as "<szName>/<item>: ...".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::PrintMenu(const char* szName, Ptr<CMenuContainer> pMenu)
{
	size			i;
	Ptr<CMenuItem>	pItem;
	CChars			szSub;

	if (pMenu.IsNull())
	{
		return;
	}
	pMenu->GetOpeningEvent()->Call(&pMenu);
	printf("Menu %s:", szName);
	for (i = 0; i < pMenu->NumItems(); i++)
	{
		pItem = pMenu->GetItem(i);
		printf("%s %s", (i == 0) ? "" : ",", pItem->GetText());
		if (pItem->GetShortcut()[0] != '\0')
		{
			printf(" [%s]", pItem->GetShortcut());
		}
		printf("%s%s", pItem->IsEnabled() ? "" : "(disabled)", pItem->HasSubMenu() ? ">" : "");
	}
	printf("\n");
	for (i = 0; i < pMenu->NumItems(); i++)
	{
		pItem = pMenu->GetItem(i);
		if (pItem->HasSubMenu())
		{
			szSub.Init(szName);
			szSub.Append('/');
			szSub.Append(pItem->GetText());
			PrintMenu(szSub.Text(), pItem->GetSubMenu());
			szSub.Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The menu named by szPath's first part (a menu bar menu's, or Editor or
// Explorer), its sub menus by the next parts, and the item last.  Not
// found, it says so.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ClickMenu(const char* szPath)
{
	CArrayChars			aszParts;
	Ptr<CMenuContainer>	pMenu;
	Ptr<CMenuItem>		pItem;
	size				i;
	size				j;

	aszParts.Init();
	aszParts.Split(szPath, '/');
	if (aszParts.NumElements() < 2)
	{
		aszParts.Kill();
		return;
	}
	if (strcmp(aszParts.GetText(0), "Editor") == 0)
	{
		pMenu = mpcContent->GetEditorMenu();
	}
	else if (strcmp(aszParts.GetText(0), "Explorer") == 0)
	{
		pMenu = mpcContent->GetSolutions()->GetExplorerMenu();
	}
	for (i = 0; pMenu.IsNull() && (i < mpcContent->GetMenuBar()->NumMenus()); i++)
	{
		if (strcmp(mpcContent->GetMenuBar()->GetItem(i)->GetCaption(), aszParts.GetText(0)) == 0)
		{
			pMenu = mpcContent->GetMenuBar()->GetItem(i)->GetMenu();
		}
	}
	for (j = 1; pMenu.IsNotNull() && (j < aszParts.NumElements()); j++)
	{
		pMenu->GetOpeningEvent()->Call(&pMenu);
		pItem = NULL;
		for (i = 0; i < pMenu->NumItems(); i++)
		{
			if (strcmp(pMenu->GetItem(i)->GetText(), aszParts.GetText(j)) == 0)
			{
				pItem = pMenu->GetItem(i);
			}
		}
		if (pItem.IsNull())
		{
			pMenu = NULL;
		}
		else if (j + 1 < aszParts.NumElements())
		{
			pMenu = pItem->GetSubMenu();
		}
	}
	if (pMenu.IsNull() || pItem.IsNull())
	{
		printf("Menu item [%s] not found\n", szPath);
	}
	else if (!pItem->IsEnabled())
	{
		printf("Menu item [%s] is disabled\n", szPath);
	}
	else
	{
		pMenu->Click(pItem);
	}
	fflush(stdout);
	aszParts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// HCP65_IDE_STARTUP_PROJECT: <solution>:<project>, the solution by its
// place and the project by its name, made its startup project.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::SetStartupProject(const char* szStartup)
{
	CBuildWorkspace*		pcWorkspace;
	CVcxSolutionProject*	pcProject;
	const char*				szName;
	size					uiSolution;
	size					i;
	bool					bSet;

	pcWorkspace = mpcContent->GetWorkspace();
	uiSolution = (size)atoi(szStartup);
	szName = strchr(szStartup, ':');
	bSet = false;
	if (szName && (uiSolution < pcWorkspace->NumSolutions()))
	{
		for (i = 0; i < pcWorkspace->GetSolution(uiSolution)->mcSolution.NumProjects(); i++)
		{
			pcProject = pcWorkspace->GetSolution(uiSolution)->mcSolution.GetProject(i);
			if (StringInsensitiveCompare(pcProject->GetName(), &szName[1]) == 0)
			{
				bSet = mpcContent->GetSolutions()->SetStartupProject(uiSolution, i);
				break;
			}
		}
	}
	printf("Set startup project %s: %s\n", szStartup, bSet ? "done" : "refused");
	PrintStartupProjects();
}


//////////////////////////////////////////////////////////////////////////
//
// Each solution's startup project (and how many applications it has),
// Solution Explorer's bold rows, and the tool Start would run.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::PrintStartupProjects(void)
{
	CBuildWorkspace*			pcWorkspace;
	CBuildWorkspaceSolution*	pcSolution;
	Ptr<CTreeContainer>			pTree;
	CChars						szExecutable;
	CChars						szDirectory;
	CChars						szArguments;
	CChars						szMessage;
	CChars						szNode;
	size						i;
	int32						iNode;

	pcWorkspace = mpcContent->GetWorkspace();
	for (i = 0; i < pcWorkspace->NumSolutions(); i++)
	{
		pcSolution = pcWorkspace->GetSolution(i);
		printf("Startup project of %s: [%s] of %d applications%s\n", pcSolution->mcSolution.GetName(), pcSolution->GetStartupProjectName(), (int)pcSolution->NumApplications(), pcSolution->mszStartupProject.Empty() ? "" : " (chosen)");
	}
	pTree = mpcContent->GetSolutions()->GetExplorer()->GetTree();
	for (iNode = 0; iNode < pTree->NumNodes(); iNode++)
	{
		if (pTree->GetNodeFont(iNode).IsNotNull() && (mpcContent->GetSolutions()->GetExplorer()->GetNode(iNode)->eType == SENT_Project))
		{
			szNode.Init();
			printf("Bold project: %s\n", pTree->GetNodeText(iNode, &szNode));
			szNode.Kill();
		}
	}
	szExecutable.Init();
	szDirectory.Init();
	szArguments.Init();
	szMessage.Init();
	if (mpcContent->GetDebugging()->ChooseTool(&szExecutable, &szDirectory, &szArguments, &szMessage))
	{
		printf("Start runs: %s in %s\n", szExecutable.Text(), szDirectory.Text());
	}
	else
	{
		printf("Start runs: nothing (%s)\n", szMessage.Text());
	}
	szMessage.Kill();
	szArguments.Kill();
	szDirectory.Kill();
	szExecutable.Kill();
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// A scope as the script gives it, a number: 0 the solution, 1 the active
// file's project, 2 a directory, 3 the startup solution, 4 the current
// file and 5 the open files.
//
//////////////////////////////////////////////////////////////////////////
EIDEScope CIDEScript::GetScriptScope(const char* szScope)
{
	static const EIDEScope	aeScopes[] = { IS_Solution, IS_Project, IS_Directory, IS_StartupSolution, IS_CurrentFile, IS_OpenFiles };
	int						iScope;

	iScope = atoi(szScope);
	return ((iScope >= 0) && (iScope < IS_Count)) ? aeScopes[iScope] : IS_Solution;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of a tab's scroll bar's marks are one source's.
//
//////////////////////////////////////////////////////////////////////////
static size CountScrollMarks(Ptr<CIDEEditorTab> pTab, uint16 uiSource)
{
	Ptr<CScrollBar>	pBar;
	size			uiCount;
	size			i;

	pBar = pTab->GetPane()->GetScrollBar(SBO_Vertical);
	uiCount = 0;
	for (i = 0; i < pBar->NumMarks(); i++)
	{
		if (pBar->GetMark(i)->uiSource == uiSource)
		{
			uiCount++;
		}
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
// HCP65_IDE_FIND's search: <scope>:<options>:<text>.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::RunFind(const char* szFind)
{
	Ptr<CIDEFindInFiles>	pFindInFiles;
	Ptr<CFindInFilesDialog>	pFind;
	Ptr<CTextArea>			pPreview;
	SFindInFilesItem*		psItem;
	const char*				szOptions;
	const char*				szText;
	size					i;
	int64					iStart;
	int						iLine;
	int						iColumn;
	bool					bReplace;

	szOptions = strchr(szFind, ':');
	szText = szOptions ? strchr(&szOptions[1], ':') : NULL;
	if (szText == NULL)
	{
		return;
	}
	pFindInFiles = mpcContent->GetFindInFiles();
	pFindInFiles->meScope = GetScriptScope(szFind);
	pFindInFiles->mbMatchCase = (memchr(szOptions, 'c', (size)(szText - szOptions)) != NULL);
	pFindInFiles->mbWholeWords = (memchr(szOptions, 'w', (size)(szText - szOptions)) != NULL);
	pFindInFiles->mbRegex = (memchr(szOptions, 'r', (size)(szText - szOptions)) != NULL);
	pFindInFiles->mszFileMask.Set((getenv("HCP65_IDE_FIND_MASK") != NULL) ? getenv("HCP65_IDE_FIND_MASK") : "");
	bReplace = getenv("HCP65_IDE_FIND_REPLACE") != NULL;
	if (bReplace)
	{
		pFindInFiles->mszReplace.Set(getenv("HCP65_IDE_FIND_REPLACE"));
	}
	pFindInFiles->mszText.Set(&szText[1]);
	if (getenv("HCP65_IDE_FIND_DIRECTORY") != NULL)
	{
		pFindInFiles->mszDirectory.Set(getenv("HCP65_IDE_FIND_DIRECTORY"));
	}

	iStart = GetDebugTickCount();
	pFindInFiles->CreateFind(bReplace);
	pFind = pFindInFiles->GetFind();
	pFind->Finish();
	printf("Find [%s]: %s in %d ms\n", pFind->GetText(), pFind->GetStatus(), (int)(GetDebugTickCount() - iStart));
	for (i = 0; (i < pFind->NumResults()) && (i < 10); i++)
	{
		psItem = pFind->GetResult(i);
		printf("  %s  [%s]  match %d+%d\n", psItem->szText.Text(), psItem->szLocation.Text(), (int)psItem->uiMatchStart, (int)psItem->uiMatchLength);
	}
	pPreview = pFind->GetPreview()->GetTextArea();
	printf("Preview: %s line %d of %d\n", GetIDEFileNamePart(pFind->GetPreviewTitle()), (int)pPreview->FindLine(pPreview->GetCaretPosition()) + 1, (int)pPreview->NumLines());

	if (pFind->Approve() && pFindInFiles->OpenFindChoice() && mpcContent->GetDocuments()->GetCaretPlace(&iLine, &iColumn))
	{
		printf("Opened %s %d:%d\n", GetIDEFileNamePart(mpcContent->GetDocuments()->GetActiveTab()->GetFileName()), iLine + 1, iColumn + 1);
	}
	pFindInFiles->mpDialog = NULL;
	pFindInFiles->mbReplacing = false;
	pFind = NULL;

	iStart = GetDebugTickCount();
	printf("Find window: %d results in %d ms\n", (int)pFindInFiles->OpenInFindWindow(false, bReplace), (int)(GetDebugTickCount() - iStart));
	PrintFindTree(12);
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// A results pane's toolbar: "Toolbar: <caption>[(on)][(disabled)], ...".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::PrintPaneToolbar(Ptr<CIDEResultsPane> pPane)
{
	Ptr<CToolbar>	pToolbar;
	Ptr<CCommand>	pCommand;
	size			i;

	pToolbar = pPane->GetToolbar();
	printf("Toolbar:");
	for (i = 0; i < pToolbar->NumCommandButtons(); i++)
	{
		pCommand = pToolbar->GetCommandButton(i)->GetCommand();
		printf("%s %s%s%s", (i > 0) ? "," : "", pCommand->GetCaption(), pToolbar->GetCommandButton(i)->IsHighlighted() ? "(on)" : "", pToolbar->IsShownDisabled(i) ? "(disabled)" : "");
	}
	printf("\n");
}


//////////////////////////////////////////////////////////////////////////
//
// The button of a results pane's toolbar whose command has szCaption is
// clicked.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ClickPaneTool(Ptr<CIDEResultsPane> pPane, const char* szCaption)
{
	Ptr<CToolbar>	pToolbar;
	size			i;

	pToolbar = pPane->GetToolbar();
	for (i = 0; i < pToolbar->NumCommandButtons(); i++)
	{
		if (strcmp(pToolbar->GetCommandButton(i)->GetCommand()->GetCaption(), szCaption) == 0)
		{
			pToolbar->GetCommandButton(i)->Click();
			return;
		}
	}
	printf("No tool button [%s].\n", szCaption);
}


//////////////////////////////////////////////////////////////////////////
//
// What a results pane's preview shows: "Preview: <file> line <n> of <m>
// [<the caret's line>] coloured <spans>", the spans being how many the
// edits thread's highlighting gave it (it is waited for); "Preview: none"
// if it shows nothing and "Preview: hidden" if it isn't shown.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::PrintPanePreview(Ptr<CIDEResultsPane> pPane)
{
	Ptr<CTextArea>	pCode;
	CChars			szLine;
	size			uiLine;
	int				i;

	if (!pPane->IsPreviewShown())
	{
		printf("Preview: hidden\n");
		return;
	}
	if (pPane->GetPreview()->GetTitle()[0] == '\0')
	{
		printf("Preview: none\n");
		return;
	}
	for (i = 0; (i < 2000) && mpcContent->GetDocuments()->IsHighlightingPreview(); i++)
	{
		ThreadSleep(5);
		mpcContent->GetDocuments()->UpdateEditedTabs(GetDebugTickCount());
	}
	pCode = pPane->GetPreview()->GetTextArea();
	uiLine = pCode->FindLine(pCode->GetCaretPosition());
	szLine.Init();
	szLine.AppendSubString(pCode->GetText(), pCode->GetLineStart(uiLine), pCode->GetLineEnd(uiLine));
	szLine.StripWhitespace();
	printf("Preview: %s line %d of %d [%s] %s\n", GetIDEFileNamePart(pPane->GetPreview()->GetTitle()), (int)uiLine + 1, (int)pCode->NumLines(), szLine.Text(), (pCode->NumSpans() > 0) ? "coloured" : "plain");
	szLine.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A results tree's nodes, each indented by its depth, with the parts of
// its name that have fonts of their own marked: {d:...} for the dim font,
// {m:...} for the match font (the text found), {k:...} a keyword's
// colour, {n:...} a number's, {s:...} a string's or a character's,
// {c:...} a comment's, {p:...} a directive's, {?:...} for any other; and
// "(icon)" after a node that has one.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::PrintTreeParts(Ptr<CTreeContainer> pTree)
{
	Ptr<CFont>	pFont;
	CChars		szNode;
	CChars		szLine;
	size		uiPosition;
	size		uiStart;
	size		uiLength;
	size		i;
	int32		iNode;
	int32		iDepth;

	for (iNode = 0; iNode < pTree->NumNodes(); iNode++)
	{
		szNode.Init();
		pTree->GetNodeText(iNode, &szNode);
		szLine.Init();
		uiPosition = 0;
		for (i = 0; i < pTree->NumNodeRanges(iNode); i++)
		{
			pTree->GetNodeRange(iNode, i, &uiStart, &uiLength);
			pFont = pTree->GetNodeRangeFont(iNode, i);
			szLine.AppendSubString(szNode.Text(), uiPosition, uiStart);
			if (pFont == mpcContent->GetDimFont())
			{
				szLine.Append("{d:");
			}
			else if (pFont == mpcContent->GetMatchFont())
			{
				szLine.Append("{m:");
			}
			else if (pFont == mpcContent->GetFontColours()->GetFont(GetHighlightColour(CPPH_Keyword)))
			{
				szLine.Append("{k:");
			}
			else if (pFont == mpcContent->GetFontColours()->GetFont(GetHighlightColour(CPPH_Number)))
			{
				szLine.Append("{n:");
			}
			else if (pFont == mpcContent->GetFontColours()->GetFont(GetHighlightColour(CPPH_String)))
			{
				szLine.Append("{s:");
			}
			else if (pFont == mpcContent->GetFontColours()->GetFont(GetHighlightColour(CPPH_Character)))
			{
				szLine.Append("{s:");
			}
			else if (pFont == mpcContent->GetFontColours()->GetFont(GetHighlightColour(CPPH_Comment)))
			{
				szLine.Append("{c:");
			}
			else if (pFont == mpcContent->GetFontColours()->GetFont(GetHighlightColour(CPPH_Directive)))
			{
				szLine.Append("{p:");
			}
			else
			{
				szLine.Append("{?:");
			}
			szLine.AppendSubString(szNode.Text(), uiStart, uiStart + uiLength);
			szLine.Append("}");
			uiPosition = uiStart + uiLength;
		}
		szLine.AppendSubString(szNode.Text(), uiPosition, szNode.Length());
		for (iDepth = pTree->GetNodeDepth(iNode); iDepth > 0; iDepth--)
		{
			printf("  ");
		}
		printf("%s%s\n", szLine.Text(), pTree->GetNodeIcon(iNode).IsNotNull() ? " (icon)" : "");
		szLine.Kill();
		szNode.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The Find tool window's first uiMaximum nodes, each indented by its
// depth.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::PrintFindTree(size uiMaximum)
{
	Ptr<CTreeContainer>	pTree;
	CChars				szNode;
	int32				iNode;
	int32				iDepth;

	pTree = mpcContent->GetFindInFiles()->GetFindTree();
	for (iNode = 0; (iNode < pTree->NumNodes()) && ((size)iNode < uiMaximum); iNode++)
	{
		szNode.Init();
		pTree->GetNodeText(iNode, &szNode);
		for (iDepth = pTree->GetNodeDepth(iNode); iDepth > 0; iDepth--)
		{
			printf("  ");
		}
		printf("%s\n", szNode.Text());
		szNode.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// HCP65_IDE_GOTO's search.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::RunGoTo(const char* szGoTo)
{
	Ptr<CGoToDialog>	pGoTo;
	SGoToItem*			psItem;
	size				i;
	size				uiTab;
	int64				iStart;

	uiTab = (size)atoi(szGoTo);
	szGoTo = strchr(szGoTo, ':');
	if (szGoTo == NULL)
	{
		return;
	}
	mpcContent->GetNavigator()->CreateGoTo(uiTab);
	pGoTo = mpcContent->GetNavigator()->GetGoTo();
	iStart = GetDebugTickCount();
	pGoTo->SetText(&szGoTo[1]);
	printf("Go to [%s]: %d results in %d ms\n", &szGoTo[1], (int)pGoTo->NumResults(), (int)(GetDebugTickCount() - iStart));
	for (i = 0; (i < pGoTo->NumResults()) && (i < 10); i++)
	{
		psItem = pGoTo->GetResult(i);
		printf("  %s  [%s]  score %d\n", psItem->szName.Text(), psItem->szLocation.Text(), psItem->sMatch.iScore);
	}
	if (pGoTo->GetPreview().IsNotNull())
	{
		//The selected (the first) result's preview: its file, "none" if it has no place.
		printf("Go to preview: %s\n", (pGoTo->GetPreview()->GetTitle() && pGoTo->GetPreview()->GetTitle()[0]) ? GetIDEFileNamePart(pGoTo->GetPreview()->GetTitle()) : "none");
	}
	if (pGoTo->Approve())
	{
		mpcContent->GetNavigator()->OpenGoToChoice();
		if (mpcContent->GetDocuments()->GetActiveTab().IsNotNull())
		{
			printf("Opened %s\n", mpcContent->GetDocuments()->GetActiveTab()->GetFileName());
		}
	}
	fflush(stdout);
}



//////////////////////////////////////////////////////////////////////////
//
// doubleclick:<line>:<column> and tripleclick:<line>:<column>, from 1, as
// caret: the pointer is put over the active editor's character there,
// which should be in view, and button one pressed and released that many
// times through the window, as a person would.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ClickEditor(int32 iClicks, const char* szPlace)
{
	int32	x;
	int32	y;
	int32	i;

	if (!FindEditorPoint(szPlace, false, &x, &y))
	{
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
// printchooser: the chooser of places that is open (a "go to"'s targets,
// a symbol's usages...): "Chooser: <its title>", then a line for each row,
// "  >CDrum::Fill | Drum.cpp:22" ('>' before the selected one, a heading
// in brackets), "Chooser filter: [<what is typed in it>]" if it has a
// field and "Chooser preview: <the file its preview shows>" if it has a
// preview; "Chooser: none" if none is open.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::PrintChooser(void)
{
	Ptr<CChooserPopup>	pPopup;
	SGoToItem*			psItem;
	size				i;

	if ((mpcChooser == NULL) || !mpcChooser->IsOpen())
	{
		printf("Chooser: none\n");
		fflush(stdout);
		return;
	}
	pPopup = mpcChooser->GetPopup();
	printf("Chooser: %s\n", pPopup->GetTitle());
	for (i = 0; i < pPopup->NumRows(); i++)
	{
		psItem = pPopup->GetRowItem(i);
		if (psItem->uiData == CHOOSER_HEADING)
		{
			printf("   [%s]\n", psItem->szName.Text());
		}
		else
		{
			printf("  %s%s | %s\n", ((int32)i == pPopup->GetSelectedRow()) ? ">" : " ", psItem->szName.Text(), psItem->szLocation.Text());
		}
	}
	if (pPopup->GetField().IsNotNull())
	{
		printf("Chooser filter: [%s]\n", pPopup->GetFilterText());
	}
	if (pPopup->GetPreview().IsNotNull())
	{
		printf("Chooser preview: %s\n", GetIDEFileNamePart(pPopup->GetPreview()->GetTitle()));
	}
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// A chooser of places says it has opened, or closed, for printchooser.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ChooserOpened(CIDEChooser* pcChooser)
{
	mpcChooser = pcChooser;
}


void CIDEScript::ChooserClosed(CIDEChooser* pcChooser)
{
	if (mpcChooser == pcChooser)
	{
		mpcChooser = NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// claudeclick:<request|conversation|send|stop|new>: the pointer is put
// over the middle of that part of the Claude tab (the request's and the
// conversation's are their scroll panes, as they are what is seen) and
// button one pressed and released through the window.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ClickClaude(const char* szPart)
{
	Ptr<CIDEClaudePane>	pPane;
	Ptr<CComponent>		pPart;
	CInt32Rect			cBounds;

	pPane = mpcContent->GetAskClaude()->GetClaudePane();
	if (strcmp(szPart, "request") == 0)
	{
		pPart = pPane->GetRequestPane();
	}
	else if (strcmp(szPart, "conversation") == 0)
	{
		pPart = pPane->GetConversationPane();
	}
	else if (strcmp(szPart, "send") == 0)
	{
		pPart = pPane->GetSendButton();
	}
	else if (strcmp(szPart, "stop") == 0)
	{
		pPart = pPane->GetStopButton();
	}
	else if (strcmp(szPart, "new") == 0)
	{
		pPart = pPane->GetNewButton();
	}
	else
	{
		return;
	}

	mpcContent->GetWindow()->Layout();
	pPart->GetActualBounds(&cBounds);
	mpcContent->GetWindow()->PointerMoved((cBounds.GetLeft() + cBounds.GetRight()) / 2, (cBounds.GetTop() + cBounds.GetBottom()) / 2);
	mpcContent->GetWindow()->InputCommand(CIC_ActivateComponent, true);
	mpcContent->GetWindow()->InputCommand(CIC_ExecuteComponent, true);
}


//////////////////////////////////////////////////////////////////////////
//
// printclaude: where the Claude tab's parts are in the window (left, top,
// right, bottom), which of them has the keys, and its texts:
// "Claude: status 324,622-1280,643 conversation ... keys request",
// "Claude status: [...]", "Claude request: [...]" and
// "Claude conversation: [...]".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::PrintClaude(void)
{
	Ptr<CIDEClaudePane>	pPane;
	Ptr<CComponent>		pFocus;
	CInt32Rect			cBounds;
	const char*			szKeys;

	pPane = mpcContent->GetAskClaude()->GetClaudePane();
	mpcContent->GetWindow()->Layout();

	printf("Claude:");
	pPane->GetConversationPane()->GetActualBounds(&cBounds);
	printf(" conversation %d,%d-%d,%d", (int)cBounds.GetLeft(), (int)cBounds.GetTop(), (int)cBounds.GetRight(), (int)cBounds.GetBottom());
	pPane->GetRequestPane()->GetActualBounds(&cBounds);
	printf(" request %d,%d-%d,%d", (int)cBounds.GetLeft(), (int)cBounds.GetTop(), (int)cBounds.GetRight(), (int)cBounds.GetBottom());
	pPane->GetRequestArea()->GetActualBounds(&cBounds);
	printf(" text %d,%d-%d,%d", (int)cBounds.GetLeft(), (int)cBounds.GetTop(), (int)cBounds.GetRight(), (int)cBounds.GetBottom());
	pPane->GetSendButton()->GetActualBounds(&cBounds);
	printf(" send %d,%d-%d,%d", (int)cBounds.GetLeft(), (int)cBounds.GetTop(), (int)cBounds.GetRight(), (int)cBounds.GetBottom());

	pFocus = mpcContent->GetWindow()->GetFocus()->GetFocussedComponent();
	szKeys = "something else";
	if (pFocus.IsNull())
	{
		szKeys = "nothing";
	}
	else if (pFocus->IsWithin(pPane->GetRequestPane()))
	{
		szKeys = "request";
	}
	else if (pFocus->IsWithin(pPane->GetConversationPane()))
	{
		szKeys = "conversation";
	}
	else if (mpcContent->GetDocuments()->GetActiveTab().IsNotNull() && pFocus->IsWithin(mpcContent->GetDocuments()->GetActiveTab()->GetPane()))
	{
		szKeys = "editor";
	}
	printf(" keys %s\n", szKeys);
	printf("Claude status: [%s]\n", pPane->GetStatus());
	printf("Claude request: [%s]\n", pPane->GetRequest());
	printf("Claude conversation: [%s]\n", pPane->GetConversation());
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// controlclick:<line>:<column>, from 1: the pointer is put over that
// character of the active editor and button one pressed and released
// through the window with the script's keyboard's Left Control held, as
// a Control+click is.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ControlClickEditor(const char* szPlace)
{
	int32	x;
	int32	y;

	//Laid out first: a caret just put somewhere has scrolled the view, and the text is where it was until then.
	mpcContent->GetWindow()->Layout();
	if (!FindEditorPoint(szPlace, false, &x, &y))
	{
		return;
	}
	PressKey("Left Control", true);
	mpcContent->GetWindow()->PointerMoved(x, y);
	mpcContent->GetWindow()->InputCommand(CIC_StartDragSelect, true);
	mpcContent->GetWindow()->InputCommand(CIC_StopDragSelect, true);
	PressKey("Left Control", false);
}


//////////////////////////////////////////////////////////////////////////
//
// gutterclick:<line> and shiftgutterclick:<line>, from 1: the pointer is
// put over the last digit of the line's number in the active editor's
// gutter, which should be in view, and button one pressed and released
// through the window, with shift held for shiftgutterclick.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ClickGutter(bool bShift, bool bChangeBar, const char* szLine)
{
	Ptr<CTextArea>	pGutter;
	CInt32Rect		cLine;
	size			uiLine;
	size			uiDigit;
	int32			x;
	int32			y;

	if (mpcContent->GetDocuments()->GetActiveTab().IsNull() || (atoi(szLine) < 1))
	{
		return;
	}

	//The gutter's rows end in the number and a space for the change bar.
	pGutter = mpcContent->GetDocuments()->GetActiveTab()->GetCodeEditor()->GetGutter();
	uiLine = (size)(atoi(szLine) - 1);
	if (!pGutter->GetLineBounds(uiLine, &cLine))
	{
		return;
	}
	uiDigit = pGutter->GetLineEnd(uiLine) - (bChangeBar ? 1 : 2);
	x = pGutter->GetPosition().x + (pGutter->GetPositionX(uiDigit, false) + pGutter->GetPositionX(uiDigit + 1, false)) / 2;
	y = pGutter->GetPosition().y + (cLine.GetTop() + cLine.GetBottom()) / 2;

	mpcContent->GetWindow()->PointerMoved(x, y);
	if (bShift)
	{
		mpcContent->GetWindow()->InputCommand(CIC_StartDragSelect, true);
		mpcContent->GetWindow()->InputCommand(CIC_StopDragSelect, true);
	}
	else
	{
		mpcContent->GetWindow()->InputCommand(CIC_ActivateComponent, true);
		mpcContent->GetWindow()->InputCommand(CIC_ExecuteComponent, true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The window's point over the active editor's character at
// <line>:<column> (from 1, the column in bytes), or with bGap the gap
// before it.  False if there is no editor or no such line.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEScript::FindEditorPoint(const char* szPlace, bool bGap, int32* px, int32* py)
{
	Ptr<CTextArea>	pEditor;
	CInt32Rect		cLine;
	size			uiLine;
	size			uiPosition;

	if (mpcContent->GetDocuments()->GetActiveTab().IsNull() || (strchr(szPlace, ':') == NULL) || (atoi(szPlace) < 1))
	{
		return false;
	}
	pEditor = mpcContent->GetDocuments()->GetActiveTab()->GetEditor();
	uiLine = (size)(atoi(szPlace) - 1);
	if (!pEditor->GetLineBounds(uiLine, &cLine))
	{
		return false;
	}
	uiPosition = pEditor->GetLineStart(uiLine) + (size)(atoi(strchr(szPlace, ':') + 1) - 1);
	*px = pEditor->GetPosition().x + pEditor->GetPositionX(uiPosition, false) + (bGap ? 0 : 1);
	*py = pEditor->GetPosition().y + (cLine.GetTop() + cLine.GetBottom()) / 2;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A position of pEditor's text printed as " <line>:<column>", from 1, the
// column in bytes.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::PrintPlace(Ptr<CTextArea> pEditor, size uiPosition)
{
	size	uiLine;

	uiLine = pEditor->FindLine(uiPosition);
	printf(" %d:%d", (int)uiLine + 1, (int)(uiPosition - pEditor->GetLineStart(uiLine)) + 1);
}


//////////////////////////////////////////////////////////////////////////
//
// dragtext:<line>:<column>:<line>:<column>: button one is pressed over the
// active editor's character at the first place, which should be selected
// and in view, the pointer moved to the gap before the second, and the
// button released there, through the window: the selected text is moved
// there.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::DragText(const char* szPlaces)
{
	const char*	szTo;
	int32		x;
	int32		y;

	szTo = strchr(szPlaces, ':');
	szTo = (szTo != NULL) ? strchr(szTo + 1, ':') : NULL;
	if ((szTo == NULL) || !FindEditorPoint(szPlaces, false, &x, &y))
	{
		return;
	}
	mpcContent->GetWindow()->PointerMoved(x, y);
	mpcContent->GetWindow()->InputCommand(CIC_ActivateComponent, true);
	if (!FindEditorPoint(szTo + 1, true, &x, &y))
	{
		mpcContent->GetWindow()->InputCommand(CIC_ExecuteComponent, true);
		return;
	}
	mpcContent->GetWindow()->PointerMoved(x, y);
	mpcContent->GetWindow()->InputCommand(CIC_ExecuteComponent, true);
}


//////////////////////////////////////////////////////////////////////////
//
// One of HCP65_IDE_EDIT's steps.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::RunEditStep(const char* szStep)
{
	int32					iNode;
	const char*				szTyped;
	Ptr<CIDEEditorTab>		pTab;
	Ptr<CTextArea>			pEditor;
	size					uiLine;

	pTab = mpcContent->GetDocuments()->GetActiveTab();
	if (strncmp(szStep, "open:", 5) == 0)
	{
		iNode = mpcContent->GetExplorer()->FindFileNode(&szStep[5]);
		if (iNode != TREE_NO_NODE)
		{
			mpcContent->GetExplorer()->GetTree()->SelectNode(iNode);
			mpcContent->GetSolutions()->ExplorerActivated();
		}
	}
	else if ((strncmp(szStep, "replace:", 8) == 0) && pTab.IsNotNull())
	{
		//replace:<line>|<old>|<new>: the first <old> on the line (from 1) made <new>, as one edit.
		CArrayChars	aszParts;
		STextRange	sRange;
		const char*	szFound;

		aszParts.Init();
		aszParts.Split(&szStep[8], '|');
		if (aszParts.NumElements() >= 2)
		{
			pEditor = pTab->GetEditor();
			uiLine = (size)(atoi(aszParts.GetText(0)) - 1);
			if (uiLine < pEditor->NumLines())
			{
				szFound = strstr(&pEditor->GetText()[pEditor->GetLineStart(uiLine)], aszParts.GetText(1));
				if (szFound)
				{
					sRange.uiStart = (size)(szFound - pEditor->GetText());
					sRange.uiEnd = sRange.uiStart + strlen(aszParts.GetText(1));
					pEditor->ReplaceRanges(&sRange, 1, (aszParts.NumElements() > 2) ? aszParts.GetText(2) : "");
				}
			}
		}
		aszParts.Kill();
	}
	else if ((strncmp(szStep, "type:", 5) == 0) && pTab.IsNotNull())
	{
		mpcContent->GetDocuments()->FocusActiveEditor();
		for (szTyped = &szStep[5]; *szTyped != '\0'; szTyped++)
		{
			mpcContent->GetWindow()->InputPrintable(*szTyped, true);
		}
	}
	else if ((strcmp(szStep, "undo") == 0) && pTab.IsNotNull())
	{
		pTab->GetEditor()->Undo();
	}
	else if ((strcmp(szStep, "redo") == 0) && pTab.IsNotNull())
	{
		pTab->GetEditor()->Redo();
	}
	else if (strncmp(szStep, "renamefilesearch:", 17) == 0)
	{
		//renamefilesearch:<c|-><t|->, the searches of the renamefile steps after it, in comments and strings (c) and for
		//text occurrences (t); both off until it is given, whatever the settings say.
		gbIDEScriptFileComments = (szStep[17] == 'c');
		gbIDEScriptFileText = (szStep[17] != '\0') && (szStep[18] == 't');
	}
	else if (((strncmp(szStep, "renamefile:", 11) == 0) || (strncmp(szStep, "renamefilerelated:", 18) == 0)) && pTab.IsNotNull())
	{
		//Rename File on the active tab's file (Rename File's core, without its dialog), with its related files for
		//renamefilerelated.
		CArrayIDEFileRenames	asRenames;
		CChars					szFileName;
		bool					bRelated;

		bRelated = (szStep[10] != ':');
		szFileName.Init(pTab->GetFileName());
		asRenames.Init();
		mpcContent->GetFileRename()->AddRenames(szFileName.Text(), strchr(szStep, ':') + 1, bRelated, &asRenames);
		mpcContent->GetFileRename()->RenameFiles(&asRenames, gbIDEScriptFileComments, gbIDEScriptFileText);
		KillIDEFileRenames(&asRenames);
		szFileName.Kill();
	}
	else if ((strcmp(szStep, "printcheckerrors") == 0) && pTab.IsNotNull())
	{
		//The active file's unit checked as a refactoring checks it (with its build configuration's compile options), and
		//the check's errors in it printed: its line and message.
		CIDERefactorUnit	cUnit;
		CCPPErrors*			pcErrors;
		char*				szMessage;
		size				i;

		cUnit.Init();
		if (cUnit.Parse(mpcContent->GetCodeModel(), &mpcContent->GetDocuments(), pTab->GetFileName(), true))
		{
			pcErrors = cUnit.GetPass()->GetErrors();
			printf("Check errors: %d\n", (int)pcErrors->NumErrors());
			for (i = 0; i < pcErrors->NumErrors(); i++)
			{
				szMessage = strstr(pcErrors->Get(i), "): ");
				printf("  line %d: %s\n", pcErrors->GetLine(i) + 1,szMessage ? szMessage + 3 : pcErrors->Get(i));
			}
		}
		else
		{
			printf("Check errors: not parsed\n");
		}
		cUnit.Kill();
	}
	else if ((strcmp(szStep, "printincludes") == 0) && pTab.IsNotNull())
	{
		//The #includes that find the active file (Rename File's), each includer named from the active file's directory.
		CArrayIDELocations	asIncludes;
		CFileUtil			cFileUtil;
		CChars				szName;
		CChars				szDirectory;
		size				uiDirectory;
		size				i;
		SIDELocation*		psInclude;
		char*				szIncluder;

		szName.Init();
		szDirectory.Init();
		cFileUtil.SplitPath(pTab->GetFileName(), &szName, &szDirectory);
		uiDirectory = szDirectory.Length() + 1;
		asIncludes.Init();
		printf("Includes of %s: %d\n", szName.Text(), (int)mpcContent->GetCodeModel()->FindIncludesOf(pTab->GetFileName(), &mpcContent->GetDocuments(), &asIncludes));
		for (i = 0; i < asIncludes.NumElements(); i++)
		{
			psInclude = asIncludes.Get(i);
			szIncluder = psInclude->szFileName.Text();
			if (strncmp(szIncluder, szDirectory.Text(), szDirectory.Length()) == 0)
			{
				szIncluder += uiDirectory;
			}
			printf("  %s %d:%d %d\n", szIncluder, (int)psInclude->iLine + 1, (int)psInclude->iColumn + 1, (int)psInclude->iLength);
			psInclude->szFileName.Kill();
		}
		asIncludes.Kill();
		szDirectory.Kill();
		szName.Kill();
	}
	else if (strncmp(szStep, "renamesearch:", 13) == 0)
	{
		//renamesearch:<c|-><t|->[f|-][s], Rename's searches in comments and strings (c) and for text occurrences (t), for
		//every kind of symbol, as if ticked in its dialog; with f a type's files renamed with it, and with s what each
		//rename: edits saved (both off until given: checks rename the solution's own symbols and must not write them).
		mpcContent->GetRename()->SetSearches(szStep[13] == 'c', (szStep[13] != '\0') && (szStep[14] == 't'));
		gbIDEScriptClassFiles = (szStep[13] != '\0') && (szStep[14] != '\0') && (szStep[15] == 'f');
		gbIDEScriptRenameSaves = (szStep[13] != '\0') && (szStep[14] != '\0') && (szStep[15] != '\0') && (szStep[16] == 's');
	}
	else if ((strncmp(szStep, "selecttext:", 11) == 0) && pTab.IsNotNull())
	{
		//selecttext:<line>:<column>-<line>:<column>, from 1, the end exclusive: that text selected in the active editor.
		int		iLine;
		int		iColumn;
		int		iEndLine;
		int		iEndColumn;

		if (sscanf(&szStep[11], "%d:%d-%d:%d", &iLine, &iColumn, &iEndLine, &iEndColumn) == 4)
		{
			pTab->GetEditor()->Select(pTab->GetEditor()->GetLineStart((size)(iLine - 1)) + (size)(iColumn - 1), pTab->GetEditor()->GetLineStart((size)(iEndLine - 1)) + (size)(iEndColumn - 1));
		}
	}
	else if ((strcmp(szStep, "generatedefinition") == 0) || (strcmp(szStep, "generatedeclaration") == 0) || (strcmp(szStep, "movedefinitionout") == 0) || (strcmp(szStep, "movedefinitionin") == 0))
	{
		//What a declaration and its definition are to each other, for the function at the caret (CIDEDefinitions):
		//"Definitions: done" or "Definitions: refused", after the status line's "Status: ...".
		bool	bDone;

		if (strcmp(szStep, "generatedefinition") == 0)
		{
			bDone = mpcContent->GetDefinitions()->GenerateDefinition();
		}
		else if (strcmp(szStep, "generatedeclaration") == 0)
		{
			bDone = mpcContent->GetDefinitions()->GenerateDeclaration();
		}
		else if (strcmp(szStep, "movedefinitionout") == 0)
		{
			bDone = mpcContent->GetDefinitions()->MoveDefinitionOut();
		}
		else
		{
			bDone = mpcContent->GetDefinitions()->MoveDefinitionIn();
		}
		printf("Definitions: %s\n", bDone ? "done" : "refused");
		if (bDone && gbIDEScriptRenameSaves)
		{
			mpcContent->GetDocuments()->SaveAllFiles();
		}
	}
	else if ((strncmp(szStep, "pullable", 8) == 0) || (strncmp(szStep, "pushable", 8) == 0) || (strncmp(szStep, "pullup", 6) == 0) || (strncmp(szStep, "pushdown", 8) == 0))
	{
		//What Pull Members Up or Push Members Down found for the class at the caret (pullable, pushable); or the move
		//made as "pullup:CVessel|Fill(int, int);miLevel|Vent()" asks (CIDEMoveMembers::ParseSpec: the class to, the
		//members, those to be abstract), if nothing stands in the way: what does is printed, a line each, and
		//"pullupanyway:" moves all the same, as Continue does in Problems Detected.
		SIDEMembersMove	sMove;
		CArrayChars		aszConflicts;
		CChars			szPrinted;
		CChars			szProblem;
		const char*		szSpec;
		size			uiConflict;
		bool			bUp;
		bool			bAnyway;

		bUp = (strncmp(szStep, "pull", 4) == 0);
		szSpec = strchr(szStep, ':');
		bAnyway = (strstr(szStep, "anyway:") != NULL) && (strstr(szStep, "anyway:") < szSpec + 1);
		sMove.Init();
		szPrinted.Init();
		if (!mpcContent->GetMoveMembers()->FindMove(bUp, &sMove))
		{
			printf("%s: no class\n", bUp ? "Pull Members Up" : "Push Members Down");
		}
		else if (!szSpec || !sMove.bMovable)
		{
			printf("%s", mpcContent->GetMoveMembers()->PrintMove(&sMove, &szPrinted));
		}
		else
		{
			szProblem.Init();
			if (!mpcContent->GetMoveMembers()->ParseSpec(&sMove, szSpec + 1, &szProblem))
			{
				printf("Move members: %s\n", szProblem.Text());
			}
			else
			{
				aszConflicts.Init();
				mpcContent->GetMoveMembers()->FindConflicts(&sMove, &aszConflicts);
				for (uiConflict = 0; uiConflict < aszConflicts.NumElements(); uiConflict++)
				{
					printf("Conflict: %s\n", aszConflicts.GetText(uiConflict));
				}
				if ((aszConflicts.NumElements() == 0) || bAnyway)
				{
					printf("Move members: %s\n", mpcContent->GetMoveMembers()->Move(&sMove) ? "moved" : "nothing moved");
					if (gbIDEScriptRenameSaves)
					{
						mpcContent->GetDocuments()->SaveAllFiles();
					}
				}
				else
				{
					printf("Move members: not moved\n");
				}
				aszConflicts.Kill();
			}
			szProblem.Kill();
		}
		szPrinted.Kill();
		sMove.Kill();
	}
	else if ((strcmp(szStep, "movablefunction") == 0) || (strncmp(szStep, "movefunction:", 13) == 0))
	{
		//What Move to File found for the function or variable at the caret (movablefunction); or it moved to a
		//header ("movefunction:Gauge.h"), if it can go there.
		SIDEFunctionMove	sMove;
		CChars				szPrinted;
		CChars				szProblem;
		CChars				szHeader;
		CChars				szSource;

		sMove.Init();
		szPrinted.Init();
		if (!mpcContent->GetMoveClass()->FindFunctionMove(&sMove))
		{
			printf("Move to File: no function\n");
		}
		else if ((strcmp(szStep, "movablefunction") == 0) || !sMove.bMovable)
		{
			printf("%s", mpcContent->GetMoveClass()->PrintFunctionMove(&sMove, &szPrinted));
		}
		else
		{
			szProblem.Init();
			szHeader.Init();
			szSource.Init();
			if (mpcContent->GetMoveClass()->FindFunctionProblem(&sMove, &szStep[13], &szHeader, &szSource, &szProblem))
			{
				printf("Move to File: %s\n", szProblem.Text());
			}
			else
			{
				printf("Move to File: %s\n", mpcContent->GetMoveClass()->MoveFunction(&sMove, szHeader.Text(), szSource.Text()) ? "moved" : "not moved");
				if (gbIDEScriptRenameSaves)
				{
					mpcContent->GetDocuments()->SaveAllFiles();
				}
			}
			szSource.Kill();
			szHeader.Kill();
			szProblem.Kill();
		}
		szPrinted.Kill();
		sMove.Kill();
	}
	else if ((strncmp(szStep, "extractsuperclass:", 18) == 0) || (strncmp(szStep, "extractinterface:", 17) == 0) || (strncmp(szStep, "extractclass:", 13) == 0))
	{
		//A class extracted from the class at the caret: "extractsuperclass:CVessel|Fill(int);miLevel|Vent()" (the
		//members, and those only declared in it, pure virtual), "extractinterface:IFillable|Fill(int)",
		//"extractclass:CGauge|mcGauge|miLevel;GetLevel()" (the field too).  What stands in the way is printed and
		//nothing done; with ":anyway" after the step's name it is done all the same.
		SIDEMembersMove	sMove;
		CArrayChars		aszParts;
		CArrayChars		aszConflicts;
		CChars			szSpec;
		CChars			szProblem;
		const char*		szField;
		const char*		szMembers;
		const char*		szAbstract;
		size			uiConflict;
		int				iKind;
		bool			bAnyway;

		iKind = (szStep[7] == 's') ? IDE_EXTRACT_SUPERCLASS : ((szStep[7] == 'i') ? IDE_EXTRACT_INTERFACE : IDE_EXTRACT_DELEGATE);
		bAnyway = (strstr(szStep, ":anyway:") != NULL);
		szSpec.Init(bAnyway ? strstr(szStep, ":anyway:") + 8 : strchr(szStep, ':') + 1);
		aszParts.Init();
		szSpec.Split(&aszParts, '|');
		szField = ((iKind == IDE_EXTRACT_DELEGATE) && (aszParts.NumElements() > 1)) ? aszParts.GetText(1) : "";
		szMembers = (aszParts.NumElements() > ((iKind == IDE_EXTRACT_DELEGATE) ? (size)2 : (size)1)) ? aszParts.GetText((iKind == IDE_EXTRACT_DELEGATE) ? 2 : 1) : "";
		szAbstract = ((iKind == IDE_EXTRACT_SUPERCLASS) && (aszParts.NumElements() > 2)) ? aszParts.GetText(2) : "";
		sMove.Init();
		szProblem.Init();
		if (!mpcContent->GetExtractClass()->FindExtraction(&sMove))
		{
			printf("Extract Class: no class\n");
		}
		else if (!sMove.bMovable)
		{
			printf("Extract Class: can't be: %s\n", sMove.szWhyNot.Text());
		}
		else if (!mpcContent->GetExtractClass()->ParseMembers(&sMove, szMembers, szAbstract, &szProblem) ||
				 mpcContent->GetExtractClass()->FindProblem(&sMove, iKind, aszParts.GetText(0), szField, &szProblem))
		{
			printf("Extract Class: %s\n", szProblem.Text());
		}
		else
		{
			aszConflicts.Init();
			mpcContent->GetExtractClass()->FindConflicts(&sMove, iKind, aszParts.GetText(0), &aszConflicts);
			for (uiConflict = 0; uiConflict < aszConflicts.NumElements(); uiConflict++)
			{
				printf("Conflict: %s\n", aszConflicts.GetText(uiConflict));
			}
			if ((aszConflicts.NumElements() == 0) || bAnyway)
			{
				printf("Extract Class: %s\n", mpcContent->GetExtractClass()->Extract(&sMove, iKind, aszParts.GetText(0), szField) ? "extracted" : "not extracted");
			}
			else
			{
				printf("Extract Class: not extracted\n");
			}
			aszConflicts.Kill();
		}
		szProblem.Kill();
		sMove.Kill();
		aszParts.Kill();
		szSpec.Kill();
	}
	else if (strcmp(szStep, "removetemplateparameter") == 0)
	{
		//Remove Template Parameter for the parameter at the caret, with what the status bar would say.
		CChars	szPrinted;

		szPrinted.Init();
		mpcContent->GetTemplateParameter()->RemoveParameter(&szPrinted);
		printf("Status: %s\n", szPrinted.Empty() ? "nothing at the caret" : szPrinted.Text());
		if (gbIDEScriptRenameSaves)
		{
			mpcContent->GetDocuments()->SaveAllFiles();
		}
		szPrinted.Kill();
	}
	else if ((strcmp(szStep, "templateparameter") == 0) || (strncmp(szStep, "extracttemplate:", 16) == 0))
	{
		//What Extract Template Parameter found for the type at the caret (templateparameter): the type, its function
		//and whether the calls' arguments say what it is, or its class; or it done with the parameter named
		//("extracttemplate:M"; "extracttemplate:M:CTankTemplate" for a class, with the template's name).
		SIDETemplateExtraction	sExtraction;
		CChars					szPrinted;
		CChars					szParameter;
		const char*				szColon;

		sExtraction.Init();
		szPrinted.Init();
		if (!mpcContent->GetTemplateParameter()->FindExtraction(&sExtraction))
		{
			printf("Extract Template Parameter: no type in a function\n");
		}
		else if (!sExtraction.bPossible)
		{
			printf("Extract Template Parameter: %s can't be: %s\n", sExtraction.szType.Text(), sExtraction.szWhyNot.Text());
		}
		else if (sExtraction.bClass && (strcmp(szStep, "templateparameter") == 0))
		{
			printf("Extract Template Parameter: %s in the class %s, to be %s\n", sExtraction.szType.Text(), sExtraction.szClassKey.Text(), sExtraction.szSuggestedClass.Text());
		}
		else if (sExtraction.bClass)
		{
			szColon = strchr(&szStep[16], ':');
			szParameter.Init();
			szParameter.AppendSubString(szStep, 16, szColon ? (size)(szColon - szStep) : strlen(szStep));
			if (mpcContent->GetTemplateParameter()->GetClassProblem(&sExtraction, szParameter.Text(), szColon ? szColon + 1 : ""))
			{
				printf("Extract Template Parameter: %s\n", mpcContent->GetTemplateParameter()->GetClassProblem(&sExtraction, szParameter.Text(), szColon ? szColon + 1 : ""));
			}
			else
			{
				mpcContent->GetTemplateParameter()->ExtractClass(&sExtraction, szParameter.Text(), szColon + 1, &szPrinted);
				printf("Status: %s\n", szPrinted.Text());
				if (gbIDEScriptRenameSaves)
				{
					mpcContent->GetDocuments()->SaveAllFiles();
				}
			}
			szParameter.Kill();
		}
		else if (strcmp(szStep, "templateparameter") == 0)
		{
			printf("Extract Template Parameter: %s in %s, %s\n", sExtraction.szType.Text(), sExtraction.sSignature.szName.Text(), sExtraction.bDeduced ? "the calls' arguments say it" : "the calls must name it");
		}
		else if (mpcContent->GetTemplateParameter()->GetProblem(&sExtraction, &szStep[16]))
		{
			printf("Extract Template Parameter: %s\n", mpcContent->GetTemplateParameter()->GetProblem(&sExtraction, &szStep[16]));
		}
		else
		{
			mpcContent->GetTemplateParameter()->Extract(&sExtraction, &szStep[16], &szPrinted);
			printf("Status: %s\n", szPrinted.Text());
			if (gbIDEScriptRenameSaves)
			{
				mpcContent->GetDocuments()->SaveAllFiles();
			}
		}
		szPrinted.Kill();
		sExtraction.Kill();
	}
	else if ((strcmp(szStep, "inlinableconstant") == 0) || (strcmp(szStep, "inlineconstant") == 0) || (strcmp(szStep, "inlineconstant:this") == 0))
	{
		//What Inline found for the constant at the caret (inlinableconstant); or it inlined, every use with the
		//constant taken out (inlineconstant) or the use at the caret only (inlineconstant:this).
		SIDEConstantInlining	sInlining;
		CChars					szPrinted;

		sInlining.Init();
		if (!mpcContent->GetInlineVariable()->FindConstantInlining(&sInlining))
		{
			printf("Inline Constant: none at the caret\n");
		}
		else
		{
			szPrinted.Init();
			printf("%s", mpcContent->GetInlineVariable()->PrintConstantInlining(&sInlining, &szPrinted));
			szPrinted.Clear();
			if (strcmp(szStep, "inlinableconstant") != 0)
			{
				mpcContent->GetInlineVariable()->InlineConstant(&sInlining, strcmp(szStep, "inlineconstant:this") == 0, &szPrinted);
				printf("Status: %s\n", szPrinted.Text());
				if (gbIDEScriptRenameSaves)
				{
					mpcContent->GetDocuments()->SaveAllFiles();
				}
			}
			szPrinted.Kill();
		}
		sInlining.Kill();
	}
	else if (strcmp(szStep, "unifynames") == 0)
	{
		//Unify Parameter Names for the function at the caret, with what the status bar would say.
		CChars	szPrinted;

		szPrinted.Init();
		mpcContent->GetChangeSignature()->UnifyNames(&szPrinted);
		printf("Status: %s\n", szPrinted.Text());
		if (gbIDEScriptRenameSaves)
		{
			mpcContent->GetDocuments()->SaveAllFiles();
		}
		szPrinted.Kill();
	}
	else if (strcmp(szStep, "contextactions") == 0)
	{
		//Show Context Actions' refactorings for what is at the caret, as "Context actions: Rename... | Inline...", or
		//"Context actions: none".
		SIDECaretContext	sContext;
		Ptr<CCommand>		pCommand;
		size				uiAction;

		sContext.Init();
		mpcContent->GetContextActions()->FindActions(&sContext);
		printf("Context actions:%s", (sContext.aszCommands.NumElements() == 0) ? " none" : "");
		for (uiAction = 0; uiAction < sContext.aszCommands.NumElements(); uiAction++)
		{
			pCommand = mpcContent->GetCommands()->Find(sContext.aszCommands.GetText(uiAction));
			printf("%s %s", (uiAction > 0) ? " |" : "", pCommand.IsNotNull() ? pCommand->GetCaption() : sContext.aszCommands.GetText(uiAction));
		}
		printf("\n");
		sContext.Kill();
	}
	else if ((strcmp(szStep, "functiontomember") == 0) || (strcmp(szStep, "membertofunction") == 0))
	{
		//The function at the caret made a member function of its first parameter's class (or a member function a
		//function), with what the status bar would say.
		CChars	szPrinted;

		szPrinted.Init();
		mpcContent->GetConvertMember()->Convert(strcmp(szStep, "functiontomember") == 0, &szPrinted);
		printf("Status: %s\n", szPrinted.Empty() ? "nothing at the caret" : szPrinted.Text());
		if (gbIDEScriptRenameSaves)
		{
			mpcContent->GetDocuments()->SaveAllFiles();
		}
		szPrinted.Kill();
	}
	else if ((strncmp(szStep, "makeconst", 9) == 0) || (strcmp(szStep, "makestatic") == 0))
	{
		//The member function at the caret made const (makeconst; "makeconst:a" whatever its bodies do that a const
		//function can't, which is printed) or static (makestatic), with what the status bar would say.
		SIDEQualifierChange	sChange;
		CChars				szPrinted;
		size				uiConflict;
		bool				bStatic;

		bStatic = (strcmp(szStep, "makestatic") == 0);
		sChange.Init();
		szPrinted.Init();
		if (!mpcContent->GetMemberQualifier()->Find(bStatic, &sChange))
		{
			printf("Status: There is no member function at the caret.\n");
		}
		else if (!sChange.bPossible)
		{
			printf("Status: Can't make %s %s: %s.\n", sChange.sSignature.szName.Text(), bStatic ? "static" : "const", sChange.szWhyNot.Text());
		}
		else
		{
			for (uiConflict = 0; uiConflict < sChange.aszConflicts.NumElements(); uiConflict++)
			{
				printf("Conflict: %s\n", sChange.aszConflicts.GetText(uiConflict));
			}
			if ((sChange.aszConflicts.NumElements() == 0) || (strcmp(szStep, "makeconst:a") == 0))
			{
				mpcContent->GetMemberQualifier()->Change(&sChange, &szPrinted);
				printf("Status: %s\n", szPrinted.Text());
				if (gbIDEScriptRenameSaves)
				{
					mpcContent->GetDocuments()->SaveAllFiles();
				}
			}
		}
		szPrinted.Kill();
		sChange.Kill();
	}
	else if ((strcmp(szStep, "templateinterface") == 0) || (strcmp(szStep, "templateinterface:comment") == 0) || (strncmp(szStep, "templateinterface:class:", 24) == 0) ||
			 (strncmp(szStep, "templateinterface:derive:", 25) == 0))
	{
		//What the template the caret is in needs of its parameters (templateinterface); or that written as a comment
		//over it, or as an abstract class with a name.
		SIDETemplateInterface	sInterface;
		CChars					szPrinted;

		sInterface.Init();
		szPrinted.Init();
		if (!mpcContent->GetTemplateInterface()->FindInterface(&sInterface))
		{
			printf("Template Interface: the caret isn't in a template\n");
		}
		else
		{
			printf("%s", mpcContent->GetTemplateInterface()->PrintInterface(&sInterface, &szPrinted));
			if (szStep[17] == ':')
			{
				szPrinted.Clear();
				if (szStep[18] == 'd')
				{
					//templateinterface:derive:<Name>: as a class, the classes it is used with made to derive from it.
					mpcContent->GetTemplateInterface()->Write(&sInterface, IDE_INTERFACE_CLASS, &szStep[25], &szPrinted, true);
				}
				else
				{
					mpcContent->GetTemplateInterface()->Write(&sInterface, (szStep[19] == 'l') ? IDE_INTERFACE_CLASS : IDE_INTERFACE_COMMENT, (szStep[19] == 'l') ? &szStep[24] : "", &szPrinted);
				}
				printf("Status: %s\n", szPrinted.Text());
				if (gbIDEScriptRenameSaves)
				{
					mpcContent->GetDocuments()->SaveAllFiles();
				}
			}
		}
		szPrinted.Kill();
		sInterface.Kill();
	}
	else if (strcmp(szStep, "enumtoclass:nocasts") == 0)
	{
		//Convert Enum to Enum Class with its dialog's tick off: an enum whose values are used as integers is refused.
		CChars	szPrinted;

		szPrinted.Init();
		mpcContent->GetConvertEnum()->ConvertAtCaret(&szPrinted, false);
		printf("Status: %s\n", szPrinted.Text());
		szPrinted.Kill();
	}
	else if ((strcmp(szStep, "convertableenum") == 0) || (strcmp(szStep, "enumtoclass") == 0))
	{
		//What Convert Enum to Enum Class found for the enum at the caret (convertableenum); or it converted, with what
		//the status bar would say.
		SIDEEnumConversion	sConversion;
		CChars				szPrinted;

		sConversion.Init();
		szPrinted.Init();
		if (!mpcContent->GetConvertEnum()->FindConversion(&sConversion))
		{
			printf("Convert Enum: no enum at the caret\n");
		}
		else
		{
			mpcContent->GetConvertEnum()->FindCasts(&sConversion);
			printf("%s", mpcContent->GetConvertEnum()->PrintConversion(&sConversion, &szPrinted));
			if (strcmp(szStep, "enumtoclass") == 0)
			{
				szPrinted.Clear();
				mpcContent->GetConvertEnum()->Convert(&sConversion, &szPrinted);
				printf("Status: %s\n", szPrinted.Text());
				if (gbIDEScriptRenameSaves)
				{
					mpcContent->GetDocuments()->SaveAllFiles();
				}
			}
		}
		szPrinted.Kill();
		sConversion.Kill();
	}
	else if ((strcmp(szStep, "pointertoreference") == 0) || (strcmp(szStep, "referencetopointer") == 0))
	{
		//The parameter or local variable at the caret made a reference (or a pointer), with what the status bar
		//would say: what was changed, or why nothing was.
		CChars	szPrinted;

		szPrinted.Init();
		if (!mpcContent->GetConvertPointer()->Convert(strcmp(szStep, "pointertoreference") == 0, &szPrinted) && szPrinted.Empty())
		{
			szPrinted.Set("nothing at the caret");
		}
		printf("Status: %s\n", szPrinted.Text());
		if (gbIDEScriptRenameSaves)
		{
			mpcContent->GetDocuments()->SaveAllFiles();
		}
		szPrinted.Kill();
	}
	else if ((strcmp(szStep, "macro") == 0) || (strcmp(szStep, "macroconvert") == 0) || (strncmp(szStep, "macroenum:", 10) == 0) || (strncmp(szStep, "macroinline:", 12) == 0))
	{
		//The macro at the caret: its #define, its uses and what Convert Macro would make of it (macro); or it
		//converted (macroconvert), the #defines it stands among made an enum ("macroenum:EName", no name for an
		//enum without one), or it inlined ("macroinline:all" at every use, "macroinline:this" at the caret's).
		SIDEMacro	sMacro;
		CChars		szPrinted;
		size		uiConflict;
		int			iMode;

		sMacro.Init();
		szPrinted.Init();
		if (!mpcContent->GetConvertMacro()->FindMacro(&sMacro))
		{
			printf("Macro: none\n");
		}
		else if (strncmp(szStep, "macroinline:", 12) == 0)
		{
			iMode = (strcmp(&szStep[12], "this") == 0) ? IDE_MACRO_INLINE_THIS : IDE_MACRO_INLINE_ALL;
			if (mpcContent->GetConvertMacro()->GetInlineProblem(&sMacro, iMode))
			{
				printf("Inline Macro: %s\n", mpcContent->GetConvertMacro()->GetInlineProblem(&sMacro, iMode));
			}
			else
			{
				mpcContent->GetConvertMacro()->Inline(&sMacro, iMode, &szPrinted);
				printf("Status: %s\n", szPrinted.Text());
			}
		}
		else
		{
			mpcContent->GetConvertMacro()->FindConversion(&sMacro);
			if (strcmp(szStep, "macro") == 0)
			{
				printf("%s", mpcContent->GetConvertMacro()->PrintMacro(&sMacro, &szPrinted));
			}
			else if (strncmp(szStep, "macroenum:", 10) == 0)
			{
				if (mpcContent->GetConvertMacro()->GetEnumProblem(&sMacro, &szStep[10]))
				{
					printf("Convert Macro: %s\n", mpcContent->GetConvertMacro()->GetEnumProblem(&sMacro, &szStep[10]));
				}
				else
				{
					mpcContent->GetConvertMacro()->ConvertToEnum(&sMacro, &szStep[10], &szPrinted);
					printf("Status: %s\n", szPrinted.Text());
				}
			}
			else if (!sMacro.bPossible)
			{
				printf("Convert Macro: %s can't be: %s\n", sMacro.szName.Text(), sMacro.szWhyNot.Text());
			}
			else
			{
				for (uiConflict = 0; uiConflict < sMacro.aszConflicts.NumElements(); uiConflict++)
				{
					printf("Conflict: %s\n", sMacro.aszConflicts.GetText(uiConflict));
				}
				mpcContent->GetConvertMacro()->Convert(&sMacro, &szPrinted);
				printf("Status: %s\n", szPrinted.Text());
			}
		}
		if (gbIDEScriptRenameSaves)
		{
			mpcContent->GetDocuments()->SaveAllFiles();
		}
		szPrinted.Kill();
		sMacro.Kill();
	}
	else if ((strcmp(szStep, "includes") == 0) || (strcmp(szStep, "optimiseincludes") == 0))
	{
		//What Optimise #includes found for the file in the editor (includes): what becomes of each of its #includes
		//and what it is given; or it done (optimiseincludes), with what the status bar would say.
		SIDEIncludePlan	sPlan;
		CChars			szPrinted;

		szPrinted.Init();
		sPlan.Init();
		if (!mpcContent->GetIncludes()->FindPlan(&sPlan))
		{
			printf("Optimise #includes: no file\n");
		}
		else if (strcmp(szStep, "includes") == 0)
		{
			printf("%s", mpcContent->GetIncludes()->PrintPlan(&sPlan, &szPrinted));
		}
		else
		{
			mpcContent->GetIncludes()->Optimise(&sPlan, &szPrinted);
			printf("Status: %s\n", szPrinted.Text());
			szPrinted.Clear();
			printf("%s", mpcContent->GetIncludes()->PrintPlan(&sPlan, &szPrinted));
		}
		sPlan.Kill();
		if (gbIDEScriptRenameSaves)
		{
			mpcContent->GetDocuments()->SaveAllFiles();
		}
		szPrinted.Kill();
	}
	else if ((strcmp(szStep, "encapsulable") == 0) || (strncmp(szStep, "encapsulate:", 12) == 0))
	{
		//What Encapsulate Field found for the field at the caret (encapsulable): its names and every place it is
		//used; or it encapsulated as letters ask ("encapsulate:gsp": a getter, a setter, protected; i: in the class's
		//own functions too; a: all the same, whatever stands in the way), which is printed.
		SIDEEncapsulation	sEncapsulation;
		CArrayChars			aszConflicts;
		CChars				szPrinted;
		size				uiConflict;

		sEncapsulation.Init();
		szPrinted.Init();
		if (!mpcContent->GetEncapsulateField()->FindEncapsulation(&sEncapsulation))
		{
			printf("Encapsulate Field: no field\n");
		}
		else if ((szStep[11] != ':') || !sEncapsulation.bPossible)
		{
			printf("%s", mpcContent->GetEncapsulateField()->PrintEncapsulation(&sEncapsulation, &szPrinted));
		}
		else
		{
			sEncapsulation.bGetter = (strchr(&szStep[12], 'g') != NULL);
			sEncapsulation.bSetter = (strchr(&szStep[12], 's') != NULL);
			sEncapsulation.bProtect = (strchr(&szStep[12], 'p') != NULL);
			sEncapsulation.bInside = (strchr(&szStep[12], 'i') != NULL);
			if (mpcContent->GetEncapsulateField()->GetProblem(&sEncapsulation))
			{
				printf("Encapsulate Field: %s\n", mpcContent->GetEncapsulateField()->GetProblem(&sEncapsulation));
			}
			else
			{
				aszConflicts.Init();
				mpcContent->GetEncapsulateField()->FindConflicts(&sEncapsulation, &aszConflicts);
				for (uiConflict = 0; uiConflict < aszConflicts.NumElements(); uiConflict++)
				{
					printf("Conflict: %s\n", aszConflicts.GetText(uiConflict));
				}
				if ((aszConflicts.NumElements() == 0) || (strchr(&szStep[12], 'a') != NULL))
				{
					mpcContent->GetEncapsulateField()->Encapsulate(&sEncapsulation);
					if (gbIDEScriptRenameSaves)
					{
						mpcContent->GetDocuments()->SaveAllFiles();
					}
				}
				aszConflicts.Kill();
			}
		}
		szPrinted.Kill();
		sEncapsulation.Kill();
	}
	else if ((strcmp(szStep, "inlinablefunction") == 0) || (strncmp(szStep, "inlinefunction:", 15) == 0))
	{
		//What Inline Function found for the function at the caret (inlinablefunction); or it inlined: at every call
		//and taken out ("inlinefunction:all"), at every call and kept ("keep"), or at the call at the caret
		//("this"), if nothing stands in the way; what does is printed, and "all:anyway" inlines all the same.
		SIDEFunctionInlining	sInlining;
		CArrayChars				aszConflicts;
		CChars					szPrinted;
		size					uiConflict;
		int						iMode;

		sInlining.Init();
		szPrinted.Init();
		if (!mpcContent->GetInlineFunction()->FindInlining(&sInlining))
		{
			printf("Inline Function: no function\n");
		}
		else
		{
			printf("%s", mpcContent->GetInlineFunction()->PrintInlining(&sInlining, &szPrinted));
			if (sInlining.bPossible && (szStep[14] == ':'))
			{
				iMode = (szStep[15] == 'a') ? IDE_INLINE_ALL_AND_DELETE : ((szStep[15] == 'k') ? IDE_INLINE_ALL : IDE_INLINE_THIS);
				aszConflicts.Init();
				mpcContent->GetInlineFunction()->FindConflicts(&sInlining, iMode, &aszConflicts);
				for (uiConflict = 0; uiConflict < aszConflicts.NumElements(); uiConflict++)
				{
					printf("Conflict: %s\n", aszConflicts.GetText(uiConflict));
				}
				if ((aszConflicts.NumElements() == 0) || (strstr(szStep, ":anyway") != NULL))
				{
					mpcContent->GetInlineFunction()->Inline(&sInlining, iMode);
					if (gbIDEScriptRenameSaves)
					{
						mpcContent->GetDocuments()->SaveAllFiles();
					}
				}
				aszConflicts.Kill();
			}
		}
		szPrinted.Kill();
		sInlining.Kill();
	}
	else if ((strcmp(szStep, "extractable") == 0) || (strncmp(szStep, "extract:", 8) == 0) || (strncmp(szStep, "extractpointers:", 16) == 0) || (strncmp(szStep, "extractstatic:", 14) == 0) || (strncmp(szStep, "extractduplicates:", 18) == 0))
	{
		//What Extract Method found for the selection (extractable): the function it would be and each variable's part
		//in it; or the method extracted with a name (extract:<name>), with what it would be given by reference given
		//by pointer (extractpointers:<name>, the dialog's tick), or static (extractstatic:<name>), or with the other
		//places it is written made calls too (extractduplicates:<name>: "Duplicates: line 40 in CMix::Sum, ...").
		SIDEExtraction	sExtraction;
		CChars			szPrinted;

		sExtraction.Init();
		if (!mpcContent->GetExtractMethod()->FindExtraction(&sExtraction))
		{
			printf("Extract Method: nothing is selected\n");
		}
		else
		{
			szPrinted.Init();
			printf("%s", mpcContent->GetExtractMethod()->PrintExtraction(&sExtraction, &szPrinted));
			szPrinted.Kill();
			if (sExtraction.bPossible && strchr(szStep, ':'))
			{
				sExtraction.bPointers = (strncmp(szStep, "extractpointers:", 16) == 0);
				sExtraction.bStatic = (strncmp(szStep, "extractstatic:", 14) == 0);
				CArrayIDEExtractDuplicates	apsDuplicates;
				size						uiDuplicate;

				apsDuplicates.Init();
				if (strncmp(szStep, "extractduplicates:", 18) == 0)
				{
					mpcContent->GetExtractMethod()->FindDuplicates(&sExtraction, &apsDuplicates);
					printf("Duplicates:%s", (apsDuplicates.NumElements() == 0) ? " none" : "");
					for (uiDuplicate = 0; uiDuplicate < apsDuplicates.NumElements(); uiDuplicate++)
					{
						printf("%s line %d in %s%s", (uiDuplicate > 0) ? "," : "", (int)apsDuplicates.GetPtr(uiDuplicate)->iLine + 1, apsDuplicates.GetPtr(uiDuplicate)->sExtraction.szQualifier.Text(),
							   apsDuplicates.GetPtr(uiDuplicate)->sExtraction.sFunction.szOwnName.Text());
					}
					printf("\n");
				}
				szPrinted.Init();
				mpcContent->GetExtractMethod()->Extract(&sExtraction, strchr(szStep, ':') + 1, &szPrinted, &apsDuplicates);
				printf("Status: %s\n", szPrinted.Text());
				szPrinted.Kill();
				mpcContent->GetExtractMethod()->KillDuplicates(&apsDuplicates);
				if (gbIDEScriptRenameSaves)
				{
					mpcContent->GetDocuments()->SaveAllFiles();
				}
			}
		}
		sExtraction.Kill();
	}
	else if ((strcmp(szStep, "typedefable") == 0) || (strncmp(szStep, "typedef:", 8) == 0) || (strncmp(szStep, "typedefone:", 11) == 0) || (strncmp(szStep, "typedeffiles:", 13) == 0))
	{
		//What Introduce Typedef found for the selection (typedefable); or the typedef introduced with a name, for
		//every place the type is written (typedef:<name>) or the selected one (typedefone:<name>); or for every place
		//in the file and in the files that #include it, which are printed (typedeffiles:<name>).
		SIDETypedef	sTypedef;
		CChars		szPrinted;

		sTypedef.Init();
		if (!mpcContent->GetIntroduceTypedef()->FindTypedef(&sTypedef))
		{
			printf("Introduce Typedef: nothing is selected\n");
		}
		else
		{
			szPrinted.Init();
			printf("%s", mpcContent->GetIntroduceTypedef()->PrintTypedef(&sTypedef, &szPrinted));
			szPrinted.Kill();
			if (sTypedef.bPossible && (szStep[7] == ':'))
			{
				mpcContent->GetIntroduceTypedef()->Introduce(&sTypedef, &szStep[8], true);
			}
			else if (sTypedef.bPossible && (szStep[7] == 'o'))
			{
				mpcContent->GetIntroduceTypedef()->Introduce(&sTypedef, &szStep[11], false);
			}
			else if (sTypedef.bPossible && (szStep[7] == 'f'))
			{
				mpcContent->GetIntroduceTypedef()->FindIncluders(&sTypedef);
				szPrinted.Init();
				printf("%s", mpcContent->GetIntroduceTypedef()->PrintIncluders(&sTypedef, &szPrinted));
				szPrinted.Kill();
				mpcContent->GetIntroduceTypedef()->Introduce(&sTypedef, &szStep[13], true, true);
			}
			if (gbIDEScriptRenameSaves && (szStep[7] != 'a'))
			{
				mpcContent->GetDocuments()->SaveAllFiles();
			}
		}
		sTypedef.Kill();
	}
	else if ((strcmp(szStep, "inlinable") == 0) || (strcmp(szStep, "inlinevariable") == 0) || (strcmp(szStep, "inlinevariable:anyway") == 0))
	{
		//What Inline Variable found for the variable at the caret (inlinable); or it inlined, if nothing stands in
		//the way (what does is printed, and ":anyway" inlines all the same, as Continue does).
		SIDEInlining	sInlining;
		CChars			szPrinted;
		size			uiConflict;

		sInlining.Init();
		szPrinted.Init();
		if (!mpcContent->GetInlineVariable()->FindInlining(&sInlining))
		{
			printf("Inline Variable: no variable\n");
		}
		else
		{
			printf("%s", mpcContent->GetInlineVariable()->PrintInlining(&sInlining, &szPrinted));
			for (uiConflict = 0; uiConflict < sInlining.aszConflicts.NumElements(); uiConflict++)
			{
				printf("Conflict: %s\n", sInlining.aszConflicts.GetText(uiConflict));
			}
			if (sInlining.bPossible && (strcmp(szStep, "inlinable") != 0) && ((sInlining.aszConflicts.NumElements() == 0) || (strcmp(szStep, "inlinevariable:anyway") == 0)))
			{
				mpcContent->GetInlineVariable()->Inline(&sInlining);
				if (gbIDEScriptRenameSaves)
				{
					mpcContent->GetDocuments()->SaveAllFiles();
				}
			}
		}
		szPrinted.Kill();
		sInlining.Kill();
	}
	else if ((strcmp(szStep, "movablenamespace") == 0) || (strncmp(szStep, "movetonamespace:", 16) == 0) || (strncmp(szStep, "movetonamespaceusings:", 22) == 0) ||
			 (strncmp(szStep, "movetonamespacealone:", 21) == 0))
	{
		//What Move to Namespace finds at the caret (movablenamespace), or it moved to a namespace ("movetonamespace:A::B",
		//"movetonamespace:" for the global one; movetonamespaceusings: with using-declarations), with the functions
		//that take it as the dialog has them, ticked, or without them (movetonamespacealone:).
		SIDENamespaceMove	sMove;
		CChars				szPrinted;
		CChars				szStatus;

		sMove.Init();
		szPrinted.Init();
		szStatus.Init();
		if (!mpcContent->GetMoveNamespace()->FindMove(&sMove))
		{
			printf("Move to Namespace: nothing\n");
		}
		else
		{
			printf("%s", mpcContent->GetMoveNamespace()->PrintMove(&sMove, &szPrinted));
			if (sMove.bMovable && (strcmp(szStep, "movablenamespace") != 0))
			{
				if (strncmp(szStep, "movetonamespacealone:", 21) != 0)
				{
					mpcContent->GetMoveNamespace()->TakeAllWith(&sMove);
				}
				mpcContent->GetMoveNamespace()->Move(&sMove, strchr(szStep, ':') + 1, strncmp(szStep, "movetonamespaceusings:", 22) == 0, &szStatus);
				printf("Move to Namespace status: %s\n", szStatus.Text());
				if (gbIDEScriptRenameSaves)
				{
					mpcContent->GetDocuments()->SaveAllFiles();
				}
			}
		}
		mpcContent->GetMoveNamespace()->KillUnits();
		szStatus.Kill();
		szPrinted.Kill();
		sMove.Kill();
	}
	else if (strncmp(szStep, "copyclass:", 10) == 0)
	{
		//The class at the caret copied under a name ("copyclass:CDrum"), if it can be.
		SIDEClassMove	sMove;
		CChars			szProblem;
		CChars			szStem;

		sMove.Init();
		szProblem.Init();
		szStem.Init();
		if (!mpcContent->GetMoveClass()->FindMove(&sMove, true))
		{
			printf("Copy Class: no class\n");
		}
		else if (!sMove.bMovable)
		{
			printf("Copy Class: can't be copied: %s\n", sMove.szWhyNot.Text());
		}
		else if (mpcContent->GetMoveClass()->FindCopyProblem(&sMove, &szStep[10], &szStem, &szProblem))
		{
			printf("Copy Class: %s\n", szProblem.Text());
		}
		else
		{
			printf("Copy Class: %s\n", mpcContent->GetMoveClass()->Move(&sMove, szStem.Text(), NULL, &szStep[10]) ? "copied" : "not copied");
		}
		szStem.Kill();
		szProblem.Kill();
		sMove.Kill();
	}
	else if ((strcmp(szStep, "movableclass") == 0) || (strncmp(szStep, "moveclass:", 10) == 0))
	{
		//What Move Class to Its Own Files found for the class at the caret (movableclass); or the class moved to
		//files of a name ("moveclass:Drum"; "moveclass:" for the name suggested), if they can have it.
		SIDEClassMove	sMove;
		CChars			szPrinted;
		CChars			szProblem;
		const char*		szStem;

		sMove.Init();
		szPrinted.Init();
		if (!mpcContent->GetMoveClass()->FindMove(&sMove))
		{
			printf("Move Class: no class\n");
		}
		else if ((strcmp(szStep, "movableclass") == 0) || !sMove.bMovable)
		{
			printf("%s", mpcContent->GetMoveClass()->PrintMove(&sMove, &szPrinted));
		}
		else
		{
			szStem = (szStep[10] != '\0') ? &szStep[10] : sMove.szStem.Text();
			szProblem.Init();
			if (mpcContent->GetMoveClass()->FindProblem(&sMove, szStem, &szProblem))
			{
				printf("Move Class: %s\n", szProblem.Text());
			}
			else
			{
				printf("Move Class: %s\n", mpcContent->GetMoveClass()->Move(&sMove, szStem) ? "moved" : "not moved");
			}
			szProblem.Kill();
		}
		szPrinted.Kill();
		sMove.Kill();
	}
	else if (strcmp(szStep, "printlabel") == 0)
	{
		//The label the compiler gives the function declared at the caret, for the build configuration's processor:
		//"Label: _CBrush__Mix", or "Label: none".
		CChars	szLabel;

		szLabel.Init();
		printf("Label: %s\n", mpcContent->GetChangeSignature()->AppendCaretLabel(&szLabel) ? szLabel.Text() : "none");
		szLabel.Kill();
	}
	else if ((strcmp(szStep, "changeable") == 0) || (strncmp(szStep, "changesignature:", 16) == 0) || (strncmp(szStep, "changesignatureanyway:", 22) == 0))
	{
		//What Change Signature found for the function at the caret (changeable); or its signature changed to a list
		//(CIDEChangeSignature::ParseChange: "1;0=iFirst;+int|iNew|5|;return=int;name=Start"), if nothing stands in the way
		//(changesignature:<list>) or whatever does (changesignatureanyway:<list>): what stands in the way is printed,
		//each as "Conflict: ...".  What is edited is saved if renamesearch's s is given.
		SIDESignature			sSignature;
		SIDESignatureChange		sChange;
		CArrayChars				aszConflicts;
		CChars					szPrinted;
		CChars					szProblem;
		const char*				szSpec;
		size					uiConflict;
		bool					bAnyway;

		bAnyway = (strncmp(szStep, "changesignatureanyway:", 22) == 0);
		szSpec = bAnyway ? &szStep[22] : ((szStep[15] == ':') ? &szStep[16] : NULL);
		sSignature.Init();
		if (!mpcContent->GetChangeSignature()->FindSignature(&sSignature))
		{
			printf("Change Signature: nothing at the caret\n");
		}
		else
		{
			szPrinted.Init();
			printf("%s", mpcContent->GetChangeSignature()->PrintSignature(&sSignature, &szPrinted));
			szPrinted.Kill();
			if (sSignature.bChangeable && szSpec)
			{
				sChange.Init();
				szProblem.Init();
				aszConflicts.Init();
				if (!mpcContent->GetChangeSignature()->ParseChange(&sSignature, szSpec, &sChange, &szProblem))
				{
					printf("Change Signature: %s\n", szProblem.Text());
				}
				else
				{
					szPrinted.Init();
					mpcContent->GetChangeSignature()->AppendNewSignature(&sSignature, &sChange, &szPrinted);
					printf("New signature: %s\n", szPrinted.Text());
					szPrinted.Kill();
					mpcContent->GetChangeSignature()->FindConflicts(&sSignature, &sChange, &aszConflicts);
					for (uiConflict = 0; uiConflict < aszConflicts.NumElements(); uiConflict++)
					{
						printf("Conflict: %s\n", aszConflicts.GetText(uiConflict));
					}
					if ((aszConflicts.NumElements() == 0) || bAnyway)
					{
						mpcContent->GetChangeSignature()->Change(&sSignature, &sChange);
						if (gbIDEScriptRenameSaves)
						{
							mpcContent->GetDocuments()->SaveAllFiles();
						}
					}
					else
					{
						printf("Change Signature: not changed\n");
					}
				}
				aszConflicts.Kill();
				szProblem.Kill();
				sChange.Kill();
			}
		}
		sSignature.Kill();
	}
	else if ((strcmp(szStep, "introducecandidates") == 0) || (strncmp(szStep, "introducechoose:", 16) == 0))
	{
		//With nothing selected, the expressions at the caret that Introduce Variable offers, innermost first, as
		//"Expressions: a | a + b | f(a + b)" (introducecandidates); or one of them chosen, from 0, which selects it
		//(introducechoose:<n>).
		CArrayChars	aszCandidates;
		size		uiCandidates;
		size		uiCandidate;

		aszCandidates.Init();
		uiCandidates = mpcContent->GetIntroduceVariable()->FindCandidates(&aszCandidates);
		if (szStep[15] == ':')
		{
			mpcContent->GetIntroduceVariable()->ChooseCandidate((size)atoi(&szStep[16]));
		}
		else
		{
			printf("Expressions:");
			for (uiCandidate = 0; uiCandidate < uiCandidates; uiCandidate++)
			{
				printf("%s %s", (uiCandidate > 0) ? " |" : "", aszCandidates.GetText(uiCandidate));
			}
			printf("\n");
		}
		aszCandidates.Kill();
	}
	else if ((strncmp(szStep, "introducefield:", 15) == 0) || (strncmp(szStep, "introducefieldinit:", 19) == 0) || (strncmp(szStep, "introduceconstant:", 18) == 0) || (strncmp(szStep, "introduceconstantfile:", 22) == 0) || (strncmp(szStep, "introduceparameter:", 19) == 0) || (strncmp(szStep, "introduceparameterkeep:", 23) == 0) || (strcmp(szStep, "introduciblekinds") == 0))
	{
		//The selection introduced as a field, a constant or a parameter with a name, for every occurrence of it
		//("introducefield:miCount"; introducefieldinit: assigned in the class's Init; introduceparameterkeep: no parameter removed; no name: the one suggested; introduceconstantfile: for every occurrence in the
		//file, with how many the function and the file have); or what each kind would be called and why it
		//can't be one (introduciblekinds).
		SIDEIntroduction	sIntroduction;
		CChars				szName;
		const char*			szGiven;
		const char*			szProblem;
		int					iKind;
		static const char*	aszKinds[] = { "Variable", "Field", "Constant", "Parameter" };

		sIntroduction.Init();
		if (!mpcContent->GetIntroduceVariable()->FindIntroduction(&sIntroduction))
		{
			printf("Introduce: nothing is selected\n");
		}
		else if (!sIntroduction.bPossible)
		{
			printf("Introduce: can't be: %s\n", sIntroduction.szWhyNot.Text());
		}
		else if (strcmp(szStep, "introduciblekinds") == 0)
		{
			for (iKind = IDE_INTRODUCE_FIELD; iKind <= IDE_INTRODUCE_PARAMETER; iKind++)
			{
				szName.Init();
				mpcContent->GetIntroduceVariable()->AppendSuggestedName(&sIntroduction, iKind, &szName);
				szProblem = mpcContent->GetIntroduceVariable()->GetKindProblem(&sIntroduction, iKind);
				printf("Introduce %s: %s%s%s\n", aszKinds[iKind], szName.Text(), szProblem ? ", can't be: " : "", szProblem ? szProblem : "");
				szName.Kill();
			}
		}
		else
		{
			iKind = (szStep[9] == 'f') ? IDE_INTRODUCE_FIELD : ((szStep[9] == 'c') ? IDE_INTRODUCE_CONSTANT : IDE_INTRODUCE_PARAMETER);
			szGiven = strchr(szStep, ':') + 1;
			sIntroduction.bInInit = (strncmp(szStep, "introducefieldinit:", 19) == 0);
			sIntroduction.bRemoveParameters = (strncmp(szStep, "introduceparameterkeep:", 23) != 0);
			if (strncmp(szStep, "introduceconstantfile:", 22) == 0)
			{
				sIntroduction.bWholeFile = true;
				printf("Introduce Constant: %d in the function, %d in the file\n", (int)sIntroduction.asOccurrences.NumElements(), (int)sIntroduction.asFileOccurrences.NumElements());
			}
			szName.Init(szGiven);
			if (szName.Empty())
			{
				mpcContent->GetIntroduceVariable()->AppendSuggestedName(&sIntroduction, iKind, &szName);
			}
			mpcContent->GetIntroduceVariable()->Introduce(&sIntroduction, szName.Text(), true, NULL, iKind);
			szName.Kill();
			if (gbIDEScriptRenameSaves)
			{
				mpcContent->GetDocuments()->SaveAllFiles();
			}
		}
		sIntroduction.Kill();
	}
	else if ((strcmp(szStep, "introducible") == 0) || (strncmp(szStep, "introduce:", 10) == 0) || (strncmp(szStep, "introduceone:", 13) == 0))
	{
		//What Introduce Variable would do for the selection (introducible); or the variable introduced with a name, for
		//every occurrence of the expression (introduce:<name>) or the selected one (introduceone:<name>).  What is
		//edited is saved if renamesearch's s is given.
		SIDEIntroduction	sIntroduction;
		CChars				szPrinted;

		sIntroduction.Init();
		if (!mpcContent->GetIntroduceVariable()->FindIntroduction(&sIntroduction))
		{
			printf("Introduce Variable: nothing is selected\n");
		}
		else
		{
			szPrinted.Init();
			printf("%s", mpcContent->GetIntroduceVariable()->PrintIntroduction(&sIntroduction, &szPrinted));
			szPrinted.Kill();
			if (sIntroduction.bPossible && (szStep[9] == ':'))
			{
				mpcContent->GetIntroduceVariable()->Introduce(&sIntroduction, &szStep[10], true);
			}
			else if (sIntroduction.bPossible && (szStep[9] == 'o'))
			{
				mpcContent->GetIntroduceVariable()->Introduce(&sIntroduction, &szStep[13], false);
			}
			if (gbIDEScriptRenameSaves && (szStep[9] != 'b'))
			{
				mpcContent->GetDocuments()->SaveAllFiles();
			}
		}
		sIntroduction.Kill();
	}
	else if (strncmp(szStep, "safedeletesearch:", 17) == 0)
	{
		//safedeletesearch:<c|-><t|->: Safe Delete's searches in comments and strings, and for text occurrences.
		mpcContent->GetSafeDelete()->SetSearches(szStep[17] == 'c', (szStep[17] != '\0') && (szStep[18] == 't'));
	}
	else if ((strcmp(szStep, "safedeletable") == 0) || (strcmp(szStep, "safedelete") == 0) || (strcmp(szStep, "safedelete:anyway") == 0))
	{
		//What Safe Delete would take out for what is at the caret and what would be left using it (safedeletable); or
		//it deleted if nothing uses it (safedelete), or whatever uses it (safedelete:anyway).  What is edited is saved
		//if renamesearch's s is given.
		SIDESafeDeletion	sDeletion;
		CChars				szPrinted;
		bool				bOnlyFind;
		bool				bAnyway;

		bOnlyFind = (strcmp(szStep, "safedeletable") == 0);
		bAnyway = (strcmp(szStep, "safedelete:anyway") == 0);
		sDeletion.Init();
		if (!mpcContent->GetSafeDelete()->FindDeletion(&sDeletion))
		{
			printf("Safe Delete: nothing at the caret\n");
		}
		else
		{
			szPrinted.Init();
			printf("%s", mpcContent->GetSafeDelete()->PrintDeletion(&sDeletion, &szPrinted));
			szPrinted.Kill();
			if (sDeletion.bDeletable && !bOnlyFind && ((sDeletion.NumUsages() == 0) || bAnyway))
			{
				mpcContent->GetSafeDelete()->Delete(&sDeletion);
				if (gbIDEScriptRenameSaves)
				{
					mpcContent->GetDocuments()->SaveAllFiles();
				}
			}
			else if (sDeletion.bDeletable && !bOnlyFind)
			{
				printf("Safe Delete: not deleted, it is used\n");
			}
		}
		sDeletion.Kill();
	}
	else if ((strcmp(szStep, "renamable") == 0) || (strncmp(szStep, "rename:", 7) == 0))
	{
		//What Rename would rename at the caret, or renames it.
		SIDERenameTarget	sTarget;

		sTarget.Init();
		if (!mpcContent->GetRename()->FindRenameTarget(&sTarget))
		{
			printf("Rename: nothing at the caret\n");
		}
		else if (!sTarget.bRenamable)
		{
			printf("Rename: %s [%s] can't be renamed: %s\n", sTarget.szName.Text(), sTarget.szKey.Text(), sTarget.szWhyNot.Text());
		}
		else if (szStep[6] == ':')
		{
			mpcContent->GetRename()->RenameClass(&sTarget, &szStep[7], gbIDEScriptClassFiles);
			if (gbIDEScriptRenameSaves)
			{
				mpcContent->GetDocuments()->SaveAllFiles();
			}
			printf("Rename: %s [%s] to %s\n", sTarget.szName.Text(), sTarget.szKey.Text(), &szStep[7]);
		}
		else
		{
			printf("Rename: %s [%s] at %d places, %d overrides\n", sTarget.szName.Text(), sTarget.szKey.Text(), (int)sTarget.asLocations.NumElements(), (int)sTarget.uiOverrides);
			if (sTarget.uiFamily > 0)
			{
				printf("Rename family: %s in %s\n", sTarget.szFamily.Text(), sTarget.szFamilyWhere.Text());
			}
		}
		sTarget.Kill();
	}
	else
	{
		RunUsagesStep(szStep);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One of HCP65_IDE_EDIT's steps that RunEditStep doesn't take: Find Usages,
// Find Duplicates and the find tabs.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::RunUsagesStep(const char* szStep)
{
	Ptr<CMenuContainer>		pMenu;
	size					i;

	if ((strcmp(szStep, "usages") == 0) || (strcmp(szStep, "references") == 0) || (strcmp(szStep, "printusages") == 0))
	{
		//Alt+F7 (or Shift+F12, with the declarations), the Find Usages tree printed, each node indented by its depth, in
		//the order the tree shows them; printusages prints the tree as it is.
		Ptr<CTreeContainer>	pTree;
		int32				iNode;
		int32				iDepth;
		CChars				szNode;

		if (szStep[0] != 'p')
		{
			mpcContent->GetUsages()->FindUsages(szStep[0] == 'r');
		}
		pTree = mpcContent->GetUsages()->GetUsagesTree();
		for (iNode = 0; iNode < pTree->NumNodes(); iNode++)
		{
			szNode.Init();
			pTree->GetNodeText(iNode, &szNode);
			for (iDepth = pTree->GetNodeDepth(iNode); iDepth > 0; iDepth--)
			{
				printf("  ");
			}
			printf("%s\n", szNode.Text());
			szNode.Kill();
		}
	}
	else if (strcmp(szStep, "usagepreview") == 0)
	{
		//What the Find Usages tool window's preview shows.
		PrintPanePreview(mpcContent->GetUsages()->GetResultsPane());
	}
	else if (strncmp(szStep, "usagepreview:", 13) == 0)
	{
		//usagepreview:on or :off, as the tool window's Preview: the preview shown beside the tree or not.
		mpcContent->GetUsages()->GetResultsPane()->SetPreviewShown(strcmp(&szStep[13], "on") == 0);
	}
	else if (strncmp(szStep, "usagesingleclick:", 17) == 0)
	{
		//usagesingleclick:on or :off, as the tool window's Navigate with Single Click.
		mpcContent->GetUsages()->GetResultsPane()->SetNavigateOnSelect(strcmp(&szStep[17], "on") == 0);
	}
	else if (strncmp(szStep, "usagescope:", 11) == 0)
	{
		//usagescope:<scope>[:d]: Find Usages' settings' scope, as the script numbers them (GetScriptScope), with the
		//declarations if :d follows; its directory is HCP65_IDE_FIND_DIRECTORY.
		mpcContent->GetUsages()->SetScopeSettings(GetScriptScope(&szStep[11]), getenv("HCP65_IDE_FIND_DIRECTORY"), strstr(&szStep[11], ":d") != NULL);
	}
	else if ((strcmp(szStep, "duplicates") == 0) || (strcmp(szStep, "printduplicates") == 0))
	{
		//Find Duplicates of the active editor's selection, or of the function its caret is in, with its settings
		//(searched to the end at once), and the Duplicates tree printed as "usages" prints Find Usages'; printduplicates
		//prints the tree as it is.
		Ptr<CTreeContainer>	pTree;
		int32				iNode;
		int32				iDepth;
		CChars				szNode;

		if (szStep[0] == 'd')
		{
			if (mpcContent->GetDuplicates()->TakeWhat())
			{
				mpcContent->GetDuplicates()->Start(false, true);
			}
		}
		pTree = mpcContent->GetDuplicates()->GetTree();
		for (iNode = 0; iNode < pTree->NumNodes(); iNode++)
		{
			szNode.Init();
			pTree->GetNodeText(iNode, &szNode);
			for (iDepth = pTree->GetNodeDepth(iNode); iDepth > 0; iDepth--)
			{
				printf("  ");
			}
			printf("%s\n", szNode.Text());
			szNode.Kill();
		}
	}
	else if (strncmp(szStep, "duplicatescope:", 15) == 0)
	{
		//duplicatescope:<scope>[:l]: Find Duplicates' scope, as the script numbers them (GetScriptScope), with literals
		//that may differ if :l follows; its directory is HCP65_IDE_FIND_DIRECTORY.
		mpcContent->GetDuplicates()->SetSettings(GetScriptScope(&szStep[15]), getenv("HCP65_IDE_FIND_DIRECTORY"), strstr(&szStep[15], ":l") != NULL);
	}
	else if (strncmp(szStep, "duplicatesize:", 14) == 0)
	{
		//duplicatesize:<statements>:<tokens>: the smallest run of a function's statements Find Duplicates lists.
		mpcContent->GetDuplicates()->SetMinimums((size)atoi(&szStep[14]), strchr(&szStep[14], ':') ? (size)atoi(strchr(&szStep[14], ':') + 1) : 1);
	}
	else if (strcmp(szStep, "printduplicatesettings") == 0)
	{
		//Find Duplicates' settings, as the Settings page and the dialog leave them.
		printf("Duplicates settings: %s, literals %s, at least %d statements and %d tokens\n", CIDEScope::GetScopeName(mpcContent->GetDuplicates()->GetScope()),
			   mpcContent->GetDuplicates()->IsLiteralsFree() ? "may differ" : "the same", (int)mpcContent->GetDuplicates()->GetMinimumStatements(), (int)mpcContent->GetDuplicates()->GetMinimumTokens());
	}
	else if (strcmp(szStep, "duplicateopen") == 0)
	{
		//The Duplicates tree's first place opened, as a click opens it.
		mpcContent->GetDuplicates()->GetResultsPane()->OpenResult(mpcContent->GetDuplicates()->GetResultsPane()->FindResultNode(0), true);
	}
	else if (strcmp(szStep, "usagesonly") == 0)
	{
		//Alt+F7 itself: Find Usages with its settings (the usages step never has the declarations).
		mpcContent->GetCommands()->Run("Navigate.FindUsages");
	}
	else if (strcmp(szStep, "usagescopemenu") == 0)
	{
		//The toolbar's Scope menu's items, after it was opened (usagetool:Scope).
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
	else if (strncmp(szStep, "usagescopemenu:", 15) == 0)
	{
		//usagescopemenu:<n>: that item of the Scope menu clicked, from 0.
		Ptr<CMenuContainer>	pMenu;

		pMenu = mpcContent->GetUsages()->GetScopeMenu();
		if (pMenu.IsNotNull() && ((size)atoi(&szStep[15]) < pMenu->NumItems()))
		{
			mpcContent->GetUsages()->ScopeMenuClicked(&pMenu->GetItem((size)atoi(&szStep[15])));
		}
	}
	else if (strcmp(szStep, "usagetabs") == 0)
	{
		//The Find Usages tool window's tabs, the chosen one after a '>': "Usage tabs: * IsParentheses, >SetExpression".
		Ptr<CTabbedContainer>	pTabs;

		pTabs = mpcContent->GetUsages()->GetTabs();
		printf("Usage tabs:");
		for (i = 0; i < pTabs->NumTabs(); i++)
		{
			printf("%s %s%s", (i > 0) ? "," : "", (pTabs->GetTab(i) == pTabs->GetSelected()) ? ">" : "", pTabs->GetTab(i)->GetText());
		}
		printf("\n");
	}
	else if (strcmp(szStep, "findtabs") == 0)
	{
		//The Find tool window's tabs, the chosen one after a '>': "Find tabs: * Draw, >Area".
		Ptr<CTabbedContainer>	pTabs;

		pTabs = mpcContent->GetFindInFiles()->GetTabs()->GetTabs();
		printf("Find tabs:");
		for (i = 0; i < pTabs->NumTabs(); i++)
		{
			printf("%s %s%s", (i > 0) ? "," : "", (pTabs->GetTab(i) == pTabs->GetSelected()) ? ">" : "", pTabs->GetTab(i)->GetText());
		}
		printf("\n");
	}
	else if (strncmp(szStep, "findtab:", 8) == 0)
	{
		//findtab:<name>: the tab of the Find tool window with that name chosen.
		Ptr<CTabbedContainer>	pTabs;

		pTabs = mpcContent->GetFindInFiles()->GetTabs()->GetTabs();
		for (i = 0; i < pTabs->NumTabs(); i++)
		{
			if (strcmp(pTabs->GetTab(i)->GetText(), &szStep[8]) == 0)
			{
				pTabs->Select(pTabs->GetTab(i));
			}
		}
	}
	else if (strncmp(szStep, "usagetab:", 9) == 0)
	{
		//usagetab:<name>: the tab of the Find Usages tool window with that name chosen.
		Ptr<CTabbedContainer>	pTabs;

		pTabs = mpcContent->GetUsages()->GetTabs();
		for (i = 0; i < pTabs->NumTabs(); i++)
		{
			if (strcmp(pTabs->GetTab(i)->GetText(), &szStep[9]) == 0)
			{
				pTabs->Select(i);
				break;
			}
		}
	}
	else if (strncmp(szStep, "usageclosetab:", 14) == 0)
	{
		//usageclosetab:<name>: that tab's cross pressed.
		Ptr<CTabbedContainer>	pTabs;

		pTabs = mpcContent->GetUsages()->GetTabs();
		for (i = 0; i < pTabs->NumTabs(); i++)
		{
			if (strcmp(pTabs->GetTab(i)->GetText(), &szStep[14]) == 0)
			{
				pTabs->TabClosePressed(pTabs->GetTab(i));
				break;
			}
		}
	}
	else if (strcmp(szStep, "usagetoolbar") == 0)
	{
		//The Find Usages tool window's toolbar.
		PrintPaneToolbar(mpcContent->GetUsages()->GetResultsPane());
	}
	else if (strncmp(szStep, "usagetool:", 10) == 0)
	{
		//usagetool:<caption>: that button of the Find Usages tool window's toolbar clicked.
		ClickPaneTool(mpcContent->GetUsages()->GetResultsPane(), &szStep[10]);
	}
	else if (strcmp(szStep, "usageparts") == 0)
	{
		//The Find Usages tree's rows with their parts marked: {d:...} dim, {m:...} the text found.
		PrintTreeParts(mpcContent->GetUsages()->GetUsagesTree());
	}
	else if (strncmp(szStep, "usagegroups:", 12) == 0)
	{
		//Find Usages' groups, as its check boxes set them: t by usage type, p by project, c by class; none is files.
		uint8	uiGrouping;

		uiGrouping = 0;
		uiGrouping |= (strchr(&szStep[12], 't') != NULL) ? IDE_USAGES_BY_TYPE : 0;
		uiGrouping |= (strchr(&szStep[12], 'p') != NULL) ? IDE_USAGES_BY_PROJECT : 0;
		uiGrouping |= (strchr(&szStep[12], 'c') != NULL) ? IDE_USAGES_BY_CLASS : 0;
		mpcContent->GetUsages()->SetGrouping(uiGrouping);
	}
	else if (strncmp(szStep, "focus:", 6) == 0)
	{
		//The keys given to the Build or Indexing output, Claude's request, Solution Explorer or the active document.
		if (strcmp(&szStep[6], "explorer") == 0)
		{
			mpcContent->GetWindow()->GetFocus()->SetFocus(mpcContent->GetSolutions()->GetExplorer()->GetTree());
		}
		else if (strcmp(&szStep[6], "build") == 0)
		{
			mpcContent->GetDock()->Show(mpcContent->GetBuilding()->GetBuildTool());
			mpcContent->GetWindow()->GetFocus()->SetFocus(mpcContent->GetBuilding()->GetBuildPane()->GetOutputArea());
		}
		else if (strcmp(&szStep[6], "indexing") == 0)
		{
			mpcContent->GetDock()->Show(mpcContent->GetIndexing()->GetTool());
			mpcContent->GetWindow()->GetFocus()->SetFocus(mpcContent->GetIndexing()->GetPane()->GetOutputArea());
		}
		else if (strcmp(&szStep[6], "claude") == 0)
		{
			mpcContent->GetDock()->Show(mpcContent->GetAskClaude()->GetTool());
			mpcContent->GetWindow()->GetFocus()->SetFocus(mpcContent->GetAskClaude()->GetClaudePane()->GetRequestArea());
		}
		else if (strcmp(&szStep[6], "usages") == 0)
		{
			mpcContent->GetDock()->Show(mpcContent->GetUsages()->GetTool());
			mpcContent->GetWindow()->GetFocus()->SetFocus(mpcContent->GetUsages()->GetUsagesTree());
		}
		else
		{
			mpcContent->GetDocuments()->FocusActiveEditor();
		}
	}
	else if (!RunOutputStep(szStep))
	{
		RunViewStep(szStep);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The Problems tool window's tabs (file: Current File, project:
// Project), each shown first:
//   problems:<tab>, its tree printed, each row indented by its depth, after
//     "Problems tab: <tab>";
//   problemsopen:<tab>:<n>, its nth problem (from 1) selected and opened,
//     as a double click does.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::RunProblemsStep(const char* szStep)
{
	Ptr<CIDEProblems>		pProblems;
	Ptr<CIDEResultsPane>	pPane;
	Ptr<CTreeContainer>		pTree;
	CChars					szNode;
	const char*				szTab;
	int32					iNode;
	int32					iDepth;
	bool					bFile;

	pProblems = mpcContent->GetProblems();
	szTab = strchr(szStep, ':') + 1;
	bFile = strncmp(szTab, "file", 4) == 0;
	mpcContent->GetDock()->Show(pProblems->GetTool());
	pProblems->ShowFileTab(bFile);
	pProblems->Update();
	mpcContent->GetWindow()->Layout();
	pPane = bFile ? pProblems->GetFilePane() : pProblems->GetProjectPane();
	pTree = pPane->GetTree();
	if (strncmp(szStep, "problemsopen:", 13) == 0)
	{
		iNode = (strchr(szTab, ':') != NULL) ? pPane->FindResultNode((int64)atoi(strchr(szTab, ':') + 1)) : -1;
		if (iNode >= 0)
		{
			pTree->SelectNode(iNode);  //A double click's first press selects the row.
			pPane->OpenResult(iNode, true);
		}
		return;
	}
	printf("Problems tab: %s\n", bFile ? "Current File" : "Project");
	for (iNode = 0; iNode < pTree->NumNodes(); iNode++)
	{
		szNode.Init();
		pTree->GetNodeText(iNode, &szNode);
		for (iDepth = pTree->GetNodeDepth(iNode); iDepth > 0; iDepth--)
		{
			printf("  ");
		}
		printf("%s\n", szNode.Text());
		szNode.Kill();
	}
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// The Build and Indexing tabs' messages (CIDEMessageOutput), the tab
// named build or indexing, which is shown first:
//   outputcaret:<tab>:<line>, the caret put at the start of the tab's
//     line, as a click there would: the line is its number (from 1), or
//     else the first that has the text (a build's lines come in the order
//     its units compile in);
//   outputdoubleclick:<tab>:<line>, the line scrolled into view and button
//     one pressed and released twice over its second character, through
//     the window, as a person would;
//   printoutputcolours:<tab>, "Output colour: error [<its text>]" (or
//     warning) for each line coloured as one, then "Output colours:
//     <count>";
//   outputappend:<tab>:<text>, the line appended to the tab as a build's
//     or an indexing's would be, each ';' in it a ',' (which ends a step);
//   outputmenu:<tab>:<line>, the line scrolled into view and the right
//     button pressed over its second character, then "Tab window: main"
//     (or floated) and the tab's menu printed as it opened ("Menu Output:
//     Copy [Ctrl+C], Copy All, ..."), "Menu Output: none" if it didn't;
//   outputmenuclick:<item>, the open tab menu's item clicked, as the
//     pointer would (an output tab's, the Claude tab's or a diff's);
//   claudemenu, the Claude tab's conversation's menu opened as the Menu
//     key opens it, and printed ("Menu Claude: ...").
// A tab is build, indexing or run.
// False if szStep isn't one of them.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEScript::RunOutputStep(const char* szStep)
{
	if ((strncmp(szStep, "problems:", 9) == 0) || (strncmp(szStep, "problemsopen:", 13) == 0))
	{
		RunProblemsStep(szStep);
		return true;
	}

	Ptr<CIDEBuildPane>	pPane;
	Ptr<CDockPane>		pTool;
	Ptr<CTextArea>		pOutput;
	CInt32Rect			cLine;
	STextStyle			sStyle;
	CArrayChars			aszLines;
	CChars				szText;
	Ptr<CMenuContainer>	pMenu;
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

	if (strncmp(szStep, "outputmenuclick:", 16) == 0)
	{
		//Whichever tab's menu is open: an output tab's, the Claude tab's or a diff's.
		Ptr<CMenuContainer>	apMenus[5];
		size				i;

		apMenus[0] = mpcContent->GetBuilding()->GetMessages()->GetMenu()->GetMenu();
		apMenus[1] = mpcContent->GetIndexing()->GetMessages()->GetMenu()->GetMenu();
		apMenus[2] = mpcContent->GetRunning()->GetRunMenu()->GetMenu();
		apMenus[3] = mpcContent->GetAskClaude()->GetClaudeMenu()->GetMenu();
		apMenus[4] = mpcContent->GetDiffs()->GetDiffMenu();
		for (i = 0; i < 5; i++)
		{
			if (ClickMenuItem(apMenus[i], &szStep[16]))
			{
				break;
			}
		}
		return true;
	}
	if (strcmp(szStep, "claudemenu") == 0)
	{
		//The Claude tab's conversation's context menu opened as the Menu key opens it, and printed.
		Ptr<CTextArea>	pConversation;

		pConversation = mpcContent->GetAskClaude()->GetClaudePane()->GetConversationArea();
		mpcContent->GetDock()->Show(mpcContent->GetAskClaude()->GetTool());
		mpcContent->GetWindow()->Layout();
		mpcContent->GetWindow()->GetFocus()->SetFocus(pConversation);
		pConversation->OpenContextMenu(pConversation->GetContextMenuPosition());
		PrintOpenMenu("Claude", pConversation->GetContextMenu());
		return true;
	}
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
		return false;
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
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// One of HCP65_IDE_EDIT's steps that RunUsagesStep doesn't take: what is
// printed, the pointer, keys and the rest.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::RunViewStep(const char* szStep)
{
	int32					iNode;
	const char*				szTyped;
	Ptr<CIDEEditorTab>		pTab;
	Ptr<CMenuContainer>		pMenu;
	Ptr<CTextArea>			pEditor;
	CChars					szLine;
	size					uiLine;
	size					uiEnd;
	size					i;
	bool					bFound;

	pTab = mpcContent->GetDocuments()->GetActiveTab();
	if (strcmp(szStep, "printchooser") == 0)
	{
		PrintChooser();
	}
	else if (((strcmp(szStep, "printcrumbs") == 0) || (strncmp(szStep, "crumbclick:", 11) == 0) || (strcmp(szStep, "printsticky") == 0) || (strncmp(szStep, "stickyclick:", 12) == 0)) && pTab.IsNotNull())
	{
		//The active editor's breadcrumbs ("Breadcrumbs: CShape > Move") and sticky lines ("Sticky lines: [...] [...]"),
		//as they are once the window has ticked; crumbclick:<n> and stickyclick:<n> press one, from 0.
		CChars	szShown;

		pTab->GetOutline();
		mpcContent->GetWindow()->Layout();
		mpcContent->GetStructure()->Poll();
		szShown.Init();
		if (strcmp(szStep, "printcrumbs") == 0)
		{
			if (pTab->GetBreadcrumbs().IsNotNull())
			{
				pTab->GetBreadcrumbs()->Print(&szShown);
			}
			printf("Breadcrumbs: %s\n", pTab->GetBreadcrumbs().IsNotNull() ? szShown.Text() : "off");
		}
		else if (strcmp(szStep, "printsticky") == 0)
		{
			if (pTab->GetStickyLines().IsNotNull())
			{
				pTab->GetStickyLines()->Print(&szShown);
			}
			printf("Sticky lines: %s\n", pTab->GetStickyLines().IsNotNull() ? szShown.Text() : "off");
		}
		else if ((szStep[0] == 'c') && pTab->GetBreadcrumbs().IsNotNull())
		{
			mpcContent->GetWindow()->Layout();
			pTab->GetBreadcrumbs()->Click((size)atoi(&szStep[11]));
		}
		else if ((szStep[0] == 's') && pTab->GetStickyLines().IsNotNull())
		{
			pTab->GetStickyLines()->Click((size)atoi(&szStep[12]));
		}
		szShown.Kill();
		fflush(stdout);
	}
	else if ((strcmp(szStep, "printstructure") == 0) || (strncmp(szStep, "structureclick:", 15) == 0) || (strcmp(szStep, "structure:sort") == 0) || (strcmp(szStep, "structure:fields") == 0))
	{
		//The Structure tool window's tree as it is once the window has ticked ("Structure: 3 rows" and a line for
		//each row, "> " before the selected one); structureclick:<row> as a click on a row, from 0; structure:sort and
		//structure:fields as its menu's items.
		Ptr<CIDEStructure>	pStructure;
		CChars				szShown;

		pStructure = mpcContent->GetStructure();
		if (strcmp(szStep, "structure:sort") == 0)
		{
			pStructure->SetStructureSettings(!pStructure->GetStructurePane()->IsSortByName(), pStructure->GetStructurePane()->IsShowFields());
		}
		else if (strcmp(szStep, "structure:fields") == 0)
		{
			pStructure->SetStructureSettings(pStructure->GetStructurePane()->IsSortByName(), !pStructure->GetStructurePane()->IsShowFields());
		}
		if (pTab.IsNotNull())
		{
			pTab->GetOutline();
		}
		mpcContent->GetWindow()->Layout();
		pStructure->Poll();
		if (strcmp(szStep, "printstructure") == 0)
		{
			szShown.Init();
			pStructure->GetStructurePane()->Print(&szShown);
			printf("%s", szShown.Text());
			szShown.Kill();
			fflush(stdout);
		}
		else if (szStep[9] == 'c')
		{
			pStructure->GetStructurePane()->ActivateRow(atoi(&szStep[15]));
		}
	}
	else if (((strcmp(szStep, "printfindbar") == 0) || (strncmp(szStep, "findbar:", 8) == 0)) && pTab.IsNotNull())
	{
		//The active editor's Find bar as it is once the window has ticked ("Find bar: [text] 2 of 5 case", or "Find
		//bar: closed"), with its marks on the scroll bar counted; findbar:text:<text> and findbar:replace:<text> set
		//its fields as if typed, findbar:case, :words, :regex and :selection click its ticks, findbar:replaceone and
		//findbar:replaceall its buttons.
		Ptr<CIDEFindBar>	pBar;
		CChars				szShown;

		pBar = pTab->GetFindBar();
		mpcContent->GetWindow()->Layout();
		mpcContent->GetFind()->Poll();
		if (strcmp(szStep, "printfindbar") == 0)
		{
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
		else if (pBar.IsNull())
		{
		}
		else if (strncmp(szStep, "findbar:text:", 13) == 0)
		{
			pBar->SetFindText(&szStep[13]);
		}
		else if (strncmp(szStep, "findbar:replace:", 16) == 0)
		{
			pBar->SetReplaceText(&szStep[16]);
		}
		else if (strcmp(szStep, "findbar:replaceone") == 0)
		{
			pBar->ReplaceCurrent();
		}
		else if (strcmp(szStep, "findbar:replaceall") == 0)
		{
			pBar->ReplaceAll();
		}
		else if (pBar->GetTick(&szStep[8]).IsNotNull())
		{
			pBar->GetTick(&szStep[8])->Toggle();
		}
	}
	else if ((strncmp(szStep, "printline:", 10) == 0) && pTab.IsNotNull())
	{
		//printline:<line>: that line of the active editor's text, from 1, as "Line 23: [its text]".
		Ptr<CTextArea>	pEditor;
		CChars			szLine;
		size			uiLine;

		pEditor = pTab->GetEditor();
		uiLine = (size)atoi(&szStep[10]);
		szLine.Init();
		if ((uiLine >= 1) && (uiLine <= pEditor->NumLines()))
		{
			szLine.Append(&pEditor->GetText()[pEditor->GetLineStart(uiLine - 1)], pEditor->GetLineEnd(uiLine - 1) - pEditor->GetLineStart(uiLine - 1));
		}
		printf("Line %d: [%s]\n", (int)uiLine, szLine.Text());
		szLine.Kill();
		fflush(stdout);
	}
	else if ((strncmp(szStep, "selectto:", 9) == 0) && pTab.IsNotNull())
	{
		//selectto:<line>:<column>: the active editor's text selected from its caret to that place, both from 1.
		Ptr<CTextArea>	pEditor;
		const char*		szColumn;
		size			uiTo;

		pEditor = pTab->GetEditor();
		szColumn = strchr(&szStep[9], ':');
		uiTo = pTab->FindPosition(atoi(&szStep[9]) - 1, szColumn ? atoi(&szColumn[1]) - 1 : 0);
		pEditor->Select(pEditor->GetCaretPosition(), uiTo);
	}
	else if ((strcmp(szStep, "printmarks") == 0) && pTab.IsNotNull())
	{
		//The active editor's line marks, once the window has ticked: "Marks: 3 usages kept, overrides 12[^] 23[v],
		//7 scroll marks": the usages kept highlighted, its gutter's override column and its scroll bar's marks.
		SCodeEditorGlyph*	psIcon;
		size				uiLine;

		pTab->GetOutline();
		mpcContent->GetDocuments()->UpdateEditedTabsNow();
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
	else if ((strcmp(szStep, "printproblemmarks") == 0) && pTab.IsNotNull())
	{
		//The active editor's problems' marks: "Problem marks: 2 error, 1 warning scroll marks", then "Underlined
		//errors: [giMissing] [;]" and "Underlined warnings: [Get]", the text each underline is under.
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
	else if ((strncmp(szStep, "overrideclick:", 14) == 0) && pTab.IsNotNull())
	{
		//overrideclick:<line>: as a press on the gutter's override mark beside that line, from 1.
		SInt32Vec2	sIcon;

		sIcon.Init(IDE_GUTTER_OVERRIDES, atoi(&szStep[14]) - 1);
		mpcContent->GetMarks()->IconClicked(&pTab->GetCodeEditor(), sIcon);
	}
	else if (strncmp(szStep, "gotolist:", 9) == 0)
	{
		//gotolist:<tab>:<pattern>: as HCP65_IDE_GOTO, here: the Go to dialog's results for the pattern on that tab are
		//printed, with what its preview shows, and the first is chosen.
		RunGoTo(&szStep[9]);
	}
	else if (strcmp(szStep, "printclipboard") == 0)
	{
		//What the clipboard has as text.
		CChars	szClip;

		szClip.Init();
		mpcContent->GetWindow()->GetClipboard()->GetText(&szClip);
		printf("Clipboard:\n%s\n", szClip.Text());
		szClip.Kill();
		fflush(stdout);
	}
	else if (strcmp(szStep, "printfindselected") == 0)
	{
		//The Find tool window's selected row.
		Ptr<CTreeContainer>	pFindTree;

		pFindTree = mpcContent->GetFindInFiles()->GetFindTree();
		szLine.Init();
		if (pFindTree.IsNotNull() && (pFindTree->GetSelectedNode() != TREE_NO_NODE))
		{
			pFindTree->GetNodeText(pFindTree->GetSelectedNode(), &szLine);
		}
		printf("Find selected: %s\n", szLine.Text());
		szLine.Kill();
		fflush(stdout);
	}
	else if (strcmp(szStep, "printhierarchy") == 0)
	{
		//The Hierarchy tool window's chosen tab: "Hierarchy: Type: CShape (class hierarchy)" and its rows that can be
		//seen, the selected one after a '>', a closed one with rows after a '+'.
		CChars	szShown;

		szShown.Init();
		mpcContent->GetHierarchy()->Print(&szShown);
		printf("%s", szShown.Text());
		szShown.Kill();
		fflush(stdout);
	}
	else if (strncmp(szStep, "hierarchyexpand:", 16) == 0)
	{
		//hierarchyexpand:<name>: the first closed row with that name opened, as its chevron's press opens it.
		if (!mpcContent->GetHierarchy()->ExpandRow(&szStep[16]))
		{
			printf("No hierarchy row [%s] to open.\n", &szStep[16]);
		}
	}
	else if (strncmp(szStep, "hierarchytool:", 14) == 0)
	{
		//hierarchytool:<caption>: that button of the Hierarchy tool window's toolbar clicked.
		ClickPaneTool(mpcContent->GetHierarchy()->GetResultsPane(), &szStep[14]);
	}
	else if (strcmp(szStep, "printhierarchytoolbar") == 0)
	{
		PrintPaneToolbar(mpcContent->GetHierarchy()->GetResultsPane());
		fflush(stdout);
	}
	else if (strcmp(szStep, "hierarchytabs") == 0)
	{
		//The Hierarchy tool window's tabs, the chosen one after a '>'.
		Ptr<CTabbedContainer>	pTabs;

		pTabs = mpcContent->GetHierarchy()->GetTabs()->GetTabs();
		printf("Hierarchy tabs:");
		for (i = 0; i < pTabs->NumTabs(); i++)
		{
			printf("%s %s%s", (i > 0) ? "," : "", (pTabs->GetTab(i) == pTabs->GetSelected()) ? ">" : "", pTabs->GetTab(i)->GetText());
		}
		printf("\n");
	}
	else if (strcmp(szStep, "printinfo") == 0)
	{
		//The name underlined as a link with its declaration, and the popup over the caret's line: "Link: [Area] ...",
		//"Info: parameters" and its rows, what is bold in square brackets; then Quick Documentation
		//("Documentation: [Area]" and its lines, what goes somewhere in square brackets) and the tool tip of the name
		//the pointer rests on ("Tip: [Area] ...").
		CChars	szShown;

		mpcContent->GetQuickInfo()->Poll(GetDebugTickCount());
		szShown.Init();
		mpcContent->GetQuickInfo()->Print(&szShown);
		printf("%s", szShown.Text());
		szShown.Kill();
		fflush(stdout);
	}
	else if (strncmp(szStep, "pointer:", 8) == 0)
	{
		//pointer:<line>:<column>, from 1: the pointer put over the active editor's character there, which should be
		//in view, as a person would move it (nothing pressed).
		int32	x;
		int32	y;

		if (FindEditorPoint(&szStep[8], false, &x, &y))
		{
			mpcContent->GetWindow()->PointerMoved(x, y);
		}
	}
	else if ((strncmp(szStep, "linkhover:", 10) == 0) && pTab.IsNotNull())
	{
		//linkhover:<line>:<column>, from 1: as Control held with the pointer on that character; linkhover:off lets go.
		if (strcmp(&szStep[10], "off") == 0)
		{
			mpcContent->GetQuickInfo()->HoldLink(false);
		}
		else if (strchr(&szStep[10], ':') != NULL)
		{
			pEditor = pTab->GetEditor();
			uiLine = (size)(atoi(&szStep[10]) - 1);
			if (uiLine < pEditor->NumLines())
			{
				mpcContent->GetQuickInfo()->HoldLink(true);
				mpcContent->GetQuickInfo()->ShowLinkAt(pTab, pEditor->GetLineStart(uiLine) + (size)(atoi(strchr(&szStep[10], ':') + 1) - 1));
			}
		}
	}
	else if (strcmp(szStep, "printcompletion") == 0)
	{
		//Completion's list: "Completion: member [Get] 2 rows" and its rows, the selected one marked
		//(CIDECompletion::Print), as it is once it has followed what was typed.
		CChars	szShown;

		mpcContent->GetCompletion()->Poll();
		szShown.Init();
		mpcContent->GetCompletion()->Print(&szShown);
		printf("%s", szShown.Text());
		szShown.Kill();
		fflush(stdout);
	}
	else if ((strncmp(szStep, "tiphover:", 9) == 0) && pTab.IsNotNull())
	{
		//tiphover:<line>:<column>, from 1: as the pointer resting on that character; tiphover:off takes it away.
		if (strcmp(&szStep[9], "off") == 0)
		{
			mpcContent->GetQuickInfo()->HoldTip(false);
		}
		else if (strchr(&szStep[9], ':') != NULL)
		{
			pEditor = pTab->GetEditor();
			uiLine = (size)(atoi(&szStep[9]) - 1);
			if (uiLine < pEditor->NumLines())
			{
				mpcContent->GetQuickInfo()->HoldTip(true);
				mpcContent->GetQuickInfo()->ShowTipAt(pTab, pEditor->GetLineStart(uiLine) + (size)(atoi(strchr(&szStep[9], ':') + 1) - 1));
			}
		}
	}
	else if (strncmp(szStep, "docpress:", 9) == 0)
	{
		//docpress:<n>: as a press on the nth part of Quick Documentation that goes somewhere, from 0 (where the
		//symbol is declared; the pages follow).  It is acted on at the next tick, as a press is.
		if (!mpcContent->GetQuickInfo()->PressDocumentationLink((size)atoi(&szStep[9])))
		{
			printf("Quick Documentation has no part %s to press\n", &szStep[9]);
		}
		else
		{
			mpcContent->GetQuickInfo()->Poll(GetDebugTickCount());
		}
		fflush(stdout);
	}
	else if (strcmp(szStep, "printtoolwindows") == 0)
	{
		//The tool windows, where each is and which has the keys, the docked groups' places and sizes, the last to
		//have had the keys and what Hide All Tool Windows hid (CIDEToolWindows::Print).
		CChars	szShown;

		szShown.Init();
		mpcContent->GetToolWindows()->Print(&szShown);
		printf("%s", szShown.Text());
		szShown.Kill();
		fflush(stdout);
	}
	else if (strcmp(szStep, "printrecent") == 0)
	{
		//The recent files, most recent first, and the edit locations: "Recent files: Shapes.cpp, Main.cpp:1 (closed)",
		//"Edit locations: 2 at 1".
		CChars	szShown;

		szShown.Init();
		mpcContent->GetRecent()->Print(&szShown);
		printf("%s", szShown.Text());
		szShown.Kill();
		fflush(stdout);
	}
	else if (strcmp(szStep, "switcher:hold") == 0)
	{
		//The Switcher as Control+Tab with Control held: it stays open (command:Window.Switcher then steps it on).
		mpcContent->GetRecent()->OpenSwitcher(false, true);
	}
	else if (strcmp(szStep, "switcher:close") == 0)
	{
		//Delete in the Switcher: the selected row's file is closed (at the next tick) and the Switcher stays open.
		if (!mpcContent->GetRecent()->CloseSwitcherFile())
		{
			printf("Switcher: nothing to close\n");
			fflush(stdout);
		}
	}
	else if (strcmp(szStep, "switcher:release") == 0)
	{
		//Control let go: the Switcher's selected row is chosen.
		if (mpcContent->GetRecent()->GetChooser().IsNotNull() && mpcContent->GetRecent()->GetChooser()->IsOpen())
		{
			mpcContent->GetRecent()->GetChooser()->GetPopup()->ChooseSelected();
		}
	}
	else if (strcmp(szStep, "printbookmarks") == 0)
	{
		//The bookmarks as the Bookmarks tool window lists them ("Bookmarks: 2", "  Shapes.cpp:12 [1]"), then the
		//active editor's gutter's bookmark column ("Bookmark gutter: 4[ ] 12[1]") and how many marks its scroll bar has.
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
	else if (strncmp(szStep, "scroll:", 7) == 0)
	{
		//scroll:<line>: the active editor's view scrolled so that line is its first, and laid out so.
		CInt32Rect	cLine;

		if (pTab.IsNotNull() && pTab->GetEditor()->GetLineBounds((size)(atoi(&szStep[7]) - 1), &cLine))
		{
			pTab->GetPane()->SetScrollPosition(0, cLine.GetTop());
			mpcContent->GetWindow()->Layout();
		}
	}
	else if (strcmp(szStep, "printprompt") == 0)
	{
		//The prompt that is open, Go to Line's or a bookmark's mnemonic's: "Prompt: <caption> [<text>] <what is
		//wrong>", or "Prompt: none" if neither is.
		Ptr<CPromptPopup>	pPrompt;

		pPrompt = mpcContent->GetStructure()->GetPrompt();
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
	else if ((strcmp(szStep, "printoutline") == 0) && pTab.IsNotNull())
	{
		//What the active file declares, parsed now if it has been edited: "Outline: 12 entries" and a line for each
		//(CIDEOutline::Print), or "Outline: none" if it couldn't be parsed.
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
	else if (strcmp(szStep, "chooserbutton") == 0)
	{
		//The open chooser's button clicked ("Open in Find Window").
		if (mpcChooser && mpcChooser->IsOpen() && mpcChooser->GetPopup()->GetButton().IsNotNull())
		{
			mpcChooser->GetPopup()->GetButton()->Click();
		}
	}
	else if (strncmp(szStep, "claudeclick:", 12) == 0)
	{
		ClickClaude(&szStep[12]);
	}
	else if (strncmp(szStep, "claudetype:", 11) == 0)
	{
		//Typed to whatever has the keys, as a keyboard types: nothing is given them first.
		for (szTyped = &szStep[11]; *szTyped != '\0'; szTyped++)
		{
			mpcContent->GetWindow()->InputPrintable(*szTyped, true);
		}
	}
	else if (strcmp(szStep, "printclaude") == 0)
	{
		PrintClaude();
	}
	else if (strcmp(szStep, "printselected") == 0)
	{
		//The Find Usages tree's selected row, as "Selected: <its text>", or "Selected: none".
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
	else if ((strcmp(szStep, "presseditor") == 0) && pTab.IsNotNull())
	{
		//The pointer moved over the active editor, near the bottom of its view and away from a popup under the caret,
		//and what a press there does to the popups done (CFocus::FocusClick): "Pressed: the editor", or what else was
		//under the pointer.
		CInt32Rect		cBounds;
		Ptr<CComponent>	pUnder;

		mpcContent->GetWindow()->Layout();
		pTab->GetPane()->GetActualBounds(&cBounds);
		mpcContent->GetWindow()->PointerMoved((cBounds.GetLeft() + cBounds.GetRight()) / 2, cBounds.GetBottom() - 12);
		pUnder = mpcContent->GetWindow()->GetFocus()->GetMouseOverComponent();
		printf("Pressed: %s\n", (pUnder.IsNotNull() && pUnder->IsWithin(pTab->GetEditor())) ? "the editor" : "something else");
		mpcContent->GetWindow()->ClosePopupsOutside(pUnder);
	}
	else if (strcmp(szStep, "printrows") == 0)
	{
		//How many of the Find Usages tree's nodes can be seen (those in open nodes), as "Rows: <count>".
		printf("Rows: %d\n", (int)mpcContent->GetUsages()->GetUsagesTree()->NumRows());
	}
	else if (strcmp(szStep, "timeusagetree") == 0)
	{
		//How long the Find Usages tree takes with every node open, to measure the tree by: "Usage tree: 20006 rows,
		//open 1700 ms, layout 1200 ms, paint 1300 ms, scroll 900 ms": from every node closed (and painted so), every
		//node opened, the window laid out, the window painted, then the last row shown (laid out and painted again).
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
	else if (strcmp(szStep, "printpopup") == 0)
	{
		//Control+B's usages chooser's rows, "Popup: <title> | <File.cpp:367>  <line> | ...", with how tall its rows'
		//view and its rows are; or a menu's rows, "Popup: <row> | <row> ..."; or "Popup: none" if none is open.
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
			//Or Show Context Actions' refactorings.
			pPopup = mpcContent->GetContextActions()->GetPopup();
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
	else if (strcmp(szStep, "printhistory") == 0)
	{
		//Back and Forward's places: "History: back [Calculator.cpp:367, ...] forward [...]".
		CChars	szHistory;

		szHistory.Init();
		mpcContent->GetNavigationHistory()->Print(&szHistory);
		printf("History: %s\n", szHistory.Text());
		szHistory.Kill();
	}
	else if (strcmp(szStep, "printoccurrences") == 0)
	{
		//The active editor's selected text's other occurrences, as they are drawn: "Occurrences: <n> at <line>:<column>
		//...", lines and columns from 1, columns in bytes.  They are found at a tick after the selection changes.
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
	else if (strncmp(szStep, "press:", 6) == 0)
	{
		PressKey(&szStep[6], true);
	}
	else if (strncmp(szStep, "release:", 8) == 0)
	{
		PressKey(&szStep[8], false);
	}
	else if (strncmp(szStep, "tap:", 4) == 0)
	{
		PressKey(&szStep[4], true);
		PressKey(&szStep[4], false);
	}
	else if ((strcmp(szStep, "printview") == 0) && pTab.IsNotNull())
	{
		//The lines of the active editor that are in view, and the caret's: "View: lines <first> to <last>, caret line
		//<line>", from 1.  A line is in view if any of it is.
		CInt32Rect	cView;
		CInt32Rect	cLine;
		size		uiFirst;
		size		uiLast;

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
	else if (strcmp(szStep, "printclipboardhistory") == 0)
	{
		//The clipboard's history, newest first: "Clipboard history: <n>" and each entry as " [<text>]".
		Ptr<CClipboardHistory>	pHistory;

		pHistory = mpcContent->GetPasteHistory()->GetHistory();
		printf("Clipboard history: %d", (int)pHistory->NumEntries());
		for (i = 0; i < pHistory->NumEntries(); i++)
		{
			printf(" [%s]", pHistory->GetText(i));
		}
		printf("\n");
	}
	else if (strncmp(szStep, "keys:", 5) == 0)
	{
		//keys:<keys>, a command's keys ("Alt+Shift+Cursor Down"), as pressing them runs what they are bound to.
		mpcContent->GetWindow()->InputKeys(&szStep[5]);
	}
	else if ((strcmp(szStep, "printbox") == 0) && pTab.IsNotNull())
	{
		//The active editor's box selection, each row's range as "[text]", or "Box: none".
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
	else if ((strcmp(szStep, "extend") == 0) && pTab.IsNotNull())
	{
		//Extend Selection in the active editor, as Control+W: with the syntax parsed now if it is behind the text.
		pTab->GetEditor()->ExtendSelection();
	}
	else if ((strcmp(szStep, "shrink") == 0) && pTab.IsNotNull())
	{
		pTab->GetEditor()->ShrinkSelection();
	}
	else if (strcmp(szStep, "printcaretusages") == 0)
	{
		//The usages of the symbol at the active editor's caret highlighted in it (CIDECaretUsages): "Caret usages: <n> at
		//<line>:<column> ...", lines and columns from 1, columns in bytes, "w" after where it is declared.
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
	else if (strcmp(szStep, "printselection") == 0)
	{
		//The active editor's selected text, as "Selection: [<text>] on line <caret's line, from 1>", or
		//"Selection: none", and the line its caret line highlight is on.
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
	else if (strncmp(szStep, "select:", 7) == 0)
	{
		//select:<node>, from 0 in the order "usages" prints them: that row of the Find Usages tree selected.
		mpcContent->GetUsages()->GetUsagesTree()->SelectNode(atoi(&szStep[7]));
	}
	else if (strncmp(szStep, "key:", 4) == 0)
	{
		//key:f4, key:space, key:enter, key:escape, key:down, key:up, key:documentend or key:documenthome: what the key gives (Jump to
		//Source for F4, Control+End and Control+Home in an editor) to the focussed component and its parents.
		if (strcmp(&szStep[4], "f4") == 0)
		{
			mpcContent->GetWindow()->InputCommand(CIC_JumpToSource, true);
		}
		else if (strncmp(&szStep[4], "type:", 5) == 0)
		{
			//key:type:<characters>, each typed as its key would.
			//Completion sees each, as it does at the tick after each key.
			for (i = 9; szStep[i] != '\0'; i++)
			{
				mpcContent->GetWindow()->InputPrintable(szStep[i], true);
				mpcContent->GetCompletion()->Poll();
			}
		}
		else if (strcmp(&szStep[4], "space") == 0)
		{
			mpcContent->GetWindow()->InputCommand(CIC_Space, true);
		}
		else if (strcmp(&szStep[4], "enter") == 0)
		{
			mpcContent->GetWindow()->InputCommand(CIC_Enter, true);
		}
		else if (strcmp(&szStep[4], "backspace") == 0)
		{
			mpcContent->GetWindow()->InputCommand(CIC_Backspace, true);
		}
		else if (strcmp(&szStep[4], "escape") == 0)
		{
			mpcContent->GetWindow()->InputCommand(CIC_ClearSelection, true);
		}
		else if (strcmp(&szStep[4], "down") == 0)
		{
			mpcContent->GetWindow()->InputCommand(CIC_Down, true);
		}
		else if (strcmp(&szStep[4], "up") == 0)
		{
			mpcContent->GetWindow()->InputCommand(CIC_Up, true);
		}
		else if (strcmp(&szStep[4], "documentend") == 0)
		{
			mpcContent->GetWindow()->InputCommand(CIC_DocumentEnd, true);
		}
		else if (strcmp(&szStep[4], "documenthome") == 0)
		{
			mpcContent->GetWindow()->InputCommand(CIC_DocumentHome, true);
		}
	}
	else if (strcmp(szStep, "explorer") == 0)
	{
		mpcContent->GetSolutions()->ShowActiveFileInExplorer();
	}
	else if (strncmp(szStep, "explorerselect:", 15) == 0)
	{
		//explorerselect:<text>: the first node of Solution Explorer showing it selected (a project, by its name).
		for (iNode = 0; iNode < mpcContent->GetExplorer()->GetTree()->NumNodes(); iNode++)
		{
			szLine.Init();
			mpcContent->GetExplorer()->GetTree()->GetNodeText(iNode, &szLine);
			bFound = szLine.Equals(&szStep[15]);
			szLine.Kill();
			if (bFound)
			{
				mpcContent->GetExplorer()->GetTree()->SelectNode(iNode);
				break;
			}
		}
	}
	else if (strncmp(szStep, "caret:", 6) == 0)
	{
		//caret:<line>:<column>, from 1, as HCP65_IDE_CARET.
		if (strchr(&szStep[6], ':') != NULL)
		{
			mpcContent->GetDocuments()->SetCaretPlace(atoi(&szStep[6]) - 1, atoi(strchr(&szStep[6], ':') + 1) - 1);
		}
	}
	else if (strncmp(szStep, "doubleclick:", 12) == 0)
	{
		ClickEditor(2, &szStep[12]);
	}
	else if (strncmp(szStep, "tripleclick:", 12) == 0)
	{
		ClickEditor(3, &szStep[12]);
	}
	else if (strncmp(szStep, "controlclick:", 13) == 0)
	{
		ControlClickEditor(&szStep[13]);
	}
	else if (strncmp(szStep, "gutterclick:", 12) == 0)
	{
		ClickGutter(false, false, &szStep[12]);
	}
	else if (strncmp(szStep, "shiftgutterclick:", 17) == 0)
	{
		ClickGutter(true, false, &szStep[17]);
	}
	else if (strncmp(szStep, "changebarclick:", 15) == 0)
	{
		ClickGutter(false, true, &szStep[15]);
	}
	else if (strncmp(szStep, "dragtext:", 9) == 0)
	{
		DragText(&szStep[9]);
	}
	else if (strcmp(szStep, "reindexall") == 0)
	{
		//As saving a header does: everything indexed again, waited for, then the open files' edits.
		mpcContent->GetDocuments()->ReindexAll();
		mpcContent->GetCodeModel()->WaitForIndexing();
		mpcContent->GetDocuments()->UpdateEditedTabsNow();
	}
	else if (strcmp(szStep, "saveall") == 0)
	{
		//Every edited file saved, so printdisklines shows what the editors have.
		mpcContent->GetDocuments()->SaveAllFiles();
	}
	else if (strcmp(szStep, "undoall") == 0)
	{
		mpcContent->GetEdit()->PressUndo(false);
	}
	else if (strcmp(szStep, "redoall") == 0)
	{
		mpcContent->GetEdit()->PressUndo(true);
	}
	else if (strcmp(szStep, "print") == 0)
	{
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
}



//////////////////////////////////////////////////////////////////////////
//
// One of HCP65_IDE_DOCK's moves: "<action>:<pane ID>", or "reset".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::RunDockMove(const char* szMove)
{
	Ptr<CDockManager>	pDock;
	Ptr<CDockPane>		pPane;
	const char*			szColon;
	CChars				szAction;

	pDock = mpcContent->GetDock();
	if (strcmp(szMove, "reset") == 0)
	{
		pDock->ResetLayout();
		return;
	}
	szColon = strchr(szMove, ':');
	if (szColon == NULL)
	{
		return;
	}
	pPane = pDock->GetPane(szColon + 1);
	if (pPane.IsNull())
	{
		gcLogger.Error2(__METHOD__, " No pane [", szColon + 1, "].", NULL);
		return;
	}
	szAction.Init(szMove, 0, (size)(szColon - szMove));
	if (szAction.Equals("float"))
	{
		pDock->Float(pPane);
	}
	else if (szAction.Equals("dock"))
	{
		pDock->Dock(pPane);
	}
	else if (szAction.Equals("autohide"))
	{
		pDock->AutoHide(pPane);
	}
	else if (szAction.Equals("hide"))
	{
		pDock->Hide(pPane);
	}
	else if (szAction.Equals("document"))
	{
		pDock->DockAsDocument(pPane);
	}
	else if (szAction.Equals("show"))
	{
		pDock->Activate(pPane);
	}
	szAction.Kill();
}



//////////////////////////////////////////////////////////////////////////
//
// The keyboard the steps press:<key>, release:<key> and tap:<key> press
// the keys of ("Left Control", "End" ...), and the component input that
// hears it: what they do reaches the window as a real key does, where the
// steps keys: and key: run the command the keys are bound to.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::SetKeyboard(CProgramDeviceDetail* pcKeyboard, CComponentInput* pcInput)
{
	mpcKeyboard = pcKeyboard;
	mpcKeyboardInput = pcInput;
}


void CIDEScript::PressKey(const char* szKey, bool bDown)
{
	if (mpcKeyboard)
	{
		mpcKeyboard->AddEvent((char*)szKey, bDown ? 1.0f : 0.0f);
		mpcKeyboardInput->Update();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// For checking, pDialog is snapshot (HCP65_IDE_DIALOG_SNAPSHOT) and
// answered (HCP65_IDE_DIALOG_ANSWER) once it has been drawn, see the
// class's comment.  Nothing is done if neither is set.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::WatchDialog(Ptr<CDialog> pDialog)
{
	if ((getenv("HCP65_IDE_DIALOG_SNAPSHOT") == NULL) && (getenv("HCP65_IDE_DIALOG_ANSWER") == NULL))
	{
		return;
	}
	if (mpDialog.IsNotNull())
	{
		//A dialog opened from the watched one (a chooser its button opens): that one is watched again afterwards.
		mpOuterDialog = mpDialog;
		mbOuterKeyed = mbDialogKeyed;
		mbOuterWaited = mbDialogWaited;
	}
	mpDialog = pDialog;
	miDialogTicks = 0;
	mbDialogKeyed = false;
	mbDialogWaited = false;
	mpDialog->SetTicker(this, &CIDEScript::DialogTick);
}


//////////////////////////////////////////////////////////////////////////
//
// The dialog shown has gone.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::StopWatchingDialog(void)
{
	if (mpDialog.IsNotNull())
	{
		mpDialog->ClearTicker();
		mpDialog = mpOuterDialog;
		mbDialogKeyed = mbOuterKeyed;
		mbDialogWaited = mbOuterWaited;
		mpOuterDialog = NULL;
		mbOuterKeyed = false;
		mbOuterWaited = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A few ticks in, so it has been drawn, the watched dialog is saved and
// answered: Save or OK click OK, any other caption closes it as that
// button does.  Answers separated by | are the first dialog's, the
// second's and so on (the last is every later one's): "OK|View Usages".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::DialogTick(void)
{
	Ptr<CWindow>	pWindow;
	const char*		szAnswer;
	const char*		szNext;
	CChars			szThisAnswer;
	SMemberCall		sDrawn;
	bool			bHighlighting;
	size			i;

	pWindow = mpDialog->GetWindow();
	miDialogTicks++;
	if (mpcContent->GetFindInFiles()->GetFind().IsNotNull())
	{
		//Find in Files searches between ticks: all of it is found, and its preview coloured, before the dialog is
		//saved and answered.
		mpcContent->GetFindInFiles()->GetFind()->Finish();
		bHighlighting = mpcContent->GetDocuments()->IsHighlightingPreview();
		mpcContent->GetFindInFiles()->DialogTick();
		if (mpcContent->GetDocuments()->IsHighlightingPreview() && (miDialogTicks < 20000))
		{
			pWindow->RequestTick(5);
			return;
		}
		if (bHighlighting)
		{
			//Just coloured: it is drawn before it is saved.
			pWindow->Invalidate();
			pWindow->RequestTick(0);
			return;
		}
	}
	if (miDialogTicks < 5)
	{
		pWindow->Invalidate();
		pWindow->RequestTick(0);
		return;
	}
	if (getenv("HCP65_IDE_DIALOG_SNAPSHOT") != NULL)
	{
		SavePNG(pWindow->GetCanvas()->GetImageOrNull(), getenv("HCP65_IDE_DIALOG_SNAPSHOT"));
	}
	if (msDialogDrawn.IsSet())
	{
		sDrawn = msDialogDrawn;
		msDialogDrawn.Clear();
		sDrawn.Call(this);
		return;
	}
	if (!mbDialogKeyed)
	{
		PressDialogKeys(pWindow);
		mbDialogKeyed = true;
	}
	if ((pWindow->NumPosted() > 0) && (miDialogTicks < 20000))
	{
		//What its keys did is done at the window's next tick (a button that opens a chooser posts it): answered after.
		mbDialogWaited = true;
		pWindow->RequestTick(5);
		return;
	}
	if (mbDialogWaited)
	{
		//Where its keys left it, now that what they posted has run (a field the chooser filled).
		PrintDialogFocus(pWindow);
		fflush(stdout);
		mbDialogWaited = false;
	}
	mbDialogKeyed = false;
	szAnswer = getenv("HCP65_IDE_DIALOG_ANSWER");
	if (szAnswer == NULL)
	{
		szAnswer = "Cancel";
	}
	for (i = 0; i < muiAnswered; i++)
	{
		szNext = strchr(szAnswer, '|');
		if (szNext == NULL)
		{
			break;
		}
		szAnswer = szNext + 1;
	}
	szNext = strchr(szAnswer, '|');
	szThisAnswer.Init();
	szThisAnswer.Append(szAnswer, szNext ? (size)(szNext - szAnswer) : strlen(szAnswer));
	szAnswer = szThisAnswer.Text();
	printf("Dialog [%s] answered %s\n", pWindow->GetWindowTitle(), szAnswer);
	fflush(stdout);
	muiAnswered++;
	if ((strcmp(szAnswer, "Replace All") == 0) && mpcContent->GetFindInFiles()->GetFind().IsNotNull())
	{
		mpcContent->GetFindInFiles()->GetFind()->ReplaceAll();
		szThisAnswer.Kill();
		return;
	}
	if ((strcmp(szAnswer, "Open in Find Window") == 0) && mpcContent->GetFindInFiles()->GetFind().IsNotNull())
	{
		mpcContent->GetFindInFiles()->GetFind()->OpenInFindWindow();
		szThisAnswer.Kill();
		return;
	}
	if ((strcmp(szAnswer, "OK") == 0) && mpcContent->GetPasteHistory()->GetDialog().IsNotNull() && (mpcContent->GetPasteHistory()->GetDialog()->GetDialog() == mpDialog))
	{
		//Choose Content to Paste's OK chooses what is selected, as clicking it does.
		mpDialog->OKClicked();
		szThisAnswer.Kill();
		return;
	}
	mpDialog->Close(((strcmp(szAnswer, "Save") == 0) || (strcmp(szAnswer, "OK") == 0)) ? "OK" : szAnswer);
	szThisAnswer.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// For checking, HCP65_IDE_DIALOG_KEYS, separated by commas, are pressed
// before the dialog is answered, and what has the keys after each is
// printed: tab, backtab, down, up, selectdown, delete, backspace, space,
// enter and type:<characters>.  Keys separated by | are the first
// dialog's to open, the second's and so on (a later one has none); with
// no | they are every dialog's.  A completing field's list, or a tree's
// selected node, is printed after each.  With Choose Content to Paste open its rows are
// printed after each too (PrintPasteHistoryDialog).  One with a plus, "Control+Shift+N", is a
// command's keys: with the Go to dialog open its tab, text and results
// are printed after them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::PressDialogKeys(Ptr<CWindow> pWindow)
{
	CArrayChars			aszKeys;
	CArrayChars			aszDialogs;
	Ptr<CGoToDialog>	pGoTo;
	size				i;
	size				j;
	bool				bTaken;

	if (getenv("HCP65_IDE_DIALOG_KEYS") == NULL)
	{
		return;
	}
	aszKeys.Init();
	if (strchr(getenv("HCP65_IDE_DIALOG_KEYS"), '|') != NULL)
	{
		aszDialogs.Init();
		aszDialogs.Split(getenv("HCP65_IDE_DIALOG_KEYS"), '|');
		if (muiKeyed < aszDialogs.NumElements())
		{
			aszKeys.Split(aszDialogs.GetText(muiKeyed), ',');
		}
		aszDialogs.Kill();
	}
	else
	{
		aszKeys.Split(getenv("HCP65_IDE_DIALOG_KEYS"), ',');
	}
	muiKeyed++;
	for (i = 0; i < aszKeys.NumElements(); i++)
	{
		if (aszKeys.Get(i)->Empty())
		{
			continue;
		}
		if (aszKeys.Get(i)->Contains("+"))
		{
			bTaken = pWindow->InputKeys(aszKeys.Get(i)->Text());
			printf("Keys %s: %s\n", aszKeys.Get(i)->Text(), bTaken ? "taken" : "not taken");
			pGoTo = mpcContent->GetNavigator()->GetGoTo();
			if (pGoTo.IsNotNull())
			{
				printf("Go to tab %d [%s]: %d results\n", (int)pGoTo->GetTab(), pGoTo->GetPattern(), (int)pGoTo->NumResults());
				for (j = 0; (j < pGoTo->NumResults()) && (j < 3); j++)
				{
					printf("  %s  [%s]\n", pGoTo->GetResult(j)->szName.Text(), pGoTo->GetResult(j)->szLocation.Text());
				}
			}
		}
		else if (aszKeys.Get(i)->StartsWith("type:"))
		{
			for (j = 5; j < aszKeys.Get(i)->Length(); j++)
			{
				pWindow->InputPrintable(aszKeys.Get(i)->Text()[j], true);
			}
		}
		else if (aszKeys.Get(i)->Equals("space"))
		{
			pWindow->InputCommand(CIC_Space, true);
		}
		else if (aszKeys.Get(i)->Equals("enter"))
		{
			pWindow->InputCommand(CIC_Enter, true);
		}
		else if (aszKeys.Get(i)->Equals("down") || aszKeys.Get(i)->Equals("up") || aszKeys.Get(i)->Equals("selectdown") || aszKeys.Get(i)->Equals("delete") || aszKeys.Get(i)->Equals("backspace"))
		{
			pWindow->InputCommand(aszKeys.Get(i)->Equals("down") ? CIC_Down : (aszKeys.Get(i)->Equals("up") ? CIC_Up : (aszKeys.Get(i)->Equals("selectdown") ? CIC_SelectDown : (aszKeys.Get(i)->Equals("delete") ? CIC_Delete : CIC_Backspace))), true);
		}
		else
		{
			pWindow->InputCommand(aszKeys.Get(i)->Equals("backtab") ? CIC_BackTab : CIC_Tab, true);
		}
		PrintPasteHistoryDialog(pWindow);
		PrintDialogFocus(pWindow);
	}
	fflush(stdout);
	aszKeys.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What has the focus in the dialog, and a completion field's text and
// completions or a tree's selected node, as after each of its keys.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::PrintDialogFocus(Ptr<CWindow> pWindow)
{
	Ptr<CComponent>		pFocussed;
	CCompletionField*	pcCompleting;
	CTreeContainer*		pcTree;
	CChars				szNode;
	size				j;

	pFocussed = pWindow->GetFocus()->GetFocussedComponent();
	printf("Focus: %s\n", pFocussed.IsNotNull() ? pFocussed.ClassName() : "(none)");
	if (pFocussed.IsNotNull() && (strcmp(pFocussed.ClassName(), "CCompletionField") == 0))
	{
		pcCompleting = (CCompletionField*)&pFocussed;
		printf("Field [%s]", pcCompleting->GetText());
		if (pcCompleting->IsCompleting())
		{
			printf(" completes:");
			for (j = 0; j < pcCompleting->NumCompletions(); j++)
			{
				printf("%s%s%s", (j == 0) ? " " : ", ", ((int32)j == pcCompleting->GetMenu()->GetSelected()) ? "*" : "", pcCompleting->GetCompletion(j));
			}
		}
		printf("\n");
	}
	else if (pFocussed.IsNotNull() && (strcmp(pFocussed.ClassName(), "CTreeContainer") == 0))
	{
		//A tree's selected node.
		pcTree = (CTreeContainer*)&pFocussed;
		szNode.Init();
		printf("Tree [%s]\n", (pcTree->GetSelectedNode() != TREE_NO_NODE) ? pcTree->GetNodeText(pcTree->GetSelectedNode(), &szNode) : "");
		szNode.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// If pWindow is Choose Content to Paste's: "Paste history [<filter>]:"
// and each row as " <text>", a '*' before a selected one, and the preview
// as "Paste preview: [<text>]".
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::PrintPasteHistoryDialog(Ptr<CWindow> pWindow)
{
	Ptr<CPasteHistoryDialog>	pDialog;
	CChars						szRow;
	int32						i;

	pDialog = mpcContent->GetPasteHistory()->GetDialog();
	if (pDialog.IsNull() || (pDialog->GetDialog()->GetWindow() != pWindow))
	{
		return;
	}
	printf("Paste history [%s]:", pDialog->GetFilter());
	szRow.Init();
	for (i = 0; i < pDialog->GetList()->NumRows(); i++)
	{
		szRow.Clear();
		pDialog->GetRowText(i, &szRow);
		printf(" %s%s", pDialog->GetList()->IsRowSelected(i) ? "*" : "", szRow.Text());
	}
	szRow.Kill();
	printf("\nPaste preview: [%s]\n", pDialog->GetPreview()->GetText());
}


//////////////////////////////////////////////////////////////////////////
//
// How many dialogs the script has answered since the IDE started.
//
//////////////////////////////////////////////////////////////////////////
size CIDEScript::NumAnsweredDialogs(void) const
{
	return muiAnswered;
}

