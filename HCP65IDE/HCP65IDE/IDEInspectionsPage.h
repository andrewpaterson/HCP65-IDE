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
#ifndef __IDE_INSPECTIONS_PAGE_H__
#define __IDE_INSPECTIONS_PAGE_H__
#include "InspectionLib/Analysis.h"
#include "WindowLib/Dialog.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/SettingsDialog.h"
#include "WindowLib/Table.h"
#include "IDEInspectionReport.h"
#include "IDEProfileFile.h"


class CIDEContent;


//Settings' Inspections page, as IntelliJ IDEA's Editor > Inspections with only its ticks and severities: every check of Analyse
//Solution's, ticked unless the root's .inspections file (CIDEProfileFile) turns it off, with its severity, which can be
//the other one, and under them what the one selected says of itself.  OK writes what was changed to the file; the last
//run's findings stay as they are until the next.  The folders with a file of their own are named, as the page doesn't
//show what those say.  With no solution open there is no file, so nothing can be changed.
//Design page: Docs/ide/design/analysis.md
class CIDEInspectionsPage : public CSettingsPage
{
CONSTRUCTABLE(CIDEInspectionsPage);
DESTRUCTABLE(CIDEInspectionsPage);
protected:
	CIDEContent*				mpcContent;  //Not held.
	CAnalysis					mcChecks;  //Every check, by name: the table's rows.
	CIDEProfileFile				mcFile;
	Ptr<CTable>					mpTable;
	Ptr<CComponent>				mpRows;  //Its list, which has its keys.
	Ptr<CIDEInspectionReport>	mpReport;
	Ptr<CGridContainer>			mpBody;
	CChars						mszKeepProblem;  //Why OK couldn't write the file, or empty.

public:
	void			Init(CIDEContent* pcContent, Ptr<CDialog> pDialog);
	void			Class(void) override;
	void			Free(void) override;

	const char*		GetTitle(void) const override;
	Ptr<CComponent>	GetBody(void) const override;
	Ptr<CComponent>	GetFirstEditor(void) const override;
	void			Keep(void) override;
	const char*		GetKeepProblem(void) const;
	void			SelectCheck(const char* szCheck);
	void			ApplyEdits(const char* szEdits);

protected:
	EInspectionTier	GetRowTier(int32 iRow);
	void			AppendFolders(CChars* pszDest);
	int32			FindRow(const char* szCheck);
	void			RowSelected(void);
	void			ShowSelectedRow(void);
	void			Print(CChars* pszDest);
};


#endif // __IDE_INSPECTIONS_PAGE_H__

