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
#define IDE_INSPECTIONS_PAGE_ON		0
#define IDE_INSPECTIONS_PAGE_CHECK	1
#define IDE_INSPECTIONS_PAGE_TIER	2


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionsPage::Init(CIDEContent* pcContent, Ptr<CDialog> pDialog)
{
	Ptr<CWindow>	pWindow;
	SDialogLook*	psLook;
	Ptr<CLabel>		pLabel;
	Ptr<CLabel>		pFile;
	CInspection*	pcInspection;
	CChars			szText;
	size			i;
	int32			iRow;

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

	pLabel = OTMalloc<CLabel>(pWindow, psLook->pcTheme->GetFont(), mcFile.HasFile() ? "Analyse Solution's checks.  One without a tick is turned off, in this file:" : "Analyse Solution's checks.  They are turned off for a solution: open one to change them.");
	pLabel->SetAlignment(CSH_Left, CSV_Top);
	szText.Init();
	if (mcFile.HasFile())
	{
		szText.Append(mcFile.GetRoot())->Append(INSPECTION_PROFILE_FILE);
	}
	pFile = OTMalloc<CLabel>(pWindow, psLook->pcTheme->GetFont(), szText.Text());
	pFile->SetAlignment(CSH_Stretch, CSV_Top);
	pFile->SetShortens(true);
	szText.Kill();

	OTMallocHeld<CTable>(mpTable, pWindow, psLook->pcTheme);
	mpTable->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpRows = mpTable->GetList();
	mpTable->SetVisibleRows(IDE_INSPECTIONS_PAGE_ROWS);
	mpTable->AddColumn("On", TCK_Tick, 0);
	mpTable->AddColumn("Check");
	mpTable->AddColumn("Tier", TCK_Text, 0, 12);
	mpTable->SetColumnEditable(IDE_INSPECTIONS_PAGE_ON, mcFile.HasFile());
	mpTable->SetColumnEditable(IDE_INSPECTIONS_PAGE_CHECK, false);
	mpTable->SetColumnEditable(IDE_INSPECTIONS_PAGE_TIER, false);
	for (i = 0; i < mcChecks.NumInspections(); i++)
	{
		pcInspection = mcChecks.GetInspection(i);
		iRow = mpTable->AddRow();
		mpTable->SetCellTicked(iRow, IDE_INSPECTIONS_PAGE_ON, mcFile.GetState(pcInspection->GetName()) != IPS_Off);
		mpTable->SetCellText(iRow, IDE_INSPECTIONS_PAGE_CHECK, pcInspection->GetName());
		mpTable->SetCellText(iRow, IDE_INSPECTIONS_PAGE_TIER, (pcInspection->GetTier() == IT_Warning) ? "Warning" : "For review");
	}
	OTMallocHeld<CIDEInspectionReport>(mpReport, pcContent, pWindow, false);
	mpReport->GetView()->SetDesiredSize(1, IDE_INSPECTIONS_PAGE_REPORT);

	OTMallocHeld<CGridContainer>(mpBody, pWindow);
	mpBody->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpBody->AddComponent(pLabel, 0, 0, 1, 1, 1, 0);
	mpBody->AddComponent(pFile, 0, 1, 1, 1, 1, 0);
	mpBody->AddGap(0, 2, 1, SETTINGS_PAGE_ROW_GAP);
	mpBody->AddComponent(mpTable, 0, 3, 1, 1, 1, 2);
	mpBody->AddGap(0, 4, 1, SETTINGS_PAGE_ROW_GAP);
	mpBody->AddComponent(mpReport->GetView(), 0, 5, 1, 1, 1, 1);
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
// OK: the ticks changed are written to the file.  Nothing changed leaves it
// alone, so none is made.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionsPage::Keep(void)
{
	const char*	szCheck;
	size		i;
	bool		bOn;

	for (i = 0; i < mcChecks.NumInspections(); i++)
	{
		szCheck = mcChecks.GetInspection(i)->GetName();
		bOn = mpTable->IsCellTicked((int32)i, IDE_INSPECTIONS_PAGE_ON);
		if (bOn == (mcFile.GetState(szCheck) == IPS_Off))
		{
			mcFile.Set(szCheck, bOn ? IPS_On : IPS_Off);
		}
	}
	if (mcFile.IsChanged() && !mcFile.Write())
	{
		mszKeepProblem.Set("The checks' " INSPECTION_PROFILE_FILE " file couldn't be written.");
	}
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
// The check selected's report under the table.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionsPage::RowSelected(void)
{
	CInspection*	pcInspection;

	pcInspection = (mpTable->GetSelectedRow() >= 0) ? mcChecks.GetInspection((size)mpTable->GetSelectedRow()) : NULL;
	if (pcInspection)
	{
		mpReport->ShowCheck(pcInspection, pcInspection->GetTier());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The IDE's checks' edits, as if made with the mouse
// (HCP65_IDE_INSPECTIONS_EDITS): "tick:<check>" presses a check's tick,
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
// and the one selected with its report.
//
//////////////////////////////////////////////////////////////////////////
void CIDEInspectionsPage::Print(CChars* pszDest)
{
	int32	iRow;

	pszDest->Append("Inspections page: ")->Append(mpTable->NumRows())->Append(" checks, off:");
	for (iRow = 0; iRow < mpTable->NumRows(); iRow++)
	{
		if (!mpTable->IsCellTicked(iRow, IDE_INSPECTIONS_PAGE_ON))
		{
			pszDest->Append(' ')->Append(mpTable->GetCellText(iRow, IDE_INSPECTIONS_PAGE_CHECK));
		}
	}
	pszDest->Append("\nTicks can")->Append(mpTable->IsCellEditable(0, IDE_INSPECTIONS_PAGE_ON) ? "" : "'t")->Append(" be changed\nSelected: ");
	iRow = mpTable->GetSelectedRow();
	if (iRow >= 0)
	{
		pszDest->Append(mpTable->GetCellText(iRow, IDE_INSPECTIONS_PAGE_CHECK))->Append(", ")->Append(mpTable->GetCellText(iRow, IDE_INSPECTIONS_PAGE_TIER));
	}
	pszDest->Append('\n');
	mpReport->GetView()->GetDocument()->Print(pszDest);
}
