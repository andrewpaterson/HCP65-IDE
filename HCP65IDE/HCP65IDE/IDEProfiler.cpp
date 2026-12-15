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
#include <string.h>
#include <ctype.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/HashSetString.h"
#include "CppCompilerLib/CPPMangler.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "IDEContent.h"
#include "IDEProfiler.h"


#define IDE_PROFILER_NAME_WIDTH		300
#define IDE_PROFILER_NUMBER_WIDTH	110


//The context menu's sorts, by EIDEProfilerSort.
static const char* gaszIDEProfilerSorts[IPS_NumSorts] = { "Sort by Name", "Sort by Own Cycles", "Sort by Total Cycles", "Sort by Calls" };


//A row of the functions' tab as FillFunctions sorts them: its label and the number it is sorted by.
struct SIDEProfileRow
{
	const char*	szLabel;
	uint64		ulliKey;
};
typedef CArrayTemplate<SIDEProfileRow>	CArrayIDEProfileRows;


//////////////////////////////////////////////////////////////////////////
//
// Two rows of the functions' tab: the greater number first, a tie by name.
//
//////////////////////////////////////////////////////////////////////////
static int CompareIDEProfileRows(const void* pvLeft, const void* pvRight)
{
	SIDEProfileRow*	psLeft;
	SIDEProfileRow*	psRight;

	psLeft = (SIDEProfileRow*)pvLeft;
	psRight = (SIDEProfileRow*)pvRight;
	if (psLeft->ulliKey != psRight->ulliKey)
	{
		return (psLeft->ulliKey > psRight->ulliKey) ? -1 : 1;
	}
	return StringCompare(psLeft->szLabel, psRight->szLabel);
}


//////////////////////////////////////////////////////////////////////////
//
// Two call tree nodes, by their numbers: the most cycles first (pvContext is
// the profile).
//
//////////////////////////////////////////////////////////////////////////
static int CompareIDEProfileTreeNodes(const void* pvLeft, const void* pvRight, void* pvContext)
{
	CAsmProfile*	pcProfile;
	uint64			ulliLeft;
	uint64			ulliRight;

	pcProfile = (CAsmProfile*)pvContext;
	ulliLeft = pcProfile->GetTreeNode((uint32)*((int*)pvLeft))->ulliCycles;
	ulliRight = pcProfile->GetTreeNode((uint32)*((int*)pvRight))->ulliCycles;
	return (ulliLeft > ulliRight) ? -1 : ((ulliLeft < ulliRight) ? 1 : 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEProfiler::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mcProfile.Init();
	mbProfile = false;
	mszFile.Init();
	maszFiles.Init();
	maszLabels.Init();
	maszTreeLabels.Init();
	maszNoteFiles.Init();
	maszNotes.Init();
	maszNoted.Init();
	meSort = IPS_OwnCycles;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEProfiler::Class(void)
{
	CIDEFeature::Class();
	M_Pointer(mpTabs);
	M_Pointer(mpFunctions);
	M_Pointer(mpCallTree);
	M_Pointer(mpFunctionsTab);
	M_Pointer(mpCallTreeTab);
	M_Pointer(mpMenu);
	M_Pointer(mpTool);
	M_Pointer(mpChooser);
	M_Pointer(mpPanel);
	U_Unknown(CAsmProfile, mcProfile);
	U_Bool(mbProfile);
	U_String(mszFile);
	U_Unknown(CArrayChars, maszFiles);
	U_Unknown(CArrayChars, maszLabels);
	U_Unknown(CArrayChars, maszTreeLabels);
	U_Unknown(CArrayChars, maszNoteFiles);
	U_Unknown(CArrayChars, maszNotes);
	U_Unknown(CArrayChars, maszNoted);
	U_Enum(meSort);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEProfiler::Free(void)
{
	maszNoted.Kill();
	maszNotes.Kill();
	maszNoteFiles.Kill();
	maszTreeLabels.Kill();
	maszLabels.Kill();
	maszFiles.Kill();
	mszFile.Kill();
	mcProfile.Kill();
	if (mpChooser.IsNotNull())
	{
		mpChooser->GetSelectionEvent()->Remove(this);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The Profiler tool window, put at psPlace: the Functions and Call Tree
// tabs, each a table of the cycles.
//
//////////////////////////////////////////////////////////////////////////
void CIDEProfiler::CreatePane(SDockPlace* psPlace)
{
	OMallocHeld<CTreeTable>(mpFunctions, mpcContent->GetWindow(), mpcContent->GetTheme());
	mpFunctions->AddColumn("Function", IDE_PROFILER_NAME_WIDTH);
	mpFunctions->AddColumn("Own Cycles", IDE_PROFILER_NUMBER_WIDTH);
	mpFunctions->AddColumn("Total Cycles", IDE_PROFILER_NUMBER_WIDTH);
	mpFunctions->AddColumn("Calls", IDE_PROFILER_NUMBER_WIDTH);
	mpFunctions->GetTree()->GetActivationEvent()->Add(this, &CIDEProfiler::FunctionActivated);
	OMallocHeld<CMenuContainer>(mpMenu, mpcContent->GetWindow(), mpcContent->GetTheme());
	mpMenu->GetOpeningEvent()->Add(this, &CIDEProfiler::MenuOpening);
	mpMenu->GetItemClickEvent()->Add(this, &CIDEProfiler::MenuItemClicked);
	mpFunctions->SetContextMenu(mpMenu);

	OMallocHeld<CTreeTable>(mpCallTree, mpcContent->GetWindow(), mpcContent->GetTheme());
	mpCallTree->AddColumn("Call Tree", IDE_PROFILER_NAME_WIDTH);
	mpCallTree->AddColumn("Total Cycles", IDE_PROFILER_NUMBER_WIDTH);
	mpCallTree->AddColumn("Own Cycles", IDE_PROFILER_NUMBER_WIDTH);
	mpCallTree->AddColumn("Calls", IDE_PROFILER_NUMBER_WIDTH);
	mpCallTree->GetTree()->SetActivationToggles(false);
	mpCallTree->GetTree()->GetActivationEvent()->Add(this, &CIDEProfiler::CallTreeActivated);

	OMallocHeld<CTabbedContainer>(mpTabs, mpcContent->GetWindow(), mpcContent->GetTheme());
	mpTabs->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpFunctionsTab = mpTabs->AddTab("Functions", mpFunctions);
	mpCallTreeTab = mpTabs->AddTab("Call Tree", mpCallTree);
	mpTabs->Select(mpFunctionsTab);

	OMallocHeld<CComboBox>(mpChooser, mpcContent->GetWindow(), mpcContent->GetTheme());
	mpChooser->SetAlignment(CSH_Left, CSV_Center);
	mpChooser->GetSelectionEvent()->Add(this, &CIDEProfiler::FileChosen);
	OMallocHeld<CGridContainer>(mpPanel, mpcContent->GetWindow());
	mpPanel->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpPanel->AddComponent(mpChooser, 0, 0, 1, 1, 1, 0);
	mpPanel->AddComponent(mpTabs, 0, 1, 1, 1, 1, 1);
	mpTool = mpcContent->GetDock()->AddPane(IDE_PROFILER_ID, "Profiler", NULL, mpPanel, DPK_Tool, psPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// The profile in szFile shown, alone in the box, and the window opened.
// False, the status line saying so, if it isn't there or can't be read.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEProfiler::Show(const char* szFile)
{
	CArrayChars	aszFiles;
	bool		bResult;

	aszFiles.Init();
	aszFiles.Add(szFile);
	bResult = ShowFiles(&aszFiles);
	aszFiles.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The profiles in paszFiles in the box, the first shown (Show), as a
// profiled run that counted coprocessor programs too wrote them.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEProfiler::ShowFiles(CArrayChars* paszFiles)
{
	CFileUtil	cFileUtil;
	CChars		szName;
	CChars		szDirectory;
	size		i;

	maszFiles.ReInit();
	for (i = 0; i < paszFiles->NumElements(); i++)
	{
		maszFiles.Add(paszFiles->GetText(i));
	}
	if (mpChooser.IsNotNull())
	{
		szName.Init();
		szDirectory.Init();
		mpChooser->RemoveAllItems();
		for (i = 0; i < maszFiles.NumElements(); i++)
		{
			szName.Clear();
			szDirectory.Clear();
			cFileUtil.SplitPath(maszFiles.GetText(i), &szName, &szDirectory);
			mpChooser->AddItem(szName.Text());
		}
		mpChooser->Select(0);
		szDirectory.Kill();
		szName.Kill();
	}
	return ShowFile(0);
}


//////////////////////////////////////////////////////////////////////////
//
// Profile uiFile of the box's chosen, as choosing it in the box does.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEProfiler::Choose(size uiFile)
{
	if (uiFile >= maszFiles.NumElements())
	{
		return false;
	}
	if (mpChooser.IsNotNull())
	{
		mpChooser->Select((int32)uiFile);
	}
	return ShowFile(uiFile);
}


size CIDEProfiler::NumFiles(void) const { return maszFiles.NumElements(); }


//////////////////////////////////////////////////////////////////////////
//
// The box's choice changed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEProfiler::FileChosen(void)
{
	if ((mpChooser->GetSelected() >= 0) && ((size)mpChooser->GetSelected() < maszFiles.NumElements()))
	{
		ShowFile((size)mpChooser->GetSelected());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The box's profile uiFile shown, and the window opened.  False, the
// status line saying so, if it isn't there or can't be read.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEProfiler::ShowFile(size uiFile)
{
	CFileUtil	cFileUtil;
	CChars		szStatus;
	const char*	szFile;

	szFile = maszFiles.GetText(uiFile);
	ShowNotes(false);
	mcProfile.Kill();
	mcProfile.Init();
	mbProfile = false;
	mszFile.Set(szFile);
	szStatus.Init();
	if (!cFileUtil.Exists(szFile))
	{
		szStatus.Set("There is no profile: ");
		mpcContent->GetPaths()->AppendShown(&szStatus, szFile);
		szStatus.Append(" isn't there.");
	}
	else if (!mcProfile.Read(szFile))
	{
		szStatus.Set("Could not read the profile ");
		mpcContent->GetPaths()->AppendShown(&szStatus, szFile);
		szStatus.Append('.');
	}
	else
	{
		mbProfile = true;
	}
	if (!szStatus.Empty())
	{
		mpcContent->ShowStatus(szStatus.Text());
	}
	szStatus.Kill();
	ShowProfile();
	if (mbProfile)
	{
		mpcContent->GetDock()->Show(mpTool);
		Update();
	}
	return mbProfile;
}


//////////////////////////////////////////////////////////////////////////
//
// Both tabs made again from the profile (empty without one), and the
// lines' notes worked out.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEProfiler::ShowProfile(void)
{
	FillFunctions();
	FillCallTree();
	MakeNotes();
	return mbProfile;
}


//////////////////////////////////////////////////////////////////////////
//
// A row for each function, in meSort's order (numbers the most first,
// names alphabetically, a tie by name).
//
//////////////////////////////////////////////////////////////////////////
void CIDEProfiler::FillFunctions(void)
{
	CArrayChars				aszLabels;
	CArrayIDEProfileRows	asRows;
	SIDEProfileRow*			psRow;
	SAsmFunctionProfile*	psA;
	CChars					sz;
	size					i;
	int32					iNode;

	mpFunctions->GetTree()->RemoveAllNodes();
	maszLabels.ReInit();
	if (!mbProfile)
	{
		return;
	}
	aszLabels.Init();
	mcProfile.GetLabels(&aszLabels);

	//Each function's number looked up once, then sorted.
	asRows.Init();
	for (i = 0; i < aszLabels.NumElements(); i++)
	{
		psA = mcProfile.Get(aszLabels.GetText(i));
		psRow = asRows.Add();
		psRow->szLabel = aszLabels.GetText(i);
		switch (meSort)
		{
		case IPS_OwnCycles:		psRow->ulliKey = psA->ulliCycles;		break;
		case IPS_TotalCycles:	psRow->ulliKey = psA->ulliTotalCycles;	break;
		case IPS_Calls:			psRow->ulliKey = psA->ulliCalls;		break;
		default:				psRow->ulliKey = 0;						break;
		}
	}
	asRows.QuickSort(&CompareIDEProfileRows);
	for (i = 0; i < asRows.NumElements(); i++)
	{
		maszLabels.Add(asRows.Get(i)->szLabel);
	}
	asRows.Kill();
	aszLabels.Kill();

	sz.Init();
	for (i = 0; i < maszLabels.NumElements(); i++)
	{
		psA = mcProfile.Get(maszLabels.GetText(i));
		sz.Clear();
		GetFunctionName(maszLabels.GetText(i), &sz);
		iNode = mpFunctions->GetTree()->AddNode(TREE_NO_NODE, sz.Text(), NULL, (int64)i);
		sz.Clear();
		sz.Append(psA->ulliCycles);
		mpFunctions->SetCellText(iNode, 1, sz.Text());
		sz.Clear();
		sz.Append(psA->ulliTotalCycles);
		mpFunctions->SetCellText(iNode, 2, sz.Text());
		sz.Clear();
		sz.Append(psA->ulliCalls);
		mpFunctions->SetCellText(iNode, 3, sz.Text());
	}
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The call tree's nodes under the root, open to the depth of the first
// call made (the start-up's, then main's).
//
//////////////////////////////////////////////////////////////////////////
void CIDEProfiler::FillCallTree(void)
{
	int32	iNode;

	mpCallTree->GetTree()->RemoveAllNodes();
	maszTreeLabels.ReInit();
	if (!mbProfile || (mcProfile.NumTreeNodes() == 0))
	{
		return;
	}
	AddTreeChildren(TREE_NO_NODE, ASM_TREE_ROOT);

	//Open down the hottest path a few calls, as IntelliJ IDEA opens its tree to where the time goes.
	for (iNode = FirstChild(mpCallTree, TREE_NO_NODE); iNode >= 0; iNode = FirstChild(mpCallTree, iNode))
	{
		if (!mpCallTree->GetTree()->HasChildren(iNode) || (mpCallTree->GetTree()->GetNodeDepth(iNode) >= 3))
		{
			break;
		}
		mpCallTree->GetTree()->SetExpanded(iNode, true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The profile's node's children under iNode (TREE_NO_NODE for the top), the most
// cycles first, and theirs.
//
//////////////////////////////////////////////////////////////////////////
void CIDEProfiler::AddTreeChildren(int32 iNode, uint32 uiProfileNode)
{
	CArrayInt				aiChildren;
	SAsmCallTreeNode*		psChild;
	int32					iChild;
	size					i;
	int32					iAdded;
	CChars					sz;
	const char*				szLabel;

	aiChildren.Init();
	for (iChild = mcProfile.GetTreeNode(uiProfileNode)->iFirstChild; iChild >= 0; iChild = psChild->iNext)
	{
		psChild = mcProfile.GetTreeNode((uint32)iChild);
		if ((psChild->ulliCalls == 0) && (psChild->ulliCycles == 0))
		{
			continue;
		}
		aiChildren.Add(iChild);
	}
	//Stable: children of one number keep the profile's order.
	aiChildren.TimSort(&CompareIDEProfileTreeNodes, &mcProfile);

	sz.Init();
	for (i = 0; i < aiChildren.NumElements(); i++)
	{
		psChild = mcProfile.GetTreeNode((uint32)aiChildren.GetValue(i));
		szLabel = mcProfile.GetTreeLabel(psChild->uiLabel);
		sz.Clear();
		GetFunctionName(szLabel, &sz);
		iAdded = mpCallTree->GetTree()->AddNode(iNode, sz.Text(), NULL, (int64)maszTreeLabels.NumElements());
		maszTreeLabels.Add(szLabel);
		sz.Clear();
		sz.Append(psChild->ulliCycles);
		mpCallTree->SetCellText(iAdded, 1, sz.Text());
		sz.Clear();
		sz.Append(psChild->ulliOwnCycles);
		mpCallTree->SetCellText(iAdded, 2, sz.Text());
		sz.Clear();
		sz.Append(psChild->ulliCalls);
		mpCallTree->SetCellText(iAdded, 3, sz.Text());
		AddTreeChildren(iAdded, (uint32)aiChildren.GetValue(i));
	}
	sz.Kill();
	aiChildren.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A profile's line key ("label\tline\tfile"): its file, and its line in
// *puiLine.  NULL if it isn't one.
//
//////////////////////////////////////////////////////////////////////////
static const char* SplitIDEProfileLineKey(const char* szKey, size* puiLine)
{
	const char*	szLine;
	const char*	szFile;

	szLine = strchr(szKey, '\t');
	szFile = szLine ? strchr(szLine + 1, '\t') : NULL;
	if (!szFile)
	{
		return NULL;
	}
	*puiLine = (size)atoi(szLine + 1);
	return szFile + 1;
}


//////////////////////////////////////////////////////////////////////////
//
// Each measured line's cycles (its code's in every function, and the
// runtime's it called), by file: a note a line (AppendCycles), "" for a
// line with none.  Two passes over the lines: each file numbered as it is
// first named and its last measured line found, then each line's cycles
// added into its file's run of one array (each file's lines walked again
// for every file took 5 s of the 6 of TestBaseLib's W65C816 profile:
// 572 files, 78,245 lines; ExistingFacilitiesPlan.txt item 29).
//
//////////////////////////////////////////////////////////////////////////
void CIDEProfiler::MakeNotes(void)
{
	CArrayChars							aszKeys;
	CHashSetString<>					cFiles;
	CArrayInt							aiLast;
	CArrayInt							aiStart;
	CArrayTemplatePrimitive<uint64>		aulliCycles;
	SAsmLineProfile*					psLine;
	const char*							szKey;
	const char*							szFile;
	size								i;
	size								uiFile;
	size								uiLine;
	size								uiLast;
	size								uiStart;
	CChars								szNotes;

	maszNoteFiles.ReInit();
	maszNotes.ReInit();
	if (!mbProfile)
	{
		return;
	}
	aszKeys.Init();
	mcProfile.GetLineKeys(&aszKeys);

	cFiles.Init();
	aiLast.Init();
	for (i = 0; i < aszKeys.NumElements(); i++)
	{
		szKey = aszKeys.GetText(i);
		szFile = SplitIDEProfileLineKey(szKey, &uiLine);
		if (!szFile)
		{
			continue;
		}
		uiFile = (size)cFiles.FindOrAddIndex(szFile);
		if (uiFile == aiLast.NumElements())
		{
			aiLast.Add(0);
		}
		if ((uiLine > (size)aiLast.GetValue(uiFile)) && (mcProfile.GetLine(szKey) != NULL))
		{
			aiLast.SetValue(uiFile, (int)uiLine);
		}
	}

	aiStart.Init();
	uiStart = 0;
	for (uiFile = 0; uiFile < aiLast.NumElements(); uiFile++)
	{
		aiStart.Add((int)uiStart);
		uiStart += (size)aiLast.GetValue(uiFile);
	}
	aulliCycles.Init();
	for (i = 0; i < uiStart; i++)
	{
		aulliCycles.Add(0);
	}
	for (i = 0; i < aszKeys.NumElements(); i++)
	{
		szKey = aszKeys.GetText(i);
		szFile = SplitIDEProfileLineKey(szKey, &uiLine);
		psLine = szFile ? mcProfile.GetLine(szKey) : NULL;
		if ((uiLine == 0) || (psLine == NULL))
		{
			continue;
		}
		uiFile = (size)cFiles.FindOrAddIndex(szFile);
		*aulliCycles.Get((size)aiStart.GetValue(uiFile) + uiLine - 1) += psLine->ulliCycles + psLine->ulliRuntimeCycles;
	}

	szNotes.Init();
	for (uiFile = 0; uiFile < aiLast.NumElements(); uiFile++)
	{
		szNotes.Clear();
		uiStart = (size)aiStart.GetValue(uiFile);
		uiLast = (size)aiLast.GetValue(uiFile);
		for (uiLine = 0; uiLine < uiLast; uiLine++)
		{
			if (aulliCycles.GetValue(uiStart + uiLine) > 0)
			{
				AppendCycles(&szNotes, aulliCycles.GetValue(uiStart + uiLine));
			}
			if (uiLine + 1 < uiLast)
			{
				szNotes.Append('\n');
			}
		}
		maszNoteFiles.Add(cFiles.GetKey(uiFile));
		maszNotes.Add(szNotes.Text());
	}
	szNotes.Kill();
	aulliCycles.Kill();
	aiStart.Kill();
	aiLast.Kill();
	cFiles.Kill();
	aszKeys.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// While the window is open (and has a profile) each editor's lines have
// their notes; once it closes they go.  True if any editor changed.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEProfiler::Update(void)
{
	bool	bShown;
	size	uiNoted;

	bShown = IsShowing();
	uiNoted = maszNoted.NumElements();
	if (!bShown && (uiNoted == 0))
	{
		return false;
	}
	ShowNotes(bShown);
	return uiNoted != maszNoted.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// The editors given their files' notes (bShown, those not given them
// already), or the notes taken off those that have them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEProfiler::ShowNotes(bool bShown)
{
	CFileUtil			cFileUtil;
	CChars				szNoteFile;
	Ptr<CIDEEditorTab>	pTab;
	Ptr<CCodeEditor>	pEditor;
	CChars				szFile;
	const char*			szNotes;
	const char*			szEnd;
	size				i;
	size				uiTab;
	size				uiLine;
	size				uiFile;
	CChars				szNote;

	szFile.Init();
	szNote.Init();
	szNoteFile.Init();
	for (uiTab = 0; uiTab < mpcContent->GetDocuments()->NumTabs(); uiTab++)
	{
		pTab = mpcContent->GetDocuments()->GetTab(uiTab);
		pEditor = pTab->GetCodeEditor();
		if (pEditor.IsNull() || (pTab->GetFileName() == NULL))
		{
			continue;
		}
		szFile.Set(pTab->GetFileName());
		cFileUtil.FullPath(&szFile);
		uiFile = maszNoted.GetIndex(szFile.Text());
		if (!bShown)
		{
			if (uiFile != ARRAY_ELEMENT_NOT_FOUND)
			{
				pEditor->ClearLineNotes();
				maszNoted.Remove(uiFile);
			}
			continue;
		}

		//The file's notes, if the profile measured it.
		szNotes = NULL;
		for (i = 0; i < maszNoteFiles.NumElements(); i++)
		{
			szNoteFile.Set(maszNoteFiles.GetText(i));
			cFileUtil.FixSeparators(&szNoteFile);
			cFileUtil.FullPath(&szNoteFile);
			if (szNoteFile.Equals(szFile.Text()))
			{
				szNotes = maszNotes.GetText(i);
				break;
			}
		}

		//Given already, unless its editor was closed and opened again since (it has none of them).
		if (uiFile != ARRAY_ELEMENT_NOT_FOUND)
		{
			if (!szNotes || HasNotes(pEditor, szNotes))
			{
				continue;
			}
		}
		else
		{
			maszNoted.Add(szFile.Text());
		}
		pEditor->ClearLineNotes();
		if (szNotes)
		{
			for (uiLine = 0; szNotes && (szNotes[0] != '\0' || uiLine == 0); uiLine++)
			{
				szEnd = strchr(szNotes, '\n');
				szNote.Set("");
				szNote.Append(szNotes, (int)(szEnd ? (szEnd - szNotes) : strlen(szNotes)));
				pEditor->SetLineNote(uiLine, szNote.Text());
				szNotes = szEnd ? szEnd + 1 : NULL;
			}
		}
	}
	if (!bShown)
	{
		maszNoted.ReInit();
	}
	szNoteFile.Kill();
	szNote.Kill();
	szFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the editor shows the first of szNotes' notes ("\n" between
// lines): it was given them and hasn't been opened again since.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEProfiler::HasNotes(Ptr<CCodeEditor> pEditor, const char* szNotes)
{
	size	uiLine;

	for (uiLine = 0; (*szNotes == '\n') || (*szNotes == '\0'); uiLine++)
	{
		if (*szNotes == '\0')
		{
			return true;
		}
		szNotes++;
	}
	return pEditor->GetLineNote(uiLine)[0] != '\0';
}


//////////////////////////////////////////////////////////////////////////
//
// The Functions tab sorted by eSort (its context menu).
//
//////////////////////////////////////////////////////////////////////////
void CIDEProfiler::Sort(EIDEProfilerSort eSort)
{
	meSort = eSort;
	FillFunctions();
}


//////////////////////////////////////////////////////////////////////////
//
// The function's first measured line, in its editor.  False if the
// profile has no line of it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEProfiler::JumpToFunction(const char* szLabel)
{
	SIDELocation	sLocation;
	CChars			szFile;
	int32			iLine;
	bool			bResult;

	szFile.Init();
	if (!FindFirstLine(szLabel, &szFile, &iLine))
	{
		szFile.Kill();
		mpcContent->ShowStatus("The profile has no line of that function.");
		return false;
	}
	sLocation.Init(szFile.Text());
	sLocation.iLine = iLine - 1;
	bResult = mpcContent->GetDocuments()->OpenLocation(&sLocation, false);
	sLocation.Kill();
	szFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The lowest line of szLabel's that the profile measured, and its file.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEProfiler::FindFirstLine(const char* szLabel, CChars* pszFile, int32* piLine)
{
	CArrayChars	aszKeys;
	const char*	szKey;
	const char*	szFile;
	size		i;
	size		uiLength;
	int32		iLine;
	bool		bFound;

	aszKeys.Init();
	mcProfile.GetLineKeys(&aszKeys);
	uiLength = strlen(szLabel);
	bFound = false;
	for (i = 0; i < aszKeys.NumElements(); i++)
	{
		szKey = aszKeys.GetText(i);
		if ((strncmp(szKey, szLabel, uiLength) != 0) || (szKey[uiLength] != '\t'))
		{
			continue;
		}
		iLine = atoi(szKey + uiLength + 1);
		szFile = strchr(szKey + uiLength + 1, '\t');
		if (szFile && (iLine > 0) && (!bFound || (iLine < *piLine)))
		{
			*piLine = iLine;
			pszFile->Set(szFile + 1);
			bFound = true;
		}
	}
	aszKeys.Kill();
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEProfiler::FunctionActivated(void)
{
	int32	iNode;

	iNode = mpFunctions->GetTree()->GetSelectedNode();
	if ((iNode >= 0) && ((size)mpFunctions->GetTree()->GetNodeData(iNode) < maszLabels.NumElements()))
	{
		JumpToFunction(maszLabels.GetText((size)mpFunctions->GetTree()->GetNodeData(iNode)));
	}
}


void CIDEProfiler::CallTreeActivated(void)
{
	int32	iNode;

	iNode = mpCallTree->GetTree()->GetSelectedNode();
	if ((iNode >= 0) && ((size)mpCallTree->GetTree()->GetNodeData(iNode) < maszTreeLabels.NumElements()))
	{
		JumpToFunction(maszTreeLabels.GetText((size)mpCallTree->GetTree()->GetNodeData(iNode)));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The Functions tab's context menu: a sort for each column, the one used
// ticked.
//
//////////////////////////////////////////////////////////////////////////
void CIDEProfiler::MenuOpening(CMenuContainer* pcMenu)
{
	Ptr<CMenuItem>	pItem;
	size			i;

	mpMenu->RemoveAllItems();
	for (i = 0; i < IPS_NumSorts; i++)
	{
		pItem = mpMenu->AddItem(gaszIDEProfilerSorts[i]);
		pItem->SetTag((int)i);
		pItem->SetChecked(i == (size)meSort);
	}
}


void CIDEProfiler::MenuItemClicked(CMenuItem* pcItem)
{
	if ((pcItem->GetTag() >= 0) && (pcItem->GetTag() < IPS_NumSorts))
	{
		Sort((EIDEProfilerSort)pcItem->GetTag());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Both tabs as text, for checking: "Profiler: <file>", then the
// functions in their order, then the call tree indented by depth.
//
//////////////////////////////////////////////////////////////////////////
void CIDEProfiler::Print(CChars* pszDest)
{
	CFileUtil	cFileUtil;
	CChars		szName;
	CChars		szDirectory;
	int32		iNode;
	int32		iColumn;

	if (!mbProfile)
	{
		pszDest->Append("Profiler: none\n");
		return;
	}
	szName.Init();
	szDirectory.Init();
	cFileUtil.SplitPath(mszFile.Text(), &szName, &szDirectory);
	pszDest->Append("Profiler: ");
	pszDest->Append(szName);
	pszDest->Append(IsShowing() ? " (shown), sorted by " : ", sorted by ");
	pszDest->Append(gaszIDEProfilerSorts[meSort] + strlen("Sort by "));
	pszDest->AppendNewLine();
	if (maszFiles.NumElements() > 1)
	{
		//The box's, the one chosen marked.
		pszDest->Append("Profiles:");
		for (iColumn = 0; iColumn < (int32)maszFiles.NumElements(); iColumn++)
		{
			szName.Clear();
			szDirectory.Clear();
			cFileUtil.SplitPath(maszFiles.GetText(iColumn), &szName, &szDirectory);
			pszDest->Append(' ')->Append(szName);
			if (mszFile.Equals(maszFiles.GetText(iColumn)))
			{
				pszDest->Append("(chosen)");
			}
		}
		pszDest->AppendNewLine();
	}
	szDirectory.Kill();
	szName.Kill();
	for (iNode = FirstChild(mpFunctions, TREE_NO_NODE); iNode >= 0; iNode = NextSibling(mpFunctions, iNode))
	{
		pszDest->Append("Function: ");
		pszDest->Append(mpFunctions->GetCellText(iNode, 0));
		for (iColumn = 1; iColumn < 4; iColumn++)
		{
			pszDest->Append(' ');
			pszDest->Append(mpFunctions->GetCellText(iNode, iColumn));
		}
		pszDest->AppendNewLine();
	}
	PrintTree(pszDest, TREE_NO_NODE, 0);
}


void CIDEProfiler::PrintTree(CChars* pszDest, int32 iNode, int32 iDepth)
{
	int32	iChild;
	int32	iColumn;

	for (iChild = FirstChild(mpCallTree, iNode); iChild >= 0; iChild = NextSibling(mpCallTree, iChild))
	{
		pszDest->Append("Call tree: ");
		pszDest->Append(' ', iDepth * 2);
		pszDest->Append(mpCallTree->GetCellText(iChild, 0));
		for (iColumn = 1; iColumn < 4; iColumn++)
		{
			pszDest->Append(' ');
			pszDest->Append(mpCallTree->GetCellText(iChild, iColumn));
		}
		pszDest->AppendNewLine();
		PrintTree(pszDest, iChild, iDepth + 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A node's first child, or for TREE_NO_NODE the first node at the top: the
// tree has no root node, and the first node added (0) is at the top.
//
//////////////////////////////////////////////////////////////////////////
int32 CIDEProfiler::FirstChild(Ptr<CTreeTable> pTable, int32 iNode)
{
	if (iNode != TREE_NO_NODE)
	{
		return pTable->GetTree()->GetFirstChild(iNode);
	}
	return (pTable->GetTree()->NumNodes() > 0) ? 0 : TREE_NO_NODE;
}


//////////////////////////////////////////////////////////////////////////
//
// The node after iNode under the same parent, TREE_NO_NODE if none: the
// tree links only a node's children, so those at the top are found by
// their parent.
//
//////////////////////////////////////////////////////////////////////////
int32 CIDEProfiler::NextSibling(Ptr<CTreeTable> pTable, int32 iNode)
{
	int32	i;

	if (pTable->GetTree()->GetNodeParent(iNode) != TREE_NO_NODE)
	{
		return pTable->GetTree()->GetNextSibling(iNode);
	}
	for (i = iNode + 1; i < pTable->GetTree()->NumNodes(); i++)
	{
		if (pTable->GetTree()->GetNodeParent(i) == TREE_NO_NODE)
		{
			return i;
		}
	}
	return TREE_NO_NODE;
}


//////////////////////////////////////////////////////////////////////////
//
// szLabel's scopes from uiStart to uiEnd, as C++ writes them: each part
// after the first with "::" before it, and a class template instance's
// arguments ("__T_i") after its name between < and > as the compiler
// codes them ("CBox<i>"), into pszDest.
//
//////////////////////////////////////////////////////////////////////////
static void AppendIDEProfiledScopes(const char* szLabel, size uiStart, size uiEnd, CChars* pszDest)
{
	size	i;
	size	uiArguments;

	i = uiStart;
	while (i < uiEnd)
	{
		if ((i + 3 < uiEnd) && (szLabel[i] == '_') && (szLabel[i + 1] == '_') && (szLabel[i + 2] == 'T') && (szLabel[i + 3] == '_'))
		{
			uiArguments = i + 3;
			if (CCPPMangler::SkipTemplateArguments(szLabel, uiEnd, &uiArguments))
			{
				pszDest->Append('<');
				pszDest->AppendSubString(&szLabel[i + 4], uiArguments - (i + 4));
				pszDest->Append('>');
				i = uiArguments;
				continue;
			}
		}
		if ((i + 1 < uiEnd) && (i > uiStart) && (szLabel[i] == '_') && (szLabel[i + 1] == '_'))
		{
			pszDest->Append("::");
			i += 2;
		}
		else
		{
			pszDest->Append(szLabel[i]);
			i++;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The C++ name a label is of, without its parameters and this qualifiers,
// read by the compiler's reader (CCPPMangler::ReadFunctionLabel): its
// scopes and its name joined by "::", a template instance's arguments
// between < and > ("_Sum__FP8CCounteri" is Sum, "_CCounter__Add"
// CCounter::Add, "_CCounter__Get__K__Fi" CCounter::Get, "_Add__T_l__Fll"
// Add<l>).  A label it can't read is itself without its "_".
//
//////////////////////////////////////////////////////////////////////////
void CIDEProfiler::GetFunctionName(const char* szLabel, CChars* pszDest)
{
	SCPPFunctionLabel	sLabel;

	if (!CCPPMangler::ReadFunctionLabel(szLabel, strlen(szLabel), &sLabel))
	{
		pszDest->Append((szLabel[0] == '_') ? &szLabel[1] : szLabel);
		return;
	}
	if (sLabel.uiScopesEnd > sLabel.uiScopes)
	{
		AppendIDEProfiledScopes(szLabel, sLabel.uiScopes, sLabel.uiScopesEnd, pszDest);
		pszDest->Append("::");
	}
	pszDest->AppendSubString(&szLabel[sLabel.uiName], sLabel.uiNameEnd - sLabel.uiName);
	if (sLabel.uiArgumentsEnd > sLabel.uiArguments)
	{
		pszDest->Append('<');
		pszDest->AppendSubString(&szLabel[sLabel.uiArguments + 1], sLabel.uiArgumentsEnd - (sLabel.uiArguments + 1));
		pszDest->Append('>');
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Cycles as a gutter's note: the number up to 9999, then thousands (k)
// and millions (M), whole.
//
//////////////////////////////////////////////////////////////////////////
void CIDEProfiler::AppendCycles(CChars* pszDest, uint64 ulliCycles)
{
	if (ulliCycles < 10000)
	{
		pszDest->Append(ulliCycles);
	}
	else if (ulliCycles < 10000000)
	{
		pszDest->Append(ulliCycles / 1000);
		pszDest->Append('k');
	}
	else
	{
		pszDest->Append(ulliCycles / 1000000);
		pszDest->Append('M');
	}
}


Ptr<CDockPane> CIDEProfiler::GetTool(void) const { return mpTool; }
bool CIDEProfiler::IsShowing(void) { return mbProfile && mpTool.IsNotNull() && mpTool->IsShown(); }

