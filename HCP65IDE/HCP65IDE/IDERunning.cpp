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
#include <string.h>
#include "BaseLib/Numbers.h"
#include "StandardLib/Objects.h"
#include "StandardLib/ClassDefines.h"
#include "IDEContent.h"
#include "IDEIcons.h"
#include "IDERunning.h"


#define IDE_RUN_POLL	50		//Milliseconds between looks at the running tool.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDERunning::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mcProcess.Init();
	mcLoader.Init(&pcContent->GetPaths());
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDERunning::Class(void)
{
	CIDEFeature::Class();
	U_Unknown(CProcess, mcProcess);
	U_Unknown(CIDERunLoader, mcLoader);
	M_Pointer(mpRunPane);
	M_Pointer(mpRunTool);
	M_Pointer(mpRunMenu);
	M_Pointer(mpStartButton);
	M_Pointer(mpRunIcon);
	M_Pointer(mpStopIcon);
}


//////////////////////////////////////////////////////////////////////////
//
// A tool still running is stopped.
//
//////////////////////////////////////////////////////////////////////////
void CIDERunning::Free(void)
{
	mcLoader.Kill();
	mcProcess.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The Run tab, put at psPlace.  Its context menu has Clear All, Start
// Without Debugging and Stop Running after its Copies.
//
//////////////////////////////////////////////////////////////////////////
void CIDERunning::CreatePane(SDockPlace* psPlace)
{
	OTMallocHeld<CIDEBuildPane>(mpRunPane, mpcContent->GetWindow(), mpcContent->GetTheme(), mpcContent->GetCodeFamily(), mpcContent->GetTheme()->GetColour(TC_Text));
	OTMallocHeld<CIDEOutputMenu>(mpRunMenu, mpcContent, mpRunPane->GetOutputArea());
	mpRunMenu->AddSeparator();
	mpRunMenu->AddOwnCommand("Output.ClearAll", "Clear All", "", this, &CIDERunning::ClearOutput);
	mpRunMenu->AddSeparator();
	mpRunMenu->AddCommand(mpcContent->GetCommands()->Find("Run.Start"));
	mpRunMenu->AddCommand(mpcContent->GetCommands()->Find("Run.Stop"));
	mpRunTool = mpcContent->GetDock()->AddPane(IDE_RUN_ID, "Run", NULL, mpRunPane->GetComponent(), DPK_Tool, psPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// Start Without Debugging (Control+F5, as Visual Studio's), its icon
// IntelliJ IDEA's Run's green triangle, and Stop Running.
//
//////////////////////////////////////////////////////////////////////////
void CIDERunning::AddCommands(Ptr<CCommandSet> pCommands)
{
	Ptr<CCommand>		pStop;
	CColourFormatHelper	cFormat;

	mpcContent->GetWindow()->GetColourFormat(&cFormat);
	mpRunIcon = CIDEIcons::CreateRunIcon(IRI_Run, mpcContent->GetTheme()->GetColour(TC_Icon), &cFormat);
	mpStopIcon = CIDEIcons::CreateRunIcon(IRI_Stop, mpcContent->GetTheme()->GetColour(TC_Icon), &cFormat);
	pCommands->Add("Run.Start", "Start Without Debugging", "Control+F5", mpRunIcon, this, &CIDERunning::StartOrStop);
	pStop = pCommands->Add("Run.Stop", "Stop Running", "", Ptr<CImageCel>(), this, &CIDERunning::Stop);
	pStop->SetEnabledCheck(this, &CIDERunning::IsRunning);
}


//////////////////////////////////////////////////////////////////////////
//
// The toolbar's Run button, an icon as IntelliJ IDEA's is: Stop, a red
// square, while the tool runs.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CButton> CIDERunning::CreateStartButton(Ptr<CToolbar> pToolbar)
{
	mpStartButton = pToolbar->AddCommand(mpcContent->GetCommands()->Find("Run.Start"));
	return mpStartButton;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDERunning::StartOrStop(void)
{
	return IsRunning() ? Stop() : Start();
}


//////////////////////////////////////////////////////////////////////////
//
// The chosen run configuration's tool starts, its arguments split at
// spaces.  An HCP65 program's card is made ready first, and the emulator
// told to boot it and to close when the program has ended, with its exit
// code (CIDEDebugging::ChooseRunCard).  What Start Debugging would load
// into the emulator (CIDEDebugging::ChooseRunLoads) mcLoader loads before
// it runs, over a debug channel it is told to make.  False, with why in
// the Run tab, if there's nothing to run or it can't be started.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERunning::Start(void)
{
	CChars		szExecutable;
	CChars		szDirectory;
	CChars		szArguments;
	CChars		szMessage;
	CArrayChars	aszSplit;
	CArrayChars	aszArguments;
	CArrayChars		aszCardLines;
	CArrayChars		aszLoads;
	CArrayUint32	auiLoadAddresses;
	size			i;
	bool			bResult;

	mcLoader.Stop();
	mpRunPane->Clear();
	mpcContent->GetDock()->Show(mpRunTool);
	szExecutable.Init();
	szDirectory.Init();
	szArguments.Init();
	szMessage.Init();
	bResult = mpcContent->GetDebugging()->ChooseTool(&szExecutable, &szDirectory, &szArguments, &szMessage);
	if (bResult)
	{
		aszSplit.Init();
		aszArguments.Init();
		aszSplit.Split(szArguments.Text(), ' ');
		for (i = 0; i < aszSplit.NumElements(); i++)
		{
			if (aszSplit.GetText(i)[0] != '\0')
			{
				aszArguments.Add(aszSplit.GetText(i));
			}
		}
		aszCardLines.Init();
		bResult = mpcContent->GetDebugging()->ChooseRunCard(&aszArguments, &aszCardLines, &szMessage);
		for (i = 0; i < aszCardLines.NumElements(); i++)
		{
			ShowMessage(aszCardLines.GetText(i));
		}
		aszCardLines.Kill();
		aszLoads.Init();
		auiLoadAddresses.Init();
		bResult = bResult && mpcContent->GetDebugging()->ChooseRunLoads(&aszLoads, &auiLoadAddresses, &szMessage);
		if (bResult && (aszLoads.NumElements() != 0))
		{
			mcLoader.Start(mpcContent->GetBuildConfigurations()->GetConfiguration()->GetProcessorName(), &aszLoads, &auiLoadAddresses, &aszArguments);
		}
		auiLoadAddresses.Kill();
		aszLoads.Kill();
		if (bResult)
		{
			szMessage.Set("Running: ");
			mpcContent->GetPaths()->AppendShown(&szMessage, szExecutable.Text());
			for (i = 0; i < aszArguments.NumElements(); i++)
			{
				szMessage.Append(' ');
				szMessage.Append(aszArguments.GetText(i));
			}
			ShowMessage(szMessage.Text());
			bResult = mcProcess.Start(szExecutable.Text(), &aszArguments, szDirectory.Empty() ? NULL : szDirectory.Text());
			if (!bResult)
			{
				mcLoader.Stop();
			}
			szMessage.Set("Could not start ");
			mpcContent->GetPaths()->AppendShown(&szMessage, szExecutable.Text());
			szMessage.Append('.');
		}
		aszArguments.Kill();
		aszSplit.Kill();
	}
	if (bResult)
	{
		mpRunPane->SetProgress(1.0f, mpcContent->GetTheme()->GetColour(TC_Accent));
		mpStartButton->SetIcon(mpStopIcon);
		mpStartButton->SetToolTip("Stop Running");
		mpcContent->GetWindow()->RequestTick(IDE_RUN_POLL);
	}
	else
	{
		ShowMessage(szMessage.Text());
		mpRunPane->SetProgress(1.0f, mpcContent->GetTheme()->GetColour(TC_Failure));
	}
	szMessage.Kill();
	szArguments.Kill();
	szDirectory.Kill();
	szExecutable.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The next poll sees it has gone and says so.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERunning::Stop(void)
{
	if (!IsRunning())
	{
		return false;
	}
	mcLoader.Stop();
	mcProcess.Terminate();
	mpcContent->GetWindow()->RequestTick(0);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What the tool has written since last time, and whether it has finished.
//
//////////////////////////////////////////////////////////////////////////
void CIDERunning::PollRun(Ptr<CWindow> pWindow)
{
	CArrayChars	aszLines;
	bool		bRunning;

	if (!IsRunning())
	{
		return;
	}
	aszLines.Init();
	bRunning = mcProcess.Poll(&aszLines);
	if (bRunning && mcLoader.IsLoading() && (mcLoader.Poll(&aszLines) == IRL_Failed))
	{
		//It would wait for ever for what wasn't loaded.
		mcProcess.Terminate();
	}
	if (bRunning)
	{
		mpRunPane->AppendLines(&aszLines);
		pWindow->RequestTick(IDE_RUN_POLL);
	}
	else
	{
		mcLoader.Stop();
		Finished(&aszLines);
	}
	aszLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The tool has exited: paszLines, the last it wrote, and its exit code.
//
//////////////////////////////////////////////////////////////////////////
void CIDERunning::Finished(CArrayChars* paszLines)
{
	CChars	szMessage;
	int		iExitCode;

	iExitCode = mcProcess.GetExitCode();
	szMessage.Init("Exited with code ");
	szMessage.Append(iExitCode);
	szMessage.Append('.');
	paszLines->Add(szMessage.Text());
	szMessage.Kill();
	mpRunPane->AppendLines(paszLines);
	mpRunPane->SetProgress(1.0f, mpcContent->GetTheme()->GetColour((iExitCode == 0) ? TC_Success : TC_Failure));
	mpStartButton->SetIcon(mpRunIcon);
	mpStartButton->SetToolTip("");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDERunning::ShowMessage(const char* szMessage)
{
	CArrayChars	aszLines;

	aszLines.Init();
	aszLines.Add(szMessage);
	mpRunPane->AppendLines(&aszLines);
	aszLines.Kill();
}


Ptr<CButton> CIDERunning::GetStartButton(void) const { return mpStartButton; }
bool CIDERunning::IsStopShown(void) { return mpStartButton->GetIcon() == mpStopIcon; }
Ptr<CIDEBuildPane> CIDERunning::GetRunPane(void) const { return mpRunPane; }
Ptr<CIDEOutputMenu> CIDERunning::GetRunMenu(void) const { return mpRunMenu; }
void CIDERunning::ClearOutput(void) { mpRunPane->Clear(); }
Ptr<CDockPane> CIDERunning::GetRunTool(void) const { return mpRunTool; }
bool CIDERunning::IsRunning(void) { return mcProcess.IsRunning(); }

