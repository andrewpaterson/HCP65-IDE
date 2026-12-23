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
#include "StandardLib/ClassDefines.h"
#include "WindowLib/Label.h"
#include "IDEContent.h"
#include "IDEInspectionsPage.h"


#define IDE_INSPECTIONS_PAGE_ROWS	12	//Seen at once, at least.
#define IDE_INSPECTIONS_PAGE_REPORT	150	//The least height of what a check says.

//The table's columns.
#define IDE_INSPECTIONS_PAGE_ON			0
#define IDE_INSPECTIONS_PAGE_CHECK		1
#define IDE_INSPECTIONS_PAGE_SEVERITY	2


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionsPage::Init(CIDEContent* pcContent, Ptr<CDialog> pDialog)
{
	Ptr<CWindow>		pWindow;
	SDialogLook*		psLook;
	Ptr<CLabel>			pLabel;
	Ptr<CLabel>			pFile;
	Ptr<CLabel>			pFolders;
	CInspection*		pcInspection;
	CChars				szText;
	EInspectionState	eState;
	size				i;
	int32				iRow;

	PreInit();
	CSettingsPage::Init();
	mpcContent = pcContent;
	mszKeepProblem.Init();
	mcChecks.Init(NULL, NULL);
	mcChecks.AddInspections();
	mcChecks.SortInspections();
	mcFile.Init(pcContent);
	pWindow = pDialog->GetWindow();
	psLook = pDialog->GetLook();

	pLabel = OTMalloc<CLabel>(pWindow, psLook->pcTheme->GetFont(), mcFile.HasFile() ? "Analyse Solution's checks.  What is changed here is kept in this file:" : "Analyse Solution's checks.  They are changed for a solution: open one to change them.");
	pLabel->SetAlignment(CSH_Left, CSV_Top);
	szText.Init();
	if (mcFile.HasFile())
	{
		szText.Append(mcFile.GetRoot())->Append(INSPECTION_PROFILE_FILE);
	}
	pFile = OTMalloc<CLabel>(pWindow, psLook->pcTheme->GetFont(), szText.Text());
	pFile->SetAlignment(CSH_Stretch, CSV_Top);
	pFile->SetShortens(true);
	szText.Clear();
	if (mcFile.HasFile())
	{
		AppendFolders(&szText);
	}
	pFolders = OTMalloc<CLabel>(pWindow, psLook->pcTheme->GetFont(), szText.Text());
	pFolders->SetAlignment(CSH_Stretch, CSV_Top);
	pFolders->SetShortens(true);

	OTMallocHeld<CTable>(mpTable, pWindow, psLook->pcTheme);
	mpTable->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpRows = mpTable->GetList();
	mpTable->SetVisibleRows(IDE_INSPECTIONS_PAGE_ROWS);
	mpTable->AddColumn("On", TCK_Tick, 0);
	mpTable->AddColumn("Check");
	mpTable->AddColumn("Severity", TCK_Choice, 0, 14);
	mpTable->AddColumnChoice(IDE_INSPECTIONS_PAGE_SEVERITY, CIDEInspectionReport::GetTierName(IT_Warning));
	mpTable->AddColumnChoice(IDE_INSPECTIONS_PAGE_SEVERITY, CIDEInspectionReport::GetTierName(IT_Review));
	mpTable->SetColumnEditable(IDE_INSPECTIONS_PAGE_ON, mcFile.HasFile());
	mpTable->SetColumnEditable(IDE_INSPECTIONS_PAGE_CHECK, false);
	mpTable->SetColumnEditable(IDE_INSPECTIONS_PAGE_SEVERITY, mcFile.HasFile());
	for (i = 0; i < mcChecks.NumInspections(); i++)
	{
		pcInspection = mcChecks.GetInspection(i);
		iRow = mpTable->AddRow();
		eState = mcFile.GetState(pcInspection->GetName());
		mpTable->SetCellTicked(iRow, IDE_INSPECTIONS_PAGE_ON, eState != IPS_Off);
		mpTable->SetCellText(iRow, IDE_INSPECTIONS_PAGE_CHECK, pcInspection->GetName());
		mpTable->SetCellText(iRow, IDE_INSPECTIONS_PAGE_SEVERITY, CIDEInspectionReport::GetTierName(CInspectionProfile::GetTier(eState, pcInspection->GetTier())));
	}
	OTMallocHeld<CIDEInspectionReport>(mpReport, pcContent, pWindow, false);
	mpReport->GetView()->SetDesiredSize(1, IDE_INSPECTIONS_PAGE_REPORT);

	OTMallocHeld<CGridContainer>(mpBody, pWindow);
	mpBody->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpBody->AddComponent(pLabel, 0, 0, 1, 1, 1, 0);
	mpBody->AddComponent(pFile, 0, 1, 1, 1, 1, 0);
	if (!szText.Empty())
	{
		mpBody->AddComponent(pFolders, 0, 2, 1, 1, 1, 0);
	}
	szText.Kill();
	mpBody->AddGap(0, 3, 1, SETTINGS_PAGE_ROW_GAP);
	mpBody->AddComponent(mpTable, 0, 4, 1, 1, 1, 2);
	mpBody->AddGap(0, 5, 1, SETTINGS_PAGE_ROW_GAP);
	mpBody->AddComponent(mpReport->GetView(), 0, 6, 1, 1, 1, 1);
	mpTable->GetChangeEvent()->Add(this, &CIDEInspectionsPage::RowSelected);
	mpTable->GetSelectionEvent()->Add(this, &CIDEInspectionsPage::RowSelected);
	mpTable->SelectCell(0, IDE_INSPECTIONS_PAGE_CHECK);
	RowSelected();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionsPage::Class(void)
{
	CSettingsPage::Class();
	U_Pointer(mpcContent);
	U_Unknown(CAnalysis, mcChecks);
	U_Unknown(CIDEProfileFile, mcFile);
	M_Pointer(mpTable);
	M_Pointer(mpRows);
	M_Pointer(mpReport);
	M_Pointer(mpBody);
	U_String(mszKeepProblem);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionsPage::Free(void)
{
	if (mpTable.IsNotNull())
	{
		mpTable->GetSelectionEvent()->Remove(this);
		mpTable->GetChangeEvent()->Remove(this);
	}
	mcFile.Kill();
	mcChecks.Kill();
	mszKeepProblem.Kill();
	CSettingsPage::Free();
}
const char* CIDEInspectionsPage::GetTitle(void) const { return "Inspections"; }
const char* CIDEInspectionsPage::GetKeepProblem(void) const { return mszKeepProblem.Text(); }
Ptr<CComponent> CIDEInspectionsPage::GetBody(void) const { return mpBody; }
Ptr<CComponent> CIDEInspectionsPage::GetFirstEditor(void) const { return mpRows; }


//////////////////////////////////////////////////////////////////////////
//
// OK: the ticks and severities changed are written to the file.  Nothing
// changed leaves it alone, so none is made.  A check's own severity needs no
// line, and one without a tick is only off.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionsPage::Keep(void)
{
	const char*			szCheck;
	EInspectionTier		eOwn;
	EInspectionTier		eTier;
	EInspectionState	eState;
	size				i;

	for (i = 0; i < mcChecks.NumInspections(); i++)
	{
		szCheck = mcChecks.GetInspection(i)->GetName();
		eOwn = mcChecks.GetInspection(i)->GetTier();
		eTier = GetRowTier((int32)i);
		eState = mcFile.GetState(szCheck);
		if (!mpTable->IsCellTicked((int32)i, IDE_INSPECTIONS_PAGE_ON))
		{
			if (eState != IPS_Off)
			{
				mcFile.Set(szCheck, IPS_Off);
			}
		}
		else if ((eState == IPS_Off) || (CInspectionProfile::GetTier(eState, eOwn) != eTier))
		{
			mcFile.Set(szCheck, (eTier == eOwn) ? IPS_On : ((eTier == IT_Warning) ? IPS_Warning : IPS_Review));
		}
	}
	if (mcFile.IsChanged() && !mcFile.Write())
	{
		mszKeepProblem.Set("The checks' " INSPECTION_PROFILE_FILE " file couldn't be written.");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The severity a row has now.
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CIDEInspectionsPage::GetRowTier(int32 iRow)
{
	return (StringCompare(mpTable->GetCellText(iRow, IDE_INSPECTIONS_PAGE_SEVERITY), CIDEInspectionReport::GetTierName(IT_Warning)) == 0) ? IT_Warning : IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// The folders under the root, with a file of the solutions' in them or
// under them, that have a .inspections file of their own.  Nothing if none
// has.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionsPage::AppendFolders(CChars* pszDest)
{
	CInspectionProfile	cProfile;
	CIDECodeModel*		pcCodeModel;
	CArrayChars			aszFolders;
	CChars				szFolder;
	const char*			szFile;
	size				uiRoot;
	size				uiName;
	size				i;

	pcCodeModel = mpcContent->GetCodeModel();
	uiRoot = strlen(mcFile.GetRoot());
	cProfile.Init(mcFile.GetRoot(), NULL);
	for (i = 0; i < pcCodeModel->NumProjectFiles(); i++)
	{
		if (strncmp(pcCodeModel->GetProjectFile(i), mcFile.GetRoot(), uiRoot) == 0)
		{
			cProfile.AddFolders(pcCodeModel->GetProjectFile(i));
		}
	}
	aszFolders.Init();
	for (i = 0; i < cProfile.NumFiles(); i++)
	{
		szFile = cProfile.GetFile(i)->szFile.Text();
		uiName = (size)(FindPathFileName(szFile) - szFile);
		if (uiName > uiRoot)
		{
			szFolder.Init();
			szFolder.AppendSubString(&szFile[uiRoot], &szFile[uiName - 1]);
			aszFolders.Add(szFolder.Text());
			szFolder.Kill();
		}
	}
	aszFolders.QuickSort();
	for (i = 0; i < aszFolders.NumElements(); i++)
	{
		pszDest->Append((i == 0) ? "Folders with a file of their own, which can say otherwise: " : ", ")->Append(aszFolders.GetText(i));
	}
	aszFolders.Kill();
	cProfile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A check's row, -1 if there is no such check.
//
//////////////////////////////////////////////////////////////////////////
int32 CIDEInspectionsPage::FindRow(const char* szCheck)
{
	size	i;

	for (i = 0; i < mcChecks.NumInspections(); i++)
	{
		if (StringCompare(mcChecks.GetInspection(i)->GetName(), szCheck) == 0)
		{
			return (int32)i;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionsPage::SelectCheck(const char* szCheck)
{
	int32	iRow;

	iRow = FindRow(szCheck);
	if (iRow != -1)
	{
		mpTable->SelectCell(iRow, IDE_INSPECTIONS_PAGE_CHECK);
		RowSelected();
		mpTable->GetWindow()->Post(this, &CIDEInspectionsPage::ShowSelectedRow);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The row selected scrolled to: posted, as a check selected before the
// dialog is shown has no place yet.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionsPage::ShowSelectedRow(void) { mpTable->GetList()->ShowRow(mpTable->GetSelectedRow()); }


//////////////////////////////////////////////////////////////////////////
//
// The check selected's report under the table, with the severity its row
// has: again when that is changed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionsPage::RowSelected(void)
{
	CInspection*	pcInspection;

	pcInspection = (mpTable->GetSelectedRow() >= 0) ? mcChecks.GetInspection((size)mpTable->GetSelectedRow()) : NULL;
	if (pcInspection)
	{
		mpReport->ShowCheck(pcInspection, GetRowTier(mpTable->GetSelectedRow()));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The IDE's checks' edits, as if made with the mouse
// (HCP65_IDE_INSPECTIONS_EDITS): "tick:<check>" presses a check's tick,
// "severity:<check>" opens its severity's choices and chooses the other,
// "select:<check>" selects it and "print" prints the page.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionsPage::ApplyEdits(const char* szEdits)
{
	CArrayChars	aszEdits;
	CChars		szText;
	const char*	szArgument;
	size		i;

	aszEdits.Init();
	aszEdits.Split(szEdits, ';');
	for (i = 0; i < aszEdits.NumElements(); i++)
	{
		if ((szArgument = FindIDEStepArgument(aszEdits.GetText(i), "tick:")) != NULL)
		{
			mpTable->SelectCell(FindRow(szArgument), IDE_INSPECTIONS_PAGE_ON);
			mpTable->ToggleTick();
		}
		else if ((szArgument = FindIDEStepArgument(aszEdits.GetText(i), "severity:")) != NULL)
		{
			mpTable->SelectCell(FindRow(szArgument), IDE_INSPECTIONS_PAGE_SEVERITY);
			if (mpTable->BeginEdit())
			{
				mpTable->GetEditCombo()->Select(1 - mpTable->GetEditCombo()->GetSelected());
				mpTable->ComboChosen(&mpTable->GetEditCombo());
			}
		}
		else if ((szArgument = FindIDEStepArgument(aszEdits.GetText(i), "select:")) != NULL)
		{
			SelectCheck(szArgument);
		}
		else if (StringCompare(aszEdits.GetText(i), "print") == 0)
		{
			szText.Init();
			Print(&szText);
			printf("%s", szText.Text());
			szText.Kill();
		}
	}
	aszEdits.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What the page shows, for a script: how many checks, those without a tick,
// those whose severity isn't their own, the folders with a file of their
// own, and the check selected with its report.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionsPage::Print(CChars* pszDest)
{
	int32	iRow;
	size	uiEnd;

	pszDest->Append("Inspections page: ")->Append(mpTable->NumRows())->Append(" checks, off:");
	for (iRow = 0; iRow < mpTable->NumRows(); iRow++)
	{
		if (!mpTable->IsCellTicked(iRow, IDE_INSPECTIONS_PAGE_ON))
		{
			pszDest->Append(' ')->Append(mpTable->GetCellText(iRow, IDE_INSPECTIONS_PAGE_CHECK));
		}
	}
	pszDest->Append("\nSeverities changed:");
	for (iRow = 0; iRow < mpTable->NumRows(); iRow++)
	{
		if (GetRowTier(iRow) != mcChecks.GetInspection((size)iRow)->GetTier())
		{
			pszDest->Append(' ')->Append(mpTable->GetCellText(iRow, IDE_INSPECTIONS_PAGE_CHECK));
		}
	}
	pszDest->Append('\n');
	uiEnd = pszDest->Length();
	if (mcFile.HasFile())
	{
		AppendFolders(pszDest);
	}
	pszDest->Append((pszDest->Length() > uiEnd) ? "\n" : "")->Append("Ticks can")->Append(mpTable->IsCellEditable(0, IDE_INSPECTIONS_PAGE_ON) ? "" : "'t")->Append(" be changed\nSelected: ");
	iRow = mpTable->GetSelectedRow();
	if (iRow >= 0)
	{
		pszDest->Append(mpTable->GetCellText(iRow, IDE_INSPECTIONS_PAGE_CHECK))->Append(", ")->Append(mpTable->GetCellText(iRow, IDE_INSPECTIONS_PAGE_SEVERITY));
	}
	pszDest->Append('\n');
	mpReport->GetView()->GetDocument()->Print(pszDest);
}
