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
#include "StandardLib/ClassDefines.h"
#include "IDEContent.h"
#include "IDEEditedFiles.h"


#define IDE_EDITS_POLL	20
#define IDE_PREVIEW_TOKENS		1000000		//A file highlighted for a preview, not a tab, has one of this many change counts, from
#define IDE_PREVIEW_FIRST_TOKEN	(MAX_SIZE - IDE_PREVIEW_TOKENS)	//this one up: no editor is changed so often.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditedFiles::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	muiIndexings = 0;
	masPreviews.Init();
	muiPreviewToken = 0;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditedFiles::Class(void)
{
	CIDEFeature::Class();
	U_Size(muiIndexings);
	U_Unknown(CArrayIDEPreviewRequests, masPreviews);
	U_Size(muiPreviewToken);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditedFiles::Free(void)
{
	while (masPreviews.NumElements() > 0)
	{
		RemovePreview(0);
	}
	masPreviews.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each tick: what the edits thread made is shown, then the tabs whose
// text has been left alone for a moment since an edit are given to it,
// to be highlighted and indexed again (from one parse).  Returns how many
// milliseconds until a tab might be due or the thread is to be looked at
// again, -1 for never.
//
//////////////////////////////////////////////////////////////////////////
int64 CIDEEditedFiles::UpdateEditedTabs(int64 iNow)
{
	return GiveEditedTabs(iNow, false, true);
}


//////////////////////////////////////////////////////////////////////////
//
// The tabs changed since they were indexed are indexed again (and
// highlighted, if that is pending) straight away, on this thread, after
// waiting for the edits thread: before Rename, Find Usages or Go to is
// worked out.
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditedFiles::UpdateEditedTabsNow(void)
{
	GiveEditedTabs(GetDebugTickCount(), true, true);
}


//////////////////////////////////////////////////////////////////////////
//
// The tabs changed since they were highlighted are highlighted again (so
// parsed: their outline and syntax ranges) straight away, on this thread,
// for Extend Selection and File Structure, which want the text's syntax
// and not the index.  Nothing is indexed, so nothing waits for Analyse
// Solution: the tabs are indexed at a later tick.
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditedFiles::UpdateEditedSyntaxNow(void)
{
	GiveEditedTabs(GetDebugTickCount(), true, false);
}


//////////////////////////////////////////////////////////////////////////
//
// The edited tabs given to the code model's edits thread, or with bNow worked out on this thread.  A
// tab is indexed again only once the whole solution has been (IsIndexing), and again after the index
// is built again from the files.  While Analyse Solution runs nothing is indexed (it holds the index),
// but with bNow, which wants the index as the editors have it, it waits for the run to end, in a
// dialog with Cancel; without bIndexNow (bNow for the syntax alone) nothing is indexed, so nothing
// waits.  Without bNow, nothing is given while the thread is busy: the tabs keep their edits and are
// given once it has finished.  See UpdateEditedTabs for what is returned.
//
// When one edited tab is due to be indexed all of them are given, though
// others haven't been left alone for long: a refactoring's edit opens
// files, whose tabs are due at once, and may change a header whose tab
// was open and isn't.  Given later, the header would be indexed after
// the files that include it had been parsed with its old text.
//
//////////////////////////////////////////////////////////////////////////
int64 CIDEEditedFiles::GiveEditedTabs(int64 iNow, bool bNow, bool bIndexNow)
{
	size					i;
	Ptr<CIDEEditorTab>		pTab;
	bool					bCanIndex;
	bool					bHighlight;
	bool					bIndex;
	bool					bTogether;
	int64					iWait;
	int64					iSoonest;
	size					uiGiven;
	CArrayIDEEditedFiles	apsFiles;

	if (bNow && bIndexNow && mpcContent->GetCodeModel()->IsAnalysing() && HasStaleIndex())
	{
		mpcContent->GetBuilding()->WaitForAnalysisOnUIThread();
	}
	if (!TakeEditedFiles(bNow))
	{
		return IDE_EDITS_POLL;
	}
	if (muiIndexings != mpcContent->GetCodeModel()->NumIndexings())
	{
		muiIndexings = mpcContent->GetCodeModel()->NumIndexings();
		for (i = 0; i < mpcContent->GetDocuments()->NumTabs(); i++)
		{
			mpcContent->GetDocuments()->GetTab(i)->IndexRestarted();
		}
	}

	bCanIndex = bIndexNow && !mpcContent->GetCodeModel()->IsIndexing() && !mpcContent->GetCodeModel()->IsAnalysing();
	bTogether = bNow;
	for (i = 0; bCanIndex && !bTogether && (i < mpcContent->GetDocuments()->NumTabs()); i++)
	{
		bTogether = mpcContent->GetDocuments()->GetTab(i)->IsIndexDue(iNow);
	}
	iSoonest = -1;
	apsFiles.Init();
	for (i = 0; i < mpcContent->GetDocuments()->NumTabs(); i++)
	{
		pTab = mpcContent->GetDocuments()->GetTab(i);
		if (pTab->TakeEdits(iNow, bTogether, bCanIndex, &bHighlight, &bIndex, &iWait))
		{
			uiGiven = apsFiles.NumElements();
			AddEditedFile(pTab->GetProject(), pTab->GetFileName(), pTab->GetEditor()->GetText(), pTab->GetEditor()->GetChangeCount(), bHighlight, bIndex, pTab->IsEdited(), &apsFiles);
			if (apsFiles.NumElements() > uiGiven)
			{
				//An editor's file highlighted is checked too, for the Problems pane; a preview's isn't.
				apsFiles.GetPtr(uiGiven)->bCheck = bHighlight;
			}
		}
		else
		{
			iSoonest = ChooseIDESoonerWait(iSoonest, iWait);
		}
	}

	//The files previews show are highlighted with them, but not when they are wanted at once.
	if (!bNow)
	{
		GivePreviews(&apsFiles);
	}

	if (apsFiles.NumElements() > 0)
	{
		mpcContent->GetCodeModel()->ProcessEditedFiles(&apsFiles, bNow);
		if (bNow)
		{
			TakeEditedFiles(true);
		}
		else
		{
			iSoonest = IDE_EDITS_POLL;
		}
	}
	apsFiles.Kill();
	return iSoonest;
}


//////////////////////////////////////////////////////////////////////////
//
// The open files' edits have all been worked out and taken back: none is
// still to be given to the edits thread, it isn't working on any, and
// nothing it made is waiting (what the script's editsdone waits for).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEEditedFiles::IsCaughtUp(void)
{
	size	i;

	if (mpcContent->GetCodeModel()->IsProcessingEditedFiles() || mpcContent->GetCodeModel()->HasEditedFiles())
	{
		return false;
	}
	for (i = 0; i < mpcContent->GetDocuments()->NumTabs(); i++)
	{
		if (!mpcContent->GetDocuments()->GetTab(i)->IsEditsGiven())
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// An open file's index isn't its editor's text as it is now.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEEditedFiles::HasStaleIndex(void)
{
	size				i;
	Ptr<CIDEEditorTab>	pTab;

	for (i = 0; i < mpcContent->GetDocuments()->NumTabs(); i++)
	{
		pTab = mpcContent->GetDocuments()->GetTab(i);
		if ((pTab->GetProject() != WORKSPACE_NO_PROJECT) && !pTab->IsIndexCurrent())
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Everything is indexed again, from the files; the open files with edits
// are indexed again from their editors once that has finished.  What the
// edits thread made is shown first: the model forgets it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditedFiles::ReindexAll(void)
{
	TakeEditedFiles(true);
	mpcContent->GetCodeModel()->ReindexAll();
}


//////////////////////////////////////////////////////////////////////////
//
// A file closed without saving its edits is indexed again as it is on
// disk, on the edits thread: the index had its editor's text.
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditedFiles::ReindexDiscarded(Ptr<CIDEEditorTab> pTab)
{
	CArrayIDEEditedFiles	apsFiles;

	if ((pTab->GetProject() == WORKSPACE_NO_PROJECT) || mpcContent->GetCodeModel()->IsIndexing())
	{
		return;
	}
	if (mpcContent->GetCodeModel()->IsAnalysing())
	{
		mpcContent->GetBuilding()->WaitForAnalysisOnUIThread();
	}
	TakeEditedFiles(true);
	apsFiles.Init();
	AddEditedFile(pTab->GetProject(), pTab->GetFileName(), NULL, 0, false, true, false, &apsFiles);
	mpcContent->GetCodeModel()->ProcessEditedFiles(&apsFiles, false);
	apsFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The files changed on the disk (outside the IDE): each the workspace's
// projects have, and that isn't open (an open one's tab is read again,
// which indexes it), is indexed again from the disk, as a tab's discarded
// edits are (ReindexDiscarded).  Nothing is done while the workspace is
// being indexed: that reads them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditedFiles::ReindexFromDisk(CArrayChars* paszFiles)
{
	CArrayIDEEditedFiles	apsFiles;
	size					uiProject;
	size					i;

	if ((paszFiles->NumElements() == 0) || mpcContent->GetCodeModel()->IsIndexing())
	{
		return;
	}
	if (mpcContent->GetCodeModel()->IsAnalysing())
	{
		mpcContent->GetBuilding()->WaitForAnalysisOnUIThread();
	}
	TakeEditedFiles(true);
	apsFiles.Init();
	for (i = 0; i < paszFiles->NumElements(); i++)
	{
		uiProject = mpcContent->GetCodeModel()->FindProjectOfFile(paszFiles->GetText(i));
		if ((uiProject != WORKSPACE_NO_PROJECT) && mpcContent->GetDocuments()->FindTab(paszFiles->GetText(i)).IsNull())
		{
			AddEditedFile(uiProject, paszFiles->GetText(i), NULL, 0, false, true, false, &apsFiles);
		}
	}
	mpcContent->GetCodeModel()->ProcessEditedFiles(&apsFiles, false);
	apsFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A file to work out added to papsFiles, its text copied from szText
// (NULL: the file is read).  Only C and C++ files are worked out.  A
// header is parsed in the first unit that included it, from that unit's
// editor if it is open: to index it, preprocessed from szText from now
// on; unedited (bEdited false), as its file is.  An edited header that
// isn't indexed, or one no unit has included, is parsed on its own.
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditedFiles::AddEditedFile(size uiProject, const char* szFileName, const char* szText, size uiChanges, bool bHighlight, bool bIndex, bool bEdited, CArrayIDEEditedFiles* papsFiles)
{
	SIDEEditedFile*		psFile;
	ESourceFileKind		eType;
	size				uiUnitProject;
	CChars				szUnit;
	Ptr<CIDEEditorTab>	pUnitTab;

	//C and C++, and the documentation pages, whose references to code are resolved (CIDECodeModel::ProcessEditedPage).
	eType = FindSourceFileKind(szFileName);
	if ((eType == SFK_Other) && !CWorkspaceIndex::IsPageFile(szFileName))
	{
		return;
	}

	psFile = NewMalloc<SIDEEditedFile>();
	psFile->Init(uiProject, szFileName, szText, uiChanges, bHighlight, bIndex);
	if ((eType == SFK_Header) && (bIndex || !bEdited))
	{
		if (bIndex)
		{
			mpcContent->GetCodeModel()->SetHeaderText(szFileName, szText);
		}
		szUnit.Init();
		if (mpcContent->GetCodeModel()->GetIncluder(szFileName, &uiUnitProject, &szUnit))
		{
			pUnitTab = mpcContent->GetDocuments()->FindTab(szUnit.Text());
			psFile->SetUnit(uiUnitProject, szUnit.Text(), pUnitTab.IsNotNull() ? pUnitTab->GetEditor()->GetText() : NULL);
		}
		else
		{
			psFile->bIndex = false;
		}
		szUnit.Kill();
	}
	papsFiles->Add(psFile);
}


//////////////////////////////////////////////////////////////////////////
//
// What the edits thread made shown: the highlights of each file whose
// editor hasn't changed since its text was given (one that has is given
// again), with a page's parse for its preview, and the text each file's
// index has.  Without bWait, false if
// the thread hasn't finished.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEEditedFiles::TakeEditedFiles(bool bWait)
{
	CArrayIDEEditedFiles	apsFiles;
	SIDEEditedFile*			psFile;
	Ptr<CIDEEditorTab>		pTab;
	size					i;

	apsFiles.Init();
	if (!mpcContent->GetCodeModel()->TakeEditedFiles(&apsFiles, bWait))
	{
		apsFiles.Kill();
		return false;
	}
	for (i = 0; i < apsFiles.NumElements(); i++)
	{
		psFile = apsFiles.GetPtr(i);
		if (TakePreview(psFile))
		{
			continue;
		}
		pTab = (psFile->bHighlighted || psFile->bIndexed || psFile->bChecked) ? mpcContent->GetDocuments()->FindTab(psFile->szFileName.Text()) : Ptr<CIDEEditorTab>();
		if (pTab.IsNotNull() && psFile->bIndexed && psFile->bText)
		{
			pTab->Indexed(psFile->uiChanges);
		}
		if (pTab.IsNotNull() && psFile->bHighlighted && (pTab->GetEditor()->GetChangeCount() == psFile->uiChanges))
		{
			pTab->SetHighlights(&psFile->acHighlights, &mpcContent->GetTodo());
			pTab->SetSyntaxRanges(&psFile->asSyntaxRanges, psFile->uiChanges);
			pTab->SetOutline(&psFile->cOutline, psFile->uiChanges);
			mpcContent->GetMarkdownPreviews()->PageParsed(pTab, psFile);
		}
		if (pTab.IsNotNull() && psFile->bChecked && (pTab->GetEditor()->GetChangeCount() == psFile->uiChanges))
		{
			pTab->SetProblems(&psFile->cProblems, psFile->uiChanges, mpcContent->GetTheme()->GetColour(TC_Failure), mpcContent->GetTheme()->GetColour(TC_Warning));
		}
	}
	KillIDEEditedFiles(&apsFiles);
	apsFiles.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A file a preview shows is highlighted by the edits thread, as an edited
// tab is, from szText (the preview's): what it makes is given to the
// asker's PreviewHighlighted at a later UpdateEditedTabs.  A file an
// asker asks for before its last was given to the thread takes its
// place.  The asker isn't held: it calls ForgetPreviewAsker before it
// goes.
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditedFiles::HighlightPreview(CIDEPreviewAsker* pcAsker, const char* szFileName, const char* szText)
{
	SIDEPreviewRequest*	psRequest;
	size				i;

	for (i = 0; i < masPreviews.NumElements(); i++)
	{
		psRequest = masPreviews.Get(i);
		if ((psRequest->pcAsker == pcAsker) && !psRequest->bGiven)
		{
			psRequest->szFileName.Set(szFileName);
			psRequest->szText.Set(szText);
			return;
		}
	}
	psRequest = masPreviews.Add();
	psRequest->pcAsker = pcAsker;
	psRequest->szFileName.Init(szFileName);
	psRequest->szText.Init(szText);
	psRequest->uiToken = 0;
	psRequest->bGiven = false;
	mpcContent->GetWindow()->RequestTick(0);
}


//////////////////////////////////////////////////////////////////////////
//
// An asker is going: what it asked for isn't given to it, or to the
// thread if it hasn't been.
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditedFiles::ForgetPreviewAsker(CIDEPreviewAsker* pcAsker)
{
	size	i;

	for (i = masPreviews.NumElements(); i > 0; i--)
	{
		if (masPreviews.Get(i - 1)->pcAsker == pcAsker)
		{
			if (masPreviews.Get(i - 1)->bGiven)
			{
				masPreviews.Get(i - 1)->pcAsker = NULL;
			}
			else
			{
				RemovePreview(i - 1);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditedFiles::RemovePreview(size uiIndex)
{
	masPreviews.Get(uiIndex)->szText.Kill();
	masPreviews.Get(uiIndex)->szFileName.Kill();
	masPreviews.RemoveAt(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// The previews' files not yet with the edits thread are added to those
// given to it, each known by a change count no editor has.  One that
// can't be highlighted (it isn't code) is forgotten.
//
//////////////////////////////////////////////////////////////////////////
void CIDEEditedFiles::GivePreviews(CArrayIDEEditedFiles* papsFiles)
{
	SIDEPreviewRequest*	psRequest;
	size				uiBefore;
	size				i;

	for (i = masPreviews.NumElements(); i > 0; i--)
	{
		psRequest = masPreviews.Get(i - 1);
		if (psRequest->bGiven)
		{
			continue;
		}
		muiPreviewToken = (muiPreviewToken + 1) % IDE_PREVIEW_TOKENS;
		psRequest->uiToken = IDE_PREVIEW_FIRST_TOKEN + muiPreviewToken;
		uiBefore = papsFiles->NumElements();
		AddEditedFile(mpcContent->GetCodeModel()->FindProjectOfFile(psRequest->szFileName.Text()), psRequest->szFileName.Text(), psRequest->szText.Text(), psRequest->uiToken, true, false, false, papsFiles);
		if (papsFiles->NumElements() > uiBefore)
		{
			psRequest->bGiven = true;
			psRequest->szText.Set("");
		}
		else
		{
			RemovePreview(i - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A file the edits thread has done with: if it was a preview's it is
// given to whoever asked for it, if they still want it.  False if it is a
// tab's.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEEditedFiles::TakePreview(SIDEEditedFile* psFile)
{
	SIDEPreviewRequest*	psRequest;
	CIDEPreviewAsker*	pcAsker;
	size				i;

	if (psFile->uiChanges < IDE_PREVIEW_FIRST_TOKEN)
	{
		return false;
	}
	for (i = 0; i < masPreviews.NumElements(); i++)
	{
		psRequest = masPreviews.Get(i);
		if (psRequest->bGiven && (psRequest->uiToken == psFile->uiChanges))
		{
			pcAsker = psRequest->pcAsker;
			RemovePreview(i);
			if (pcAsker && psFile->bHighlighted)
			{
				pcAsker->PreviewHighlighted(psFile->szFileName.Text(), &psFile->acHighlights);
			}
			break;
		}
	}
	return true;
}


bool CIDEEditedFiles::IsHighlightingPreview(void) const { return masPreviews.NumElements() > 0; }
