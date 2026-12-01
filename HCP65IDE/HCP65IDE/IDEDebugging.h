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
#ifndef __IDE_DEBUGGING_H__
#define __IDE_DEBUGGING_H__
#include "IDEUserFile.h"
#include "StandardLib/Object.h"
#include "IDEFeature.h"
#include "StandardLib/Pointer.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/CommandSet.h"
#include "BaseLib/ArrayChars.h"
#include "WindowLib/Window.h"
#include "WindowLib/MenuContainer.h"
#include "BuildLib/BuildConfiguration.h"
#include "IDEDebugger.h"
#include "IDEDebugView.h"
#include "IDEDebugWindows.h"
#include "WindowLib/Button.h"
#include "WindowLib/DockManager.h"
#include "IDEEditorTab.h"


class CIDEContent;


//The Debug menu (and Visual Studio's keys) debugging the HCP65 emulator at the instruction level, see CIDEDebugger:
//the Debug tab under the editor shows its disassembly and registers, and breakpoints are set in the editors'
//gutters.  It also runs HCP65_IDE_DEBUG's script (CIDEScript's commands), which waits for the debugger.
class CIDEDebugging : public CIDEFeature, public CIDEUserPart
{
friend class CIDEScript;
CONSTRUCTABLE(CIDEDebugging);
DESTRUCTABLE(CIDEDebugging);
protected:
	Ptr<CMenuContainer>			mpDebugMenu;
	Ptr<CDialog>				mpDialog;  //The address or port asked for, while it's shown.
	Ptr<CIDEDebugView>			mpDebugView;  //The Debug tab,
	Ptr<CDockPane>				mpDebugTool;  //and its tool window.
	Ptr<CIDEDebugWindows>		mpWindows;  //Call Stack, Locals, Autos and the Watches.
	CIDEDebugger				mcDebugger;
	CArrayChars					maszDefaultEmulators;		//By EBuildToolchain: a run configuration's tool when it hasn't one ("" for none).
	CArrayChars					maszDefaultEmulatorDirectories;
	CChars						mszStoppedFile;		//The source file the debugger is stopped in, and its line
	uint32						muiStoppedLine;		//(1 based), 0 if it isn't stopped in one,
	size						muiShownViews;		//as the debugger's views were then (CIDEDebugger::NumViews).
	CArrayChars					maszDebugScript;	//HCP65_IDE_DEBUG's commands still to do, for checking.
	CArrayChars					maszImageFiles;		//The images whose line tables were read as they are (the kernal,
	CArrayChars					maszImageCardPaths;	//OS.SYS), and each one's file on the card, "" if not checked.
	int64						miDebugScriptTime;	//When the debugger was last seen not running, for a scripted break.
	int64						miDebugScriptWait;	//When a scripted wait started, 0 if none is.
	bool						mbLineTablesDue;	//The line tables are to be read when the session ends: they were
	size						muiLineTableReads;	//asked for while it was live (ReadLineTables).  Reads, for checking.
	bool						mbSessionSeen;		//Debugging when it was last polled (CheckSession).
public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;

	void				SetDefaultEmulator(EBuildToolchain eToolchain, const char* szExecutable, const char* szDirectory);
	bool				StopDebugging(void);
	bool				IsDebugging(void) const;
	bool				StepOver(void);
	bool				StepOut(void);
	void				GlyphClicked(CCodeEditor* pcEditor, size uiLine);
	void				ReadLineTables(void);
	void				ShowBreakpoints(Ptr<CIDEEditorTab> pTab);
	void				ShowAllBreakpoints(void);
	void				FileRenamed(const char* szFrom, const char* szTo);
	void				AddEditorItems(Ptr<CMenuContainer> pMenu);
	Ptr<CIDEDebugWindows>	GetWindows(void) const;
	bool				AttachDebugger(int iPort);
	void				SetDebugScript(const char* szCommands);
	bool				IsDebugScriptRunning(void) const;
	CIDEDebugger*		GetDebugger(void);
	Ptr<CDockPane>		GetTool(void) const;
	void				CreatePane(SDockPlace* psPlace);
	bool				ChooseTool(CChars* pszExecutable, CChars* pszDirectory, CChars* pszArguments, CChars* pszMessage);
	void				GetUserSettingsFileName(CChars* pszDest);
	Ptr<CMenuContainer>	CreateDebugMenu(void);
	void				AddCommands(Ptr<CCommandSet> pCommands);
	void				PollDebugger(Ptr<CWindow> pWindow);

protected:
	void				CheckSession(void);
	void				UpdateDebugView(bool bKeepCaret);
	void				RunDebugScript(void);
	bool				ChooseEmulator(bool bLaunch);
	bool				ChooseDebugLoads(CBuildConfiguration* pcConfiguration, CChars* pszMessage, CArrayChars* paszLines);
	void				SaveBreakpoints(void);
	void				WriteUser(CXMLWriter* pcWriter) override;
	void				ReadUser(CMarkupTag* pcRoot) override;
	void				ShowDebugMessages(void);
	void				ResolveEmulatorPath(const char* szPath, CChars* pszDest);
	void				AddImageLineTable(const char* szFile, const char* szSpace, const char* szCardPath);
	void				CheckCardImages(const char* szCard, CArrayChars* paszLines);
	void				PrintSourceBreakpoints(void);
	void				ResolveRunPath(const char* szPath, CChars* pszDest);
	bool				ShowAddressDialog(const char* szTitle, const char* szLabel, const char* szDefault, bool bHex, uint32* puiValue);
	bool				StartDebugging(void);
	bool				RestartDebugging(void);
	bool				BreakAll(void);
	bool				StepInto(void);
	bool				ToggleBreakpoint(void);
	bool				ToggleSourceBreakpoint(Ptr<CIDEEditorTab> pTab, size uiLine);
	bool				RunWindowsScript(const char* szCommand);
	void				ShowLineArrow(Ptr<CCodeEditor> pEditor, uint32 uiLine, ARGB32 sColour);
	void				ShowStoppedLine(bool bWasStopped);
	bool				IsDisassemblyFocussed(void);
	bool				ShowNewBreakpointDialog(void);
	bool				ShowNewDataBreakpointDialog(void);
	bool				AddDataBreakpoint(const char* szWhere, uint32 uiBytes, bool bReads);
	bool				CanWatch(void);
	bool				ShowAttachDialog(void);
	Ptr<CIDEDebugView>	GetDebugView(void) const;
	void				DeleteAllBreakpoints(void);
};


#endif // __IDE_DEBUGGING_H__

