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
#include "BaseLib/ListenSocket.h"
#include "BaseLib/NativeThread.h"
#include "BaseLib/Timer.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/XMLFile.h"
#include "BaseLib/XMLWriter.h"
#include "EmulatorDebugLib/DebugLaunch.h"
#include "VisualStudioLib/VcxProject.h"
#include "IDEDebugger.h"
#include "IDEDebugStop.h"
#include "IDEText.h"
#include "IDEBreakpoints.h"
#include "IDEPaths.h"


#define IDE_DEBUG_QUIT_WAIT		2000		//Milliseconds the emulator has to quit before it is ended.
#define IDE_DEBUG_CHANNEL		"HCP65IDE"	//The start of the shared memory channel's name.
#define IDE_DEBUG_ENTRY_CODE	64			//The most bytes of a function's entry code before its first line.
#define IDE_DEBUG_AUTO_STEPS	64			//The most steps one F11 takes on its own (StepOnInto).


static size	guiIDEDebugChannels = 0;


//////////////////////////////////////////////////////////////////////////
//
// A name for a new shared memory channel to an emulator, this IDE's
// alone: the thread's id (no other live thread, in any process, has it:
// on Linux the main thread's is the process's id), then the time and how
// many this IDE has made.  Without the id, two IDEs starting to debug in
// the same millisecond (the checks' lanes side by side, IDEChecks.py
// -jobs) shared a channel.
//
//////////////////////////////////////////////////////////////////////////
void MakeIDEDebugChannel(CChars* pszDest)
{
	guiIDEDebugChannels++;
	pszDest->Set(IDE_DEBUG_CHANNEL);
	pszDest->Append(CurrentThreadId());
	pszDest->Append('-');
	pszDest->Append((int)(GetDebugTickCount() % 1000000000));
	pszDest->Append('-');
	pszDest->Append((int)guiIDEDebugChannels);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::Init(void)
{
	mszEmulator.Init();
	mszEmulatorDirectory.Init();
	mszEmulatorArguments.Init();
	mszProcessor.Init();
	maszLoads.Init();
	mauiLoadAddresses.Init();
	mszBreakpointSpace.Init();
	muiBreakpointSpace = DEBUG_SPACE_ANY;
	mszOwnProgram.Init();
	mszCard.Init();
	mszKeepCard.Init();
	ResetProcessor();
	maszMessages.Init();
	mcProcess.Init();
	mbLaunched = false;
	mszChannel.Init();
	mcShared.Init();
	mcNetwork.Init();
	mbClient = false;
	mbStarting = false;
	miStartTime = 0;
	mbBreakAtStart = false;
	mbIntoLine = false;
	mszStepFile.Init();
	muiStepLine = 0;
	muiAutoSteps = 0;
	mbLineStep = false;
	muiStepFrom = 0;
	mpcAtCallRecords = NULL;
	mpsAtCallFunction = NULL;
	miAtCall = -1;
	muiViews = 0;
	muiSeenViews = 0;
	muiSeenStops = 0;
	muiSeenDisassemblies = 0;
	muiSeenErrors = 0;
	muiSeenDataReplies = 0;
	mpcBreakpoints = NULL;
	mpcPaths = NULL;
	mcLineTables.Init();
	mszStatus.Init("Not debugging.");
	mpcProfile = NULL;
	mbProfileSent = false;
	mszProfileModule.Init();
	muiProfileAddress = 0;
	mcProfileCounts.Init();
	mbProfileCounted = false;
	muiSeenProfileCounts = 0;
	maszProcessorPrograms.Init();
	mapsProcessorProfiles.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// An emulator still being debugged is stopped (one Start ran quits).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::Kill(void)
{
	Stop();
	ClearProcessorProfiles();
	mapsProcessorProfiles.Kill();
	maszProcessorPrograms.Kill();
	mcProfileCounts.Kill();
	mszStepFile.Kill();
	mszStatus.Kill();
	mcLineTables.Kill();
	mcNetwork.Kill();
	mcShared.Kill();
	mszChannel.Kill();
	mcProcess.Kill();
	maszMessages.Kill();
	mszKeepCard.Kill();
	mszCard.Kill();
	mszProfileModule.Kill();
	mszOwnProgram.Kill();
	mszBreakpointSpace.Kill();
	mauiLoadAddresses.Kill();
	maszLoads.Kill();
	mszProcessor.Kill();
	mszEmulatorArguments.Kill();
	mszEmulatorDirectory.Kill();
	mszEmulator.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::SetEmulator(const char* szExecutable, const char* szDirectory, const char* szArguments)
{
	mszEmulator.Set(szExecutable);
	mszEmulatorDirectory.Set(szDirectory);
	mszEmulatorArguments.Set(szArguments ? szArguments : "");
}


//////////////////////////////////////////////////////////////////////////
//
// The processor the emulator must say it is ("W65C816"); NULL for any.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::SetProcessor(const char* szProcessor)
{
	mszProcessor.Set(szProcessor ? szProcessor : "");
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing for the next Start to load: the emulator runs what it has.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::ClearLoads(void)
{
	maszLoads.Kill();
	maszLoads.Init();
	mauiLoadAddresses.Kill();
	mauiLoadAddresses.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// A file the next Start loads into the emulator at uiAddress, after those
// added before it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::AddLoad(const char* szFile, uint32 uiAddress)
{
	maszLoads.Add(szFile);
	mauiLoadAddresses.Add(uiAddress);
}


//////////////////////////////////////////////////////////////////////////
//
// The breakpoint space ("Kernel", "User") the breakpoints are in when the
// emulator is next connected to; NULL or "" for every space.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::SetBreakpointSpace(const char* szSpace)
{
	mszBreakpointSpace.Set(szSpace ? szSpace : "");
}


//////////////////////////////////////////////////////////////////////////
//
// The configuration's own program, as the emulator's kernal names the
// process running it ("\\boot.exe"); NULL or "" if it isn't one.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::SetOwnProgram(const char* szProgram)
{
	mszOwnProgram.Set(szProgram ? szProgram : "");
}


//////////////////////////////////////////////////////////////////////////
//
// The disk image the next Start's emulator boots from (a full path: the
// emulator runs in its own directory); NULL or "" for the emulator's own.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::SetCard(const char* szCard)
{
	mszCard.Set(szCard ? szCard : "");
}


//////////////////////////////////////////////////////////////////////////
//
// The file the next Start's emulator writes its card to as it closes (a
// full path); NULL or "" for none.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::SetKeepCard(const char* szKeepCard)
{
	mszKeepCard.Set(szKeepCard ? szKeepCard : "");
}


//////////////////////////////////////////////////////////////////////////
//
// The process the own program's breakpoints are for: every one
// (DEBUG_PROCESS_ANY) if it isn't a program a process runs, or there is no
// breakpoint space to keep them in; its ID while it runs.  False while
// it isn't running: its breakpoints wait unbound.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::GetOwnProcess(uint32* puiProcess)
{
	*puiProcess = DEBUG_PROCESS_ANY;
	if (mszOwnProgram.Empty() || (muiBreakpointSpace == DEBUG_SPACE_ANY) || !mcClient.HasProcesses())
	{
		return true;
	}
	return mcClient.FindProcess(mszOwnProgram.Text(), puiProcess);
}


//////////////////////////////////////////////////////////////////////////
//
// The lines told since the last call, for the Build tab.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::TakeMessages(CArrayChars* paszDest)
{
	size	i;

	for (i = 0; i < maszMessages.NumElements(); i++)
	{
		paszDest->Add(maszMessages.GetText(i));
	}
	maszMessages.Kill();
	maszMessages.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// Runs the emulator on a shared memory channel of its own, holding before
// its first instruction until it is connected to.  It then runs to the
// first breakpoint, or (bBreakAtStart, as Step Into does when not
// debugging) stays at the first instruction.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::Start(bool bBreakAtStart)
{
	CArrayChars	aszArguments;
	CArrayChars	aszExtra;
	CChars*		pszLine;
	size		i;
	bool		bResult;

	if (IsDebugging())
	{
		return false;
	}

	MakeIDEDebugChannel(&mszChannel);

	aszArguments.Init();
	aszArguments.Add(DEBUG_ARGUMENT_SHARED_MEMORY);
	aszArguments.Add(mszChannel.Text());
	aszArguments.Add(DEBUG_ARGUMENT_WAIT);
	aszArguments.Add(DEBUG_ARGUMENT_EXIT_ON_DETACH);
	if (!mszCard.Empty())
	{
		aszArguments.Add(DEBUG_ARGUMENT_CARD);
		aszArguments.Add(mszCard.Text());
	}
	if (!mszKeepCard.Empty())
	{
		aszArguments.Add(IDE_EMULATOR_ARGUMENT_KEEP);
		aszArguments.Add(mszKeepCard.Text());
	}
	aszExtra.Init();
	aszExtra.Split(mszEmulatorArguments.Text(), ' ');
	for (i = 0; i < aszExtra.NumElements(); i++)
	{
		if (aszExtra.GetText(i)[0] != '\0')
		{
			aszArguments.Add(aszExtra.GetText(i));
		}
	}
	aszExtra.Kill();

	//What is run, as a command line: an argument with a space is quoted.
	pszLine = maszMessages.Add("Debugging: ");
	AppendShown(pszLine, mszEmulator.Text());
	for (i = 0; i < aszArguments.NumElements(); i++)
	{
		pszLine->Append(strchr(aszArguments.GetText(i), ' ') ? " \"" : " ");
		pszLine->Append(aszArguments.GetText(i));
		if (strchr(aszArguments.GetText(i), ' '))
		{
			pszLine->Append('"');
		}
	}
	AppendShown(maszMessages.Add("In: "), mszEmulatorDirectory.Text());

	//The emulator closes when this detaches (DEBUG_ARGUMENT_EXIT_ON_DETACH), but an IDE that crashes or is killed never
	//does: the emulator is made to end with the IDE, or it would run on with nothing attached (and keep the card open).
	mcProcess.Kill();
	mcProcess.Init();
	mcProcess.SetEndsWithThis(true);
	bResult = mcProcess.Start(mszEmulator.Text(), &aszArguments, mszEmulatorDirectory.Text());
	aszArguments.Kill();
	if (!bResult)
	{
		mszStatus.Set("Could not start the emulator.");
		maszMessages.Add("Could not start the emulator.");
		return false;
	}

	mbLaunched = true;
	mbStarting = true;
	miStartTime = GetDebugTickCount();
	mbBreakAtStart = bBreakAtStart;
	mszStatus.Set("Starting the emulator.");
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// To an emulator already running with a network port.  It goes on as it
// was, running or stopped.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::Attach(int iPort)
{
	if (IsDebugging())
	{
		return false;
	}

	mbLaunched = false;
	mbBreakAtStart = true;
	maszMessages.Add("Attaching to the emulator on port ")->Append((int32)iPort);
	mcNetwork.Kill();
	mcNetwork.Init();
	if (!mcNetwork.Connect(NETWORK_LOOPBACK_ADDRESS, iPort) || !Connect(&mcNetwork))
	{
		mszStatus.Set("Could not attach to the emulator.");
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing seen yet of the emulator's processes and threads, and its main
// processor chosen.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::ResetProcessor(void)
{
	muiSeenProcessEvents = 0;
	muiSeenModuleChanges = 0;
	muiSeenProgramChanges = 0;
	muiChosenProcessor = DEBUG_PROCESSOR_MAIN;
	mbChoosing = false;
	muiChosenThread = DEBUG_THREAD_ANY;
	muiSeenThreadReplies = 0;
	muiThreadsAsked = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::Connect(CProcessChannel* pcChannel)
{
	mcClient.Init(pcChannel);
	mbClient = true;
	mbStarting = false;
	muiSeenStops = 0;
	ResetProcessor();
	muiSeenDisassemblies = 0;
	muiSeenErrors = 0;
	muiSeenDataReplies = 0;
	mbProfileSent = false;
	muiSeenProfileCounts = 0;
	ClearProcessorProfiles();
	mszStatus.Set("Connecting to the emulator.");
	if (getenv("HCP65_IDE_DEBUG_VERSION") != NULL)
	{
		//For checking an emulator that refuses the debugger (Refused).
		return mcClient.HelloVersion((uint32)atoi(getenv("HCP65_IDE_DEBUG_VERSION"))) != 0;
	}
	return mcClient.Hello() != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Ends debugging.  An emulator Start ran is quit (and ended if it doesn't
// go); one attached to is detached from and runs on.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::Stop(void)
{
	CArrayChars	aszLines;
	int64		iStart;

	EndProfile();
	if (mbClient)
	{
		if (mbLaunched)
		{
			mcClient.Quit();
		}
		else
		{
			mcClient.Detach();
		}
	}

	if (mbLaunched && mcProcess.IsRunning())
	{
		aszLines.Init();
		iStart = GetDebugTickCount();
		while (mcProcess.Poll(&aszLines) && (GetDebugTickCount() - iStart < IDE_DEBUG_QUIT_WAIT))
		{
			ThreadSleep(10);
		}
		aszLines.Kill();
		mcProcess.Terminate();
	}
	End("Not debugging.");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::End(const char* szStatus)
{
	if (mbClient)
	{
		mcClient.Kill();
		mbClient = false;
	}
	mcShared.Kill();
	mcShared.Init();
	mcNetwork.Kill();
	mcNetwork.Init();
	mbLaunched = false;
	mbStarting = false;
	if (mpcBreakpoints)
	{
		mpcBreakpoints->ClearDataBreakpoints();
	}
	mszStatus.Set(szStatus);
}


//////////////////////////////////////////////////////////////////////////
//
// After a step into from a source line, stopped at uiAddress: stepping
// goes on, as Visual Studio's F11 does, until it is on a new line.  Code
// with no line just before a line (a function's entry code) is stepped
// over to the line; a function with no lines (a runtime routine) is
// stepped out of; back in the line it stepped from (a call it went over
// returned into it), the rest of the line is stepped.  True if it is
// stepping on.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::StepOnInto(uint32 uiAddress)
{
	SDebugRange	sRange;
	CChars		szFile;
	uint32		uiLine;
	uint32		uiNext;
	size		ui;
	bool		bLine;
	bool		bSameLine;

	if (!mbIntoLine)
	{
		return false;
	}
	mbIntoLine = false;
	muiAutoSteps++;
	if ((mcClient.GetStopReason() != DS_Step) || (muiAutoSteps > IDE_DEBUG_AUTO_STEPS))
	{
		return false;
	}

	szFile.Init();
	bLine = FindSourceLine(uiAddress, &szFile, &uiLine);
	bSameLine = bLine && (uiLine == muiStepLine) && szFile.EqualsIgnoreCase(mszStepFile.Text());
	szFile.Kill();
	if (bSameLine)
	{
		mszStatus.Set("Stepping the rest of the line.");
		return StepLineRanges(false);
	}
	if (bLine)
	{
		return false;
	}

	for (ui = 0; ui < mcLineTables.NumTables(); ui++)
	{
		if ((GetTableRank(ui) < IDE_TABLE_RANK_NONE) && mcLineTables.GetDebugInfo(ui)->GetLines()->FindNextLine(uiAddress, &uiNext) && (uiNext - uiAddress <= IDE_DEBUG_ENTRY_CODE))
		{
			sRange.uiStart = uiAddress;
			sRange.uiEnd = uiNext;
			mszStatus.Set("Stepping into the function's first line.");
			mbIntoLine = mcClient.StepRange(&sRange, 1, true, muiChosenProcessor) != 0;
			return mbIntoLine;
		}
	}
	mszStatus.Set("Stepping over a function with no source lines.");
	mbIntoLine = mcClient.StepOut(muiChosenProcessor) != 0;
	return mbIntoLine;
}


//////////////////////////////////////////////////////////////////////////
//
// The emulator's answers say when it has done what was asked: nothing more
// is asked of it until then.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::CanMove(void)
{
	return mbClient && !mcClient.IsBusy() && (mcClient.GetState() != DCS_Connecting) && (mcClient.GetState() != DCS_Closed);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::Continue(void)
{
	if (!CanMove() || !mcClient.IsStopped())
	{
		return false;
	}
	mszStatus.Set("Running.");
	return mcClient.Continue() != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Break All: the emulator stops where it is, even part way through a step.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::Break(void)
{
	if (!mbClient || !mcClient.IsRunning())
	{
		return false;
	}
	return mcClient.Pause() != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// One instruction.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::StepInto(void)
{
	if (!CanMove() || !mcClient.IsStopped())
	{
		return false;
	}
	return mcClient.Step(1, muiChosenProcessor) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// One instruction, or the whole of a call (the emulator decides which).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::StepOver(void)
{
	if (!CanMove() || !mcClient.IsStopped())
	{
		return false;
	}
	return mcClient.StepOver(muiChosenProcessor) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The rest of the source line it is stopped on (DM_StepRange over the
// line's code in every place it is): stepping over the calls in it with
// bOver, into the first one otherwise, as Visual Studio's F10 and F11.
// Stepping in, a function with no lines is stepped over (StepOnInto).
// Stopped where no line table has a line, one instruction is stepped.
// Stopped at a call that was inlined (FindAtCall), into it runs nothing
// (the windows show it entered) and over it steps over its code.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::StepLine(bool bOver)
{
	CArrayUint32	auiRanges;
	bool			bResult;
	int32			iInner;

	if (!CanMove() || !mcClient.IsStopped())
	{
		return false;
	}
	muiAutoSteps = 0;
	mbLineStep = true;
	muiStepFrom = GetProgramAddress();
	if (miAtCall >= 0)
	{
		if (!bOver)
		{
			//Into the inlined call: nothing runs, the inline just inside it (if it starts here too) is the next shown.
			for (iInner = mpcAtCallRecords->FindInline(mpsAtCallFunction, muiStepFrom); (iInner >= 0) && (mpcAtCallRecords->GetInline(mpsAtCallFunction, (size)iInner)->iParent != miAtCall); iInner = mpcAtCallRecords->GetInline(mpsAtCallFunction, (size)iInner)->iParent)
			{
			}
			miAtCall = iInner;
			mbLineStep = false;
			muiViews++;
			return true;
		}

		//Over the inlined call.
		auiRanges.Init();
		AddInlineSpans(mpcAtCallRecords, mpsAtCallFunction, miAtCall, &auiRanges);
		bResult = StepRanges(&auiRanges, true);
		auiRanges.Kill();
		return bResult;
	}
	if (!FindSourceLine(muiStepFrom, &mszStepFile, &muiStepLine))
	{
		return bOver ? StepOver() : StepInto();
	}
	return StepLineRanges(bOver);
}


//////////////////////////////////////////////////////////////////////////
//
// DM_StepRange over the code of the line the program address is on, in
// the table its stop shows; with bOver, and over the code of the calls
// inlined at it (AddInlinedCalls).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::StepLineRanges(bool bOver)
{
	CArrayUint32	auiRanges;
	size			uiTable;
	bool			bResult;

	//The table a stop there shows (FindLineTable): programs share addresses, as a coprocessor's and its host's do.
	auiRanges.Init();
	if (FindLineTable(GetProgramAddress(), &uiTable))
	{
		mcLineTables.GetDebugInfo(uiTable)->GetLines()->FindLineRanges(GetProgramAddress(), &auiRanges);
	}
	if (bOver && (auiRanges.NumElements() > 0))
	{
		AddInlinedCalls(GetProgramAddress(), &auiRanges);
	}
	bResult = StepRanges(&auiRanges, bOver);
	mbIntoLine = bResult && !bOver;
	auiRanges.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// DM_StepRange over pauiRanges (each a start and an end), over calls with
// bOver; with none (or too many to send) one step.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::StepRanges(CArrayUint32* pauiRanges, bool bOver)
{
	SDebugRange*	asRanges;
	size			ui;
	size			uiRanges;
	bool			bResult;

	uiRanges = pauiRanges->NumElements() / 2;
	if ((uiRanges == 0) || (uiRanges > DEBUG_MAX_LIST))
	{
		return bOver ? StepOver() : StepInto();
	}
	asRanges = (SDebugRange*)malloc(uiRanges * sizeof(SDebugRange));
	for (ui = 0; ui < uiRanges; ui++)
	{
		asRanges[ui].uiStart = pauiRanges->GetValue(ui * 2);
		asRanges[ui].uiEnd = pauiRanges->GetValue(ui * 2 + 1);
	}
	bResult = mcClient.StepRange(asRanges, uiRanges, bOver, muiChosenProcessor) != 0;
	free(asRanges);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Until the function it is in returns; in an inlined call's code, until
// it leaves it (DM_StepRange over its spans, its calls stepped over).
// Shown at an inlined call (FindAtCall), out of what the call is in.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::StepOut(void)
{
	CAsmDebugRecords*		pcRecords;
	SAsmDebugFunction*		psFunction;
	CArrayUint32			auiRanges;
	int32					iInline;
	bool					bResult;

	if (!CanMove() || !mcClient.IsStopped())
	{
		return false;
	}
	mbLineStep = false;
	if (!FindInlineAt(GetProgramAddress(), &pcRecords, &psFunction, &iInline))
	{
		return mcClient.StepOut(muiChosenProcessor) != 0;
	}
	if (miAtCall >= 0)
	{
		//Shown at the call: out of what the call is in.
		iInline = pcRecords->GetInline(psFunction, (size)miAtCall)->iParent;
	}
	if (iInline < 0)
	{
		return mcClient.StepOut(muiChosenProcessor) != 0;
	}

	auiRanges.Init();
	AddInlineSpans(pcRecords, psFunction, iInline, &auiRanges);
	bResult = StepRanges(&auiRanges, true);
	auiRanges.Kill();
	return bResult;
}

//////////////////////////////////////////////////////////////////////////
//
// A StepLine that stopped at the first instruction of an inlined call's
// code, from outside it, is at the call: none of
// the call is run yet.  The outermost such inline (miAtCall), with any
// inside it that start there too, isn't shown; the windows and the editor
// show the call.  Any other stop shows where it is.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::FindAtCall(uint32 uiAddress)
{
	CAsmDebugRecords*		pcRecords;
	SAsmDebugFunction*		psFunction;
	SAsmDebugInline*		psInline;
	int32					iInline;
	bool					bLineStep;

	bLineStep = mbLineStep && (mcClient.GetStopReason() == DS_Step);
	mbLineStep = false;
	if (miAtCall >= 0)
	{
		muiViews++;
	}
	miAtCall = -1;
	if (!bLineStep || !FindInlineAt(uiAddress, &pcRecords, &psFunction, &iInline))
	{
		return;
	}
	for (; iInline >= 0; iInline = psInline->iParent)
	{
		psInline = pcRecords->GetInline(psFunction, (size)iInline);
		if ((psInline->uiNumSpans == 0) || (pcRecords->GetSpan(psInline, 0)->uiFrom != uiAddress) || IsInInline(psFunction, muiStepFrom, iInline))
		{
			break;
		}
		mpcAtCallRecords = pcRecords;
		mpsAtCallFunction = psFunction;
		miAtCall = iInline;
	}
	if (miAtCall >= 0)
	{
		muiViews++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether code at uiAddress is in psFunction's inline iInline (or one
// inside it).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::IsInInline(SAsmDebugFunction* psFunction, uint32 uiAddress, int32 iInline)
{
	CAsmDebugRecords*		pcRecords;
	SAsmDebugFunction*		psAt;
	int32					iAt;

	if (!FindInlineAt(uiAddress, &pcRecords, &psAt, &iAt) || (psAt != psFunction))
	{
		return false;
	}
	for (; iAt >= 0; iAt = pcRecords->GetInline(psAt, (size)iAt)->iParent)
	{
		if (iAt == iInline)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The source line the program is shown stopped at: where it is, or, at
// an inlined call (FindAtCall), the call.  False if it has none.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::GetStoppedLine(CChars* pszFile, uint32* puiLine)
{
	SAsmDebugInline*	psInline;

	if (miAtCall >= 0)
	{
		psInline = mpcAtCallRecords->GetInline(mpsAtCallFunction, (size)miAtCall);
		pszFile->Set(psInline->szFile);
		*puiLine = psInline->uiLine;
		return true;
	}
	return FindSourceLine(GetProgramAddress(), pszFile, puiLine);
}


//////////////////////////////////////////////////////////////////////////
//
// The inline of psFunction (the innermost call's) the windows show as at
// its call, -1 for none.
//
//////////////////////////////////////////////////////////////////////////
int32 CIDEDebugger::GetAtCall(SAsmDebugFunction* psFunction)
{
	return ((miAtCall >= 0) && (psFunction == mpsAtCallFunction)) ? miAtCall : -1;
}


size CIDEDebugger::NumViews(void) const { return muiViews; }


//////////////////////////////////////////////////////////////////////////
//
// The function of the closest loaded program's records (GetTableRank)
// that uiAddress is in, and
// the innermost of its inlined calls the code there is of (-1 for none).
// False if no records have it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::FindInlineAt(uint32 uiAddress, CAsmDebugRecords** ppcRecords, SAsmDebugFunction** ppsFunction, int32* piInline)
{
	size	ui;
	size	uiRank;

	//Closest first, as FindLineTable: programs share addresses, as a coprocessor's and its host's do.
	for (uiRank = 0; uiRank < IDE_TABLE_RANK_NONE; uiRank++)
	{
		for (ui = 0; ui < mcLineTables.NumTables(); ui++)
		{
			if (GetTableRank(ui) != uiRank)
			{
				continue;
			}
			*ppcRecords = mcLineTables.GetDebugInfo(ui)->GetRecords();
			*ppsFunction = (*ppcRecords)->FindFunction(uiAddress);
			if (*ppsFunction)
			{
				*piInline = (*ppcRecords)->FindInline(*ppsFunction, uiAddress);
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The spans of psFunction's inline iInline appended to pauiRanges, each
// its start and end.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::AddInlineSpans(CAsmDebugRecords* pcRecords, SAsmDebugFunction* psFunction, int32 iInline, CArrayUint32* pauiRanges)
{
	SAsmDebugInline*	psInline;
	SAsmDebugSpan*		psSpan;
	size				ui;

	psInline = pcRecords->GetInline(psFunction, (size)iInline);
	for (ui = 0; psInline && (ui < psInline->uiNumSpans); ui++)
	{
		psSpan = pcRecords->GetSpan(psInline, ui);
		pauiRanges->Add(psSpan->uiFrom);
		pauiRanges->Add(psSpan->uiTo);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Stepping over the line being stepped (mszStepFile, muiStepLine) at
// uiAddress steps over the calls inlined at it too: the spans of the
// inlines directly in the code there whose call is that line.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::AddInlinedCalls(uint32 uiAddress, CArrayUint32* pauiRanges)
{
	CAsmDebugRecords*		pcRecords;
	SAsmDebugFunction*		psFunction;
	SAsmDebugInline*		psInline;
	size					ui;
	int32					iInline;

	if (!FindInlineAt(uiAddress, &pcRecords, &psFunction, &iInline))
	{
		return;
	}
	for (ui = 0; ui < psFunction->uiNumInlines; ui++)
	{
		psInline = pcRecords->GetInline(psFunction, ui);
		if ((psInline->iParent == iInline) && (psInline->uiLine == muiStepLine) && psInline->szFile.EqualsIgnoreCase(mszStepFile.Text()))
		{
			AddInlineSpans(pcRecords, psFunction, (int32)ui, pauiRanges);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The HCP65 is reset, then runs again (or stops at its first instruction
// if debugging started by stepping into it, or was attached).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::Restart(void)
{
	if (!CanMove())
	{
		return false;
	}
	return mcClient.Reset(!mbBreakAtStart) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The emulator takes data breakpoints (the client's CanWatch: in the IDE
// a watch is a Watch window's expression).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::CanBreakOnData(void)
{
	return mbClient && mcClient.CanWatch();
}


//////////////////////////////////////////////////////////////////////////
//
// Whose memory a value in eSpace is at the stop: user mode's is the
// process the stop names; kernel mode's (and a target with one memory) is
// every process's.
//
//////////////////////////////////////////////////////////////////////////
uint32 CIDEDebugger::GetSpaceProcess(EAsmStackSpace eSpace)
{
	if ((eSpace == ASS_User) && (GetStackSpace(ASS_User) != GetStackSpace(ASS_Kernel)))
	{
		return GetChosenUserProcess();
	}
	return DEBUG_PROCESS_ANY;
}


//////////////////////////////////////////////////////////////////////////
//
// A breakpoint at uiAddress in uiSpace and uiProcess, unless one is
// already there: then it is enabled if this one is.
//
//////////////////////////////////////////////////////////////////////////
static void IDEAddBreakpointOnce(CArrayTemplate<SDebugBreakpoint>* pasBreakpoints, uint32 uiAddress, bool bEnabled, uint32 uiSpace, uint32 uiProcess)
{
	SDebugBreakpoint*	psBreakpoint;
	size				k;

	for (k = 0; k < pasBreakpoints->NumElements(); k++)
	{
		psBreakpoint = pasBreakpoints->Get(k);
		if ((psBreakpoint->uiAddress == uiAddress) && (psBreakpoint->uiSpace == uiSpace) && (psBreakpoint->uiProcess == uiProcess))
		{
			if (bEnabled)
			{
				psBreakpoint->uiEnabled = true;
			}
			return;
		}
	}
	pasBreakpoints->Add()->Init(uiAddress, bEnabled, uiSpace, uiProcess);
}


//////////////////////////////////////////////////////////////////////////
//
// Every breakpoint, where it is now: the own program's in its process,
// each source breakpoint's places in their tables' spaces (a coprocessor
// program's in every coprocessor running it), and the data breakpoints.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::SendBreakpoints(void)
{
	CArrayTemplate<SDebugBreakpoint>	asBreakpoints;
	SIDESourceBreakpoint*				psSource;
	SIDELineTableTarget*				psTarget;
	SIDEDataBreakpoint*					psData;
	size								i;
	size								j;
	size								k;
	uint32								uiSpace;
	uint32								uiProcess;
	uint32								uiOwnProcess;
	bool								bOwnRunning;

	if ((mpcBreakpoints == NULL) || (mpcProfile != NULL))
	{
		return;
	}

	//The own program's breakpoints are its process's, and wait while it isn't running.
	bOwnRunning = GetOwnProcess(&uiOwnProcess);
	asBreakpoints.Init();
	for (i = 0; bOwnRunning && (i < mpcBreakpoints->NumBreakpoints()); i++)
	{
		asBreakpoints.Add()->Init(mpcBreakpoints->GetBreakpoint(i)->uiAddress, mpcBreakpoints->GetBreakpoint(i)->bEnabled, muiBreakpointSpace, uiOwnProcess);
	}

	//Each place a source breakpoint's line starts, once.
	for (i = 0; i < mpcBreakpoints->NumSourceBreakpoints(); i++)
	{
		psSource = mpcBreakpoints->GetSourceBreakpoint(i);
		for (j = 0; j < psSource->auiAddresses.NumElements(); j++)
		{
			psTarget = mcLineTables.GetTarget(psSource->auiTables.GetValue(j));
			if (!psTarget->szCoprocessor.Empty())
			{
				//A coprocessor program's, in every coprocessor running it.
				for (k = 1; mbClient && (k < mcClient.NumProcessors()); k++)
				{
					if (RunsProgram(k, psTarget->szCoprocessor.Text()))
					{
						IDEAddBreakpointOnce(&asBreakpoints, psSource->auiAddresses.GetValue(j), psSource->bEnabled, mcClient.GetProcessorSpace(k), DEBUG_PROCESS_ANY);
					}
				}
			}
			else if (GetTableTarget(psSource->auiTables.GetValue(j), bOwnRunning, uiOwnProcess, &uiSpace, &uiProcess))
			{
				IDEAddBreakpointOnce(&asBreakpoints, psSource->auiAddresses.GetValue(j), psSource->bEnabled, uiSpace, uiProcess);
			}
		}
	}
	for (i = 0; i < mpcBreakpoints->NumDataBreakpoints(); i++)
	{
		psData = mpcBreakpoints->GetDataBreakpoint(i);
		if (!psData->bEnabled)
		{
			continue;
		}
		asBreakpoints.Add()->Init(psData->uiAddress, true, psData->uiSpace, psData->uiProcess, psData->bReads ? DBK_ReadWrite : DBK_Write, psData->uiBytes);
	}
	mcClient.SetBreakpoints(asBreakpoints.GetData(), asBreakpoints.NumElements());
	asBreakpoints.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The emulator, if one is connected, is given all the breakpoints again.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::BreakpointsChanged(void)
{
	if (mbClient && (mcClient.GetState() != DCS_Connecting))
	{
		SendBreakpoints();
		ReadDataValues(false);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// While stopped, the data breakpoints whose values aren't known are read
// from the emulator, so their first stops say what they changed from
// (the user, 2026-12-10).  Those not read yet are asked for; bWait waits
// for them, as before the run goes on (a value read after it would be
// dropped: CDebugClient::ForgetMemory).  The rest are filled when they
// come (Tick).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::ReadDataValues(bool bWait)
{
	size	uiReplies;
	int64	iStart;

	if (!mbClient || !mpcBreakpoints || !mcClient.IsStopped() || FillDataValues())
	{
		return;
	}
	uiReplies = mcClient.NumMemoryReplies();
	if ((mcClient.FetchMemory() == 0) || !bWait)
	{
		return;
	}
	iStart = GetDebugTickCount();
	while ((mcClient.NumMemoryReplies() == uiReplies) && (mcClient.GetState() != DCS_Closed) && (GetDebugTickCount() - iStart < IDE_DEBUG_QUIT_WAIT))
	{
		mcClient.Poll(10);
	}
	FillDataValues();
}


//////////////////////////////////////////////////////////////////////////
//
// Each data breakpoint whose value isn't known, read from what the
// emulator has sent since it stopped, if it is there: in its space, and
// in its process if that is the one user mode's memory is.  Those not
// there are wanted (CDebugClient::FetchMemory asks for them).  True if
// none is left to read.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::FillDataValues(void)
{
	SIDEDataBreakpoint*	psData;
	size				i;
	bool				bAll;

	bAll = true;
	for (i = 0; i < mpcBreakpoints->NumDataBreakpoints(); i++)
	{
		psData = mpcBreakpoints->GetDataBreakpoint(i);
		if (psData->bKnown || ((psData->uiProcess != DEBUG_PROCESS_ANY) && !IsStopUserProcess(psData->uiProcess)))
		{
			continue;
		}
		if (mcClient.ReadMemory(psData->uiSpace, psData->uiAddress, psData->auiLast, psData->uiBytes))
		{
			psData->bKnown = true;
		}
		else
		{
			bAll = false;
		}
	}
	return bAll;
}


//////////////////////////////////////////////////////////////////////////
//
// The line tables the source breakpoints are bound with go; they aren't
// bound until a table is added.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::ClearLineTables(void)
{
	mcLineTables.Clear();
	BindSourceBreakpoints();
}


//////////////////////////////////////////////////////////////////////////
//
// The line table a build wrote beside szProgram (<program>.debug) binds
// the source breakpoints too.  bOwnSpace: it is the configuration's own
// program, whose breakpoints are in the breakpoint space; otherwise
// (what is loaded with it, a kernal) they are in every space.  False if
// there is no such table or there are too many.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::AddLineTable(const char* szProgram, bool bOwnSpace)
{
	if (!mcLineTables.Add(szProgram, bOwnSpace))
	{
		return false;
	}
	BindSourceBreakpoints();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The line table of another program than the configuration's own (one of
// the workspace's other solutions'), which the kernal runs as the process
// szProcess ("\\modplay.exe"): its source breakpoints are in the space
// szSpace ("User"; every space if empty or the emulator hasn't it) and
// stop only in its process, waiting while it isn't running.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::AddProcessLineTable(const char* szProgram, const char* szSpace, const char* szProcess)
{
	if (!mcLineTables.AddProcess(szProgram, szSpace, szProcess))
	{
		return false;
	}
	BindSourceBreakpoints();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The line table of a module (a driver one of the workspace's solutions
// builds, or the configuration's own) that the kernal loads from its file
// szModule ("\\OS\\Drivers\\UART.DRV"): its addresses are from the
// module's start.  Its source breakpoints are in the space szSpace
// ("Kernel"; every space if empty or the emulator hasn't it), in every
// process, and wait until the module is loaded, where they are bound.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::AddModuleLineTable(const char* szProgram, const char* szSpace, const char* szModule)
{
	if (!mcLineTables.AddModule(szProgram, szSpace, szModule))
	{
		return false;
	}
	MoveModuleTables();
	BindSourceBreakpoints();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A coprocessor program's line table (szProgram, the .cop built), bound
// in the space of every coprocessor running szCardPath, its file on the
// card, as the emulator tells (DM_ProcessorProgram).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::AddCoprocessorLineTable(const char* szProgram, const char* szCardPath)
{
	if (!mcLineTables.AddCoprocessor(szProgram, szCardPath))
	{
		return false;
	}
	FindCoprocessorTables();
	BindSourceBreakpoints();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Processor uiProcessor (a coprocessor) runs the program whose file on
// the card is szCardPath (FAT's names: case doesn't count); never "".
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::RunsProgram(size uiProcessor, const char* szCardPath)
{
	return mbClient && (szCardPath[0] != '\0') && (StringInsensitiveCompare(mcClient.GetProgram(uiProcessor), szCardPath) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The processor the debugger's windows show: the one that stopped, until
// another is chosen (the Processors window).
//
//////////////////////////////////////////////////////////////////////////
uint32 CIDEDebugger::GetChosenProcessor(void)
{
	return mbClient ? muiChosenProcessor : DEBUG_PROCESSOR_MAIN;
}


size CIDEDebugger::NumProcessors(void)
{
	return mbClient ? mcClient.NumProcessors() : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Processor uiProcessor chosen while stopped: the windows show it (its
// registers are asked for, and its instructions once they come), and steps
// step it.  False if there is no such processor or it isn't stopped.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::ChooseProcessor(uint32 uiProcessor)
{
	if (!IsStopped() || (uiProcessor >= mcClient.NumProcessors()) || (mcClient.ReadRegisters(uiProcessor) == 0))
	{
		return false;
	}
	muiChosenProcessor = uiProcessor;
	muiChosenThread = DEBUG_THREAD_ANY;
	mbChoosing = true;
	muiViews++;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Stopped with a coprocessor chosen that runs no program ("(idle)" in
// Processors: reset, closed, or never given one), which can't be stepped
// (its steps are greyed).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::IsChosenIdle(void)
{
	return IsStopped() && IsCoprocessor(muiChosenProcessor) && (mcClient.GetProgram(muiChosenProcessor)[0] == '\0');
}


//////////////////////////////////////////////////////////////////////////
//
// The stopped program's threads, as the emulator gave them at the stop (0
// until they come, and for an emulator without threads).
//
//////////////////////////////////////////////////////////////////////////
size CIDEDebugger::NumThreads(void)
{
	return (IsStopped() && (muiThreadsAsked != 0) && (mcClient.GetThreadsRequest() == muiThreadsAsked) && !IsCoprocessor(muiChosenProcessor)) ? mcClient.NumThreads() : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether thread uiThread is the one the windows show: the one chosen, or
// with none chosen the one stopped (running).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::IsThreadChosen(size uiThread)
{
	SDebugThread*	psThread;

	if (uiThread >= NumThreads())
	{
		return false;
	}
	psThread = mcClient.GetThread(uiThread);
	return (muiChosenThread == DEBUG_THREAD_ANY) ? (psThread->uiState == DTS_Running) : (psThread->uiThread == muiChosenThread);
}


//////////////////////////////////////////////////////////////////////////
//
// Thread uiThread (its index in Threads) chosen while stopped: the windows
// show its registers, calls and locals.  The one stopped is the
// processor's; another's are as it would have them if it ran now.  The
// steps step the one stopped whichever is chosen.  False if there is no
// such thread.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::ChooseThread(size uiThread)
{
	SDebugThread*	psThread;

	if (uiThread >= NumThreads())
	{
		return false;
	}
	psThread = mcClient.GetThread(uiThread);
	muiChosenThread = (psThread->uiState == DTS_Running) ? DEBUG_THREAD_ANY : psThread->uiThread;
	muiViews++;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The thread chosen that isn't the one stopped, NULL for that one.
//
//////////////////////////////////////////////////////////////////////////
SDebugThread* CIDEDebugger::GetChosenThread(void)
{
	if ((muiChosenThread == DEBUG_THREAD_ANY) || !IsStopped())
	{
		return NULL;
	}
	return mcClient.FindThread(muiChosenThread);
}


//////////////////////////////////////////////////////////////////////////
//
// A thread as Threads shows it: its ID, what it does and where, as Call
// Stack writes the place: "$F3 Waiting: threads.exe!Sleeper Line 31".
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::AppendThread(size uiThread, CChars* pszDest)
{
	static const char*	aszStates[] = { "Running", "Ready", "Waiting", "Ended" };
	SDebugThread*		psThread;
	uint32				uiChosen;

	if (uiThread >= NumThreads())
	{
		return;
	}
	psThread = mcClient.GetThread(uiThread);
	pszDest->Append('$')->AppendHex(psThread->uiThread, 2)->Append(' ');
	pszDest->Append((psThread->uiState < 4) ? aszStates[psThread->uiState] : "?")->Append(": ");
	uiChosen = muiChosenThread;
	muiChosenThread = (psThread->uiState == DTS_Running) ? DEBUG_THREAD_ANY : psThread->uiThread;
	AppendAt((psThread->uiState == DTS_Running) ? GetProgramAddress() : psThread->uiAddress, pszDest);
	muiChosenThread = uiChosen;
}


//////////////////////////////////////////////////////////////////////////
//
// A processor as the Processors window shows it: its title, the program
// a coprocessor runs (or "(idle)"), and where it is stopped, its program
// and function and line as Call Stack writes them where it has them:
// "Coprocessor 0: \\squares.cop, squares.cop!main Line 25".
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::AppendProcessor(size uiProcessor, CChars* pszDest)
{
	uint32	uiChosen;
	uint32	uiThread;

	pszDest->Append(mcClient.GetProcessorTitle(uiProcessor))->Append(": ");
	if (IsCoprocessor(uiProcessor))
	{
		if (mcClient.GetProgram(uiProcessor)[0] == '\0')
		{
			pszDest->Append("(idle)");
			return;
		}
		pszDest->Append(mcClient.GetProgram(uiProcessor))->Append(", ");
	}
	if (!IsStopped())
	{
		pszDest->Append("running");
		return;
	}
	uiChosen = muiChosenProcessor;
	uiThread = muiChosenThread;
	muiChosenProcessor = (uint32)uiProcessor;
	muiChosenThread = DEBUG_THREAD_ANY;
	AppendAt(mcClient.GetProcessorStopAddress(uiProcessor), pszDest);
	muiChosenProcessor = uiChosen;
	muiChosenThread = uiThread;
}


//////////////////////////////////////////////////////////////////////////
//
// Where uiAddress is, as Call Stack writes it where the chosen processor's
// tables have it ("squares.cop!main Line 25"), else the address.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::AppendAt(uint32 uiAddress, CChars* pszDest)
{
	SAsmLineEntry*		psLine;
	SAsmDebugFunction*	psFunction;
	size				uiTable;

	psLine = FindLineTable(uiAddress, &uiTable);
	if (!psLine)
	{
		mcClient.AppendAddress(pszDest, uiAddress);
		return;
	}
	pszDest->Append(mcLineTables.GetTarget(uiTable)->szProgram.Text())->Append('!');
	psFunction = mcLineTables.GetDebugInfo(uiTable)->GetRecords()->FindFunction(uiAddress);
	if (psFunction)
	{
		pszDest->Append(psFunction->szName.Text());
	}
	else
	{
		mcClient.AppendAddress(pszDest, uiAddress);
	}
	pszDest->Append(" Line ")->Append((int32)psLine->uiLine);
}


//////////////////////////////////////////////////////////////////////////
//
// Each coprocessor program's table loaded while a coprocessor runs it,
// unloaded while none does.  The source breakpoints are bound again (and
// sent) if one changed; if none did they are sent again all the same, as
// another coprocessor may now run a program one already ran, and needs
// its breakpoints in its space too (SendBreakpoints).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::FindCoprocessorTables(void)
{
	SIDELineTableTarget*	psTarget;
	size					ui;
	size					uiProcessor;
	bool					bRunning;
	bool					bChanged;
	bool					bAny;

	bChanged = false;
	bAny = false;
	for (ui = 0; ui < mcLineTables.NumTables(); ui++)
	{
		psTarget = mcLineTables.GetTarget(ui);
		if (psTarget->szCoprocessor.Empty())
		{
			continue;
		}
		bAny = true;
		bRunning = false;
		for (uiProcessor = 1; mbClient && (uiProcessor < mcClient.NumProcessors()); uiProcessor++)
		{
			bRunning = bRunning || RunsProgram(uiProcessor, psTarget->szCoprocessor.Text());
		}
		if (bRunning != psTarget->bModuleLoaded)
		{
			psTarget->bModuleLoaded = bRunning;
			bChanged = true;
		}
	}
	if (bChanged)
	{
		BindSourceBreakpoints();
	}
	else if (bAny && mbClient && (mcClient.GetState() != DCS_Connecting))
	{
		SendBreakpoints();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The space and process a line table's breakpoints are given in.  False
// while its program isn't running: they wait.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::GetTableTarget(size uiTable, bool bOwnRunning, uint32 uiOwnProcess, uint32* puiSpace, uint32* puiProcess)
{
	SIDELineTableTarget*	psTarget;
	size					ui;

	psTarget = mcLineTables.GetTarget(uiTable);
	if (psTarget->bOwn)
	{
		*puiSpace = muiBreakpointSpace;
		*puiProcess = uiOwnProcess;
		return bOwnRunning;
	}
	if (!psTarget->szCoprocessor.Empty())
	{
		//The chosen processor's space if it runs the program, else the first running it's.
		*puiProcess = DEBUG_PROCESS_ANY;
		*puiSpace = DEBUG_SPACE_ANY;
		for (ui = 1; mbClient && (ui < mcClient.NumProcessors()); ui++)
		{
			if (RunsProgram(ui, psTarget->szCoprocessor.Text()) && ((*puiSpace == DEBUG_SPACE_ANY) || (ui == muiChosenProcessor)))
			{
				*puiSpace = mcClient.GetProcessorSpace(ui);
			}
		}
		return *puiSpace != DEBUG_SPACE_ANY;
	}

	*puiSpace = DEBUG_SPACE_ANY;
	*puiProcess = DEBUG_PROCESS_ANY;
	if (psTarget->szSpace.Empty() || !mcClient.FindBreakpointSpace(psTarget->szSpace.Text(), puiSpace))
	{
		*puiSpace = DEBUG_SPACE_ANY;
	}
	if (!psTarget->szModule.Empty())
	{
		return psTarget->bModuleLoaded;
	}
	if (*puiSpace == DEBUG_SPACE_ANY)
	{
		return true;
	}
	if (psTarget->szProcess.Empty() || !mcClient.HasProcesses())
	{
		return true;
	}
	return mcClient.FindProcess(psTarget->szProcess.Text(), puiProcess);
}


//////////////////////////////////////////////////////////////////////////
//
// Each module's line table moved to where the emulator says the module is
// loaded; one that isn't loaded waits.  The source breakpoints are bound
// again if one moved or went.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::MoveModuleTables(void)
{
	SIDELineTableTarget*	psTarget;
	SDebugModule*			psModule;
	size					ui;
	bool					bChanged;

	bChanged = false;
	for (ui = 0; ui < mcLineTables.NumTables(); ui++)
	{
		psTarget = mcLineTables.GetTarget(ui);
		if (psTarget->szModule.Empty())
		{
			continue;
		}
		psModule = mbClient ? mcClient.FindModule(psTarget->szModule.Text()) : NULL;
		if (psModule)
		{
			if (!psTarget->bModuleLoaded || (psTarget->uiModuleAddress != psModule->uiAddress))
			{
				mcLineTables.GetDebugInfo(ui)->Move((int64)psModule->uiAddress - (int64)psTarget->uiModuleAddress);
				psTarget->uiModuleAddress = psModule->uiAddress;
				psTarget->bModuleLoaded = true;
				bChanged = true;
			}
		}
		else if (psTarget->bModuleLoaded)
		{
			psTarget->bModuleLoaded = false;
			bChanged = true;
		}
	}
	if (bChanged)
	{
		BindSourceBreakpoints();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The source line of the code at uiAddress, from the first line table
// that has one.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::FindSourceLine(uint32 uiAddress, CChars* pszFile, uint32* puiLine)
{
	size				ui;
	SAsmLineEntry*		psLine;

	psLine = FindLineTable(uiAddress, &ui);
	if (!psLine)
	{
		return false;
	}
	pszFile->Set(mcLineTables.GetDebugInfo(ui)->GetLines()->GetFile(psLine->uiFile));
	*puiLine = psLine->uiLine;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The line of the code at uiAddress and the table it is in (*puiTable),
// NULL if none has it.  Programs in different spaces have code at the
// same addresses: the tables of where it stopped (of the chosen
// processor) are looked in, the most particular first.
//
//////////////////////////////////////////////////////////////////////////
SAsmLineEntry* CIDEDebugger::FindLineTable(uint32 uiAddress, size* puiTable)
{
	size				ui;
	size				uiRank;
	SAsmLineEntry*		psLine;

	for (uiRank = 0; uiRank < IDE_TABLE_RANK_NONE; uiRank++)
	{
		for (ui = 0; ui < mcLineTables.NumTables(); ui++)
		{
			if (GetTableRank(ui) != uiRank)
			{
				continue;
			}
			psLine = mcLineTables.GetDebugInfo(ui)->GetLines()->FindLine(uiAddress);
			if (psLine)
			{
				*puiTable = ui;
				return psLine;
			}
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The debug records of the programs running where the emulator stopped,
// each in the memory it runs in, for a stack walk: a kernal's (every
// space's, or kernel mode's) in kernel mode's, and in user mode's those of
// the process whose memory that is now (SDebugStopped::uiUserProcess), as
// a walk from a kernal call goes on into the process that made it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::AddStackRecords(CAsm65StackWalker* pcWalker)
{
	size	ui;
	uint32	uiOwnProcess;
	uint32	uiSpace;
	uint32	uiProcess;
	bool	bOwnRunning;

	bOwnRunning = GetOwnProcess(&uiOwnProcess);
	for (ui = 0; mbClient && (ui < mcLineTables.NumTables()); ui++)
	{
		if (!mcLineTables.IsLoaded(ui) || !GetTableTarget(ui, bOwnRunning, uiOwnProcess, &uiSpace, &uiProcess))
		{
			continue;
		}
		if (IsCoprocessor(muiChosenProcessor) || !mcLineTables.GetTarget(ui)->szCoprocessor.Empty())
		{
			//A coprocessor's walk has the programs it runs only, in its one memory; an MPU's, none of them.
			if (IsCoprocessor(muiChosenProcessor) && RunsProgram(muiChosenProcessor, mcLineTables.GetTarget(ui)->szCoprocessor.Text()))
			{
				pcWalker->AddRecords(mcLineTables.GetDebugInfo(ui)->GetRecords(), ASS_Kernel);
			}
			continue;
		}
		if ((uiSpace == DEBUG_SPACE_ANY) || (uiSpace != ToMainSpace(GetStackSpace(ASS_User))))
		{
			pcWalker->AddRecords(mcLineTables.GetDebugInfo(ui)->GetRecords(), ASS_Kernel);
		}
		else if ((uiProcess == DEBUG_PROCESS_ANY) || (GetChosenUserProcess() == DEBUG_PROCESS_ANY) || (uiProcess == GetChosenUserProcess()))
		{
			pcWalker->AddRecords(mcLineTables.GetDebugInfo(ui)->GetRecords(), ASS_User);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The processor's registers at the stop for a stack walk, matched by name
// to the ones its debug records name (GetRegisterName), with the
// program address and the memory it was running in.  False if it isn't
// stopped, or is a processor with no debug records.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::GetStackRegisters(SAsmStackRegisters* psRegisters)
{
	const CAsmDebugProcessor*	pcProcessor;
	SDebugThread*				psThread;
	size						ui;
	size						uiClient;
	EAsmStackSpace				eSpace;

	pcProcessor = GetStackProcessor();
	psThread = GetChosenThread();
	if (psThread && pcProcessor)
	{
		//A thread that isn't the one stopped: its registers as it would have them if it ran now, in its program.
		psRegisters->Init(psThread->uiAddress, ASS_User);
		for (ui = 0; ui < pcProcessor->NumRegisters(); ui++)
		{
			for (uiClient = 0; (uiClient < mcClient.NumRegisters()) && (uiClient < DEBUG_THREAD_REGISTERS); uiClient++)
			{
				if (StringCompare(mcClient.GetRegister(uiClient)->szName, pcProcessor->GetRegisterName(ui)) == 0)
				{
					psRegisters->Set(ui, psThread->auiRegisters[uiClient]);
				}
			}
		}
		return true;
	}
	if (!IsStopped() || !pcProcessor || (mcClient.GetRegistersProcessor() != muiChosenProcessor))
	{
		//Not its registers yet: a processor just chosen waits for them.
		return false;
	}
	eSpace = (!IsCoprocessor(muiChosenProcessor) && (GetChosenSpace() != DEBUG_SPACE_ANY) && (GetChosenSpace() == GetStackSpace(ASS_User))) ? ASS_User : ASS_Kernel;
	psRegisters->Init(GetProgramAddress(), eSpace);
	for (ui = 0; ui < pcProcessor->NumRegisters(); ui++)
	{
		for (uiClient = 0; uiClient < mcClient.NumRegisters(); uiClient++)
		{
			if (StringCompare(mcClient.GetRegister(uiClient)->szName, pcProcessor->GetRegisterName(ui)) == 0)
			{
				psRegisters->Set(ui, mcClient.GetRegisterValue(uiClient));
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Writes a register (the debug records' numbering, as GetStackRegisters
// matches them by name) and asks for the registers again, for the windows
// to show what is read back.  False if the emulator has none of its name.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::WriteStackRegister(size uiRegister, uint64 uiValue)
{
	const CAsmDebugProcessor*	pcProcessor;
	size						uiClient;

	pcProcessor = GetStackProcessor();
	if (!IsStopped() || !pcProcessor || (uiRegister >= pcProcessor->NumRegisters()))
	{
		return false;
	}
	for (uiClient = 0; uiClient < mcClient.NumRegisters(); uiClient++)
	{
		if (StringCompare(mcClient.GetRegister(uiClient)->szName, pcProcessor->GetRegisterName(uiRegister)) == 0)
		{
			return (mcClient.WriteRegister(uiClient, uiValue, muiChosenProcessor) != 0) && (mcClient.ReadRegisters(muiChosenProcessor) != 0);
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The description of the processor the emulator is, as debug records
// know it (NULL for none, or one they don't).
//
//////////////////////////////////////////////////////////////////////////
const CAsmDebugProcessor* CIDEDebugger::GetStackProcessor(void)
{
	return mbClient ? Asm65DebugProcessorNamed(mcClient.GetProcessorName()) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The emulator's space (its index plus one) that is a stack walk's
// kernel or user mode memory: the one named "Kernel" or "User", as the
// HCP65 names them; DEBUG_SPACE_ANY if it hasn't one (a computer without
// a user mode).  A coprocessor chosen has one memory, its space; another
// MPU chosen its own ("MPU1 Kernel", "MPU1 User").
//
//////////////////////////////////////////////////////////////////////////
uint32 CIDEDebugger::GetStackSpace(EAsmStackSpace eSpace)
{
	if (IsCoprocessor(muiChosenProcessor))
	{
		return mcClient.GetProcessorSpace(muiChosenProcessor);
	}
	return FindMPUSpace(muiChosenProcessor, (eSpace == ASS_User) ? IDE_USER_SPACE : IDE_KERNEL_SPACE);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a processor is a coprocessor: one with a space of its own.  The
// main processor and the other MPUs of a Mainboard Full are in every
// space: each runs the kernal and its processes, its spaces named for it
// ("MPU1 Kernel").
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::IsCoprocessor(size uiProcessor)
{
	return mbClient && (uiProcessor != DEBUG_PROCESSOR_MAIN) && (uiProcessor < mcClient.NumProcessors()) && (mcClient.GetProcessorSpace(uiProcessor) != DEBUG_SPACE_ANY);
}


//////////////////////////////////////////////////////////////////////////
//
// The space (index plus one) of MPU uiProcessor named szName ("Kernel",
// "User"): the main processor's by that name, another's by its title and
// that name ("MPU1 User").  DEBUG_SPACE_ANY if there is none.
//
//////////////////////////////////////////////////////////////////////////
uint32 CIDEDebugger::FindMPUSpace(size uiProcessor, const char* szName)
{
	CChars	szSpace;
	uint32	uiSpace;
	bool	bFound;

	if (!mbClient)
	{
		return DEBUG_SPACE_ANY;
	}
	szSpace.Init();
	if ((uiProcessor != DEBUG_PROCESSOR_MAIN) && (uiProcessor < mcClient.NumProcessors()))
	{
		szSpace.Append(mcClient.GetProcessorTitle(uiProcessor))->Append(' ');
	}
	szSpace.Append(szName);
	bFound = mcClient.FindBreakpointSpace(szSpace.Text(), &uiSpace);
	szSpace.Kill();
	return bFound ? uiSpace : DEBUG_SPACE_ANY;
}


//////////////////////////////////////////////////////////////////////////
//
// The main processor's space that is the chosen MPU's uiSpace ("MPU1
// User" is "User"), as the line tables' spaces are the main processor's
// (a program's process, wherever it runs, keeps its breakpoints apart).
// A space of the main processor's, or of no MPU, is itself.
//
//////////////////////////////////////////////////////////////////////////
uint32 CIDEDebugger::ToMainSpace(uint32 uiSpace)
{
	const char*	szTitle;
	const char*	szName;
	size		uiLength;
	uint32		uiMain;

	if (!mbClient || (uiSpace == DEBUG_SPACE_ANY) || (muiChosenProcessor == DEBUG_PROCESSOR_MAIN) || IsCoprocessor(muiChosenProcessor))
	{
		return uiSpace;
	}
	szTitle = mcClient.GetProcessorTitle(muiChosenProcessor);
	szName = mcClient.GetBreakpointSpaceName(uiSpace - 1);
	uiLength = strlen(szTitle);
	if (!szName || (strncmp(szName, szTitle, uiLength) != 0) || (szName[uiLength] != ' ') || !mcClient.FindBreakpointSpace(&szName[uiLength + 1], &uiMain))
	{
		return uiSpace;
	}
	return uiMain;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the chosen MPU stopped: its space and process (the main
// processor's the stop gives; another's, the stop's for each processor),
// and the process whose memory is its user mode's then.
//
//////////////////////////////////////////////////////////////////////////
uint32 CIDEDebugger::GetChosenSpace(void)
{
	if (GetChosenThread())
	{
		return GetStackSpace(ASS_User);
	}
	if (muiChosenProcessor == DEBUG_PROCESSOR_MAIN)
	{
		return mcClient.GetStopSpace();
	}
	return mcClient.GetProcessorStopSpace(muiChosenProcessor);
}


uint32 CIDEDebugger::GetChosenProcess(void)
{
	SDebugThread*	psThread;

	psThread = GetChosenThread();
	if (psThread)
	{
		return psThread->uiProcess;
	}
	if (muiChosenProcessor == DEBUG_PROCESSOR_MAIN)
	{
		return mcClient.GetStopProcess();
	}
	return mcClient.GetProcessorStopProcess(muiChosenProcessor);
}


uint32 CIDEDebugger::GetChosenUserProcess(void)
{
	SDebugThread*	psThread;

	psThread = GetChosenThread();
	if (psThread)
	{
		return psThread->uiProcess;
	}
	if (muiChosenProcessor == DEBUG_PROCESSOR_MAIN)
	{
		return mcClient.GetStopUserProcess();
	}
	return mcClient.GetProcessorStopUserProcess(muiChosenProcessor);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether uiProcess's user mode memory is an MPU's at the stop, so a
// data breakpoint of its can be read.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::IsStopUserProcess(uint32 uiProcess)
{
	size	ui;

	if (uiProcess == mcClient.GetStopUserProcess())
	{
		return true;
	}
	for (ui = 1; ui < mcClient.NumProcessors(); ui++)
	{
		if (!IsCoprocessor(ui) && (uiProcess == mcClient.GetProcessorStopUserProcess(ui)))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The space a data breakpoint at an address goes in: the chosen
// coprocessor's, otherwise
// the run configuration's (GetBreakpointSpace).
//
//////////////////////////////////////////////////////////////////////////
uint32 CIDEDebugger::GetDataBreakpointSpace(void)
{
	if (IsCoprocessor(muiChosenProcessor))
	{
		return mcClient.GetProcessorSpace(muiChosenProcessor);
	}
	if ((muiChosenProcessor != DEBUG_PROCESSOR_MAIN) && !mszBreakpointSpace.Empty())
	{
		return FindMPUSpace(muiChosenProcessor, mszBreakpointSpace.Text());
	}
	return muiBreakpointSpace;
}


//////////////////////////////////////////////////////////////////////////
//
// The space the processor that stopped is in: a coprocessor's own, else
// the main processor's the stop says.
//
//////////////////////////////////////////////////////////////////////////
uint32 CIDEDebugger::GetStopSpace(void)
{
	if (IsCoprocessor(mcClient.GetStopProcessor()))
	{
		return mcClient.GetProcessorSpace(mcClient.GetStopProcessor());
	}
	if (mcClient.GetStopProcessor() != DEBUG_PROCESSOR_MAIN)
	{
		return mcClient.GetProcessorStopSpace(mcClient.GetStopProcessor());
	}
	return mcClient.GetStopSpace();
}


//////////////////////////////////////////////////////////////////////////
//
// The source line a frame of a stack walk is at (the innermost call where
// it stopped; a caller, its call), from its program's line table; a row
// with an inlined call inside it, that inline's call.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::FindFrameLine(SAsmStackFrame* psFrame, CChars* pszFile, uint32* puiLine)
{
	size				uiTable;
	SAsmLineEntry*		psLine;
	SAsmDebugInline*	psCalled;

	psCalled = psFrame->GetCalled();
	if (psCalled)
	{
		pszFile->Set(psCalled->szFile);
		*puiLine = psCalled->uiLine;
		return true;
	}
	uiTable = mcLineTables.FindRecords(psFrame->pcRecords);
	if (uiTable == mcLineTables.NumTables())
	{
		return psFrame->bInnermost && FindSourceLine(psFrame->uiPC, pszFile, puiLine);
	}
	psLine = mcLineTables.GetDebugInfo(uiTable)->GetLines()->FindLine(psFrame->GetLineAddress());
	if (!psLine)
	{
		return false;
	}
	pszFile->Set(mcLineTables.GetDebugInfo(uiTable)->GetLines()->GetFile(psLine->uiFile));
	*puiLine = psLine->uiLine;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// How closely a line table is of where the emulator last stopped (the
// space and process it said): IDE_TABLE_RANK_PROCESS, a program of the
// process it stopped in; IDE_TABLE_RANK_SPACE, of its space;
// IDE_TABLE_RANK_ANY, of every space (a kernal), or when not debugging or
// the emulator doesn't say; IDE_TABLE_RANK_NONE, of another space or
// process (or of a program that isn't running, or a module not loaded).
//
//////////////////////////////////////////////////////////////////////////
size CIDEDebugger::GetTableRank(size uiTable)
{
	uint32	uiStopSpace;
	uint32	uiStopProcess;
	uint32	uiOwnProcess;
	uint32	uiSpace;
	uint32	uiProcess;
	bool	bOwnRunning;
	bool	bRunning;

	if (!mcLineTables.IsLoaded(uiTable))
	{
		return IDE_TABLE_RANK_NONE;
	}
	if (!mbClient || (mcClient.NumStops() == 0))
	{
		return IDE_TABLE_RANK_ANY;
	}
	if (IsCoprocessor(muiChosenProcessor) || !mcLineTables.GetTarget(uiTable)->szCoprocessor.Empty())
	{
		//A coprocessor chosen: the programs it runs only; an MPU: none of the coprocessors'.
		return (IsCoprocessor(muiChosenProcessor) && RunsProgram(muiChosenProcessor, mcLineTables.GetTarget(uiTable)->szCoprocessor.Text())) ? IDE_TABLE_RANK_SPACE : IDE_TABLE_RANK_NONE;
	}
	uiStopSpace = ToMainSpace(GetChosenSpace());
	uiStopProcess = GetChosenProcess();
	bOwnRunning = GetOwnProcess(&uiOwnProcess);
	bRunning = GetTableTarget(uiTable, bOwnRunning, uiOwnProcess, &uiSpace, &uiProcess);
	if ((uiStopSpace == DEBUG_SPACE_ANY) || (uiSpace == DEBUG_SPACE_ANY))
	{
		return IDE_TABLE_RANK_ANY;
	}
	if (uiSpace != uiStopSpace)
	{
		return IDE_TABLE_RANK_NONE;
	}
	if (!bRunning)
	{
		return (uiStopProcess == DEBUG_PROCESS_ANY) ? IDE_TABLE_RANK_SPACE : IDE_TABLE_RANK_NONE;
	}
	if ((uiProcess == DEBUG_PROCESS_ANY) || (uiStopProcess == DEBUG_PROCESS_ANY))
	{
		return IDE_TABLE_RANK_SPACE;
	}
	return (uiProcess == uiStopProcess) ? IDE_TABLE_RANK_PROCESS : IDE_TABLE_RANK_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// The breakpoint's line's code in every line table that has the file:
// each place it starts, or the next line's with code.  The first table
// with the file says which line that is.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::BindSourceBreakpoint(SIDESourceBreakpoint* psBreakpoint)
{
	size	ui;
	size	uiAddresses;
	size	j;
	uint32	uiLine;

	psBreakpoint->auiAddresses.ReInit();
	psBreakpoint->auiTables.ReInit();
	psBreakpoint->uiBoundLine = 0;
	for (ui = 0; ui < mcLineTables.NumTables(); ui++)
	{
		uiAddresses = psBreakpoint->auiAddresses.NumElements();
		uiLine = mcLineTables.GetDebugInfo(ui)->GetLines()->FindLineAddresses(psBreakpoint->szFile.Text(), (psBreakpoint->uiBoundLine != 0) ? psBreakpoint->uiBoundLine : psBreakpoint->uiLine, &psBreakpoint->auiAddresses);
		if ((uiLine != 0) && (psBreakpoint->uiBoundLine != 0) && (uiLine != psBreakpoint->uiBoundLine))
		{
			//Another table moved it to a different line: only the first table's line is the breakpoint's.
			psBreakpoint->auiAddresses.SetUsedElements(uiAddresses);
			continue;
		}
		if (uiLine != 0)
		{
			psBreakpoint->uiBoundLine = uiLine;
		}
		for (j = uiAddresses; j < psBreakpoint->auiAddresses.NumElements(); j++)
		{
			psBreakpoint->auiTables.Add((uint32)ui);
		}
	}
}




//////////////////////////////////////////////////////////////////////////
//
// The emulator's output lines go in paszOutput.  True if anything shown
// changed: the state, a stop, the instructions or the status.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::Poll(CArrayChars* paszOutput)
{
	EIDEDebugState	eOldState;
	size			uiOldDisassemblies;
	uint32			uiProcess;
	bool			bRunning;

	eOldState = GetState();
	uiOldDisassemblies = muiSeenDisassemblies;
	TakeMessages(paszOutput);

	if (mbLaunched)
	{
		bRunning = mcProcess.Poll(paszOutput);
		if (!bRunning)
		{
			End("The emulator exited.");
			return true;
		}
	}

	if (mbStarting)
	{
		//The emulator makes the channel once it has started.
		if (CSharedMemoryChannel::Exists(mszChannel.Text()))
		{
			if (mcShared.Connect(mszChannel.Text()))
			{
				Connect(&mcShared);
			}
			else
			{
				//Made but not finished: tried again next time.
				mcShared.Kill();
				mcShared.Init();
			}
		}
		else if (GetDebugTickCount() - miStartTime > IDE_DEBUG_START_WAIT)
		{
			Stop();
			mszStatus.Set("The emulator didn't make its debug channel.");
			return true;
		}
		return GetState() != eOldState;
	}

	if (!mbClient)
	{
		return GetState() != eOldState;
	}

	mcClient.Poll(0);
	if (mcClient.IsRefused())
	{
		Refused(paszOutput);
		return true;
	}
	if (mcClient.GetState() == DCS_Closed)
	{
		End(mbLaunched ? "The emulator closed the connection." : "Detached: the emulator went.");
		return true;
	}

	if ((eOldState == IDS_Connecting) && (mcClient.GetState() != DCS_Connecting))
	{
		Welcomed();
		if (!mbClient)
		{
			//The wrong processor: it was let go.
			TakeMessages(paszOutput);
			return true;
		}
	}
	else
	{
		TellProcesses(paszOutput);
		TellModules(paszOutput);
		TellPrograms(paszOutput);
		if (mcClient.NumStops() != muiSeenStops)
		{
			if ((mcClient.GetStopReason() == DS_Process) || (mcClient.GetStopReason() == DS_Module) || (mcClient.GetStopReason() == DS_Program))
			{
				//A process started, a module loaded or a coprocessor given a program: it has its breakpoints now (or
				//the own program's process is counted from here), and goes on.
				muiSeenStops = mcClient.NumStops();
				if (mpcProfile && !mbProfileSent && IsOwnProcess() && GetOwnProcess(&uiProcess))
				{
					SendProfile(uiProcess);
				}
				else if (mpcProfile && !mbProfileSent && !mszProfileModule.Empty())
				{
					SendModuleProfile();
				}
				if (mpcProfile && (mcClient.GetStopReason() == DS_Program))
				{
					SendProcessorProfiles();
				}
				Continue();
			}
			else if ((mcClient.GetStopReason() == DS_Reset) && IsProfiledFromStart() && !mbProfileSent)
			{
				//A loaded program's reset (Welcomed): counted from here.
				muiSeenStops = mcClient.NumStops();
				SendProfile(DEBUG_PROCESS_ANY);
				if (mbBreakAtStart)
				{
					Stopped();
				}
				else
				{
					Continue();
				}
			}
			else
			{
				Stopped();
			}
		}
	}
	if (mcClient.IsRunning())
	{
		mszStatus.Set(mcClient.IsStepping() ? "Stepping." : "Running.");
	}

	if (mbChoosing && mcClient.IsStopped() && (mcClient.GetRegistersProcessor() == muiChosenProcessor))
	{
		//The processor chosen's registers have come: its instructions where it is.
		mbChoosing = false;
		if (mcClient.CanDecode())
		{
			mcClient.Disassemble(mcClient.GetRegistersAddress(), IDE_DEBUG_DISASSEMBLY, mcClient.GetRegistersAddress(), muiChosenProcessor);
		}
		muiViews++;
	}
	if (mcClient.NumDisassemblies() != muiSeenDisassemblies)
	{
		muiSeenDisassemblies = mcClient.NumDisassemblies();
	}
	if (mcClient.NumThreadReplies() != muiSeenThreadReplies)
	{
		//The threads have come: Threads shows them.
		muiSeenThreadReplies = mcClient.NumThreadReplies();
		muiViews++;
	}
	if (mbClient && mpcBreakpoints && mcClient.IsStopped() && (mcClient.NumMemoryReplies() != muiSeenDataReplies))
	{
		muiSeenDataReplies = mcClient.NumMemoryReplies();
		FillDataValues();
	}
	if (mcClient.NumErrors() != muiSeenErrors)
	{
		muiSeenErrors = mcClient.NumErrors();
		paszOutput->Add("Debugger: ")->Append(mcClient.GetError());
	}
	if (TakeProfileCounts() || (mpcProfile && mcClient.IsStopped() && (mcClient.GetStopReason() == DS_Stopped)))
	{
		//The program counted has ended (its process, or it stopped the processor): so has the session, its counts
		//asked for if they haven't come (Stop).
		Stop();
		TakeMessages(paszOutput);
		mszStatus.Set("Profiled.");
		return true;
	}

	if (muiViews != muiSeenViews)
	{
		muiSeenViews = muiViews;
		return true;
	}
	return (GetState() != eOldState) || (muiSeenDisassemblies != uiOldDisassemblies);
}


//////////////////////////////////////////////////////////////////////////
//
// The emulator answered the hello with an error: it doesn't speak this
// IDE's version of the protocol (built from other sources), and won't
// answer anything else.  It is ended if the IDE started it (it can't be
// asked to quit), and the Build tab and the status line say why.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::Refused(CArrayChars* paszOutput)
{
	CChars	szStatus;

	szStatus.Init("The emulator refused the debugger: ");
	szStatus.Append(mcClient.GetError());
	szStatus.Append("  The emulator and the IDE must be built from the same sources.");
	paszOutput->Add("Debugger: ")->Append(szStatus);
	if (mbLaunched && mcProcess.IsRunning())
	{
		mcProcess.Terminate();
	}
	End(szStatus.Text());
	szStatus.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each process the emulator has said started or ended since the last
// time, in the Build tab; the own program's breakpoints are given again
// (to its new process, or unbound) when its process starts or ends.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::TellProcesses(CArrayChars* paszOutput)
{
	SDebugProcessEvent*	psEvent;
	CChars*				pszLine;
	bool				bOwn;

	bOwn = false;
	while (muiSeenProcessEvents < mcClient.NumProcessEvents())
	{
		psEvent = mcClient.GetProcessEvent(muiSeenProcessEvents);
		muiSeenProcessEvents++;
		pszLine = paszOutput->Add("Process $");
		pszLine->AppendHex((uint32)psEvent->sProcess.uiProcess, 2)->Append(' ');
		pszLine->Append(psEvent->bStarted ? "started: " : "ended: ")->Append(psEvent->sProcess.szName);
		if (!psEvent->bStarted)
		{
			pszLine->Append(" (exit code ")->Append((int32)psEvent->sProcess.iExitCode)->Append(')');
		}
		pszLine->Append('.');
		bOwn |= !mszOwnProgram.Empty() && (StringInsensitiveCompare(psEvent->sProcess.szName, mszOwnProgram.Text()) == 0);
		bOwn |= mcLineTables.IsProcess(psEvent->sProcess.szName);
	}
	if (bOwn)
	{
		SendBreakpoints();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each module the emulator has said it loaded since the last time, in the
// Build tab, and the modules' line tables moved to where they are.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::TellModules(CArrayChars* paszOutput)
{
	SDebugModule*	psModule;
	CChars*			pszLine;
	size			ui;

	if (muiSeenModuleChanges == mcClient.NumModuleChanges())
	{
		return;
	}
	muiSeenModuleChanges = mcClient.NumModuleChanges();
	for (ui = 0; ui < mcClient.NumModules(); ui++)
	{
		psModule = mcClient.GetModule(ui);
		pszLine = paszOutput->Add("Module ");
		pszLine->Append(psModule->szName)->Append(" at ");
		AppendAddress(pszLine, psModule->uiAddress);
		pszLine->Append(", ")->Append((int32)psModule->uiSize)->Append(" bytes.");
	}
	MoveModuleTables();
}


//////////////////////////////////////////////////////////////////////////
//
// What each coprocessor runs, in the Build tab, when the emulator says it
// changed; the coprocessor programs' tables follow.  Their breakpoints are
// given before the program runs: a program given stops the run
// (DS_Program), going on once they are.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::TellPrograms(CArrayChars* paszOutput)
{
	CChars*	pszLine;
	size	ui;

	if (muiSeenProgramChanges == mcClient.NumProgramChanges())
	{
		return;
	}
	muiSeenProgramChanges = mcClient.NumProgramChanges();
	for (ui = 1; ui < mcClient.NumProcessors(); ui++)
	{
		if (!IsCoprocessor(ui))
		{
			//An MPU runs processes, not a program given.
			continue;
		}
		pszLine = paszOutput->Add(mcClient.GetProcessorTitle(ui));
		if (mcClient.GetProgram(ui)[0] != '\0')
		{
			pszLine->Append(" runs ")->Append(mcClient.GetProgram(ui))->Append('.');
		}
		else
		{
			pszLine->Append(" is idle.");
		}
	}
	FindCoprocessorTables();
	if (mpcProfile)
	{
		//A coprocessor idle (reset or closed) or given another program: what it counted is over.
		EndProcessorProfiles();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The emulator's welcome and state have arrived.  If it is the processor
// wanted it is given the breakpoints, and if it waited for the debugger it
// is continued.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::Welcomed(void)
{
	CChars	sz;
	size	i;
	bool	bLoads;

	if (!mszProcessor.Empty() && !mszProcessor.Equals(mcClient.GetProcessorName()))
	{
		//The wrong emulator for what is being debugged.
		sz.Init("The emulator is a ");
		sz.Append(mcClient.GetProcessorName());
		sz.Append(" but the configuration is built for a ");
		sz.Append(mszProcessor);
		sz.Append('.');
		maszMessages.Add(sz.Text());
		Stop();
		mszStatus.Set(sz.Text());
		sz.Kill();
		return;
	}

	if (mpcProfile && !mcClient.CanProfile())
	{
		sz.Init("The emulator, a ");
		sz.Append(mcClient.GetProcessorName());
		sz.Append(", can't profile.");
		maszMessages.Add(sz.Text());
		Stop();
		mszStatus.Set(sz.Text());
		sz.Kill();
		return;
	}

	maszMessages.Add(mpcProfile ? "Profiling a " : "Debugging a ")->Append(mcClient.GetProcessorName());
	muiBreakpointSpace = DEBUG_SPACE_ANY;
	if (!mszBreakpointSpace.Empty())
	{
		if (mcClient.FindBreakpointSpace(mszBreakpointSpace.Text(), &muiBreakpointSpace))
		{
			maszMessages.Add("Breakpoints are in ")->Append(mcClient.GetBreakpointSpaceName(muiBreakpointSpace - 1))->Append(" mode.");
		}
		else
		{
			muiBreakpointSpace = DEBUG_SPACE_ANY;
			maszMessages.Add("The emulator has no breakpoint space ")->Append(mszBreakpointSpace)->Append(": breakpoints stop in every one.");
		}
	}
	bLoads = mbLaunched && (maszLoads.NumElements() != 0) && !mcClient.IsRunning() && (mcClient.GetStopReason() == DS_Start);
	if (!bLoads)
	{
		//The data breakpoints' values as the run starts from: what their first stops changed them from.
		ReadDataValues(true);
	}
	SendBreakpoints();
	if (bLoads)
	{
		//What is loaded goes in before anything runs, and the reset starts it (or stops at its first instruction).
		muiSeenStops = mcClient.NumStops();
		for (i = 0; i < maszLoads.NumElements(); i++)
		{
			if (!LoadFile(maszLoads.GetText(i), *mauiLoadAddresses.Get(i)))
			{
				Stop();
				return;
			}
		}
		ReadDataValues(true);
		//Profiled, it stops at the reset, where Poll sends the profile and goes on: sent before, the reset would end
		//it, and after a reset that runs, the program could be past its first calls before the profile came.
		if (mcClient.Reset(!mbBreakAtStart && !IsProfiledFromStart()) == 0)
		{
			Stop();
			return;
		}
		mszStatus.Set("Loading.");
		return;
	}
	if (IsProfiledFromStart())
	{
		SendProfile(DEBUG_PROCESS_ANY);
	}
	if (mcClient.IsRunning())
	{
		muiSeenStops = mcClient.NumStops();
		mszStatus.Set("Running.");
		return;
	}

	Stopped();
	if (!mbBreakAtStart && (mcClient.GetStopReason() == DS_Start))
	{
		Continue();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// szFile sent to the emulator to load at uiAddress.  False, said in the
// messages, if it can't be read or sent.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::LoadFile(const char* szFile, uint32 uiAddress)
{
	CFileUtil	cFileUtil;
	void*		pvData;
	size		uiSize;
	bool		bResult;
	CChars*		pszLine;

	pvData = cFileUtil.ReadAll(szFile, &uiSize);
	if (!pvData)
	{
		AppendShown(maszMessages.Add("Could not read "), szFile)->Append('.');
		mszStatus.Set("Could not read the program to load.");
		return false;
	}
	bResult = (uiSize > 0) && (mcClient.Load(uiAddress, pvData, uiSize) != 0);
	free(pvData);
	if (!bResult)
	{
		AppendShown(maszMessages.Add("Could not load "), szFile)->Append(" into the emulator.");
		mszStatus.Set("Could not load the program.");
		return false;
	}

	pszLine = maszMessages.Add("Loaded ");
	pszLine->Append((uint32)uiSize)->Append(" bytes at $")->AppendHex((uint32)uiAddress, 6)->Append(" from ");
	AppendShown(pszLine, szFile)->Append('.');
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A new stop: why, and the instructions there are asked for.  They start
// where the ones shown do while the program address is among them (the
// emulator starts them at it if it isn't).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::Stopped(void)
{
	uint32				uiAddress;
	uint32				uiStart;
	SDebugInstruction*	psLast;

	muiSeenStops = mcClient.NumStops();
	muiChosenProcessor = mcClient.GetStopProcessor();
	mbChoosing = false;
	muiChosenThread = DEBUG_THREAD_ANY;
	muiThreadsAsked = 0;
	uiAddress = mcClient.GetStopAddress();
	if (StepOnInto(uiAddress))
	{
		return;
	}
	if (mcClient.HasThreads() && !IsCoprocessor(muiChosenProcessor))
	{
		//The stopped program's threads, for Threads (the kernal's own code's stop: every program's).
		muiThreadsAsked = mcClient.ReadThreads(mcClient.GetStopUserProcess());
	}
	FindAtCall(uiAddress);
	switch (mcClient.GetStopReason())
	{
	case DS_Start:		mszStatus.Set("Stopped before the first instruction at ");	break;
	case DS_Breakpoint:	mszStatus.Set("Stopped at a breakpoint at ");				break;
	case DS_Step:		mszStatus.Set("Stepped to ");								break;
	case DS_Pause:		mszStatus.Set("Broke in at ");								break;
	case DS_Stopped:	mszStatus.Set("The processor stopped itself at ");			break;
	case DS_Reset:		mszStatus.Set("Reset, stopped at ");						break;
	case DS_Process:	mszStatus.Set("A process started, stopped at ");			break;
	case DS_Module:		mszStatus.Set("A module was loaded, stopped at ");			break;
	case DS_Program:	mszStatus.Set("A processor was given a program, stopped at ");	break;
	case DS_Break:
		mszStatus.Set("The program failed a check at ");
		mcClient.AppendAddress(&mszStatus, mcClient.GetStopDataAddress());
		mszStatus.Append(" and ends when it goes on; stopped at ");
		break;
	case DS_DataBreakpoint:
		mszStatus.Set("Data breakpoint: ");
		AppendDataStop(&mszStatus);
		if (mcClient.GetStopProcessor() != DEBUG_PROCESSOR_MAIN)
		{
			mszStatus.Append(" on ")->Append(mcClient.GetProcessorTitle(mcClient.GetStopProcessor()));
		}
		mszStatus.Append(" at ");
		break;
	}
	mcClient.AppendAddress(&mszStatus, uiAddress);
	mszStatus.Append('.');

	if (!mcClient.CanDecode())
	{
		return;
	}
	uiStart = uiAddress;
	if (mcClient.NumInstructions() != 0)
	{
		//Not the last few, so the instructions after it are shown.
		psLast = mcClient.GetInstruction(mcClient.NumInstructions() - 1);
		if ((uiAddress >= mcClient.GetInstruction(0)->uiAddress) && (uiAddress + IDE_DEBUG_DISASSEMBLY < psLast->uiAddress))
		{
			uiStart = mcClient.GetInstruction(0)->uiAddress;
		}
	}
	mcClient.Disassemble(uiStart, IDE_DEBUG_DISASSEMBLY, uiAddress, muiChosenProcessor);
}


//////////////////////////////////////////////////////////////////////////
//
// What a data breakpoint's stop was: "iTotal changed from 3 to 4", "...
// written (still 4)" or "... read" (as its type shows it, or a number of
// its bytes), and its bytes kept for the next.  A coprocessor's is in its
// space (GetStopSpace); one another bus master reached through an alias
// (the host writing a coprocessor's memory) is found by its address in
// whichever space it is.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::AppendDataStop(CChars* pszDest)
{
	SIDEDataBreakpoint*	psBreakpoint;
	uint8				auiNow[DEBUG_MAX_WATCH_BYTES];
	size				uiBytes;
	size				i;
	bool				bChanged;

	psBreakpoint = mpcBreakpoints ? mpcBreakpoints->FindDataBreakpoint(mcClient.GetStopDataBreakpoint(), GetStopSpace()) : NULL;
	if ((psBreakpoint == NULL) && mpcBreakpoints)
	{
		psBreakpoint = mpcBreakpoints->FindDataBreakpoint(mcClient.GetStopDataBreakpoint(), DEBUG_SPACE_ANY);
	}
	for (i = 0; (psBreakpoint == NULL) && mpcBreakpoints && (i < mpcBreakpoints->NumDataBreakpoints()); i++)
	{
		if (mpcBreakpoints->GetDataBreakpoint(i)->uiAddress == mcClient.GetStopDataBreakpoint())
		{
			psBreakpoint = mpcBreakpoints->GetDataBreakpoint(i);
		}
	}
	if (psBreakpoint == NULL)
	{
		mcClient.AppendAddress(pszDest, mcClient.GetStopDataAddress());
		pszDest->Append(mcClient.IsStopDataWrite() ? " written" : " read");
		return;
	}

	pszDest->Append(psBreakpoint->szName);
	memset(auiNow, 0, sizeof(auiNow));
	uiBytes = mcClient.GetStopData(auiNow, psBreakpoint->uiBytes);
	if (!mcClient.IsStopDataWrite() || (uiBytes != psBreakpoint->uiBytes))
	{
		pszDest->Append(mcClient.IsStopDataWrite() ? " written" : " read");
		return;
	}
	bChanged = !psBreakpoint->bKnown || (memcmp(psBreakpoint->auiLast, auiNow, uiBytes) != 0);
	if (bChanged && psBreakpoint->bKnown)
	{
		pszDest->Append(" changed from ");
		AppendDataValue(psBreakpoint, psBreakpoint->auiLast, pszDest);
		pszDest->Append(" to ");
	}
	else
	{
		pszDest->Append(bChanged ? " written (now " : " written (still ");
	}
	AppendDataValue(psBreakpoint, auiNow, pszDest);
	if (!bChanged || !psBreakpoint->bKnown)
	{
		pszDest->Append(')');
	}
	memcpy(psBreakpoint->auiLast, auiNow, uiBytes);
	psBreakpoint->bKnown = true;
}


//////////////////////////////////////////////////////////////////////////
//
// A data breakpoint's bytes as its value's type shows them (Locals' way),
// or as an unsigned number.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::AppendDataValue(SIDEDataBreakpoint* psBreakpoint, uint8* auiBytes, CChars* pszDest)
{
	CIDEDebugMemory		cMemory;
	CCPP65DebugValues	cValues;
	SCPP65DebugValue	sValue;
	uint64				uiValue;
	size				i;

	uiValue = 0;
	for (i = 0; i < psBreakpoint->uiBytes; i++)
	{
		uiValue |= (uint64)auiBytes[i] << (8 * i);
	}
	if (psBreakpoint->pcRecords == NULL)
	{
		pszDest->Append(uiValue);
		return;
	}
	cMemory.Init(this);
	cValues.Init(&cMemory);
	sValue.Init(psBreakpoint->pcRecords, psBreakpoint->uiType, uiValue);
	cValues.Format(&sValue, pszDest);
	cValues.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Idle, starting and connecting are the IDE's; the rest are what the
// emulator has said (stepping while a step it was asked for isn't done).
//
//////////////////////////////////////////////////////////////////////////
EIDEDebugState CIDEDebugger::GetState(void) const
{
	if (mbStarting)
	{
		return IDS_Starting;
	}
	if (!mbClient)
	{
		return IDS_Idle;
	}
	if (mcClient.GetState() == DCS_Connecting)
	{
		return IDS_Connecting;
	}
	if (mcClient.IsRunning() && !mcClient.IsStepping())
	{
		return IDS_Running;
	}
	if (mcClient.IsBusy() || mcClient.IsStepping())
	{
		return IDS_Stepping;
	}
	return IDS_Stopped;
}


//////////////////////////////////////////////////////////////////////////
//
// An address as the emulator says to write it, or plain hexadecimal when
// there is no emulator.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::AppendAddress(CChars* psz, uint32 uiAddress)
{
	if (mbClient && (mcClient.GetState() != DCS_Connecting))
	{
		mcClient.AppendAddress(psz, uiAddress);
	}
	else
	{
		psz->Append('$')->AppendHex(uiAddress);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CIDEDebugger::GetProgramAddress(void) const
{
	SDebugThread*	psThread;

	if (!mbClient)
	{
		return 0;
	}
	psThread = const_cast<CIDEDebugger*>(this)->GetChosenThread();
	if (psThread)
	{
		return psThread->uiAddress;
	}
	if (mcClient.GetRegistersProcessor() == muiChosenProcessor)
	{
		return mcClient.GetRegistersAddress();
	}
	return mcClient.GetProcessorStopAddress(muiChosenProcessor);
}


bool CIDEDebugger::IsDebugging(void) const { return mbStarting || mbClient; }
bool CIDEDebugger::IsStopped(void) const { return GetState() == IDS_Stopped; }
const char* CIDEDebugger::GetStatus(void) const { return mszStatus.Text(); }
CDebugClient* CIDEDebugger::GetClient(void) { return mbClient ? &mcClient : NULL; }
uint32 CIDEDebugger::GetBreakpointSpace(void) const { return muiBreakpointSpace; }


CIDELineTables* CIDEDebugger::GetLineTables(void) { return &mcLineTables; }


//////////////////////////////////////////////////////////////////////////
//
// The breakpoints it sends (before, they were its fields), and
// their source breakpoints bound again after the line tables change.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::SetBreakpoints(CIDEBreakpoints* pcBreakpoints) { mpcBreakpoints = pcBreakpoints; }
void CIDEDebugger::SetPaths(CIDEPaths* pcPaths) { mpcPaths = pcPaths; }


//////////////////////////////////////////////////////////////////////////
//
// A path in a message, as the IDE shows it (CIDEPaths); in full before
// SetPaths.
//
//////////////////////////////////////////////////////////////////////////
CChars* CIDEDebugger::AppendShown(CChars* pszDest, const char* szPath)
{
	if (mpcPaths)
	{
		mpcPaths->AppendShown(pszDest, szPath);
	}
	else
	{
		pszDest->Append(szPath);
	}
	return pszDest;
}
CIDEBreakpoints* CIDEDebugger::GetBreakpoints(void) { return mpcBreakpoints; }


void CIDEDebugger::BindSourceBreakpoints(void)
{
	if (mpcBreakpoints)
	{
		mpcBreakpoints->BindSourceBreakpoints();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The next session is profiled, counting pcProgram (NULL for a debugging
// one).  It isn't owned: it is kept until the session has ended.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::SetProfile(CAsmProfileProgram* pcProgram)
{
	mpcProfile = pcProgram;
	mbProfileSent = false;
	mszProfileModule.Set("");
	muiProfileAddress = 0;
	ClearProfileCounts();
	maszProcessorPrograms.ReInit();
	ClearProcessorProfiles();
}


//////////////////////////////////////////////////////////////////////////
//
// The profiled session also counts the coprocessor program pcProgram (not
// owned: kept until the session has ended), whose file on the card is
// szCardPath, on each coprocessor given it.  False if there are already as
// many as the emulator counts.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::AddProcessorProfile(CAsmProfileProgram* pcProgram, const char* szCardPath)
{
	if (maszProcessorPrograms.NumElements() >= IDE_MAX_PROCESSOR_PROFILES)
	{
		return false;
	}
	mapcProcessorPrograms[maszProcessorPrograms.NumElements()] = pcProgram;
	maszProcessorPrograms.Add(szCardPath);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The coprocessor programs' counts sent: uiIndex's of NumProcessorProfiles,
// the program (of AddProcessorProfile's) in puiProgram.  NULL if its
// counts didn't come.  Several coprocessors running one program are each
// counted apart.
//
//////////////////////////////////////////////////////////////////////////
size CIDEDebugger::NumProcessorProfiles(void) const		{ return mapsProcessorProfiles.NumElements(); }
CAsmProfileCounts* CIDEDebugger::GetProcessorProfileCounts(size uiIndex, size* puiProgram)
{
	SIDEProcessorProfile*	psProfile;

	psProfile = mapsProcessorProfiles.SafeGetPtr(uiIndex);
	if ((psProfile == NULL) || !psProfile->bCounted)
	{
		return NULL;
	}
	*puiProgram = psProfile->uiProgram;
	return &psProfile->cCounts;
}


//////////////////////////////////////////////////////////////////////////
//
// None of the coprocessor programs is sent (a session starts or ends).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::ClearProcessorProfiles(void)
{
	SIDEProcessorProfile*	psProfile;
	size					i;

	for (i = 0; i < mapsProcessorProfiles.NumElements(); i++)
	{
		psProfile = mapsProcessorProfiles.GetPtr(i);
		psProfile->cCounts.Kill();
		free(psProfile);
	}
	mapsProcessorProfiles.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// An ID for another coprocessor program's count: one no count uses, or
// whose counts have come.  DEBUG_PROFILE_ALL if there is none.
//
//////////////////////////////////////////////////////////////////////////
uint32 CIDEDebugger::FindFreeProfile(void)
{
	SIDEProcessorProfile*	psProfile;
	uint32					uiProfile;
	size					i;
	bool					bUsed;

	for (uiProfile = DEBUG_PROFILE_FIRST + 1; uiProfile < DEBUG_PROFILE_FIRST + DEBUG_MAX_PROFILES; uiProfile++)
	{
		bUsed = false;
		for (i = 0; i < mapsProcessorProfiles.NumElements(); i++)
		{
			psProfile = mapsProcessorProfiles.GetPtr(i);
			bUsed = bUsed || ((psProfile->uiProfile == uiProfile) && !psProfile->bCounted);
		}
		if (!bUsed)
		{
			return uiProfile;
		}
	}
	return DEBUG_PROFILE_ALL;
}


//////////////////////////////////////////////////////////////////////////
//
// The counts of the coprocessor programs whose coprocessor has been given
// a program since (another, the same again, or none: idle) are ended
// (protocol 15): they come, and are kept, and the ID is free once they
// have.  Given it again, it is counted again, under a free ID, added to
// the same file.  Counted by the coprocessor's changes, not its program's
// name, which an idle between two loads of one program, told together,
// would leave the same.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::EndProcessorProfiles(void)
{
	SIDEProcessorProfile*	psProfile;
	CChars*					pszLine;
	size					i;

	for (i = 0; i < mapsProcessorProfiles.NumElements(); i++)
	{
		psProfile = mapsProcessorProfiles.GetPtr(i);
		if (psProfile->bEnded || (mcClient.NumProgramChanges(psProfile->uiProcessor) == psProfile->uiChanges))
		{
			continue;
		}
		psProfile->bEnded = true;
		if (mcClient.EndProfile(psProfile->uiProfile) == 0)
		{
			continue;
		}
		pszLine = maszMessages.Add(maszProcessorPrograms.GetText(psProfile->uiProgram))->Append(" on ");
		pszLine->Append(mcClient.GetProcessorTitle(psProfile->uiProcessor))->Append(" is counted until here.");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A coprocessor was given a program (its stop, DS_Program): the count of
// one it ran before is ended (EndProcessorProfiles), and each counted one
// a coprocessor runs is sent to be counted in its space, if it isn't
// counting, under a free ID.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::SendProcessorProfiles(void)
{
	SIDEProcessorProfile*	psProfile;
	uint32					uiProcessor;
	uint32					uiProfile;
	size					uiProgram;
	size					i;
	bool					bSent;

	EndProcessorProfiles();
	for (uiProcessor = 1; uiProcessor < mcClient.NumProcessors(); uiProcessor++)
	{
		for (uiProgram = 0; uiProgram < maszProcessorPrograms.NumElements(); uiProgram++)
		{
			if (!RunsProgram(uiProcessor, maszProcessorPrograms.GetText(uiProgram)))
			{
				continue;
			}
			bSent = false;
			for (i = 0; i < mapsProcessorProfiles.NumElements(); i++)
			{
				psProfile = mapsProcessorProfiles.GetPtr(i);
				bSent = bSent || ((psProfile->uiProcessor == uiProcessor) && (psProfile->uiProgram == uiProgram) && !psProfile->bEnded);
			}
			if (bSent)
			{
				continue;
			}
			uiProfile = FindFreeProfile();
			if (uiProfile == DEBUG_PROFILE_ALL)
			{
				maszMessages.Add(mcClient.GetProcessorTitle(uiProcessor))->Append(" runs ")->Append(maszProcessorPrograms.GetText(uiProgram))->Append(": it isn't counted, as the emulator counts no more programs.");
				continue;
			}
			if (mcClient.Profile(mapcProcessorPrograms[uiProgram], mcClient.GetProcessorSpace(uiProcessor), DEBUG_PROCESS_ANY, uiProfile) == 0)
			{
				maszMessages.Add(maszProcessorPrograms.GetText(uiProgram))->Append(" couldn't be sent to the emulator to profile.");
				continue;
			}
			psProfile = NewMalloc<SIDEProcessorProfile>();
			psProfile->uiProgram = uiProgram;
			psProfile->uiProcessor = uiProcessor;
			psProfile->uiProfile = uiProfile;
			psProfile->uiChanges = mcClient.NumProgramChanges(uiProcessor);
			psProfile->bEnded = false;
			psProfile->bCounted = false;
			psProfile->cCounts.Init();
			mapsProcessorProfiles.Add(psProfile);
			maszMessages.Add("Profiling ")->Append(maszProcessorPrograms.GetText(uiProgram))->Append(" on ")->Append(mcClient.GetProcessorTitle(uiProcessor))->Append('.');
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The program SetProfile gave is a module's, szModule on the card ("\OS\
// Drivers\SOUND.DRV"), linked at uiLinkAddress: it is counted from when
// the kernal loads it, moved to where it was put (SendModuleProfile).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::SetProfileModule(const char* szModule, uint32 uiLinkAddress)
{
	mszProfileModule.Set(szModule);
	muiProfileAddress = uiLinkAddress;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::IsProfiling(void) const					{ return mpcProfile != NULL; }
bool CIDEDebugger::IsProfileSent(void) const				{ return mbProfileSent; }
bool CIDEDebugger::HasProfileCounts(void) const				{ return mbProfileCounted; }
CAsmProfileCounts* CIDEDebugger::GetProfileCounts(void)		{ return mbProfileCounted ? &mcProfileCounts : NULL; }


//////////////////////////////////////////////////////////////////////////
//
// The counts have been taken (or the next session starts).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::ClearProfileCounts(void)
{
	mcProfileCounts.Kill();
	mcProfileCounts.Init();
	mbProfileCounted = false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the own program is a process the emulator's kernal runs (its
// counts are its process's), not a kernal or a bare processor's program.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::IsOwnProcess(void)
{
	return !mszOwnProgram.Empty() && (muiBreakpointSpace != DEBUG_SPACE_ANY) && mcClient.HasProcesses();
}


//////////////////////////////////////////////////////////////////////////
//
// The emulator counts the program from here, in the breakpoint space and
// uiProcess (DEBUG_PROCESS_ANY for a kernal's code wherever it runs).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::SendProfile(uint32 uiProcess)
{
	if (mcClient.Profile(mpcProfile, muiBreakpointSpace, uiProcess) == 0)
	{
		maszMessages.Add("The program to profile couldn't be sent to the emulator.");
		return;
	}
	mbProfileSent = true;
	if (!mszProfileModule.Empty())
	{
		maszMessages.Add("Profiling ")->Append(mszProfileModule)->Append(" where it was loaded.");
	}
	else if (uiProcess == DEBUG_PROCESS_ANY)
	{
		maszMessages.Add("Profiling from the start.");
	}
	else
	{
		maszMessages.Add("Profiling ")->Append(mszOwnProgram)->Append('.');
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A profiled program that isn't a process (a kernal, a bare processor's)
// is counted from the start; the own program from when its process starts
// and a module from when it is loaded.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::IsProfiledFromStart(void)
{
	return mpcProfile && !IsOwnProcess() && mszProfileModule.Empty();
}


//////////////////////////////////////////////////////////////////////////
//
// The profiled module, if the kernal has loaded it: moved to where it is,
// and counted there in the breakpoint space whichever process runs it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::SendModuleProfile(void)
{
	SDebugModule*	psModule;

	psModule = mcClient.FindModule(mszProfileModule.Text());
	if (psModule == NULL)
	{
		return;
	}
	mpcProfile->Move(psModule->uiAddress - muiProfileAddress);
	muiProfileAddress = psModule->uiAddress;
	//Only its code: the kernal's round it, which has no lines, would be counted as its runtime.
	mpcProfile->msCode.uiStart = psModule->uiAddress;
	mpcProfile->msCode.uiEnd = psModule->uiAddress + psModule->uiSize;
	SendProfile(DEBUG_PROCESS_ANY);
}


//////////////////////////////////////////////////////////////////////////
//
// The counts, if they have come since the last time: kept (GetProfileCounts,
// GetProcessorProfileCounts).  True if the own program's came, which ends
// the session.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::TakeProfileCounts(void)
{
	SIDEProcessorProfile*	psProfile;
	CChars*					pszLine;
	uint32					uiProfile;
	size					i;
	bool					bOwn;

	if (!mpcProfile || !mbClient || (mcClient.NumProfileCounts() == muiSeenProfileCounts))
	{
		return false;
	}
	muiSeenProfileCounts = mcClient.NumProfileCounts();
	bOwn = false;
	if (!mbProfileCounted && mcClient.HasProfileCounts(DEBUG_PROFILE_FIRST))
	{
		mbProfileCounted = mcClient.GetProfileCounts(&mcProfileCounts);
		maszMessages.Add(mbProfileCounted ? "The profile's counts came." : "The profile's counts couldn't be read.");
		bOwn = true;
	}
	for (i = 0; i < mapsProcessorProfiles.NumElements(); i++)
	{
		psProfile = mapsProcessorProfiles.GetPtr(i);
		uiProfile = psProfile->uiProfile;
		if (!psProfile->bCounted && mcClient.HasProfileCounts(uiProfile))
		{
			psProfile->cCounts.Kill();
			psProfile->cCounts.Init();
			psProfile->bCounted = mcClient.GetProfileCounts(&psProfile->cCounts, uiProfile);
			pszLine = maszMessages.Add("The counts of ")->Append(maszProcessorPrograms.GetText(psProfile->uiProgram));
			pszLine->Append(" on ")->Append(mcClient.GetProcessorTitle(psProfile->uiProcessor))->Append(psProfile->bCounted ? " came." : " couldn't be read.");
		}
	}
	return bOwn;
}


//////////////////////////////////////////////////////////////////////////
//
// Every program sent to be counted has its counts.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::IsEveryProfileCounted(void)
{
	SIDEProcessorProfile*	psProfile;
	size					i;

	if (mbProfileSent && !mcClient.HasProfileCounts(DEBUG_PROFILE_FIRST))
	{
		return false;
	}
	for (i = 0; i < mapsProcessorProfiles.NumElements(); i++)
	{
		psProfile = mapsProcessorProfiles.GetPtr(i);
		if (!psProfile->bCounted && !mcClient.HasProfileCounts(psProfile->uiProfile))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A program sent is still counting in the emulator: the own program's
// counts haven't come, or a coprocessor program's count wasn't ended.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugger::IsAnyCounting(void)
{
	size	i;

	if (mbProfileSent && !mcClient.HasProfileCounts(DEBUG_PROFILE_FIRST))
	{
		return true;
	}
	for (i = 0; i < mapsProcessorProfiles.NumElements(); i++)
	{
		if (!mapsProcessorProfiles.GetPtr(i)->bEnded && !mapsProcessorProfiles.GetPtr(i)->bCounted)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A profiled session is stopped before all its counts came (a kernal's, a
// program stopped part way, the coprocessor programs'): those still
// counting are ended, and all are waited for a while (a coprocessor
// program's ended before may still be coming).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugger::EndProfile(void)
{
	int64	iStart;

	TakeProfileCounts();
	if (!mpcProfile || !mbClient || (mcClient.GetState() == DCS_Closed) || IsEveryProfileCounted())
	{
		return;
	}
	if (IsAnyCounting() && (mcClient.EndProfile() == 0))
	{
		return;
	}
	iStart = GetDebugTickCount();
	while (!IsEveryProfileCounted() && (mcClient.GetState() != DCS_Closed) && (GetDebugTickCount() - iStart < IDE_DEBUG_QUIT_WAIT))
	{
		mcClient.Poll(10);
	}
	TakeProfileCounts();
}
