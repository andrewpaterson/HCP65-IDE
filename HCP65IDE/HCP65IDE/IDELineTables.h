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
#ifndef __IDE_LINE_TABLES_H__
#define __IDE_LINE_TABLES_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayTemplatePtr.h"
#include "AssemblerLib/AsmDebugInfo.h"


//Whose a line table's breakpoints are: the configuration's own program's (bOwn); or another program's, in its
//breakpoint space and only in the process running it (szProcess, "\\boot.exe"); or a module's (szModule, a driver
//"\\OS\\Drivers\\UART.DRV"), in its space and every process, waiting until it is loaded: its table's addresses are
//moved to where it is (uiModuleAddress, while bModuleLoaded); or a coprocessor program's (szCoprocessor, its file on
//the card, "\\squares.cop"), in the space of every coprocessor running it, waiting while none does (bModuleLoaded):
//it runs where it was linked; or, with none, every space and process (a kernal loaded
//with the program).
struct SIDELineTableTarget
{
	CChars	szProgram;		//The program's file name ("modplay.exe"), as the Call Stack names it.
	bool	bOwn;
	CChars	szSpace;
	CChars	szProcess;
	CChars	szModule;
	CChars	szCoprocessor;
	uint32	uiModuleAddress;
	bool	bModuleLoaded;
};


//A program's line table and debug records (<program>.debug), and whose its breakpoints are.
struct SIDELineTable
{
	CAsmDebugInfo		cDebugInfo;
	SIDELineTableTarget	sTarget;

	void	Init(void);
	void	Kill(void);
	void	Clear(void);
};


typedef CArrayTemplatePtr<SIDELineTable>	CArrayIDELineTablePtrs;


//The programs' line tables the debugger has read (<program>.debug), each with whose breakpoints it has (CleanupPlan3
//G5: they were CIDEDebugger's fields): read and cleared here (Add, AddProcess, AddModule, Clear), found by a program's
//debug records (FindRecords).  CIDEDebugger binds the breakpoints to them after each change, and what needs the
//session (where a table's code is now, how near it is to the stop) stays its.
class CIDELineTables
{
protected:
	CArrayIDELineTablePtrs	mapsTables;		//Those read and, after them, any cleared and kept for the next read.
	size					muiLineTables;	//How many are read.

public:
	void					Init(void);
	void					Kill(void);

	void					Clear(void);
	bool					Add(const char* szProgram, bool bOwnSpace);
	bool					AddProcess(const char* szProgram, const char* szSpace, const char* szProcess);
	bool					AddModule(const char* szProgram, const char* szSpace, const char* szModule);
	bool					AddCoprocessor(const char* szProgram, const char* szCardPath);
	size					NumTables(void) const;
	CAsmDebugInfo*			GetDebugInfo(size uiIndex);
	SIDELineTableTarget*	GetTarget(size uiIndex);
	bool					IsProcess(const char* szProcess);
	bool					IsLoaded(size uiTable);
	size					FindRecords(CAsmDebugRecords* pcRecords);
	const char*				GetProgramName(CAsmDebugRecords* pcRecords);

protected:
	bool					Read(const char* szProgram);
};


#endif // __IDE_LINE_TABLES_H__
