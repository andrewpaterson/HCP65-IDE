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
#include "BaseLib/MarkupTag.h"
#include "BaseLib/XMLWriter.h"
#include "ThreadLib/Process.h"
#include "ThreadLib/NetworkConnection.h"
#include "ThreadLib/SharedMemoryChannel.h"
#include "EmulatorDebugLib/DebugClient.h"
#include "Assembler65Lib/Asm65DebugInfo.h"
#include "Assembler65Lib/Asm65StackWalker.h"


#define IDE_USER_SETTINGS_TAG	"UserSettings"	//The root of the per-user file beside the solution (<solution>.hcp65user).
#define IDE_BREAKPOINT_TAG		"Breakpoint"

//The emulator's spaces that are a stack walk's kernel and user mode memory (EAsm65StackSpace), as the HCP65 names them.
#define IDE_KERNEL_SPACE		"Kernel"
#define IDE_USER_SPACE			"User"


#define IDE_DEBUG_DISASSEMBLY	24		//The instructions shown from the program address.
//How closely a line table is of where the emulator stopped (GetTableRank), the closest first.
#define IDE_TABLE_RANK_PROCESS	0
#define IDE_TABLE_RANK_SPACE	1
#define IDE_TABLE_RANK_ANY		2
#define IDE_TABLE_RANK_NONE		3

#define IDE_DEBUG_LINE_TABLES	8		//The most programs' line tables read (a kernal and a program).


enum EIDEDebugState
{
	IDS_Idle,			//Not debugging.
	IDS_Starting,		//The emulator was started; waiting for it to make its channel.
	IDS_Connecting,		//Connected, waiting for the emulator's welcome.
	IDS_Stopped,
	IDS_Running,
	IDS_Stepping,		//A step was asked for and isn't finished.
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
//(set, or at its last stop) say what changed.
struct SIDEDataBreakpoint
{
	uint32				uiAddress;
	uint32				uiBytes;
	uint32				uiSpace;
	uint32				uiProcess;
	bool				bReads;
	bool				bKnown;
	uint8				auiLast[DEBUG_MAX_WATCH_BYTES];
	CAsm65DebugRecords*	pcRecords;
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


//Whose a line table's breakpoints are: the configuration's own program's (bOwn); or another program's, in its
//breakpoint space and only in the process running it (szProcess, "\\boot.exe"); or a module's (szModule, a driver
//"\\OS\\Drivers\\UART.DRV"), in its space and every process, waiting until it is loaded: its table's addresses are
//moved to where it is (uiModuleAddress, while bModuleLoaded); or, with none, every space and process (a kernal
//loaded with the program).
struct SIDELineTableTarget
{
	CChars	szProgram;		//The program's file name ("modplay.exe"), as the Call Stack names it.
	bool	bOwn;
	CChars	szSpace;
	CChars	szProcess;
	CChars	szModule;
	uint32	uiModuleAddress;
	bool	bModuleLoaded;
};


//The IDE's end of debugging the HCP65 emulator, at the instruction level, over EmulatorDebugLib's protocol.  It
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
//Design page: Docs/ide/design/debugger.md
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
	size					muiSeenProcessEvents;
	size					muiSeenModuleChanges;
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
	CAsm65DebugRecords*		mpcAtCallRecords;		//...and it stopped at a call that was inlined, none of its code run:
	SAsm65DebugFunction*	mpsAtCallFunction;		//the windows show it as at the call (Visual Studio's), the inline
	int32					miAtCall;				//miAtCall of the function and those inside it hidden, -1 for none.
	size					muiViews;				//Changes to what is shown with no stop (Step Into at a call).
	size					muiSeenViews;
	size					muiSeenStops;
	size					muiSeenDisassemblies;
	size					muiSeenErrors;
	CArrayIDEBreakpoints	masBreakpoints;
	CArrayIDEDataBreakpoints	masDataBreakpoints;
	CArrayIDESourceBreakpoints	masSourceBreakpoints;
	CAsm65DebugInfo			macDebugInfos[IDE_DEBUG_LINE_TABLES];	//Each program's line table and debug records (<program>.debug).
	SIDELineTableTarget		masTableTargets[IDE_DEBUG_LINE_TABLES];	//Whose each table's breakpoints are.
	size					muiLineTables;
	CChars					mszStatus;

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
	bool					GetOwnProcess(uint32* puiProcess);
	char*					GetEmulator(void);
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

	bool					ToggleBreakpoint(uint32 uiAddress);
	bool					AddBreakpoint(uint32 uiAddress);
	void					DeleteAllBreakpoints(void);
	size					NumBreakpoints(void) const;
	SIDEBreakpoint*			GetBreakpoint(size uiIndex);
	SIDEBreakpoint*			FindBreakpoint(uint32 uiAddress);
	SIDEDataBreakpoint*		AddDataBreakpoint(const char* szName, uint32 uiAddress, uint32 uiBytes, uint32 uiSpace, uint32 uiProcess, bool bReads);
	SIDEDataBreakpoint*		FindDataBreakpoint(uint32 uiAddress, uint32 uiSpace);
	void					RemoveDataBreakpoint(SIDEDataBreakpoint* psBreakpoint);
	size					NumDataBreakpoints(void) const;
	SIDEDataBreakpoint*		GetDataBreakpoint(size uiIndex);
	bool					CanWatch(void);
	uint32					GetSpaceProcess(EAsm65StackSpace eSpace);
	uint32					GetBreakpointSpace(void) const;

	void					ClearLineTables(void);
	bool					AddLineTable(const char* szProgram, bool bOwnSpace);
	bool					AddProcessLineTable(const char* szProgram, const char* szSpace, const char* szProcess);
	bool					AddModuleLineTable(const char* szProgram, const char* szSpace, const char* szModule);
	size					NumLineTables(void) const;
	CAsm65LineTable*		GetLineTable(size uiIndex);
	CAsm65DebugInfo*		GetDebugInfo(size uiIndex);
	bool					FindSourceLine(uint32 uiAddress, CChars* pszFile, uint32* puiLine);
	bool					GetStoppedLine(CChars* pszFile, uint32* puiLine);
	int32					GetAtCall(SAsm65DebugFunction* psFunction);
	size					NumViews(void) const;
	void					AddStackRecords(CAsm65StackWalker* pcWalker);
	bool					GetStackRegisters(SAsm65StackRegisters* psRegisters);
	bool					WriteStackRegister(size uiRegister, uint64 uiValue);
	EAsm65DebugProcessor	GetStackProcessor(void);
	uint32					GetStackSpace(EAsm65StackSpace eSpace);
	bool					FindFrameLine(SAsm65StackFrame* psFrame, CChars* pszFile, uint32* puiLine);
	const char*				GetProgramName(CAsm65DebugRecords* pcRecords);
	bool					ToggleSourceBreakpoint(const char* szFile, uint32 uiLine);
	SIDESourceBreakpoint*	AddSourceBreakpoint(const char* szFile, uint32 uiLine, bool bEnabled);
	SIDESourceBreakpoint*	FindSourceBreakpoint(const char* szFile, uint32 uiLine);
	size					RenameSourceBreakpoints(const char* szFrom, const char* szTo);
	size					NumSourceBreakpoints(void) const;
	SIDESourceBreakpoint*	GetSourceBreakpoint(size uiIndex);
	bool					WriteSourceBreakpoints(const char* szFileName);
	void					WriteSourceBreakpoints(CXMLWriter* pcWriter);
	void					ReadSourceBreakpoints(CMarkupTag* pcRoot);
	bool					ReadSourceBreakpoints(const char* szFileName);

	bool					Poll(CArrayChars* paszOutput);

	EIDEDebugState			GetState(void) const;
	bool					IsDebugging(void) const;
	bool					IsStopped(void) const;
	char*					GetStatus(void);
	CDebugClient*			GetClient(void);
	uint32					GetProgramAddress(void) const;
	void					AppendAddress(CChars* psz, uint32 uiAddress);

protected:
	bool					Connect(CProcessChannel* pcChannel);
	bool					ReadLineTable(const char* szProgram);
	bool					GetTableTarget(size uiTable, bool bOwnRunning, uint32 uiOwnProcess, uint32* puiSpace, uint32* puiProcess);
	bool					IsTableProcess(const char* szProcess);
	bool					IsTableLoaded(size uiTable);
	void					MoveModuleTables(void);
	size					GetTableRank(size uiTable);
	size					FindRecordsTable(CAsm65DebugRecords* pcRecords);
	void					Welcomed(void);
	bool					LoadFile(const char* szFile, uint32 uiAddress);
	void					Stopped(void);
	void					AppendDataStop(CChars* pszDest);
	void					AppendDataValue(SIDEDataBreakpoint* psBreakpoint, uint8* auiBytes, CChars* pszDest);
	void					SendBreakpoints(void);
	void					TellProcesses(CArrayChars* paszOutput);
	void					TellModules(CArrayChars* paszOutput);
	void					BreakpointsChanged(void);
	void					BindSourceBreakpoints(void);
	void					BindSourceBreakpoint(SIDESourceBreakpoint* psBreakpoint);
	void					RemoveSourceBreakpointAt(size uiIndex);
	bool					CanMove(void);
	bool					StepOnInto(uint32 uiAddress);
	bool					StepLineRanges(bool bOver);
	bool					StepRanges(CArrayUint32* pauiRanges, bool bOver);
	void					FindAtCall(uint32 uiAddress);
	bool					IsInInline(SAsm65DebugFunction* psFunction, uint32 uiAddress, int32 iInline);
	bool					FindInlineAt(uint32 uiAddress, CAsm65DebugRecords** ppcRecords, SAsm65DebugFunction** ppsFunction, int32* piInline);
	void					AddInlineSpans(CAsm65DebugRecords* pcRecords, SAsm65DebugFunction* psFunction, int32 iInline, CArrayUint32* pauiRanges);
	void					AddInlinedCalls(uint32 uiAddress, CArrayUint32* pauiRanges);
	void					End(const char* szStatus);
};


#endif // __IDE_DEBUGGER_H__
