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
#include "BaseLib/MarkupTag.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/XMLWriter.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "IDEContent.h"
#include "IDEBreakpoints.h"
#include "IDEBreakpointsWindow.h"


#define IDE_BREAKPOINTS_SETTINGS_TAG	"Breakpoints"	//Its pane's part of the settings' file (CIDESettings).


//////////////////////////////////////////////////////////////////////////
//
// Two source breakpoints, by their indices, in the list's order: by file
// (its name, then all of its path), then by line (pvContext is the
// breakpoints).
//
//////////////////////////////////////////////////////////////////////////
static int CompareIDESourceBreakpointsListed(const void* pvLeft, const void* pvRight, void* pvContext)
{
	CIDEBreakpoints*		pcBreakpoints;
	SIDESourceBreakpoint*	psLeft;
	SIDESourceBreakpoint*	psRight;
	int						iCompare;

	pcBreakpoints = (CIDEBreakpoints*)pvContext;
	psLeft = pcBreakpoints->GetSourceBreakpoint((size)*((int*)pvLeft));
	psRight = pcBreakpoints->GetSourceBreakpoint((size)*((int*)pvRight));
	iCompare = StringInsensitiveCompare(FindPathFileName(psLeft->szFile.Text()), FindPathFileName(psRight->szFile.Text()));
	if (iCompare == 0)
	{
		iCompare = StringCompare(psLeft->szFile.Text(), psRight->szFile.Text());
	}
	if (iCompare == 0)
	{
		iCompare = (psLeft->uiLine < psRight->uiLine) ? -1 : ((psLeft->uiLine > psRight->uiLine) ? 1 : 0);
	}
	return iCompare;
}


//////////////////////////////////////////////////////////////////////////
//
// The line a source breakpoint is shown at, from 1: the one it is bound
// to, or while it isn't bound the one it was set on.
//
//////////////////////////////////////////////////////////////////////////
static uint32 GetIDEBreakpointShownLine(SIDESourceBreakpoint* psBreakpoint)
{
	return (psBreakpoint->uiBoundLine != 0) ? psBreakpoint->uiBoundLine : psBreakpoint->uiLine;
}


//////////////////////////////////////////////////////////////////////////
//
// "$012345", as the Disassembly and the breakpoints' printing write an
// address.
//
//////////////////////////////////////////////////////////////////////////
static void AppendIDEBreakpointAddress(CChars* pszDest, uint32 uiAddress)
{
	char	szAddress[16];

	snprintf(szAddress, sizeof(szAddress), "$%06X", (unsigned int)uiAddress);
	pszDest->Append(szAddress);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpointsWindow::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	masRows.Init();
	mszListed.Init();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpointsWindow::Class(void)
{
	CIDEFeature::Class();
	M_Pointer(mpPane);
	M_Pointer(mpTool);
	U_Unknown(CArrayIDEBreakpointRows, masRows);
	U_String(mszListed);
}


//////////////////////////////////////////////////////////////////////////
//
// An object's memory is freed without its destructor running, so it
// takes itself off what it listens to.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpointsWindow::Free(void)
{
	if (mpPane.IsNotNull())
	{
		mpPane->GetTree()->GetCheckedEvent()->Remove(this);
	}
	mszListed.Kill();
	masRows.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Debug > Windows > Breakpoints, with IntelliJ IDEA's View Breakpoints
// key (Visual Studio's Control+Alt+B is IntelliJ's Go to Implementation
// here).
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpointsWindow::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->Add("Debug.Breakpoints", "Breakpoints", "Control+Shift+F8", Ptr<CImageCel>(), this, &CIDEBreakpointsWindow::ShowTool);
}


//////////////////////////////////////////////////////////////////////////
//
// The Breakpoints tool window, put at psPlace and hidden until it is
// shown, as the debugger's other windows are: a results pane, as the
// Bookmarks tool window's, whose tree's rows have check boxes.  Space
// ticks them (a results tree's space does nothing otherwise).  Delete
// Breakpoint, in its tree's menu and on Delete, takes the selected
// breakpoint away.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpointsWindow::CreatePane(SDockPlace* psPlace)
{
	Ptr<CCommand>	pCommand;

	OTMallocHeld<CIDEResultsPane>(mpPane, mpcContent, this, "breakpoints", false);
	mpPane->AddViewCommands();
	pCommand = mpPane->GetCommands()->Add("Breakpoints.Delete", "Delete Breakpoint", "Delete", Ptr<CImageCel>(), this, &CIDEBreakpointsWindow::DeleteSelected);
	pCommand->SetEnabledCheck(this, &CIDEBreakpointsWindow::CanDeleteSelected);
	mpPane->SetDeleteCommand(pCommand);
	mpPane->GetTree()->SetInputActionsEnabled(CIC_Space, true);
	mpPane->GetTree()->GetCheckedEvent()->Add(this, &CIDEBreakpointsWindow::NodeChecked);
	mpTool = mpcContent->GetDock()->AddPane(IDE_BREAKPOINTS_ID, "Breakpoints", NULL, mpPane->GetComponent(), DPK_Tool, psPlace, false);
	ShowList(false);
}


//////////////////////////////////////////////////////////////////////////
//
// Debug > Windows > Breakpoints: the tool window shown, its list as the
// breakpoints are now, and the keys in its tree.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBreakpointsWindow::ShowTool(void)
{
	mpcContent->GetDock()->Show(mpTool);
	ShowList(true);
	mpPane->Focus();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Every breakpoint as a line of text, in CIDEBreakpoints' order, so the
// list can tell when they have changed: where each is, whether it is
// bound, and whether it is enabled.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpointsWindow::Describe(CChars* pszDest)
{
	Ptr<CIDEBreakpoints>	pBreakpoints;
	SIDESourceBreakpoint*	psSource;
	SIDEBreakpoint*			psAddress;
	SIDEDataBreakpoint*		psData;
	size					i;

	pBreakpoints = mpcContent->GetBreakpoints();
	for (i = 0; i < pBreakpoints->NumSourceBreakpoints(); i++)
	{
		psSource = pBreakpoints->GetSourceBreakpoint(i);
		pszDest->Append(psSource->szFile);
		pszDest->Append(':');
		pszDest->Append(psSource->uiLine);
		pszDest->Append('>');
		pszDest->Append(psSource->uiBoundLine);
		pszDest->Append(psSource->bEnabled ? "+\n" : "-\n");
	}
	for (i = 0; i < pBreakpoints->NumBreakpoints(); i++)
	{
		psAddress = pBreakpoints->GetBreakpoint(i);
		pszDest->Append('$');
		pszDest->Append(psAddress->uiAddress);
		pszDest->Append(psAddress->bEnabled ? "+\n" : "-\n");
	}
	for (i = 0; i < pBreakpoints->NumDataBreakpoints(); i++)
	{
		psData = pBreakpoints->GetDataBreakpoint(i);
		pszDest->Append('@');
		pszDest->Append(psData->uiAddress);
		pszDest->Append(',');
		pszDest->Append(psData->uiBytes);
		pszDest->Append(',');
		pszDest->Append(psData->uiSpace);
		pszDest->Append(psData->bReads ? ",r," : ",w,");
		pszDest->Append(psData->szName);
		pszDest->Append(psData->bEnabled ? "+\n" : "-\n");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The list made from the breakpoints as they are now: under a title with
// how many there are, the source breakpoints by file, each file with how
// many it has, then "Addresses" and "Data" groups for the others, all
// open.  Each
// row has a check box, ticked while its breakpoint is enabled.  A source
// breakpoint's row is its line (the one it is bound to, or while it isn't
// bound the one it was set on, noted "will not be hit", as Visual Studio
// says of one no code was built for).
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpointsWindow::ShowList(bool bKeepSelected)
{
	Ptr<CIDEBreakpoints>	pBreakpoints;
	CIDEFileLines			cLines;
	CArrayInt				aiSources;
	SIDESourceBreakpoint*	psSource;
	CChars					szText;
	size					i;
	size					j;
	size					uiCount;
	size					uiTotal;
	int64					iSelectedData;
	int32					iRoot;
	int32					iGroup;

	if (mpPane.IsNull())
	{
		return;
	}
	pBreakpoints = mpcContent->GetBreakpoints();
	mszListed.Clear();
	Describe(&mszListed);
	masRows.ReInit();

	iSelectedData = mpPane->BeginShow(bKeepSelected);
	uiTotal = pBreakpoints->NumSourceBreakpoints() + pBreakpoints->NumBreakpoints() + pBreakpoints->NumDataBreakpoints();
	if (uiTotal == 0)
	{
		mpPane->EndShow(iSelectedData);
		return;
	}
	szText.Init("Breakpoints  ");
	szText.Append((uint32)uiTotal);
	iRoot = mpPane->AddTitle(szText.Text());
	szText.Kill();

	//The source breakpoints by file, then by line.
	aiSources.Init();
	for (i = 0; i < pBreakpoints->NumSourceBreakpoints(); i++)
	{
		aiSources.Add((int)i);
	}
	aiSources.TimSort(&CompareIDESourceBreakpointsListed, &pBreakpoints);
	cLines.Init(&mpcContent->GetDocuments());
	for (i = 0; i < aiSources.NumElements(); i += uiCount)
	{
		psSource = pBreakpoints->GetSourceBreakpoint((size)aiSources.GetValue(i));
		for (uiCount = 1; (i + uiCount < aiSources.NumElements()) && pBreakpoints->GetSourceBreakpoint((size)aiSources.GetValue(i + uiCount))->szFile.Equals(psSource->szFile); uiCount++)
		{
		}
		szText.Init("  ");
		szText.Append((uint32)uiCount);
		iGroup = mpPane->AddFileGroup(iRoot, psSource->szFile.Text(), szText.Text());
		szText.Kill();
		for (j = i; j < i + uiCount; j++)
		{
			AddRow(iGroup, IBR_Source, (size)aiSources.GetValue(j), &cLines);
		}
	}
	cLines.Kill();
	aiSources.Kill();

	if (pBreakpoints->NumBreakpoints() > 0)
	{
		szText.Init("  ");
		szText.Append((uint32)pBreakpoints->NumBreakpoints());
		iGroup = mpPane->AddGroup(iRoot, "Addresses", szText.Text());
		mpPane->GetTree()->SetExpanded(iGroup, true);
		szText.Kill();
		for (i = 0; i < pBreakpoints->NumBreakpoints(); i++)
		{
			AddRow(iGroup, IBR_Address, i, NULL);
		}
	}
	if (pBreakpoints->NumDataBreakpoints() > 0)
	{
		szText.Init("  ");
		szText.Append((uint32)pBreakpoints->NumDataBreakpoints());
		iGroup = mpPane->AddGroup(iRoot, "Data", szText.Text());
		mpPane->GetTree()->SetExpanded(iGroup, true);
		szText.Kill();
		for (i = 0; i < pBreakpoints->NumDataBreakpoints(); i++)
		{
			AddRow(iGroup, IBR_Data, i, NULL);
		}
	}
	mpPane->EndShow(iSelectedData);
}


//////////////////////////////////////////////////////////////////////////
//
// A breakpoint's row under iParent, with its check box: a source
// breakpoint's line from pcLines; an address breakpoint's address; a
// data breakpoint's name, then its address, how many bytes and whether
// reading them stops too.
//
//////////////////////////////////////////////////////////////////////////
int32 CIDEBreakpointsWindow::AddRow(int32 iParent, EIDEBreakpointRow eKind, size uiIndex, CIDEFileLines* pcLines)
{
	Ptr<CIDEBreakpoints>	pBreakpoints;
	SIDEBreakpointRow*		psRow;
	SIDESourceBreakpoint*	psSource;
	SIDEBreakpoint*			psAddress;
	SIDEDataBreakpoint*		psData;
	CChars					szText;
	CChars					szDetail;
	int64					iData;
	int32					iNode;
	bool					bEnabled;

	pBreakpoints = mpcContent->GetBreakpoints();
	psRow = masRows.Add();
	psRow->eKind = eKind;
	psRow->uiIndex = uiIndex;
	iData = (int64)masRows.NumElements();
	iNode = TREE_NO_NODE;
	bEnabled = false;
	if (eKind == IBR_Source)
	{
		psSource = pBreakpoints->GetSourceBreakpoint(uiIndex);
		iNode = mpPane->AddResult(iParent, pcLines, psSource->szFile.Text(), (int32)GetIDEBreakpointShownLine(psSource) - 1, 0, 0, (psSource->uiBoundLine == 0) ? "  will not be hit" : NULL, iData);
		bEnabled = psSource->bEnabled;
	}
	else if (eKind == IBR_Address)
	{
		psAddress = pBreakpoints->GetBreakpoint(uiIndex);
		szText.Init();
		AppendIDEBreakpointAddress(&szText, psAddress->uiAddress);
		iNode = mpPane->AddMessage(iParent, szText.Text(), NULL, NULL, iData);
		szText.Kill();
		bEnabled = psAddress->bEnabled;
	}
	else
	{
		psData = pBreakpoints->GetDataBreakpoint(uiIndex);
		szDetail.Init("  ");
		AppendIDEBreakpointAddress(&szDetail, psData->uiAddress);
		szDetail.Append(", ");
		szDetail.Append(psData->uiBytes);
		szDetail.Append((psData->uiBytes == 1) ? " byte" : " bytes");
		szDetail.Append(psData->bReads ? ", read or written" : ", written");
		szText.Init(psData->szName);
		if (szText.Empty())
		{
			AppendIDEBreakpointAddress(&szText, psData->uiAddress);
		}
		iNode = mpPane->AddMessage(iParent, szText.Text(), szDetail.Text(), NULL, iData);
		szText.Kill();
		szDetail.Kill();
		bEnabled = psData->bEnabled;
	}
	mpPane->GetTree()->SetNodeChecked(iNode, bEnabled);
	return iNode;
}


//////////////////////////////////////////////////////////////////////////
//
// The row a result's data is of, NULL for none (a title, a group, or a
// breakpoint that has gone since the list was made).
//
//////////////////////////////////////////////////////////////////////////
SIDEBreakpointRow* CIDEBreakpointsWindow::GetRow(int64 iData)
{
	Ptr<CIDEBreakpoints>	pBreakpoints;
	SIDEBreakpointRow*		psRow;

	if ((iData <= 0) || ((size)iData > masRows.NumElements()))
	{
		return NULL;
	}
	psRow = masRows.Get((size)iData - 1);
	pBreakpoints = mpcContent->GetBreakpoints();
	if (((psRow->eKind == IBR_Source) && (psRow->uiIndex >= pBreakpoints->NumSourceBreakpoints())) ||
		((psRow->eKind == IBR_Address) && (psRow->uiIndex >= pBreakpoints->NumBreakpoints())) ||
		((psRow->eKind == IBR_Data) && (psRow->uiIndex >= pBreakpoints->NumDataBreakpoints())))
	{
		return NULL;
	}
	return psRow;
}


SIDEBreakpointRow* CIDEBreakpointsWindow::GetSelectedRow(void) { return GetRow(mpPane->GetResultData(mpPane->GetTree()->GetSelectedNode())); }
bool CIDEBreakpointsWindow::CanDeleteSelected(void) { return mpPane.IsNotNull() && (GetSelectedRow() != NULL); }


//////////////////////////////////////////////////////////////////////////
//
// A row's check box ticked or cleared: its breakpoint enabled or
// disabled, as Enable Breakpoint and Disable Breakpoint do.  The list
// isn't made again until the next tick: it is in the tree's event.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpointsWindow::NodeChecked(CTreeContainer* pcTree, int32 iNode)
{
	Ptr<CIDEBreakpoints>	pBreakpoints;
	SIDEBreakpointRow*		psRow;
	bool					bEnabled;

	psRow = GetRow(pcTree->GetNodeData(iNode));
	if (psRow == NULL)
	{
		return;
	}
	pBreakpoints = mpcContent->GetBreakpoints();
	bEnabled = pcTree->IsNodeChecked(iNode);
	if (psRow->eKind == IBR_Source)
	{
		pBreakpoints->SetSourceEnabled(pBreakpoints->GetSourceBreakpoint(psRow->uiIndex), bEnabled);
	}
	else if (psRow->eKind == IBR_Address)
	{
		pBreakpoints->SetAddressEnabled(pBreakpoints->GetBreakpoint(psRow->uiIndex), bEnabled);
	}
	else
	{
		pBreakpoints->SetDataEnabled(pBreakpoints->GetDataBreakpoint(psRow->uiIndex), bEnabled);
	}

	//The preview's circle or diamond is filled or outlined with it.
	mpPane->ShowPreview();
}


//////////////////////////////////////////////////////////////////////////
//
// Delete Breakpoint: the selected row's breakpoint taken away, and the
// list made again.  False if no breakpoint's row is selected.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBreakpointsWindow::DeleteSelected(void)
{
	Ptr<CIDEBreakpoints>	pBreakpoints;
	SIDEBreakpointRow*		psRow;

	psRow = GetSelectedRow();
	if (psRow == NULL)
	{
		return false;
	}
	pBreakpoints = mpcContent->GetBreakpoints();
	if (psRow->eKind == IBR_Source)
	{
		pBreakpoints->RemoveSourceBreakpoint(pBreakpoints->GetSourceBreakpoint(psRow->uiIndex));
	}
	else if (psRow->eKind == IBR_Address)
	{
		pBreakpoints->RemoveAddressBreakpoint(pBreakpoints->GetBreakpoint(psRow->uiIndex));
	}
	else
	{
		pBreakpoints->RemoveDataBreakpoint(pBreakpoints->GetDataBreakpoint(psRow->uiIndex));
	}
	ShowList(true);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The results pane's source: where a source breakpoint's row goes, its
// line.  Address and data breakpoints have no place in a file.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEBreakpointsWindow::GetResultLocation(CIDEResultsPane* pcPane, int64 iData, SIDELocation* psDest)
{
	SIDEBreakpointRow*		psRow;
	SIDESourceBreakpoint*	psSource;

	psRow = GetRow(iData);
	if ((psRow == NULL) || (psRow->eKind != IBR_Source))
	{
		return false;
	}
	psSource = mpcContent->GetBreakpoints()->GetSourceBreakpoint(psRow->uiIndex);
	psDest->Init(psSource->szFile.Text());
	psDest->iLine = (int32)GetIDEBreakpointShownLine(psSource) - 1;
	psDest->iColumn = 0;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// With no breakpoints: "Toggle a breakpoint with F9", as IntelliJ's empty
// views say how to fill them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpointsWindow::GetEmptyText(CIDEResultsPane* pcPane, CChars* pszDest)
{
	const char*	aszCommands[] = { "Debug.ToggleBreakpoint" };

	AppendIDEEmptyText(mpcContent, "Toggle a breakpoint", aszCommands, 1, pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// Each tick: the list made again if the breakpoints have changed since
// it was made, however they changed.  Not while its pane can't be seen, as
// the selected breakpoint's preview has its file read and parsed: the tick
// after it is shown makes it.  Never waits for a time.
//
//////////////////////////////////////////////////////////////////////////
int64 CIDEBreakpointsWindow::Poll(int64 iNow)
{
	CChars	szNow;

	if (mpPane.IsNull() || !mpcContent->GetDock()->IsPaneVisible(mpTool))
	{
		return -1;
	}
	szNow.Init();
	Describe(&szNow);
	if (!szNow.Equals(mszListed))
	{
		ShowList(true);
	}
	szNow.Kill();
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The solutions have gone: the list is made from what is left (the
// breakpoints are cleared with the workspace's user file).
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpointsWindow::Clear(void)
{
	ShowList(false);
}


//////////////////////////////////////////////////////////////////////////
//
// The IDE is closing: its preview lets go of the documents.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpointsWindow::Detach(void)
{
	if (mpPane.IsNotNull())
	{
		mpPane->Detach();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its part of how the IDE was left, in the settings' file (see
// CIDESettings): its pane's, <Breakpoints NavigateWithSingleClick="true"
// .../>.
//
//////////////////////////////////////////////////////////////////////////
void CIDEBreakpointsWindow::ReadSettings(CMarkupTag* pcSettings)
{
	CMarkupTag*	pcTag;

	pcTag = pcSettings->GetTag(IDE_BREAKPOINTS_SETTINGS_TAG);
	if ((pcTag == NULL) || mpPane.IsNull())
	{
		return;
	}
	mpPane->ReadSettings(pcTag);
	mpPane->RefreshToolbar();
}


void CIDEBreakpointsWindow::WriteSettings(CXMLWriter* pcWriter)
{
	if (mpPane.IsNull())
	{
		return;
	}
	pcWriter->Begin(IDE_BREAKPOINTS_SETTINGS_TAG);
	mpPane->WriteSettings(pcWriter);
	pcWriter->End();
}


const char* CIDEBreakpointsWindow::GetResultsWindowName(void) { return "breakpoints"; }
Ptr<CIDEResultsPane> CIDEBreakpointsWindow::GetResultsPane(void) { return mpPane; }
Ptr<CDockPane> CIDEBreakpointsWindow::GetTool(void) const { return mpTool; }

