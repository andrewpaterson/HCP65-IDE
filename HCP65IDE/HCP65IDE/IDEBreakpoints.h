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
#ifndef __IDE_BREAKPOINTS_H__
#define __IDE_BREAKPOINTS_H__
#include "BaseLib/MarkupTag.h"
#include "BaseLib/XMLWriter.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "WindowLib/CodeEditor.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/Dialog.h"
#include "IDEFeature.h"
#include "IDEDebugger.h"
#include "IDEUserFile.h"


struct SIDECaretContext;
struct SIDEPlaceChange;
struct STextUndoChange;
class CIDEEditorTab;
class CTextArea;


#define IDE_REMOVED_BREAKPOINTS	64	//The most breakpoints kept to put back when the edit that took their lines out is undone.


//A source breakpoint taken out with its line (the user's ruling): put back if the text goes back, by an
//undo, to the state it was in before that edit (uiState, once bStamped: its editor's undo id).
struct SIDERemovedBreakpoint
{
	CChars	szFile;
	uint32	uiLine;
	bool	bEnabled;
	size	uiState;
	bool	bStamped;
};


typedef CArrayTemplate<SIDERemovedBreakpoint>	CArrayIDERemovedBreakpoints;


class CIDEEditorTab;


//The breakpoints (the user's ruling: a feature with their model and their UI): at an address, on
//data, on a source file's line.  They outlive a debugging session (the data breakpoints but for theirs); CIDEDebugger
//sends them to the emulator whenever they change (BreakpointsChanged) and binds the source ones through its line
//tables (BindSourceBreakpoint).  Their UI is here too: the editors' glyph columns (ShowGutter; the debugger's arrows
//over them are CIDEDebugging's ShowArrows), F9 and the Debug menu's breakpoint commands, and their part of the per-user
//file.
class CIDEBreakpoints : public CIDEFeature, public CIDEUserPart
{
CONSTRUCTABLE(CIDEBreakpoints);
DESTRUCTABLE(CIDEBreakpoints);
protected:
	CIDEDebugger*				mpcDebugger;
	Ptr<CDialog>				mpDialog;  //New Data Breakpoint, while it's shown.
	CArrayIDEBreakpoints		masBreakpoints;
	CArrayIDEDataBreakpoints	masDataBreakpoints;
	CArrayIDESourceBreakpoints	masSourceBreakpoints;
	CArrayIDERemovedBreakpoints	masRemoved;
	CChars						mszGroupFile;  //The file whose undo group began at muiGroupStart (an edit kept, not merged).
	size						muiGroupStart;

public:
	void					Init(CIDEContent* pcContent);
	void					Class(void) override;
	void					Free(void) override;

	void					SetDebugger(CIDEDebugger* pcDebugger);
	bool					ToggleBreakpoint(uint32 uiAddress);
	bool					AddBreakpoint(uint32 uiAddress);
	void					DeleteAllBreakpoints(void);
	size					NumBreakpoints(void) const;
	SIDEBreakpoint*			GetBreakpoint(size uiIndex);
	SIDEBreakpoint*			FindBreakpoint(uint32 uiAddress);
	SIDEDataBreakpoint*		AddDataBreakpoint(const char* szName, uint32 uiAddress, uint32 uiBytes, uint32 uiSpace, uint32 uiProcess, bool bReads);
	SIDEDataBreakpoint*		FindDataBreakpoint(uint32 uiAddress, uint32 uiSpace);
	void					RemoveDataBreakpoint(SIDEDataBreakpoint* psBreakpoint);
	bool					ToggleSourceBreakpoint(const char* szFile, uint32 uiLine);
	SIDESourceBreakpoint*	AddSourceBreakpoint(const char* szFile, uint32 uiLine, bool bEnabled);
	SIDESourceBreakpoint*	FindSourceBreakpoint(const char* szFile, uint32 uiLine);
	size					RenameSourceBreakpoints(const char* szFrom, const char* szTo);
	size					NumSourceBreakpoints(void) const;
	SIDESourceBreakpoint*	GetSourceBreakpoint(size uiIndex);
	void					WriteSourceBreakpoints(CXMLWriter* pcWriter);
	void					ReadSourceBreakpoints(CMarkupTag* pcRoot);
	void					RemoveSourceBreakpointAt(size uiIndex);
	void					BindSourceBreakpoints(void);
	size					NumDataBreakpoints(void) const;
	SIDEDataBreakpoint*		GetDataBreakpoint(size uiIndex);
	void					ClearDataBreakpoints(void);

	void					AddCommands(Ptr<CCommandSet> pCommands);
	void					ShowGutter(Ptr<CIDEEditorTab> pTab);
	void					ShowGlyphs(Ptr<CCodeEditor> pEditor, const char* szFile);
	void					ShowGutters(void);
	bool					ToggleLine(Ptr<CIDEEditorTab> pTab, size uiLine);
	void					GlyphClicked(CCodeEditor* pcEditor, size uiLine);
	bool					ClickGlyph(Ptr<CIDEEditorTab> pTab, size uiLine, bool bAlt);
	bool					DisableBreakpoint(void);
	bool					EnableBreakpoint(void);
	bool					CanDisableBreakpoint(void);
	bool					CanEnableBreakpoint(void);
	void					SetSourceEnabled(SIDESourceBreakpoint* psBreakpoint, bool bEnabled);
	void					SetAddressEnabled(SIDEBreakpoint* psBreakpoint, bool bEnabled);
	void					SetDataEnabled(SIDEDataBreakpoint* psBreakpoint, bool bEnabled);
	void					RemoveSourceBreakpoint(SIDESourceBreakpoint* psBreakpoint);
	void					RemoveAddressBreakpoint(SIDEBreakpoint* psBreakpoint);
	void					AddContextActions(SIDECaretContext* psContext);
	void					AdjustPlaces(const char* szFile, SIDEPlaceChange* psChange);
	void					EditorUndoChanged(CTextArea* pcEditor, STextUndoChange* psUndo);
	void					FileRenamed(const char* szFrom, const char* szTo);
	void					PrintBreakpoints(void);
	bool					ToggleBreakpoint(void);
	void					WriteUser(CXMLWriter* pcWriter) override;
	void					ReadUser(CMarkupTag* pcRoot) override;

protected:
	bool					ShowNewBreakpointDialog(void);
	bool					ShowNewDataBreakpointDialog(void);
	bool					BreakOnData(const char* szWhere, uint32 uiBytes, bool bReads);
	bool					CanBreakOnData(void);
	void					Changed(void);
	void					Bind(SIDESourceBreakpoint* psBreakpoint);
	void					FindCaretBreakpoint(SIDESourceBreakpoint** ppsSource, SIDEBreakpoint** ppsAddress);
	bool					SetCaretEnabled(bool bEnabled);
	bool					AdjustLine(uint32* puiLine, SIDEPlaceChange* psChange);
	void					KillRemoved(size uiIndex);
};


#endif // __IDE_BREAKPOINTS_H__
