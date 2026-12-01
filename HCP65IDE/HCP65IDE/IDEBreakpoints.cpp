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
#include "BaseLib/StringHelper.h"
#include "BaseLib/XMLWriter.h"
#include "BaseLib/MarkupTag.h"
#include "StandardLib/ClassDefines.h"
#include "IDEContent.h"
#include "IDEBreakpoints.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpoints::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mpcDebugger = NULL;
	masBreakpoints.Init();
	masDataBreakpoints.Init();
	masSourceBreakpoints.Init();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpoints::Class(void)
{
	CIDEFeature::Class();
	U_Unknown(CIDEDebugger*, mpcDebugger);
	U_Unknown(CArrayIDEBreakpoints, masBreakpoints);
	U_Unknown(CArrayIDEDataBreakpoints, masDataBreakpoints);
	U_Unknown(CArrayIDESourceBreakpoints, masSourceBreakpoints);
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing is sent: the debugger is going too.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpoints::Free(void)
{
	if (mpcDebugger)
	{
		mpcDebugger->SetBreakpoints(NULL);
		mpcDebugger = NULL;
	}
	while (masSourceBreakpoints.NumElements() > 0)
	{
		RemoveSourceBreakpointAt(masSourceBreakpoints.NumElements() - 1);
	}
	masSourceBreakpoints.Kill();
	masDataBreakpoints.Kill();
	masBreakpoints.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The debugger that sends them and binds the source ones through its line
// tables.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpoints::SetDebugger(CIDEDebugger* pcDebugger) { mpcDebugger = pcDebugger; }


//////////////////////////////////////////////////////////////////////////
//
// They have changed: the debugger sends them if a session is live.  And
// a source breakpoint bound through its line tables.  Nothing without a
// debugger (as the IDE closes, whichever goes first).
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpoints::Changed(void)
{
	if (mpcDebugger)
	{
		mpcDebugger->BreakpointsChanged();
	}
}


void CIDEBreakpoints::Bind(SIDESourceBreakpoint* psBreakpoint)
{
	if (mpcDebugger)
	{
		mpcDebugger->BindSourceBreakpoint(psBreakpoint);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Adds a breakpoint at uiAddress, or removes the one there.  Returns
// whether there is one now.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBreakpoints::ToggleBreakpoint(uint32 uiAddress)
{
	SIDEBreakpoint*	psBreakpoint;

	psBreakpoint = FindBreakpoint(uiAddress);
	if (psBreakpoint == NULL)
	{
		return AddBreakpoint(uiAddress);
	}

	masBreakpoints.RemoveAt(masBreakpoints.GetIndex(psBreakpoint));
	Changed();
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBreakpoints::AddBreakpoint(uint32 uiAddress)
{
	SIDEBreakpoint*	psBreakpoint;

	if (FindBreakpoint(uiAddress) != NULL)
	{
		return true;
	}
	psBreakpoint = masBreakpoints.Add();
	psBreakpoint->uiAddress = uiAddress;
	psBreakpoint->bEnabled = true;
	Changed();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpoints::DeleteAllBreakpoints(void)
{
	masBreakpoints.Kill();
	masBreakpoints.Init();
	masDataBreakpoints.RemoveAll();
	while (masSourceBreakpoints.NumElements() > 0)
	{
		RemoveSourceBreakpointAt(masSourceBreakpoints.NumElements() - 1);
	}
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// A data breakpoint over uiBytes at uiAddress in the emulator's space
// uiSpace (and the process uiProcess there): the program stops after
// writing them, or reading too (bReads).  The caller may give it its
// value's type and bytes.
//
//////////////////////////////////////////////////////////////////////////
SIDEDataBreakpoint* CIDEBreakpoints::AddDataBreakpoint(const char* szName, uint32 uiAddress, uint32 uiBytes, uint32 uiSpace, uint32 uiProcess, bool bReads)
{
	SIDEDataBreakpoint*	psBreakpoint;

	psBreakpoint = masDataBreakpoints.Add();
	memset(psBreakpoint, 0, sizeof(SIDEDataBreakpoint));
	psBreakpoint->uiAddress = uiAddress;
	psBreakpoint->uiBytes = uiBytes;
	psBreakpoint->uiSpace = uiSpace;
	psBreakpoint->uiProcess = uiProcess;
	psBreakpoint->bReads = bReads;
	strncpy(psBreakpoint->szName, szName, IDE_DATA_BREAKPOINT_NAME - 1);
	Changed();
	return psBreakpoint;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SIDEDataBreakpoint* CIDEBreakpoints::FindDataBreakpoint(uint32 uiAddress, uint32 uiSpace)
{
	SIDEDataBreakpoint*	psBreakpoint;
	size				i;

	for (i = 0; i < masDataBreakpoints.NumElements(); i++)
	{
		psBreakpoint = masDataBreakpoints.Get(i);
		if ((psBreakpoint->uiAddress == uiAddress) && (psBreakpoint->uiSpace == uiSpace))
		{
			return psBreakpoint;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpoints::RemoveDataBreakpoint(SIDEDataBreakpoint* psBreakpoint)
{
	masDataBreakpoints.Remove(psBreakpoint);
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SIDEBreakpoint* CIDEBreakpoints::FindBreakpoint(uint32 uiAddress)
{
	size			i;
	SIDEBreakpoint*	psBreakpoint;

	for (i = 0; i < masBreakpoints.NumElements(); i++)
	{
		psBreakpoint = masBreakpoints.Get(i);
		if (psBreakpoint->uiAddress == uiAddress)
		{
			return psBreakpoint;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// F9 on line uiLine (1 based) of szFile: the breakpoint there, set on that
// line or bound to it, goes; otherwise one is added.  True if there is
// one there now.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBreakpoints::ToggleSourceBreakpoint(const char* szFile, uint32 uiLine)
{
	SIDESourceBreakpoint*	psBreakpoint;

	psBreakpoint = FindSourceBreakpoint(szFile, uiLine);
	if (psBreakpoint)
	{
		RemoveSourceBreakpointAt(masSourceBreakpoints.GetIndex(psBreakpoint));
		Changed();
		return false;
	}
	AddSourceBreakpoint(szFile, uiLine, true);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A breakpoint on line uiLine (1 based) of szFile, bound if the line
// tables can (as saved ones are given back).
//
//////////////////////////////////////////////////////////////////////////
SIDESourceBreakpoint* CIDEBreakpoints::AddSourceBreakpoint(const char* szFile, uint32 uiLine, bool bEnabled)
{
	SIDESourceBreakpoint*	psBreakpoint;

	psBreakpoint = masSourceBreakpoints.Add();
	psBreakpoint->szFile.Init(szFile);
	psBreakpoint->uiLine = uiLine;
	psBreakpoint->bEnabled = bEnabled;
	psBreakpoint->uiBoundLine = 0;
	psBreakpoint->auiAddresses.Init();
	psBreakpoint->auiTables.Init();
	Bind(psBreakpoint);
	Changed();
	return psBreakpoint;
}


//////////////////////////////////////////////////////////////////////////
//
// The breakpoint of szFile set on line uiLine, or bound to it.
//
//////////////////////////////////////////////////////////////////////////
SIDESourceBreakpoint* CIDEBreakpoints::FindSourceBreakpoint(const char* szFile, uint32 uiLine)
{
	size					ui;
	SIDESourceBreakpoint*	psBreakpoint;

	for (ui = 0; ui < masSourceBreakpoints.NumElements(); ui++)
	{
		psBreakpoint = masSourceBreakpoints.Get(ui);
		if (psBreakpoint->szFile.EqualsIgnoreCase(szFile) && ((psBreakpoint->uiLine == uiLine) || (psBreakpoint->uiBoundLine == uiLine)))
		{
			return psBreakpoint;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpoints::RemoveSourceBreakpointAt(size uiIndex)
{
	SIDESourceBreakpoint*	psBreakpoint;

	psBreakpoint = masSourceBreakpoints.Get(uiIndex);
	psBreakpoint->auiTables.Kill();
	psBreakpoint->auiAddresses.Kill();
	psBreakpoint->szFile.Kill();
	masSourceBreakpoints.RemoveAt(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// Every source breakpoint bound again with the line tables there are now,
// and given to the emulator if one is connected.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpoints::BindSourceBreakpoints(void)
{
	size	ui;

	for (ui = 0; ui < masSourceBreakpoints.NumElements(); ui++)
	{
		Bind(masSourceBreakpoints.Get(ui));
	}
	Changed();
}


size CIDEBreakpoints::NumSourceBreakpoints(void) const { return masSourceBreakpoints.NumElements(); }


SIDESourceBreakpoint* CIDEBreakpoints::GetSourceBreakpoint(size uiIndex) { return masSourceBreakpoints.SafeGet(uiIndex); }


size CIDEBreakpoints::NumBreakpoints(void) const { return masBreakpoints.NumElements(); }


SIDEBreakpoint* CIDEBreakpoints::GetBreakpoint(size uiIndex) { return masBreakpoints.Get(uiIndex); }


//////////////////////////////////////////////////////////////////////////
//
// The source breakpoints' tags, into the per-user file's root (the IDE's
// CIDEUserFile writes the file, with other features' tags beside them).
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpoints::WriteSourceBreakpoints(CXMLWriter* pcWriter)
{
	SIDESourceBreakpoint*	psBreakpoint;
	char					szLine[16];
	size					ui;

	for (ui = 0; ui < masSourceBreakpoints.NumElements(); ui++)
	{
		psBreakpoint = masSourceBreakpoints.Get(ui);
		snprintf(szLine, sizeof(szLine), "%u", (unsigned int)psBreakpoint->uiLine);
		pcWriter->Begin(IDE_BREAKPOINT_TAG);
		pcWriter->Attribute("File", psBreakpoint->szFile.Text());
		pcWriter->Attribute("Line", szLine);
		pcWriter->Attribute("Enabled", psBreakpoint->bEnabled ? "true" : "false");
		pcWriter->End();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The source breakpoints among the per-user file's root's tags, in place
// of these, bound with the line tables there are; none for NULL (no
// file).
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpoints::ReadSourceBreakpoints(CMarkupTag* pcRoot)
{
	CMarkupTag*		pcTag;
	STagIterator	sIterator;
	char*			szFile;
	char*			szLine;
	char*			szEnabled;

	while (masSourceBreakpoints.NumElements() > 0)
	{
		RemoveSourceBreakpointAt(masSourceBreakpoints.NumElements() - 1);
	}
	for (pcTag = pcRoot ? pcRoot->GetTag(&sIterator) : NULL; pcTag; pcTag = pcRoot->GetNextTag(&sIterator))
	{
		if (StringCompare(pcTag->GetName(), IDE_BREAKPOINT_TAG) != 0)
		{
			continue;
		}
		szFile = pcTag->GetAttribute((char*)"File");
		szLine = pcTag->GetAttribute((char*)"Line");
		szEnabled = pcTag->GetAttribute((char*)"Enabled");
		if (szFile && szLine && (atoi(szLine) > 0))
		{
			AddSourceBreakpoint(szFile, (uint32)atoi(szLine), (szEnabled == NULL) || (StringCompare(szEnabled, "false") != 0));
		}
	}
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// The source breakpoints of the file szFrom are szTo's: how many.
//
//////////////////////////////////////////////////////////////////////////
size CIDEBreakpoints::RenameSourceBreakpoints(const char* szFrom, const char* szTo)
{
	size	uiRenamed;
	size	i;

	uiRenamed = 0;
	for (i = 0; i < masSourceBreakpoints.NumElements(); i++)
	{
		uiRenamed += RenameIDEFileName(&masSourceBreakpoints.Get(i)->szFile, szFrom, szTo) ? 1 : 0;
	}
	return uiRenamed;
}


//////////////////////////////////////////////////////////////////////////
//
// The data breakpoints, which last a session (CIDEDebugger::End clears
// them).
//
//////////////////////////////////////////////////////////////////////////
size CIDEBreakpoints::NumDataBreakpoints(void) const { return masDataBreakpoints.NumElements(); }
SIDEDataBreakpoint* CIDEBreakpoints::GetDataBreakpoint(size uiIndex) { return masDataBreakpoints.Get(uiIndex); }
void CIDEBreakpoints::ClearDataBreakpoints(void) { masDataBreakpoints.RemoveAll(); }
