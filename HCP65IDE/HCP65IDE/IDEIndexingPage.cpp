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
#include <stdlib.h>
#include <string.h>
#include "BaseLib/ArrayChars.h"
#include "IDEContent.h"
#include "IDEIndexingPage.h"


//////////////////////////////////////////////////////////////////////////
//
// The page shows the threads as they are set.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexingPage::Init(CIDEContent* pcContent, Ptr<CDialog> pDialog)
{
	Ptr<CWindow>	pWindow;
	SDialogLook*	psLook;
	CChars			szNumber;

	PreInit();
	CSettingsPage::Init();
	mpcContent = pcContent;
	pWindow = pDialog->GetWindow();
	psLook = pDialog->GetLook();

	szNumber.Init();
	szNumber.Append((uint32)pcContent->GetIndexing()->GetThreads());
	OTMallocHeld<CTextField>(mpThreads, pWindow, psLook->pcTheme, szNumber.Text());
	mpThreads->SetAlignment(CSH_Stretch, CSV_Center);
	szNumber.Kill();

	CreateForm(mpBody, pWindow, psLook);
	mpBody->AddRow(NULL, mpBody->CreateLabel("More threads index faster, and each needs about half a gigabyte of memory:", false));
	mpBody->AddRow("Threads (0: as many as fit in memory):", mpThreads);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexingPage::Class(void)
{
	CSettingsPage::Class();
	U_Pointer(mpcContent);
	M_Pointer(mpThreads);
	M_Pointer(mpBody);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexingPage::Free(void)
{
	CSettingsPage::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// OK: the number of threads (one that isn't a number, or is over
// IDE_INDEXING_MAX_THREADS, keeps what there was).
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexingPage::Keep(void)
{
	const char*	szThreads;
	size		i;
	int			iThreads;

	szThreads = mpThreads->GetText();
	for (i = 0; (szThreads[i] >= '0') && (szThreads[i] <= '9'); i++)
	{
	}
	iThreads = ((i > 0) && (i <= 4) && (szThreads[i] == '\0')) ? atoi(szThreads) : -1;
	if ((iThreads >= 0) && (iThreads <= IDE_INDEXING_MAX_THREADS))
	{
		mpcContent->GetIndexing()->SetThreads((uint32)iThreads);
		mpcContent->GetSettings()->WriteSettings();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The IDE's checks' edits, as if typed (HCP65_IDE_INDEXING_EDITS):
// "threads:3".
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexingPage::ApplyEdits(const char* szEdits)
{
	CArrayChars	aszEdits;
	size		i;
	const char*	szArgument;

	aszEdits.Init();
	aszEdits.Split(szEdits, ';');
	for (i = 0; i < aszEdits.NumElements(); i++)
	{
		if ((szArgument = FindIDEStepArgument(aszEdits.GetText(i), "threads:")) != NULL)
		{
			mpThreads->SetText(szArgument);
		}
	}
	aszEdits.Kill();
}


const char* CIDEIndexingPage::GetTitle(void) const { return "Indexing"; }
Ptr<CComponent> CIDEIndexingPage::GetBody(void) const { return mpBody; }
Ptr<CComponent> CIDEIndexingPage::GetFirstEditor(void) const { return mpThreads; }
