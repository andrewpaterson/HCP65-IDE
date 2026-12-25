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
#ifndef __IDE_DEBUGGER_H__
#define __IDE_DEBUGGER_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayUint32.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Chars.h"
#include "ThreadLib/Process.h"
#include "ThreadLib/NetworkConnection.h"
#include "ThreadLib/SharedMemoryChannel.h"
#include "AssemblerLib/AsmDebugInfo.h"
#include "Assembler65Lib/Asm65StackWalker.h"
#include "EmulatorDebugLib/DebugClient.h"
#include "IDELineTables.h"


#define IDE_USER_SETTINGS_TAG	"UserSettings"	//The root of the per-user file beside the solution (<solution>.hcp65user).
#define IDE_BREAKPOINT_TAG		"Breakpoint"

//The emulator's spaces that are a stack walk's kernel and user mode memory (EAsmStackSpace), as the HCP65 names them.
#define IDE_KERNEL_SPACE		"Kernel"
#define IDE_USER_SPACE			"User"

//The HCP65 emulator's own arguments, beside EmulatorDebugLib's (DebugLaunch.h).
#define IDE_EMULATOR_ARGUMENT_KEEP	"--keep-card"		//The HCP65 emulator's: the file it writes the card to as it closes.
#define IDE_EMULATOR_ARGUMENT_EXIT	"--exit-when-done"	//The HCP65 emulator's: close when the programs have all ended, with the exit code.


#define IDE_DEBUG_DISASSEMBLY	24		//The instructions shown from the program address.
//How closely a line table is of where the emulator stopped (GetTableRank), the closest first.
#define IDE_TABLE_RANK_PROCESS	0
#define IDE_TABLE_RANK_SPACE	1
#define IDE_TABLE_RANK_ANY		2
#define IDE_TABLE_RANK_NONE		3



enum EIDEDebugState
{
	IDS_Idle,			//Not debugging.
	IDS_Starting,		//The emulator was started; waiting for it to make its channel.
	IDS_Connecting,		//Connected, waiting for the emulator's welcome.
	IDS_Stopped,
	IDS_Running,
	IDS_Stepping,		//A step was asked for and isn't finished.
};


//A coprocessor program a profiled session counts (CIDEDebugger::AddProcessorProfile), on each coprocessor that runs it
//under an ID of its own, after the own program's.  Its count ends when
//the coprocessor is given another program (protocol 15), its ID given again once its counts have come.
#define IDE_MAX_PROCESSOR_PROFILES	(DEBUG_MAX_PROFILES - 1)

struct SIDEProcessorProfile
{
	size				uiProgram;		//Which of AddProcessorProfile's it counts,
	uint32				uiProcessor;	//on which coprocessor,
	uint32				uiProfile;		//under which ID,
	size				uiChanges;		//from when it was given it (CDebugClient::NumProgramChanges).
	bool				bEnded;			//Its count was ended (the coprocessor was given another program).
	bool				bCounted;		//Its counts have come (cCounts).
	CAsmProfileCounts	cCounts;
};


struct SIDEBreakpoint
{
	uint32	uiAddress;
	bool	bEnabled;
};


typedef CArrayTemplate<SIDEBreakpoint>	CArrayIDEBreakpoints;


#define IDE_DATA_BREAKPOINT_NAME	64

//A data breakpoint (Break When Value Changes, New Data Breakpoint...): bytes the program stops after writing, or
//reading too (bReads), in one of the emulator's spaces (and a process's there, or every one).  Kept until it is removed
//or debugging stops.  Its value's type (pcRecords and uiType; NULL for a bare address) and its bytes when last known
//(set, read when it is made or the session starts, or at its last stop) say what changed.
struct SIDEDataBreakpoint
{
	uint32				uiAddress;
	uint32				uiBytes;
	uint32				uiSpace;
	uint32				uiProcess;
	bool				bReads;
	bool				bEnabled;  //Sent to the emulator only while it is.
	bool				bKnown;
	uint8				auiLast[DEBUG_MAX_WATCH_BYTES];
	CAsmDebugRecords*	pcRecords;
	uint32				uiType;
	char				szName[IDE_DATA_BREAKPOINT_NAME];
};


typedef CArrayTemplate<SIDEDataBreakpoint>	CArrayIDEDataBreakpoints;


//A breakpoint on a line of a source file (F9 in the editor), bound to where the line's code starts in the programs'
//line tables: each place, or the next line's with code.  Until it is bound it has no addresses (uiBoundLine is 0).
struct SIDESourceBreakpoint
{
	CChars			szFile;
	uint32			uiLine;			//1 based, where it was set.
	bool			bEnabled;
	uint32			uiBoundLine;	//The line its addresses are for, 0 while it isn't bound.
	CArrayUint32	auiAddresses;
	CArrayUint32	auiTables;		//The line table each address is from.
};


typedef CArrayTemplate<SIDESourceBreakpoint>	CArrayIDESourceBreakpoints;


//The IDE's end of debugging a program in its emulator (the HCP65 emulator's W65C816, the X65C64 Emulator's 65C64), by
//source line and by instruction, over EmulatorDebugLib's protocol.  It
//knows nothing of the processor: the emulator describes its registers and addresses, and disassembles.
//
//Start runs the emulator (DebugLaunch.h's arguments, then SetEmulator's) on a shared memory channel named for this
//IDE, waiting for the debugger, and connects once the emulator has made it.  What it ran is told (TakeMessages), and
//an emulator that isn't SetProcessor's processor is quit (or detached from) as soon as it says what it is.  Attach connects over the network to an emulator already
//running with a port.  The breakpoints are the IDE's, by address: they are kept when not debugging and given to
//the emulator when it is connected.  Poll (each tick while debugging) reads what the emulator has sent and its
//output.  When it stops the instructions there are asked for.
//
//A Start with files to load (AddLoad: a kernal, the configuration's built image) loads them into the emulator while
//it waits at its first instruction (DM_Load at each one's address), then resets it so it starts from what was loaded.
//
//The breakpoints are in SetBreakpointSpace's space ("Kernel", "User"), as the emulator names its spaces; in every
//space if it is empty or the emulator has none of that name.
//
//Source breakpoints are by file and line (ToggleSourceBreakpoint).  The programs' line tables (AddLineTable, the
//<program>.debug a build writes beside it) bind them to addresses: a table of the configuration's own program puts
//them in the breakpoint space, one of what is loaded with it (a kernal) in every space.  Another program's table (one
//of the workspace's other solutions, AddProcessLineTable) puts them in its own space and process, waiting while it
//isn't running, as the own program's do.  Both kinds of breakpoint are kept when not debugging, and all of them are
//given to the emulator whenever one changes.
//
//A configuration's own program can be one the emulator's kernal runs as a process (SetOwnProgram: its file there,
//"\\boot.exe").  The emulator tells of each process started and ended; the program's ID is the process of that name.
//The own program's breakpoints (the disassembly's, and its line table's) stop only in its process, and wait unbound
//while it isn't running.  A process started stops the emulator before it runs: its breakpoints are given and it goes
//on (the stop isn't shown).
//
//A profiled session (SetProfile: the program's functions and lines, CAsmProfileProgram) sends no breakpoints: the
//emulator counts the own program in its process from when it starts (its process's stop), or a program that isn't a
//process (a kernal) in the breakpoint space from the start.  The counts come when the process ends, and the session
//is stopped; Stop asks for them first if they haven't come.  They are kept for the IDE to take (GetProfileCounts).
//A module's (a driver's, SetProfileModule) is counted in the breakpoint space wherever it runs, from when the kernal
//loads it (its stop), the program moved there first; it ends when the session is stopped.  The coprocessor programs
//(AddProcessorProfile) are counted in the space of each coprocessor that runs one, from when it is given it (its
//stop), each under an ID of its own; their counts come when the session is stopped (GetProcessorProfileCounts).
//
//An emulator whose processes run threads (CDebugClient::HasThreads) is asked at each stop of the main processor for
//the stopped program's threads.  The one stopped is chosen; another chosen (ChooseThread) has the windows show its
//registers, as it would have them if it ran now, and so its calls and locals.  The steps still step the one stopped.
//Design page: Docs/ide/design/debugger.md
class CIDEBreakpoints;
class CIDEPaths;


#define IDE_DEBUG_START_WAIT	20000		//Milliseconds the emulator has to make its channel.


void MakeIDEDebugChannel(CChars* pszDest);


class CIDEDebugger
{
protected:
	CChars					mszEmulator;			//The emulator's executable.
	CChars					mszEmulatorDirectory;	//Where it runs (its resources are found from there).
	CChars					mszEmulatorArguments;	//Given after the debugging ones, split at spaces.
	CChars					mszProcessor;			//The processor the emulator must be, empty for any.
	CArrayChars				maszLoads;				//What is loaded into the emulator Start runs, in order.
	CArrayUint32			mauiLoadAddresses;		//Where each is loaded.
	CChars					mszBreakpointSpace;		//The breakpoints' space by name, empty for every space.
	CChars					mszOwnProgram;			//The program a process runs ("\\boot.exe"), empty if it isn't one.
	CChars					mszCard;				//The disk image the emulator boots from (DEBUG_ARGUMENT_CARD), empty for its own.
	CChars					mszKeepCard;			//The file the emulator writes the card to as it closes (IDE_EMULATOR_ARGUMENT_KEEP), empty for none.
	size					muiSeenProcessEvents;
	size					muiSeenModuleChanges;
	size					muiSeenProgramChanges;	//The client's DM_ProcessorProgram count when last told.
	uint32					muiChosenProcessor;		//The processor the windows show: the one stopped, at each stop.
	bool					mbChoosing;				//Another was chosen: its registers are asked for.
	uint32					muiChosenThread;		//The thread the windows show, DEBUG_THREAD_ANY for the one stopped.
	size					muiSeenThreadReplies;	//The client's DM_Threads count when last shown.
	uint32					muiThreadsAsked;		//The stop's DM_ReadThreads, 0 for none: its answer is the threads.
	uint32					muiBreakpointSpace;		//Its DEBUG_SPACE_ANY or index plus one, once welcomed.
	CArrayChars				maszMessages;			//For the Build tab: what was started, what went wrong.
	CProcess				mcProcess;
	bool					mbLaunched;				//Start ran the emulator; Stop quits it.
	CChars					mszChannel;				//The shared memory channel's name, while starting.
	CSharedMemoryChannel	mcShared;
	CNetworkConnection		mcNetwork;
	CDebugClient			mcClient;
	bool					mbClient;				//mcClient is initialised on one of the channels.
	bool					mbStarting;
	int64					miStartTime;
	bool					mbBreakAtStart;			//Started by stepping into: stay at the first instruction.
	bool					mbIntoLine;				//A StepLine into a call: on until on a new line (StepOnInto).
	CChars					mszStepFile;			//The line a StepLine started from.
	uint32					muiStepLine;
	size					muiAutoSteps;			//The steps StepOnInto has taken on its own.
	bool					mbLineStep;				//A StepLine is under way, from muiStepFrom...
	uint32					muiStepFrom;
	CAsmDebugRecords*		mpcAtCallRecords;		//...and it stopped at a call that was inlined, none of its code run:
	SAsmDebugFunction*		mpsAtCallFunction;		//the windows show it as at the call (Visual Studio's), the inline
	int32					miAtCall;				//miAtCall of the function and those inside it hidden, -1 for none.
	size					muiViews;				//Changes to what is shown with no stop (Step Into at a call).
	size					muiSeenViews;
	size					muiSeenStops;
	size					muiSeenDisassemblies;
	size					muiSeenErrors;
	size					muiSeenDataReplies;		//The memory replies when the data breakpoints' values were last looked for.
	CIDELineTables			mcLineTables;			//The programs' line tables.
	CIDEBreakpoints*		mpcBreakpoints;			//The breakpoints it sends (CIDEBreakpoints, the content's).
	CIDEPaths*				mpcPaths;				//How its messages show paths (the content's).
	CChars					mszStatus;
	CAsmProfileProgram*		mpcProfile;				//What a profiled session counts (SetProfile), NULL when debugging.
	bool					mbProfileSent;			//The emulator was given it, and counts.
	CChars					mszProfileModule;		//The module profiled (its file on the card), empty for a program.
	uint32					muiProfileAddress;		//Where mpcProfile's module is: its link address until it is moved.
	CAsmProfileCounts		mcProfileCounts;		//What it counted, once they have come (mbProfileCounted).
	bool					mbProfileCounted;
	size					muiSeenProfileCounts;
	CAsmProfileProgram*		mapcProcessorPrograms[IDE_MAX_PROCESSOR_PROFILES];	//The coprocessor programs counted, not owned,
	CArrayChars				maszProcessorPrograms;	//and their files on the card.
	CArrayTemplatePtr<SIDEProcessorProfile>	mapsProcessorProfiles;	//Those sent, each's ID after the own's.

public:
	void					Init(void);
	void					Kill(void);

	void					SetEmulator(const char* szExecutable, const char* szDirectory, const char* szArguments);
	void					SetProcessor(const char* szProcessor);
	void					ClearLoads(void);
	void					AddLoad(const char* szFile, uint32 uiAddress);
	void					SetBreakpointSpace(const char* szSpace);
	void					SetOwnProgram(const char* szProgram);
	void					SetCard(const char* szCard);
	void					SetKeepCard(const char* szKeepCard);
	void					SetProfile(CAsmProfileProgram* pcProgram);
	void					SetProfileModule(const char* szModule, uint32 uiLinkAddress);
	bool					IsProfiling(void) const;
	bool					IsProfileSent(void) const;
	bool					HasProfileCounts(void) const;
	CAsmProfileCounts*		GetProfileCounts(void);
	void					ClearProfileCounts(void);
	bool					AddProcessorProfile(CAsmProfileProgram* pcProgram, const char* szCardPath);
	size					NumProcessorProfiles(void) const;
	CAsmProfileCounts*		GetProcessorProfileCounts(size uiIndex, size* puiProgram);
	bool					GetOwnProcess(uint32* puiProcess);
	void					TakeMessages(CArrayChars* paszDest);

	bool					Start(bool bBreakAtStart);
	bool					Attach(int iPort);
	void					Stop(void);
	bool					Continue(void);
	bool					Break(void);
	bool					StepInto(void);
	bool					StepOver(void);
	bool					StepOut(void);
	bool					StepLine(bool bOver);
	bool					Restart(void);

	bool					CanBreakOnData(void);
	uint32					GetSpaceProcess(EAsmStackSpace eSpace);
	uint32					GetBreakpointSpace(void) const;

	void					ClearLineTables(void);
	bool					AddLineTable(const char* szProgram, bool bOwnSpace);
	bool					AddProcessLineTable(const char* szProgram, const char* szSpace, const char* szProcess);
	bool					AddModuleLineTable(const char* szProgram, const char* szSpace, const char* szModule);
	bool					AddCoprocessorLineTable(const char* szProgram, const char* szCardPath);
	uint32					GetChosenProcessor(void);
	bool					ChooseProcessor(uint32 uiProcessor);
	bool					IsChosenIdle(void);
	bool					IsCoprocessor(size uiProcessor);
	size					NumProcessors(void);
	void					AppendProcessor(size uiProcessor, CChars* pszDest);
	size					NumThreads(void);
	bool					IsThreadChosen(size uiThread);
	bool					ChooseThread(size uiThread);
	void					AppendThread(size uiThread, CChars* pszDest);
	bool					RunsProgram(size uiProcessor, const char* szCardPath);
	CIDELineTables*			GetLineTables(void);
	void					SetBreakpoints(CIDEBreakpoints* pcBreakpoints);
	void					SetPaths(CIDEPaths* pcPaths);
	CIDEBreakpoints*		GetBreakpoints(void);
	void					BindSourceBreakpoint(SIDESourceBreakpoint* psBreakpoint);
	void					BreakpointsChanged(void);
	bool					FindSourceLine(uint32 uiAddress, CChars* pszFile, uint32* puiLine);
	bool					GetStoppedLine(CChars* pszFile, uint32* puiLine);
	int32					GetAtCall(SAsmDebugFunction* psFunction);
	size					NumViews(void) const;
	void					AddStackRecords(CAsm65StackWalker* pcWalker);
	bool					GetStackRegisters(SAsmStackRegisters* psRegisters);
	bool					WriteStackRegister(size uiRegister, uint64 uiValue);
	const CAsmDebugProcessor*	GetStackProcessor(void);
	uint32					GetStackSpace(EAsmStackSpace eSpace);
	uint32					GetDataBreakpointSpace(void);
	uint32					GetStopSpace(void);
	bool					FindFrameLine(SAsmStackFrame* psFrame, CChars* pszFile, uint32* puiLine);

	bool					Poll(CArrayChars* paszOutput);

	EIDEDebugState			GetState(void) const;
	bool					IsDebugging(void) const;
	bool					IsStopped(void) const;
	const char*				GetStatus(void) const;
	CDebugClient*			GetClient(void);
	uint32					GetProgramAddress(void) const;
	void					AppendAddress(CChars* psz, uint32 uiAddress);

protected:
	void					ResetProcessor(void);
	bool					Connect(CProcessChannel* pcChannel);
	bool					GetTableTarget(size uiTable, bool bOwnRunning, uint32 uiOwnProcess, uint32* puiSpace, uint32* puiProcess);
	void					MoveModuleTables(void);
	void					FindCoprocessorTables(void);
	SAsmLineEntry*			FindLineTable(uint32 uiAddress, size* puiTable);
	size					GetTableRank(size uiTable);
	void					Welcomed(void);
	bool					LoadFile(const char* szFile, uint32 uiAddress);
	void					Stopped(void);
	void					AppendDataStop(CChars* pszDest);
	void					AppendDataValue(SIDEDataBreakpoint* psBreakpoint, uint8* auiBytes, CChars* pszDest);
	void					SendBreakpoints(void);
	void					TellProcesses(CArrayChars* paszOutput);
	void					TellModules(CArrayChars* paszOutput);
	void					TellPrograms(CArrayChars* paszOutput);
	uint32					FindMPUSpace(size uiProcessor, const char* szName);
	uint32					ToMainSpace(uint32 uiSpace);
	uint32					GetChosenSpace(void);
	uint32					GetChosenProcess(void);
	uint32					GetChosenUserProcess(void);
	bool					IsStopUserProcess(uint32 uiProcess);
	void					BindSourceBreakpoints(void);
	bool					CanMove(void);
	bool					StepOnInto(uint32 uiAddress);
	bool					StepLineRanges(bool bOver);
	bool					StepRanges(CArrayUint32* pauiRanges, bool bOver);
	void					FindAtCall(uint32 uiAddress);
	bool					IsInInline(SAsmDebugFunction* psFunction, uint32 uiAddress, int32 iInline);
	bool					FindInlineAt(uint32 uiAddress, CAsmDebugRecords** ppcRecords, SAsmDebugFunction** ppsFunction, int32* piInline);
	void					AddInlineSpans(CAsmDebugRecords* pcRecords, SAsmDebugFunction* psFunction, int32 iInline, CArrayUint32* pauiRanges);
	void					AddInlinedCalls(uint32 uiAddress, CArrayUint32* pauiRanges);
	void					End(const char* szStatus);
	bool					IsOwnProcess(void);
	void					SendProfile(uint32 uiProcess);
	bool					IsProfiledFromStart(void);
	void					SendModuleProfile(void);
	bool					TakeProfileCounts(void);
	void					SendProcessorProfiles(void);
	void					AppendAt(uint32 uiAddress, CChars* pszDest);
	SDebugThread*			GetChosenThread(void);
	void					ClearProcessorProfiles(void);
	void					EndProcessorProfiles(void);
	uint32					FindFreeProfile(void);
	bool					IsAnyCounting(void);
	bool					IsEveryProfileCounted(void);
	void					ReadDataValues(bool bWait);
	bool					FillDataValues(void);
	void					EndProfile(void);
	void					Refused(CArrayChars* paszOutput);
	CChars*					AppendShown(CChars* pszDest, const char* szPath);
};


#endif // __IDE_DEBUGGER_H__
