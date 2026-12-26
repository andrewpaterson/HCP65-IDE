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
#include "IDEProfileRun.h"
#include "IDEDebugView.h"
#include "IDEDebugWindows.h"
#include "WindowLib/Button.h"
#include "WindowLib/Toolbar.h"
#include "WindowLib/DockManager.h"
#include "IDEEditorTab.h"


class CIDEContent;
#define IDE_DEBUG_DIALOG_WIDTH		360
#define IDE_BREAKPOINT_COLOUR		Set32BitColour((uint8)0xE5, (uint8)0x51, (uint8)0x4F)	//Visual Studio's breakpoint red.
#define IDE_BREAKPOINT_OUTLINE		1		//A disabled breakpoint's circle or diamond outline, in pixels.
#define IDE_DELAY_MARGIN			500		//Milliseconds waitdelay: waits past one of the IDE's own delays.

class CIDEDebugging;


//When a row of the debugger's script runs: at once, once the debugger is stopped, or then or before debugging starts.
enum EIDEDebugStepWhen
{
	IDSW_Any,
	IDSW_Stopped,
	IDSW_StoppedOrIdle,
};


//A row of the debugger's script: its name (the whole step, or with bPrefix what it starts with), when it runs, and
//what does it, given what follows the name; true once the step is done (until then it is asked again each poll).
typedef bool (CIDEDebugging::*FIDEDebugStep)(const char* szArgument);
struct SIDEDebugStep
{
	const char*			szName;
	bool				bPrefix;
	EIDEDebugStepWhen	eWhen;
	FIDEDebugStep		fStep;
};


//The Debug menu (and Visual Studio's keys) debugging a program in its emulator, by source line and, in the
//disassembly, by instruction, see CIDEDebugger:
//the Debug tab under the editor shows its disassembly and registers, and breakpoints are set in the editors'
//gutters.  It also runs HCP65_IDE_DEBUG's script (CIDEScript's commands), which waits for the debugger.
//Profile (Run.Profile, as IntelliJ's, in the Debug menu and on the toolbar) runs the program in a profiled session
//(CIDEProfileRun): when it ends its counts are added to the configuration's profile file, which the next build reads;
//Clear Profile deletes the file.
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
	CIDEDebugStop				mcStop;		//The stop as it is now: the frames and their values (the windows show it).
	CArrayChars					maszDefaultEmulatorPlatforms;	//A platform ("SFT65C816"), and at the same index in the others the
	CArrayChars					maszDefaultEmulators;			//run configuration's tool when it hasn't one ("" for none) and the
	CArrayChars					maszDefaultEmulatorDirectories;	//folder it runs in.
	CChars						mszStoppedFile;		//The source file the debugger is stopped in, and its line
	uint32						muiStoppedLine;		//(1 based), 0 if it isn't stopped in one,
	size						muiShownViews;		//as the debugger's views were then (CIDEDebugger::NumViews).
	CArrayChars					maszDebugScript;	//HCP65_IDE_DEBUG's commands still to do, for checking.
	CChars						mszPostedCommand;	//One of them, the IDE's, posted to run (RunPostedCommand), "" if none is,
	bool						mbPostedRan;		//and it has run since the last poll: the next step waits for the poll after.
	CArrayChars					maszImageFiles;		//The kernal's files whose line tables were read (OS.SYS as it is,
	CArrayChars					maszImageCardPaths;	//OS3.SYS moved), and each one's file on the card, "" if not checked.
	int64						miDebugScriptTime;	//When the debugger was last seen not running, for a scripted break.
	int64						miDebugScriptWait;	//When a scripted wait started, 0 if none is.
	int64						miDebugStepTime;	//When the script's step at its head became so, and how many steps
	size						muiDebugStepsLeft;	//were left then; the step is said to be waiting once, when it has
	bool						mbDebugStepSaid;	//waited IDE_DEBUG_STEP_TOO_LONG.
	bool						mbLineTablesDue;	//The line tables are to be read when the session ends: they were
	size						muiLineTableReads;	//asked for while it was live (ReadLineTables).  Reads, for checking.
	bool						mbSessionSeen;		//Debugging when it was last polled (CheckSession).
	CIDEProfileRun				mcProfileRun;		//The profiled session's profile, while there is one.
	CArrayTemplatePtr<CIDEProfileRun>	mapcProcessorRuns;	//The coprocessor programs' on its card, each its project's
	CArrayChars					maszProcessorRunPaths;	//and each's file on the card.
	bool						mbProfileAfterBuild;	//Profile is building first: the session starts if it succeeds.
	Ptr<CButton>				mpDebugButton;		//The toolbar's.
	Ptr<CButton>				mpProfileButton;	//The toolbar's.
public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;

	void				SetDefaultEmulator(const char* szPlatform, const char* szExecutable, const char* szDirectory);
	size				FindDefaultEmulator(CBuildConfiguration* pcConfiguration);
	bool				StopDebugging(void);
	bool				IsDebugging(void) const;
	bool				StepOver(void);
	bool				StepOut(void);
	void				ReadLineTables(void);
	void				ReadCardLineTables(EBuildProgram eProgram);
	void				AddEditorItems(Ptr<CMenuContainer> pMenu);
	bool				AttachDebugger(int iPort);
	void				SetDebugScript(const char* szCommands);
	bool				IsDebugScriptRunning(void) const;
	Ptr<CDockPane>		GetTool(void) const;
	void				CreatePane(SDockPlace* psPlace);
	bool				ChooseTool(CChars* pszExecutable, CChars* pszDirectory, CChars* pszArguments, CChars* pszMessage);
	bool				ChooseRunCard(CArrayChars* paszArguments, CArrayChars* paszLines, CChars* pszMessage);
	bool				ChooseRunLoads(CArrayChars* paszFiles, CArrayUint32* pauiAddresses, CChars* pszMessage);
	Ptr<CMenuContainer>	CreateDebugMenu(void);
	Ptr<CButton>		CreateDebugButton(Ptr<CToolbar> pToolbar);
	Ptr<CButton>		CreateProfileButton(Ptr<CToolbar> pToolbar);
	Ptr<CButton>		GetDebugButton(void) const;
	Ptr<CButton>		GetProfileButton(void) const;
	bool				StartProfiling(void);
	void				BuildFinished(bool bSucceeded);
	bool				ClearProfile(void);
	bool				ShowProfile(void);
	bool				GetProfileFile(CChars* pszDest);
	bool				GetSolutionProfileFile(CBuildWorkspaceSolution* pcSolution, CBuildConfiguration* pcConfiguration, CChars* pszDest);
	void				AddCommands(Ptr<CCommandSet> pCommands);
	void				PollDebugger(Ptr<CWindow> pWindow);
	void				ShowArrows(Ptr<CIDEEditorTab> pTab);
	void				UpdateDebugView(bool bKeepCaret);
	bool				ShowAddressDialog(const char* szTitle, const char* szLabel, const char* szDefault, bool bHex, uint32* puiValue);
	Ptr<CIDEDebugView>	GetDebugView(void) const;
	CIDEDebugStop*		GetStop(void);
	Ptr<CIDEDebugWindows>	GetWindows(void) const;

protected:
	void				CheckSession(void);
	void				RunDebugScript(void);
	void				SayDebugStepWaiting(void);
	void				RunPostedCommand(void);
	bool				ChooseEmulator(bool bLaunch);
	void				ChooseRunDirectory(CRunConfiguration* pcRun, CChars* pszDirectory, CChars* pszArguments);
	bool				ChooseStartupProgram(CBuildWorkspaceSolution* pcSolution, CBuildConfiguration* pcConfiguration, CChars* pszExecutable);
	bool				PrepareDebugging(bool bLaunch);
	void				ShowDebugging(void);
	bool				ChooseDebugLoads(CBuildConfiguration* pcConfiguration, CChars* pszMessage, CArrayChars* paszLines);
	bool				ChooseLoadFirst(CBuildConfiguration* pcConfiguration, CArrayChars* paszFiles, CArrayUint32* pauiAddresses, CChars* pszMessage);
	bool				CheckBuilt(CBuildConfiguration* pcConfiguration, const char* szProgram, CChars* pszMessage);
	void				WriteUser(CXMLWriter* pcWriter) override;
	void				ReadUser(CMarkupTag* pcRoot) override;
	void				ShowDebugMessages(void);
	void				ResolveEmulatorPath(const char* szPath, CChars* pszDest);
	void				AddCardLineTable(const char* szFile, const char* szSpace, const char* szCardPath, bool bModule);
	void				AddSeldomLineTable(CBuildConfiguration* pcConfiguration, const char* szImageFile);
	void				CheckCardImages(const char* szCard, CArrayChars* paszLines);
	void				ResolveRunPath(CRunConfiguration* pcRun, const char* szPath, CChars* pszDest);
	bool				StartDebugging(void);
	bool				PrepareProfile(CChars* pszMessage);
	void				PrepareProcessorProfiles(CChars* pszMessage);
	void				ClearProcessorRuns(void);
	void				StartBuiltProfile(void);
	void				SaveProfile(void);
	void				ShowBuildLine(const char* szLine);
	bool				RestartDebugging(void);
	bool				BreakAll(void);
	bool				StepInto(void);
	bool				CanStep(void);
	const SIDEDebugStep*	FindDebugStep(const char* szCommand);
	bool				ScriptBp(const char* szArgument);
	bool				ScriptWait(const char* szArgument);
	bool				ScriptWaitdelay(const char* szArgument);
	bool				WaitScriptTime(int iMilliseconds);
	bool				ScriptBuildtab(const char* szArgument);
	bool				ScriptLine(const char* szArgument);
	bool				ScriptStopped(const char* szArgument);
	bool				ScriptBuilt(const char* szArgument);
	bool				ScriptAnalysed(const char* szArgument);
	bool				ScriptFixed(const char* szArgument);
	bool				ScriptSettled(const char* szArgument);
	bool				ScriptRan(const char* szArgument);
	bool				ScriptSearched(const char* szArgument);
	bool				ScriptIndexshown(const char* szArgument);
	bool				ScriptChecked(const char* szArgument);
	bool				ScriptGitread(const char* szArgument);
	bool				ScriptAnnotated(const char* szArgument);
	bool				ScriptGitdone(const char* szArgument);
	bool				ScriptEditsdone(const char* szArgument);
	bool				ScriptPlacesshown(const char* szArgument);
	bool				ScriptCompleted(const char* szArgument);
	bool				ScriptClaudedone(const char* szArgument);
	bool				ScriptIndexcalls(const char* szArgument);
	bool				ScriptEnded(const char* szArgument);
	bool				ScriptProfiling(const char* szArgument);
	bool				ScriptDiskfile(const char* szArgument);
	bool				SayNoSession(const char* szStep);
	bool				ScriptPrintindexserver(const char* szArgument);
	bool				ScriptPrintregistration(const char* szArgument);
	bool				ScriptRegisterindex(const char* szArgument);
	bool				ScriptPrintbreakpoints(const char* szArgument);
	bool				ScriptPrintlinetables(const char* szArgument);
	bool				ScriptPrintprofile(const char* szArgument);
	bool				ScriptPrintprofiler(const char* szArgument);
	bool				ScriptProfilersort(const char* szArgument);
	bool				ScriptProfilerjump(const char* szArgument);
	bool				ScriptProfilerchoose(const char* szArgument);
	bool				ScriptPrintstopped(const char* szArgument);
	bool				PrintWindowRows(const char* szTitle, const char* szWindow);
	bool				ScriptPrintcallstack(const char* szArgument);
	bool				ScriptPrintprocessors(const char* szArgument);
	bool				ScriptProcessor(const char* szArgument);
	bool				ScriptPrintthreads(const char* szArgument);
	bool				ScriptThread(const char* szArgument);
	bool				ScriptPrint(const char* szArgument);
	bool				ScriptWatch(const char* szArgument);
	bool				ScriptFrame(const char* szArgument);
	bool				ScriptOpen(const char* szArgument);
	bool				ScriptSet(const char* szArgument);
	bool				ScriptDatabreak(const char* szArgument);
	bool				ScriptDatabreakenabled(const char* szArgument);
	bool				ScriptHex(const char* szArgument);
	bool				ScriptDatatip(const char* szArgument);
	bool				ScriptAnswered(const char* szArgument);
	bool				ScriptBreak(const char* szArgument);
	bool				ScriptStart(const char* szArgument);
	bool				ScriptInto(const char* szArgument);
	bool				ScriptOver(const char* szArgument);
	bool				ScriptOut(const char* szArgument);
	bool				ScriptContinue(const char* szArgument);
	bool				ScriptRestart(const char* szArgument);
	bool				ScriptStop(const char* szArgument);
	bool				ScriptToggle(const char* szArgument);
	bool				SayMalformedStep(const char* szWhat, const char* szArgument);
	void				ShowLineArrow(Ptr<CCodeEditor> pEditor, uint32 uiLine, ARGB32 sColour);
	void				ShowStoppedLine(bool bWasStopped);
	bool				IsDisassemblyFocussed(void);
	bool				ShowAttachDialog(void);
};


#endif // __IDE_DEBUGGING_H__

