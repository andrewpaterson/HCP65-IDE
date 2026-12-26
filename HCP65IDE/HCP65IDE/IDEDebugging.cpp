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
#include "BaseLib/FileUtil.h"
#include "BaseLib/FatImageFile.h"
#include "EmulatorDebugLib/DebugLaunch.h"
#include "Assembler65Lib/Asm65Module.h"
#include "Assembler65Lib/Asm65ProfiledCore.h"
#include "BuildLib/BuildCard.h"
#include "WindowLib/DoubleClick.h"
#include "StandardLib/Objects.h"
#include "StandardLib/ClassDefines.h"
#include "IDEContent.h"
#include "IDEIcons.h"
#include "IDEDebugging.h"


#define IDE_DEBUG_POLL				20		//Milliseconds between looks at the debugger while debugging.
#define IDE_DEBUG_SCRIPT_BREAK		300		//Milliseconds a scripted break lets it run first.
#define IDE_DEBUG_STEP_TOO_LONG		120000	//Milliseconds a script's step waits before it says so (the checks stop a run at 300 s).


//The Debug menu's items, as Visual Studio has them.
//
//	Start Debugging (Continue)	F5				Step Into					F11
//	Stop Debugging				Shift+F5		Step Over					F10
//	Restart						Ctrl+Shift+F5	Step Out					Shift+F11
//	Break All					Ctrl+Alt+Pause	Toggle Breakpoint			F9
//	Attach to Emulator...						New Breakpoint at Address...
//												Delete All Breakpoints


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mpDebugMenu = NULL;
	mpDialog = NULL;
	mcDebugger.Init();
	mcDebugger.SetBreakpoints(&mpcContent->GetBreakpoints());
	mcDebugger.SetPaths(&mpcContent->GetPaths());
	mpcContent->GetBreakpoints()->SetDebugger(&mcDebugger);
	mcStop.Init(&mcDebugger);
	OTMallocHeld<CIDEDebugWindows>(mpWindows, pcContent, &mcStop);
	maszDefaultEmulatorPlatforms.Init();
	maszDefaultEmulators.Init();
	maszDefaultEmulatorDirectories.Init();
	mszStoppedFile.Init();
	muiStoppedLine = 0;
	muiShownViews = 0;
	maszDebugScript.Init();
	mszPostedCommand.Init();
	mbPostedRan = false;
	maszImageFiles.Init();
	maszImageCardPaths.Init();
	miDebugScriptTime = 0;
	miDebugScriptWait = 0;
	miDebugStepTime = 0;
	muiDebugStepsLeft = 0;
	mbDebugStepSaid = false;
	mbLineTablesDue = false;
	muiLineTableReads = 0;
	mbSessionSeen = false;
	mbProfileAfterBuild = false;
	mcProfileRun.Init();
	mapcProcessorRuns.Init();
	maszProcessorRunPaths.Init();
	mpProfileButton = NULL;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::Class(void)
{
	CIDEFeature::Class();
	M_Pointer(mpDebugMenu);
	M_Pointer(mpDialog);
	M_Pointer(mpDebugView);
	M_Pointer(mpDebugTool);
	M_Pointer(mpWindows);
	U_Unknown(CIDEDebugger, mcDebugger);
	U_Unknown(CIDEDebugStop, mcStop);
	U_Unknown(CArrayChars, maszDefaultEmulatorPlatforms);
	U_Unknown(CArrayChars, maszDefaultEmulators);
	U_Unknown(CArrayChars, maszDefaultEmulatorDirectories);
	U_String(mszStoppedFile);
	U_UInt32(muiStoppedLine);
	U_Size(muiShownViews);
	U_Unknown(CArrayChars, maszDebugScript);
	U_String(mszPostedCommand);
	U_Bool(mbPostedRan);
	U_Unknown(CArrayChars, maszImageFiles);
	U_Unknown(CArrayChars, maszImageCardPaths);
	U_Int64(miDebugScriptTime);
	U_Int64(miDebugScriptWait);
	U_Int64(miDebugStepTime);
	U_Size(muiDebugStepsLeft);
	U_Bool(mbDebugStepSaid);
	U_Bool(mbLineTablesDue);
	U_Size(muiLineTableReads);
	U_Bool(mbSessionSeen);
	U_Unknown(CIDEProfileRun, mcProfileRun);
	U_Unknown(CArrayTemplatePtr<CIDEProfileRun>, mapcProcessorRuns);
	U_Unknown(CArrayChars, maszProcessorRunPaths);
	M_Pointer(mpDebugButton);
	M_Pointer(mpProfileButton);
}


//////////////////////////////////////////////////////////////////////////
//
// An object's memory is freed without its destructor running, so it
// takes itself off what it listens to.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::Free(void)
{
	//An emulator being debugged is quit (or detached from).  The breakpoints, if they are still there, are no longer
	//its to send.
	if (mpcContent->GetBreakpoints().IsNotNull())
	{
		mpcContent->GetBreakpoints()->SetDebugger(NULL);
	}
	mszStoppedFile.Kill();
	mcStop.Kill();
	mcDebugger.Kill();
	ClearProcessorRuns();
	mapcProcessorRuns.Kill();
	maszProcessorRunPaths.Kill();
	mcProfileRun.Kill();
	maszDefaultEmulatorDirectories.Kill();
	maszDefaultEmulators.Kill();
	maszDefaultEmulatorPlatforms.Kill();
	maszDebugScript.Kill();
	mszPostedCommand.Kill();
	maszImageCardPaths.Kill();
	maszImageFiles.Kill();
}


//Debug's items, in order.
const char*	gaszDebugMenu[] = { "Debug.Start", "Run.Start", "Run.Profile", "Run.ShowProfile", "Run.ClearProfile", "Debug.Stop", "Run.Stop", "Debug.Restart", "Debug.BreakAll", "Debug.Attach", "Debug.StepInto", "Debug.StepOver",
							"Debug.StepOut", "Debug.ToggleBreakpoint", "Debug.NewBreakpoint", "Debug.NewDataBreakpoint", "Debug.DeleteBreakpoints", "Run.EditConfigurations", NULL };


//////////////////////////////////////////////////////////////////////////
//
// Debug's commands, with Visual Studio's keys.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::AddCommands(Ptr<CCommandSet> pCommands)
{
	Ptr<CImageCel>		pNoIcon;
	CColourFormatHelper	cFormat;

	mpcContent->GetWindow()->GetColourFormat(&cFormat);
	pCommands->Add("Debug.Start", "Start Debugging", "F5", CIDEIcons::CreateRunIcon(IRI_Debug, mpcContent->GetTheme()->GetColour(TC_Icon), &cFormat), this, &CIDEDebugging::StartDebugging);
	pCommands->Add("Debug.Stop", "Stop Debugging", "Shift+F5", pNoIcon, this, &CIDEDebugging::StopDebugging);
	pCommands->Add("Debug.Restart", "Restart", "Control+Shift+F5", pNoIcon, this, &CIDEDebugging::RestartDebugging);
	pCommands->Add("Debug.BreakAll", "Break All", "Control+Alt+Pause/Break", pNoIcon, this, &CIDEDebugging::BreakAll);
	pCommands->AddPosted("Debug.Attach", "Attach to Emulator...", "", pNoIcon, this, &CIDEDebugging::ShowAttachDialog);
	pCommands->Add("Debug.StepInto", "Step Into", "F11", pNoIcon, this, &CIDEDebugging::StepInto)->SetEnabledCheck(this, &CIDEDebugging::CanStep);
	pCommands->Add("Debug.StepOver", "Step Over", "F10", pNoIcon, this, &CIDEDebugging::StepOver)->SetEnabledCheck(this, &CIDEDebugging::CanStep);
	pCommands->Add("Debug.StepOut", "Step Out", "Shift+F11", pNoIcon, this, &CIDEDebugging::StepOut)->SetEnabledCheck(this, &CIDEDebugging::CanStep);
	pCommands->Add("Run.Profile", "Profile", "", CIDEIcons::CreateRunIcon(IRI_Profile, mpcContent->GetTheme()->GetColour(TC_Icon), &cFormat), this, &CIDEDebugging::StartProfiling);
	pCommands->Add("Run.ShowProfile", "Show Profile", "", pNoIcon, this, &CIDEDebugging::ShowProfile);
	pCommands->Add("Run.ClearProfile", "Clear Profile", "", pNoIcon, this, &CIDEDebugging::ClearProfile);
	mpcContent->GetBreakpoints()->AddCommands(pCommands);
	mpWindows->AddCommands(pCommands);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMenuContainer> CIDEDebugging::CreateDebugMenu(void)
{
	Ptr<CCommandSet>	pCommands;
	size				i;

	OTMallocHeld<CMenuContainer>(mpDebugMenu, mpcContent->GetWindow(), mpcContent->GetTheme());
	pCommands = mpcContent->GetCommands();
	for (i = 0; gaszDebugMenu[i]; i++)
	{
		mpDebugMenu->AddItem(pCommands->Find(gaszDebugMenu[i]));
	}
	mpWindows->AddDebugItems(mpDebugMenu);
	return mpDebugMenu;
}


//////////////////////////////////////////////////////////////////////////
//
// A path debugging was given (a load, the card, a line table): full, as
// CBuildWorkspace::ApplyRunConfiguration makes a run configuration's; one
// that isn't is taken from the startup solution's folder.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::ResolveEmulatorPath(const char* szPath, CChars* pszDest)
{
	ResolveBuildPath(mpcContent->GetSolutions()->GetStartupFile(), szPath, pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// A run configuration's path, full: relative to its solution's folder if
// it is shared, else to the workspace's file (GetRunConfigurationDirectory,
// as the user ruled: before, a shared one's were the workspace's), with
// Windows' separators as the committed ones have them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::ResolveRunPath(CRunConfiguration* pcRun, const char* szPath, CChars* pszDest)
{
	CFileUtil	cFileUtil;
	CChars		szPart;

	szPart.Init(szPath);
	cFileUtil.FixSeparators(&szPart);
	if (cFileUtil.IsAbsolutePath(szPart.Text()))
	{
		pszDest->Set(szPart);
	}
	else
	{
		pszDest->Set("");
		mpcContent->GetWorkspace()->GetRunConfigurationDirectory(pcRun, pszDest);
		cFileUtil.AppendToPath(pszDest, szPart.Text());
		cFileUtil.FullPath(pszDest);
	}
	szPart.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The external tool the chosen run configuration starts, both to run and
// to debug: its own, or without one its platform's default emulator (the
// HCP65's, the SFT board's), in
// its folder and with its arguments if it has them, or for GCC and MSVC
// the program they build of the startup solution's startup project, in the
// project's folder.  False, with why in pszMessage, if there is none.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::ChooseTool(CChars* pszExecutable, CChars* pszDirectory, CChars* pszArguments, CChars* pszMessage)
{
	CRunConfiguration*		pcRun;
	CBuildConfiguration*		pcConfiguration;
	CBuildWorkspaceSolution*	pcSolution;
	CFileUtil					cFileUtil;
	CChars						szFile;
	size						uiEmulator;

	pcSolution = mpcContent->GetWorkspace()->GetStartupSolution();
	pcRun = mpcContent->GetBuildConfigurations()->GetRunConfiguration();
	pcConfiguration = mpcContent->GetBuildConfigurations()->GetConfiguration();
	szFile.Init();
	pszDirectory->Set("");
	if ((pcRun != NULL) && pcRun->HasTool())
	{
		ResolveRunPath(pcRun, pcRun->GetTool(), pszExecutable);
		cFileUtil.SplitPath(pszExecutable->Text(), &szFile, pszDirectory);
		ChooseRunDirectory(pcRun, pszDirectory, pszArguments);
	}
	else if ((pcConfiguration != NULL) && ((uiEmulator = FindDefaultEmulator(pcConfiguration)) != ARRAY_ELEMENT_NOT_FOUND))
	{
		pszExecutable->Set(maszDefaultEmulators.GetText(uiEmulator));
		pszDirectory->Set(maszDefaultEmulatorDirectories.GetText(uiEmulator));
		ChooseRunDirectory(pcRun, pszDirectory, pszArguments);
	}
	else if ((pcConfiguration != NULL) && (pcSolution != NULL) && ChooseStartupProgram(pcSolution, pcConfiguration, pszExecutable))
	{
		//In the project's folder, as Visual Studio runs one.
		pszDirectory->Set(pcSolution->mcSolution.GetProject(pcSolution->GetStartupProject())->GetProject()->GetDirectory());
		ChooseRunDirectory(pcRun, pszDirectory, pszArguments);
	}
	else
	{
		pszMessage->Set("No tool is set for ");
		pszMessage->Append((pcRun != NULL) ? pcRun->GetName() : "this run configuration");
		pszMessage->Append(": give it one in Edit Configurations.");
		szFile.Kill();
		return false;
	}
	szFile.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The program a GCC or an MSVC build makes of pcSolution's startup
// project.  False if there is no such project, pcConfiguration doesn't
// build it, or its toolchain's programs need an emulator.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::ChooseStartupProgram(CBuildWorkspaceSolution* pcSolution, CBuildConfiguration* pcConfiguration, CChars* pszExecutable)
{
	if (pcSolution->GetStartupProject() == MAX_SIZE)
	{
		return false;
	}
	if (pcConfiguration->GetToolchain() == BT_GCC)
	{
		CGCCBuild::GetExecutablePath(pcSolution->mcSolution.GetDirectory(), pcConfiguration, pcSolution->GetStartupProjectName(), pszExecutable);
		return true;
	}
	return (pcConfiguration->GetToolchain() == BT_MSVC) && CMSVCBuild::GetExecutablePath(&pcSolution->mcSolution, pcConfiguration, pcSolution->mcSolution.GetProject(pcSolution->GetStartupProject()), pszExecutable);
}


//////////////////////////////////////////////////////////////////////////
//
// Start Without Debugging's card, for a configuration on a card (an HCP65
// program): made ready as debugging makes it (PrepareBuildCard), and the
// emulator's arguments for it added to paszArguments: the card, to close
// when its programs have all ended with the start up program's exit code,
// and where to keep the card if the run configuration says.  What was
// done goes in paszLines.  True with nothing done for a configuration not
// on a card; false, with why in pszMessage, if the program isn't built or
// the card can't be written.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::ChooseRunCard(CArrayChars* paszArguments, CArrayChars* paszLines, CChars* pszMessage)
{
	CBuildConfiguration*	pcConfiguration;
	CChars					szProgram;
	CChars					szCard;
	bool					bResult;

	pcConfiguration = mpcContent->GetBuildConfigurations()->GetConfiguration();
	if ((pcConfiguration == NULL) || !pcConfiguration->IsOnCard())
	{
		return true;
	}
	szProgram.Init();
	if (!CBuild::GetProgramPath(mpcContent->GetWorkspace()->GetStartupSolution()->mcSolution.GetDirectory(), pcConfiguration, &szProgram) || !CheckBuilt(pcConfiguration, szProgram.Text(), pszMessage))
	{
		szProgram.Kill();
		return false;
	}
	bResult = PrepareBuildCard(pcConfiguration, szProgram.Text(), paszLines, pszMessage);
	if (bResult)
	{
		szCard.Init();
		ResolveEmulatorPath(pcConfiguration->GetCard(), &szCard);
		paszArguments->Add(DEBUG_ARGUMENT_CARD);
		paszArguments->Add(szCard.Text());
		paszArguments->Add(IDE_EMULATOR_ARGUMENT_EXIT);
		if (pcConfiguration->GetKeepCard()[0] != '\0')
		{
			paszArguments->Add(IDE_EMULATOR_ARGUMENT_KEEP);
			paszArguments->Add(pcConfiguration->GetKeepCard());
		}
		szCard.Kill();
	}
	szProgram.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// What Start Without Debugging loads into the emulator it starts, as
// Start Debugging does (ChooseDebugLoads): the chosen configuration's
// <Load>s, then its built image if it is for no card, each with its
// address.  Nothing for a configuration built for this computer.  False,
// with why in pszMessage, if a file isn't there.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::ChooseRunLoads(CArrayChars* paszFiles, CArrayUint32* pauiAddresses, CChars* pszMessage)
{
	CBuildConfiguration*	pcConfiguration;
	CChars					szProgram;
	bool					bResult;

	pcConfiguration = mpcContent->GetBuildConfigurations()->GetConfiguration();
	if ((pcConfiguration == NULL) || (pcConfiguration->GetProcessorName() == NULL))
	{
		return true;
	}
	if (!ChooseLoadFirst(pcConfiguration, paszFiles, pauiAddresses, pszMessage))
	{
		return false;
	}
	if (pcConfiguration->IsOnCard() || !pcConfiguration->HasImage())
	{
		return true;
	}
	szProgram.Init();
	bResult = CBuild::GetProgramPath(mpcContent->GetWorkspace()->GetStartupSolution()->mcSolution.GetDirectory(), pcConfiguration, &szProgram) && CheckBuilt(pcConfiguration, szProgram.Text(), pszMessage);
	if (bResult)
	{
		paszFiles->Add(szProgram.Text());
		pauiAddresses->Add(pcConfiguration->GetImage()->GetLoad());
	}
	szProgram.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// pcConfiguration's <Load>s (a kernal, the boot loader), each with its
// address, after those already in paszFiles.  False, with why in
// pszMessage, if one isn't there: with the solution that builds it, if
// one in the workspace does.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::ChooseLoadFirst(CBuildConfiguration* pcConfiguration, CArrayChars* paszFiles, CArrayUint32* pauiAddresses, CChars* pszMessage)
{
	CFileUtil	cFileUtil;
	CChars		szFile;
	CChars		szSolution;
	size		i;

	szFile.Init();
	for (i = 0; i < pcConfiguration->NumLoads(); i++)
	{
		ResolveEmulatorPath(pcConfiguration->GetLoadFile(i), &szFile);
		if (!cFileUtil.Exists(szFile.Text()))
		{
			//Most often Boot.rom, Boot's solution not built yet.
			pszMessage->Set("Could not load ");
			mpcContent->GetPaths()->AppendShown(pszMessage, szFile.Text());
			pszMessage->Append(": it isn't there");
			szSolution.Init();
			if (FindBuildingSolution(szFile.Text(), &szSolution))
			{
				pszMessage->Append(": build ");
				mpcContent->GetPaths()->AppendShown(pszMessage, szSolution.Text());
				pszMessage->Append(" first");
			}
			pszMessage->Append('.');
			szSolution.Kill();
			szFile.Kill();
			return false;
		}
		paszFiles->Add(szFile.Text());
		pauiAddresses->Add(pcConfiguration->GetLoadAddress(i));
	}
	szFile.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// True if szProgram, what pcConfiguration builds, is there.  False, with
// pcConfiguration to build first in pszMessage, if not.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::CheckBuilt(CBuildConfiguration* pcConfiguration, const char* szProgram, CChars* pszMessage)
{
	CFileUtil	cFileUtil;

	if (cFileUtil.Exists(szProgram))
	{
		return true;
	}
	pszMessage->Set("Build ");
	pszMessage->Append(pcConfiguration->GetName());
	pszMessage->Append(" first: ");
	mpcContent->GetPaths()->AppendShown(pszMessage, szProgram);
	pszMessage->Append(" isn't there.");
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The run configuration's folder, if it has one, for the default already
// in pszDirectory, and its arguments (ChooseTool's
// three tools each did this before).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::ChooseRunDirectory(CRunConfiguration* pcRun, CChars* pszDirectory, CChars* pszArguments)
{
	if ((pcRun != NULL) && (pcRun->GetDirectory()[0] != '\0'))
	{
		ResolveRunPath(pcRun, pcRun->GetDirectory(), pszDirectory);
	}
	pszArguments->Set((pcRun != NULL) ? pcRun->GetArguments() : "");
}


//////////////////////////////////////////////////////////////////////////
//
// What debugging pcConfiguration loads into the emulator it starts: its
// <Load>s (a kernal), then its built image; the card it boots from (its
// Card), made ready by PrepareBuildCard: its built executable or module
// written onto that card for the kernal to run or load, and the base,
// folders and STARTUP.TXT of a run configuration that has them; and where
// the emulator keeps the card.  What was done goes in paszLines.  False,
// with why in pszMessage, if a file isn't there (it must have been built)
// or the card can't be written.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::ChooseDebugLoads(CBuildConfiguration* pcConfiguration, CChars* pszMessage, CArrayChars* paszLines)
{
	CChars			szFile;
	CChars			szCard;
	CArrayChars		aszFiles;
	CArrayUint32	auiAddresses;
	size			i;
	bool			bResult;

	//The card the emulator boots from, if the configuration says.
	szCard.Init();
	if (pcConfiguration->HasCard())
	{
		ResolveEmulatorPath(pcConfiguration->GetCard(), &szCard);
	}
	mcDebugger.SetCard(szCard.Text());
	mcDebugger.SetKeepCard(pcConfiguration->GetKeepCard());

	aszFiles.Init();
	auiAddresses.Init();
	bResult = ChooseLoadFirst(pcConfiguration, &aszFiles, &auiAddresses, pszMessage);
	for (i = 0; i < aszFiles.NumElements(); i++)
	{
		mcDebugger.AddLoad(aszFiles.GetText(i), *auiAddresses.Get(i));
	}
	auiAddresses.Kill();
	aszFiles.Kill();
	szFile.Init();
	if (!bResult || (CBuild::GetProgramPath(mpcContent->GetWorkspace()->GetStartupSolution()->mcSolution.GetDirectory(), pcConfiguration, &szFile) && !CheckBuilt(pcConfiguration, szFile.Text(), pszMessage)))
	{
		szFile.Kill();
		szCard.Kill();
		return false;
	}

	//The program, driver or kernal goes on the card the emulator boots from, where the boot loader or the kernal
	//finds it.
	bResult = PrepareBuildCard(pcConfiguration, szFile.Text(), paszLines, pszMessage);
	if (bResult && !pcConfiguration->IsOnCard() && pcConfiguration->HasImage())
	{
		mcDebugger.AddLoad(szFile.Text(), pcConfiguration->GetImage()->GetLoad());
	}
	szFile.Kill();

	//What is loaded may have been built since the line tables were read.  The images read as they are should be the
	//ones on the card.
	if (bResult)
	{
		ReadLineTables();
		CheckCardImages(szCard.Text(), paszLines);
	}
	szCard.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Gives the debugger the chosen configuration's processor and (bLaunch)
// emulator: the chosen run configuration's tool (see ChooseTool).
// False, told in the Build tab, if it has no processor (MSVC, GCC) or no
// emulator.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::ChooseEmulator(bool bLaunch)
{
	CBuildConfiguration*	pcConfiguration;
	const char*				szProcessor;
	CChars					szExecutable;
	CChars					szDirectory;
	CChars					szArguments;
	CChars					szMessage;
	CArrayChars				aszLines;
	bool					bResult;

	pcConfiguration = mpcContent->GetBuildConfigurations()->GetConfiguration();
	szMessage.Init();
	szExecutable.Init();
	szDirectory.Init();
	szArguments.Init();
	bResult = false;
	if (pcConfiguration == NULL)
	{
		szMessage.Set("Choose a configuration to debug.");
	}
	else if ((szProcessor = pcConfiguration->GetProcessorName()) == NULL)
	{
		szMessage.Set(pcConfiguration->GetName());
		szMessage.Append(" is built for this computer (");
		szMessage.Append(CBuildConfiguration::GetToolchainName(pcConfiguration->GetToolchain()));
		szMessage.Append("): there is no emulator to debug it in.");
	}
	else
	{
		mcDebugger.SetProcessor(szProcessor);
		mcDebugger.ClearLoads();
		mcDebugger.SetBreakpointSpace(pcConfiguration->GetBreakpointSpace());
		mcDebugger.SetOwnProgram((pcConfiguration->HasExecutable() && pcConfiguration->HasCard()) ? pcConfiguration->GetCardPath() : NULL);
		bResult = true;
		if (!bLaunch)
		{
			//Attached to: the emulator is whatever is running, checked when it says what it is.
		}
		else if (ChooseTool(&szExecutable, &szDirectory, &szArguments, &szMessage))
		{
			mcDebugger.SetEmulator(szExecutable.Text(), szDirectory.Text(), szArguments.Text());
		}
		else
		{
			bResult = false;
		}

		//What the configuration builds goes into the emulator it starts (or onto its card); it must have been built.
		aszLines.Init();
		if (bResult && bLaunch)
		{
			bResult = ChooseDebugLoads(pcConfiguration, &szMessage, &aszLines);
		}
		mpcContent->GetBuilding()->GetBuildPane()->AppendLines(&aszLines);
		aszLines.Kill();
	}

	if (!bResult)
	{
		aszLines.Init();
		aszLines.Add(szMessage.Text());
		mpcContent->GetBuilding()->GetBuildPane()->AppendLines(&aszLines);
		aszLines.Kill();
		mpcContent->GetDock()->Show(mpcContent->GetBuilding()->GetBuildTool());
	}
	szArguments.Kill();
	szDirectory.Kill();
	szExecutable.Kill();
	szMessage.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// What the debugger has told since (what it started), in the Build tab.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::ShowDebugMessages(void)
{
	CArrayChars	aszLines;

	aszLines.Init();
	mcDebugger.TakeMessages(&aszLines);
	mpcContent->GetBuilding()->GetBuildPane()->AppendLines(&aszLines);
	aszLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// F5: starts the emulator under the debugger (it runs to the first
// breakpoint), or continues it from where it stopped.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::StartDebugging(void)
{
	bool	bResult;

	if (mcDebugger.IsStopped())
	{
		bResult = mcDebugger.Continue();
	}
	else if (!mcDebugger.IsDebugging())
	{
		if (!PrepareDebugging(true))
		{
			return false;
		}
		bResult = mcDebugger.Start(false);
		ShowDebugMessages();
	}
	else
	{
		return false;
	}
	ShowDebugging();
	UpdateDebugView(false);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Profile: builds first, as IntelliJ IDEA's does (NextIDEWork.txt item 17
// question 16), then, if the build succeeded, starts the emulator in a
// profiled session that counts the configuration's program and takes no
// breakpoints (StartBuiltProfile).  When it ends the counts are added to
// the configuration's profile file (SaveProfile).  False if a session or
// a build is running, or the build couldn't start.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::StartProfiling(void)
{
	if (mcDebugger.IsDebugging() || mbProfileAfterBuild || mpcContent->GetBuilding()->IsBuilding())
	{
		return false;
	}
	mbProfileAfterBuild = true;
	if (!mpcContent->GetBuilding()->Build())
	{
		mbProfileAfterBuild = false;
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A build has finished (CIDEBuilding::FinishBuild).  If Profile started
// it, the profiled session starts once the build's output is in the
// Build tab, if it succeeded; if it failed or was cancelled, nothing is
// run, the Build tab saying why.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::BuildFinished(bool bSucceeded)
{
	if (!mbProfileAfterBuild)
	{
		return;
	}
	if (!bSucceeded)
	{
		mbProfileAfterBuild = false;
		return;
	}
	mpcContent->GetWindow()->Post(this, &CIDEDebugging::StartBuiltProfile);
}


//////////////////////////////////////////////////////////////////////////
//
// The profiled session started on what Profile built, its messages in
// the Build tab after the build's (which PrepareDebugging would clear).
// Told there if the program can't be profiled.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::StartBuiltProfile(void)
{
	CBuildConfiguration*	pcConfiguration;
	CChars					szMessage;
	size					i;
	bool					bResult;

	mbProfileAfterBuild = false;
	if (mcDebugger.IsDebugging() || !ChooseEmulator(true))
	{
		return;
	}
	szMessage.Init();
	if (!PrepareProfile(&szMessage))
	{
		ShowBuildLine(szMessage.Text());
		mpcContent->GetDock()->Show(mpcContent->GetBuilding()->GetBuildTool());
		szMessage.Kill();
		return;
	}
	ShowBuildLine(szMessage.Text());
	szMessage.Kill();
	mcDebugger.SetProfile(mcProfileRun.GetProgram());
	pcConfiguration = mpcContent->GetBuildConfigurations()->GetConfiguration();
	if (pcConfiguration->HasModule())
	{
		mcDebugger.SetProfileModule(pcConfiguration->GetCardPath(), mcProfileRun.GetModuleBase());
	}
	for (i = 0; i < mapcProcessorRuns.NumElements(); i++)
	{
		mcDebugger.AddProcessorProfile(mapcProcessorRuns.GetPtr(i)->GetProgram(), maszProcessorRunPaths.GetText(i));
	}
	bResult = mcDebugger.Start(false);
	ShowDebugMessages();
	if (!bResult)
	{
		mcDebugger.SetProfile(NULL);
		mcProfileRun.Clear();
		ClearProcessorRuns();
		return;
	}
	ShowDebugging();
	UpdateDebugView(false);
}


//////////////////////////////////////////////////////////////////////////
//
// The configuration's program made ready to profile: its map and line
// table read, and its profile file if it is there.  pszMessage says which
// file it will add to, or why it can't be profiled: a program, a kernal
// or a driver on the card, built with its map, is.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::PrepareProfile(CChars* pszMessage)
{
	CBuildConfiguration*	pcConfiguration;
	const char*				szLetters;
	CChars					szProgram;
	CChars					szProfile;
	bool					bResult;

	pcConfiguration = mpcContent->GetBuildConfigurations()->GetConfiguration();
	szLetters = (pcConfiguration->GetToolchain() == BT_65C64) ? ASM65_PROFILE_REGISTERS_65C64 : ASM65_PROFILE_REGISTERS_W65C816;
	szProgram.Init();
	szProfile.Init();
	bResult = false;
	if (!CBuild::GetProgramPath(mpcContent->GetWorkspace()->GetStartupSolution()->mcSolution.GetDirectory(), pcConfiguration, &szProgram))
	{
		pszMessage->Set(pcConfiguration->GetName());
		pszMessage->Append(" links no program, kernal or driver: there is nothing to profile.");
	}
	else if (pcConfiguration->HasModule() && !pcConfiguration->HasCard())
	{
		//A driver is counted where the kernal loads it, from the card the run boots.
		pszMessage->Set(pcConfiguration->GetName());
		pszMessage->Append(" puts its driver on no card for the kernal to load: there is nothing to profile.");
	}
	else if (!GetProfileFile(&szProfile))
	{
		pszMessage->Set("The startup solution has no application to profile.");
	}
	else if (mcProfileRun.Prepare(szProgram.Text(), pcConfiguration->HasModule(), szProfile.Text(), szLetters, pszMessage))
	{
		pszMessage->Set("Profiling into ");
		mpcContent->GetPaths()->AppendShown(pszMessage, szProfile.Text());
		PrepareProcessorProfiles(pszMessage);
		bResult = true;
	}
	szProfile.Kill();
	szProgram.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The coprocessor programs on the card made ready to profile too, each
// into its own project's profile file, named after the startup program's
// in pszMessage, which this ends: "Profiling into Host.profile,
// Cubes.profile."  One that can't be is said, and isn't counted.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::PrepareProcessorProfiles(CChars* pszMessage)
{
	CBuildConfiguration*	pcOther;
	CIDEProfileRun*			pcRun;
	CChars					szProgram;
	CChars					szProfile;
	CChars					szWhy;
	CArrayChars				aszRefused;
	CArrayInt				aiOthers;
	size					uiOther;
	size					i;

	ClearProcessorRuns();
	aiOthers.Init();
	aszRefused.Init();
	szProgram.Init();
	szProfile.Init();
	szWhy.Init();
	mpcContent->GetWorkspace()->GetCardPrograms(mpcContent->GetBuildConfigurations()->GetConfigurationName(), BP_Coprocessor, &aiOthers);
	for (i = 0; (i < aiOthers.NumElements()) && (mapcProcessorRuns.NumElements() < IDE_MAX_PROCESSOR_PROFILES); i++)
	{
		uiOther = (size)aiOthers.GetValue(i);
		pcOther = mpcContent->GetWorkspace()->FindConfiguration(uiOther, mpcContent->GetBuildConfigurations()->GetConfigurationName());
		if (!pcOther->IsHCP65() || !CBuild::GetProgramPath(mpcContent->GetWorkspace()->GetSolution(uiOther)->mcSolution.GetDirectory(), pcOther, &szProgram) ||
			!GetSolutionProfileFile(mpcContent->GetWorkspace()->GetSolution(uiOther), pcOther, &szProfile))
		{
			continue;
		}
		pcRun = NewMalloc<CIDEProfileRun>();
		pcRun->Init();
		if (!pcRun->Prepare(szProgram.Text(), false, szProfile.Text(), ASM65_PROFILE_REGISTERS_W65C816, &szWhy))
		{
			aszRefused.Add(pcOther->GetCardPath())->Append(" isn't profiled: ")->Append(szWhy);
			SafeKill(pcRun);
			continue;
		}
		mapcProcessorRuns.Add(pcRun);
		maszProcessorRunPaths.Add(pcOther->GetCardPath());
		mpcContent->GetPaths()->AppendShown(pszMessage->Append(", "), szProfile.Text());
	}
	pszMessage->Append('.');
	for (i = 0; i < aszRefused.NumElements(); i++)
	{
		pszMessage->Append("  ")->Append(aszRefused.GetText(i));
	}
	szWhy.Kill();
	szProfile.Kill();
	szProgram.Kill();
	aszRefused.Kill();
	aiOthers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// No coprocessor program is profiled.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::ClearProcessorRuns(void)
{
	CIDEProfileRun*	pcRun;
	size			i;

	for (i = 0; i < mapcProcessorRuns.NumElements(); i++)
	{
		pcRun = mapcProcessorRuns.GetPtr(i);
		SafeKill(pcRun);
	}
	mapcProcessorRuns.ReInit();
	maszProcessorRunPaths.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// The profiled session has ended: its counts, if they came, are added to
// the profile file, and the status line says so.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::SaveProfile(void)
{
	CAsmProfileCounts*	pcCounts;
	CIDEProfileRun*		pcRun;
	CChars				szMessage;
	CChars				szWhy;
	CArrayInt			aiWritten;
	CArrayChars			aszWritten;
	size				uiProgram;
	size				i;
	bool				bWritten;

	bWritten = false;
	szMessage.Init();
	szWhy.Init();
	aszWritten.Init();
	if (!mcDebugger.HasProfileCounts())
	{
		szMessage.Set("The profiled run ended without its counts: nothing was written.");
	}
	else if (mcProfileRun.Save(mcDebugger.GetProfileCounts(), &szMessage))
	{
		szMessage.Set("Profile written: ");
		mpcContent->GetPaths()->AppendShown(&szMessage, mcProfileRun.GetFile());
		aszWritten.Add(mcProfileRun.GetFile());
		bWritten = true;
	}

	//Each coprocessor program's counts, from each coprocessor that ran it, added to its own file.
	aiWritten.Init();
	for (i = 0; i < mcDebugger.NumProcessorProfiles(); i++)
	{
		pcCounts = mcDebugger.GetProcessorProfileCounts(i, &uiProgram);
		pcRun = mapcProcessorRuns.SafeGetPtr(uiProgram);
		if (!pcCounts || !pcRun)
		{
			continue;
		}
		if (!pcRun->Save(pcCounts, &szWhy))
		{
			ShowBuildLine(szWhy.Text());
		}
		else if (aiWritten.Find((int)uiProgram) == ARRAY_ELEMENT_NOT_FOUND)
		{
			aiWritten.Add((int)uiProgram);
			if (!bWritten)
			{
				szMessage.Set("Profile written: ");
			}
			else
			{
				szMessage.Append(", ");
			}
			mpcContent->GetPaths()->AppendShown(&szMessage, pcRun->GetFile());
			aszWritten.Add(pcRun->GetFile());
			bWritten = true;
		}
	}
	aiWritten.Kill();
	szWhy.Kill();
	if (bWritten)
	{
		szMessage.Append('.');
	}
	ShowBuildLine(szMessage.Text());
	if (bWritten)
	{
		//What it measured, in the Profiler, as IntelliJ IDEA's opens when a profiled run ends: the startup program's
		//first, the coprocessor programs' in its box.
		mpcContent->GetProfiler()->ShowFiles(&aszWritten);
	}
	mpcContent->ShowStatus(szMessage.Text());
	aszWritten.Kill();
	szMessage.Kill();
	mcDebugger.SetProfile(NULL);
	mcProfileRun.Clear();
	ClearProcessorRuns();
}


//////////////////////////////////////////////////////////////////////////
//
// Show Profile: the configuration's profile file in the Profiler.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::ShowProfile(void)
{
	CChars	szProfile;
	bool	bResult;

	szProfile.Init();
	if (!GetProfileFile(&szProfile))
	{
		mpcContent->ShowStatus("There is no configuration's profile to show.");
		szProfile.Kill();
		return false;
	}
	bResult = mpcContent->GetProfiler()->Show(szProfile.Text());
	szProfile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Clear Profile: the configuration's profile file is deleted, so the next
// Profile starts it again and the next build has no profile.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::ClearProfile(void)
{
	CFileUtil	cFileUtil;
	CChars		szProfile;
	CChars		szMessage;
	bool		bResult;

	szProfile.Init();
	szMessage.Init();
	bResult = false;
	if (mpcContent->GetBuildConfigurations()->GetConfiguration() == NULL || !GetProfileFile(&szProfile))
	{
		szMessage.Set("There is no configuration's profile to clear.");
	}
	else if (!cFileUtil.Exists(szProfile.Text()))
	{
		szMessage.Set("There is no profile to clear: ");
		mpcContent->GetPaths()->AppendShown(&szMessage, szProfile.Text());
		szMessage.Append(" isn't there.");
	}
	else if (!cFileUtil.Delete(szProfile.Text()))
	{
		szMessage.Set("Could not delete ");
		mpcContent->GetPaths()->AppendShown(&szMessage, szProfile.Text());
		szMessage.Append('.');
	}
	else
	{
		mpcContent->GetProfiler()->Show(szProfile.Text());
		szMessage.Set("Profile cleared: ");
		mpcContent->GetPaths()->AppendShown(&szMessage, szProfile.Text());
		szMessage.Append(" deleted.");
		bResult = true;
	}
	mpcContent->ShowStatus(szMessage.Text());
	szMessage.Kill();
	szProfile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The chosen configuration's profile file: beside the startup solution's
// startup project (CHCP65Build::GetProfileFile), as a build reads it.
// False if there is no configuration or no application.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::GetProfileFile(CChars* pszDest)
{
	CBuildWorkspaceSolution*	pcSolution;
	CBuildConfiguration*		pcConfiguration;

	pcSolution = mpcContent->GetWorkspace()->GetStartupSolution();
	pcConfiguration = mpcContent->GetBuildConfigurations()->GetConfiguration();
	if ((pcSolution == NULL) || (pcConfiguration == NULL))
	{
		return false;
	}
	return GetSolutionProfileFile(pcSolution, pcConfiguration, pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// pcSolution's profile file in pcConfiguration (its configuration): beside
// its startup project.  False if it has no application.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::GetSolutionProfileFile(CBuildWorkspaceSolution* pcSolution, CBuildConfiguration* pcConfiguration, CChars* pszDest)
{
	size	uiProject;

	uiProject = pcSolution->GetStartupProject();
	if ((uiProject == MAX_SIZE) || (pcSolution->mcSolution.GetProject(uiProject)->GetProject() == NULL))
	{
		return false;
	}
	CHCP65Build::GetProfileFile(pcSolution->mcSolution.GetProject(uiProject)->GetProject(), pcConfiguration, pszDest);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A line added to the Build tab.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::ShowBuildLine(const char* szLine)
{
	CArrayChars	aszLines;

	aszLines.Init();
	aszLines.Add(szLine);
	mpcContent->GetBuilding()->GetBuildPane()->AppendLines(&aszLines);
	aszLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The toolbar's Debug and Profile buttons, after Run, icons as IntelliJ
// IDEA's are.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CButton> CIDEDebugging::CreateDebugButton(Ptr<CToolbar> pToolbar)
{
	mpDebugButton = pToolbar->AddCommand(mpcContent->GetCommands()->Find("Debug.Start"));
	return mpDebugButton;
}


Ptr<CButton> CIDEDebugging::CreateProfileButton(Ptr<CToolbar> pToolbar)
{
	mpProfileButton = pToolbar->AddCommand(mpcContent->GetCommands()->Find("Run.Profile"));
	return mpProfileButton;
}


Ptr<CButton> CIDEDebugging::GetDebugButton(void) const { return mpDebugButton; }
Ptr<CButton> CIDEDebugging::GetProfileButton(void) const { return mpProfileButton; }


//////////////////////////////////////////////////////////////////////////
//
// Before the emulator is started (bLaunch) or attached to: the Build tab
// cleared for its messages and the emulator chosen.  False if there is
// none (F5, F11 and Attach each did this before).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::PrepareDebugging(bool bLaunch)
{
	mpcContent->GetBuilding()->GetBuildPane()->Clear();
	return ChooseEmulator(bLaunch);
}


//////////////////////////////////////////////////////////////////////////
//
// Once debugging has started: its tool and windows shown, and the
// debugger polled.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::ShowDebugging(void)
{
	mpcContent->GetDock()->Show(mpDebugTool);
	mpWindows->DebuggingStarted();
	mpcContent->GetWindow()->RequestTick(IDE_DEBUG_POLL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::StopDebugging(void)
{
	if (!mcDebugger.IsDebugging())
	{
		return false;
	}
	mcDebugger.Stop();
	UpdateDebugView(false);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::RestartDebugging(void)
{
	bool	bResult;

	bResult = mcDebugger.Restart();
	UpdateDebugView(false);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::BreakAll(void)
{
	return mcDebugger.Break();
}


//////////////////////////////////////////////////////////////////////////
//
// The steps are greyed while the processor chosen in Processors is a
// coprocessor running nothing, as IntelliJ IDEA greys them for a thread
// that isn't suspended; otherwise as they were.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::CanStep(void)
{
	return !mcDebugger.IsChosenIdle();
}


//////////////////////////////////////////////////////////////////////////
//
// F11.  Not debugging, it starts the emulator stopped at its first
// instruction, as Visual Studio starts at the program's first line.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::StepInto(void)
{
	bool	bResult;

	if (!mcDebugger.IsDebugging())
	{
		if (!PrepareDebugging(true))
		{
			return false;
		}
		bResult = mcDebugger.Start(true);
		ShowDebugMessages();
		ShowDebugging();
	}
	else if (IsDisassemblyFocussed())
	{
		bResult = mcDebugger.StepInto();
	}
	else
	{
		bResult = mcDebugger.StepLine(false);
	}
	UpdateDebugView(false);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// F10.  Not debugging, it starts at the first instruction as F11 does.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::StepOver(void)
{
	bool	bResult;

	if (!mcDebugger.IsDebugging())
	{
		return StepInto();
	}
	bResult = IsDisassemblyFocussed() ? mcDebugger.StepOver() : mcDebugger.StepLine(true);
	UpdateDebugView(false);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Steps are by instruction in the disassembly, by source line elsewhere.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::IsDisassemblyFocussed(void)
{
	return mpcContent->GetWindow()->GetFocus()->GetFocussedComponent() == mpDebugView->GetDisassembly();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::StepOut(void)
{
	bool	bResult;

	mpWindows->SteppingOut();
	bResult = mcDebugger.StepOut();
	UpdateDebugView(false);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Asks for a number (hexadecimal with bHex; a leading $ is allowed).
// False if cancelled or it isn't one.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::ShowAddressDialog(const char* szTitle, const char* szLabel, const char* szDefault, bool bHex, uint32* puiValue)
{
	CTextField*	pcField;
	const char*	szText;
	char*		szEnd;
	bool		bResult;

	bResult = false;
	OTMallocHeld<CDialog>(mpDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), szTitle);
	pcField = &mpDialog->AddTextField(szLabel, szDefault);
	if (mpDialog->Show(IDE_DEBUG_DIALOG_WIDTH))
	{
		szText = pcField->GetText();
		while (*szText == ' ')
		{
			szText++;
		}
		if (bHex && (*szText == '$'))
		{
			szText++;
		}
		if (*szText != '\0')
		{
			*puiValue = (uint32)strtoul(szText, &szEnd, bHex ? 16 : 10);
			bResult = (*szEnd == '\0') || (*szEnd == ' ');
		}
	}
	mpDialog = NULL;
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Asks for the port an emulator started with --debug-tcp printed.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::ShowAttachDialog(void)
{
	uint32	uiPort;

	if (mcDebugger.IsDebugging() || !ShowAddressDialog("Attach to Emulator", "Port", "", false, &uiPort))
	{
		return false;
	}
	return AttachDebugger((int)uiPort);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::AttachDebugger(int iPort)
{
	bool	bResult;

	if (!PrepareDebugging(false))
	{
		return false;
	}
	bResult = mcDebugger.Attach(iPort);
	ShowDebugMessages();
	ShowDebugging();
	UpdateDebugView(false);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The emulator's output goes in the Build tab.  While debugging it is
// looked at again soon.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::PollDebugger(Ptr<CWindow> pWindow)
{
	CArrayChars	aszOutput;
	bool		bChanged;
	bool		bStopped;

	CheckSession();
	mpWindows->Poll(GetDebugTickCount());
	if (!mcDebugger.IsDebugging())
	{
		ShowStoppedLine(false);
		RunDebugScript();
		if (maszDebugScript.NumElements() != 0)
		{
			pWindow->RequestTick(IDE_DEBUG_POLL);
		}
		return;
	}

	bStopped = mcDebugger.IsStopped();
	aszOutput.Init();
	bChanged = mcDebugger.Poll(&aszOutput);
	mpcContent->GetBuilding()->GetBuildPane()->AppendLines(&aszOutput);
	aszOutput.Kill();
	if (bChanged)
	{
		UpdateDebugView(false);
		if (!bStopped && mcDebugger.IsStopped())
		{
			mpcContent->GetDock()->Show(mpDebugTool);
		}
	}
	//Also when only the views changed (a processor chosen in Processors, its registers come): it does nothing else.
	ShowStoppedLine(bStopped);
	mpWindows->Poll(GetDebugTickCount());

	RunDebugScript();
	CheckSession();
	if (mcDebugger.IsDebugging() || (maszDebugScript.NumElements() != 0))
	{
		pWindow->RequestTick(IDE_DEBUG_POLL);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// As a debugging session starts, the toolbar's run configuration can't be
// chosen; as it ends it can again, and the line tables asked for while it
// was live are read.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::CheckSession(void)
{
	bool	bDebugging;

	bDebugging = mcDebugger.IsDebugging();
	if (bDebugging == mbSessionSeen)
	{
		return;
	}
	mbSessionSeen = bDebugging;
	mpcContent->GetBuildConfigurations()->SetRunConfigurationChoosable(!bDebugging);
	if (!bDebugging && mbLineTablesDue)
	{
		ReadLineTables();
	}
	if (!bDebugging && mcDebugger.IsProfiling())
	{
		SaveProfile();
	}
}


bool CIDEDebugging::IsDebugging(void) const { return mcDebugger.IsDebugging(); }


//////////////////////////////////////////////////////////////////////////
//
// The Debug tab.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::UpdateDebugView(bool bKeepCaret)
{
	mpDebugView->Update(&mcDebugger, bKeepCaret);
}


//////////////////////////////////////////////////////////////////////////
//
// HCP65_IDE_DEBUG's comma separated commands, for checking the debugger:
// start (F5), into (F11), over (F10), out (Shift+F11), break (Break All,
// once it has run a little), restart, stop, bp:<hex address> and
// toggle (F9 at the disassembly's caret), stopped (until it is stopped),
// buildtab (the Build tab shown),
// line:<line> (a source breakpoint toggled on the open file's line, 1
// based), built (until HCP65_IDE_BUILD's build has finished),
// answered:<n> (until the script has answered n dialogs),
// wait:<milliseconds>, printbreakpoints (each source breakpoint, the line
// it is bound to and its addresses), printlinetables (how many times the
// line tables were read, and whether a read waits for the session to end),
// printstopped (whether it is
// stopped, the program address as the target writes it and the source
// line shown, then the Debug tab's status), and the debugger's windows'
// (their steps in FindDebugStep's table).  Each but bp, buildtab, line, built, answered,
// wait, the prints and the windows' waits for the debugger to be stopped
// (or not debugging, for start).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::SetDebugScript(const char* szCommands)
{
	maszDebugScript.Kill();
	maszDebugScript.Init();
	maszDebugScript.Split(szCommands, ',');
	miDebugScriptTime = GetDebugTickCount();
	mpcContent->GetWindow()->RequestTick(IDE_DEBUG_POLL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::IsDebugScriptRunning(void) const
{
	return maszDebugScript.NumElements() != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The debugger's script's step szCommand's row, NULL if it is none
// (as the user ruled; before, its 28 names were an if chain, and the
// windows' a second).  The rows are in the order they are looked for;
// the IDE's own steps (CIDEScript::IsCommand) are asked before these.
// Those that wait for what they name: stopped, built (no build
// running), analysed (no Analyse Solution waiting for the index), fixed (no finding's fix still being
// applied, and the index has its edits), ran (no run configuration's tool running), searched (no Find
// Duplicates search under way), settled (stopped, with everything the
// windows read of the stop come), indexshown (the
// Indexing tab shows the last indexing's end), checked (the active
// file's problems found), gitread (git's statuses shown), gitdone (nothing
// being done to a repository, and the statuses, the log and the histories
// shown),
// annotated
// (every Annotate with Git Blame's blame ended and shown), and
// editsdone, placesshown, completed, claudedone, indexcalls:, ended and diskfile:
// (Docs/ide/checks.md); profiling (the profiled program counted: a
// driver's once the kernal has loaded it, or the session gone).  stopped
// and settled say so and end when there is no session.  wait:<ms> waits a time;
// waitdelay:<name> waits out one of the IDE's own delays (ScriptWaitdelay).
// The windows' steps, done at once: printcallstack; printprocessors;
// processor:<n> (chosen in Processors, 0 the main one); printthreads;
// thread:<n> (chosen in Threads, 0 the first row); print:<window>
// (Locals, Autos, Watch1-4, QuickWatch, DataTip: each value shown,
// CIDEValuesPane::Print); watch:<n>:<expression> (added to Watch n);
// frame:<n> (the call chosen in Call Stack, 0 the innermost);
// open:<window>:<path> (a value opened, "cSquare/CShape");
// set:<window>:<path>:<text> (typed into its Value);
// databreak:<window>:<path>; hex (Hexadecimal Display toggled);
// datatip:<line>:<column> (the data tip there in the active editor, 1
// based).  One with the wrong number of parts says so.
//
//////////////////////////////////////////////////////////////////////////
const SIDEDebugStep* CIDEDebugging::FindDebugStep(const char* szCommand)
{
	static const SIDEDebugStep	asSteps[] =
	{
		{ "bp:", true, IDSW_Any, &CIDEDebugging::ScriptBp },
		{ "wait:", true, IDSW_Any, &CIDEDebugging::ScriptWait },
		{ "waitdelay:", true, IDSW_Any, &CIDEDebugging::ScriptWaitdelay },
		{ "buildtab", false, IDSW_Any, &CIDEDebugging::ScriptBuildtab },
		{ "line:", true, IDSW_Any, &CIDEDebugging::ScriptLine },
		{ "stopped", false, IDSW_Any, &CIDEDebugging::ScriptStopped },
		{ "built", false, IDSW_Any, &CIDEDebugging::ScriptBuilt },
		{ "analysed", false, IDSW_Any, &CIDEDebugging::ScriptAnalysed },
		{ "fixed", false, IDSW_Any, &CIDEDebugging::ScriptFixed },
		{ "settled", false, IDSW_Any, &CIDEDebugging::ScriptSettled },
		{ "ran", false, IDSW_Any, &CIDEDebugging::ScriptRan },
		{ "searched", false, IDSW_Any, &CIDEDebugging::ScriptSearched },
		{ "indexshown", false, IDSW_Any, &CIDEDebugging::ScriptIndexshown },
		{ "checked", false, IDSW_Any, &CIDEDebugging::ScriptChecked },
		{ "gitread", false, IDSW_Any, &CIDEDebugging::ScriptGitread },
		{ "annotated", false, IDSW_Any, &CIDEDebugging::ScriptAnnotated },
		{ "gitdone", false, IDSW_Any, &CIDEDebugging::ScriptGitdone },
		{ "editsdone", false, IDSW_Any, &CIDEDebugging::ScriptEditsdone },
		{ "placesshown", false, IDSW_Any, &CIDEDebugging::ScriptPlacesshown },
		{ "completed", false, IDSW_Any, &CIDEDebugging::ScriptCompleted },
		{ "claudedone", false, IDSW_Any, &CIDEDebugging::ScriptClaudedone },
		{ "indexcalls:", true, IDSW_Any, &CIDEDebugging::ScriptIndexcalls },
		{ "ended", false, IDSW_Any, &CIDEDebugging::ScriptEnded },
		{ "profiling", false, IDSW_Any, &CIDEDebugging::ScriptProfiling },
		{ "diskfile:", true, IDSW_Any, &CIDEDebugging::ScriptDiskfile },
		{ "printindexserver", false, IDSW_Any, &CIDEDebugging::ScriptPrintindexserver },
		{ "printregistration", false, IDSW_Any, &CIDEDebugging::ScriptPrintregistration },
		{ "registerindex", false, IDSW_Any, &CIDEDebugging::ScriptRegisterindex },
		{ "printbreakpoints", false, IDSW_Any, &CIDEDebugging::ScriptPrintbreakpoints },
		{ "printlinetables", false, IDSW_Any, &CIDEDebugging::ScriptPrintlinetables },
		{ "printprofile:", true, IDSW_Any, &CIDEDebugging::ScriptPrintprofile },
		{ "printprofiler", false, IDSW_Any, &CIDEDebugging::ScriptPrintprofiler },
		{ "profilersort:", true, IDSW_Any, &CIDEDebugging::ScriptProfilersort },
		{ "profilerjump:", true, IDSW_Any, &CIDEDebugging::ScriptProfilerjump },
		{ "profilerchoose:", true, IDSW_Any, &CIDEDebugging::ScriptProfilerchoose },
		{ "printstopped", false, IDSW_Any, &CIDEDebugging::ScriptPrintstopped },
		{ "printcallstack", false, IDSW_Any, &CIDEDebugging::ScriptPrintcallstack },
		{ "printprocessors", false, IDSW_Any, &CIDEDebugging::ScriptPrintprocessors },
		{ "processor:", true, IDSW_Stopped, &CIDEDebugging::ScriptProcessor },
		{ "printthreads", false, IDSW_Any, &CIDEDebugging::ScriptPrintthreads },
		{ "thread:", true, IDSW_Stopped, &CIDEDebugging::ScriptThread },
		{ "print:", true, IDSW_Any, &CIDEDebugging::ScriptPrint },
		{ "watch:", true, IDSW_Any, &CIDEDebugging::ScriptWatch },
		{ "frame:", true, IDSW_Any, &CIDEDebugging::ScriptFrame },
		{ "open:", true, IDSW_Any, &CIDEDebugging::ScriptOpen },
		{ "set:", true, IDSW_Any, &CIDEDebugging::ScriptSet },
		{ "databreak:", true, IDSW_Any, &CIDEDebugging::ScriptDatabreak },
		{ "databreakenabled:", true, IDSW_Any, &CIDEDebugging::ScriptDatabreakenabled },
		{ "hex", false, IDSW_Any, &CIDEDebugging::ScriptHex },
		{ "datatip:", true, IDSW_Any, &CIDEDebugging::ScriptDatatip },
		{ "answered:", true, IDSW_Any, &CIDEDebugging::ScriptAnswered },
		{ "break", false, IDSW_Any, &CIDEDebugging::ScriptBreak },
		{ "start", false, IDSW_Any, &CIDEDebugging::ScriptStart },
		{ "into", false, IDSW_StoppedOrIdle, &CIDEDebugging::ScriptInto },
		{ "over", false, IDSW_Stopped, &CIDEDebugging::ScriptOver },
		{ "out", false, IDSW_Stopped, &CIDEDebugging::ScriptOut },
		{ "continue", false, IDSW_Stopped, &CIDEDebugging::ScriptContinue },
		{ "restart", false, IDSW_Stopped, &CIDEDebugging::ScriptRestart },
		{ "stop", false, IDSW_Stopped, &CIDEDebugging::ScriptStop },
		{ "toggle", false, IDSW_Stopped, &CIDEDebugging::ScriptToggle },
	};
	size	i;

	for (i = 0; i < sizeof(asSteps) / sizeof(SIDEDebugStep); i++)
	{
		if (IsIDEScriptStepNamed(szCommand, asSteps[i].szName, asSteps[i].bPrefix))
		{
			return &asSteps[i];
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The debugger's script's first step, as its row says (FindDebugStep):
// taken off once it is done, else asked again at the next poll.  A step
// that waits for the debugger to be stopped waits, or with no session
// says so and is taken off; one that is no row says so and is taken off
// (the user's ruling; before, it waited for a stop, and outside debugging
// for ever).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::RunDebugScript(void)
{
	const SIDEDebugStep*	psStep;
	char*					szCommand;
	bool					bDone;

	SayDebugStepWaiting();

	//The IDE's command posted is run first: the steps after it wait for it, as ticks go on while the posted calls
	//wait (a frame being dragged); and for a poll after it, as when it was run from the poll, so what it started
	//(indexing its edit, completion) has the poll's time before the next step.
	if ((maszDebugScript.NumElements() == 0) || !mszPostedCommand.Empty())
	{
		return;
	}
	if (mbPostedRan)
	{
		mbPostedRan = false;
		return;
	}
	if (mcDebugger.GetState() != IDS_Running)
	{
		miDebugScriptTime = GetDebugTickCount();
	}

	szCommand = maszDebugScript.GetText(0);

	//The IDE's own commands (not the debugger's) are the script's; they may show a dialog, which isn't shown from a
	//tick (CWindow::ShowModal), so they're taken off the list and posted.
	if (mpcContent->GetScript()->IsCommand(szCommand))
	{
		mszPostedCommand.Set(szCommand);
		maszDebugScript.Remove((size)0);
		mpcContent->GetWindow()->Post(this, &CIDEDebugging::RunPostedCommand);
		return;
	}

	psStep = FindDebugStep(szCommand);
	if (psStep == NULL)
	{
		mpcContent->GetScript()->SayScriptStepProblem(szCommand, "no step has that name");
		bDone = true;
	}
	else if ((psStep->eWhen == IDSW_Any) || mcDebugger.IsStopped() || ((psStep->eWhen == IDSW_StoppedOrIdle) && !mcDebugger.IsDebugging()))
	{
		bDone = (this->*psStep->fStep)(GetIDEScriptStepArgument(szCommand, psStep->szName, psStep->bPrefix));
	}
	else if (psStep->eWhen == IDSW_Stopped)
	{
		//A step that waits for a stop (stop, over, continue...) with no session to stop says so and is taken off, as
		//stopped and settled are: before, it waited until the checks' time limit.
		bDone = SayNoSession(psStep->szName);
	}
	else
	{
		bDone = false;
	}
	if (bDone)
	{
		maszDebugScript.Remove((size)0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A step that has waited IDE_DEBUG_STEP_TOO_LONG says so, once, and at
// once (a run stopped at the checks' time limit keeps only what was
// flushed): a check that hangs then says which step it hung in.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::SayDebugStepWaiting(void)
{
	int64	iNow;

	if (maszDebugScript.NumElements() == 0)
	{
		return;
	}
	iNow = GetDebugTickCount();
	if ((maszDebugScript.NumElements() != muiDebugStepsLeft) || (miDebugStepTime == 0))
	{
		muiDebugStepsLeft = maszDebugScript.NumElements();
		miDebugStepTime = iNow;
		mbDebugStepSaid = false;
	}
	else if (!mbDebugStepSaid && (iNow - miDebugStepTime >= IDE_DEBUG_STEP_TOO_LONG))
	{
		printf("Script: still waiting at %s after %d s.\n", mszPostedCommand.Empty() ? maszDebugScript.GetText(0) : mszPostedCommand.Text(), (int)((iNow - miDebugStepTime) / 1000));
		fflush(stdout);
		mbDebugStepSaid = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The script's IDE command RunDebugScript posted.  Commands come a tick
// apart, faster than the window is painted, so a window whose layout has
// changed is laid out first: a person's next key comes after a paint, and
// what is in view (an undo's line, CTextArea::IsUndoShown) is as the last
// layout left it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::RunPostedCommand(void)
{
	CChars	szCommand;

	if (mpcContent->GetWindow()->IsLayoutDirty())
	{
		mpcContent->GetWindow()->Layout();
	}
	szCommand.Init(mszPostedCommand);
	mszPostedCommand.Clear();
	mpcContent->GetScript()->RunCommand(szCommand.Text());
	szCommand.Kill();
	mbPostedRan = true;
}


//////////////////////////////////////////////////////////////////////////
//
// The rows' steps (FindDebugStep), each true once it is done.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::ScriptBp(const char* szArgument)
{
	mpcContent->GetBreakpoints()->AddBreakpoint((uint32)strtoul(szArgument, NULL, 16));
	UpdateDebugView(true);
	return true;
}


bool CIDEDebugging::ScriptWait(const char* szArgument)
{
	return WaitScriptTime(atoi(szArgument));
}


//////////////////////////////////////////////////////////////////////////
//
// waitdelay:<name>: one of the IDE's own delays waited out, its constant
// and a margin (the user's ruling), for a check of what the
// delay does: tip (a name's tool tip, IDE_TIP_DELAY), caretusages,
// userfile, recent, navigation, bookmarks, doubleclick (a press after it
// is a click of its own, DOUBLE_CLICK_MILLISECONDS), recolour (an edited
// text given to the edits thread, IDE_RECOLOUR_DELAY), and edits (the
// edits thread held back by HCP65_IDE_EDITS_DELAY).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::ScriptWaitdelay(const char* szArgument)
{
	struct SDelay
	{
		const char*	szName;
		int			iMilliseconds;
	};
	static const SDelay	asDelays[] =
	{
		{ "tip", IDE_TIP_DELAY },
		{ "caretusages", IDE_CARET_USAGES_REST },
		{ "userfile", IDE_USER_FILE_WRITE },
		{ "recent", IDE_RECENT_WRITE },
		{ "navigation", IDE_NAVIGATION_SETTLE },
		{ "bookmarks", IDE_BOOKMARKS_REFRESH },
		{ "doubleclick", DOUBLE_CLICK_MILLISECONDS },
		{ "recolour", IDE_RECOLOUR_DELAY },
	};
	size	i;

	if (StringCompare(szArgument, "edits") == 0)
	{
		return WaitScriptTime((getenv("HCP65_IDE_EDITS_DELAY") ? atoi(getenv("HCP65_IDE_EDITS_DELAY")) : 0) + IDE_DELAY_MARGIN);
	}
	i = FindStringInTable(szArgument, &asDelays[0].szName, sizeof(SDelay), sizeof(asDelays) / sizeof(SDelay));
	if (i != ARRAY_ELEMENT_NOT_FOUND)
	{
		return WaitScriptTime(asDelays[i].iMilliseconds + IDE_DELAY_MARGIN);
	}
	return SayMalformedStep("waitdelay:<tip|caretusages|userfile|recent|navigation|bookmarks|doubleclick|recolour|edits>", szArgument);
}


//////////////////////////////////////////////////////////////////////////
//
// A scripted wait of iMilliseconds: true once it has passed.  The
// debugger is polled meanwhile.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::WaitScriptTime(int iMilliseconds)
{
	if (miDebugScriptWait == 0)
	{
		miDebugScriptWait = GetDebugTickCount();
	}
	if (GetDebugTickCount() - miDebugScriptWait >= iMilliseconds)
	{
		miDebugScriptWait = 0;
		return true;
	}
	return false;
}


bool CIDEDebugging::ScriptBuildtab(const char* szArgument)
{
	mpcContent->GetDock()->Show(mpcContent->GetBuilding()->GetBuildTool());
	return true;
}


bool CIDEDebugging::ScriptLine(const char* szArgument)
{
	if (HasActiveTab())
	{
		mpcContent->GetBreakpoints()->ToggleLine(mpcContent->GetDocuments()->GetActiveTab(), (size)(atoi(szArgument) - 1));
	}
	return true;
}


bool CIDEDebugging::ScriptStopped(const char*) { return mcDebugger.IsStopped() || SayNoSession("stopped"); }
bool CIDEDebugging::ScriptBuilt(const char* szArgument) { return !mpcContent->GetBuilding()->IsBuilding(); }


bool CIDEDebugging::ScriptAnalysed(const char*) { return !mpcContent->GetBuilding()->IsAnalysing(); }
bool CIDEDebugging::ScriptFixed(const char*) { return !mpcContent->GetBuilding()->GetFixes()->IsFixing() && mpcContent->GetEditedFiles()->IsCaughtUp(); }
bool CIDEDebugging::ScriptRan(const char*) { return !mpcContent->GetRunning()->IsRunning(); }
bool CIDEDebugging::ScriptSearched(const char*) { return !mpcContent->GetDuplicates()->IsSearching(); }
bool CIDEDebugging::ScriptIndexshown(const char*) { return mpcContent->GetIndexing()->IsShown(); }
bool CIDEDebugging::ScriptGitread(const char*) { return mpcContent->GetGitStatus()->IsStatusShown(); }
bool CIDEDebugging::ScriptGitdone(const char*) { return !mpcContent->GetGitCommands()->IsRunning() && mpcContent->GetGitStatus()->IsStatusShown() && mpcContent->GetGitLog()->IsShown() && mpcContent->GetGitHistory()->AreShown(); }
bool CIDEDebugging::ScriptAnnotated(const char*) { return mpcContent->GetAnnotate()->IsShown(); }
bool CIDEDebugging::ScriptEditsdone(const char*) { return mpcContent->GetEditedFiles()->IsCaughtUp(); }
bool CIDEDebugging::ScriptPlacesshown(const char*) { return mpcContent->GetUsages()->IsMovedShown() && mpcContent->GetProblems()->IsMovedShown() && mpcContent->GetInspectionResults()->IsShownNow() && mpcContent->GetBookmarks()->IsMovedShown(); }
bool CIDEDebugging::ScriptCompleted(const char*) { return !mpcContent->GetCompletion()->IsWorking(); }
bool CIDEDebugging::ScriptClaudedone(const char*) { return !mpcContent->GetAskClaude()->IsClaudeRunning(); }
bool CIDEDebugging::ScriptIndexcalls(const char* szArgument) { return mpcContent->GetIndexServer()->HasAnswered((size)atoi(szArgument)); }
bool CIDEDebugging::ScriptPrintindexserver(const char*) { mpcContent->GetIndexServer()->Print(); return true; }
bool CIDEDebugging::ScriptPrintregistration(const char*) { mpcContent->GetAskClaude()->PrintRegistration(); return true; }
bool CIDEDebugging::ScriptRegisterindex(const char*) { mpcContent->GetAskClaude()->RegisterIndex(); return true; }  //As when the settings are closed before it ends.
bool CIDEDebugging::ScriptEnded(const char*) { return !mcDebugger.IsDebugging() && !mbProfileAfterBuild; }
bool CIDEDebugging::ScriptProfiling(const char*) { return !mbProfileAfterBuild && (mcDebugger.IsProfileSent() || !mcDebugger.IsDebugging()); }


//////////////////////////////////////////////////////////////////////////
//
// diskfile:<name>: the file, named from the first solution's directory
// as printdiskfile names it, is on the disk: a program the IDE started
// has written it, so a check waits for that rather than for a time.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::ScriptDiskfile(const char* szArgument)
{
	CFileUtil	cFileUtil;
	CChars		szPath;
	bool		bThere;

	szPath.Init();
	mpcContent->GetScript()->AppendFirstSolutionDirectory(&szPath)->Append(szArgument);
	bThere = cFileUtil.Exists(szPath.Text());
	szPath.Kill();
	return bThere;
}


//////////////////////////////////////////////////////////////////////////
//
// printprofiler
// The Profiler's tabs (CIDEProfiler::Print), and the active editor's
// gutter notes: "Notes: <line> <note>" for each line that has one.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::ScriptPrintprofiler(const char*)
{
	CChars				sz;
	Ptr<CIDEEditorTab>	pTab;
	Ptr<CCodeEditor>	pEditor;
	size				uiLine;

	CheckSession();
	mpcContent->GetProfiler()->Update();
	sz.Init();
	mpcContent->GetProfiler()->Print(&sz);
	pTab = mpcContent->GetDocuments()->GetActiveTab();
	pEditor = pTab.IsNotNull() ? pTab->GetCodeEditor() : Ptr<CCodeEditor>();
	if (pEditor.IsNotNull())
	{
		sz.Append("Notes:");
		for (uiLine = 0; uiLine < pEditor->GetTextArea()->NumLines(); uiLine++)
		{
			if (pEditor->GetLineNote(uiLine)[0] != '\0')
			{
				sz.Append(' ');
				sz.Append((int)(uiLine + 1));
				sz.Append('=');
				sz.Append(pEditor->GetLineNote(uiLine));
			}
		}
		sz.AppendNewLine();
	}
	printf("%s", sz.Text());
	fflush(stdout);
	sz.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// profilersort:<name|own|total|calls>
// The Profiler's Functions tab sorted, as its context menu sorts it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::ScriptProfilersort(const char* szArgument)
{
	static const char*	aszSorts[IPS_NumSorts] = { "name", "own", "total", "calls" };
	size				i;

	i = FindStringInList(szArgument, aszSorts, IPS_NumSorts);
	if (i != ARRAY_ELEMENT_NOT_FOUND)
	{
		mpcContent->GetProfiler()->Sort((EIDEProfilerSort)i);
		return true;
	}
	return SayMalformedStep("profilersort:<name|own|total|calls>", szArgument);
}


//////////////////////////////////////////////////////////////////////////
//
// profilerjump:<label>
// As a double click on the function's row: its first measured line.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::ScriptProfilerjump(const char* szArgument)
{
	mpcContent->GetProfiler()->JumpToFunction(szArgument);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// profilerchoose:<n>
// The Profiler's box's profile n (from 0) chosen, as choosing it does.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::ScriptProfilerchoose(const char* szArgument)
{
	if ((szArgument[0] < '0') || (szArgument[0] > '9') || !mpcContent->GetProfiler()->Choose((size)atoi(szArgument)))
	{
		return SayMalformedStep("profilerchoose:<n>, n of the Profiler's profiles", szArgument);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// printprofile:<label>
// The configuration's profile file: its name and the label's calls and
// whether it was recursive, "none" if the file isn't there.  A profiled
// session that has just ended has its counts written first.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::ScriptPrintprofile(const char* szArgument)
{
	CFileUtil				cFileUtil;
	CAsmProfile				cProfile;
	SAsmFunctionProfile*	psFunction;
	CChars					szFile;
	CChars					szName;
	CChars					szDirectory;

	CheckSession();
	szFile.Init();
	if (!GetProfileFile(&szFile) || !cFileUtil.Exists(szFile.Text()))
	{
		printf("Profile: none\n");
	}
	else
	{
		szName.Init();
		szDirectory.Init();
		cFileUtil.SplitPath(szFile.Text(), &szName, &szDirectory);
		cProfile.Init();
		if (!cProfile.Read(szFile.Text()))
		{
			printf("Profile: %s can't be read\n", szName.Text());
		}
		else if ((psFunction = cProfile.Get(szArgument)) == NULL)
		{
			printf("Profile: %s has no %s\n", szName.Text(), szArgument);
		}
		else
		{
			printf("Profile: %s %s %llu calls, %s, %s cycles\n", szName.Text(), szArgument, (unsigned long long)psFunction->ulliCalls, psFunction->bRecursive ? "recursive" : "not recursive",
				   (psFunction->ulliCycles > 0) ? "some" : "no");
		}
		cProfile.Kill();
		szDirectory.Kill();
		szName.Kill();
	}
	fflush(stdout);
	szFile.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// checked: the active file's problems have been found for its text as it
// is now (the code model's check of it, or a page's), so the Problems
// tab, its marks and a page's colours show them (after an edit, its check
// again).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::ScriptChecked(const char*)
{
	Ptr<CIDEEditorTab>	pTab;

	pTab = mpcContent->GetDocuments()->GetActiveTab();
	return pTab.IsNotNull() && pTab->IsChecked();
}


//////////////////////////////////////////////////////////////////////////
//
// A step that waits for a stop, with no session to stop (it ended, or
// was never started): said, and the step taken off, rather than waiting
// until the checks' time limit (the user's ruling).  Start
// makes a session at once, so there is no gap after it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::SayNoSession(const char* szStep)
{
	if (mcDebugger.IsDebugging())
	{
		return false;
	}
	mpcContent->GetScript()->SayScriptStepProblem(szStep, "no debugging session");
	return true;
}


bool CIDEDebugging::ScriptSettled(const char*)
{
	//The windows have shown what came at this poll and asked for what they still missed (PollDebugger), so nothing
	//wanted or asked for means they have all they will read.
	if (!mcDebugger.IsStopped())
	{
		return SayNoSession("settled");
	}
	return (mcDebugger.GetClient() != NULL) && !mcDebugger.GetClient()->IsBusy() && mcDebugger.GetClient()->IsMemoryFilled();
}


bool CIDEDebugging::ScriptPrintbreakpoints(const char* szArgument)
{
	mpcContent->GetBreakpoints()->PrintBreakpoints();
	return true;
}


bool CIDEDebugging::ScriptPrintlinetables(const char* szArgument)
{
	printf("Line tables: read %u, due %s\n", (unsigned int)muiLineTableReads, mbLineTablesDue ? "yes" : "no");
	fflush(stdout);
	return true;
}


bool CIDEDebugging::ScriptPrintstopped(const char* szArgument)
{
	CChars	szAddress;

	szAddress.Init();
	mcDebugger.AppendAddress(&szAddress, mcDebugger.GetProgramAddress());
	printf("Stopped: %s, %s, %s:%u\n", mcDebugger.IsStopped() ? "yes" : "no", szAddress.Text(), mszStoppedFile.Text(), (unsigned int)muiStoppedLine);
	printf("Debug status: %s\n", mcDebugger.GetStatus());
	fflush(stdout);
	szAddress.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// For checking: a debugger window's rows (szWindow, its ID), under its
// title (CIDEDebugWindows::PrintRows).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::PrintWindowRows(const char* szTitle, const char* szWindow)
{
	CChars	sz;

	sz.Init();
	mpWindows->PrintRows(szWindow, &sz);
	printf("%s:\n%s", szTitle, sz.Text());
	fflush(stdout);
	sz.Kill();
	return true;
}


bool CIDEDebugging::ScriptPrintcallstack(const char* szArgument)
{
	return PrintWindowRows("Call Stack", IDE_CALL_STACK_ID);
}


bool CIDEDebugging::ScriptPrintprocessors(const char* szArgument)
{
	return PrintWindowRows("Processors", IDE_PROCESSORS_ID);
}


bool CIDEDebugging::ScriptProcessor(const char* szArgument)
{
	if (strchr(szArgument, ':'))
	{
		return SayMalformedStep("processor:<n>", szArgument);
	}
	if (!mcDebugger.ChooseProcessor((uint32)atoi(szArgument)))
	{
		printf("Processor %s can't be chosen.\n", szArgument);
		fflush(stdout);
	}
	return true;
}


bool CIDEDebugging::ScriptPrintthreads(const char* szArgument)
{
	return PrintWindowRows("Threads", IDE_THREADS_ID);
}


bool CIDEDebugging::ScriptThread(const char* szArgument)
{
	if (strchr(szArgument, ':'))
	{
		return SayMalformedStep("thread:<n>", szArgument);
	}
	if (!mcDebugger.ChooseThread((size)atoi(szArgument)))
	{
		printf("Thread %s can't be chosen.\n", szArgument);
		fflush(stdout);
	}
	return true;
}


bool CIDEDebugging::ScriptPrint(const char* szArgument)
{
	Ptr<CIDEValuesPane>	pPane;
	CChars				sz;

	if (strchr(szArgument, ':'))
	{
		return SayMalformedStep("print:<window>", szArgument);
	}
	sz.Init();
	pPane = mpWindows->GetPane(szArgument);
	if (pPane.IsNotNull())
	{
		pPane->Print(&sz);
	}
	printf("%s:\n%s", szArgument, sz.Text());
	fflush(stdout);
	sz.Kill();
	return true;
}


bool CIDEDebugging::ScriptWatch(const char* szArgument)
{
	const char*	szExpression;

	szExpression = strchr(szArgument, ':');
	if (szExpression == NULL)
	{
		return SayMalformedStep("watch:<n>:<expression>", szArgument);
	}
	mpWindows->AddWatch((size)(atoi(szArgument) - 1), szExpression + 1);
	return true;
}


bool CIDEDebugging::ScriptFrame(const char* szArgument)
{
	if (strchr(szArgument, ':'))
	{
		return SayMalformedStep("frame:<n>", szArgument);
	}
	if (!mpWindows->ChooseFrame((size)atoi(szArgument)))
	{
		printf("Script: the Call Stack has no frame %s.\n", szArgument);
	}
	return true;
}


bool CIDEDebugging::ScriptOpen(const char* szArgument)
{
	Ptr<CIDEValuesPane>	pPane;
	CArrayChars			aszParts;

	aszParts.Init();
	aszParts.Split(szArgument, ':');
	if (aszParts.NumElements() != 2)
	{
		aszParts.Kill();
		return SayMalformedStep("open:<window>:<path>", szArgument);
	}
	pPane = mpWindows->GetPane(aszParts.GetText(0));
	if (pPane.IsNull() || !pPane->Open(aszParts.GetText(1)))
	{
		printf("Not opened: %s\n", aszParts.GetText(1));
		fflush(stdout);
	}
	aszParts.Kill();
	return true;
}


bool CIDEDebugging::ScriptSet(const char* szArgument)
{
	Ptr<CIDEValuesPane>	pPane;
	CArrayChars			aszParts;

	aszParts.Init();
	aszParts.Split(szArgument, ':');
	if (aszParts.NumElements() != 3)
	{
		aszParts.Kill();
		return SayMalformedStep("set:<window>:<path>:<text>", szArgument);
	}
	pPane = mpWindows->GetPane(aszParts.GetText(0));
	if (pPane.IsNull() || !pPane->WriteValue(aszParts.GetText(1), aszParts.GetText(2)))
	{
		printf("Not written: %s = %s\n", aszParts.GetText(1), aszParts.GetText(2));
		fflush(stdout);
	}
	aszParts.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// databreakenabled:<window>:<path>: the data breakpoint on the value
// disabled or enabled, as its menu's Disable (or Enable) Data Breakpoint:
// "Data breakpoint <name>: disabled".
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::ScriptDatabreakenabled(const char* szArgument)
{
	Ptr<CIDEValuesPane>	pPane;
	SIDEDataBreakpoint*	psBreakpoint;
	CArrayChars			aszParts;

	aszParts.Init();
	aszParts.Split(szArgument, ':');
	if (aszParts.NumElements() != 2)
	{
		aszParts.Kill();
		return SayMalformedStep("databreakenabled:<window>:<path>", szArgument);
	}
	pPane = mpWindows->GetPane(aszParts.GetText(0));
	psBreakpoint = pPane.IsNotNull() ? pPane->ToggleDataBreakpointEnabled(aszParts.GetText(1)) : NULL;
	if (psBreakpoint)
	{
		printf("Data breakpoint %s: %s\n", psBreakpoint->szName, psBreakpoint->bEnabled ? "enabled" : "disabled");
	}
	else
	{
		printf("No data breakpoint: %s\n", aszParts.GetText(1));
	}
	fflush(stdout);
	aszParts.Kill();
	return true;
}


bool CIDEDebugging::ScriptDatabreak(const char* szArgument)
{
	Ptr<CIDEValuesPane>	pPane;
	CArrayChars			aszParts;

	aszParts.Init();
	aszParts.Split(szArgument, ':');
	if (aszParts.NumElements() != 2)
	{
		aszParts.Kill();
		return SayMalformedStep("databreak:<window>:<path>", szArgument);
	}
	pPane = mpWindows->GetPane(aszParts.GetText(0));
	if (pPane.IsNull() || !pPane->ToggleDataBreakpoint(aszParts.GetText(1)))
	{
		printf("No data breakpoint: %s\n", aszParts.GetText(1));
		fflush(stdout);
	}
	aszParts.Kill();
	return true;
}


bool CIDEDebugging::ScriptHex(const char* szArgument)
{
	mpWindows->ToggleHexadecimal();
	return true;
}


bool CIDEDebugging::ScriptDatatip(const char* szArgument)
{
	Ptr<CIDEEditorTab>	pTab;
	CArrayChars			aszParts;
	int32				x;
	int32				y;

	aszParts.Init();
	aszParts.Split(szArgument, ':');
	if (aszParts.NumElements() != 2)
	{
		aszParts.Kill();
		return SayMalformedStep("datatip:<line>:<column>", szArgument);
	}
	pTab = mpcContent->GetDocuments()->GetActiveTab();
	//The pointer is put over the name first, as a person's rests on it: the tip opens there and stays while it does.
	if (mpcContent->GetScript()->FindEditorPoint(szArgument, false, &x, &y))
	{
		mpcContent->GetWindow()->PointerMoved(x, y);
	}
	if (pTab.IsNull() || !mpWindows->ShowDataTip(pTab, pTab->FindPosition(atoi(aszParts.GetText(0)) - 1, atoi(aszParts.GetText(1)) - 1)))
	{
		printf("No data tip at %s:%s\n", aszParts.GetText(0), aszParts.GetText(1));
		fflush(stdout);
	}
	aszParts.Kill();
	return true;
}


bool CIDEDebugging::ScriptAnswered(const char* szArgument) { return mpcContent->GetScript()->NumAnsweredDialogs() >= (size)atoi(szArgument); }


bool CIDEDebugging::ScriptBreak(const char* szArgument)
{
	return (mcDebugger.GetState() == IDS_Running) && (GetDebugTickCount() - miDebugScriptTime >= IDE_DEBUG_SCRIPT_BREAK) && BreakAll();
}


bool CIDEDebugging::ScriptStart(const char* szArgument)
{
	if (mcDebugger.IsDebugging())
	{
		return false;
	}
	StartDebugging();
	return true;
}


bool CIDEDebugging::ScriptInto(const char* szArgument) { StepInto(); return true; }
bool CIDEDebugging::ScriptOver(const char* szArgument) { StepOver(); return true; }
bool CIDEDebugging::ScriptOut(const char* szArgument) { StepOut(); return true; }
bool CIDEDebugging::ScriptContinue(const char* szArgument) { StartDebugging(); return true; }
bool CIDEDebugging::ScriptRestart(const char* szArgument) { RestartDebugging(); return true; }
bool CIDEDebugging::ScriptStop(const char* szArgument) { StopDebugging(); return true; }
bool CIDEDebugging::ScriptToggle(const char* szArgument) { mpcContent->GetBreakpoints()->ToggleBreakpoint(); return true; }


//////////////////////////////////////////////////////////////////////////
//
// A step of the debugger's script with the wrong number of parts: said,
// and taken off (it was passed over without a word).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::SayMalformedStep(const char* szWhat, const char* szArgument)
{
	printf("Debug script: [%s] isn't %s\n", szArgument, szWhat);
	fflush(stdout);
	return true;
}


Ptr<CDockPane> CIDEDebugging::GetTool(void) const { return mpDebugTool; }


//////////////////////////////////////////////////////////////////////////
//
// The Debug tab, the emulator's disassembly and registers, put at
// psPlace, and the debugger's windows (their own place).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::CreatePane(SDockPlace* psPlace)
{
	OTMallocHeld<CIDEDebugView>(mpDebugView, mpcContent->GetWindow(), mpcContent->GetTheme(), mpcContent->GetCodeFamily(), mpcContent->GetTheme()->GetColour(TC_Text));
	mpDebugTool = mpcContent->GetDock()->AddPane(IDE_DEBUG_ID, "Debug", NULL, mpDebugView->GetComponent(), DPK_Tool, psPlace);
	mpWindows->CreatePanes(psPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// The editors' menu's Toggle Breakpoint, Add Watch and QuickWatch.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::AddEditorItems(Ptr<CMenuContainer> pMenu)
{
	pMenu->AddItem(mpcContent->GetCommands()->Find("Debug.ToggleBreakpoint"));
	mpWindows->AddEditorItems(pMenu);
}


//////////////////////////////////////////////////////////////////////////
//
// The line table of an image that runs where it is linked (the kernal the
// boot loader loads from the card, OS.SYS), or with bModule of a module
// the kernal loads from its file szCardPath and moves (its seldom code,
// OS3.SYS), its source breakpoints in the space szSpace in every process,
// unless it was read already (from a card's Lines and the workspace both).
// szCardPath is its file on the card, for CheckCardImages ("" for none).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::AddCardLineTable(const char* szFile, const char* szSpace, const char* szCardPath, bool bModule)
{
	bool		bAdded;

	CFileUtil	cFileUtil;
	CChars		szFull;
	size		i;

	szFull.Init(szFile);
	cFileUtil.FullPath(&szFull);
	for (i = 0; i < maszImageFiles.NumElements(); i++)
	{
		if (szFull.Equals(maszImageFiles.GetText(i)))
		{
			szFull.Kill();
			return;
		}
	}
	if (bModule)
	{
		bAdded = mcDebugger.AddModuleLineTable(szFull.Text(), szSpace, szCardPath);
	}
	else
	{
		bAdded = mcDebugger.AddProcessLineTable(szFull.Text(), szSpace, "");
	}
	if (bAdded)
	{
		maszImageFiles.Add(szFull.Text());
		maszImageCardPaths.Add(szCardPath ? szCardPath : "");
	}
	szFull.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An image's seldom code (the kernal's OS3.SYS, CAsm65Image::SetSeldom),
// written beside szImageFile: its line table is a module's, moved to
// where the kernal put it when the debug port says (HCP65_DEBUG_SELDOM),
// named by its path on the card, beside the image's.  Nothing if the
// image has none or isn't on a card.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::AddSeldomLineTable(CBuildConfiguration* pcConfiguration, const char* szImageFile)
{
	CAsm65Image*	pcImage;
	CChars			szFile;
	CChars			szCardPath;

	if (!pcConfiguration->HasImage() || !pcConfiguration->HasCard())
	{
		return;
	}
	pcImage = pcConfiguration->GetImage();
	if (!pcImage->HasSeldom())
	{
		return;
	}
	pcImage->SeldomPath(szImageFile, &szFile);
	pcImage->SeldomPath(pcConfiguration->GetCardPath(), &szCardPath);
	AddCardLineTable(szFile.Text(), pcConfiguration->GetBreakpointSpace(), szCardPath.Text(), true);
	szCardPath.Kill();
	szFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether each image whose line table was read is the one on the card
// szCard the emulator boots (at its card path there): if it isn't there,
// or isn't the same, its source lines can't be trusted, which a line in
// paszLines says.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::CheckCardImages(const char* szCard, CArrayChars* paszLines)
{
	CFileUtil	cFileUtil;
	CChars*		pszLine;
	void*		pvOnCard;
	void*		pvBuilt;
	size		uiOnCard;
	size		uiBuilt;
	size		i;

	if ((szCard == NULL) || (szCard[0] == '\0'))
	{
		return;
	}
	for (i = 0; i < maszImageFiles.NumElements(); i++)
	{
		if (maszImageCardPaths.GetText(i)[0] == '\0')
		{
			continue;
		}
		pvBuilt = cFileUtil.ReadAll(maszImageFiles.GetText(i), &uiBuilt);
		if (!FatGetFileFromImage(szCard, maszImageCardPaths.GetText(i), &pvOnCard, &uiOnCard))
		{
			pszLine = paszLines->Add("The card ");
			pszLine->Append(szCard)->Append(" has no ")->Append(maszImageCardPaths.GetText(i))->Append(": the source lines of ");
			pszLine->Append(maszImageFiles.GetText(i))->Append(" aren't of what runs.");
		}
		else if (!pvBuilt || (uiBuilt != uiOnCard) || (memcmp(pvBuilt, pvOnCard, uiBuilt) != 0))
		{
			pszLine = paszLines->Add(maszImageCardPaths.GetText(i));
			pszLine->Append(" on the card ")->Append(szCard)->Append(" isn't ")->Append(maszImageFiles.GetText(i));
			pszLine->Append(": its source lines may be wrong.  Put the one built on the card (debug its configuration once).");
		}
		free(pvOnCard);
		free(pvBuilt);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The line tables beside what the chosen configuration builds and loads
// (<program>.debug) bind the source breakpoints: its own program's in its
// breakpoint space, a load's (a kernal) in every space.  The programs of
// the workspace's other solutions that the kernal runs (on a card) bind
// theirs too, each in its own space and process, the drivers it loads
// (its own, or other solutions') once they are loaded, where they are,
// and the coprocessor programs in each coprocessor running them.  While a session is live they are only marked due, and are read
// once it ends (CheckSession): the stopped frames and the inline-call
// state point into the tables read, and the emulator runs the program
// they were read for, as Visual Studio keeps them until debugging stops.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::ReadLineTables(void)
{
	CBuildConfiguration*	pcConfiguration;
	CChars					szFile;
	size					i;

	if (mcDebugger.IsDebugging())
	{
		mbLineTablesDue = true;
		return;
	}
	mbLineTablesDue = false;
	muiLineTableReads++;
	mcDebugger.ClearLineTables();
	maszImageFiles.ReInit();
	maszImageCardPaths.ReInit();
	pcConfiguration = mpcContent->GetBuildConfigurations()->GetConfiguration();
	if ((pcConfiguration != NULL) && pcConfiguration->IsHCP65())
	{
		szFile.Init();
		for (i = 0; i < pcConfiguration->NumLoads(); i++)
		{
			ResolveEmulatorPath(pcConfiguration->GetLoadFile(i), &szFile);
			mcDebugger.AddLineTable(szFile.Text(), false);
		}
		for (i = 0; i < pcConfiguration->NumLines(); i++)
		{
			ResolveEmulatorPath(pcConfiguration->GetLinesFile(i), &szFile);
			AddCardLineTable(szFile.Text(), pcConfiguration->GetLinesSpace(i), pcConfiguration->GetLinesCardPath(i), Asm65IsModuleFile(szFile.Text()));
		}
		if (CBuild::GetProgramPath(mpcContent->GetWorkspace()->GetStartupSolution()->mcSolution.GetDirectory(), pcConfiguration, &szFile))
		{
			if (pcConfiguration->HasModule() && pcConfiguration->HasCard())
			{
				mcDebugger.AddModuleLineTable(szFile.Text(), pcConfiguration->GetBreakpointSpace(), pcConfiguration->GetCardPath());
			}
			else
			{
				mcDebugger.AddLineTable(szFile.Text(), true);
				AddSeldomLineTable(pcConfiguration, szFile.Text());
			}
		}

		ReadCardLineTables(BP_Executable);
		ReadCardLineTables(BP_Module);
		ReadCardLineTables(BP_Coprocessor);

		//An image on the card (the kernal, OS.SYS) runs where it is linked, in every process of its space.
		ReadCardLineTables(BP_Image);
		szFile.Kill();
	}
	mpcContent->GetBreakpoints()->ShowGutters();
}


//////////////////////////////////////////////////////////////////////////
//
// The line tables of the workspace's other solutions on the card that
// link eProgram: an executable's in its own process, a module's where it
// is loaded, a coprocessor program's in each coprocessor running it, an
// image's where it is linked (ReadLineTables wrote this three times).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::ReadCardLineTables(EBuildProgram eProgram)
{
	CBuildConfiguration*	pcOther;
	CChars					szFile;
	CArrayInt				aiOthers;
	size					uiOther;
	size					i;

	aiOthers.Init();
	szFile.Init();
	mpcContent->GetWorkspace()->GetCardPrograms(mpcContent->GetBuildConfigurations()->GetConfigurationName(), eProgram, &aiOthers);
	for (i = 0; i < aiOthers.NumElements(); i++)
	{
		uiOther = (size)aiOthers.GetValue(i);
		pcOther = mpcContent->GetWorkspace()->FindConfiguration(uiOther, mpcContent->GetBuildConfigurations()->GetConfigurationName());
		if (pcOther->IsHCP65() && CBuild::GetProgramPath(mpcContent->GetWorkspace()->GetSolution(uiOther)->mcSolution.GetDirectory(), pcOther, &szFile))
		{
			if (eProgram == BP_Executable)
			{
				mcDebugger.AddProcessLineTable(szFile.Text(), pcOther->GetBreakpointSpace(), pcOther->GetCardPath());
			}
			else if (eProgram == BP_Module)
			{
				mcDebugger.AddModuleLineTable(szFile.Text(), pcOther->GetBreakpointSpace(), pcOther->GetCardPath());
			}
			else if (eProgram == BP_Coprocessor)
			{
				mcDebugger.AddCoprocessorLineTable(szFile.Text(), pcOther->GetCardPath());
			}
			else
			{
				AddCardLineTable(szFile.Text(), pcOther->GetBreakpointSpace(), pcOther->GetCardPath(), false);
				AddSeldomLineTable(pcOther, szFile.Text());
			}
		}
	}
	szFile.Kill();
	aiOthers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where the debugger is stopped, in pTab's glyph column over its
// breakpoints (CIDEBreakpoints::ShowGutter draws them first).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::ShowArrows(Ptr<CIDEEditorTab> pTab)
{
	Ptr<CCodeEditor>	pEditor;
	CChars				szFile;
	uint32				uiLine;

	pEditor = pTab->GetCodeEditor();
	//Where the debugger is stopped: a yellow '>', on the breakpoint's red if it has one; and the line of the call chosen
	//in Call Stack a green one.
	if ((muiStoppedLine != 0) && mszStoppedFile.EqualsIgnoreCase(pTab->GetFileName()))
	{
		ShowLineArrow(pEditor, muiStoppedLine, IDE_STOPPED_LINE_COLOUR);
	}
	szFile.Init();
	if (mpWindows->GetChosenLine(&szFile, &uiLine) && szFile.EqualsIgnoreCase(pTab->GetFileName()))
	{
		ShowLineArrow(pEditor, uiLine, IDE_CHOSEN_LINE_COLOUR);
	}
	szFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An arrow in sColour, outlined in black, in line uiLine's (1 based)
// glyph cell, over its breakpoint's circle or diamond if it has one.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::ShowLineArrow(Ptr<CCodeEditor> pEditor, uint32 uiLine, ARGB32 sColour)
{
	pEditor->SetLineArrow(uiLine - 1, sColour);
}


//////////////////////////////////////////////////////////////////////////
//
// The per-user file's part that is the debugger's: its windows' (the
// breakpoints are CIDEBreakpoints' part).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::WriteUser(CXMLWriter* pcWriter)
{
	mpWindows->WriteUser(pcWriter);
}


void CIDEDebugging::ReadUser(CMarkupTag* pcRoot)
{
	mpWindows->ReadUser(pcRoot);
}


//////////////////////////////////////////////////////////////////////////
//
// Stopped (and not stopped before, bWasStopped) at code the line tables
// have a line for: its file is shown, the caret on that line, and the
// line marked.  Running, or not debugging, nothing is marked.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::ShowStoppedLine(bool bWasStopped)
{
	Ptr<CIDEEditorTab>	pTab;
	uint32				uiLine;
	bool				bShown;

	if (!mcDebugger.IsStopped())
	{
		if (muiStoppedLine != 0)
		{
			muiStoppedLine = 0;
			mpcContent->GetBreakpoints()->ShowGutters();
		}
		return;
	}
	if (bWasStopped && (mcDebugger.NumViews() == muiShownViews))
	{
		return;
	}

	muiStoppedLine = 0;
	muiShownViews = mcDebugger.NumViews();
	bShown = mcDebugger.GetStoppedLine(&mszStoppedFile, &uiLine);
	if (!bShown)
	{
		//No line where the chosen processor is (a processor chosen in Processors stopped in code with none).
		mszStoppedFile.Clear();
	}
	if (bShown && mpcContent->GetDocuments()->OpenFile(mszStoppedFile.Text()))
	{
		muiStoppedLine = uiLine;
		pTab = mpcContent->GetDocuments()->FindTab(mszStoppedFile.Text());
		if (pTab.IsNotNull())
		{
			pTab->SetCaretPlace((int)(uiLine - 1), 0);
		}
	}
	mpcContent->GetBreakpoints()->ShowGutters();
}


//////////////////////////////////////////////////////////////////////////
//
// The emulator a configuration of szPlatform (HCP65C816, HCP65C64,
// SFT65C816) is debugged in when it doesn't say (its run configuration's
// tool), and the folder it runs in.  Set again, it replaces the one before.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::SetDefaultEmulator(const char* szPlatform, const char* szExecutable, const char* szDirectory)
{
	size	uiIndex;

	uiIndex = maszDefaultEmulatorPlatforms.GetIndex(szPlatform);
	if (uiIndex == ARRAY_ELEMENT_NOT_FOUND)
	{
		maszDefaultEmulatorPlatforms.Add(szPlatform);
		maszDefaultEmulators.Add(szExecutable);
		maszDefaultEmulatorDirectories.Add(szDirectory);
	}
	else
	{
		maszDefaultEmulators.Get(uiIndex)->Set(szExecutable);
		maszDefaultEmulatorDirectories.Get(uiIndex)->Set(szDirectory);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The index of pcConfiguration's platform's default emulator
// (CBuildConfiguration::GetPlatform), ARRAY_ELEMENT_NOT_FOUND if it has
// none or it is "".
//
//////////////////////////////////////////////////////////////////////////
size CIDEDebugging::FindDefaultEmulator(CBuildConfiguration* pcConfiguration)
{
	size		uiIndex;
	const char*	szPlatform;

	szPlatform = pcConfiguration->GetPlatform();
	uiIndex = szPlatform ? maszDefaultEmulatorPlatforms.GetIndex(szPlatform) : ARRAY_ELEMENT_NOT_FOUND;
	if ((uiIndex == ARRAY_ELEMENT_NOT_FOUND) || (maszDefaultEmulators.Get(uiIndex)->Length() == 0))
	{
		return ARRAY_ELEMENT_NOT_FOUND;
	}
	return uiIndex;
}


//////////////////////////////////////////////////////////////////////////
//
// For CIDEBreakpoints: the Debug tab, and the stop (its evaluator).
//
//////////////////////////////////////////////////////////////////////////
Ptr<CIDEDebugView> CIDEDebugging::GetDebugView(void) const { return mpDebugView; }
CIDEDebugStop* CIDEDebugging::GetStop(void) { return &mcStop; }
Ptr<CIDEDebugWindows> CIDEDebugging::GetWindows(void) const { return mpWindows; }
