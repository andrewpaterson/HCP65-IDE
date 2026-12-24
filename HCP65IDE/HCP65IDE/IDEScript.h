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
#ifndef __IDE_SCRIPT_H__
#define __IDE_SCRIPT_H__
#include "StandardLib/Object.h"
#include "IDEFeature.h"
#include "StandardLib/Pointer.h"
#include "StandardLib/MemberCall.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/TreeContainer.h"
#include "IDEResultsPane.h"
#include "IDEScope.h"
#include "IDERemoveVariable.h"


class CIDEContent;
struct SIDEIntroduction;
struct SIDEMacro;
class CIDEChooser;


class CProgramDeviceDetail;
class CComponentInput;

//What a scripted run's environment tells the IDE's features, read once by the script (CIDEScript::ReadVariables), each
//NULL if it isn't set: the edits each dialog or settings page makes as it is shown (ApplyEdits), Clean Up's boxes
//printed and with "all" ticked, a file of the run's own for the recent solutions, and the program Open with System
//Program runs, and whether each of HCP65_IDE_EDIT's steps prints how long it took ("Step time: <microseconds> <step>",
//to measure a feature before and after a change to it).
struct SIDEScriptVariables
{
	const char*	szKeymapEdits;		//HCP65_IDE_KEYMAP_EDITS
	const char*	szTemplateEdits;	//HCP65_IDE_TEMPLATE_EDITS
	const char*	szSettingsPage;		//HCP65_IDE_SETTINGS_PAGE
	const char*	szDuplicatesEdits;	//HCP65_IDE_DUPLICATES_EDITS
	const char*	szRefactoringEdits;	//HCP65_IDE_REFACTORING_EDITS
	const char*	szIndexingEdits;	//HCP65_IDE_INDEXING_EDITS
	const char*	szGitEdits;			//HCP65_IDE_GIT_EDITS
	const char*	szSolutionEdits;	//HCP65_IDE_SOLUTION_EDITS
	const char*	szClaudeEdits;		//HCP65_IDE_CLAUDE_EDITS
	const char*	szEditorEdits;		//HCP65_IDE_EDITOR_EDITS
	const char*	szTodoEdits;		//HCP65_IDE_TODO_EDITS
	const char*	szInspectionsEdits;	//HCP65_IDE_INSPECTIONS_EDITS
	const char*	szBuildEdits;		//HCP65_IDE_BUILD_EDITS
	const char*	szSignatureEdits;	//HCP65_IDE_SIGNATURE_EDITS
	const char*	szRunEdits;			//HCP65_IDE_RUN_EDITS
	const char*	szNewProjectEdits;	//HCP65_IDE_NEW_PROJECT_EDITS
	const char*	szCleanup;			//HCP65_IDE_CLEANUP
	const char*	szRecent;			//HCP65_IDE_RECENT
	const char*	szSystemOpen;		//HCP65_IDE_SYSTEM_OPEN
	const char*	szStepTimes;		//HCP65_IDE_STEP_TIMES
};


class CIDEScript;
class CIDEEditorTab;


//A step of the script, a row of its tables (CIDEScript::FindCommandStep and FindEditStep): the name a step is, or
//with bPrefix starts with (an argument follows); whether it needs a file open (without one a later row may take the
//step); and the function that runs it, given the step's argument (what follows a prefix, "" after a whole name) and
//the active tab.  A name has a function of its own; functions that share work call a worker.
typedef void (CIDEScript::*FIDEScriptStep)(const char* szArgument, Ptr<CIDEEditorTab> pTab);
bool		IsIDEScriptStepNamed(const char* szStep, const char* szName, bool bPrefix);
const char*	GetIDEScriptStepArgument(const char* szStep, const char* szName, bool bPrefix);
const char*	ReadIDEScriptPlace(const char* szText, size* puiLine, size* puiColumn);
struct SIDEScriptStep
{
	const char*		szName;
	bool			bPrefix;
	bool			bTab;
	FIDEScriptStep	fStep;
};


//How the IDE is driven to check it, from the command line's environment and the debug script, all in one place:
//
//  HCP65_IDE_EDIT        a comma separated list of edits (RunEditStep): open:<file>, type:<text>, undo, redo, undoall,
//                        redoall, explorer, renamable, rename:<name>, usages and print.
//  HCP65_IDE_GOTO        <tab>:<pattern>, Go to's results printed and the first opened (RunGoTo).
//  HCP65_IDE_STARTUP_PROJECT  <solution>:<project>, a solution's startup project set and each solution's printed.
//  HCP65_IDE_FIND        <scope>:<options>:<text>, Find in Files' results printed, the first opened and all of them
//                        listed in the Find tool window (RunFind); HCP65_IDE_FIND_DIRECTORY is scope 2's directory.
//  HCP65_IDE_DOCK        a comma separated list of dock moves: <action>:<pane ID>, size:<pane ID>:<pixels> or
//                        reset (RunDockMove).
//  HCP65_IDE_DEBUG       the debug script: the debugger's commands (CIDEDebugging::RunDebugScript) and these, the IDE's
//                        (RunCommand): goto:<tab>[:<pattern>], rename, closetab, closeall, exit, gotosource,
//                        switchfile, printtabs, tabmenu and contextmenu.
//
//A dialog the IDE shows (Go to, Rename, Save Changes) is watched (WatchDialog), the script being the watcher of the
//content's dialog look (SDialogLook, which CDialog::Show tells as a dialog is shown and once it has closed): with
//HCP65_IDE_DIALOG_SNAPSHOT set it is saved to that PNG once drawn (with HCP65_IDE_DIALOG_SNAPSHOT_TITLE too, only a
//dialog whose title starts with that: one opened from another, say), and with HCP65_IDE_DIALOG_ANSWER (or the
//snapshot) it is answered with that button's caption, Cancel if none is given.
//Design page: Docs/ide/design/checks.md
class CIDEScript : public CIDEFeature, public CDialogWatcher
{
CONSTRUCTABLE(CIDEScript);
DESTRUCTABLE(CIDEScript);
protected:
	Ptr<CDialog>	mpDialog;  //The dialog being watched.
	Ptr<CDialog>	mpOuterDialog;  //The one that opened it, watched again once it closes; NULL if none did.
	int32			miDialogTicks;
	bool			mbDialogKeyed;  //The watched dialog has been given its keys and waits for what they posted (DialogTick).
	bool			mbDialogWaited;  //It waited a tick or more for them: its focus is printed again once they've run.
	bool			mbOuterKeyed;  //mbDialogKeyed of mpOuterDialog, while the dialog it opened is watched.
	bool			mbOuterWaited;  //mbDialogWaited of mpOuterDialog.
	CProgramDeviceDetail*	mpcKeyboard;  //Not held: the keyboard whose keys the steps press:, release: and tap: press, NULL for none.
	CComponentInput*		mpcKeyboardInput;  //Not held: what hears it.
	size			muiAnswered;  //Dialogs answered (DialogTick), for the debug script's answered:<n>.
	size			muiKeyed;  //Dialogs given their keys (PressDialogKeys).
	SMemberCall	msDialogDrawn;  //SetDialogDrawnCall\'s, not set if there is none.
	size			muiSpans;  //The active editor's spans when printspans last looked.
	const char*		mszRunningStep;  //Not held: the step RunCommand or RunEditStep is running, NULL between steps.
	CIDEChooser*			mpcChooser;  //Not held: the chooser of places that is open (CIDEChooser::OpenAt), NULL for none.
	SIDEScriptVariables		msVariables;

public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;

	SIDEScriptVariables*	GetVariables(void);
	CChars*		AppendFirstSolutionDirectory(CChars* pszDest);
	void		RunStartup(CArrayChars* paszSolutions);
	bool		IsCommand(const char* szCommand);
	void		RunCommand(const char* szCommand);
	void		WarnUnsaved(void);
	bool		SaveSnapshot(Ptr<CImage> pImage, const char* szFileName, const char* szParts);
	bool		FindSnapshotPartSized(const char* szPart, SInt32Vec2* psTopLeft, SInt32Vec2* psBottomRight);
	bool		FindSnapshotPart(const char* szPart, SInt32Vec2* psTopLeft, SInt32Vec2* psBottomRight);
	void		PrintConflict(const char* szConflict);
	void		PrintMenu(const char* szName, Ptr<CMenuContainer> pMenu);
	void		PrintOpenMenu(const char* szName, Ptr<CMenuContainer> pMenu);
	void		PrintExplorerMenuAt(const char* szName, int32 iRow, int32 iRowsBelow);
	bool		ClickMenuItem(Ptr<CMenuContainer> pMenu, const char* szItem);
	Ptr<CIDEResultsPane>	FindResultsPane(const char* szWindow);
	const char*	GetCommandName(Ptr<CButton> pButton);
	void		ClickMenu(const char* szPath);
	void		RunEditStep(const char* szStep);
	void		PrintStepTime(const char* szStep, int64 iStarted);
	void		SayScriptStepProblem(const char* szStep, const char* szWhat);
	bool		ReadScriptPlace(const char* szArgument, size* puiLine, size* puiColumn);
	void		ClickEditor(int32 iClicks, const char* szPlace);
	void		ClickGutter(bool bShift, bool bChangeBar, const char* szLine);
	bool		PointAtGutter(bool bChangeBar, const char* szLine);
	bool		PointAtAnnotation(const char* szLine);
	void		ControlClickEditor(const char* szPlace);
	void		DragText(const char* szPlaces);
	void		ClickClaude(const char* szPart);
	void		PrintChooser(void);
	void		ChooserOpened(CIDEChooser* pcChooser);
	void		ChooserClosed(CIDEChooser* pcChooser);
	void		PrintClaude(void);
	bool		FindEditorPoint(const char* szPlace, bool bGap, int32* px, int32* py);
	void		PrintPlace(Ptr<CTextArea> pEditor, size uiPosition);
	void		RunGoTo(const char* szGoTo);
	void		RunFind(const char* szFind);
	EIDEScope	GetScriptScope(const char* szScope);
	void		SetStartupProject(const char* szStartup);
	void		PrintStartupProjects(void);
	void		PrintTree(Ptr<CTreeContainer> pTree, size uiMaximum);
	void		PrintTreeParts(Ptr<CTreeContainer> pTree);
	void		PrintPanePreview(Ptr<CIDEResultsPane> pPane);
	void		PrintPaneToolbar(Ptr<CIDEResultsPane> pPane);
	void		ClickPaneTool(Ptr<CIDEResultsPane> pPane, const char* szCaption);
	void		ClickToolbarButton(Ptr<CToolbar> pToolbar, const char* szCaption);
	void		RunDockMove(const char* szMove);
	void		RunDockSize(const char* szPaneAndSize);

	void	WatchDialog(Ptr<CDialog> pDialog) override;
	void	StopWatchingDialog(void) override;
	void	DialogTick(void);
	void	SetKeyboard(CProgramDeviceDetail* pcKeyboard, CComponentInput* pcInput);
	void	PressKey(const char* szKey, bool bDown);
	void	PrintPasteHistoryDialog(Ptr<CWindow> pWindow);
	void	PressDialogKeys(Ptr<CWindow> pWindow);
	void	PrintDialogFocus(Ptr<CWindow> pWindow);
	template<class M, class O>
	void	SetDialogDrawnCall(O* pcObject, void(M::*fFunction)(void));
	size	NumAnsweredDialogs(void) const;

protected:
	void	ReadVariables(void);

protected:
	const SIDEScriptStep*	FindCommandStep(const char* szCommand);
	const SIDEScriptStep*	FindEditStep(const char* szStep, bool bFile);

	//IDEScriptCommands.cpp's.
	void	CommandEdit(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandGoto(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandFind(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandReplace(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandFindoptions(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandFinddialogopen(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandFinddialogclose(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintreplacequestion(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandFindselect(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintstartup(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintuserfile(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintworkspace(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintfindpreview(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintfindtoolbar(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandFindtool(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandResultsmenu(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandResultsselect(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandResultstool(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandResultstoolbar(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandResultsempty(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandResultsmenuclick(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintresults(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintshownresults(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintfindparts(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintfind(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandRename(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandSafedelete(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandIntroducefield(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandIntroduceconstant(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandIntroduceparameter(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandIntroducevariable(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPullmembersup(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPushmembersdown(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandExtractsuperclass(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandExtractinterface(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandExtractclass(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandExtracttemplateparameter(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandConvertmacro(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandEncapsulatefield(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandExtractmethod(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandIntroducetypedef(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandInlinevariable(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandCopyclass(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandMoveclass(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandChangesignature(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandClosetab(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandCloseall(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandExit(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandGotosource(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandSwitchfile(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintmenus(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintkeys(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintbuttons(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandCommand(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandClickmenu(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintdiffs(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintdifftext(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintprojectfiles(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintdiskfile(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintdisklines(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandDiskwrite(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandDiskdelete(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandDiskreplace(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandWaitexternal(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandCompareexternal(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandWaitcompare(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintexternal(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintgit(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandCommittick(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandCommitselect(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandCommitmessage(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandCommitamend(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandCommitrun(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandCommitpush(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandCommitcommand(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintcommit(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintgitconsole(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandLogfilter(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandLogselect(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandLogfile(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandLogcommand(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandHistoryselect(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandHistorycommand(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandBranchselect(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandBranchmenu(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintbranches(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrinthistory(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintlog(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintlogcommit(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandRungit(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	int32	SelectCommitRow(const char* szName);
	void	RunNamedCommand(const char* szWindow, const char* szName, Ptr<CCommandSet> pCommands);
	bool	ChooseItem(Ptr<CComboBox> pBox, const char* szText);
	void	SelectStartingNode(const char* szWindow, const char* szText, Ptr<CTreeContainer> pTree);
	void	PrintConflicts(void);
	void	PrintMerge(void);
	Ptr<CMenuContainer>	FindBranchMenu(void);
	void				PrintPush(void);
	void	PrintPrefixedLines(const char* szPrefix, const char* szText);
	void	CommandPrintedits(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintspans(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandConfiguration(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandWaitindex(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintconfig(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintkeymap(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintproblems(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintindexing(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintindexingthreads(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintfontsize(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintkeyrepeat(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintsettings(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintbuild(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintanalysis(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintstatus(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintpath(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintrunconfigurations(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandConfigurationbox(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandToolbarchoose(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandContextsubmenu(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandDock(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintsystem(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintrun(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrintexplorer(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandPrinttabs(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandTabmenu(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandDiffmenu(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	CommandContextmenu(const char* szArgument, Ptr<CIDEEditorTab> pTab);

	//IDEScriptEdit.cpp's.
	void	EditOpen(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditReplace(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditReplacefile(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditType(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditUndo(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditRedo(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditRenamefilesearch(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	RenameFileStep(Ptr<CIDEEditorTab> pTab, const char* szName, bool bRelated);
	void	EditRenamefile(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditRenamefilerelated(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditPrintcheckerrors(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditPrintincludes(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditRenamesearch(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	SaveScriptedEdits(void);
	void	EditSelecttext(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	PrintDefinitionsDone(bool bDone);
	void	EditGeneratedefinition(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditGeneratedeclaration(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditMovedefinitionout(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditMovedefinitionin(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	MoveMembersStep(bool bUp, const char* szSpec, bool bAnyway);
	void	EditPullable(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditPushable(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditPullup(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditPullupanyway(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditPushdown(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditPushdownanyway(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	MoveFunctionStep(const char* szHeaderName);
	void	EditMovablefunction(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditMovefunction(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ExtractClassStep(int iKind, const char* szArgument);
	void	EditExtractsuperclass(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditExtractinterface(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditExtractclass(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditRemovetemplateparameter(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ExtractTemplateStep(const char* szArgument);
	void	EditTemplateparameter(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditExtracttemplate(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	InlineConstantStep(bool bInline, bool bThis);
	void	EditInlinableconstant(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditInlineconstant(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditInlineconstantThis(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditUnifynames(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditContextactions(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ConvertMemberStep(bool bToMember);
	void	EditFunctiontomember(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditMembertofunction(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ChangeQualifierStep(bool bStatic, bool bAnyway);
	void	EditMakeconst(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditMakeconstArg(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditMakestatic(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	TemplateInterfaceStep(bool bWrite, int iKind, const char* szName, bool bDerive);
	void	EditTemplateinterface(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditTemplateinterfaceComment(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditTemplateinterfaceClass(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditTemplateinterfaceDerive(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditEnumtoclassNocasts(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ConvertEnumStep(bool bConvert);
	void	EditConvertableenum(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditEnumtoclass(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ConvertPointerStep(bool bToReference);
	void	EditPointertoreference(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditReferencetopointer(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditRemovevariable(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditRemovevariableArg(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	RemoveVariableStep(EIDERemoveEffects eEffects, bool bAsk);
	bool	FindScriptMacro(SIDEMacro* psMacro);
	void	EditMacro(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditMacroconvert(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditMacroenum(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditMacroinline(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	OptimiseIncludesStep(bool bOptimise);
	void	EditIncludes(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditOptimiseincludes(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditPrintincludesettings(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EncapsulateFieldStep(const char* szLetters);
	void	EditEncapsulable(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditEncapsulate(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	InlineFunctionStep(const char* szMode);
	void	EditInlinablefunction(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditInlinefunction(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	MergeCopiesStep(bool bMerge, size uiKeep);
	void	EditMergeable(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditMergecopies(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ExtractMethodStep(const char* szName, bool bPointers, bool bStatic, bool bDuplicates, bool bLiterals);
	void	EditExtractable(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditExtract(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditExtractpointers(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditExtractstatic(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditExtractduplicates(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditExtractliterals(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	IntroduceTypedefStep(const char* szName, bool bEvery, bool bFiles);
	void	EditTypedefable(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditTypedef(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditTypedefone(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditTypedeffiles(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	InlineVariableStep(bool bInline, bool bAnyway);
	void	EditInlinable(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditInlinevariable(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditInlinevariableAnyway(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	MoveNamespaceStep(const char* szNamespace, bool bUsings, bool bAlone);
	void	EditMovablenamespace(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditMovetonamespace(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditMovetonamespaceusings(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditMovetonamespacealone(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditCopyclass(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	MoveClassStep(const char* szStem);
	void	EditMovableclass(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditMoveclass(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditPrintlabel(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ChangeSignatureStep(const char* szSpec, bool bAnyway);
	void	EditChangeable(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditChangesignature(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditChangesignatureanyway(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditIntroducecandidates(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditIntroducechoose(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	bool	FindPossibleIntroduction(SIDEIntroduction* psIntroduction);
	void	IntroduceStep(int iKind, const char* szGiven, bool bInInit, bool bRemoveParameters, bool bWholeFile);
	void	EditIntroducefield(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditIntroducefieldinit(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditIntroduceconstant(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditIntroduceconstantfile(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditIntroduceparameter(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditIntroduceparameterkeep(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditIntroduciblekinds(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	IntroduceVariableStep(const char* szName, bool bEvery);
	void	EditIntroducible(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditIntroduce(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditIntroduceone(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditSafedeletesearch(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	SafeDeleteStep(bool bDelete, bool bAnyway);
	void	EditSafedeletable(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditSafedelete(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditFixfinding(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditPrintfixes(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditFixall(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditPrintnotfixed(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditSafedeleteAnyway(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	RenameAtCaret(const char* szNewName);
	void	EditRenamable(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	EditRename(const char* szArgument, Ptr<CIDEEditorTab> pTab);

	//IDEScriptUsages.cpp's.
	void	UsagesUsages(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	UsagesReferences(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	UsagesPrintusages(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	UsagesUsagepreview(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	UsagesUsagepreviewArg(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	UsagesUsagesingleclick(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	UsagesUsagescope(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	UsagesDuplicates(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	UsagesPrintduplicates(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	UsagesDuplicatescope(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	UsagesDuplicatesize(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	UsagesPrintduplicatesettings(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	UsagesDuplicateopen(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	UsagesUsagesonly(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	UsagesUsagescopemenu(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	UsagesUsagescopemenuArg(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	UsagesUsagetabs(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	UsagesFindtabs(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	UsagesFindtab(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	UsagesUsagetab(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	UsagesUsageclosetab(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	UsagesUsagetoolbar(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	UsagesUsagetool(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	UsagesUsageparts(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	UsagesUsagegroups(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	UsagesFocus(const char* szArgument, Ptr<CIDEEditorTab> pTab);

	//IDEScriptOutput.cpp's.
	Ptr<CIDEResultsPane>	ShowProblemsTab(const char* szTab);
	void	OutputProblems(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	OutputProblemsopen(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	OutputInspectionsclose(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	OutputPrintinspectiondetail(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	OutputInspectionfix(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	OutputInspectionsuppress(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	OutputAnalysisdelay(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	OutputTodo(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	OutputPrinttodocolours(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	OutputOutputmenuclick(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	OutputClaudemenu(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	Ptr<CIDEBuildPane>	ShowOutputTab(const char* szTab);
	size	FindOutputLine(Ptr<CTextArea> pOutput, const char* szTab);
	bool	PointAtOutputLine(Ptr<CTextArea> pOutput, size uiLine, bool bScroll);
	void	OutputOutputcaret(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	OutputOutputdoubleclick(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	OutputOutputmenu(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	OutputOutputappend(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	OutputPrintoutputcolours(const char* szArgument, Ptr<CIDEEditorTab> pTab);

	//IDEScriptView.cpp's.
	void	ViewPrintchooser(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	TickEditorOutline(Ptr<CIDEEditorTab> pTab);
	void	ViewPrintcrumbs(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPrintsticky(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewCrumbclick(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewStickyclick(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	TickStructure(Ptr<CIDEEditorTab> pTab);
	void	ViewPrintstructure(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewStructureclick(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewStructureSort(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewStructureFields(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewStructureMacros(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	Ptr<CIDEFindBar>	TickFindBar(Ptr<CIDEEditorTab> pTab);
	void	ViewPrintfindbar(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewFindbar(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPrintline(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewGlyphclick(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPrintglyphs(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewSelectto(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPrintmarks(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPrintproblemmarks(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewOverrideclick(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewGotolist(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPrintclipboard(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPrintfindselected(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPrinthierarchy(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPrintclassdiagram(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewClassdiagramclick(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewClassdiagramhover(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewClassdiagrammove(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewClassdiagramclose(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewClassdiagramtool(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ClickClassDiagram(int32 iClicks, const char* szKey);
	void	ViewHierarchyexpand(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewHierarchytool(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPrinthierarchytoolbar(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewHierarchyscopemenu(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewHierarchyscopemenuArg(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewHierarchytabs(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPrintinfo(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPointer(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewLinkhover(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPrintcompletion(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewTiphover(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewDocpress(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPrinttoolwindows(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPrintrecent(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewSwitcherHold(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewSwitcherClose(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewSwitcherRelease(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPrintbookmarks(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewScroll(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPrintpreview(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPreviewlink(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewInspectionlink(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewInspectionlinkmenu(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewInspectionlinkclick(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPreviewscroll(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPrintprompt(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPrintoutline(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewChooserbutton(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewClaudeclick(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewClaudetype(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPrintclaude(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPrintselected(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPresseditor(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPrintrows(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewTimeusagetree(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPrintpopup(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPrinthistory(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPrintoccurrences(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPress(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewRelease(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewTap(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPrintview(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPrintclipboardhistory(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewKeys(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPrintbox(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewExtend(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewShrink(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPrintcaretusages(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPrintselection(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewSelect(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewKey(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewExplorer(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewExplorerselect(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewExplorermenu(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewExplorerspacemenu(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewCaret(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewDoubleclick(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewTripleclick(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewControlclick(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewGutterclick(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewShiftgutterclick(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewGuttermenu(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewGuttermenuclick(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewChangebarclick(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewAnnotationclick(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewAnnotationtip(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewAnnotationmenu(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPrintannotations(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewDragtext(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewReindexall(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewSaveall(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewUndoall(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewRedoall(const char* szArgument, Ptr<CIDEEditorTab> pTab);
	void	ViewPrint(const char* szArgument, Ptr<CIDEEditorTab> pTab);
};


//////////////////////////////////////////////////////////////////////////
//
// fFunction is called, once, when the dialog being watched has been drawn
// and instead of it being answered then: what a user would do in it, like
// opening another dialog over it.  Watch the dialog again after that.
//
//////////////////////////////////////////////////////////////////////////
template<class M, class O>
void CIDEScript::SetDialogDrawnCall(O* pcObject, void(M::*fFunction)(void))
{
	msDialogDrawn.Init(pcObject, fFunction);
}



bool IsIDEScriptedRun(void);


//What the step files share with IDEScript.cpp (IDEScriptCommands.cpp and the others): the rename steps' searches
//(renamesearch:), and a count of a tab's scroll bar's marks of one source.
extern bool	gbIDEScriptFileComments;
extern bool	gbIDEScriptFileText;
extern bool	gbIDEScriptRenameSaves;
extern bool	gbIDEScriptClassFiles;
size		CountScrollMarks(Ptr<CIDEEditorTab> pTab, uint16 uiSource);
size		CountScrollBarMarks(Ptr<CScrollBar> pBar, uint16 uiSource);

#endif // __IDE_SCRIPT_H__

