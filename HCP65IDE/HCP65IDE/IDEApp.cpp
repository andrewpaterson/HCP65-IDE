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
#include <stdlib.h>
#include <string.h>
#include "StandardLib/Objects.h"
#include "WindowLib/ClearCanvasDraw.h"
#include <stdio.h>
#include "BaseLib/ArrayChars.h"
#include "BaseLib/FileUtil.h"
#include "IDEWindowTick.h"
#include "BaseLib/Timer.h"
#include "InputLib/ProgramInput.h"
#include "InputLib/ProgramDeviceDetail.h"
#include "IDEApp.h"


//The environment variables that script the IDE for checking it (see CIDEApp::Setup).  HCP65_IDE_EMULATOR isn't one: it
//only says which emulator to run.
static const char*	gaszIDEScriptVariables[] =
{
	"HCP65_IDE_ADD",
	"HCP65_IDE_KEYMAP_EDITS",
	"HCP65_IDE_ATTACH",
	"HCP65_IDE_BUILD",
	"HCP65_IDE_BUILD_EDITS",
	"HCP65_IDE_SIGNATURE_EDITS",
	"HCP65_IDE_CARET",
	"HCP65_IDE_CHANGE",
	"HCP65_IDE_CLAUDE",
	"HCP65_IDE_CLAUDE_EDITS",
	"HCP65_IDE_CLAUDE_EXECUTABLE",
	"HCP65_IDE_CLOSE",
	"HCP65_IDE_CLOSE_SOLUTION",
	"HCP65_IDE_COMPARE",
	"HCP65_IDE_CONFIGURATION",
	"HCP65_IDE_DEBUG",
	"HCP65_IDE_DEFINITION",
	"HCP65_IDE_DIALOG_ANSWER",
	"HCP65_IDE_DIALOG_KEYS",
	"HCP65_IDE_DIALOG_SNAPSHOT",
	"HCP65_IDE_DOCK",
	"HCP65_IDE_EDIT",
	"HCP65_IDE_EDITOR_EDITS",
	"HCP65_IDE_EXPAND",
	"HCP65_IDE_GOTO",
	"HCP65_IDE_STARTUP_PROJECT",
	"HCP65_IDE_FIND",
	"HCP65_IDE_FIND_MASK",
	"HCP65_IDE_FIND_REPLACE",
	"HCP65_IDE_LISTING",
	"HCP65_IDE_OPEN",
	"HCP65_IDE_RECENT",
	"HCP65_IDE_RECENT_OPEN",
	"HCP65_IDE_REFERENCES",
	"HCP65_IDE_EDITS_DELAY",
	"HCP65_IDE_REMOVE",
	"HCP65_IDE_REOPEN",
	"HCP65_IDE_RUN_EDITS",
	"HCP65_IDE_SAVE",
	"HCP65_IDE_SCROLL",
	"HCP65_IDE_SNAPSHOT",
	"HCP65_IDE_SNAPSHOT_TICKS",
	"HCP65_IDE_STARTUP",
	"HCP65_IDE_SYSTEM_ROOT",
	"HCP65_IDE_TYPE",
	"HCP65_IDE_TYPE_AFTER",
	"HCP65_IDE_WAIT_INDEX",
	NULL
};


//////////////////////////////////////////////////////////////////////////
//
// Whether the IDE is being scripted for checking.  A scripted run doesn't
// save the window layout (or the open solution) for the next time,
// unless HCP65_IDE_SAVE_LAYOUT says to: a check that saves it is checking
// that.
//
//////////////////////////////////////////////////////////////////////////
static bool IsIDEScripted(void)
{
	size	i;

	for (i = 0; gaszIDEScriptVariables[i] != NULL; i++)
	{
		if (getenv(gaszIDEScriptVariables[i]) != NULL)
		{
			return true;
		}
	}
	return false;
}


//The emulators a configuration is debugged in when its run configuration doesn't name one, in the HCP65 repository
//beside the IDE's, built as the IDE is: a W65C816 configuration's the HCP65 Emulator (HCP65_IDE_EMULATOR names
//another), a 65C64 configuration's the X65C64 Emulator (HCP65_IDE_65C64_EMULATOR).  IDE_EMULATOR(Solution, Project)
//is where Solution's build puts Project.
#ifdef _WIN32
#ifdef _WIN64
#define IDE_EMULATOR_PLATFORM		"x64/"
#else
#define IDE_EMULATOR_PLATFORM		""
#endif
#ifdef _DEBUG
#define IDE_EMULATOR(SOLUTION, PROJECT)	"../../../HCP65/" SOLUTION "/" IDE_EMULATOR_PLATFORM "Debug/" PROJECT ".exe"
#else
#define IDE_EMULATOR(SOLUTION, PROJECT)	"../../../HCP65/" SOLUTION "/" IDE_EMULATOR_PLATFORM "Release/" PROJECT ".exe"
#endif
#else
#define IDE_EMULATOR(SOLUTION, PROJECT)	"../../../build/" PROJECT "/" PROJECT	//The shared build directories, beside the repositories.
#endif
#define IDE_EMULATOR_DIRECTORY(SOLUTION, PROJECT)	"../../../HCP65/" SOLUTION "/" PROJECT


//The user's recent solutions (GetIDERecentFile).
#define IDE_RECENT_DIRECTORY		"HCP65IDE"
#define IDE_RECENT_FILE				"RecentSolutions.xml"
#define IDE_KEYMAP_FILE				"Keymap.xml"
#define IDE_SETTINGS_FILE			"Settings.xml"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEApp::Init(void)
{
	PreInit();

	mbValid = false;
	mbInputs = false;

	PostInit();
}


static void GetIDEUserFile(CChars* pszDest, const char* szFile, const char* szVariable);


//////////////////////////////////////////////////////////////////////////
//
// The user's file the recent solutions are kept in:
// %APPDATA%\HCP65IDE\RecentSolutions.xml, or ~/.config/HCP65IDE/ on
// Linux; HCP65_IDE_RECENT if it is set.  Empty if there's no such place.
//
//////////////////////////////////////////////////////////////////////////
void GetIDERecentFile(CChars* pszDest)
{
	GetIDEUserFile(pszDest, IDE_RECENT_FILE, "HCP65_IDE_RECENT");
}


//////////////////////////////////////////////////////////////////////////
//
// A file of the user's, beside the recent solutions, that says how they
// set the IDE up; the variable szVariable if it is set.  A scripted run,
// checking the IDE, has none unless it is set: the user's own isn't what's
// checked.
//
//////////////////////////////////////////////////////////////////////////
static void GetIDEUsersOwnFile(CChars* pszDest, const char* szFile, const char* szVariable)
{
	if ((getenv(szVariable) == NULL) && IsIDEScripted())
	{
		pszDest->Init();
		return;
	}
	GetIDEUserFile(pszDest, szFile, szVariable);
}


//////////////////////////////////////////////////////////////////////////
//
// The user's files the keys they've changed (HCP65_IDE_KEYMAP if it is
// set) and how they left the IDE (HCP65_IDE_SETTINGS) are kept in.
//
//////////////////////////////////////////////////////////////////////////
static void GetIDEKeymapFile(CChars* pszDest) { GetIDEUsersOwnFile(pszDest, IDE_KEYMAP_FILE, "HCP65_IDE_KEYMAP"); }
static void GetIDESettingsFile(CChars* pszDest) { GetIDEUsersOwnFile(pszDest, IDE_SETTINGS_FILE, "HCP65_IDE_SETTINGS"); }


//////////////////////////////////////////////////////////////////////////
//
// A file of the user's in %APPDATA%\HCP65IDE, or ~/.config/HCP65IDE/ on
// Linux; the variable szVariable says if it is set.  Empty if there's no
// such place.
//
//////////////////////////////////////////////////////////////////////////
static void GetIDEUserFile(CChars* pszDest, const char* szFile, const char* szVariable)
{
	CFileUtil	cFileUtil;
	const char*	szBase;

	pszDest->Init();
	if (getenv(szVariable) != NULL)
	{
		pszDest->Set(getenv(szVariable));
		return;
	}
#ifdef _WIN32
	szBase = getenv("APPDATA");
	if (szBase != NULL)
	{
		pszDest->Set(szBase);
	}
#else
	szBase = getenv("HOME");
	if (szBase != NULL)
	{
		pszDest->Set(szBase);
		cFileUtil.AppendToPath(pszDest, ".config");
	}
#endif
	if (pszDest->Empty())
	{
		return;
	}
	cFileUtil.AppendToPath(pszDest, IDE_RECENT_DIRECTORY);
	cFileUtil.AppendToPath(pszDest, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
// The window and its content, with paszSolutions open (a workspace, or
// solutions opened together, the first the startup one), or nothing if it
// is empty, and what a scripted run's environment asks for
// (CIDEScript::RunStartup).  The recent solutions are read (HCP65_IDE_RECENT,
// the file they're in, for checking).  The devices are described by the
// XML in szInputDirectory; pcNativeInput (the platform's keyboard and
// mouse) is added to them.  Run fails if anything here did.  HCP65_IDE_SNAPSHOT
// (HCP65_IDE_SNAPSHOT_TICKS), HCP65_IDE_VERIFY_REDRAW,
// HCP65_IDE_VERIFY_LAYOUT and HCP65_IDE_SAVE_LAYOUT are read here, before
// the content is made.
// Call it once the app is in the root: the objects made here are only
// held through it, and an object no root reaches is freed as soon as
// the last stack pointer to it goes.
//////////////////////////////////////////////////////////////////////////
bool CIDEApp::Setup(CNativeWindowFactory* pcNativeFactory, CNativeInput* pcNativeInput, const char* szInputDirectory, CArrayChars* paszSolutions)
{
	Ptr<CIDEWindowTick>		pTick;
	Ptr<CClearCanvasDraw>	pBackground;
	CChars					szPath;

	pTick = OMalloc<CIDEWindowTick>();
	if (getenv("HCP65_IDE_SNAPSHOT") != NULL)
	{
		pTick->SetSnapshot(getenv("HCP65_IDE_SNAPSHOT"), (getenv("HCP65_IDE_SNAPSHOT_TICKS") != NULL) ? atoi(getenv("HCP65_IDE_SNAPSHOT_TICKS")) : 30);
	}
	pBackground = OMalloc<CClearCanvasDraw>(0);  //Coloured once the content has made the theme.
	mpWindow = OMalloc<CWindow>("HCP65 IDE", pcNativeFactory, pTick, pBackground, CFT_RGBX, CCO_BGR, CRGB_24bit, ARGB_8bit);

	//Only what changed is drawn.  HCP65_IDE_VERIFY_REDRAW checks every partial paint against drawing all of the window
	//and logs where they differ, for finding a component that changes without being invalidated.
	mpWindow->SetPartialRedraw(true);
	mpWindow->SetVerifyRedraw(getenv("HCP65_IDE_VERIFY_REDRAW") != NULL);

	//The layout is kept from one paint to the next unless something says it changed.  HCP65_IDE_VERIFY_LAYOUT lays the
	//window out every paint anyway and logs the components that moved, for finding one that needed a layout and didn't
	//ask for it (CWindow::SetCheckLayoutCache, which Debug builds have on).  It is slow: for checking only.
	if (getenv("HCP65_IDE_VERIFY_LAYOUT") != NULL)
	{
		mpWindow->SetCheckLayoutCache(true);
	}

	//A scripted run's commands are for it whatever window the platform's focus is in: another program's window coming
	//to the front (a second run of the checks, the person at the machine) mustn't make it ignore them, as an inactive
	//window does.
	if (IsIDEScripted())
	{
		mpWindow->SetKeepsActive(true);
		//Nor does it use the system's clipboard: its copies would replace what the person has on theirs, and what they
		//have would be in the checks' clipboard history.
		mpWindow->GetClipboard()->SetDetached(true);
	}

	mpContent = OMalloc<CIDEContent>();
	mpContent->SetKeepSettings(!IsIDEScripted() || (getenv("HCP65_IDE_SAVE_LAYOUT") != NULL));
	pTick->SetContent(mpContent);
	mbValid = mpContent->Setup(mpWindow, "Resources/InterVariable.ttf", "Resources/JetBrainsMonoNL-Regular.ttf");
	if (mbValid)
	{
		pBackground->SetColour(mpContent->GetTheme()->GetColour(TC_Panel));
		//The HCP65 repository is beside the IDE's.
		mpContent->GetBuilding()->SetLibc65Directory("../../../HCP65/Libraries/Libc65");
		SetDefaultEmulator(BT_W65C816, "HCP65_IDE_EMULATOR", IDE_EMULATOR("HCP65-Emulator", "HCP65Emulator"), IDE_EMULATOR_DIRECTORY("HCP65-Emulator", "HCP65Emulator"));
		SetDefaultEmulator(BT_65C64, "HCP65_IDE_65C64_EMULATOR", IDE_EMULATOR("X65C64-Emulator", "X65C64Emulator"), IDE_EMULATOR_DIRECTORY("X65C64-Emulator", "X65C64Emulator"));
		GetIDERecentFile(&szPath);
		mpContent->GetSolutions()->SetRecentFile(szPath.Text());
		szPath.Kill();
		GetIDESettingsFile(&szPath);
		mpContent->GetSettings()->ReadSettings(szPath.Text());  //How the user left the IDE.
		szPath.Kill();

		//Sized first: what the checks scroll to depends on the size (CIDEScript::RunStartup).
		mpWindow->SetWindowSize(1280, 800);
		mpContent->GetScript()->RunStartup(paszSolutions);

		mpInput = OMalloc<CInput>((CNativeInput*)NULL);
		mbValid = mpInput->Read((char*)szInputDirectory);
		//A scripted run has the platform's keyboard and mouse but takes no input from them: what is typed while its window
		//has the focus would go into the files it edits, and a check saves them.
		if (IsIDEScripted())
		{
			pcNativeInput->AddDevicesTo(mpInput->GetDevices());
		}
		else
		{
			mpInput->AddNativeInput(pcNativeInput);
		}
		mpInputSource = OMalloc<CWindowInputSource>(mpInput);
		mcComponentInput.Init(&mpInputSource, &mpWindow);
		mbInputs = true;
		mcComponentInput.AddKeyboards();
		mcComponentInput.AddMice();
		if (IsIDEScripted())
		{
			AddScriptKeyboard();
		}
		GetIDEKeymapFile(&szPath);
		mpContent->GetSettings()->ReadKeymap(szPath.Text());  //Any the user changed.
		szPath.Kill();
		mpWindow->GetCommands()->BindKeys(&mcComponentInput);  //The IDE's keys, F5 and so on.
		mpWindow->SetComponentInput(&mcComponentInput);
		mpContent->GetSettings()->ApplyKeyRepeat();  //As the settings read before the input was made say.

		//The open editor has the keys, as IntelliJ's; Solution Explorer does with no file open.
		if (!mpContent->GetDocuments()->FocusActiveEditor())
		{
			mpWindow->GetFocus()->SetFocus(mpContent->GetExplorer()->GetTree());
		}
	}

	return mbValid;
}


//////////////////////////////////////////////////////////////////////////
//
// A scripted run's keyboard: one the script presses the keys of (its
// steps press:, release: and tap:), so what they do comes to the window
// as a real keyboard's does, through the component input.
//
//////////////////////////////////////////////////////////////////////////
void CIDEApp::AddScriptKeyboard(void)
{
	static const char*		aszKeys[] = { "Left Control", "Left Shift", "Left Alt", "Home", "End", "Page Up", "Page Down", "Cursor Up", "Cursor Down", "Cursor Left", "Cursor Right", "Enter", "Escape", "Tab", "Backspace", "Delete", "Space", "A", "C", "E", "K", "U", "V", "X", "W", "Z", "2", "7", "F12" };
	CProgramInput*			pcProgram;
	CProgramDeviceDetail*	pcKeyboard;
	size					i;

	pcProgram = mpInput->GetProgramInput();
	pcProgram->AddDetail("Programmatic: Keyboard", "Script Keyboard");
	pcKeyboard = pcProgram->macPDeviceDetails.Get(pcProgram->macPDeviceDetails.NumElements() - 1);
	for (i = 0; i < sizeof(aszKeys) / sizeof(aszKeys[0]); i++)
	{
		pcKeyboard->AddSource((char*)aszKeys[i]);
	}
	mpInput->AddProgramInput();
	mcComponentInput.AddKeyboard(mpInput->GetDevices()->GetDevice(pcKeyboard->miUniqueID));
	mpContent->GetScript()->SetKeyboard(pcKeyboard, &mcComponentInput);
}


//////////////////////////////////////////////////////////////////////////
//
// The emulator eToolchain's configurations are debugged in when theirs
// don't say: szExecutable in szDirectory, or the one the environment
// variable szVariable names.
//
//////////////////////////////////////////////////////////////////////////
void CIDEApp::SetDefaultEmulator(EBuildToolchain eToolchain, const char* szVariable, const char* szExecutable, const char* szDirectory)
{
	mpContent->GetDebugging()->SetDefaultEmulator(eToolchain, (getenv(szVariable) != NULL) ? getenv(szVariable) : szExecutable, szDirectory);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEApp::Class(void)
{
	M_Pointer(mpWindow);
	M_Pointer(mpContent);
	M_Pointer(mpInput);
	M_Pointer(mpInputSource);
	U_Unknown(CComponentInput, mcComponentInput);
	U_Bool(mbValid);
	U_Bool(mbInputs);
}


//////////////////////////////////////////////////////////////////////////
//
// Only this object's own members: the window, its content and the input
// may already be freed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEApp::Free(void)
{
	if (mbInputs)
	{
		mcComponentInput.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDEApp::Save(CObjectWriter* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDEApp::Load(CObjectReader* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Runs the window until it is closed (if Init worked), then takes the
// component input out of the window.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEApp::Run(void)
{
	if (mbValid)
	{
		mpWindow->Show();

		//The windows' layout is kept beside the solution, with the files open, for the next time it is opened.
		mpContent->SaveLayout();
		mpContent->GetSolutions()->RememberOpenSolution();

		//The emulator is quit while nothing is being freed: as its window goes Windows activates this one.
		mpContent->GetDebugging()->StopDebugging();
	}

	if (mbInputs)
	{
		mpWindow->SetComponentInput(NULL);
	}
	return mbValid;
}

