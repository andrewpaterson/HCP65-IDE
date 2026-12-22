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
#include "BaseLib/FileUtil.h"
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "IDEContent.h"
#include "IDEAnnotate.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEAnnotation::Init(const char* szFile)
{
	mszFile.Init(szFile);
	mcBlame.Init();
	mszHead.Init();
	mbAgain = false;
	muiShownChanges = MAX_SIZE;
	masShades.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEAnnotation::Kill(void)
{
	masShades.Kill();
	mszHead.Kill();
	mcBlame.Kill();
	mszFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEAnnotate::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mapcAnnotations.Init();
	mpMenuTab = NULL;
	muiMenuLine = 0;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEAnnotate::Class(void)
{
	CIDEFeature::Class();
	U_Unknown(CArrayIDEAnnotations, mapcAnnotations);
	M_Pointer(mpMenuTab);
	U_Size(muiMenuLine);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEAnnotate::Free(void)
{
	while (mapcAnnotations.NumElements() > 0)
	{
		Remove(mapcAnnotations.NumElements() - 1);
	}
	mapcAnnotations.Kill();
	CIDEFeature::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// Annotate with Git Blame: a toggle, ticked while the active file is
// annotated, and greyed when it isn't in git's last commit.
//
//////////////////////////////////////////////////////////////////////////
void CIDEAnnotate::AddCommands(Ptr<CCommandSet> pCommands)
{
	Ptr<CCommand>	pCommand;

	pCommand = pCommands->Add("Git.Annotate", "Annotate with Git Blame", "", Ptr<CImageCel>(), this, &CIDEAnnotate::ToggleAnnotate);
	pCommand->SetEnabledCheck(this, &CIDEAnnotate::CanAnnotate);
	pCommand->SetCheckedCheck(this, &CIDEAnnotate::IsAnnotated);
}


//////////////////////////////////////////////////////////////////////////
//
// Git's menu: Annotate with Git Blame after the comparisons.
//
//////////////////////////////////////////////////////////////////////////
void CIDEAnnotate::AddGitItems(Ptr<CMenuContainer> pMenu)
{
	pMenu->AddSeparator();
	pMenu->AddItem(mpcContent->GetCommands()->Find("Git.Annotate"));
}


//////////////////////////////////////////////////////////////////////////
//
// The gutter menu's items: Annotate with Git Blame then a separator, as
// IntelliJ IDEA's first, or on the annotations' column, for pTab's line
// uiLine, Close Annotations, Copy Revision Number and Show Diff, as
// IntelliJ IDEA's menu there; the last two greyed on a blank line.
//
//////////////////////////////////////////////////////////////////////////
void CIDEAnnotate::AddGutterItems(Ptr<CMenuContainer> pMenu, Ptr<CIDEEditorTab> pTab, size uiLine, bool bOnAnnotation)
{
	Ptr<CMenuItem>	pItem;
	bool			bCommit;

	if (bOnAnnotation)
	{
		mpMenuTab = pTab;
		muiMenuLine = uiLine;
		bCommit = pTab.IsNotNull() && (FindLineCommit(pTab, uiLine) != NULL);
		pItem = pMenu->AddItem("Close Annotations");
		pItem->SetTag(IDE_ANNOTATE_CLOSE_TAG);
		pItem = pMenu->AddItem("Copy Revision Number");
		pItem->SetTag(IDE_ANNOTATE_COPY_TAG);
		pItem->SetEnabled(bCommit);
		pItem = pMenu->AddItem("Show Diff");
		pItem->SetTag(IDE_ANNOTATE_DIFF_TAG);
		pItem->SetEnabled(bCommit);
		return;
	}
	pItem = pMenu->AddItem(mpcContent->GetCommands()->Find("Git.Annotate"));
	pItem->SetTag(IDE_ANNOTATE_TOGGLE_TAG);
	pMenu->AddSeparator();
}


//////////////////////////////////////////////////////////////////////////
//
// An item of the gutter's menu on the annotations' column clicked:
// Close Annotations closes the tab's; Copy Revision Number puts the
// line's commit's full hash on the clipboard; Show Diff opens the diff a
// click on the line would.  Annotate with Git Blame is its command.
//
//////////////////////////////////////////////////////////////////////////
void CIDEAnnotate::GutterItemClicked(CMenuItem* pcItem)
{
	SGitBlameCommit*	psCommit;

	if (mpMenuTab.IsNull())
	{
		return;
	}
	switch (pcItem->GetTag())
	{
	case IDE_ANNOTATE_CLOSE_TAG:
		Close(mpMenuTab);
		break;
	case IDE_ANNOTATE_COPY_TAG:
		psCommit = FindLineCommit(mpMenuTab, muiMenuLine);
		if (psCommit)
		{
			mpcContent->GetWindow()->GetClipboard()->SetText(psCommit->szHash.Text());
		}
		break;
	case IDE_ANNOTATE_DIFF_TAG:
		ShowCommit(mpMenuTab, muiMenuLine);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The active file's annotations shown, or closed if they are.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEAnnotate::ToggleAnnotate(void)
{
	Ptr<CIDEEditorTab>	pTab;

	if (!HasActiveTab())
	{
		return false;
	}
	pTab = mpcContent->GetDocuments()->GetActiveTab();
	if (IsFileAnnotated(pTab->GetFileName()))
	{
		Close(pTab);
		return true;
	}
	return Annotate(pTab);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the active file is in a repository and in its last commit, so
// git can blame it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEAnnotate::CanAnnotate(void)
{
	Ptr<CIDEEditorTab>	pTab;
	CGitRepository*		pcRepository;
	EGitFileState		eState;

	if (!HasActiveTab())
	{
		return false;
	}
	pTab = mpcContent->GetDocuments()->GetActiveTab();
	pcRepository = mpcContent->GetGitStatus()->GetGit()->FindRepository(pTab->GetFileName());
	if (pcRepository == NULL)
	{
		return false;
	}
	eState = pcRepository->GetFileState(pTab->GetFileName());
	return (eState != GFS_Untracked) && (eState != GFS_Ignored) && (eState != GFS_Added);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the active file is annotated (Annotate with Git Blame's tick).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEAnnotate::IsAnnotated(void)
{
	return HasActiveTab() && IsFileAnnotated(mpcContent->GetDocuments()->GetActiveTab()->GetFileName());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDEAnnotate::IsFileAnnotated(const char* szFile)
{
	return Find(szFile, NULL) != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The annotations of szFile, NULL if it isn't annotated; its index in
// puiIndex if that isn't NULL.
//
//////////////////////////////////////////////////////////////////////////
CIDEAnnotation* CIDEAnnotate::Find(const char* szFile, size* puiIndex)
{
	size			i;
	CIDEAnnotation*	pcAnnotation;

	for (i = 0; i < mapcAnnotations.NumElements(); i++)
	{
		pcAnnotation = mapcAnnotations.GetPtr(i);
		if (pcAnnotation->mszFile.Equals(szFile))
		{
			if (puiIndex)
			{
				*puiIndex = i;
			}
			return pcAnnotation;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Starts blaming pTab's file: its column shows once git has answered
// (PollAnnotations).  False, said on the status line, if it isn't in git.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEAnnotate::Annotate(Ptr<CIDEEditorTab> pTab)
{
	CIDEAnnotation*	pcAnnotation;

	if (IsFileAnnotated(pTab->GetFileName()))
	{
		return true;
	}
	if (mpcContent->GetGitStatus()->GetGit()->FindRepository(pTab->GetFileName()) == NULL)
	{
		mpcContent->ShowStatus("Annotate with Git Blame needs a file in a git repository.");
		return false;
	}
	pcAnnotation = NewMalloc<CIDEAnnotation>();
	pcAnnotation->Init(pTab->GetFileName());
	mapcAnnotations.Add(pcAnnotation);
	if (!Start(pcAnnotation))
	{
		Remove(mapcAnnotations.NumElements() - 1);
		return gcLogger.Error2(__METHOD__, " Could not start git blame for [", pTab->GetFileName(), "].", NULL);
	}
	mpcContent->GetWindow()->RequestTick(IDE_ANNOTATE_POLL);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// git blame started on pcAnnotation's file, its repository's head kept
// to see a commit by.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEAnnotate::Start(CIDEAnnotation* pcAnnotation)
{
	CGitRepository*	pcRepository;
	CChars			szRelative;
	bool			bResult;

	pcRepository = mpcContent->GetGitStatus()->GetGit()->FindRepository(pcAnnotation->mszFile.Text());
	if (pcRepository == NULL)
	{
		return false;
	}
	pcAnnotation->mszHead.Set(pcRepository->GetStatus()->GetHead());
	pcAnnotation->mbAgain = false;
	szRelative.Init();
	bResult = pcRepository->GetRelativePath(pcAnnotation->mszFile.Text(), &szRelative) && pcAnnotation->mcBlame.Start(pcRepository->GetRoot(), szRelative.Text());
	szRelative.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// pTab's annotations closed: its column goes.
//
//////////////////////////////////////////////////////////////////////////
void CIDEAnnotate::Close(Ptr<CIDEEditorTab> pTab)
{
	size	uiIndex;

	if (Find(pTab->GetFileName(), &uiIndex))
	{
		Remove(uiIndex);
	}
	pTab->GetCodeEditor()->ClearAnnotations();
}


//////////////////////////////////////////////////////////////////////////
//
// The annotations at uiIndex forgotten, their blame stopped if it runs.
//
//////////////////////////////////////////////////////////////////////////
void CIDEAnnotate::Remove(size uiIndex)
{
	CIDEAnnotation*	pcAnnotation;

	pcAnnotation = mapcAnnotations.GetPtr(uiIndex);
	pcAnnotation->mcBlame.Terminate();
	SafeKill(pcAnnotation);
	mapcAnnotations.RemoveAt(uiIndex, true);
}


//////////////////////////////////////////////////////////////////////////
//
// pTab is closing: its annotations go with it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEAnnotate::TabClosing(Ptr<CIDEEditorTab> pTab)
{
	size	uiIndex;

	if (mpMenuTab == pTab)
	{
		mpMenuTab = NULL;
	}

	if (Find(pTab->GetFileName(), &uiIndex))
	{
		Remove(uiIndex);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// szFile was saved: if it is annotated it is blamed again, so a line
// saved back as it was committed shows its commit again.
//
//////////////////////////////////////////////////////////////////////////
void CIDEAnnotate::FileSaved(const char* szFile)
{
	CIDEAnnotation*	pcAnnotation;

	pcAnnotation = Find(szFile, NULL);
	if (pcAnnotation == NULL)
	{
		return;
	}
	if (pcAnnotation->mcBlame.IsRunning())
	{
		pcAnnotation->mbAgain = true;
	}
	else
	{
		Start(pcAnnotation);
	}
	mpcContent->GetWindow()->RequestTick(IDE_ANNOTATE_POLL);
}


//////////////////////////////////////////////////////////////////////////
//
// From the window's tick: each blame that has ended is shown in its
// file's editor; one whose repository's head has moved (a commit, a
// checkout) is blamed again; an editor edited since its column was shown
// has it matched to its text again.  How long until the next look, -1
// if nothing is running.
//
//////////////////////////////////////////////////////////////////////////
int64 CIDEAnnotate::PollAnnotations(void)
{
	size				i;
	CIDEAnnotation*		pcAnnotation;
	Ptr<CIDEEditorTab>	pTab;
	CGitRepository*		pcRepository;
	bool				bRunning;

	bRunning = false;
	for (i = 0; i < mapcAnnotations.NumElements(); i++)
	{
		pcAnnotation = mapcAnnotations.GetPtr(i);
		pTab = mpcContent->GetDocuments()->FindTab(pcAnnotation->mszFile.Text());
		if (pTab.IsNull())
		{
			continue;
		}
		if (pcAnnotation->mcBlame.IsRunning())
		{
			if (pcAnnotation->mcBlame.Poll())
			{
				bRunning = true;
				continue;
			}
			if (pcAnnotation->mbAgain)
			{
				Start(pcAnnotation);
				bRunning = true;
				continue;
			}
			Shade(pcAnnotation);
			pcAnnotation->muiShownChanges = MAX_SIZE;
		}

		pcRepository = mpcContent->GetGitStatus()->GetGit()->FindRepository(pcAnnotation->mszFile.Text());
		if (pcRepository && !pcAnnotation->mszHead.Equals(pcRepository->GetStatus()->GetHead()))
		{
			Start(pcAnnotation);
			bRunning = true;
			continue;
		}
		if (pcAnnotation->muiShownChanges != pTab->GetEditor()->GetChangeCount())
		{
			Show(pcAnnotation, pTab);
		}
	}
	return bRunning ? IDE_ANNOTATE_POLL : -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether every annotated file's blame has ended and is shown as its
// editor's text is now (the script's annotated).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEAnnotate::IsShown(void)
{
	size				i;
	CIDEAnnotation*		pcAnnotation;
	Ptr<CIDEEditorTab>	pTab;

	for (i = 0; i < mapcAnnotations.NumElements(); i++)
	{
		pcAnnotation = mapcAnnotations.GetPtr(i);
		pTab = mpcContent->GetDocuments()->FindTab(pcAnnotation->mszFile.Text());
		if (pcAnnotation->mcBlame.IsRunning() || (pTab.IsNotNull() && (pcAnnotation->muiShownChanges != pTab->GetEditor()->GetChangeCount())))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Each commit's background, by its rank in age among the blame's
// commits: the oldest nearly the gutter's, the newest the furthest
// towards the accent, as IntelliJ IDEA colours its annotations by age.
//
//////////////////////////////////////////////////////////////////////////
void CIDEAnnotate::Shade(CIDEAnnotation* pcAnnotation)
{
	size				i;
	size				j;
	size				uiOlder;
	size				uiCommitted;
	SGitBlameCommit*	psCommit;
	ARGB32				sGutter;
	ARGB32				sAccent;
	float32				fWeight;

	sGutter = mpcContent->GetTheme()->GetColour(TC_Gutter);
	sAccent = mpcContent->GetTheme()->GetColour(TC_Accent);
	pcAnnotation->masShades.ReInit();

	uiCommitted = 0;
	for (i = 0; i < pcAnnotation->mcBlame.NumCommits(); i++)
	{
		if (!pcAnnotation->mcBlame.GetCommit(i)->bUncommitted)
		{
			uiCommitted++;
		}
	}
	for (i = 0; i < pcAnnotation->mcBlame.NumCommits(); i++)
	{
		psCommit = pcAnnotation->mcBlame.GetCommit(i);
		uiOlder = 0;
		for (j = 0; j < pcAnnotation->mcBlame.NumCommits(); j++)
		{
			if (!pcAnnotation->mcBlame.GetCommit(j)->bUncommitted && (pcAnnotation->mcBlame.GetCommit(j)->iAuthorTime < psCommit->iAuthorTime))
			{
				uiOlder++;
			}
		}
		fWeight = (uiCommitted > 0) ? IDE_ANNOTATE_SHADE * (float32)(uiOlder + 1) / (float32)uiCommitted : 0.0f;
		pcAnnotation->masShades.Add(Weight32BitColours(sAccent, sGutter, fWeight));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pTab's column: each line matched to the blamed lines shows its
// commit's date and author on its shade, with the commit as its tip.
// Lines edited since, or not committed, are blank.
//
//////////////////////////////////////////////////////////////////////////
void CIDEAnnotate::Show(CIDEAnnotation* pcAnnotation, Ptr<CIDEEditorTab> pTab)
{
	Ptr<CCodeEditor>	pEditor;
	CArraySize			auiLines;
	const char*			szText;
	size				uiLine;
	size				uiBlamed;
	SGitBlameCommit*	psCommit;
	CChars				szAnnotation;
	CChars				szTip;

	//In the text's colour, which reads on the shades as the line numbers' grey doesn't.
	pEditor = pTab->GetCodeEditor();
	pEditor->SetAnnotationColour(mpcContent->GetTheme()->GetColour(TC_Text));
	pEditor->ClearAnnotations();
	if (!pcAnnotation->mcBlame.IsBlamed())
	{
		mpcContent->ShowStatus("git couldn't blame the file: Annotate with Git Blame shows nothing.");
		pcAnnotation->muiShownChanges = pTab->GetEditor()->GetChangeCount();
		return;
	}

	szText = pTab->GetEditor()->GetText();
	auiLines.Init();
	pcAnnotation->mcBlame.MapLines(szText, strlen(szText), &auiLines);
	szAnnotation.Init();
	szTip.Init();
	for (uiLine = 0; uiLine < auiLines.NumElements(); uiLine++)
	{
		uiBlamed = auiLines.GetValue(uiLine);
		psCommit = (uiBlamed != MAX_SIZE) ? pcAnnotation->mcBlame.GetLineCommit(uiBlamed) : NULL;
		if ((psCommit == NULL) || psCommit->bUncommitted)
		{
			pEditor->SetLineAnnotation(uiLine, "", NULL, 0);
			continue;
		}
		szAnnotation.Clear();
		FormatGitDate(psCommit->iAuthorTime, psCommit->iAuthorZone, false, &szAnnotation);
		szAnnotation.Append(' ');
		szAnnotation.Append(psCommit->szAuthor);
		szTip.Clear();
		AppendTip(psCommit, &szTip);
		pEditor->SetLineAnnotation(uiLine, szAnnotation.Text(), szTip.Text(), pcAnnotation->masShades.SafeGetValue(pcAnnotation->mcBlame.GetLineCommitIndex(uiBlamed), 0));
	}
	szTip.Kill();
	szAnnotation.Kill();
	auiLines.Kill();
	pcAnnotation->muiShownChanges = pTab->GetEditor()->GetChangeCount();
}


//////////////////////////////////////////////////////////////////////////
//
// A commit's tip, as IntelliJ IDEA's: its hash, author and time on lines
// of their own, then its summary after an empty line.
//
//////////////////////////////////////////////////////////////////////////
void CIDEAnnotate::AppendTip(SGitBlameCommit* psCommit, CChars* pszDest)
{
	pszDest->Append("Commit: ");
	pszDest->Append(psCommit->szHash.Text(), IDE_ANNOTATE_HASH);
	pszDest->Append("\nAuthor: ");
	pszDest->Append(psCommit->szAuthor);
	if (!psCommit->szAuthorMail.Empty())
	{
		pszDest->Append(' ');
		pszDest->Append(psCommit->szAuthorMail);
	}
	pszDest->Append("\nDate: ");
	FormatGitDate(psCommit->iAuthorTime, psCommit->iAuthorZone, true, pszDest);
	pszDest->Append("\n\n");
	pszDest->Append(psCommit->szSummary);
}


//////////////////////////////////////////////////////////////////////////
//
// The commit pTab's line uiLine (from 0) shows, NULL if it is blank.
//
//////////////////////////////////////////////////////////////////////////
SGitBlameCommit* CIDEAnnotate::FindLineCommit(Ptr<CIDEEditorTab> pTab, size uiLine)
{
	CIDEAnnotation*		pcAnnotation;
	CArraySize			auiLines;
	const char*			szText;
	SGitBlameCommit*	psCommit;

	pcAnnotation = Find(pTab->GetFileName(), NULL);
	if ((pcAnnotation == NULL) || !pcAnnotation->mcBlame.IsBlamed())
	{
		return NULL;
	}
	szText = pTab->GetEditor()->GetText();
	auiLines.Init();
	pcAnnotation->mcBlame.MapLines(szText, strlen(szText), &auiLines);
	psCommit = NULL;
	if ((uiLine < auiLines.NumElements()) && (auiLines.GetValue(uiLine) != MAX_SIZE))
	{
		psCommit = pcAnnotation->mcBlame.GetLineCommit(auiLines.GetValue(uiLine));
	}
	auiLines.Kill();
	if (psCommit && psCommit->bUncommitted)
	{
		return NULL;
	}
	return psCommit;
}


//////////////////////////////////////////////////////////////////////////
//
// A line's annotation clicked: its commit's changes to the file.
//
//////////////////////////////////////////////////////////////////////////
void CIDEAnnotate::AnnotationClicked(CCodeEditor* pcEditor, size uiLine)
{
	Ptr<CIDEEditorTab>	pTab;
	size				i;

	for (i = 0; i < mpcContent->GetDocuments()->NumTabs(); i++)
	{
		pTab = mpcContent->GetDocuments()->GetTab(i);
		if (&pTab->GetCodeEditor() == pcEditor)
		{
			ShowCommit(pTab, uiLine);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A diff of what the commit pTab's line uiLine shows did to the file: the
// file in the commit's parent on the left, in the commit on the right,
// each by the path it had then.  False for a blank line.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEAnnotate::ShowCommit(Ptr<CIDEEditorTab> pTab, size uiLine)
{
	SGitBlameCommit*	psCommit;
	CGitRepository*		pcRepository;
	CChars				szFile;
	CChars				szPreviousFile;
	CChars				szRevision;
	CChars				szPrevious;
	CFileUtil			cFileUtil;
	bool				bResult;

	psCommit = FindLineCommit(pTab, uiLine);
	pcRepository = mpcContent->GetGitStatus()->GetGit()->FindRepository(pTab->GetFileName());
	if ((psCommit == NULL) || (pcRepository == NULL))
	{
		return false;
	}

	//The repository's folder and git's paths have '/'s; the diff is given the files named as an editor's file is.
	szFile.Init(pcRepository->GetRoot());
	szFile.Append('/');
	szFile.Append(psCommit->szPath);
	cFileUtil.FixSeparators(&szFile);
	szRevision.Init(psCommit->szHash.Text(), 0, IDE_ANNOTATE_HASH);
	szPreviousFile.Init(pcRepository->GetRoot());
	szPreviousFile.Append('/');
	szPreviousFile.Append(psCommit->szPreviousPath);
	cFileUtil.FixSeparators(&szPreviousFile);
	szPrevious.Init();
	if (!psCommit->szPrevious.Empty())
	{
		szPrevious.Append(psCommit->szPrevious.Text(), IDE_ANNOTATE_HASH);
	}
	bResult = mpcContent->GetDiffs()->OpenCommitDiff(szPreviousFile.Text(), szPrevious.Text(), szFile.Text(), szRevision.Text());
	szPrevious.Kill();
	szPreviousFile.Kill();
	szRevision.Kill();
	szFile.Kill();
	return bResult;
}
