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
#include "BaseLib/FileUtil.h"
#include "BaseLib/FatImageFile.h"
#include "StandardLib/Objects.h"
#include "StandardLib/ClassDefines.h"
#include "IDEContent.h"
#include "IDEDebugging.h"


#define IDE_DEBUG_POLL				20		//Milliseconds between looks at the debugger while debugging.
#define IDE_DEBUG_SCRIPT_BREAK		300		//Milliseconds a scripted break lets it run first.
#define IDE_DEBUG_DIALOG_WIDTH		360
#define IDE_USER_SETTINGS_EXTENSION	".hcp65user"	//The per-user file beside the solution: its breakpoints.
#define IDE_BREAKPOINT_COLOUR		Set32BitColour((uint8)0xE5, (uint8)0x51, (uint8)0x4F)	//Visual Studio's breakpoint red.


//The Debug menu's items, as Visual Studio has them.
//
//	Start Debugging (Continue)	F5				Step Into					F11
//	Stop Debugging				Shift+F5		Step Over					F10
//	Restart						Ctrl+Shift+F5	Step Out					Shift+F11
//	Break All					Ctrl+Pause		Toggle Breakpoint			F9
//	Attach to Emulator...						New Breakpoint at Address...
//												Delete All Breakpoints


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::Init(CIDEContent* pcContent)
{
	size	i;

	PreInit();
	mpcContent = pcContent;
	mpDebugMenu = NULL;
	mpDialog = NULL;
	mcDebugger.Init();
	mpWindows = OMalloc<CIDEDebugWindows>(pcContent, &mcDebugger);
	maszDefaultEmulators.Init();
	maszDefaultEmulatorDirectories.Init();
	for (i = 0; i < BT_NumToolchains; i++)
	{
		maszDefaultEmulators.Add("");
		maszDefaultEmulatorDirectories.Add("");
	}
	mszStoppedFile.Init();
	muiStoppedLine = 0;
	muiShownViews = 0;
	maszDebugScript.Init();
	maszImageFiles.Init();
	maszImageCardPaths.Init();
	miDebugScriptTime = 0;
	miDebugScriptWait = 0;
	mbLineTablesDue = false;
	muiLineTableReads = 0;
	mbSessionSeen = false;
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
	U_Unknown(CArrayChars, maszDefaultEmulators);
	U_Unknown(CArrayChars, maszDefaultEmulatorDirectories);
	U_String(mszStoppedFile);
	U_UInt32(muiStoppedLine);
	U_Size(muiShownViews);
	U_Unknown(CArrayChars, maszDebugScript);
	U_Unknown(CArrayChars, maszImageFiles);
	U_Unknown(CArrayChars, maszImageCardPaths);
	U_Int64(miDebugScriptTime);
	U_Int64(miDebugScriptWait);
	U_Bool(mbLineTablesDue);
	U_Size(muiLineTableReads);
	U_Bool(mbSessionSeen);
}


//////////////////////////////////////////////////////////////////////////
//
// An object's memory is freed without its destructor running, so it
// takes itself off what it listens to.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::Free(void)
{
	//An emulator being debugged is quit (or detached from).
	mszStoppedFile.Kill();
	mcDebugger.Kill();
	maszDefaultEmulatorDirectories.Kill();
	maszDefaultEmulators.Kill();
	maszDebugScript.Kill();
	maszImageCardPaths.Kill();
	maszImageFiles.Kill();
}


//Debug's items, in order.
const char*	gaszDebugMenu[] = { "Debug.Start", "Run.Start", "Debug.Stop", "Run.Stop", "Debug.Restart", "Debug.BreakAll", "Debug.Attach", "Debug.StepInto", "Debug.StepOver",
							"Debug.StepOut", "Debug.ToggleBreakpoint", "Debug.NewBreakpoint", "Debug.NewDataBreakpoint", "Debug.DeleteBreakpoints", "Run.EditConfigurations", NULL };


//////////////////////////////////////////////////////////////////////////
//
// Debug's commands, with Visual Studio's keys.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::AddCommands(Ptr<CCommandSet> pCommands)
{
	Ptr<CImageCel>	pNoIcon;

	pCommands->Add("Debug.Start", "Start Debugging", "F5", pNoIcon, this, &CIDEDebugging::StartDebugging);
	pCommands->Add("Debug.Stop", "Stop Debugging", "Shift+F5", pNoIcon, this, &CIDEDebugging::StopDebugging);
	pCommands->Add("Debug.Restart", "Restart", "Control+Shift+F5", pNoIcon, this, &CIDEDebugging::RestartDebugging);
	pCommands->Add("Debug.BreakAll", "Break All", "Control+Pause/Break", pNoIcon, this, &CIDEDebugging::BreakAll);
	pCommands->Add("Debug.Attach", "Attach to Emulator...", "", pNoIcon, this, &CIDEDebugging::ShowAttachDialog);
	pCommands->Add("Debug.StepInto", "Step Into", "F11", pNoIcon, this, &CIDEDebugging::StepInto);
	pCommands->Add("Debug.StepOver", "Step Over", "F10", pNoIcon, this, &CIDEDebugging::StepOver);
	pCommands->Add("Debug.StepOut", "Step Out", "Shift+F11", pNoIcon, this, &CIDEDebugging::StepOut);
	pCommands->Add("Debug.ToggleBreakpoint", "Toggle Breakpoint", "F9", pNoIcon, this, &CIDEDebugging::ToggleBreakpoint);
	pCommands->Add("Debug.NewBreakpoint", "New Breakpoint at Address...", "", pNoIcon, this, &CIDEDebugging::ShowNewBreakpointDialog);
	pCommands->Add("Debug.NewDataBreakpoint", "New Data Breakpoint...", "", pNoIcon, this, &CIDEDebugging::ShowNewDataBreakpointDialog)->SetEnabledCheck(this, &CIDEDebugging::CanWatch);
	pCommands->Add("Debug.DeleteBreakpoints", "Delete All Breakpoints", "", pNoIcon, this, &CIDEDebugging::DeleteAllBreakpoints);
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

	mpDebugMenu = OMalloc<CMenuContainer>(mpcContent->GetWindow(), mpcContent->GetTheme());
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
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::DeleteAllBreakpoints(void)
{
	mcDebugger.DeleteAllBreakpoints();
	UpdateDebugView(true);
}


//////////////////////////////////////////////////////////////////////////
//
// A path from the configurations' file, relative to that file's folder.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::ResolveEmulatorPath(const char* szPath, CChars* pszDest)
{
	CFileUtil	cFileUtil;
	CChars		szFile;
	CChars		szName;

	if (cFileUtil.IsAbsolutePath(szPath))
	{
		pszDest->Set(szPath);
		return;
	}
	szFile.Init();
	szName.Init();
	szFile.Set(mpcContent->GetSolutions()->GetStartupFile());
	pszDest->Set("");
	cFileUtil.SplitPath(szFile.Text(), &szName, pszDest);
	cFileUtil.AppendToPath(pszDest, szPath);
	cFileUtil.FixSeparators(pszDest);  //The configurations' paths are Windows' (..\Boot\Boot.rom).
	cFileUtil.FullPath(pszDest);
	szName.Kill();
	szFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A run configuration's path, full: relative to its solution's folder if
// it is shared, else to the workspace's file (GetRunConfigurationDirectory;
// CleanupPlan3 P4, question 6: a shared one's were the workspace's), with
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
// to debug: its own, or without one for a W65C816 the default emulator, in
// its folder and with its arguments if it has them, or for GCC the program
// it linked of the startup solution's startup project, in the project's
// folder.  False, with why in pszMessage, if there is none.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::ChooseTool(CChars* pszExecutable, CChars* pszDirectory, CChars* pszArguments, CChars* pszMessage)
{
	CRunConfiguration*		pcRun;
	CBuildConfiguration*		pcConfiguration;
	CBuildWorkspaceSolution*	pcSolution;
	CFileUtil					cFileUtil;
	CChars						szFile;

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
	else if ((pcConfiguration != NULL) && (maszDefaultEmulators.Get(pcConfiguration->GetToolchain())->Length() > 0))
	{
		pszExecutable->Set(maszDefaultEmulators.GetText(pcConfiguration->GetToolchain()));
		pszDirectory->Set(maszDefaultEmulatorDirectories.GetText(pcConfiguration->GetToolchain()));
		ChooseRunDirectory(pcRun, pszDirectory, pszArguments);
	}
	else if ((pcConfiguration != NULL) && (pcConfiguration->GetToolchain() == BT_GCC) && (pcSolution != NULL) && (pcSolution->GetStartupProject() != MAX_SIZE))
	{
		//What GCC linked of the startup solution's startup project, in the project's folder as Visual Studio runs one.
		CGCCBuild::GetExecutablePath(pcSolution->mcSolution.GetDirectory(), pcConfiguration, pcSolution->GetStartupProjectName(), pszExecutable);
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
// The run configuration's folder, if it has one, for the default already
// in pszDirectory, and its arguments (CleanupPlan3 A17: ChooseTool's
// three tools each did this).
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
// Card); and its built executable or module is written onto that card for
// the kernal to run or load.  What was done goes in
// paszLines.  False, with why in pszMessage, if a file isn't there (it
// must have been built) or the card can't be written.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::ChooseDebugLoads(CBuildConfiguration* pcConfiguration, CChars* pszMessage, CArrayChars* paszLines)
{
	CFileUtil	cFileUtil;
	CChars		szFile;
	CChars		szCard;
	CChars*		pszLine;
	size		i;
	bool		bResult;

	//The card the emulator boots from, if the configuration says.
	szCard.Init();
	if (pcConfiguration->HasCard())
	{
		ResolveEmulatorPath(pcConfiguration->GetCard(), &szCard);
	}
	mcDebugger.SetCard(szCard.Text());

	szFile.Init();
	for (i = 0; i < pcConfiguration->NumLoads(); i++)
	{
		ResolveEmulatorPath(pcConfiguration->GetLoadFile(i), &szFile);
		if (!cFileUtil.Exists(szFile.Text()))
		{
			pszMessage->Set("Could not find ");
			pszMessage->Append(szFile);
			pszMessage->Append(" to load: build what makes it first.");
			szFile.Kill();
			szCard.Kill();
			return false;
		}
		mcDebugger.AddLoad(szFile.Text(), pcConfiguration->GetLoadAddress(i));
	}

	if (CBuild::GetProgramPath(mpcContent->GetWorkspace()->GetStartupSolution()->mcSolution.GetDirectory(), pcConfiguration, &szFile) && !cFileUtil.Exists(szFile.Text()))
	{
		pszMessage->Set("Build ");
		pszMessage->Append(pcConfiguration->GetName());
		pszMessage->Append(" first: ");
		pszMessage->Append(szFile);
		pszMessage->Append(" isn't there.");
		szFile.Kill();
		szCard.Kill();
		return false;
	}

	bResult = true;
	if (pcConfiguration->IsOnCard())
	{
		//The program, driver or kernal goes on the card the emulator boots from, where the boot loader or the kernal
		//finds it.
		bResult = FatPutDiskFileOnImage(szCard.Text(), pcConfiguration->GetCardPath(), szFile.Text());
		if (bResult)
		{
			pszLine = paszLines->Add("Wrote ");
			pszLine->Append(szFile)->Append(" onto ")->Append(szCard)->Append(" as ")->Append(pcConfiguration->GetCardPath())->Append('.');
		}
		else
		{
			pszMessage->Set("Could not write ");
			pszMessage->Append(szFile);
			pszMessage->Append(" onto the card ");
			pszMessage->Append(szCard);
			pszMessage->Append(" (an SD card image with a FAT volume).");
		}
	}
	else if (pcConfiguration->HasImage())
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
// Before the emulator is started (bLaunch) or attached to: the Build tab
// cleared for its messages and the emulator chosen.  False if there is
// none (CleanupPlan3 A17: F5, F11 and Attach each did this).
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
// F9: in the code, a breakpoint on the caret's line; otherwise one at the
// disassembly's instruction under the caret.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::ToggleBreakpoint(void)
{
	uint32				uiAddress;
	Ptr<CIDEEditorTab>	pTab;
	int					iLine;
	int					iColumn;

	//In the code, the caret's line: a source breakpoint, as Visual Studio's F9.
	pTab = mpcContent->GetDocuments()->GetActiveTab();
	if (pTab.IsNotNull() && (mpcContent->GetWindow()->GetFocus()->GetFocussedComponent() == pTab->GetEditor()))
	{
		pTab->GetCaretPlace(&iLine, &iColumn);
		return ToggleSourceBreakpoint(pTab, (size)iLine);
	}

	if (!mpDebugView->GetCaretAddress(&uiAddress))
	{
		return false;
	}
	mcDebugger.ToggleBreakpoint(uiAddress);
	UpdateDebugView(true);
	return true;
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
	mpDialog = OMalloc<CDialog>(mpcContent->GetWindow(), mpcContent->GetDialogLook(), szTitle);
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
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::ShowNewBreakpointDialog(void)
{
	uint32	uiAddress;

	if (!ShowAddressDialog("New Breakpoint", "Address", "$", true, &uiAddress))
	{
		return false;
	}
	mcDebugger.AddBreakpoint(uiAddress);
	UpdateDebugView(true);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A data breakpoint, as Visual Studio's New Data Breakpoint: on what an
// expression is in the frame shown ("gaiValues[2]", its own bytes), or at
// an address ("$12:3400", the bytes chosen, in the breakpoints' space);
// written, or read too.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::ShowNewDataBreakpointDialog(void)
{
	static const char*	aszBytes[] = { "1", "2", "4", "8" };
	Ptr<CComboBox>		pBytes;
	Ptr<CCheckBox>		pReads;
	CTextField*			pcWhere;
	CChars				szWhere;
	bool				bResult;

	bResult = false;
	mpDialog = OMalloc<CDialog>(mpcContent->GetWindow(), mpcContent->GetDialogLook(), "New Data Breakpoint");
	pcWhere = &mpDialog->AddTextField("Address or expression", "");
	pBytes = mpDialog->AddComboBox("Bytes at an address", aszBytes, 4, 0);
	pReads = mpDialog->AddCheckBox("Stop when read too", false);
	if (mpDialog->Show(IDE_DEBUG_DIALOG_WIDTH))
	{
		szWhere.Init(pcWhere->GetText());
		szWhere.StripWhitespace();
		bResult = AddDataBreakpoint(szWhere.Text(), (uint32)atoi(aszBytes[pBytes->GetSelected()]), pReads->IsTicked());
		szWhere.Kill();
	}
	mpDialog = NULL;
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// New Data Breakpoint's work: at an address ("$" then hexadecimal, uiBytes
// of it) or on an expression's value.  False, said in the status, if it
// isn't one a data breakpoint can watch.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::AddDataBreakpoint(const char* szWhere, uint32 uiBytes, bool bReads)
{
	SIDEDebugRoot	sRoot;
	uint32			uiAddress;
	char*			szEnd;
	bool			bResult;
	CChars			szName;

	if (szWhere[0] == '$')
	{
		uiAddress = (uint32)strtoul(&szWhere[1], &szEnd, 16);
		if ((szWhere[1] == '\0') || (*szEnd != '\0'))
		{
			mpcContent->ShowStatus("A data breakpoint's address is $ and hexadecimal.");
			return false;
		}
		szName.Init();
		mcDebugger.GetClient()->AppendAddress(&szName, uiAddress);
		mcDebugger.AddDataBreakpoint(szName.Text(), uiAddress, uiBytes, mcDebugger.GetBreakpointSpace(), DEBUG_PROCESS_ANY, bReads);
		szName.Kill();
		return true;
	}

	sRoot.szName.Init(szWhere);
	sRoot.szError.Init();
	mpWindows->GetStop()->Evaluate(szWhere, &sRoot);
	bResult = sRoot.bValue && mpWindows->GetStop()->AddDataBreakpoint(szWhere, &sRoot.sValue, bReads);
	if (!bResult)
	{
		mpcContent->ShowStatus("A data breakpoint watches 1 to 8 bytes in memory: not that.");
	}
	sRoot.szError.Kill();
	sRoot.szName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::CanWatch(void)
{
	return mcDebugger.CanWatch();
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
		ShowStoppedLine(bStopped);
	}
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
// (RunWindowsScript).  Each but bp, buildtab, line, built, answered,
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
// For checking: each source breakpoint, the line it is bound to and its
// addresses ("Breakpoint: File.cpp:12 -> 12 at $012345"), then each of
// the debugger's breakpoints by address, a bp: step's and a source
// breakpoint's ("Address breakpoint: $012345").
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::PrintSourceBreakpoints(void)
{
	SIDESourceBreakpoint*	psBreakpoint;
	CFileUtil				cFileUtil;
	CChars					szName;
	CChars					szDirectory;
	size					i;
	size					j;

	for (i = 0; i < mcDebugger.NumSourceBreakpoints(); i++)
	{
		psBreakpoint = mcDebugger.GetSourceBreakpoint(i);
		szName.Init();
		szDirectory.Init();
		cFileUtil.SplitPath(psBreakpoint->szFile.Text(), &szName, &szDirectory);
		printf("Breakpoint: %s:%u -> %u at", szName.Text(), (unsigned int)psBreakpoint->uiLine, (unsigned int)psBreakpoint->uiBoundLine);
		for (j = 0; j < psBreakpoint->auiAddresses.NumElements(); j++)
		{
			printf(" $%06X", (unsigned int)psBreakpoint->auiAddresses.GetValue(j));
		}
		printf("\n");
		szDirectory.Kill();
		szName.Kill();
	}
	for (i = 0; i < mcDebugger.NumBreakpoints(); i++)
	{
		printf("Address breakpoint: $%06X%s\n", (unsigned int)mcDebugger.GetBreakpoint(i)->uiAddress, mcDebugger.GetBreakpoint(i)->bEnabled ? "" : " (disabled)");
	}
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// The debugger's script's step szCommand's row, NULL if it is none
// (CleanupPlan3 A10, question 13: its 28 names were an if chain, and the
// windows' a second).  The rows are in the order they are looked for;
// the IDE's own steps (CIDEScript::IsCommand) are asked before these.
// The windows' steps, done at once: printcallstack; print:<window>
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
		{ "buildtab", false, IDSW_Any, &CIDEDebugging::ScriptBuildtab },
		{ "line:", true, IDSW_Any, &CIDEDebugging::ScriptLine },
		{ "stopped", false, IDSW_Any, &CIDEDebugging::ScriptStopped },
		{ "built", false, IDSW_Any, &CIDEDebugging::ScriptBuilt },
		{ "printbreakpoints", false, IDSW_Any, &CIDEDebugging::ScriptPrintbreakpoints },
		{ "printlinetables", false, IDSW_Any, &CIDEDebugging::ScriptPrintlinetables },
		{ "printstopped", false, IDSW_Any, &CIDEDebugging::ScriptPrintstopped },
		{ "printcallstack", false, IDSW_Any, &CIDEDebugging::ScriptPrintcallstack },
		{ "print:", true, IDSW_Any, &CIDEDebugging::ScriptPrint },
		{ "watch:", true, IDSW_Any, &CIDEDebugging::ScriptWatch },
		{ "frame:", true, IDSW_Any, &CIDEDebugging::ScriptFrame },
		{ "open:", true, IDSW_Any, &CIDEDebugging::ScriptOpen },
		{ "set:", true, IDSW_Any, &CIDEDebugging::ScriptSet },
		{ "databreak:", true, IDSW_Any, &CIDEDebugging::ScriptDatabreak },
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
// that waits for the debugger to be stopped waits; one that is no row
// waits too, and is passed over once it is stopped.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::RunDebugScript(void)
{
	const SIDEDebugStep*	psStep;
	char*					szCommand;
	bool					bDone;
	CChars					szScriptCommand;

	if (maszDebugScript.NumElements() == 0)
	{
		return;
	}
	if (mcDebugger.GetState() != IDS_Running)
	{
		miDebugScriptTime = GetDebugTickCount();
	}

	szCommand = maszDebugScript.GetText(0);

	//The IDE's own commands (not the debugger's) are the script's; they're done at once, and may show a dialog, so
	//they're taken off the list first.
	if (mpcContent->GetScript()->IsCommand(szCommand))
	{
		szScriptCommand.Init(szCommand);
		maszDebugScript.Remove((size)0);
		mpcContent->GetScript()->RunCommand(szScriptCommand.Text());
		szScriptCommand.Kill();
		return;
	}

	psStep = FindDebugStep(szCommand);
	if (psStep == NULL)
	{
		bDone = mcDebugger.IsStopped();
	}
	else if ((psStep->eWhen == IDSW_Any) || mcDebugger.IsStopped() || ((psStep->eWhen == IDSW_StoppedOrIdle) && !mcDebugger.IsDebugging()))
	{
		bDone = (this->*psStep->fStep)(psStep->bPrefix ? &szCommand[strlen(psStep->szName)] : "");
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
// The rows' steps (FindDebugStep), each true once it is done.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::ScriptBp(const char* szArgument)
{
	mcDebugger.AddBreakpoint((uint32)strtoul(szArgument, NULL, 16));
	UpdateDebugView(true);
	return true;
}


bool CIDEDebugging::ScriptWait(const char* szArgument)
{
	//The debugger is polled meanwhile.
	if (miDebugScriptWait == 0)
	{
		miDebugScriptWait = GetDebugTickCount();
	}
	if (GetDebugTickCount() - miDebugScriptWait >= atoi(szArgument))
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
		ToggleSourceBreakpoint(mpcContent->GetDocuments()->GetActiveTab(), (size)(atoi(szArgument) - 1));
	}
	return true;
}


bool CIDEDebugging::ScriptStopped(const char* szArgument) { return mcDebugger.IsStopped(); }
bool CIDEDebugging::ScriptBuilt(const char* szArgument) { return !mpcContent->GetBuilding()->IsBuilding(); }


bool CIDEDebugging::ScriptPrintbreakpoints(const char* szArgument)
{
	PrintSourceBreakpoints();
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


bool CIDEDebugging::ScriptPrintcallstack(const char* szArgument)
{
	CChars	sz;

	sz.Init();
	mpWindows->PrintCallStack(&sz);
	printf("Call Stack:\n%s", sz.Text());
	fflush(stdout);
	sz.Kill();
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
	mpWindows->ChooseFrame((size)atoi(szArgument));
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

	aszParts.Init();
	aszParts.Split(szArgument, ':');
	if (aszParts.NumElements() != 2)
	{
		aszParts.Kill();
		return SayMalformedStep("datatip:<line>:<column>", szArgument);
	}
	pTab = mpcContent->GetDocuments()->GetActiveTab();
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
bool CIDEDebugging::ScriptToggle(const char* szArgument) { ToggleBreakpoint(); return true; }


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


CIDEDebugger* CIDEDebugging::GetDebugger(void) { return &mcDebugger; }
Ptr<CIDEDebugWindows> CIDEDebugging::GetWindows(void) const { return mpWindows; }
Ptr<CIDEDebugView> CIDEDebugging::GetDebugView(void) const { return mpDebugView; }
Ptr<CDockPane> CIDEDebugging::GetTool(void) const { return mpDebugTool; }


//////////////////////////////////////////////////////////////////////////
//
// The Debug tab, the emulator's disassembly and registers, put at
// psPlace, and the debugger's windows (their own place).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::CreatePane(SDockPlace* psPlace)
{
	mpDebugView = OMalloc<CIDEDebugView>(mpcContent->GetWindow(), mpcContent->GetTheme(), mpcContent->GetCodeFamily(), mpcContent->GetTheme()->GetColour(TC_Text));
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
// A source breakpoint on line uiLine (0 based) of pTab's file goes, or one
// is added: shown in its glyph column and saved with the solution.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugging::ToggleSourceBreakpoint(Ptr<CIDEEditorTab> pTab, size uiLine)
{
	mcDebugger.ToggleSourceBreakpoint(pTab->GetFileName(), (uint32)(uiLine + 1));
	ShowBreakpoints(pTab);
	SaveBreakpoints();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A click in an editor's glyph column toggles its line's breakpoint.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::GlyphClicked(CCodeEditor* pcEditor, size uiLine)
{
	Ptr<CIDEEditorTab>	pTab;

	pTab = mpcContent->GetDocuments()->FindTab(pcEditor);
	if (pTab.IsNotNull())
	{
		ToggleSourceBreakpoint(pTab, uiLine);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The line table of an image that runs where it is linked (the kernal the
// boot loader loads from the card, OS.SYS), its source breakpoints in the
// space szSpace in every process, unless it was read already (from a
// <Lines> and the workspace both).  szCardPath is its file on the card,
// for CheckCardImages ("" for none).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::AddImageLineTable(const char* szFile, const char* szSpace, const char* szCardPath)
{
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
	if (mcDebugger.AddProcessLineTable(szFull.Text(), szSpace, ""))
	{
		maszImageFiles.Add(szFull.Text());
		maszImageCardPaths.Add(szCardPath ? szCardPath : "");
	}
	szFull.Kill();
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
// theirs too, each in its own space and process, and the drivers it
// loads (its own, or other solutions') once they are loaded, where they
// are.  While a session is live they are only marked due, and are read
// once it ends (CheckSession): the stopped frames and the inline-call
// state point into the tables read, and the emulator runs the program
// they were read for, as Visual Studio keeps them until debugging stops
// (CleanupPlan3 H2).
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
			AddImageLineTable(szFile.Text(), pcConfiguration->GetLinesSpace(i), pcConfiguration->GetLinesCardPath(i));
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
			}
		}

		ReadCardLineTables(BP_Executable);
		ReadCardLineTables(BP_Module);

		//An image on the card (the kernal, OS.SYS) runs where it is linked, in every process of its space.
		ReadCardLineTables(BP_Image);
		szFile.Kill();
	}
	ShowAllBreakpoints();
}


//////////////////////////////////////////////////////////////////////////
//
// The line tables of the workspace's other solutions on the card that
// link eProgram: an executable's in its own process, a module's where it
// is loaded, an image's where it is linked (CleanupPlan3 A17:
// ReadLineTables wrote this three times).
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
			else
			{
				AddImageLineTable(szFile.Text(), pcOther->GetBreakpointSpace(), pcOther->GetCardPath());
			}
		}
	}
	szFile.Kill();
	aiOthers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// pTab's file's source breakpoints in its glyph column, on the lines they
// are bound to: a red cell, or a red 'o' while unbound (no built program
// has the line's code yet) or disabled.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::ShowBreakpoints(Ptr<CIDEEditorTab> pTab)
{
	Ptr<CCodeEditor>		pEditor;
	SIDESourceBreakpoint*	psBreakpoint;
	CChars					szFile;
	uint32					uiLine;
	size					i;

	pEditor = pTab->GetCodeEditor();
	pEditor->ClearLineGlyphs();
	for (i = 0; i < mcDebugger.NumSourceBreakpoints(); i++)
	{
		psBreakpoint = mcDebugger.GetSourceBreakpoint(i);
		if (!psBreakpoint->szFile.EqualsIgnoreCase(pTab->GetFileName()))
		{
			continue;
		}
		if ((psBreakpoint->uiBoundLine != 0) && psBreakpoint->bEnabled)
		{
			pEditor->SetLineGlyph(psBreakpoint->uiBoundLine - 1, ' ', IDE_BREAKPOINT_COLOUR, IDE_BREAKPOINT_COLOUR);
		}
		else
		{
			pEditor->SetLineGlyph(psBreakpoint->uiLine - 1, 'o', IDE_BREAKPOINT_COLOUR);
		}
	}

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
// An arrow in line uiLine's (1 based) glyph cell, on its breakpoint's red
// if it has one.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::ShowLineArrow(Ptr<CCodeEditor> pEditor, uint32 uiLine, ARGB32 sColour)
{
	if (pEditor->GetLineGlyph(uiLine - 1) && pEditor->GetLineGlyph(uiLine - 1)->bBackground)
	{
		pEditor->SetLineGlyph(uiLine - 1, '>', sColour, IDE_BREAKPOINT_COLOUR);
	}
	else
	{
		pEditor->SetLineGlyph(uiLine - 1, '>', sColour);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::ShowAllBreakpoints(void)
{
	size	i;

	for (i = 0; i < mpcContent->GetDocuments()->NumTabs(); i++)
	{
		ShowBreakpoints(mpcContent->GetDocuments()->GetTab(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The per-user file beside the workspace file (or the solution if there
// isn't one): <workspace>.hcp65user.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::GetUserSettingsFileName(CChars* pszDest)
{
	CFileUtil	cFileUtil;

	if (!mpcContent->GetSolutions()->GetSettingsBaseFile(pszDest))
	{
		pszDest->Set("");
		return;
	}
	cFileUtil.RemoveExtension(pszDest);
	pszDest->Append(IDE_USER_SETTINGS_EXTENSION);
}


//////////////////////////////////////////////////////////////////////////
//
// The source breakpoints have changed: the per-user file is written,
// when a solution is open (CIDEUserFile).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::SaveBreakpoints(void)
{
	mpcContent->GetUserFile()->Write();
}


//////////////////////////////////////////////////////////////////////////
//
// The per-user file's part that is the debugger's: its source
// breakpoints.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::WriteUser(CXMLWriter* pcWriter)
{
	mcDebugger.WriteSourceBreakpoints(pcWriter);
	mpWindows->WriteUser(pcWriter);
}


void CIDEDebugging::ReadUser(CMarkupTag* pcRoot)
{
	mcDebugger.ReadSourceBreakpoints(pcRoot);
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
			ShowAllBreakpoints();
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
	if (bShown && mpcContent->GetDocuments()->OpenFile(mszStoppedFile.Text()))
	{
		muiStoppedLine = uiLine;
		pTab = mpcContent->GetDocuments()->FindTab(mszStoppedFile.Text());
		if (pTab.IsNotNull())
		{
			pTab->SetCaretPlace((int)(uiLine - 1), 0);
		}
	}
	ShowAllBreakpoints();
}


//////////////////////////////////////////////////////////////////////////
//
// The emulator a configuration of eToolchain (the W65C816's, the 65C64's)
// is debugged in when it doesn't say (its run configuration's tool), and
// the folder it runs in.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::SetDefaultEmulator(EBuildToolchain eToolchain, const char* szExecutable, const char* szDirectory)
{
	maszDefaultEmulators.Get(eToolchain)->Set(szExecutable);
	maszDefaultEmulatorDirectories.Get(eToolchain)->Set(szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
// NULL until made.
//
//////////////////////////////////////////////////////////////////////////


//////////////////////////////////////////////////////////////////////////
//
// A renamed file's source breakpoints are in it by its new name: shown in
// its tab again and saved.  Their addresses stay until the next build's
// line tables, which have the new name.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugging::FileRenamed(const char* szFrom, const char* szTo)
{
	Ptr<CIDEEditorTab>	pTab;

	if (mcDebugger.RenameSourceBreakpoints(szFrom, szTo) == 0)
	{
		return;
	}
	pTab = mpcContent->GetDocuments()->FindTab(szTo);
	if (pTab.IsNotNull())
	{
		ShowBreakpoints(pTab);
	}
	SaveBreakpoints();
}
