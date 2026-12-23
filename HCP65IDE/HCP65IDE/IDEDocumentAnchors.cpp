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
#include "BaseLib/TextFile.h"
#include "StandardLib/ClassDefines.h"
#include "IDEContent.h"
#include "IDEDocumentAnchors.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEDocumentAnchors::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mapcAnchors.Init();
	mbReloading = false;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEDocumentAnchors::Class(void)
{
	CIDEFeature::Class();
	U_Unknown(CArrayIDEDocumentAnchors, mapcAnchors);
	U_Bool(mbReloading);
}


//////////////////////////////////////////////////////////////////////////
//
// The anchors of the tabs still open (their editors are going too).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDocumentAnchors::Free(void)
{
	size				i;
	CIDEDocumentAnchor*	pcAnchor;

	for (i = 0; i < mapcAnchors.NumElements(); i++)
	{
		pcAnchor = mapcAnchors.GetPtr(i);
		SafeKill(pcAnchor);
	}
	mapcAnchors.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEDocumentAnchor::Init(CIDEDocumentAnchors* pcAnchors, CIDEEditorTab* pcTab)
{
	mpcAnchors = pcAnchors;
	mpcTab = pcTab;
}


void CIDEDocumentAnchor::Kill(void)
{
	mpcTab = NULL;
}


void CIDEDocumentAnchor::DocumentChanged(STextDocumentChange* psChange)
{
	//The tab's name as it is now, which a rename changes.
	mpcAnchors->DocumentChanged(mpcTab->GetFileName(), psChange);
}


//////////////////////////////////////////////////////////////////////////
//
// A file opened in a tab: its edits are told to DocumentChanged.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDocumentAnchors::Add(Ptr<CIDEEditorTab> pTab)
{
	CIDEDocumentAnchor*	pcAnchor;

	pcAnchor = NewMalloc<CIDEDocumentAnchor>();
	pcAnchor->Init(this, &pTab);
	mapcAnchors.Add(pcAnchor);
	pTab->GetEditor()->AddDocumentListener(pcAnchor);
}


//////////////////////////////////////////////////////////////////////////
//
// A file's tab is closing: the places in it keep their lines.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDocumentAnchors::Remove(Ptr<CIDEEditorTab> pTab)
{
	size				i;
	CIDEDocumentAnchor*	pcAnchor;

	for (i = 0; i < mapcAnchors.NumElements(); i++)
	{
		pcAnchor = mapcAnchors.GetPtr(i);
		if (pcAnchor->mpcTab == &pTab)
		{
			pTab->GetEditor()->RemoveDocumentListener(pcAnchor);
			mapcAnchors.RemoveAt(i);
			SafeKill(pcAnchor);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An edit of the open file szFileName, after its text has changed: the
// places kept in the file, the navigation history's and Find Usages',
// move with their text (AdjustIDEPlace).  The line the edit starts on
// starts where it did, and for text put in so does its last line, which
// say where on their lines the edit is.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDocumentAnchors::DocumentChanged(const char* szFileName, STextDocumentChange* psChange)
{
	Ptr<CIDEEditorTab>	pTab;
	SIDEPlaceChange		sChange;

	pTab = mpcContent->GetDocuments()->FindTab(szFileName);
	if (mbReloading || pTab.IsNull())
	{
		return;
	}
	sChange.psChange = psChange;
	sChange.paiLines = NULL;
	sChange.iColumn = (int32)(psChange->uiStart - pTab->GetEditor()->GetLineStart(psChange->uiLine));
	sChange.iLastLength = 0;
	if (psChange->eChange == TDC_Inserted)
	{
		sChange.iLastLength = (int32)(psChange->uiEnd - pTab->GetEditor()->GetLineStart(psChange->LastLine()));
	}
	AdjustPlaces(szFileName, &sChange);
	mpcContent->GetNavigationHistory()->FileEdited(szFileName, &sChange);
	if (pTab->GetFindBar().IsNotNull())
	{
		pTab->GetFindBar()->DocumentChanged(psChange);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Everything that keeps places in szFileName moves them as psChange
// says.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDocumentAnchors::AdjustPlaces(const char* szFileName, SIDEPlaceChange* psChange)
{
	CIDEResultsWindow*	apcWindows[IDE_NUM_RESULTS_WINDOWS];
	size				uiWindows;
	size				i;

	mpcContent->GetNavigationHistory()->AdjustPlaces(szFileName, psChange);
	uiWindows = mpcContent->GetResultsWindows(apcWindows);
	for (i = 0; i < uiWindows; i++)
	{
		apcWindows[i]->AdjustPlaces(szFileName, psChange);
	}
	mpcContent->GetBreakpoints()->AdjustPlaces(szFileName, psChange);
}


//////////////////////////////////////////////////////////////////////////
//
// A file's tab is closing with edits that weren't saved: the places kept
// in it, which followed those edits, go back to where they are in the
// file as it is on the disk.  A place on a line the edits changed goes to
// the start of what that line was; one on a line they added goes to the
// line it was added at.  Nothing moves if the file can't be read.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDocumentAnchors::RestorePlaces(Ptr<CIDEEditorTab> pTab)
{
	CTextFile		cFile;
	CArrayInt		aiLines;
	SIDEPlaceChange	sChange;

	cFile.Init();
	if (cFile.Read(pTab->GetFileName()))
	{
		aiLines.Init();
		MakeIDESavedLines(pTab->GetEditor()->GetText(), cFile.Text(), &aiLines);
		memset(&sChange, 0, sizeof(SIDEPlaceChange));
		sChange.paiLines = &aiLines;
		AdjustPlaces(pTab->GetFileName(), &sChange);
		aiLines.Kill();
	}
	cFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A tab's text read again from its file, which changed on the disk: all
// of its text is replaced, which would take every place kept in it to
// its end, so they keep their lines.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDocumentAnchors::ReloadTab(Ptr<CIDEEditorTab> pTab, const char* szText)
{
	mbReloading = true;
	pTab->Reload(szText);
	mbReloading = false;
	mpcContent->GetInspectionResults()->FileChangedOutside(pTab->GetFileName());
}
