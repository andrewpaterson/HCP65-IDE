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


class CIDEContent;
class CIDEChooser;


class CProgramDeviceDetail;
class CComponentInput;

//What a scripted run's environment tells the IDE's features, read once by the script (CIDEScript::ReadVariables), each
//NULL if it isn't set: the edits each dialog or settings page makes as it is shown (ApplyEdits), Clean Up's boxes
//printed and with "all" ticked, a file of the run's own for the recent solutions, and the program Open with System
//Program runs.
struct SIDEScriptVariables
{
	const char*	szKeymapEdits;		//HCP65_IDE_KEYMAP_EDITS
	const char*	szTemplateEdits;	//HCP65_IDE_TEMPLATE_EDITS
	const char*	szDuplicatesEdits;	//HCP65_IDE_DUPLICATES_EDITS
	const char*	szClaudeEdits;		//HCP65_IDE_CLAUDE_EDITS
	const char*	szEditorEdits;		//HCP65_IDE_EDITOR_EDITS
	const char*	szBuildEdits;		//HCP65_IDE_BUILD_EDITS
	const char*	szSignatureEdits;	//HCP65_IDE_SIGNATURE_EDITS
	const char*	szRunEdits;			//HCP65_IDE_RUN_EDITS
	const char*	szCleanup;			//HCP65_IDE_CLEANUP
	const char*	szRecent;			//HCP65_IDE_RECENT
	const char*	szSystemOpen;		//HCP65_IDE_SYSTEM_OPEN
};


//How the IDE is driven to check it, from the command line's environment and the debug script, all in one place:
//
//  HCP65_IDE_EDIT        a comma separated list of edits (RunEditStep): open:<file>, type:<text>, undo, redo, undoall,
//                        redoall, explorer, renamable, rename:<name>, usages and print.
//  HCP65_IDE_GOTO        <tab>:<pattern>, Go to's results printed and the first opened (RunGoTo).
//  HCP65_IDE_STARTUP_PROJECT  <solution>:<project>, a solution's startup project set and each solution's printed.
//  HCP65_IDE_FIND        <scope>:<options>:<text>, Find in Files' results printed, the first opened and all of them
//                        listed in the Find tool window (RunFind); HCP65_IDE_FIND_DIRECTORY is scope 2's directory.
//  HCP65_IDE_DOCK        a comma separated list of dock moves: <action>:<pane ID> or reset (RunDockMove).
//  HCP65_IDE_DEBUG       the debug script: the debugger's commands (CIDEContent::RunDebugScript) and these, the IDE's
//                        (RunCommand): goto:<tab>[:<pattern>], rename, closetab, closeall, exit, gotosource,
//                        switchfile, printtabs, tabmenu and contextmenu.
//
//A dialog the IDE shows (Go to, Rename, Save Changes) is watched (WatchDialog), the script being the watcher of the
//content's dialog look (SDialogLook, which CDialog::Show tells as a dialog is shown and once it has closed): with
//HCP65_IDE_DIALOG_SNAPSHOT set it is saved to that PNG once drawn, and with HCP65_IDE_DIALOG_ANSWER (or the snapshot)
//it is answered with that button's caption, Cancel if none is given.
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
	CIDEChooser*			mpcChooser;  //Not held: the chooser of places that is open (CIDEChooser::OpenAt), NULL for none.
	SIDEScriptVariables		msVariables;

public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;

	SIDEScriptVariables*	GetVariables(void);
	void		RunStartup(CArrayChars* paszSolutions);
	bool		IsCommand(const char* szCommand);
	void		RunCommand(const char* szCommand);
	void		WarnUnsaved(void);
	void		PrintConflict(const char* szConflict);
	void		PrintMenu(const char* szName, Ptr<CMenuContainer> pMenu);
	void		PrintOpenMenu(const char* szName, Ptr<CMenuContainer> pMenu);
	bool		ClickMenuItem(Ptr<CMenuContainer> pMenu, const char* szItem);
	Ptr<CIDEResultsPane>	FindResultsPane(const char* szWindow);
	const char*	GetCommandName(Ptr<CButton> pButton);
	void		ClickMenu(const char* szPath);
	void		RunEditStep(const char* szStep);
	void		RunUsagesStep(const char* szStep);
	void		RunViewStep(const char* szStep);
	bool		RunOutputStep(const char* szStep);
	void		RunProblemsStep(const char* szStep);
	void		ClickEditor(int32 iClicks, const char* szPlace);
	void		ClickGutter(bool bShift, bool bChangeBar, const char* szLine);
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
	void		PrintFindTree(size uiMaximum);
	void		PrintTreeParts(Ptr<CTreeContainer> pTree);
	void		PrintPanePreview(Ptr<CIDEResultsPane> pPane);
	void		PrintPaneToolbar(Ptr<CIDEResultsPane> pPane);
	void		ClickPaneTool(Ptr<CIDEResultsPane> pPane, const char* szCaption);
	void		RunDockMove(const char* szMove);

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

#endif // __IDE_SCRIPT_H__

