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
#ifndef __IDE_PROFILER_H__
#define __IDE_PROFILER_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayInt.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "WindowLib/DockManager.h"
#include "WindowLib/TabbedContainer.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/ComboBox.h"
#include "WindowLib/TreeTable.h"
#include "WindowLib/MenuContainer.h"
#include "WindowLib/CodeEditor.h"
#include "AssemblerLib/AsmProfile.h"
#include "IDEFeature.h"


//How the Functions tab is sorted.
enum EIDEProfilerSort
{
	IPS_Name,
	IPS_OwnCycles,
	IPS_TotalCycles,
	IPS_Calls,
	IPS_NumSorts
};


class CIDEEditorTab;


//The Profiler tool window, as IntelliJ IDEA's: what a profile measured (CAsmProfile, a configuration's profile file),
//shown when a profiled run ends (CIDEDebugging::SaveProfile) or by Show Profile.  Its Functions tab lists each function
//with its own cycles (its lines' and the runtime's they called), its cycles with its callees' and its calls, most own
//cycles first; its context menu sorts by any column.  Its Call Tree tab is the calls by the path that made them, each
//node's children most cycles first.  A double click (or enter) on a function goes to its first measured line.  While
//the window is open each editor's lines have their cycles in the gutter (CCodeEditor::SetLineNote), all the functions'
//code on the line added; closed, they go.  A function is named by its label, the C++ name read from it
//("_Sum__FP8CCounteri" is Sum, "_CClass__M" CClass::M).
//
//A box above the tabs has the profiles a profiled run wrote (ShowFiles): the startup program's first, then each
//coprocessor program's (HCP65's Kernal/CoprocessorDebugPlan.txt P4); the tabs and the notes are of the one chosen.
//Design page: Docs/ide/design/debugger.md
class CIDEProfiler : public CIDEFeature
{
CONSTRUCTABLE(CIDEProfiler);
DESTRUCTABLE(CIDEProfiler);
protected:
	Ptr<CTabbedContainer>	mpTabs;
	Ptr<CTreeTable>			mpFunctions;
	Ptr<CTreeTable>			mpCallTree;
	Ptr<CTabComponent>		mpFunctionsTab;
	Ptr<CTabComponent>		mpCallTreeTab;
	Ptr<CMenuContainer>		mpMenu;
	Ptr<CDockPane>			mpTool;
	Ptr<CComboBox>			mpChooser;		//The profiles (maszFiles), the one shown chosen.
	Ptr<CGridContainer>		mpPanel;		//The box over the tabs.
	CAsmProfile				mcProfile;
	bool					mbProfile;		//A profile is shown.
	CChars					mszFile;		//Its file,
	CArrayChars				maszFiles;		//of these, the box's.
	CArrayChars				maszLabels;		//The functions, by the Functions tab's node.
	CArrayChars				maszTreeLabels;	//Each Call Tree node's function's label.
	CArrayChars				maszNoteFiles;	//The files with lines measured, and each one's
	CArrayChars				maszNotes;		//notes, a line each, "\n" between.
	CArrayChars				maszNoted;		//The editors' files given notes, while the window is open.
	EIDEProfilerSort		meSort;

public:
	void				Init(CIDEContent* pcContent);
	void				Class(void) override;
	void				Free(void) override;

	void				CreatePane(SDockPlace* psPlace);
	bool				Show(const char* szFile);
	bool				ShowFiles(CArrayChars* paszFiles);
	bool				Choose(size uiFile);
	size				NumFiles(void) const;
	bool				Update(void);
	void				Sort(EIDEProfilerSort eSort);
	bool				JumpToFunction(const char* szLabel);
	void				Print(CChars* pszDest);
	Ptr<CDockPane>		GetTool(void) const;
	bool				IsShowing(void);

	static bool			IsParameters(const char* sz);
	static void			GetFunctionName(const char* szLabel, CChars* pszDest);
	static void			AppendCycles(CChars* pszDest, uint64 ulliCycles);

protected:
	bool				ShowProfile(void);
	bool				ShowFile(size uiFile);
	void				FileChosen(void);
	void				FillFunctions(void);
	void				FillCallTree(void);
	void				AddTreeChildren(int32 iNode, uint32 uiProfileNode);
	void				MakeNotes(void);
	void				ShowNotes(bool bShown);
	bool				HasNotes(Ptr<CCodeEditor> pEditor, const char* szNotes);
	bool				FindFirstLine(const char* szLabel, CChars* pszFile, int32* piLine);
	void				FunctionActivated(void);
	void				CallTreeActivated(void);
	void				MenuOpening(CMenuContainer* pcMenu);
	void				MenuItemClicked(CMenuItem* pcItem);
	int32				FirstChild(Ptr<CTreeTable> pTable, int32 iNode);
	int32				NextSibling(Ptr<CTreeTable> pTable, int32 iNode);
	void				PrintTree(CChars* pszDest, int32 iNode, int32 iDepth);
};


#endif // __IDE_PROFILER_H__

