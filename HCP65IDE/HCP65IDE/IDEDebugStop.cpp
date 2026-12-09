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
#include "BaseLib/PointerFunctions.h"
#include "IDEDebugStop.h"
#include "IDEBreakpoints.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugMemory::Init(CIDEDebugger* pcDebugger)
{
	mpcDebugger = pcDebugger;
}


//////////////////////////////////////////////////////////////////////////
//
// False while the bytes haven't all been read since the stop (or there is
// no emulator): the client asks for them at the next FetchMemory.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugMemory::Read(EAsmStackSpace eSpace, uint32 uiAddress, void* pvDest, size uiBytes)
{
	CDebugClient*	pcClient;

	pcClient = mpcDebugger->GetClient();
	return pcClient && pcClient->ReadMemory(mpcDebugger->GetStackSpace(eSpace), uiAddress, pvDest, uiBytes);
}


//////////////////////////////////////////////////////////////////////////
//
// Writes what editing a value made, in its space, or to the register it
// is in.  The client forgets what it had read: it is read again for the
// windows to show.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugMemory::Write(SCPP65DebugWrite* psWrite)
{
	CDebugClient*	pcClient;
	uint64			uiValue;

	pcClient = mpcDebugger->GetClient();
	if (!pcClient)
	{
		return false;
	}
	if (psWrite->uiRegister != CPP65_DEBUG_NO_REGISTER)
	{
		memcpy(&uiValue, psWrite->auiBytes, sizeof(uiValue));
		return mpcDebugger->WriteStackRegister(psWrite->uiRegister, uiValue);
	}
	return pcClient->WriteMemory(psWrite->uiAddress, psWrite->auiBytes, psWrite->uiSize, mpcDebugger->GetStackSpace((EAsmStackSpace)psWrite->uiSpace)) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugRoots::Init(void)
{
	masRoots.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugRoots::Kill(void)
{
	Clear();
	masRoots.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugRoots::Clear(void)
{
	size	ui;

	for (ui = 0; ui < masRoots.NumElements(); ui++)
	{
		masRoots.Get(ui)->szError.Kill();
		masRoots.Get(ui)->szName.Kill();
	}
	masRoots.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// The roots become pcSource's.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugRoots::Copy(CIDEDebugRoots* pcSource)
{
	SIDEDebugRoot*	psSource;
	SIDEDebugRoot*	psRoot;
	size			ui;

	Clear();
	for (ui = 0; ui < pcSource->NumRoots(); ui++)
	{
		psSource = pcSource->GetRoot(ui);
		psRoot = Add(psSource->szName.Text());
		psRoot->bValue = psSource->bValue;
		psRoot->sValue = psSource->sValue;
		psRoot->szError.Set(psSource->szError);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A root named szName with no value yet.
//
//////////////////////////////////////////////////////////////////////////
SIDEDebugRoot* CIDEDebugRoots::Add(const char* szName)
{
	SIDEDebugRoot*	psRoot;

	psRoot = masRoots.Add();
	psRoot->szName.Init(szName);
	psRoot->bValue = false;
	memset(&psRoot->sValue, 0, sizeof(psRoot->sValue));
	psRoot->szError.Init();
	return psRoot;
}


size CIDEDebugRoots::NumRoots(void) const { return masRoots.NumElements(); }
SIDEDebugRoot* CIDEDebugRoots::GetRoot(size uiIndex) { return masRoots.SafeGet(uiIndex); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugStop::Init(CIDEDebugger* pcDebugger)
{
	mpcDebugger = pcDebugger;
	mcMemory.Init(pcDebugger);
	mpcWalker = NULL;
	mcValues.Init(&mcMemory);
	mcWatch.Init(&mcValues, NULL);
	masFrames.Init();
	maszFiles.Init();
	mauiLines.Init();
	muiSelected = 0;
	mbBreakFrame = false;
	mbBreakChosen = false;
	muiStops = 0;
	muiReplies = 0;
	muiRegisterReplies = 0;
	muiViews = 0;
	memset(&msLeaving, 0, sizeof(msLeaving));
	memset(&msReturned, 0, sizeof(msReturned));
	msResult.Init((uint32)0, ASS_Kernel);
	mbHexadecimal = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugStop::Kill(void)
{
	mauiLines.Kill();
	maszFiles.Kill();
	masFrames.Kill();
	mcWatch.Kill();
	mcValues.Kill();
	SafeKill(mpcWalker);
}


//////////////////////////////////////////////////////////////////////////
//
// Called each time the debugger is looked at: true when what the windows
// show has changed, because the emulator stopped, or memory or registers
// they waited for came, or it isn't stopped any more.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugStop::Update(void)
{
	CDebugClient*			pcClient;
	SAsmStackRegisters		sRegisters;

	pcClient = mpcDebugger->GetClient();
	if (!pcClient || !mpcDebugger->GetStackRegisters(&sRegisters))
	{
		if (muiStops == 0)
		{
			return false;
		}
		Clear();
		return true;
	}
	if ((pcClient->NumStops() == muiStops) && (pcClient->NumMemoryReplies() == muiReplies) && (pcClient->NumRegisterReplies() == muiRegisterReplies) && (mpcDebugger->NumViews() == muiViews))
	{
		return false;
	}

	if (pcClient->NumStops() != muiStops)
	{
		mbBreakFrame = pcClient->GetStopReason() == DS_Break;
		//A new stop: the windows show its innermost call, and what a Step Out left returned.
		muiSelected = 0;
		msReturned = msLeaving;
		msLeaving.psFunction = NULL;
		msResult = sRegisters;
	}
	muiStops = pcClient->NumStops();
	muiReplies = pcClient->NumMemoryReplies();
	muiRegisterReplies = pcClient->NumRegisterReplies();
	muiViews = mpcDebugger->NumViews();
	Walk(&sRegisters);
	if (mbBreakFrame)
	{
		SelectBreakFrame();
	}
	if (muiSelected >= masFrames.NumElements())
	{
		muiSelected = 0;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A failed check's stop (DS_Break) is in the kernal's break call: the
// windows show the program's call that made it, the first in user mode,
// once the walk has reached it (it may wait for the program's stack).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugStop::SelectBreakFrame(void)
{
	size	ui;

	for (ui = 0; ui < masFrames.NumElements(); ui++)
	{
		if (masFrames.Get(ui)->uiSpace == ASS_User)
		{
			muiSelected = ui;
			mbBreakFrame = false;
			mbBreakChosen = true;
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Asks for the memory the walk and the windows couldn't read: they are
// shown again when it comes (Update).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugStop::Fetch(void)
{
	if (mpcDebugger->GetClient() && IsStopped())
	{
		mpcDebugger->GetClient()->FetchMemory();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A Step Out is about to leave the innermost call.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugStop::SteppingOut(void)
{
	msLeaving.psFunction = NULL;
	if (IsStopped() && (masFrames.NumElements() > 0))
	{
		msLeaving = *masFrames.Get(0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Not stopped: no calls (a Step Out being made is kept).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugStop::Clear(void)
{
	masFrames.ReInit();
	maszFiles.ReInit();
	mauiLines.ReInit();
	muiSelected = 0;
	mbBreakFrame = false;
	mbBreakChosen = false;
	muiStops = 0;
	muiReplies = 0;
	muiRegisterReplies = 0;
	muiViews = 0;
	msReturned.psFunction = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The calls from the registers, through the records of the programs
// running where it stopped (a row for each inlined call too, but those of
// one stopped at its call: HideAtCall), and each one's source line.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugStop::Walk(SAsmStackRegisters* psRegisters)
{
	SAsmStackFrame*		psFrame;
	CChars				szFile;
	uint32				uiLine;
	size				ui;

	masFrames.ReInit();
	maszFiles.ReInit();
	mauiLines.ReInit();
	if (!UseWalker(mpcDebugger->GetStackProcessor()))
	{
		return;
	}
	mpcWalker->ClearRecords();
	mpcDebugger->AddStackRecords(mpcWalker);
	mpcWalker->Walk(psRegisters, &masFrames, IDE_DEBUG_MOST_FRAMES, true);
	HideAtCall();
	szFile.Init();
	for (ui = 0; ui < masFrames.NumElements(); ui++)
	{
		psFrame = masFrames.Get(ui);
		if (!mpcDebugger->FindFrameLine(psFrame, &szFile, &uiLine))
		{
			szFile.Clear();
			uiLine = 0;
		}
		maszFiles.Add(szFile.Text());
		mauiLines.Add(uiLine);
	}
	szFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Stopped at an inlined call none of whose code has run (CIDEDebugger::
// GetAtCall), its row and those inside it go: the row it was inlined into
// is the innermost, at the call.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugStop::HideAtCall(void)
{
	SAsmStackFrame*		psFrame;
	int32				iAtCall;
	size				ui;

	psFrame = masFrames.SafeGet(0);
	iAtCall = (psFrame && psFrame->psFunction) ? mpcDebugger->GetAtCall(psFrame->psFunction) : -1;
	for (ui = 0; (iAtCall >= 0) && (ui < masFrames.NumElements()) && masFrames.Get(ui)->IsInline(); ui++)
	{
		if (masFrames.Get(ui)->iInline == iAtCall)
		{
			masFrames.RemoveRange(0, ui + 1);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The walker for pcProcessor's stacks, made (and the watches given it)
// when the processor isn't the one walked last.  False for no processor,
// or one with no walker.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugStop::UseWalker(const CAsmDebugProcessor* pcProcessor)
{
	EAsm65DebugProcessor	eProcessor;

	eProcessor = pcProcessor ? (EAsm65DebugProcessor)pcProcessor->GetNumber() : ADP_None;
	if (mpcWalker && (mpcWalker->GetProcessor() == eProcessor))
	{
		return true;
	}
	SafeKill(mpcWalker);
	mpcWalker = Asm65NewStackWalker(eProcessor, &mcMemory);
	mcWatch.Kill();
	mcWatch.Init(&mcValues, mpcWalker);
	return mpcWalker != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The Call Stack's text for a call, as Visual Studio's:
// "modplay.exe!Scale(SPoint* psPoint = 0x012345, int iBy = 2) Line 5",
// an inlined call's with " [inlined]"; a kernal's stub by its name alone
// ("[Kernal call]"); code the records don't describe "[External Code]".
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugStop::AppendFrame(size uiFrame, CChars* pszDest)
{
	SAsmStackFrame*		psFrame;
	const char*			szProgram;

	psFrame = GetFrame(uiFrame);
	if (!psFrame || !psFrame->psFunction)
	{
		pszDest->Append("[External Code]");
		return;
	}
	if (psFrame->psFunction->szName.StartsWith("["))
	{
		pszDest->Append(psFrame->psFunction->szName);
		return;
	}
	szProgram = mpcDebugger->GetLineTables()->GetProgramName(psFrame->pcRecords);
	if (szProgram[0] != '\0')
	{
		pszDest->Append(szProgram)->Append('!');
	}
	mcValues.AppendCall(mpcWalker, psFrame, pszDest);
	if (GetFrameLine(uiFrame) != 0)
	{
		pszDest->Append(" Line ")->Append(GetFrameLine(uiFrame));
	}
	if (psFrame->IsInline())
	{
		pszDest->Append(" [inlined]");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The chosen call's parameters and locals in scope at its line, as
// Locals lists them (CAsmDebugRecords::FindVisible).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugStop::GetLocals(CIDEDebugRoots* pcRoots)
{
	SAsmStackFrame*			psFrame;
	SAsmDebugVariable*		psVariable;
	SIDEDebugRoot*			psRoot;
	CArrayUint32			auiVisible;
	size					ui;

	psFrame = GetSelected();
	if (!psFrame || !psFrame->psFunction)
	{
		return;
	}
	auiVisible.Init();
	psFrame->pcRecords->FindVisible(psFrame->psFunction, GetFrameLine(muiSelected), &auiVisible, psFrame->iInline);
	for (ui = 0; ui < auiVisible.NumElements(); ui++)
	{
		psVariable = psFrame->pcRecords->GetVariable(psFrame->psFunction, auiVisible.GetValue(ui));
		psRoot = pcRoots->Add(psVariable->szName.Text());
		psRoot->bValue = mcValues.Variable(mpcWalker, psFrame, psVariable, &psRoot->sValue);
		if (!psRoot->bValue)
		{
			psRoot->szError.Set(CPP65_DEBUG_OPTIMISED_AWAY);
		}
	}
	auiVisible.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Autos, as Visual Studio's: what the call stepped out of returned
// ("Scale returned"), then what szSource (the chosen call's line and the
// one before) uses (CCPP65DebugWatch::Autos).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugStop::GetAutos(const char* szSource, CIDEDebugRoots* pcRoots)
{
	SAsmStackFrame*		psFrame;
	SIDEDebugRoot*		psRoot;
	SCPP65DebugValue	sResult;
	CArrayChars			aszAutos;
	CChars				szName;
	size				ui;

	psFrame = GetSelected();
	if (!psFrame || !psFrame->psFunction)
	{
		return;
	}
	if ((muiSelected == 0) && msReturned.psFunction && mcValues.Result(msReturned.pcRecords, msReturned.psFunction, &msResult, &sResult))
	{
		szName.Init(msReturned.psFunction->szName)->Append(" returned");
		psRoot = pcRoots->Add(szName.Text());
		psRoot->bValue = true;
		psRoot->sValue = sResult;
		szName.Kill();
	}
	aszAutos.Init();
	mcWatch.Autos(psFrame, GetFrameLine(muiSelected), szSource, &aszAutos);
	for (ui = 0; ui < aszAutos.NumElements(); ui++)
	{
		Evaluate(aszAutos.GetText(ui), pcRoots->Add(aszAutos.GetText(ui)));
	}
	aszAutos.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A watch expression in the chosen call, at its line: its value, or why
// it hasn't one ("" while not stopped).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugStop::Evaluate(const char* szExpression, SIDEDebugRoot* psRoot)
{
	SAsmStackFrame*		psFrame;

	psFrame = GetSelected();
	psRoot->szError.Clear();
	psRoot->bValue = false;
	if (!psFrame)
	{
		return;
	}
	psRoot->bValue = mcWatch.Evaluate(psFrame, GetFrameLine(muiSelected), szExpression, &psRoot->sValue);
	if (!psRoot->bValue)
	{
		psRoot->szError.Set(mcWatch.GetError());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a data breakpoint can watch the value: in memory, 1 to 8 bytes,
// and the emulator takes data breakpoints.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugStop::CanBreakOnData(SCPP65DebugValue* psValue)
{
	SAsmDebugType*		psType;

	if (!psValue->pcRecords || !psValue->bInMemory || (psValue->uiArrayCount != 0) || !mpcDebugger->CanBreakOnData())
	{
		return false;
	}
	psType = psValue->pcRecords->GetType(psValue->uiType);
	return psType && (psType->uiBytes != 0) && (psType->uiBytes <= DEBUG_MAX_WATCH_BYTES);
}


//////////////////////////////////////////////////////////////////////////
//
// The data breakpoint on the value, NULL if none.
//
//////////////////////////////////////////////////////////////////////////
SIDEDataBreakpoint* CIDEDebugStop::FindDataBreakpoint(SCPP65DebugValue* psValue)
{
	return mpcDebugger->GetBreakpoints()->FindDataBreakpoint(psValue->uiAddress, mpcDebugger->GetStackSpace((EAsmStackSpace)psValue->uiSpace));
}


//////////////////////////////////////////////////////////////////////////
//
// A data breakpoint on the value (CanBreakOnData), named szName, in its space
// and its process there, with its type and its bytes as they are now (if
// they have been read).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugStop::AddDataBreakpoint(const char* szName, SCPP65DebugValue* psValue, bool bReads)
{
	SIDEDataBreakpoint*	psBreakpoint;
	EAsmStackSpace		eSpace;
	uint64				uiNow;
	size				i;

	if (!CanBreakOnData(psValue))
	{
		return false;
	}
	eSpace = (EAsmStackSpace)psValue->uiSpace;
	psBreakpoint = mpcDebugger->GetBreakpoints()->AddDataBreakpoint(szName, psValue->uiAddress, psValue->pcRecords->GetType(psValue->uiType)->uiBytes, mpcDebugger->GetStackSpace(eSpace),
												  mpcDebugger->GetSpaceProcess(eSpace), bReads);
	psBreakpoint->pcRecords = psValue->pcRecords;
	psBreakpoint->uiType = psValue->uiType;
	if (mcValues.Read(psValue, &uiNow))
	{
		for (i = 0; i < psBreakpoint->uiBytes; i++)
		{
			psBreakpoint->auiLast[i] = (uint8)(uiNow >> (8 * i));
		}
		psBreakpoint->bKnown = true;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// szText typed into the value's Value: written, if it is one it can be.
// A variable in a register only in the innermost call (a caller's
// register is where its callee saved it, or nowhere), as Visual Studio.
// The windows show what is read back.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugStop::Write(SCPP65DebugValue* psValue, const char* szText)
{
	SCPP65DebugWrite	sWrite;

	if (!IsStopped() || ((psValue->uiRegister != CPP65_DEBUG_NO_REGISTER) && (!GetSelected() || !GetSelected()->bInnermost)))
	{
		return false;
	}
	return mcValues.Edit(psValue, szText, &sWrite) && mcMemory.Write(&sWrite);
}


//////////////////////////////////////////////////////////////////////////
//
// The call the windows show.  False if there is no such call.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugStop::SelectFrame(size uiFrame)
{
	if (uiFrame >= masFrames.NumElements())
	{
		return false;
	}
	muiSelected = uiFrame;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// True once after a failed check's stop has chosen the program's call
// (SelectBreakFrame), for the windows to show its line.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDebugStop::TakeBreakChosen(void)
{
	bool	bChosen;

	bChosen = mbBreakChosen;
	mbBreakChosen = false;
	return bChosen;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEDebugStop::SetHexadecimal(bool bHexadecimal)
{
	mbHexadecimal = bHexadecimal;
	mcValues.SetHexadecimal(bHexadecimal);
}


bool CIDEDebugStop::IsStopped(void) const { return muiStops != 0; }
size CIDEDebugStop::GetStop(void) const { return muiStops; }
size CIDEDebugStop::NumFrames(void) const { return masFrames.NumElements(); }
SAsmStackFrame* CIDEDebugStop::GetFrame(size uiFrame) { return masFrames.SafeGet(uiFrame); }
const char* CIDEDebugStop::GetFrameFile(size uiFrame) { return (uiFrame < maszFiles.NumElements()) ? maszFiles.GetText(uiFrame) : ""; }
uint32 CIDEDebugStop::GetFrameLine(size uiFrame) { return (uiFrame < mauiLines.NumElements()) ? mauiLines.GetValue(uiFrame) : 0; }
size CIDEDebugStop::GetSelectedFrame(void) const { return muiSelected; }
SAsmStackFrame* CIDEDebugStop::GetSelected(void) { return masFrames.SafeGet(muiSelected); }
bool CIDEDebugStop::IsHexadecimal(void) { return mbHexadecimal; }
CCPP65DebugValues* CIDEDebugStop::GetValues(void) { return &mcValues; }
CIDEDebugger* CIDEDebugStop::GetDebugger(void) { return mpcDebugger; }
