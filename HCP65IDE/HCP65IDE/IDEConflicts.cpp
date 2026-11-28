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
#include "WindowLib/Label.h"
#include "IDEContent.h"
#include "IDEConflicts.h"


#define IDE_SIGNATURE_CONFLICTS_SHOWN	12	//Problems Detected lists this many, and says how many more there are.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEConflicts::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEConflicts::Class(void)
{
	U_Pointer(mpcContent);
	M_Pointer(mpDialog);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEConflicts::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDEConflicts::Save(CObjectWriter* pcFile) { return false; }
bool CIDEConflicts::Load(CObjectReader* pcFile) { return false; }


//////////////////////////////////////////////////////////////////////////
//
// As IntelliJ's Problems Detected: what stands in the way, a line each
// (the first few, and how many more), with Continue and Cancel.  True to
// go on.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEConflicts::ShowConflicts(CArrayChars* paszConflicts)
{
	Ptr<CLabel>	pLabel;
	CChars		szMore;
	size		i;
	bool		bContinue;

	mpDialog = OMalloc<CDialog>(mpcContent->GetWindow(), mpcContent->GetDialogLook(), "Problems Detected");
	for (i = 0; (i < paszConflicts->NumElements()) && (i < IDE_SIGNATURE_CONFLICTS_SHOWN); i++)
	{
		pLabel = OMalloc<CLabel>(mpDialog->GetWindow(), mpcContent->GetTheme()->GetFont(), paszConflicts->GetText(i));
		pLabel->SetAlignment(CSH_Left, CSV_Center);
		mpDialog->AddEditor("", pLabel);
	}
	if (paszConflicts->NumElements() > IDE_SIGNATURE_CONFLICTS_SHOWN)
	{
		szMore.Init("... and ");
		szMore.Append((uint32)(paszConflicts->NumElements() - IDE_SIGNATURE_CONFLICTS_SHOWN));
		szMore.Append(" more.");
		pLabel = OMalloc<CLabel>(mpDialog->GetWindow(), mpcContent->GetDimFont(), szMore.Text());
		pLabel->SetAlignment(CSH_Left, CSV_Center);
		mpDialog->AddEditor("", pLabel);
		szMore.Kill();
	}
	pLabel = NULL;
	mpDialog->SetOKCaption("Continue");
	mpcContent->GetScript()->WatchDialog(mpDialog);
	bContinue = mpDialog->Show(760);
	mpDialog = NULL;
	return bContinue;
}

