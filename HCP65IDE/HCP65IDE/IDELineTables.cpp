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
#include "BaseLib/FileUtil.h"
#include "BaseLib/StringHelper.h"
#include "IDELineTables.h"


//////////////////////////////////////////////////////////////////////////
//
// A line table's target, every space and process's.
//
//////////////////////////////////////////////////////////////////////////
static void IDEInitTableTarget(SIDELineTableTarget* psTarget)
{
	psTarget->szProgram.Init();
	psTarget->bOwn = false;
	psTarget->szSpace.Init();
	psTarget->szProcess.Init();
	psTarget->szModule.Init();
	psTarget->szCoprocessor.Init();
	psTarget->uiModuleAddress = 0;
	psTarget->bModuleLoaded = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void IDEClearTableTarget(SIDELineTableTarget* psTarget)
{
	psTarget->szProgram.Clear();
	psTarget->bOwn = false;
	psTarget->szSpace.Clear();
	psTarget->szProcess.Clear();
	psTarget->szModule.Clear();
	psTarget->szCoprocessor.Clear();
	psTarget->uiModuleAddress = 0;
	psTarget->bModuleLoaded = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void IDEKillTableTarget(SIDELineTableTarget* psTarget)
{
	psTarget->szCoprocessor.Kill();
	psTarget->szModule.Kill();
	psTarget->szProcess.Kill();
	psTarget->szSpace.Kill();
	psTarget->szProgram.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDELineTables::Init(void)
{
	for (muiLineTables = 0; muiLineTables < IDE_DEBUG_LINE_TABLES; muiLineTables++)
	{
		macDebugInfos[muiLineTables].Init();
		IDEInitTableTarget(&masTableTargets[muiLineTables]);
	}
	muiLineTables = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDELineTables::Kill(void)
{
	size	ui;

	for (ui = 0; ui < IDE_DEBUG_LINE_TABLES; ui++)
	{
		macDebugInfos[ui].Kill();
		IDEKillTableTarget(&masTableTargets[ui]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The tables forgotten (CIDEDebugger::ClearLineTables binds the
// breakpoints again).
//
//////////////////////////////////////////////////////////////////////////
void CIDELineTables::Clear(void)
{
	size	ui;

	for (ui = 0; ui < muiLineTables; ui++)
	{
		macDebugInfos[ui].Clear();
		IDEClearTableTarget(&masTableTargets[ui]);
	}
	muiLineTables = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A program's table, its own space's (bOwnSpace) or every space's; a
// process's, in its space and only in that process; a module's, in its
// space, until it is loaded; a coprocessor program's, in each space a
// coprocessor running it has.  False if it can't be read or there are too
// many.
//
//////////////////////////////////////////////////////////////////////////
bool CIDELineTables::Add(const char* szProgram, bool bOwnSpace)
{
	if (!Read(szProgram))
	{
		return false;
	}
	masTableTargets[muiLineTables].bOwn = bOwnSpace;
	muiLineTables++;
	return true;
}


bool CIDELineTables::AddProcess(const char* szProgram, const char* szSpace, const char* szProcess)
{
	if (!Read(szProgram))
	{
		return false;
	}
	masTableTargets[muiLineTables].bOwn = false;
	masTableTargets[muiLineTables].szSpace.Set(szSpace ? szSpace : "");
	masTableTargets[muiLineTables].szProcess.Set(szProcess ? szProcess : "");
	muiLineTables++;
	return true;
}


bool CIDELineTables::AddModule(const char* szProgram, const char* szSpace, const char* szModule)
{
	if (!Read(szProgram))
	{
		return false;
	}
	masTableTargets[muiLineTables].szSpace.Set(szSpace ? szSpace : "");
	masTableTargets[muiLineTables].szModule.Set(szModule);
	muiLineTables++;
	return true;
}


bool CIDELineTables::AddCoprocessor(const char* szProgram, const char* szCardPath)
{
	if (!Read(szProgram))
	{
		return false;
	}
	masTableTargets[muiLineTables].szCoprocessor.Set(szCardPath);
	muiLineTables++;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The next table read from beside szProgram (<program>.debug), not yet
// counted, its target cleared but for the program's name.  False if
// there is none or there are too many.
//
//////////////////////////////////////////////////////////////////////////
bool CIDELineTables::Read(const char* szProgram)
{
	CFileUtil	cFileUtil;
	CChars		szFile;
	CChars		szDirectory;
	bool		bResult;

	if (muiLineTables >= IDE_DEBUG_LINE_TABLES)
	{
		return false;
	}
	szFile.Init(szProgram);
	szFile.Append(ASM_DEBUG_INFO_EXTENSION);
	bResult = macDebugInfos[muiLineTables].ReadFile(szFile.Text());
	IDEClearTableTarget(&masTableTargets[muiLineTables]);
	szDirectory.Init();
	cFileUtil.SplitPath(szProgram, &masTableTargets[muiLineTables].szProgram, &szDirectory);
	szDirectory.Kill();
	szFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A line table is of the program szProcess runs.
//
//////////////////////////////////////////////////////////////////////////
bool CIDELineTables::IsProcess(const char* szProcess)
{
	size	i;

	for (i = 0; i < muiLineTables; i++)
	{
		if (!masTableTargets[i].bOwn && !masTableTargets[i].szProcess.Empty() && (StringInsensitiveCompare(masTableTargets[i].szProcess.Text(), szProcess) == 0))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a line table's addresses are where its code is: a module's
// only while it is loaded, a coprocessor program's while a coprocessor
// runs it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDELineTables::IsLoaded(size uiTable)
{
	return (masTableTargets[uiTable].szModule.Empty() && masTableTargets[uiTable].szCoprocessor.Empty()) || masTableTargets[uiTable].bModuleLoaded;
}


//////////////////////////////////////////////////////////////////////////
//
// The line table whose debug records these are, muiLineTables if none.
//
//////////////////////////////////////////////////////////////////////////
size CIDELineTables::FindRecords(CAsmDebugRecords* pcRecords)
{
	size	ui;

	for (ui = 0; ui < muiLineTables; ui++)
	{
		if (pcRecords && (macDebugInfos[ui].GetRecords() == pcRecords))
		{
			return ui;
		}
	}
	return muiLineTables;
}


//////////////////////////////////////////////////////////////////////////
//
// The file name of the program whose records these are ("modplay.exe"),
// "" if they aren't a line table's.
//
//////////////////////////////////////////////////////////////////////////
const char* CIDELineTables::GetProgramName(CAsmDebugRecords* pcRecords)
{
	size	uiTable;

	uiTable = FindRecords(pcRecords);
	return (uiTable < muiLineTables) ? masTableTargets[uiTable].szProgram.Text() : "";
}


CAsmDebugInfo* CIDELineTables::GetDebugInfo(size uiIndex) { return (uiIndex < muiLineTables) ? &macDebugInfos[uiIndex] : NULL; }
SIDELineTableTarget* CIDELineTables::GetTarget(size uiIndex) { return (uiIndex < muiLineTables) ? &masTableTargets[uiIndex] : NULL; }
size CIDELineTables::NumTables(void) const { return muiLineTables; }
