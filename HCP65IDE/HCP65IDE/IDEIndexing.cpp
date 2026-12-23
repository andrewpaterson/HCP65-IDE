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
#include "BaseLib/ArrayChars.h"
#include "StandardLib/ClassDefines.h"
#include "IDEContent.h"
#include "IDEIndexing.h"


//Indexing's settings (ReadSettings): <Indexing Threads="0"/>.
#define IDE_INDEXING_SETTINGS_TAG		"Indexing"
#define IDE_INDEXING_THREADS_ATTRIBUTE	"Threads"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexing::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	muiShown = 0;
	mbFinished = false;
	muiThreads = 0;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexing::Class(void)
{
	CIDEFeature::Class();
	M_Pointer(mpPane);
	M_Pointer(mpMessages);
	M_Pointer(mpTool);
	U_Size(muiShown);
	U_Bool(mbFinished);
	U_UInt32(muiThreads);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexing::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
// The Indexing tab, put at psPlace.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexing::CreatePane(SDockPlace* psPlace)
{
	OTMallocHeld<CIDEBuildPane>(mpPane, mpcContent->GetWindow(), mpcContent->GetTheme(), mpcContent->GetCodeFamily(), mpcContent->GetTheme()->GetColour(TC_Text));
	mpPane->SetMessageColours(mpcContent->GetTheme()->GetColour(TC_Failure), mpcContent->GetTheme()->GetColour(TC_Warning));
	OTMallocHeld<CIDEMessageOutput>(mpMessages, mpcContent, mpPane, "indexing problems");
	mpTool = mpcContent->GetDock()->AddPane(IDE_INDEXING_ID, "Indexing", NULL, mpPane->GetComponent(), DPK_Tool, psPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// Each tick of the status line: an indexing the code model has started
// since is shown from its start, then what its units couldn't include as
// they find it, its progress, and when it is done how long it took.  True
// while it is being built, so it is looked at again soon.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEIndexing::Update(void)
{
	CIDECodeModel*	pcModel;
	CArrayChars		aszLines;
	CChars			szLine;
	size			uiIndexed;
	size			uiToIndex;
	size			uiProblemUnits;
	int64			iMilliseconds;
	ARGB32			sColour;

	pcModel = mpcContent->GetCodeModel();
	pcModel->GetIndexingProgress(&uiIndexed, &uiToIndex);
	aszLines.Init();
	if (pcModel->NumIndexings() != muiShown)
	{
		//A new indexing: what the last wrote goes.
		muiShown = pcModel->NumIndexings();
		mbFinished = false;
		mpPane->Clear();
		mpMessages->Clear();
		szLine.Init("Indexing ");
		AppendIDECount(&szLine, uiToIndex, " file", " files");
		szLine.Append(" (");
		szLine.Append(pcModel->GetConfiguration());
		szLine.Append(")");
		aszLines.Add(szLine.Text());
		szLine.Kill();
	}
	if ((muiShown == 0) || mbFinished)
	{
		aszLines.Kill();
		return false;
	}

	pcModel->TakeIndexingProblems(&aszLines);
	iMilliseconds = pcModel->GetIndexingMilliseconds();
	if (iMilliseconds < 0)
	{
		mpPane->AppendLines(&aszLines);
		mpPane->SetProgress((uiToIndex > 0) ? ((float)uiIndexed / (float)uiToIndex) : 0.0f, mpcContent->GetTheme()->GetColour(TC_Accent));
		aszLines.Kill();
		return true;
	}

	//Done: how long it took, and green, or red if some units couldn't be read whole.
	mbFinished = true;
	uiProblemUnits = pcModel->NumIndexingProblemUnits();
	szLine.Init("Indexed ");
	AppendIDECount(&szLine, uiToIndex, " file in ", " files in ");
	szLine.Append((uint32)(iMilliseconds / 1000));
	szLine.Append('.');
	szLine.Append((uint32)((iMilliseconds % 1000) / 100));
	szLine.Append(" s");
	if (uiProblemUnits > 0)
	{
		szLine.Append("; ");
		szLine.Append((uint32)uiProblemUnits);
		szLine.Append(" had errors (above), and the rest of each is indexed");
	}
	szLine.Append('.');
	aszLines.Add(szLine.Text());
	szLine.Kill();
	mpPane->AppendLines(&aszLines);
	sColour = mpcContent->GetTheme()->GetColour((uiProblemUnits > 0) ? TC_Failure : TC_Success);
	mpPane->SetProgress(1.0f, sColour);
	aszLines.Kill();
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the tab shows the end of the code model's last indexing: what
// its units couldn't include and how long it took (the script's
// indexshown).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEIndexing::IsShown(void)
{
	return mbFinished && (muiShown != 0) && (muiShown == mpcContent->GetCodeModel()->NumIndexings());
}


//////////////////////////////////////////////////////////////////////////
//
// The threads the code model indexes on from its next indexing, 0 for as
// many as the memory holds: Settings' Indexing page's.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexing::SetThreads(uint32 uiThreads)
{
	muiThreads = uiThreads;
	mpcContent->GetCodeModel()->SetIndexingThreads(uiThreads);
}
uint32 CIDEIndexing::GetThreads(void) const { return muiThreads; }


//////////////////////////////////////////////////////////////////////////
//
// Indexing's part of the settings' file (see CIDESettings):
// <Indexing Threads="0"/>, the threads to index on, 0 for as many as the
// memory holds.  Without it, or with a number out of range, it stays as
// it is.
//
//////////////////////////////////////////////////////////////////////////
void CIDEIndexing::ReadSettings(CMarkupTag* pcSettings)
{
	CMarkupTag*	pcTag;
	char*		szValue;
	int			iValue;

	pcTag = pcSettings->GetTag(IDE_INDEXING_SETTINGS_TAG);
	szValue = pcTag ? pcTag->GetStringAttribute(IDE_INDEXING_THREADS_ATTRIBUTE) : NULL;
	iValue = (szValue != NULL) ? atoi(szValue) : -1;
	if ((iValue >= 0) && (iValue <= IDE_INDEXING_MAX_THREADS))
	{
		SetThreads((uint32)iValue);
	}
}


void CIDEIndexing::WriteSettings(CXMLWriter* pcWriter)
{
	pcWriter->Begin(IDE_INDEXING_SETTINGS_TAG);
	pcWriter->Attribute(IDE_INDEXING_THREADS_ATTRIBUTE, (int32)muiThreads);
	pcWriter->End();
}


Ptr<CIDEBuildPane> CIDEIndexing::GetPane(void) const { return mpPane; }
Ptr<CDockPane> CIDEIndexing::GetTool(void) const { return mpTool; }
Ptr<CIDEMessageOutput> CIDEIndexing::GetMessages(void) const { return mpMessages; }


//////////////////////////////////////////////////////////////////////////
//
// What Next and Previous Occurrence need of a tool window (CIDEOccurrences):
// the Indexing tab, and whether it has a problem with a place to go to.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CDockPane> CIDEIndexing::GetSteppablePane(void) const { return mpTool; }
const char* CIDEIndexing::GetSteppableName(void) { return "Indexing"; }
bool CIDEIndexing::HasSteps(void) { return mpMessages.IsNotNull() && mpMessages->HasMessages(); }
bool CIDEIndexing::Step(bool bNext, bool bKeepKeys) { return mpMessages->Step(bNext, bKeepKeys); }

