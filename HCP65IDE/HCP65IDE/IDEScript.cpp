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
#include "SupportLib/ImageCopier.h"
#include "WindowLib/CompletionField.h"
#include "WindowLib/TreeContainer.h"
#include "IDEContent.h"
#include "WindowLib/ComponentInput.h"
#include "InputLib/ProgramDeviceDetail.h"
#include "WindowLib/ComponentInput.h"
#include "IDERefactorUnit.h"
#include "IDEScript.h"


//The searches of the script's renamefile steps (renamefilesearch).
bool			gbIDEScriptFileComments = false;
bool			gbIDEScriptFileText = false;
bool			gbIDEScriptRenameSaves = false;  //rename: saves what it edited (renamesearch's s): a symbol's rename alone leaves it unsaved.
bool			gbIDEScriptClassFiles = false;  //rename: renames a type's files too (renamesearch's f), never from the settings.




//Every environment variable the IDE reads for checking it, and whether it scripts a run (IsIDEScriptedRun): a run
//scripted takes no native input, keeps its window active and its clipboard to itself, and doesn't save its layout.
//The last 18 don't: they name a file or a program, change what a script step does, or check drawing, and none drives
//a run alone.
struct SIDEScriptVariable
{
	const char*	szName;
	bool		bScripts;
};
#define IDE_SNAPSHOT_MARGIN		8	//Pixels round a picture's parts (SaveSnapshot).
#define IDE_SNAPSHOT_LINE_ROOM	40	//Pixels after the longest of a picture's lines (FindSnapshotPart).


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
	{ "HCP65_IDE_DIALOG_SNAPSHOT_TITLE", true },
	{ "HCP65_IDE_DOCK", true },
	{ "HCP65_IDE_EDIT", true },
	{ "HCP65_IDE_EDITOR_EDITS", true },
	{ "HCP65_IDE_TODO_EDITS", true },
	{ "HCP65_IDE_INSPECTIONS_EDITS", true },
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
	{ "HCP65_IDE_EDITS_ON_WORKERS", true },
	{ "HCP65_IDE_ANALYSIS_DELAY", true },
	{ "HCP65_IDE_INDEXING_DELAY", true },
	{ "HCP65_IDE_BUILD_DELAY", true },
	{ "HCP65_IDE_REMOVE", true },
	{ "HCP65_IDE_REOPEN", true },
	{ "HCP65_IDE_RUN_EDITS", true },
	{ "HCP65_IDE_NEW_PROJECT_EDITS", true },
	{ "HCP65_IDE_SAVE", true },
	{ "HCP65_IDE_SCROLL", true },
	{ "HCP65_IDE_SNAPSHOT", true },
	{ "HCP65_IDE_SNAPSHOT_TICKS", true },
	{ "HCP65_IDE_SNAPSHOT_PART", true },
	{ "HCP65_IDE_STARTUP", true },
	{ "HCP65_IDE_SYSTEM_ROOT", true },
	{ "HCP65_IDE_TYPE", true },
	{ "HCP65_IDE_TYPE_AFTER", true },
	{ "HCP65_IDE_WAIT_INDEX", true },
	{ "HCP65_IDE_EMULATOR", false },			//which emulator runs a W65C816 program
	{ "HCP65_IDE_65C64_EMULATOR", false },		//and a 65C64 one
	{ "HCP65_IDE_SFT_EMULATOR", false },		//and an SFT65C816 one
	{ "HCP65_IDE_DEBUG_VERSION", false },		//the debug protocol's version the debugger says hello in
	{ "HCP65_IDE_SETTINGS", false },			//a settings file in the user's place
	{ "HCP65_IDE_KEYMAP", false },				//a keymap file in the user's place
	{ "HCP65_IDE_INDEX_FOLDER", false },		//where the file that serves the index goes: a scripted run serves it only with this
	{ "HCP65_IDE_WINDOW_SIZE", false },		//the window's size, "1920x1080" (the pictures'), 1280 by 800 unset
	{ "HCP65_IDE_SAVE_LAYOUT", false },			//a scripted run saves its layout after all
	{ "HCP65_IDE_SYSTEM_OPEN", false },			//the program Open with System Program runs
	{ "HCP65_IDE_STEP_TIMES", false },			//each edit step prints how long it took
	{ "HCP65_IDE_CLEANUP", false },				//Clean Up's boxes printed, and all ticked: a script step's
	{ "HCP65_IDE_DUPLICATES_EDITS", false },	//the Duplicates page's edits: a script step's
	{ "HCP65_IDE_REFACTORING_EDITS", false },	//the Refactoring page's edits: a script step's
	{ "HCP65_IDE_INDEXING_EDITS", false },		//the Indexing page's edits: a script step's
	{ "HCP65_IDE_GIT_EDITS", false },			//the Git page's edits: a script step's
	{ "HCP65_IDE_SOLUTION_EDITS", false },		//the Solution page's edits: a script step's
	{ "HCP65_IDE_TEMPLATE_EDITS", false },		//the File Templates page's edits: a script step's
	{ "HCP65_IDE_SETTINGS_PAGE", false },		//the page Settings opens on, by its title, the first unset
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
	mszRunningStep = NULL;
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
	U_Pointer(mszRunningStep);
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
	msVariables.szSettingsPage = getenv("HCP65_IDE_SETTINGS_PAGE");
	msVariables.szDuplicatesEdits = getenv("HCP65_IDE_DUPLICATES_EDITS");
	msVariables.szRefactoringEdits = getenv("HCP65_IDE_REFACTORING_EDITS");
	msVariables.szIndexingEdits = getenv("HCP65_IDE_INDEXING_EDITS");
	msVariables.szGitEdits = getenv("HCP65_IDE_GIT_EDITS");
	msVariables.szSolutionEdits = getenv("HCP65_IDE_SOLUTION_EDITS");
	msVariables.szClaudeEdits = getenv("HCP65_IDE_CLAUDE_EDITS");
	msVariables.szEditorEdits = getenv("HCP65_IDE_EDITOR_EDITS");
	msVariables.szTodoEdits = getenv("HCP65_IDE_TODO_EDITS");
	msVariables.szInspectionsEdits = getenv("HCP65_IDE_INSPECTIONS_EDITS");
	msVariables.szBuildEdits = getenv("HCP65_IDE_BUILD_EDITS");
	msVariables.szSignatureEdits = getenv("HCP65_IDE_SIGNATURE_EDITS");
	msVariables.szRunEdits = getenv("HCP65_IDE_RUN_EDITS");
	msVariables.szNewProjectEdits = getenv("HCP65_IDE_NEW_PROJECT_EDITS");
	msVariables.szCleanup = getenv("HCP65_IDE_CLEANUP");
	msVariables.szRecent = getenv("HCP65_IDE_RECENT");
	msVariables.szSystemOpen = getenv("HCP65_IDE_SYSTEM_OPEN");
	msVariables.szStepTimes = getenv("HCP65_IDE_STEP_TIMES");
}


SIDEScriptVariables* CIDEScript::GetVariables(void) { return &msVariables; }


//////////////////////////////////////////////////////////////////////////
//
// Whether a debug script command is one of the IDE's (RunCommand).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEScript::IsCommand(const char* szCommand)
{
	return FindCommandStep(szCommand) != NULL;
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
// before each start, to check what waits for it), HCP65_IDE_EDITS_ON_WORKERS
// (more edited files than this are parsed on worker threads; 0 to check
// that path with a few), HCP65_IDE_INDEXING_DELAY (milliseconds each file
// waits, parsed, before it is in the index: the workspace is indexed again
// with it, to check what goes on meanwhile), HCP65_IDE_ANALYSIS_DELAY
// (milliseconds Analyse Solution's first run waits, the index held, before its
// checks, to check what goes on beside it), HCP65_IDE_BUILD_DELAY
// (milliseconds an HCP65 build waits before it compiles, unless
// cancelled, to check Build > Cancel), HCP65_IDE_WAIT_INDEX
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
	CFileUtil				cFileUtil;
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
		if (getenv("HCP65_IDE_EDITS_ON_WORKERS") != NULL)
		{
			mpcContent->GetCodeModel()->SetEditsOnWorkers((size)atoi(getenv("HCP65_IDE_EDITS_ON_WORKERS")));
		}
		if (getenv("HCP65_IDE_INDEXING_DELAY") != NULL)
		{
			mpcContent->GetCodeModel()->SetIndexingDelay(atoi(getenv("HCP65_IDE_INDEXING_DELAY")));
			mpcContent->GetCodeModel()->StartIndexing();
		}
		if (getenv("HCP65_IDE_ANALYSIS_DELAY") != NULL)
		{
			mpcContent->GetCodeModel()->SetAnalysisDelay(atoi(getenv("HCP65_IDE_ANALYSIS_DELAY")));
		}
		if (getenv("HCP65_IDE_BUILD_DELAY") != NULL)
		{
			mpcContent->GetBuilding()->SetBuildDelay(atoi(getenv("HCP65_IDE_BUILD_DELAY")));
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
			//Each of a comma separated list, in its own tab; the last stays selected.  One no project has is given in full.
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
				else if (cFileUtil.IsAbsolutePath(aszOpen.GetText(i)))
				{
					mpcContent->GetDocuments()->OpenFile(aszOpen.GetText(i));
				}
			}
			aszOpen.Kill();
		}
		if (getenv("HCP65_IDE_DOCK") != NULL)
		{
			//A comma separated list of moves, each as a pane's window position menu does it: float:<pane>,
			//dock:<pane>, autohide:<pane>, hide:<pane>, show:<pane>, and reset; size:<pane>:<pixels>
			//as its sash dragged sets.  Panes are named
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
			//places: its title, its rows with the selected one marked, its filter and its preview's file and header).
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
		if ((getenv("HCP65_IDE_CHANGE") != NULL) && HasActiveTab())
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
			if (FindIDEStepArgument(szCompare, "revision:") != NULL)
			{
				mpcContent->GetDiffs()->CompareWithRevision(FindIDEStepArgument(szCompare, "revision:"));
			}
			else if (FindIDEStepArgument(szCompare, "file:") != NULL)
			{
				mpcContent->GetDiffs()->CompareWithFile(FindIDEStepArgument(szCompare, "file:"));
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
// The snapshot saved as szFileName: the whole of pImage, or with szParts
// ("FindUsages", "editor+popup") only those parts and a margin round them
// (FindSnapshotPart), clipped to the window.  False, said on stderr, if a
// part isn't there; nothing is saved then.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEScript::SaveSnapshot(Ptr<CImage> pImage, const char* szFileName, const char* szParts)
{
	CArrayChars		aszParts;
	SInt32Vec2		sTopLeft;
	SInt32Vec2		sBottomRight;
	SInt32Vec2		sPartTopLeft;
	SInt32Vec2		sPartBottomRight;
	Ptr<CImage>		pPart;
	size			i;
	bool			bResult;

	if ((szParts == NULL) || (szParts[0] == '\0'))
	{
		return SavePNG(pImage, (char*)szFileName);
	}
	aszParts.Init();
	aszParts.Split(szParts, '+');
	bResult = true;
	for (i = 0; i < aszParts.NumElements(); i++)
	{
		if (!FindSnapshotPartSized(aszParts.GetText(i), &sPartTopLeft, &sPartBottomRight))
		{
			fprintf(stderr, "Snapshot: there is no %s to picture.\n", aszParts.GetText(i));
			bResult = false;
		}
		else if (i == 0)
		{
			sTopLeft = sPartTopLeft;
			sBottomRight = sPartBottomRight;
		}
		else
		{
			sTopLeft.x = (sPartTopLeft.x < sTopLeft.x) ? sPartTopLeft.x : sTopLeft.x;
			sTopLeft.y = (sPartTopLeft.y < sTopLeft.y) ? sPartTopLeft.y : sTopLeft.y;
			sBottomRight.x = (sPartBottomRight.x > sBottomRight.x) ? sPartBottomRight.x : sBottomRight.x;
			sBottomRight.y = (sPartBottomRight.y > sBottomRight.y) ? sPartBottomRight.y : sBottomRight.y;
		}
	}
	aszParts.Kill();
	if (!bResult)
	{
		return false;
	}

	//A margin round the parts, so a pane's edge isn't the picture's.
	sTopLeft.x = (sTopLeft.x > IDE_SNAPSHOT_MARGIN) ? sTopLeft.x - IDE_SNAPSHOT_MARGIN : 0;
	sTopLeft.y = (sTopLeft.y > IDE_SNAPSHOT_MARGIN) ? sTopLeft.y - IDE_SNAPSHOT_MARGIN : 0;
	sBottomRight.x = (sBottomRight.x + IDE_SNAPSHOT_MARGIN < (int32)pImage->GetWidth()) ? sBottomRight.x + IDE_SNAPSHOT_MARGIN : (int32)pImage->GetWidth();
	sBottomRight.y = (sBottomRight.y + IDE_SNAPSHOT_MARGIN < (int32)pImage->GetHeight()) ? sBottomRight.y + IDE_SNAPSHOT_MARGIN : (int32)pImage->GetHeight();

	pPart = OTMalloc<CImage>((uint32)(sBottomRight.x - sTopLeft.x), (uint32)(sBottomRight.y - sTopLeft.y), pImage);
	CImageCopier::Copy(pImage, pPart, 0, 0, sTopLeft.x, sTopLeft.y, sBottomRight.x, sBottomRight.y);
	return SavePNG(pPart, (char*)szFileName);
}


//////////////////////////////////////////////////////////////////////////
//
// A part as FindSnapshotPart finds it, cut to "@<height>" or
// "@<width>x<height>" after its name from its top left ("Explorer@300x200"):
// a pane taller or wider than what it shows.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEScript::FindSnapshotPartSized(const char* szPart, SInt32Vec2* psTopLeft, SInt32Vec2* psBottomRight)
{
	const char*	szAt;
	CChars		szName;
	bool		bResult;
	int			iWidth;
	int			iHeight;

	szAt = strchr(szPart, '@');
	if (szAt == NULL)
	{
		return FindSnapshotPart(szPart, psTopLeft, psBottomRight);
	}
	szName.Init();
	szName.AppendSubString(szPart, szAt);
	bResult = FindSnapshotPart(szName.Text(), psTopLeft, psBottomRight);
	szName.Kill();
	if (!bResult)
	{
		return false;
	}
	if (sscanf(&szAt[1], "%dx%d", &iWidth, &iHeight) == 2)
	{
		psBottomRight->x = (psTopLeft->x + iWidth < psBottomRight->x) ? psTopLeft->x + iWidth : psBottomRight->x;
	}
	else if (sscanf(&szAt[1], "%d", &iHeight) != 1)
	{
		return false;
	}
	psBottomRight->y = (psTopLeft->y + iHeight < psBottomRight->y) ? psTopLeft->y + iHeight : psBottomRight->y;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a part of the window is, its top left and the pixel after its
// bottom right: "editor" (the active document's dock group, a file's or a diff's, its tabs and its
// editor), "popup" (the last popup opened: a chooser, a menu, a list),
// "menubar", "toolbar", "window", "lines:<first>-<last>" (those lines of
// the active editor, from 1: from its gutter to the end of the longest,
// within what the editor shows), or a tool window by its dock pane's ID
// ("FindUsages", "Build"), with its group's tabs.  False if it isn't
// shown.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEScript::FindSnapshotPart(const char* szPart, SInt32Vec2* psTopLeft, SInt32Vec2* psBottomRight)
{
	Ptr<CComponent>		pComponent;
	Ptr<CDockPane>		pPane;
	Ptr<CWindow>		pWindow;
	Ptr<CTextArea>		pEditor;
	CInt32Rect			cLine;
	int					iFirst;
	int					iLast;
	int					iLine;
	int32				iRight;
	int32				iEnd;

	pWindow = mpcContent->GetWindow();
	if (strncmp(szPart, "lines:", 6) == 0)
	{
		if ((sscanf(&szPart[6], "%d-%d", &iFirst, &iLast) != 2) || (iFirst < 1) || (iLast < iFirst) || !HasActiveTab() ||
			!FindSnapshotPart("editor", psTopLeft, psBottomRight))
		{
			return false;
		}
		pEditor = mpcContent->GetDocuments()->GetEditor();
		pWindow->Layout();
		iRight = psTopLeft->x;
		for (iLine = iFirst; iLine <= iLast; iLine++)
		{
			if (!pEditor->GetLineBounds((size)(iLine - 1), &cLine))
			{
				return false;
			}
			if (iLine == iFirst)
			{
				psTopLeft->y = (pEditor->GetPosition().y + cLine.GetTop() > psTopLeft->y) ? pEditor->GetPosition().y + cLine.GetTop() : psTopLeft->y;
			}
			if (iLine == iLast)
			{
				psBottomRight->y = (pEditor->GetPosition().y + cLine.GetBottom() < psBottomRight->y) ? pEditor->GetPosition().y + cLine.GetBottom() : psBottomRight->y;
			}
			iEnd = pEditor->GetPosition().x + pEditor->GetPositionX(pEditor->GetLineEnd((size)(iLine - 1)), true);
			iRight = (iEnd > iRight) ? iEnd : iRight;
		}
		//A few characters' room after the longest line.
		psBottomRight->x = (iRight + IDE_SNAPSHOT_LINE_ROOM < psBottomRight->x) ? iRight + IDE_SNAPSHOT_LINE_ROOM : psBottomRight->x;
		return psBottomRight->y > psTopLeft->y;
	}
	else if (StringCompare(szPart, "window") == 0)
	{
		psTopLeft->Init(0, 0);
		psBottomRight->Init(pWindow->GetActualSize().x, pWindow->GetActualSize().y);
		return true;
	}
	else if (StringCompare(szPart, "editor") == 0)
	{
		//The active document's: a file's editor, or a diff.
		pPane = mpcContent->GetDock()->GetActiveDocument();
	}
	else if (StringCompare(szPart, "popup") == 0)
	{
		if (pWindow->NumPopups() > 0)
		{
			pComponent = pWindow->GetOpenPopup(pWindow->NumPopups() - 1);
		}
	}
	else if (StringCompare(szPart, "menubar") == 0)
	{
		pComponent = mpcContent->GetMenuBar();
	}
	else if (StringCompare(szPart, "toolbar") == 0)
	{
		pComponent = mpcContent->GetBuildConfigurations()->GetConfigurationBox()->GetParent();
	}
	else
	{
		pPane = mpcContent->GetDock()->GetPane(szPart);
	}

	if (pPane.IsNotNull())
	{
		pComponent = pPane->GetGroup();
	}
	if (pComponent.IsNull() || (pComponent->GetActualSize().x <= 0) || (pComponent->GetActualSize().y <= 0))
	{
		return false;
	}
	psTopLeft->Init(pComponent->GetPosition().x, pComponent->GetPosition().y);
	psBottomRight->Init(psTopLeft->x + pComponent->GetActualSize().x, psTopLeft->y + pComponent->GetActualSize().y);
	return true;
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
// shows is shown here, from the call the debugger's script posted
// (CIDEDebugging::RunPostedCommand).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::RunCommand(const char* szCommand)
{
	const SIDEScriptStep*	psStep;
	const char*				szOuterStep;
	int64					iStarted;

	psStep = FindCommandStep(szCommand);
	if (psStep == NULL)
	{
		SayScriptStepProblem(szCommand, "no step has that name");
		return;
	}
	szOuterStep = mszRunningStep;
	mszRunningStep = szCommand;
	iStarted = GetDebugMicroseconds();
	(this->*psStep->fStep)(GetIDEScriptStepArgument(szCommand, psStep->szName, psStep->bPrefix), mpcContent->GetDocuments()->GetActiveTab());
	PrintStepTime(szCommand, iStarted);
	mszRunningStep = szOuterStep;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a scripted step is a row's: the whole step is its name, or
// with bPrefix starts with it.  The IDE's steps' tables and the
// debugger's script's ask it.
//
//////////////////////////////////////////////////////////////////////////
bool IsIDEScriptStepNamed(const char* szStep, const char* szName, bool bPrefix)
{
	return bPrefix ? StringStartsWith(szStep, szName) : (StringCompare(szStep, szName) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The argument of a step a row named szName is (IsIDEScriptStepNamed):
// what follows the name if it is a prefix, else "".  The IDE's steps'
// functions and the debugger's script's are given it.
//
//////////////////////////////////////////////////////////////////////////
const char* GetIDEScriptStepArgument(const char* szStep, const char* szName, bool bPrefix)
{
	return bPrefix ? &szStep[strlen(szName)] : "";
}


//////////////////////////////////////////////////////////////////////////
//
// A place in a step's argument, <line>:<column>, each a number from 1:
// what follows it ("" if nothing does), NULL if szText doesn't start
// with one.
//
//////////////////////////////////////////////////////////////////////////
const char* ReadIDEScriptPlace(const char* szText, size* puiLine, size* puiColumn)
{
	char*	szEnd;
	size	uiLine;
	size	uiColumn;

	if ((*szText < '0') || (*szText > '9'))
	{
		return NULL;
	}
	uiLine = (size)strtoul(szText, &szEnd, 10);
	if ((*szEnd != ':') || (szEnd[1] < '0') || (szEnd[1] > '9'))
	{
		return NULL;
	}
	uiColumn = (size)strtoul(&szEnd[1], &szEnd, 10);
	if ((uiLine == 0) || (uiColumn == 0))
	{
		return NULL;
	}
	*puiLine = uiLine;
	*puiColumn = uiColumn;
	return szEnd;
}


//////////////////////////////////////////////////////////////////////////
//
// The row of a table of steps that szStep is: a row's name is the whole
// step, or with bPrefix what it starts with; a row that needs a file
// open (bTab) is passed over when none is (bFile false), and a later one
// may take it.  NULL if none does.
//
//////////////////////////////////////////////////////////////////////////
static const SIDEScriptStep* FindIDEScriptStep(const SIDEScriptStep* asSteps, size uiNumSteps, const char* szStep, bool bFile)
{
	size	i;

	for (i = 0; i < uiNumSteps; i++)
	{
		if ((!asSteps[i].bTab || bFile) && IsIDEScriptStepNamed(szStep, asSteps[i].szName, asSteps[i].bPrefix))
		{
			return &asSteps[i];
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The IDE's debug script command szCommand is, NULL if it isn't one
// (RunCommand).  The rows are in the order they are looked for; their
// functions are in IDEScriptCommands.cpp.
//
//////////////////////////////////////////////////////////////////////////
const SIDEScriptStep* CIDEScript::FindCommandStep(const char* szCommand)
{
	static const SIDEScriptStep	asSteps[] =
	{
		{ "edit:", true, false, &CIDEScript::CommandEdit },
		{ "goto:", true, false, &CIDEScript::CommandGoto },
		{ "find:", true, false, &CIDEScript::CommandFind },
		{ "replace:", true, false, &CIDEScript::CommandReplace },
		{ "findoptions:", true, false, &CIDEScript::CommandFindoptions },
		{ "finddialogopen:", true, false, &CIDEScript::CommandFinddialogopen },
		{ "finddialogclose", false, false, &CIDEScript::CommandFinddialogclose },
		{ "printreplacequestion", false, false, &CIDEScript::CommandPrintreplacequestion },
		{ "findselect:", true, false, &CIDEScript::CommandFindselect },
		{ "printstartup", false, false, &CIDEScript::CommandPrintstartup },
		{ "printuserfile", false, false, &CIDEScript::CommandPrintuserfile },
		{ "printworkspace", false, false, &CIDEScript::CommandPrintworkspace },
		{ "printfindpreview", false, false, &CIDEScript::CommandPrintfindpreview },
		{ "printfindtoolbar", false, false, &CIDEScript::CommandPrintfindtoolbar },
		{ "findtool:", true, false, &CIDEScript::CommandFindtool },
		{ "resultsmenu:", true, false, &CIDEScript::CommandResultsmenu },
		{ "resultsselect:", true, false, &CIDEScript::CommandResultsselect },
		{ "resultstool:", true, false, &CIDEScript::CommandResultstool },
		{ "resultstoolbar:", true, false, &CIDEScript::CommandResultstoolbar },
		{ "resultsempty:", true, false, &CIDEScript::CommandResultsempty },
		{ "resultsmenuclick:", true, false, &CIDEScript::CommandResultsmenuclick },
		{ "printresults:", true, false, &CIDEScript::CommandPrintresults },
		{ "printshownresults:", true, false, &CIDEScript::CommandPrintshownresults },
		{ "printfindparts", false, false, &CIDEScript::CommandPrintfindparts },
		{ "printfind", false, false, &CIDEScript::CommandPrintfind },
		{ "rename", false, false, &CIDEScript::CommandRename },
		{ "safedelete", false, false, &CIDEScript::CommandSafedelete },
		{ "introducefield", false, false, &CIDEScript::CommandIntroducefield },
		{ "introduceconstant", false, false, &CIDEScript::CommandIntroduceconstant },
		{ "introduceparameter", false, false, &CIDEScript::CommandIntroduceparameter },
		{ "introducevariable", false, false, &CIDEScript::CommandIntroducevariable },
		{ "pullmembersup", false, false, &CIDEScript::CommandPullmembersup },
		{ "pushmembersdown", false, false, &CIDEScript::CommandPushmembersdown },
		{ "extractsuperclass", false, false, &CIDEScript::CommandExtractsuperclass },
		{ "extractinterface", false, false, &CIDEScript::CommandExtractinterface },
		{ "extractclass", false, false, &CIDEScript::CommandExtractclass },
		{ "extracttemplateparameter", false, false, &CIDEScript::CommandExtracttemplateparameter },
		{ "convertmacro", false, false, &CIDEScript::CommandConvertmacro },
		{ "encapsulatefield", false, false, &CIDEScript::CommandEncapsulatefield },
		{ "extractmethod", false, false, &CIDEScript::CommandExtractmethod },
		{ "introducetypedef", false, false, &CIDEScript::CommandIntroducetypedef },
		{ "inlinevariable", false, false, &CIDEScript::CommandInlinevariable },
		{ "copyclass", false, false, &CIDEScript::CommandCopyclass },
		{ "moveclass", false, false, &CIDEScript::CommandMoveclass },
		{ "changesignature", false, false, &CIDEScript::CommandChangesignature },
		{ "closetab", false, false, &CIDEScript::CommandClosetab },
		{ "closeall", false, false, &CIDEScript::CommandCloseall },
		{ "exit", false, false, &CIDEScript::CommandExit },
		{ "gotosource", false, false, &CIDEScript::CommandGotosource },
		{ "switchfile", false, false, &CIDEScript::CommandSwitchfile },
		{ "printmenus", false, false, &CIDEScript::CommandPrintmenus },
		{ "printkeys", false, false, &CIDEScript::CommandPrintkeys },
		{ "printbuttons", false, false, &CIDEScript::CommandPrintbuttons },
		{ "command:", true, false, &CIDEScript::CommandCommand },
		{ "clickmenu:", true, false, &CIDEScript::CommandClickmenu },
		{ "printdiffs", false, false, &CIDEScript::CommandPrintdiffs },
		{ "printdifftext", false, false, &CIDEScript::CommandPrintdifftext },
		{ "printprojectfiles", false, false, &CIDEScript::CommandPrintprojectfiles },
		{ "printdiskfile:", true, false, &CIDEScript::CommandPrintdiskfile },
		{ "printdisklines:", true, false, &CIDEScript::CommandPrintdisklines },
		{ "diskwrite:", true, false, &CIDEScript::CommandDiskwrite },
		{ "diskdelete:", true, false, &CIDEScript::CommandDiskdelete },
		{ "diskreplace:", true, false, &CIDEScript::CommandDiskreplace },
		{ "waitexternal", false, false, &CIDEScript::CommandWaitexternal },
		{ "compareexternal", false, false, &CIDEScript::CommandCompareexternal },
		{ "waitcompare", false, false, &CIDEScript::CommandWaitcompare },
		{ "printexternal", false, false, &CIDEScript::CommandPrintexternal },
		{ "printgit", false, false, &CIDEScript::CommandPrintgit },
		{ "committick:", true, false, &CIDEScript::CommandCommittick },
		{ "commitselect:", true, false, &CIDEScript::CommandCommitselect },
		{ "commitmessage:", true, false, &CIDEScript::CommandCommitmessage },
		{ "commitamend", false, false, &CIDEScript::CommandCommitamend },
		{ "commitrun", false, false, &CIDEScript::CommandCommitrun },
		{ "commitpush", false, false, &CIDEScript::CommandCommitpush },
		{ "commitcommand:", true, false, &CIDEScript::CommandCommitcommand },
		{ "printcommit", false, false, &CIDEScript::CommandPrintcommit },
		{ "printgitconsole", false, false, &CIDEScript::CommandPrintgitconsole },
		{ "logfilter:", true, false, &CIDEScript::CommandLogfilter },
		{ "logselect:", true, false, &CIDEScript::CommandLogselect },
		{ "logfile:", true, false, &CIDEScript::CommandLogfile },
		{ "logcommand:", true, false, &CIDEScript::CommandLogcommand },
		{ "historyselect:", true, false, &CIDEScript::CommandHistoryselect },
		{ "historycommand:", true, false, &CIDEScript::CommandHistorycommand },
		{ "branchselect:", true, false, &CIDEScript::CommandBranchselect },
		{ "branchmenu:", true, false, &CIDEScript::CommandBranchmenu },
		{ "printbranches", false, false, &CIDEScript::CommandPrintbranches },
		{ "printhistory", false, false, &CIDEScript::CommandPrinthistory },
		{ "printlog", false, false, &CIDEScript::CommandPrintlog },
		{ "printlogcommit", false, false, &CIDEScript::CommandPrintlogcommit },
		{ "rungit:", true, false, &CIDEScript::CommandRungit },
		{ "printedits", false, false, &CIDEScript::CommandPrintedits },
		{ "printspans", false, false, &CIDEScript::CommandPrintspans },
		{ "configuration:", true, false, &CIDEScript::CommandConfiguration },
		{ "waitindex", false, false, &CIDEScript::CommandWaitindex },
		{ "printconfig", false, false, &CIDEScript::CommandPrintconfig },
		{ "configurationbox", false, false, &CIDEScript::CommandConfigurationbox },
		{ "toolbarchoose:", true, false, &CIDEScript::CommandToolbarchoose },
		{ "contextsubmenu:", true, false, &CIDEScript::CommandContextsubmenu },
		{ "dock:", true, false, &CIDEScript::CommandDock },
		{ "printkeymap", false, false, &CIDEScript::CommandPrintkeymap },
		{ "printproblems", false, false, &CIDEScript::CommandPrintproblems },
		{ "printindexing", false, false, &CIDEScript::CommandPrintindexing },
		{ "printindexingthreads", false, false, &CIDEScript::CommandPrintindexingthreads },
		{ "printfontsize", false, false, &CIDEScript::CommandPrintfontsize },
		{ "printkeyrepeat", false, false, &CIDEScript::CommandPrintkeyrepeat },
		{ "printsettings", false, false, &CIDEScript::CommandPrintsettings },
		{ "printbuild", false, false, &CIDEScript::CommandPrintbuild },
		{ "printanalysis", false, false, &CIDEScript::CommandPrintanalysis },
		{ "printstatus", false, false, &CIDEScript::CommandPrintstatus },
		{ "printpath:", true, false, &CIDEScript::CommandPrintpath },
		{ "printrunconfigurations", false, false, &CIDEScript::CommandPrintrunconfigurations },
		{ "printsystem", false, false, &CIDEScript::CommandPrintsystem },
		{ "printrun", false, false, &CIDEScript::CommandPrintrun },
		{ "printexplorer", false, false, &CIDEScript::CommandPrintexplorer },
		{ "printtabs", false, false, &CIDEScript::CommandPrinttabs },
		{ "tabmenu", false, false, &CIDEScript::CommandTabmenu },
		{ "diffmenu", false, false, &CIDEScript::CommandDiffmenu },
		{ "contextmenu", false, false, &CIDEScript::CommandContextmenu },
	};

	return FindIDEScriptStep(asSteps, sizeof(asSteps) / sizeof(SIDEScriptStep), szCommand, HasActiveTab());
}


//////////////////////////////////////////////////////////////////////////
//
// The step of HCP65_IDE_EDIT szStep is, NULL if it isn't one
// (RunEditStep): the editor's, then the usages and duplicates', the
// output tabs', then what is printed, the pointer, keys and the rest.
// Their functions are in IDEScriptEdit.cpp, IDEScriptUsages.cpp,
// IDEScriptOutput.cpp and IDEScriptView.cpp.
//
//////////////////////////////////////////////////////////////////////////
const SIDEScriptStep* CIDEScript::FindEditStep(const char* szStep, bool bFile)
{
	const SIDEScriptStep*	psStep;

	static const SIDEScriptStep	asEditSteps[] =
	{
		{ "open:", true, false, &CIDEScript::EditOpen },
		{ "replace:", true, true, &CIDEScript::EditReplace },
		{ "replacefile:", true, true, &CIDEScript::EditReplacefile },
		{ "type:", true, true, &CIDEScript::EditType },
		{ "undo", false, true, &CIDEScript::EditUndo },
		{ "redo", false, true, &CIDEScript::EditRedo },
		{ "renamefilesearch:", true, false, &CIDEScript::EditRenamefilesearch },
		{ "renamefile:", true, true, &CIDEScript::EditRenamefile },
		{ "renamefilerelated:", true, true, &CIDEScript::EditRenamefilerelated },
		{ "printcheckerrors", false, true, &CIDEScript::EditPrintcheckerrors },
		{ "printincludes", false, true, &CIDEScript::EditPrintincludes },
		{ "renamesearch:", true, false, &CIDEScript::EditRenamesearch },
		{ "selecttext:", true, true, &CIDEScript::EditSelecttext },
		{ "generatedefinition", false, false, &CIDEScript::EditGeneratedefinition },
		{ "generatedeclaration", false, false, &CIDEScript::EditGeneratedeclaration },
		{ "movedefinitionout", false, false, &CIDEScript::EditMovedefinitionout },
		{ "movedefinitionin", false, false, &CIDEScript::EditMovedefinitionin },
		{ "pullable", false, false, &CIDEScript::EditPullable },
		{ "pushable", false, false, &CIDEScript::EditPushable },
		{ "pullup:", true, false, &CIDEScript::EditPullup },
		{ "pullupanyway:", true, false, &CIDEScript::EditPullupanyway },
		{ "pushdown:", true, false, &CIDEScript::EditPushdown },
		{ "pushdownanyway:", true, false, &CIDEScript::EditPushdownanyway },
		{ "movablefunction", false, false, &CIDEScript::EditMovablefunction },
		{ "movefunction:", true, false, &CIDEScript::EditMovefunction },
		{ "extractsuperclass:", true, false, &CIDEScript::EditExtractsuperclass },
		{ "extractinterface:", true, false, &CIDEScript::EditExtractinterface },
		{ "extractclass:", true, false, &CIDEScript::EditExtractclass },
		{ "removetemplateparameter", false, false, &CIDEScript::EditRemovetemplateparameter },
		{ "templateparameter", false, false, &CIDEScript::EditTemplateparameter },
		{ "extracttemplate:", true, false, &CIDEScript::EditExtracttemplate },
		{ "inlinableconstant", false, false, &CIDEScript::EditInlinableconstant },
		{ "inlineconstant", false, false, &CIDEScript::EditInlineconstant },
		{ "inlineconstant:this", false, false, &CIDEScript::EditInlineconstantThis },
		{ "unifynames", false, false, &CIDEScript::EditUnifynames },
		{ "contextactions", false, false, &CIDEScript::EditContextactions },
		{ "functiontomember", false, false, &CIDEScript::EditFunctiontomember },
		{ "membertofunction", false, false, &CIDEScript::EditMembertofunction },
		{ "makeconst", false, false, &CIDEScript::EditMakeconst },
		{ "makeconst:", true, false, &CIDEScript::EditMakeconstArg },
		{ "makestatic", false, false, &CIDEScript::EditMakestatic },
		{ "templateinterface", false, false, &CIDEScript::EditTemplateinterface },
		{ "templateinterface:comment", false, false, &CIDEScript::EditTemplateinterfaceComment },
		{ "templateinterface:class:", true, false, &CIDEScript::EditTemplateinterfaceClass },
		{ "templateinterface:derive:", true, false, &CIDEScript::EditTemplateinterfaceDerive },
		{ "enumtoclass:nocasts", false, false, &CIDEScript::EditEnumtoclassNocasts },
		{ "convertableenum", false, false, &CIDEScript::EditConvertableenum },
		{ "enumtoclass", false, false, &CIDEScript::EditEnumtoclass },
		{ "pointertoreference", false, false, &CIDEScript::EditPointertoreference },
		{ "referencetopointer", false, false, &CIDEScript::EditReferencetopointer },
		{ "removevariable", false, false, &CIDEScript::EditRemovevariable },
		{ "removevariable:", true, false, &CIDEScript::EditRemovevariableArg },
		{ "macro", false, false, &CIDEScript::EditMacro },
		{ "macroconvert", false, false, &CIDEScript::EditMacroconvert },
		{ "macroenum:", true, false, &CIDEScript::EditMacroenum },
		{ "macroinline:", true, false, &CIDEScript::EditMacroinline },
		{ "includes", false, false, &CIDEScript::EditIncludes },
		{ "optimiseincludes", false, false, &CIDEScript::EditOptimiseincludes },
		{ "printincludesettings", false, false, &CIDEScript::EditPrintincludesettings },
		{ "encapsulable", false, false, &CIDEScript::EditEncapsulable },
		{ "encapsulate:", true, false, &CIDEScript::EditEncapsulate },
		{ "inlinablefunction", false, false, &CIDEScript::EditInlinablefunction },
		{ "inlinefunction:", true, false, &CIDEScript::EditInlinefunction },
		{ "mergeable", false, false, &CIDEScript::EditMergeable },
		{ "mergecopies", false, false, &CIDEScript::EditMergecopies },
		{ "mergecopies:", true, false, &CIDEScript::EditMergecopies },
		{ "extractable", false, false, &CIDEScript::EditExtractable },
		{ "extract:", true, false, &CIDEScript::EditExtract },
		{ "extractpointers:", true, false, &CIDEScript::EditExtractpointers },
		{ "extractstatic:", true, false, &CIDEScript::EditExtractstatic },
		{ "extractduplicates:", true, false, &CIDEScript::EditExtractduplicates },
		{ "extractliterals:", true, false, &CIDEScript::EditExtractliterals },
		{ "typedefable", false, false, &CIDEScript::EditTypedefable },
		{ "typedef:", true, false, &CIDEScript::EditTypedef },
		{ "typedefone:", true, false, &CIDEScript::EditTypedefone },
		{ "typedeffiles:", true, false, &CIDEScript::EditTypedeffiles },
		{ "inlinable", false, false, &CIDEScript::EditInlinable },
		{ "inlinevariable", false, false, &CIDEScript::EditInlinevariable },
		{ "inlinevariable:anyway", false, false, &CIDEScript::EditInlinevariableAnyway },
		{ "movablenamespace", false, false, &CIDEScript::EditMovablenamespace },
		{ "movetonamespace:", true, false, &CIDEScript::EditMovetonamespace },
		{ "movetonamespaceusings:", true, false, &CIDEScript::EditMovetonamespaceusings },
		{ "movetonamespacealone:", true, false, &CIDEScript::EditMovetonamespacealone },
		{ "copyclass:", true, false, &CIDEScript::EditCopyclass },
		{ "movableclass", false, false, &CIDEScript::EditMovableclass },
		{ "moveclass:", true, false, &CIDEScript::EditMoveclass },
		{ "printlabel", false, false, &CIDEScript::EditPrintlabel },
		{ "changeable", false, false, &CIDEScript::EditChangeable },
		{ "changesignature:", true, false, &CIDEScript::EditChangesignature },
		{ "changesignatureanyway:", true, false, &CIDEScript::EditChangesignatureanyway },
		{ "introducecandidates", false, false, &CIDEScript::EditIntroducecandidates },
		{ "introducechoose:", true, false, &CIDEScript::EditIntroducechoose },
		{ "introducefield:", true, false, &CIDEScript::EditIntroducefield },
		{ "introducefieldinit:", true, false, &CIDEScript::EditIntroducefieldinit },
		{ "introduceconstant:", true, false, &CIDEScript::EditIntroduceconstant },
		{ "introduceconstantfile:", true, false, &CIDEScript::EditIntroduceconstantfile },
		{ "introduceparameter:", true, false, &CIDEScript::EditIntroduceparameter },
		{ "introduceparameterkeep:", true, false, &CIDEScript::EditIntroduceparameterkeep },
		{ "introduciblekinds", false, false, &CIDEScript::EditIntroduciblekinds },
		{ "introducible", false, false, &CIDEScript::EditIntroducible },
		{ "introduce:", true, false, &CIDEScript::EditIntroduce },
		{ "introduceone:", true, false, &CIDEScript::EditIntroduceone },
		{ "fixfinding:", true, false, &CIDEScript::EditFixfinding },
		{ "printfixes", false, false, &CIDEScript::EditPrintfixes },
		{ "fixall:", true, false, &CIDEScript::EditFixall },
		{ "printnotfixed", false, false, &CIDEScript::EditPrintnotfixed },
		{ "safedeletesearch:", true, false, &CIDEScript::EditSafedeletesearch },
		{ "safedeletable", false, false, &CIDEScript::EditSafedeletable },
		{ "safedelete", false, false, &CIDEScript::EditSafedelete },
		{ "safedelete:anyway", false, false, &CIDEScript::EditSafedeleteAnyway },
		{ "renamable", false, false, &CIDEScript::EditRenamable },
		{ "rename:", true, false, &CIDEScript::EditRename },
	};

	static const SIDEScriptStep	asUsagesSteps[] =
	{
		{ "usages", false, false, &CIDEScript::UsagesUsages },
		{ "references", false, false, &CIDEScript::UsagesReferences },
		{ "printusages", false, false, &CIDEScript::UsagesPrintusages },
		{ "usagepreview", false, false, &CIDEScript::UsagesUsagepreview },
		{ "usagepreview:", true, false, &CIDEScript::UsagesUsagepreviewArg },
		{ "usagesingleclick:", true, false, &CIDEScript::UsagesUsagesingleclick },
		{ "usagescope:", true, false, &CIDEScript::UsagesUsagescope },
		{ "duplicates", false, false, &CIDEScript::UsagesDuplicates },
		{ "printduplicates", false, false, &CIDEScript::UsagesPrintduplicates },
		{ "duplicatescope:", true, false, &CIDEScript::UsagesDuplicatescope },
		{ "duplicatesize:", true, false, &CIDEScript::UsagesDuplicatesize },
		{ "printduplicatesettings", false, false, &CIDEScript::UsagesPrintduplicatesettings },
		{ "duplicateopen", false, false, &CIDEScript::UsagesDuplicateopen },
		{ "usagesonly", false, false, &CIDEScript::UsagesUsagesonly },
		{ "usagescopemenu", false, false, &CIDEScript::UsagesUsagescopemenu },
		{ "usagescopemenu:", true, false, &CIDEScript::UsagesUsagescopemenuArg },
		{ "usagetabs", false, false, &CIDEScript::UsagesUsagetabs },
		{ "findtabs", false, false, &CIDEScript::UsagesFindtabs },
		{ "findtab:", true, false, &CIDEScript::UsagesFindtab },
		{ "usagetab:", true, false, &CIDEScript::UsagesUsagetab },
		{ "usageclosetab:", true, false, &CIDEScript::UsagesUsageclosetab },
		{ "usagetoolbar", false, false, &CIDEScript::UsagesUsagetoolbar },
		{ "usagetool:", true, false, &CIDEScript::UsagesUsagetool },
		{ "usageparts", false, false, &CIDEScript::UsagesUsageparts },
		{ "usagegroups:", true, false, &CIDEScript::UsagesUsagegroups },
		{ "focus:", true, false, &CIDEScript::UsagesFocus },
	};

	static const SIDEScriptStep	asOutputSteps[] =
	{
		{ "problems:", true, false, &CIDEScript::OutputProblems },
		{ "problemsopen:", true, false, &CIDEScript::OutputProblemsopen },
		{ "inspectionsclose", false, false, &CIDEScript::OutputInspectionsclose },
		{ "printinspectiondetail", false, false, &CIDEScript::OutputPrintinspectiondetail },
		{ "inspectionfix", false, false, &CIDEScript::OutputInspectionfix },
		{ "inspectionsuppress", false, false, &CIDEScript::OutputInspectionsuppress },
		{ "inspectionlink:", true, false, &CIDEScript::ViewInspectionlink },
		{ "inspectionlinkmenu:", true, false, &CIDEScript::ViewInspectionlinkmenu },
		{ "inspectionlinkclick:", true, false, &CIDEScript::ViewInspectionlinkclick },
		{ "analysisdelay:", true, false, &CIDEScript::OutputAnalysisdelay },
		{ "todo:", true, false, &CIDEScript::OutputTodo },
		{ "printtodocolours", false, false, &CIDEScript::OutputPrinttodocolours },
		{ "outputmenuclick:", true, false, &CIDEScript::OutputOutputmenuclick },
		{ "claudemenu", false, false, &CIDEScript::OutputClaudemenu },
		{ "outputcaret:", true, false, &CIDEScript::OutputOutputcaret },
		{ "outputmenu:", true, false, &CIDEScript::OutputOutputmenu },
		{ "outputdoubleclick:", true, false, &CIDEScript::OutputOutputdoubleclick },
		{ "printoutputcolours:", true, false, &CIDEScript::OutputPrintoutputcolours },
		{ "outputappend:", true, false, &CIDEScript::OutputOutputappend },
	};

	static const SIDEScriptStep	asViewSteps[] =
	{
		{ "printchooser", false, false, &CIDEScript::ViewPrintchooser },
		{ "printcrumbs", false, true, &CIDEScript::ViewPrintcrumbs },
		{ "crumbclick:", true, true, &CIDEScript::ViewCrumbclick },
		{ "printsticky", false, true, &CIDEScript::ViewPrintsticky },
		{ "stickyclick:", true, true, &CIDEScript::ViewStickyclick },
		{ "printstructure", false, false, &CIDEScript::ViewPrintstructure },
		{ "structureclick:", true, false, &CIDEScript::ViewStructureclick },
		{ "structure:sort", false, false, &CIDEScript::ViewStructureSort },
		{ "structure:fields", false, false, &CIDEScript::ViewStructureFields },
		{ "structure:macros", false, false, &CIDEScript::ViewStructureMacros },
		{ "printfindbar", false, true, &CIDEScript::ViewPrintfindbar },
		{ "findbar:", true, true, &CIDEScript::ViewFindbar },
		{ "printline:", true, true, &CIDEScript::ViewPrintline },
		{ "glyphclick:", true, true, &CIDEScript::ViewGlyphclick },
		{ "printglyphs", false, true, &CIDEScript::ViewPrintglyphs },
		{ "selectto:", true, true, &CIDEScript::ViewSelectto },
		{ "printmarks", false, true, &CIDEScript::ViewPrintmarks },
		{ "printproblemmarks", false, true, &CIDEScript::ViewPrintproblemmarks },
		{ "overrideclick:", true, true, &CIDEScript::ViewOverrideclick },
		{ "gotolist:", true, false, &CIDEScript::ViewGotolist },
		{ "printclipboard", false, false, &CIDEScript::ViewPrintclipboard },
		{ "printfindselected", false, false, &CIDEScript::ViewPrintfindselected },
		{ "printhierarchy", false, false, &CIDEScript::ViewPrinthierarchy },
		{ "printclassdiagram", false, false, &CIDEScript::ViewPrintclassdiagram },
		{ "classdiagramclick:", true, false, &CIDEScript::ViewClassdiagramclick },
		{ "classdiagramhover:", true, false, &CIDEScript::ViewClassdiagramhover },
		{ "classdiagrammove:", true, false, &CIDEScript::ViewClassdiagrammove },
		{ "classdiagramclose", false, false, &CIDEScript::ViewClassdiagramclose },
		{ "classdiagramtool:", true, false, &CIDEScript::ViewClassdiagramtool },
		{ "hierarchyexpand:", true, false, &CIDEScript::ViewHierarchyexpand },
		{ "hierarchytool:", true, false, &CIDEScript::ViewHierarchytool },
		{ "printhierarchytoolbar", false, false, &CIDEScript::ViewPrinthierarchytoolbar },
		{ "hierarchyscopemenu", false, false, &CIDEScript::ViewHierarchyscopemenu },
		{ "hierarchyscopemenu:", true, false, &CIDEScript::ViewHierarchyscopemenuArg },
		{ "hierarchytabs", false, false, &CIDEScript::ViewHierarchytabs },
		{ "printinfo", false, false, &CIDEScript::ViewPrintinfo },
		{ "pointer:", true, false, &CIDEScript::ViewPointer },
		{ "linkhover:", true, true, &CIDEScript::ViewLinkhover },
		{ "printcompletion", false, false, &CIDEScript::ViewPrintcompletion },
		{ "tiphover:", true, true, &CIDEScript::ViewTiphover },
		{ "docpress:", true, false, &CIDEScript::ViewDocpress },
		{ "printtoolwindows", false, false, &CIDEScript::ViewPrinttoolwindows },
		{ "printrecent", false, false, &CIDEScript::ViewPrintrecent },
		{ "switcher:hold", false, false, &CIDEScript::ViewSwitcherHold },
		{ "switcher:close", false, false, &CIDEScript::ViewSwitcherClose },
		{ "switcher:release", false, false, &CIDEScript::ViewSwitcherRelease },
		{ "printbookmarks", false, false, &CIDEScript::ViewPrintbookmarks },
		{ "scroll:", true, false, &CIDEScript::ViewScroll },
		{ "printpreview", false, true, &CIDEScript::ViewPrintpreview },
		{ "previewlink:", true, true, &CIDEScript::ViewPreviewlink },
		{ "previewscroll:", true, true, &CIDEScript::ViewPreviewscroll },
		{ "printprompt", false, false, &CIDEScript::ViewPrintprompt },
		{ "printoutline", false, true, &CIDEScript::ViewPrintoutline },
		{ "chooserbutton", false, false, &CIDEScript::ViewChooserbutton },
		{ "claudeclick:", true, false, &CIDEScript::ViewClaudeclick },
		{ "claudetype:", true, false, &CIDEScript::ViewClaudetype },
		{ "printclaude", false, false, &CIDEScript::ViewPrintclaude },
		{ "printselected", false, false, &CIDEScript::ViewPrintselected },
		{ "presseditor", false, true, &CIDEScript::ViewPresseditor },
		{ "printrows", false, false, &CIDEScript::ViewPrintrows },
		{ "timeusagetree", false, false, &CIDEScript::ViewTimeusagetree },
		{ "printpopup", false, false, &CIDEScript::ViewPrintpopup },
		{ "printhistory", false, false, &CIDEScript::ViewPrinthistory },
		{ "printoccurrences", false, false, &CIDEScript::ViewPrintoccurrences },
		{ "press:", true, false, &CIDEScript::ViewPress },
		{ "release:", true, false, &CIDEScript::ViewRelease },
		{ "tap:", true, false, &CIDEScript::ViewTap },
		{ "printview", false, true, &CIDEScript::ViewPrintview },
		{ "printclipboardhistory", false, false, &CIDEScript::ViewPrintclipboardhistory },
		{ "keys:", true, false, &CIDEScript::ViewKeys },
		{ "printbox", false, true, &CIDEScript::ViewPrintbox },
		{ "extend", false, true, &CIDEScript::ViewExtend },
		{ "shrink", false, true, &CIDEScript::ViewShrink },
		{ "printcaretusages", false, false, &CIDEScript::ViewPrintcaretusages },
		{ "printselection", false, false, &CIDEScript::ViewPrintselection },
		{ "select:", true, false, &CIDEScript::ViewSelect },
		{ "key:", true, false, &CIDEScript::ViewKey },
		{ "explorer", false, false, &CIDEScript::ViewExplorer },
		{ "explorerselect:", true, false, &CIDEScript::ViewExplorerselect },
		{ "explorermenu", false, false, &CIDEScript::ViewExplorermenu },
		{ "explorerspacemenu", false, false, &CIDEScript::ViewExplorerspacemenu },
		{ "caret:", true, false, &CIDEScript::ViewCaret },
		{ "doubleclick:", true, false, &CIDEScript::ViewDoubleclick },
		{ "tripleclick:", true, false, &CIDEScript::ViewTripleclick },
		{ "controlclick:", true, false, &CIDEScript::ViewControlclick },
		{ "gutterclick:", true, false, &CIDEScript::ViewGutterclick },
		{ "shiftgutterclick:", true, false, &CIDEScript::ViewShiftgutterclick },
		{ "guttermenu:", true, false, &CIDEScript::ViewGuttermenu },
		{ "guttermenuclick:", true, false, &CIDEScript::ViewGuttermenuclick },
		{ "changebarclick:", true, false, &CIDEScript::ViewChangebarclick },
		{ "annotationclick:", true, false, &CIDEScript::ViewAnnotationclick },
		{ "annotationtip:", true, false, &CIDEScript::ViewAnnotationtip },
		{ "annotationmenu:", true, false, &CIDEScript::ViewAnnotationmenu },
		{ "printannotations", false, false, &CIDEScript::ViewPrintannotations },
		{ "dragtext:", true, false, &CIDEScript::ViewDragtext },
		{ "reindexall", false, false, &CIDEScript::ViewReindexall },
		{ "saveall", false, false, &CIDEScript::ViewSaveall },
		{ "undoall", false, false, &CIDEScript::ViewUndoall },
		{ "redoall", false, false, &CIDEScript::ViewRedoall },
		{ "print", false, false, &CIDEScript::ViewPrint },
	};

	psStep = FindIDEScriptStep(asEditSteps, sizeof(asEditSteps) / sizeof(SIDEScriptStep), szStep, bFile);
	if (psStep == NULL)
	{
		psStep = FindIDEScriptStep(asUsagesSteps, sizeof(asUsagesSteps) / sizeof(SIDEScriptStep), szStep, bFile);
	}
	if (psStep == NULL)
	{
		psStep = FindIDEScriptStep(asOutputSteps, sizeof(asOutputSteps) / sizeof(SIDEScriptStep), szStep, bFile);
	}
	if (psStep == NULL)
	{
		psStep = FindIDEScriptStep(asViewSteps, sizeof(asViewSteps) / sizeof(SIDEScriptStep), szStep, bFile);
	}
	return psStep;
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
// The item called szItem of an open menu clicked, if it is enabled; one in
// a sub menu, which opens, by "<sub menu>/<item>".
//
//////////////////////////////////////////////////////////////////////////
bool CIDEScript::ClickMenuItem(Ptr<CMenuContainer> pMenu, const char* szItem)
{
	Ptr<CMenuItem>	pItem;
	size			i;
	size			uiLength;

	if (pMenu.IsNull() || !pMenu->IsOpen())
	{
		return false;
	}
	for (i = 0; i < pMenu->NumItems(); i++)
	{
		pItem = pMenu->GetItem(i);
		if (pItem.IsNull() || !pItem->IsEnabled())
		{
			continue;
		}
		uiLength = strlen(pItem->GetText());
		if (pItem->HasSubMenu() && (strncmp(szItem, pItem->GetText(), uiLength) == 0) && (szItem[uiLength] == '/'))
		{
			pMenu->OpenSubMenu(pMenu->GetItemRow(pItem), false);
			return ClickMenuItem(pItem->GetSubMenu(), &szItem[uiLength + 1]);
		}
		if (StringCompare(pItem->GetText(), szItem) == 0)
		{
			pMenu->Click(pItem);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The results pane of the tool window a step names before its ':' or its
// end, by its name (CIDEResultsWindow::GetResultsWindowName): usages,
// find, duplicates, hierarchy, bookmarks, problems, inspections...
//
//////////////////////////////////////////////////////////////////////////
Ptr<CIDEResultsPane> CIDEScript::FindResultsPane(const char* szWindow)
{
	CIDEResultsWindow*	apcWindows[IDE_NUM_RESULTS_WINDOWS];
	size				uiWindows;
	size				i;
	const char*			szName;

	uiWindows = mpcContent->GetResultsWindows(apcWindows);
	for (i = 0; i < uiWindows; i++)
	{
		szName = apcWindows[i]->GetResultsWindowName();
		if ((strncmp(szWindow, szName, strlen(szName)) == 0) && ((szWindow[strlen(szName)] == '\0') || (szWindow[strlen(szName)] == ':')))
		{
			return apcWindows[i]->GetResultsPane();
		}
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
	if (StringCompare(aszParts.GetText(0), "Editor") == 0)
	{
		pMenu = mpcContent->GetEditorMenu();
	}
	else if (StringCompare(aszParts.GetText(0), "Explorer") == 0)
	{
		pMenu = mpcContent->GetSolutions()->GetExplorerMenu();
	}
	for (i = 0; pMenu.IsNull() && (i < mpcContent->GetMenuBar()->NumMenus()); i++)
	{
		if (StringCompare(mpcContent->GetMenuBar()->GetItem(i)->GetCaption(), aszParts.GetText(0)) == 0)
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
			if (StringCompare(pMenu->GetItem(i)->GetText(), aszParts.GetText(j)) == 0)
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
// Solution Explorer's bold rows, and the tool Start would run.  A row is
// bold if its font is the bold one in any colour: a project with a
// changed file has a font too, the modified colour, and isn't bold.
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
	Ptr<CFont>					pFont;
	Ptr<CFontColours>			pBold;

	pcWorkspace = mpcContent->GetWorkspace();
	for (i = 0; i < pcWorkspace->NumSolutions(); i++)
	{
		pcSolution = pcWorkspace->GetSolution(i);
		printf("Startup project of %s: [%s] of %d applications%s\n", pcSolution->mcSolution.GetName(), pcSolution->GetStartupProjectName(), (int)pcSolution->NumApplications(), pcSolution->mszStartupProject.Empty() ? "" : " (chosen)");
	}
	pTree = mpcContent->GetSolutions()->GetExplorer()->GetTree();
	pBold = mpcContent->GetBoldColours();
	for (iNode = 0; iNode < pTree->NumNodes(); iNode++)
	{
		pFont = pTree->GetNodeFont(iNode);
		if (pFont.IsNotNull() && pBold.IsNotNull() && (StringCompare(pFont->GetFontName(), pBold->GetWhite()->GetFontName()) == 0) &&
			(mpcContent->GetSolutions()->GetExplorer()->GetNode(iNode)->eType == SENT_Project))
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
// file, 5 the open files, 6 the class the caret is in and 7 the
// uncommitted files.
//
//////////////////////////////////////////////////////////////////////////
EIDEScope CIDEScript::GetScriptScope(const char* szScope)
{
	static const EIDEScope	aeScopes[] = { IS_Solution, IS_Project, IS_Directory, IS_StartupSolution, IS_CurrentFile, IS_OpenFiles, IS_ThisClass, IS_Uncommitted };
	int						iScope;

	iScope = atoi(szScope);
	return ((iScope >= 0) && (iScope < IS_Count)) ? aeScopes[iScope] : IS_Solution;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of a tab's scroll bars' marks are one source's: its editor's,
// and its preview's if it has one.
//
//////////////////////////////////////////////////////////////////////////
size CountScrollMarks(Ptr<CIDEEditorTab> pTab, uint16 uiSource)
{
	size	uiCount;

	uiCount = CountScrollBarMarks(pTab->GetPane()->GetScrollBar(SBO_Vertical), uiSource);
	if (pTab->GetPreview().IsNotNull())
	{
		uiCount += CountScrollBarMarks(pTab->GetPreview()->GetView()->GetScrollPane()->GetScrollBar(SBO_Vertical), uiSource);
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of a scroll bar's marks are one source's.
//
//////////////////////////////////////////////////////////////////////////
size CountScrollBarMarks(Ptr<CScrollBar> pBar, uint16 uiSource)
{
	size	uiCount;
	size	i;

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
	pFindInFiles->msQuery.bMatchCase = (memchr(szOptions, 'c', (size)(szText - szOptions)) != NULL);
	pFindInFiles->msQuery.bWholeWords = (memchr(szOptions, 'w', (size)(szText - szOptions)) != NULL);
	pFindInFiles->msQuery.bRegex = (memchr(szOptions, 'r', (size)(szText - szOptions)) != NULL);
	pFindInFiles->msQuery.szFileMask.Set((getenv("HCP65_IDE_FIND_MASK") != NULL) ? getenv("HCP65_IDE_FIND_MASK") : "");
	bReplace = getenv("HCP65_IDE_FIND_REPLACE") != NULL;
	if (bReplace)
	{
		pFindInFiles->mszReplace.Set(getenv("HCP65_IDE_FIND_REPLACE"));
	}
	pFindInFiles->msQuery.szText.Set(&szText[1]);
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
	printf("Preview: %s line %d of %d\n", FindPathFileName(pFind->GetPreviewTitle()), (int)pPreview->FindLine(pPreview->GetCaretPosition()) + 1, (int)pPreview->NumLines());
	printf("Preview header: %s\n", pFind->GetCodePreview()->GetShownTitle());

	if (pFind->Approve() && pFindInFiles->OpenFindChoice() && mpcContent->GetDocuments()->GetCaretPlace(&iLine, &iColumn))
	{
		printf("Opened %s %d:%d\n", FindPathFileName(mpcContent->GetDocuments()->GetActiveTab()->GetFileName()), iLine + 1, iColumn + 1);
	}
	pFindInFiles->mpDialog = NULL;
	pFind = NULL;

	iStart = GetDebugTickCount();
	printf("Find window: %d results in %d ms\n", (int)pFindInFiles->OpenInFindWindow(bReplace), (int)(GetDebugTickCount() - iStart));
	PrintTree(mpcContent->GetFindWindow()->GetFindTree(), 12);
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
	ClickToolbarButton(pPane->GetToolbar(), szCaption);
}


//////////////////////////////////////////////////////////////////////////
//
// The button of pToolbar whose command has szCaption is clicked.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::ClickToolbarButton(Ptr<CToolbar> pToolbar, const char* szCaption)
{
	size	i;

	for (i = 0; i < pToolbar->NumCommandButtons(); i++)
	{
		if (StringCompare(pToolbar->GetCommandButton(i)->GetCommand()->GetCaption(), szCaption) == 0)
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
	for (i = 0; (i < 2000) && mpcContent->GetEditedFiles()->IsHighlightingPreview(); i++)
	{
		ThreadSleep(5);
		mpcContent->GetEditedFiles()->UpdateEditedTabs(GetDebugTickCount());
	}
	pCode = pPane->GetPreview()->GetTextArea();
	uiLine = pCode->FindLine(pCode->GetCaretPosition());
	szLine.Init();
	szLine.AppendSubString(pCode->GetText(), pCode->GetLineStart(uiLine), pCode->GetLineEnd(uiLine));
	szLine.StripWhitespace();
	printf("Preview: %s line %d of %d [%s] %s\n", FindPathFileName(pPane->GetPreview()->GetTitle()), (int)uiLine + 1, (int)pCode->NumLines(), szLine.Text(), (pCode->NumSpans() > 0) ? "coloured" : "plain");
	szLine.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A results tree's nodes, each indented by its depth, with the parts of
// its name that have fonts of their own marked: {d:...} for the dim font,
// {m:...} for the match font (the text found), {k:...} a keyword's
// colour, {n:...} a number's, {s:...} a string's or a character's,
// {c:...} a comment's, {p:...} a directive's, the colours the index
// gives names: {t:...} a class's or a typedef's, {e:...} an enum's, an
// enumerator's or a template parameter's, {f:...} a function's, {v:...}
// a variable's, {i:...} a field's, {a:...} a parameter's, {N:...} a
// namespace's or a label's; {?:...} for any other; and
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
			else if (pFont == mpcContent->GetFontColours()->GetFont(GetHighlightColour(CPPH_Class)))
			{
				szLine.Append("{t:");
			}
			else if (pFont == mpcContent->GetFontColours()->GetFont(GetHighlightColour(CPPH_Enumerator)))
			{
				szLine.Append("{e:");
			}
			else if (pFont == mpcContent->GetFontColours()->GetFont(GetHighlightColour(CPPH_Function)))
			{
				szLine.Append("{f:");
			}
			else if (pFont == mpcContent->GetFontColours()->GetFont(GetHighlightColour(CPPH_Variable)))
			{
				szLine.Append("{v:");
			}
			else if (pFont == mpcContent->GetFontColours()->GetFont(GetHighlightColour(CPPH_Field)))
			{
				szLine.Append("{i:");
			}
			else if (pFont == mpcContent->GetFontColours()->GetFont(GetHighlightColour(CPPH_Parameter)))
			{
				szLine.Append("{a:");
			}
			else if (pFont == mpcContent->GetFontColours()->GetFont(GetHighlightColour(CPPH_Namespace)))
			{
				szLine.Append("{N:");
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
// A tree's first uiMaximum nodes (MAX_SIZE for all), each indented by its
// depth, a struck through node (excluded) and a check box marked as
// Export marks them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::PrintTree(Ptr<CTreeContainer> pTree, size uiMaximum)
{
	CChars	szNode;
	int32	iNode;
	int32	iDepth;

	for (iNode = 0; (iNode < pTree->NumNodes()) && ((size)iNode < uiMaximum); iNode++)
	{
		szNode.Init();
		pTree->GetNodeText(iNode, &szNode);
		for (iDepth = pTree->GetNodeDepth(iNode); iDepth > 0; iDepth--)
		{
			printf("  ");
		}
		printf("%s%s%s\n", pTree->IsNodeStruck(iNode) ? IDE_RESULTS_EXCLUDED_MARK : "", GetIDEResultsCheckMark(&pTree, iNode), szNode.Text());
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
		printf("Go to preview: %s\n", (pGoTo->GetPreview()->GetTitle() && pGoTo->GetPreview()->GetTitle()[0]) ? FindPathFileName(pGoTo->GetPreview()->GetTitle()) : "none");
	}
	if (pGoTo->Approve())
	{
		mpcContent->GetNavigator()->OpenGoToChoice();
		if (HasActiveTab())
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
// field, "Chooser preview: <the file its preview shows>" and "Chooser
// preview header: <its header, the path as shown>" if it has a preview;
// "Chooser: none" if none is open.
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
		printf("Chooser preview: %s\n", FindPathFileName(pPopup->GetPreview()->GetTitle()));
		printf("Chooser preview header: %s\n", pPopup->GetPreview()->GetShownTitle());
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
	if (StringCompare(szPart, "request") == 0)
	{
		pPart = pPane->GetRequestPane();
	}
	else if (StringCompare(szPart, "conversation") == 0)
	{
		pPart = pPane->GetConversationPane();
	}
	else if (StringCompare(szPart, "send") == 0)
	{
		pPart = pPane->GetSendButton();
	}
	else if (StringCompare(szPart, "stop") == 0)
	{
		pPart = pPane->GetStopButton();
	}
	else if (StringCompare(szPart, "new") == 0)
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
	else if (HasActiveTab() && pFocus->IsWithin(mpcContent->GetDocuments()->GetActiveTab()->GetPane()))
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
	if (!PointAtGutter(bChangeBar, szLine))
	{
		return;
	}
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
// The pointer put over the last digit of line szLine's number (from 1)
// in the active editor's gutter, or its change bar column with
// bChangeBar.  False if there is no such line.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEScript::PointAtGutter(bool bChangeBar, const char* szLine)
{
	Ptr<CTextArea>	pGutter;
	CInt32Rect		cLine;
	size			uiLine;
	size			uiDigit;
	int32			x;
	int32			y;

	if (!HasActiveTab() || (atoi(szLine) < 1))
	{
		return false;
	}

	//The gutter's rows end in the number and a space for the change bar.
	pGutter = mpcContent->GetDocuments()->GetActiveTab()->GetCodeEditor()->GetGutter();
	uiLine = (size)(atoi(szLine) - 1);
	if (!pGutter->GetLineBounds(uiLine, &cLine))
	{
		return false;
	}
	uiDigit = pGutter->GetLineEnd(uiLine) - (bChangeBar ? 1 : 2);
	x = pGutter->GetPosition().x + (pGutter->GetPositionX(uiDigit, false) + pGutter->GetPositionX(uiDigit + 1, false)) / 2;
	y = pGutter->GetPosition().y + (cLine.GetTop() + cLine.GetBottom()) / 2;
	mpcContent->GetWindow()->PointerMoved(x, y);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The pointer put over the first character of line szLine's annotation
// (from 1) in the active editor's gutter.  False if there is no such
// line or no annotations' column.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEScript::PointAtAnnotation(const char* szLine)
{
	Ptr<CCodeEditor>	pEditor;
	Ptr<CTextArea>		pGutter;
	CInt32Rect			cLine;
	size				uiLine;
	size				uiCharacter;
	int32				x;
	int32				y;

	if (!HasActiveTab() || (atoi(szLine) < 1))
	{
		return false;
	}
	pEditor = mpcContent->GetDocuments()->GetActiveTab()->GetCodeEditor();
	pGutter = pEditor->GetGutter();
	uiLine = (size)(atoi(szLine) - 1);
	if (!pEditor->HasAnnotations() || !pGutter->GetLineBounds(uiLine, &cLine))
	{
		return false;
	}
	uiCharacter = pGutter->GetLineStart(uiLine) + pEditor->GetAnnotationColumn();
	x = pGutter->GetPosition().x + (pGutter->GetPositionX(uiCharacter, false) + pGutter->GetPositionX(uiCharacter + 1, false)) / 2;
	y = pGutter->GetPosition().y + (cLine.GetTop() + cLine.GetBottom()) / 2;
	mpcContent->GetWindow()->PointerMoved(x, y);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The window's point over the active editor's character at
// <line>:<column> (from 1, the column in bytes; what follows it is left
// to the caller), or with bGap the gap before it.  False if there is no
// editor or no such line, or if szPlace isn't a place, which is said.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEScript::FindEditorPoint(const char* szPlace, bool bGap, int32* px, int32* py)
{
	Ptr<CTextArea>	pEditor;
	CInt32Rect		cLine;
	size			uiLine;
	size			uiColumn;
	size			uiPosition;

	if (ReadIDEScriptPlace(szPlace, &uiLine, &uiColumn) == NULL)
	{
		SayScriptStepProblem(mszRunningStep ? mszRunningStep : szPlace, "its argument isn't <line>:<column>");
		return false;
	}
	if (!HasActiveTab())
	{
		return false;
	}
	pEditor = mpcContent->GetDocuments()->GetEditor();
	uiLine--;
	if (!pEditor->GetLineBounds(uiLine, &cLine))
	{
		return false;
	}
	uiPosition = pEditor->GetLineStart(uiLine) + uiColumn - 1;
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
	size		uiLine;
	size		uiColumn;
	int32		x;
	int32		y;

	szTo = ReadIDEScriptPlace(szPlaces, &uiLine, &uiColumn);
	if ((szTo == NULL) || (*szTo != ':'))
	{
		SayScriptStepProblem(mszRunningStep ? mszRunningStep : szPlaces, "its argument isn't <line>:<column>:<line>:<column>");
		return;
	}
	if (!FindEditorPoint(szPlaces, false, &x, &y))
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
	const SIDEScriptStep*	psStep;
	Ptr<CIDEEditorTab>		pTab;
	const char*				szOuterStep;
	int64					iStarted;

	pTab = mpcContent->GetDocuments()->GetActiveTab();
	psStep = FindEditStep(szStep, pTab.IsNotNull());
	if (psStep == NULL)
	{
		//One that needs a file open, given with none, does nothing, as it always has.
		if (FindEditStep(szStep, true) == NULL)
		{
			SayScriptStepProblem(szStep, "no step has that name");
		}
		return;
	}
	szOuterStep = mszRunningStep;
	mszRunningStep = szStep;
	iStarted = GetDebugMicroseconds();
	(this->*psStep->fStep)(GetIDEScriptStepArgument(szStep, psStep->szName, psStep->bPrefix), pTab);
	PrintStepTime(szStep, iStarted);
	mszRunningStep = szOuterStep;
}


//////////////////////////////////////////////////////////////////////////
//
// With HCP65_IDE_STEP_TIMES, how long a step that began at iStarted
// took, in microseconds.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::PrintStepTime(const char* szStep, int64 iStarted)
{
	if (msVariables.szStepTimes)
	{
		printf("Step time: %lld %s\n", (long long)(GetDebugMicroseconds() - iStarted), szStep);
		fflush(stdout);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A step that can't be done as written: "Script step <step>: <what is
// wrong>" (the user's ruling).  IDEChecks.py fails a check that
// prints it.  ReadScriptPlace says it for the step being run.
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::SayScriptStepProblem(const char* szStep, const char* szWhat)
{
	printf("Script step %s: %s\n", szStep, szWhat);
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// The step being run's argument read as <line>:<column>
// (ReadIDEScriptPlace); if it isn't one, said (SayScriptStepProblem) and
// false.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEScript::ReadScriptPlace(const char* szArgument, size* puiLine, size* puiColumn)
{
	if (ReadIDEScriptPlace(szArgument, puiLine, puiColumn) == NULL)
	{
		SayScriptStepProblem(mszRunningStep ? mszRunningStep : szArgument, "its argument isn't <line>:<column>");
		return false;
	}
	return true;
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
	if (StringCompare(szMove, "reset") == 0)
	{
		pDock->ResetLayout();
		return;
	}
	szColon = strchr(szMove, ':');
	if (szColon == NULL)
	{
		return;
	}
	if (strncmp(szMove, "size:", 5) == 0)
	{
		//size:<pane>:<pixels>, the pane's group that tall (or wide) across its split, as its sash dragged makes it.
		RunDockSize(szColon + 1);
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
	else if (szAction.Equals("show"))
	{
		pDock->Activate(pPane);
	}
	szAction.Kill();
}



//////////////////////////////////////////////////////////////////////////
//
// HCP65_IDE_DOCK's size:<pane>:<pixels>: the pane's group made that size
// along the split it is in (the bottom tool windows' height), for the
// pictures' tool windows (IDEImages.py).
//
//////////////////////////////////////////////////////////////////////////
void CIDEScript::RunDockSize(const char* szPaneAndSize)
{
	const char*			szColon;
	CChars				szPane;
	Ptr<CDockPane>		pPane;

	szColon = strrchr(szPaneAndSize, ':');
	if (szColon == NULL)
	{
		return;
	}
	szPane.Init(szPaneAndSize, 0, (size)(szColon - szPaneAndSize));
	pPane = mpcContent->GetDock()->GetPane(szPane.Text());
	if (pPane.IsNull() || pPane->GetGroup().IsNull())
	{
		//Printed, as the script's other messages are: the logger writes to Log.txt on Windows, where the checks don't read.
		printf("No docked pane [%s].\n", szPane.Text());
	}
	else
	{
		pPane->GetGroup()->SetDockSize(atoi(szColon + 1));
		mpcContent->GetWindow()->InvalidateLayout();
	}
	szPane.Kill();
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
	bool			bReading;
	size			i;

	pWindow = mpDialog->GetWindow();
	miDialogTicks++;
	if (mpcContent->GetFindInFiles()->GetFind().IsNotNull())
	{
		//Find in Files searches between ticks: all of it is found, and its preview coloured, before the dialog is
		//saved and answered.
		mpcContent->GetFindInFiles()->GetFind()->Finish();
		bHighlighting = mpcContent->GetEditedFiles()->IsHighlightingPreview();
		mpcContent->GetFindInFiles()->DialogTick();
		if (mpcContent->GetEditedFiles()->IsHighlightingPreview() && (miDialogTicks < 20000))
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
	//QuickWatch reads its value's memory from the emulator on its ticks: the value is shown before it is saved.
	bReading = mpcContent->GetDebugging()->GetWindows()->IsQuickWatchReading();
	mpcContent->GetDebugging()->GetWindows()->QuickWatchTick();
	if (mpcContent->GetDebugging()->GetWindows()->IsQuickWatchReading() && (miDialogTicks < 20000))
	{
		pWindow->RequestTick(5);
		return;
	}
	if ((miDialogTicks < 5) || bReading)
	{
		pWindow->Invalidate();
		pWindow->RequestTick(0);
		return;
	}
	if (msDialogDrawn.IsSet())
	{
		//Posted: what it does is a person's, a dialog shown over this one, which isn't shown from a tick.
		sDrawn = msDialogDrawn;
		msDialogDrawn.Clear();
		pWindow->PostCallAfter(&sDrawn, 0);
		return;
	}
	if (!mbDialogKeyed)
	{
		PressDialogKeys(pWindow);
		mbDialogKeyed = true;
	}
	if (mpcContent->GetGitConflicts()->GetDialog() == mpDialog)
	{
		//What a button there asked git for is shown before it is answered, unless it closed it.
		mpcContent->GetGitConflicts()->DialogTick();
		if (*mpDialog->GetClicked() != '\0')
		{
			return;
		}
		if (mpcContent->GetGitCommands()->IsRunning() && (miDialogTicks < 20000))
		{
			pWindow->RequestTick(5);
			return;
		}
		PrintConflicts();
	}
	if (mpcContent->GetGitPush()->GetDialog() == mpDialog)
	{
		PrintPush();
	}
	if (mpcContent->GetMergeTool()->GetDialog() == mpDialog)
	{
		//The result is coloured again, a moment after its steps edited it, before it is answered.
		mpcContent->GetMergeTool()->DialogTick();
		if (mpcContent->GetMergeTool()->IsColouring() && (miDialogTicks < 20000))
		{
			pWindow->RequestTick(5);
			return;
		}
		PrintMerge();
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
	if ((getenv("HCP65_IDE_DIALOG_SNAPSHOT") != NULL) && ((getenv("HCP65_IDE_DIALOG_SNAPSHOT_TITLE") == NULL) || StringStartsWith(pWindow->GetWindowTitle(), getenv("HCP65_IDE_DIALOG_SNAPSHOT_TITLE"))))
	{
		//Saved as its keys left it (a name typed), drawn again first.
		if (pWindow->IsLayoutDirty())
		{
			pWindow->Layout();
		}
		pWindow->PaintNow();
		SavePNG(pWindow->GetCanvas()->ReadPixels(), getenv("HCP65_IDE_DIALOG_SNAPSHOT"));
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
	if ((StringCompare(szAnswer, "Replace All") == 0) && mpcContent->GetFindInFiles()->GetFind().IsNotNull())
	{
		mpcContent->GetFindInFiles()->GetFind()->ReplaceAll();
		szThisAnswer.Kill();
		return;
	}
	if ((StringCompare(szAnswer, "Open in Find Window") == 0) && mpcContent->GetFindInFiles()->GetFind().IsNotNull())
	{
		mpcContent->GetFindInFiles()->GetFind()->OpenInFindWindow();
		szThisAnswer.Kill();
		return;
	}
	if ((StringCompare(szAnswer, "OK") == 0) && mpcContent->GetPasteHistory()->GetDialog().IsNotNull() && (mpcContent->GetPasteHistory()->GetDialog()->GetDialog() == mpDialog))
	{
		//Choose Content to Paste's OK chooses what is selected, as clicking it does.
		mpDialog->OKClicked();
		szThisAnswer.Kill();
		return;
	}
	mpDialog->Close(((StringCompare(szAnswer, "Save") == 0) || (StringCompare(szAnswer, "OK") == 0)) ? "OK" : szAnswer);
	szThisAnswer.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// For checking, HCP65_IDE_DIALOG_KEYS, separated by commas, are pressed
// before the dialog is answered, and what has the keys after each is
// printed: tab, backtab, down, up, selectdown, delete, backspace, space,
// enter, type:<characters> and, in the merge tool, merge:<step>
// (CIDEMergeTool::ScriptStep).  Keys separated by | are the first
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
		else if (aszKeys.Get(i)->StartsWith("merge:"))
		{
			//A step in the merge tool (CIDEMergeTool::ScriptStep).
			printf("Merge step %s: %s\n", aszKeys.Get(i)->Text(6), mpcContent->GetMergeTool()->ScriptStep(aszKeys.Get(i)->Text(6)) ? "done" : "not done");
			continue;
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
	if (pFocussed.IsNotNull() && (StringCompare(pFocussed.ClassName(), "CCompletionField") == 0))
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
	else if (pFocussed.IsNotNull() && (StringCompare(pFocussed.ClassName(), "CTreeContainer") == 0))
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

