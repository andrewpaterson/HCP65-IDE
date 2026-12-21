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
#include "BaseLib/FileUtil.h"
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
	mpDialog = NULL;
	masBreakpoints.Init();
	masDataBreakpoints.Init();
	masSourceBreakpoints.Init();
	masRemoved.Init();
	mszGroupFile.Init();
	muiGroupStart = 0;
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
	M_Pointer(mpDialog);
	U_Unknown(CArrayIDEBreakpoints, masBreakpoints);
	U_Unknown(CArrayIDEDataBreakpoints, masDataBreakpoints);
	U_Unknown(CArrayIDESourceBreakpoints, masSourceBreakpoints);
	U_Unknown(CArrayIDERemovedBreakpoints, masRemoved);
	U_String(mszGroupFile);
	U_Size(muiGroupStart);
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
	while (masRemoved.NumElements() > 0)
	{
		KillRemoved(masRemoved.NumElements() - 1);
	}
	masRemoved.Kill();
	mszGroupFile.Kill();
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
	if (mpcContent->GetDebugging().IsNotNull())
	{
		mpcContent->GetDebugging()->UpdateDebugView(true);
	}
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
	psBreakpoint->bEnabled = true;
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
	char*			szEnabled;
	CChars			szPath;
	int				iLine;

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
		if (ReadPlace(pcTag, &szPath, &iLine))
		{
			if (iLine > 0)
			{
				szEnabled = pcTag->GetStringAttribute("Enabled");
				AddSourceBreakpoint(szPath.Text(), (uint32)iLine, (szEnabled == NULL) || (StringCompare(szEnabled, "false") != 0));
			}
			szPath.Kill();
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


//////////////////////////////////////////////////////////////////////////
//
// The Debug menu's breakpoint commands, with Visual Studio's keys
// (CIDEDebugging::AddCommands adds them among its own).
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpoints::AddCommands(Ptr<CCommandSet> pCommands)
{
	Ptr<CImageCel>	pNoIcon;

	pCommands->Add("Debug.ToggleBreakpoint", "Toggle Breakpoint", "F9", pNoIcon, this, &CIDEBreakpoints::ToggleBreakpoint);
	pCommands->AddPosted("Debug.NewBreakpoint", "New Breakpoint at Address...", "", pNoIcon, this, &CIDEBreakpoints::ShowNewBreakpointDialog);
	pCommands->AddPosted("Debug.NewDataBreakpoint", "New Data Breakpoint...", "", pNoIcon, this, &CIDEBreakpoints::ShowNewDataBreakpointDialog)->SetEnabledCheck(this, &CIDEBreakpoints::CanBreakOnData);
	pCommands->Add("Debug.DeleteBreakpoints", "Delete All Breakpoints", "", pNoIcon, this, &CIDEBreakpoints::DeleteAllBreakpoints);
	pCommands->Add("Debug.DisableBreakpoint", "Disable Breakpoint", "", pNoIcon, this, &CIDEBreakpoints::DisableBreakpoint)->SetEnabledCheck(this, &CIDEBreakpoints::CanDisableBreakpoint);
	pCommands->Add("Debug.EnableBreakpoint", "Enable Breakpoint", "", pNoIcon, this, &CIDEBreakpoints::EnableBreakpoint)->SetEnabledCheck(this, &CIDEBreakpoints::CanEnableBreakpoint);
}


//////////////////////////////////////////////////////////////////////////
//
// pTab's file's source breakpoints in its glyph column, as Visual
// Studio's: a red circle on the line a breakpoint is bound to, or a red
// diamond on its own line while it is unbound (no built program has the
// line's code yet, so it can't be hit); filled if it is enabled, an
// outline if it is disabled.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpoints::ShowGutter(Ptr<CIDEEditorTab> pTab)
{
	ShowGlyphs(pTab->GetCodeEditor(), pTab->GetFileName());
	mpcContent->GetDebugging()->ShowArrows(pTab);
}


//////////////////////////////////////////////////////////////////////////
//
// The file szFile's source breakpoints in pEditor's glyph column (an
// editor's or a preview's): a filled circle for one bound to code, a
// diamond for one not yet bound, outlined when it is disabled.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpoints::ShowGlyphs(Ptr<CCodeEditor> pEditor, const char* szFile)
{
	SIDESourceBreakpoint*	psBreakpoint;
	size					i;
	ETextAreaShape			eShape;
	int32					iThickness;

	pEditor->ClearLineGlyphs();
	for (i = 0; i < NumSourceBreakpoints(); i++)
	{
		psBreakpoint = GetSourceBreakpoint(i);
		if (!psBreakpoint->szFile.EqualsIgnoreCase(szFile))
		{
			continue;
		}
		eShape = (psBreakpoint->uiBoundLine != 0) ? TAS_Circle : TAS_Diamond;
		iThickness = psBreakpoint->bEnabled ? 0 : IDE_BREAKPOINT_OUTLINE;
		pEditor->SetLineGlyph(((psBreakpoint->uiBoundLine != 0) ? psBreakpoint->uiBoundLine : psBreakpoint->uiLine) - 1, ' ', IDE_BREAKPOINT_COLOUR, IDE_BREAKPOINT_COLOUR, eShape, iThickness);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpoints::ShowGutters(void)
{
	size	i;

	for (i = 0; i < mpcContent->GetDocuments()->NumTabs(); i++)
	{
		ShowGutter(mpcContent->GetDocuments()->GetTab(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A source breakpoint on line uiLine (0 based) of pTab's file goes, or one
// is added: shown in its glyph column and saved with the solution.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBreakpoints::ToggleLine(Ptr<CIDEEditorTab> pTab, size uiLine)
{
	ToggleSourceBreakpoint(pTab->GetFileName(), (uint32)(uiLine + 1));
	ShowGutter(pTab);
	mpcContent->GetUserFile()->Changed();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A click in an editor's glyph column toggles its line's breakpoint.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpoints::GlyphClicked(CCodeEditor* pcEditor, size uiLine)
{
	Ptr<CIDEEditorTab>	pTab;

	pTab = mpcContent->GetDocuments()->FindTab(pcEditor);
	if (pTab.IsNotNull())
	{
		ClickGlyph(pTab, uiLine, mpcContent->GetWindow()->GetComponentInput()->IsAlt());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A click in a line's glyph column: its breakpoint put on or taken off;
// with Alt held, a breakpoint there is disabled or enabled instead, as
// IntelliJ's Alt+click does (with none there it is put on, as a click
// does: IntelliJ's temporary breakpoint isn't built).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBreakpoints::ClickGlyph(Ptr<CIDEEditorTab> pTab, size uiLine, bool bAlt)
{
	SIDESourceBreakpoint*	psBreakpoint;

	psBreakpoint = bAlt ? FindSourceBreakpoint(pTab->GetFileName(), (uint32)(uiLine + 1)) : NULL;
	if (psBreakpoint)
	{
		SetSourceEnabled(psBreakpoint, !psBreakpoint->bEnabled);
		return true;
	}
	return ToggleLine(pTab, uiLine);
}


//////////////////////////////////////////////////////////////////////////
//
// The breakpoint Disable Breakpoint and Enable Breakpoint are for: in the
// code, the source breakpoint on the caret's line; else the address
// breakpoint at the Disassembly's caret.  One of them, or neither.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpoints::FindCaretBreakpoint(SIDESourceBreakpoint** ppsSource, SIDEBreakpoint** ppsAddress)
{
	Ptr<CIDEEditorTab>	pTab;
	uint32				uiAddress;
	int					iLine;
	int					iColumn;

	*ppsSource = NULL;
	*ppsAddress = NULL;
	pTab = mpcContent->GetDocuments()->GetActiveTab();
	if (pTab.IsNotNull() && (mpcContent->GetWindow()->GetFocus()->GetFocussedComponent() == pTab->GetEditor()))
	{
		if (pTab->GetCaretPlace(&iLine, &iColumn))
		{
			*ppsSource = FindSourceBreakpoint(pTab->GetFileName(), (uint32)(iLine + 1));
		}
	}
	else if (mpcContent->GetDebugging()->GetDebugView()->GetCaretAddress(&uiAddress))
	{
		*ppsAddress = FindBreakpoint(uiAddress);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Disable Breakpoint and Enable Breakpoint (IntelliJ's names, its Alt+Enter
// offers them on the breakpoint's line): the caret's breakpoint kept but
// not stopped at, or stopped at again.  False if there is none, or it is
// that already.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBreakpoints::SetCaretEnabled(bool bEnabled)
{
	SIDESourceBreakpoint*	psSource;
	SIDEBreakpoint*			psAddress;

	FindCaretBreakpoint(&psSource, &psAddress);
	if (psSource && (psSource->bEnabled != bEnabled))
	{
		SetSourceEnabled(psSource, bEnabled);
		return true;
	}
	if (psAddress && (psAddress->bEnabled != bEnabled))
	{
		SetAddressEnabled(psAddress, bEnabled);
		return true;
	}
	return false;
}


bool CIDEBreakpoints::DisableBreakpoint(void) { return SetCaretEnabled(false); }
bool CIDEBreakpoints::EnableBreakpoint(void) { return SetCaretEnabled(true); }


bool CIDEBreakpoints::CanDisableBreakpoint(void)
{
	SIDESourceBreakpoint*	psSource;
	SIDEBreakpoint*			psAddress;

	FindCaretBreakpoint(&psSource, &psAddress);
	return (psSource && psSource->bEnabled) || (psAddress && psAddress->bEnabled);
}


bool CIDEBreakpoints::CanEnableBreakpoint(void)
{
	SIDESourceBreakpoint*	psSource;
	SIDEBreakpoint*			psAddress;

	FindCaretBreakpoint(&psSource, &psAddress);
	return (psSource && !psSource->bEnabled) || (psAddress && !psAddress->bEnabled);
}


//////////////////////////////////////////////////////////////////////////
//
// A source breakpoint disabled or enabled: drawn hollow while it is
// disabled, sent to a running debugger, and kept in the user file.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpoints::SetSourceEnabled(SIDESourceBreakpoint* psBreakpoint, bool bEnabled)
{
	Ptr<CIDEEditorTab>	pTab;

	psBreakpoint->bEnabled = bEnabled;
	pTab = mpcContent->GetDocuments()->FindTab(psBreakpoint->szFile.Text());
	if (pTab.IsNotNull())
	{
		ShowGutter(pTab);
	}
	Changed();
	mpcContent->GetUserFile()->Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// An address breakpoint disabled or enabled: drawn hollow in the
// Disassembly while it is disabled, and sent to a running debugger.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpoints::SetAddressEnabled(SIDEBreakpoint* psBreakpoint, bool bEnabled)
{
	psBreakpoint->bEnabled = bEnabled;
	Changed();
	mpcContent->GetDebugging()->UpdateDebugView(true);
}


//////////////////////////////////////////////////////////////////////////
//
// A source breakpoint taken away, as the Breakpoints tool window's Delete
// Breakpoint does: gone from its editor's glyph column, from a running
// debugger and from the user file.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpoints::RemoveSourceBreakpoint(SIDESourceBreakpoint* psBreakpoint)
{
	Ptr<CIDEEditorTab>	pTab;
	CChars				szFile;

	szFile.Init(psBreakpoint->szFile);
	RemoveSourceBreakpointAt(masSourceBreakpoints.GetIndex(psBreakpoint));
	pTab = mpcContent->GetDocuments()->FindTab(szFile.Text());
	szFile.Kill();
	if (pTab.IsNotNull())
	{
		ShowGutter(pTab);
	}
	Changed();
	mpcContent->GetUserFile()->Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// An address breakpoint taken away: gone from the Disassembly and from a
// running debugger.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpoints::RemoveAddressBreakpoint(SIDEBreakpoint* psBreakpoint)
{
	masBreakpoints.RemoveAt(masBreakpoints.GetIndex(psBreakpoint));
	Changed();
	mpcContent->GetDebugging()->UpdateDebugView(true);
}


//////////////////////////////////////////////////////////////////////////
//
// A data breakpoint disabled or enabled (its values window's menu): a
// disabled one isn't sent to the emulator.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpoints::SetDataEnabled(SIDEDataBreakpoint* psBreakpoint, bool bEnabled)
{
	psBreakpoint->bEnabled = bEnabled;
	Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// Show Context Actions: Disable Breakpoint, or Enable Breakpoint, for a
// breakpoint on the caret's line, as IntelliJ's Alt+Enter offers.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpoints::AddContextActions(SIDECaretContext* psContext)
{
	SIDESourceBreakpoint*	psBreakpoint;

	psBreakpoint = FindSourceBreakpoint(psContext->szFileName.Text(), (uint32)(psContext->iLine + 1));
	if (psBreakpoint)
	{
		psContext->Offer(psBreakpoint->bEnabled ? "Debug.DisableBreakpoint" : "Debug.EnableBreakpoint");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A renamed file's source breakpoints are in it by its new name: shown in
// its tab again and saved.  Their addresses stay until the next build's
// line tables, which have the new name.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpoints::FileRenamed(const char* szFrom, const char* szTo)
{
	Ptr<CIDEEditorTab>	pTab;

	if (RenameSourceBreakpoints(szFrom, szTo) == 0)
	{
		return;
	}
	pTab = mpcContent->GetDocuments()->FindTab(szTo);
	if (pTab.IsNotNull())
	{
		ShowGutter(pTab);
	}
	mpcContent->GetUserFile()->Changed();
}


//////////////////////////////////////////////////////////////////////////
//
// F9: in the code, a breakpoint on the caret's line; otherwise one at the
// disassembly's instruction under the caret.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBreakpoints::ToggleBreakpoint(void)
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
		return ToggleLine(pTab, (size)iLine);
	}

	if (!mpcContent->GetDebugging()->GetDebugView()->GetCaretAddress(&uiAddress))
	{
		return false;
	}
	ToggleBreakpoint(uiAddress);
	mpcContent->GetDebugging()->UpdateDebugView(true);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBreakpoints::ShowNewBreakpointDialog(void)
{
	uint32	uiAddress;

	if (!mpcContent->GetDebugging()->ShowAddressDialog("New Breakpoint", "Address", "$", true, &uiAddress))
	{
		return false;
	}
	AddBreakpoint(uiAddress);
	mpcContent->GetDebugging()->UpdateDebugView(true);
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
bool CIDEBreakpoints::ShowNewDataBreakpointDialog(void)
{
	static const char*	aszBytes[] = { "1", "2", "4", "8" };
	Ptr<CComboBox>		pBytes;
	Ptr<CCheckBox>		pReads;
	CTextField*			pcWhere;
	CChars				szWhere;
	bool				bResult;

	bResult = false;
	OTMallocHeld<CDialog>(mpDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), "New Data Breakpoint");
	pcWhere = &mpDialog->AddTextField("Address or expression", "");
	pBytes = mpDialog->AddComboBox("Bytes at an address", aszBytes, 4, 0);
	pReads = mpDialog->AddCheckBox("Stop when read too", false);
	if (mpDialog->Show(IDE_DEBUG_DIALOG_WIDTH))
	{
		szWhere.Init(pcWhere->GetText());
		szWhere.StripWhitespace();
		bResult = BreakOnData(szWhere.Text(), (uint32)atoi(aszBytes[pBytes->GetSelected()]), pReads->IsTicked());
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
bool CIDEBreakpoints::BreakOnData(const char* szWhere, uint32 uiBytes, bool bReads)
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
		mpcDebugger->GetClient()->AppendAddress(&szName, uiAddress);
		AddDataBreakpoint(szName.Text(), uiAddress, uiBytes, mpcDebugger->GetDataBreakpointSpace(), DEBUG_PROCESS_ANY, bReads);
		szName.Kill();
		return true;
	}

	sRoot.szName.Init(szWhere);
	sRoot.szError.Init();
	mpcContent->GetDebugging()->GetStop()->Evaluate(szWhere, &sRoot);
	bResult = sRoot.bValue && mpcContent->GetDebugging()->GetStop()->AddDataBreakpoint(szWhere, &sRoot.sValue, bReads);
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
// New Data Breakpoint is there while the emulator takes data breakpoints.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBreakpoints::CanBreakOnData(void)
{
	return mpcDebugger && mpcDebugger->CanBreakOnData();
}


//////////////////////////////////////////////////////////////////////////
//
// For checking: each source breakpoint, the line it is bound to and its
// addresses ("Breakpoint: File.cpp:12 -> 12 at $012345"), then each of
// the debugger's breakpoints by address, a bp: step's and a source
// breakpoint's ("Address breakpoint: $012345").
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpoints::PrintBreakpoints(void)
{
	SIDESourceBreakpoint*	psBreakpoint;
	CFileUtil				cFileUtil;
	CChars					szName;
	CChars					szDirectory;
	size					i;
	size					j;

	for (i = 0; i < NumSourceBreakpoints(); i++)
	{
		psBreakpoint = GetSourceBreakpoint(i);
		szName.Init();
		szDirectory.Init();
		cFileUtil.SplitPath(psBreakpoint->szFile.Text(), &szName, &szDirectory);
		printf("Breakpoint: %s:%u -> %u at", szName.Text(), (unsigned int)psBreakpoint->uiLine, (unsigned int)psBreakpoint->uiBoundLine);
		for (j = 0; j < psBreakpoint->auiAddresses.NumElements(); j++)
		{
			printf(" $%06X", (unsigned int)psBreakpoint->auiAddresses.GetValue(j));
		}
		printf("%s\n", psBreakpoint->bEnabled ? "" : " (disabled)");
		szDirectory.Kill();
		szName.Kill();
	}
	for (i = 0; i < NumBreakpoints(); i++)
	{
		printf("Address breakpoint: $%06X%s\n", (unsigned int)GetBreakpoint(i)->uiAddress, GetBreakpoint(i)->bEnabled ? "" : " (disabled)");
	}
	printf("Source breakpoints: %d\n", (int)NumSourceBreakpoints());
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// The per-user file's part that is the breakpoints': the source ones.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpoints::WriteUser(CXMLWriter* pcWriter)
{
	WriteSourceBreakpoints(pcWriter);
}


void CIDEBreakpoints::ReadUser(CMarkupTag* pcRoot)
{
	ReadSourceBreakpoints(pcRoot);
}


//////////////////////////////////////////////////////////////////////////
//
// A source breakpoint's line (1 based) moved by an edit of its file:
// lines put in above it, or at its line's start, move it down; lines
// taken out above it move it up.  A line taken out whole takes it with
// it: false.  Its line joined to the one before (the line
// feed before it taken out) takes it to that line.  A change with no edit
// (the file's edits thrown away) puts it where its line is in the file
// as saved.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBreakpoints::AdjustLine(uint32* puiLine, SIDEPlaceChange* psChange)
{
	int32	iLine;
	int32	iColumn;
	int32	iChangeLine;
	int32	iLines;

	iLine = (int32)*puiLine - 1;
	if (psChange->psChange == NULL)
	{
		iColumn = 0;
		AdjustIDEPlace(&iLine, &iColumn, psChange);
		*puiLine = (uint32)(iLine + 1);
		return true;
	}
	iChangeLine = (int32)psChange->psChange->uiLine;
	iLines = (int32)psChange->psChange->uiLines;
	if (psChange->psChange->eChange == TDC_Inserted)
	{
		if ((iLine > iChangeLine) || ((iLine == iChangeLine) && psChange->psChange->bLineStart))
		{
			iLine += iLines;
		}
	}
	else if (iLines > 0)
	{
		if (psChange->psChange->bLineStart)
		{
			//Whole lines taken out: iChangeLine up to the one before iChangeLine + iLines.
			if (iLine >= iChangeLine + iLines)
			{
				iLine -= iLines;
			}
			else if (iLine >= iChangeLine)
			{
				return false;
			}
		}
		else if (iLine > iChangeLine + iLines)
		{
			iLine -= iLines;
		}
		else if (iLine == iChangeLine + iLines)
		{
			iLine = iChangeLine;  //What is left of its line is joined to the change's.
		}
		else if (iLine > iChangeLine)
		{
			return false;
		}
	}
	*puiLine = (uint32)(iLine + 1);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// An edit of an open file (CIDEDocumentAnchors::AdjustPlaces): its source
// breakpoints follow their lines, and those whose lines were taken out go,
// kept to be put back by an undo of the edit.  The program a session is
// running wasn't built from the edited text, so its addresses stay as they
// were bound; the next build binds them again.  Two on one line are one.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpoints::AdjustPlaces(const char* szFile, SIDEPlaceChange* psChange)
{
	SIDESourceBreakpoint*	psBreakpoint;
	SIDERemovedBreakpoint*	psRemoved;
	Ptr<CIDEEditorTab>		pTab;
	uint32					uiWas;
	uint32					uiBound;
	size					i;
	bool					bChanged;
	bool					bRemoved;

	bChanged = false;
	bRemoved = false;
	for (i = masSourceBreakpoints.NumElements(); i-- > 0;)
	{
		psBreakpoint = masSourceBreakpoints.Get(i);
		if (!psBreakpoint->szFile.EqualsIgnoreCase(szFile))
		{
			continue;
		}
		uiWas = psBreakpoint->uiLine;
		if (!AdjustLine(&psBreakpoint->uiLine, psChange))
		{
			if (masRemoved.NumElements() == IDE_REMOVED_BREAKPOINTS)
			{
				KillRemoved(0);
			}
			psRemoved = masRemoved.Add();
			psRemoved->szFile.Init(psBreakpoint->szFile);
			psRemoved->uiLine = uiWas;
			psRemoved->bEnabled = psBreakpoint->bEnabled;
			psRemoved->uiState = 0;
			psRemoved->bStamped = false;
			RemoveSourceBreakpointAt(i);
			bChanged = true;
			bRemoved = true;
			continue;
		}
		if (psBreakpoint->uiBoundLine != 0)
		{
			uiBound = psBreakpoint->uiBoundLine;
			if (AdjustLine(&uiBound, psChange))
			{
				psBreakpoint->uiBoundLine = uiBound;
			}
		}
		if (psBreakpoint->uiLine != uiWas)
		{
			bChanged = true;
			if (FindSourceBreakpoint(psBreakpoint->szFile.Text(), psBreakpoint->uiLine) != psBreakpoint)
			{
				RemoveSourceBreakpointAt(i);
				bRemoved = true;
			}
		}
	}
	if (bChanged)
	{
		pTab = mpcContent->GetDocuments()->FindTab(szFile);
		if (pTab.IsNotNull())
		{
			ShowGutter(pTab);
		}
		mpcContent->GetUserFile()->Changed();
	}
	if (bRemoved)
	{
		Changed();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An editor's undo history changed: an edit kept stamps the breakpoints
// its text change took out with the state before it (an edit merged into
// the one before, with the state before that); an undo back to a state
// puts back the breakpoints taken out from it, on their lines then.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpoints::EditorUndoChanged(CTextArea* pcEditor, STextUndoChange* psUndo)
{
	Ptr<CIDEEditorTab>		pTab;
	SIDERemovedBreakpoint*	psRemoved;
	size					uiState;
	size					i;
	bool					bPut;

	pTab = mpcContent->GetDocuments()->FindTab(pcEditor);
	if (pTab.IsNull())
	{
		return;
	}
	if ((psUndo->eChange == TUC_Kept) || (psUndo->eChange == TUC_Redone))
	{
		mszGroupFile.Set(pTab->GetFileName());
		muiGroupStart = psUndo->uiIdBefore;
	}
	if (psUndo->eChange != TUC_Undone)
	{
		uiState = ((psUndo->eChange == TUC_Merged) && mszGroupFile.EqualsIgnoreCase(pTab->GetFileName())) ? muiGroupStart : psUndo->uiIdBefore;
		for (i = 0; i < masRemoved.NumElements(); i++)
		{
			psRemoved = masRemoved.Get(i);
			if (!psRemoved->bStamped && psRemoved->szFile.EqualsIgnoreCase(pTab->GetFileName()))
			{
				psRemoved->uiState = uiState;
				psRemoved->bStamped = true;
			}
		}
		return;
	}

	bPut = false;
	for (i = masRemoved.NumElements(); i-- > 0;)
	{
		psRemoved = masRemoved.Get(i);
		if (psRemoved->bStamped && (psRemoved->uiState == psUndo->uiIdAfter) && psRemoved->szFile.EqualsIgnoreCase(pTab->GetFileName()))
		{
			if (FindSourceBreakpoint(psRemoved->szFile.Text(), psRemoved->uiLine) == NULL)
			{
				AddSourceBreakpoint(psRemoved->szFile.Text(), psRemoved->uiLine, psRemoved->bEnabled);
			}
			KillRemoved(i);
			bPut = true;
		}
	}
	if (bPut)
	{
		ShowGutter(pTab);
		mpcContent->GetUserFile()->Changed();
	}
}


void CIDEBreakpoints::KillRemoved(size uiIndex)
{
	masRemoved.Get(uiIndex)->szFile.Kill();
	masRemoved.RemoveAt(uiIndex);
}
