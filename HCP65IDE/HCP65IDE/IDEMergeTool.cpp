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
#include "BaseLib/Timer.h"
#include "BaseLib/TextFile.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "WindowLib/ToolTips.h"
#include "IDEContent.h"
#include "IDEGit.h"
#include "IDEMergeTool.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeTool::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mcFile.Init(NULL);
	mszFileName.Init();
	muiProject = WORKSPACE_NO_PROJECT;
	miColourAt = 0;
	muiColouring = 0;
	mbColouring = false;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeTool::Class(void)
{
	CIDEFeature::Class();
	U_Unknown(CGitConflictFile, mcFile);
	U_String(mszFileName);
	M_Pointer(mpOwner);
	M_Pointer(mpDialog);
	M_Pointer(mpView);
	M_Pointer(mpQuestion);
	M_Pointer(mpAcceptLeft);
	M_Pointer(mpAcceptRight);
	U_Size(muiProject);
	U_Int64(miColourAt);
	U_Size(muiColouring);
	U_Bool(mbColouring);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeTool::Free(void)
{
	mszFileName.Kill();
	mcFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Shows the tool for a file in conflict, over pOwner, until it is closed,
// and returns what it was closed with.  The file is written only by Apply
// Changes; marking it resolved, or taking a side whole, is the caller's
// (GetFile says which side is which).  A file it doesn't merge (one that
// isn't text, a link, one the two sides renamed apart) isn't shown, and
// pszRefusal says why.  Shown from a posted call, as any dialog is.
//
//////////////////////////////////////////////////////////////////////////
EIDEMergeOutcome CIDEMergeTool::Merge(CGitRepository* pcRepository, const char* szFullPath, Ptr<CWindow> pOwner, CChars* pszRefusal)
{
	EIDEMergeOutcome	eOutcome;

	if (mpDialog.IsNotNull())
	{
		return IMO_Cancelled;
	}
	mcFile.Kill();
	mcFile.Init(pcRepository);
	mszFileName.Set(szFullPath);
	if (!mcFile.Read(szFullPath) || (mcFile.GetKind() != GCK_Text))
	{
		AppendRefusal(pszRefusal);
		return IMO_Refused;
	}

	muiProject = mpcContent->GetCodeModel()->FindProjectOfFile(szFullPath);
	mpOwner = pOwner;
	MakeDialog(pOwner);
	ShowTexts();
	eOutcome = IMO_Cancelled;
	do
	{
		mpDialog->Show(IDE_MERGE_TOOL_WIDTH, IDE_MERGE_TOOL_HEIGHT);
		if (StringCompare(mpDialog->GetClicked(), "OK") == 0)
		{
			eOutcome = IMO_Applied;
		}
		else if (StringCompare(mpDialog->GetClicked(), "Accept Left") == 0)
		{
			eOutcome = IMO_AcceptedLeft;
		}
		else if (StringCompare(mpDialog->GetClicked(), "Accept Right") == 0)
		{
			eOutcome = IMO_AcceptedRight;
		}
		else
		{
			eOutcome = IMO_Cancelled;
		}
	}
	while (!Closed(eOutcome));

	mpcContent->GetEditedFiles()->ForgetPreviewAsker(this);
	mpView->GetChangeEvent()->Remove(this);
	mpAcceptLeft->GetClickEvent()->Remove(this);
	mpAcceptRight->GetClickEvent()->Remove(this);
	mpAcceptLeft = NULL;
	mpAcceptRight = NULL;
	mpView = NULL;
	mpDialog->GetWindow()->SetToolTips(NULL);
	mpDialog = NULL;
	mpOwner = NULL;
	miColourAt = 0;
	mbColouring = false;
	return eOutcome;
}


//////////////////////////////////////////////////////////////////////////
//
// Why the file read isn't shown.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeTool::AppendRefusal(CChars* pszRefusal)
{
	if (!mcFile.IsRead())
	{
		pszRefusal->Append("The file isn't in conflict any more.");
	}
	else if (mcFile.GetKind() == GCK_NotText)
	{
		pszRefusal->Append("The file isn't text, so it can't be merged here.\nAccept Yours or Accept Theirs takes one version of it whole.");
	}
	else if (mcFile.GetKind() == GCK_Link)
	{
		pszRefusal->Append("The file is a symbolic link, so it can't be merged here.\nAccept Yours or Accept Theirs takes one version of it whole.");
	}
	else
	{
		pszRefusal->Append("The two sides renamed the file differently, so there is no one file to merge.\nAccept Yours or Accept Theirs for each of its names.");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The window: the merge view over Accept Left and Accept Right, with
// Apply Changes and Cancel as the dialog's own buttons.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeTool::MakeDialog(Ptr<CWindow> pOwner)
{
	Ptr<CWindow>		pWindow;
	Ptr<CGridContainer>	pButtons;
	CChars				szTitle;

	szTitle.Init("Merge Revisions for ");
	szTitle.Append(mcFile.GetConflict()->szPath);
	OTMallocHeld<CDialog>(mpDialog, pOwner, mpcContent->GetDialogLook(), szTitle.Text());
	szTitle.Kill();
	pWindow = mpDialog->GetWindow();
	//A dialog's window shows no tool tips unless it is given them: the toolbar's, the marks' and the buttons' here.
	pWindow->SetToolTips(OTMalloc<CToolTips>(pWindow, mpcContent->GetTheme()));

	OTMallocHeld<CMergeView>(mpView, pWindow, mpcContent->GetTheme(), mpcContent->GetFontColours()->GetFont(mpcContent->GetTheme()->GetColour(TC_Icon)), mpcContent->GetCodeFamily());
	mpView->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpView->GetChangeEvent()->Add(this, &CIDEMergeTool::ViewChanged);

	mpAcceptLeft = mpDialog->CreateButton("Accept Left");
	mpAcceptLeft->SetToolTip("Takes the whole of the left version, and none of the right.");
	mpAcceptLeft->GetClickEvent()->Add(this, &CIDEMergeTool::AcceptLeft);
	mpAcceptRight = mpDialog->CreateButton("Accept Right");
	mpAcceptRight->SetToolTip("Takes the whole of the right version, and none of the left.");
	mpAcceptRight->GetClickEvent()->Add(this, &CIDEMergeTool::AcceptRight);
	pButtons = mpDialog->CreateButtonRow(IDE_MERGE_TOOL_GAP, mpAcceptLeft, mpAcceptRight);

	mpDialog->SetBody(mpDialog->CreateAboveButtons(mpView, pButtons, IDE_MERGE_TOOL_GAP), mpView->GetResultArea());
	mpDialog->SetOKCaption("Apply Changes");
	mpDialog->SetResizable(IDE_MERGE_TOOL_WIDTH / 2, IDE_MERGE_TOOL_MINIMUM);
	mpDialog->SetTicker(this, &CIDEMergeTool::DialogTick);
}


//////////////////////////////////////////////////////////////////////////
//
// The three versions shown, each pane under what it is, and coloured as
// an editor of the file is.  A version the file wasn't in is empty: the one
// before either, for a file both sides added, or a side that deleted it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeTool::ShowTexts(void)
{
	CChars		szLeft;
	CChars		szRight;
	CChars*		pszBase;
	CChars*		pszLeft;
	CChars*		pszRight;

	szLeft.Init();
	szRight.Init();
	AppendTitle(mcFile.GetLeft(), &szLeft);
	AppendTitle(mcFile.GetRight(), &szRight);
	pszBase = mcFile.GetBase();
	pszLeft = &mcFile.GetLeft()->szText;
	pszRight = &mcFile.GetRight()->szText;
	mpView->ShowTexts(szLeft.Text(), pszLeft->Text(), pszLeft->Length(), "Result", pszBase->Text(), pszBase->Length(), szRight.Text(), pszRight->Text(), pszRight->Length());
	szRight.Kill();
	szLeft.Kill();

	mpcContent->GetDiffs()->HighlightText(mpView->GetEditor(TMP_Left)->GetTextArea(), muiProject, mszFileName.Text(), pszLeft->Text());
	mpcContent->GetDiffs()->HighlightText(mpView->GetEditor(TMP_Right)->GetTextArea(), muiProject, mszFileName.Text(), pszRight->Text());
	mpcContent->GetDiffs()->HighlightText(mpView->GetResultArea(), muiProject, mszFileName.Text(), pszBase->Text());
	miColourAt = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// A pane's title, by what its version is: the branch checked out or
// merged, the commit a rebase is moving ("Rebasing", as IntelliJ IDEA's)
// and what it is being moved onto, the commit picked, the files before the
// commit reverted, or the changes that were stashed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeTool::AppendTitle(SGitConflictVersion* psVersion, CChars* pszDest)
{
	switch (psVersion->eSource)
	{
		case GCO_Rebased:
			pszDest->Append("Rebasing ");
			AppendCommit(psVersion, pszDest);
			if (!psVersion->szBranch.Empty())
			{
				pszDest->Append(" from ")->Append(psVersion->szBranch);
			}
			break;
		case GCO_RebasedOnto:
			pszDest->Append("Already rebased commits");
			if (!psVersion->szBranch.Empty())
			{
				pszDest->Append(" and commits from ")->Append(psVersion->szBranch);
			}
			break;
		case GCO_Picked:
			pszDest->Append("Cherry-picking ");
			AppendCommit(psVersion, pszDest);
			break;
		case GCO_Reverted:
			pszDest->Append("Before ");
			AppendCommit(psVersion, pszDest);
			break;
		case GCO_Stashed:
			pszDest->Append(psVersion->szHash.Empty() ? "Stashed changes" : "Local changes");
			break;
		default:
			if (!psVersion->szBranch.Empty())
			{
				pszDest->Append(psVersion->szBranch);
			}
			else
			{
				AppendCommit(psVersion, pszDest);
			}
			break;
	}
	if (!psVersion->bExists)
	{
		pszDest->Append(" (deleted)");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A commit as the log shows it: the start of its hash, and its summary
// if that is known.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeTool::AppendCommit(SGitConflictVersion* psVersion, CChars* pszDest)
{
	pszDest->Append(psVersion->szHash.Text(), (psVersion->szHash.Length() < IDE_GIT_SHORT_HASH) ? psVersion->szHash.Length() : IDE_GIT_SHORT_HASH);
	if (!psVersion->szSubject.Empty())
	{
		pszDest->Append(' ')->Append(psVersion->szSubject);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The window was closed with eOutcome: whether that stands.  It is asked
// about first only when something would be lost: Apply Changes with changes
// not resolved, and a side taken whole or Cancel after work in the result.
// Apply Changes writes the file.  False shows the window again as it was.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeTool::Closed(EIDEMergeOutcome eOutcome)
{
	CChars	szMessage;
	lsize	uiWaiting;
	bool	bClosed;

	if (eOutcome == IMO_Applied)
	{
		uiWaiting = mpView->NumUnresolved();
		if (uiWaiting > 0)
		{
			szMessage.Init();
			szMessage.Append((uint64)uiWaiting)->Append((uiWaiting == 1) ? " change hasn't" : " changes haven't")->Append(" been taken or ignored.\nThe result is written as it is, and the file marked resolved.");
			bClosed = Ask("Apply Changes", szMessage.Text(), "Apply Changes");
			szMessage.Kill();
			if (!bClosed)
			{
				return false;
			}
		}
		if (!WriteResult())
		{
			Ask("Apply Changes", "The file couldn't be written.", "OK");
			return false;
		}
		return true;
	}
	if (!mpView->IsTouched())
	{
		return true;
	}
	if (eOutcome == IMO_Cancelled)
	{
		return Ask("Cancel Merge", "What you have done in the result is lost, and the file stays in conflict.", "Discard");
	}
	return Ask((eOutcome == IMO_AcceptedLeft) ? "Accept Left" : "Accept Right", "What you have done in the result is lost: the file becomes that version, whole.", (eOutcome == IMO_AcceptedLeft) ? "Accept Left" : "Accept Right");
}


//////////////////////////////////////////////////////////////////////////
//
// A question over the tool's window, which is closed while it is asked:
// true for its button.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeTool::Ask(const char* szTitle, const char* szMessage, const char* szButton)
{
	bool	bAnswer;

	OTMallocHeld<CMessageDialog>(mpQuestion, mpOwner, mpcContent->GetDialogLook(), szTitle, szMessage);
	mpQuestion->GetDialog()->SetOKCaption(szButton);
	bAnswer = mpQuestion->Show();
	mpQuestion = NULL;
	return bAnswer;
}


//////////////////////////////////////////////////////////////////////////
//
// The result is written to the file as an editor tab saves it, the write
// known to be the IDE's own, and a tab of the file reads it again.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeTool::WriteResult(void)
{
	Ptr<CIDEEditorTab>	pTab;
	CTextFile			cFile;
	CChars				szText;
	const char*			szResult;
	bool				bWritten;

	szResult = mpView->GetResultArea()->GetText();
	szText.Init();
	AppendIDESavedText(&szText, szResult, UsesIDECarriageReturns(szResult));
	cFile.Init(szText.Text());
	bWritten = cFile.Write(mszFileName.Text());
	cFile.Kill();
	szText.Kill();
	if (bWritten)
	{
		mpcContent->GetExternalChanges()->FileWritten(mszFileName.Text());
		pTab = mpcContent->GetDocuments()->FindTab(mszFileName.Text());
		if (pTab.IsNotNull())
		{
			mpcContent->GetDocuments()->ReloadFromDisk(pTab, true);
		}
	}
	return bWritten;
}


//////////////////////////////////////////////////////////////////////////
//
// Something was done in the view: the result is coloured again once it
// has been left alone a moment.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeTool::ViewChanged(void)
{
	if (mpDialog.IsNotNull())
	{
		miColourAt = GetDebugTickCount() + IDE_MERGE_TOOL_COLOUR_WAIT;
		mpDialog->GetWindow()->RequestTick(IDE_MERGE_TOOL_COLOUR_WAIT);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The window's tick: the result, left alone since its last edit, is
// given to the edits thread to be coloured, and what the thread made is
// asked for until it comes, as the main window's ticks ask while no dialog
// is shown.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeTool::DialogTick(void)
{
	int64	iNow;

	if (mpDialog.IsNull())
	{
		return;
	}
	iNow = GetDebugTickCount();
	if ((miColourAt != 0) && (iNow >= miColourAt))
	{
		miColourAt = 0;
		if ((muiProject != WORKSPACE_NO_PROJECT) && (FindSourceFileKind(mszFileName.Text()) != SFK_Other))
		{
			muiColouring = mpView->GetResultArea()->GetUndoId();
			mbColouring = true;
			mpcContent->GetEditedFiles()->HighlightPreview(this, mszFileName.Text(), mpView->GetResultArea()->GetText());
		}
	}
	if (mbColouring)
	{
		mpcContent->GetEditedFiles()->UpdateEditedTabs(iNow);
		if (mbColouring)
		{
			mpDialog->GetWindow()->RequestTick(20);
		}
	}
	else if (miColourAt != 0)
	{
		mpDialog->GetWindow()->RequestTick((uint32)(miColourAt - iNow));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The edits thread coloured the result: it is shown, unless the result
// has been edited since it was given.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeTool::PreviewHighlighted(const char* szFileName, CArrayHighlights* pacHighlights)
{
	mbColouring = false;
	if (mpDialog.IsNotNull() && (StringCompare(szFileName, mszFileName.Text()) == 0) && (mpView->GetResultArea()->GetUndoId() == muiColouring))
	{
		ApplyIDEHighlights(mpView->GetResultArea(), pacHighlights, &mpcContent->GetTodo());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A step of a check's script, done in the tool while it is shown, as a
// click in it would be: take:<change>:<left|right>, ignore: and using:
// (resolve using a side) the same, applyleft, applyright, applyall, simple,
// next, previous, undo, redo, type:<row>:<text>, typed at the start of a
// row of the result (rows from 0), caret:<left|result|right>:<row>
// (ScriptCaret), acceptleft, acceptright, ignoreleft and ignoreright (the
// keys for the change at the caret, ScriptCaretKey) and
// tip:<left|right>:<mark> (ScriptToolTip).  False if it isn't one, or did
// nothing.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeTool::ScriptStep(const char* szStep)
{
	lsize			uiChange;
	ETextMergeSide	eSide;
	Ptr<CTextArea>	pResult;
	const char*		szText;
	size			uiRow;
	size			i;

	if (mpDialog.IsNull())
	{
		return false;
	}
	if (strncmp(szStep, "take:", 5) == 0)
	{
		return ParseScriptChange(&szStep[5], &uiChange, &eSide) && mpView->TakeChange(uiChange, eSide);
	}
	if (strncmp(szStep, "ignore:", 7) == 0)
	{
		return ParseScriptChange(&szStep[7], &uiChange, &eSide) && mpView->IgnoreChange(uiChange, eSide);
	}
	if (strncmp(szStep, "using:", 6) == 0)
	{
		return ParseScriptChange(&szStep[6], &uiChange, &eSide) && mpView->ResolveChangeUsing(uiChange, eSide);
	}
	if (StringCompare(szStep, "applyleft") == 0)
	{
		return mpView->ApplyNonConflicting(true, false) > 0;
	}
	if (StringCompare(szStep, "applyright") == 0)
	{
		return mpView->ApplyNonConflicting(false, true) > 0;
	}
	if (StringCompare(szStep, "applyall") == 0)
	{
		return mpView->ApplyNonConflicting(true, true) > 0;
	}
	if (StringCompare(szStep, "simple") == 0)
	{
		return mpView->ResolveSimpleConflicts() > 0;
	}
	if (StringCompare(szStep, "next") == 0)
	{
		return mpView->NextDifference();
	}
	if (StringCompare(szStep, "previous") == 0)
	{
		return mpView->PreviousDifference();
	}
	if (strncmp(szStep, "caret:", 6) == 0)
	{
		return ScriptCaret(&szStep[6]);
	}
	if (StringCompare(szStep, "acceptleft") == 0)
	{
		return ScriptCaretKey(CIC_AcceptLeftChange);
	}
	if (StringCompare(szStep, "acceptright") == 0)
	{
		return ScriptCaretKey(CIC_AcceptRightChange);
	}
	if (StringCompare(szStep, "ignoreleft") == 0)
	{
		return ScriptCaretKey(CIC_IgnoreLeftChange);
	}
	if (StringCompare(szStep, "ignoreright") == 0)
	{
		return ScriptCaretKey(CIC_IgnoreRightChange);
	}
	if (strncmp(szStep, "tip:", 4) == 0)
	{
		return ScriptToolTip(&szStep[4]);
	}
	pResult = mpView->GetResultArea();
	if (StringCompare(szStep, "undo") == 0)
	{
		return pResult->Undo();
	}
	if (StringCompare(szStep, "redo") == 0)
	{
		return pResult->Redo();
	}
	if (strncmp(szStep, "type:", 5) == 0)
	{
		uiRow = (size)atoi(&szStep[5]);
		szText = strchr(&szStep[5], ':');
		if ((szText == NULL) || (uiRow >= pResult->GetDocument()->NumLines()))
		{
			return false;
		}
		pResult->GetEditing()->SetCaretPosition(pResult->GetLineStart(uiRow));
		for (i = 1; szText[i] != '\0'; i++)
		{
			pResult->GetEditing()->Printable(szText[i], true);
		}
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// "<left|result|right>:<row>" of a script's caret step: that pane's text
// gets the focus and its caret goes to the start of the row (rows from 0),
// so the keys that take and ignore are for the change there.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeTool::ScriptCaret(const char* szStep)
{
	Ptr<CTextArea>	pText;
	const char*		szRow;
	size			uiRow;

	szRow = strchr(szStep, ':');
	if (szRow == NULL)
	{
		return false;
	}
	pText = mpView->GetEditor(StringStartsWith(szStep, "left") ? TMP_Left : (StringStartsWith(szStep, "right") ? TMP_Right : TMP_Result))->GetTextArea();
	uiRow = (size)atoi(&szRow[1]);
	if (uiRow >= pText->NumLines())
	{
		return false;
	}
	mpDialog->GetWindow()->GetFocus()->SetFocus(pText);
	pText->SetCaretPosition(pText->GetLineStart(uiRow));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A key for the change at the caret, as the window is given it once its
// keys are read: the command goes to whatever has the focus in the tool's
// window, and from there up to the view.  True if it did something, which
// is a new state of the result's history.  A script's keys in a dialog
// ("Control+Alt+R") aren't read as the keyboard's are, so the step gives
// the command they give.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeTool::ScriptCaretKey(EComponentInputCommand eCommand)
{
	size	uiUndoId;

	uiUndoId = mpView->GetResultArea()->GetUndoId();
	mpDialog->GetWindow()->InputCommand(eCommand, true);
	return mpView->GetResultArea()->GetUndoId() != uiUndoId;
}


//////////////////////////////////////////////////////////////////////////
//
// "<left|right>:<mark>" of a script's tip step: the pointer is put on
// that mark of the side's divider (marks from 0 down the divider, each
// waiting change's cross then its chevron) as if it had rested there, so
// the window shows the mark's tool tip, which Print then prints.  False if
// there is no such mark or no tip showed.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeTool::ScriptToolTip(const char* szStep)
{
	Ptr<CWindow>			pWindow;
	Ptr<CDiffDividerDraw>	pDraw;
	SDiffDividerMark*		psMark;
	SInt32Vec2				sPosition;
	const char*				szMark;
	size					uiSide;
	size					uiMark;

	szMark = strchr(szStep, ':');
	if (szMark == NULL)
	{
		return false;
	}
	uiSide = StringStartsWith(szStep, "left") ? TMS_Left : TMS_Right;
	uiMark = (size)atoi(&szMark[1]);
	pWindow = mpDialog->GetWindow();
	pWindow->Layout();
	pDraw = mpView->GetPanes()->GetDividerDraw(uiSide);
	if (uiMark >= pDraw->NumMarks())
	{
		return false;
	}
	psMark = pDraw->GetMark(uiMark);
	sPosition = mpView->GetPanes()->GetDivider(uiSide)->GetPosition();
	pWindow->PointerMoved(sPosition.x + (int32)psMark->fX, sPosition.y + (int32)psMark->fY);
	return pWindow->GetToolTips()->ShowIfDue(GetDebugTickCount() + pWindow->GetToolTips()->GetDelay() + 1);
}


//////////////////////////////////////////////////////////////////////////
//
// "<change>:<left|right>" of a script's step.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEMergeTool::ParseScriptChange(const char* szStep, lsize* puiChange, ETextMergeSide* peSide)
{
	const char*	szSide;

	szSide = strchr(szStep, ':');
	if (szSide == NULL)
	{
		return false;
	}
	*puiChange = (lsize)atoi(szStep);
	*peSide = (StringCompare(&szSide[1], "left") == 0) ? TMS_Left : TMS_Right;
	return *puiChange < mpView->GetMerge()->NumChanges();
}


//////////////////////////////////////////////////////////////////////////
//
// For checks: the window's title, each pane's, the changes as the merge
// prints them, what is left to resolve and whether anything has been
// done, a line each; and the tool tip, if the window is showing one.
//
//////////////////////////////////////////////////////////////////////////
void CIDEMergeTool::Print(CChars* pszDest)
{
	CChars		szChanges;
	CArrayChars	aszLines;
	size		i;

	if (mpDialog.IsNull())
	{
		pszDest->Append("not shown\n");
		return;
	}
	pszDest->Append(mpDialog->GetWindow()->GetWindowTitle())->Append('\n');
	pszDest->Append("[")->Append(mpView->GetPanes()->GetTitle(0)->GetText())->Append("] [")->Append(mpView->GetPanes()->GetTitle(1)->GetText())->Append("] [")->Append(mpView->GetPanes()->GetTitle(2)->GetText())->Append("]\n");
	szChanges.Init();
	mpView->GetMerge()->Print(&szChanges);
	aszLines.Init();
	aszLines.Split(szChanges.Text(), '\n');
	for (i = 0; i < aszLines.NumElements(); i++)
	{
		if (!aszLines.Get(i)->Empty())
		{
			pszDest->Append("  ")->Append(aszLines.GetText(i))->Append('\n');
		}
	}
	aszLines.Kill();
	szChanges.Kill();
	pszDest->Append(mpView->GetCountLabel()->GetText())->Append(mpView->IsTouched() ? ", touched" : ", untouched")->Append('\n');
	if (mpDialog->GetWindow()->GetToolTips()->IsShown())
	{
		pszDest->Append("Tip: ")->Append(mpDialog->GetWindow()->GetToolTips()->GetText())->Append('\n');
	}
}


void CIDEMergeTool::AcceptLeft(CButton*) { mpDialog->Close("Accept Left"); }
void CIDEMergeTool::AcceptRight(CButton*) { mpDialog->Close("Accept Right"); }
CGitConflictFile* CIDEMergeTool::GetFile(void) { return &mcFile; }
bool CIDEMergeTool::IsColouring(void) const { return mbColouring || (miColourAt != 0); }
Ptr<CDialog> CIDEMergeTool::GetDialog(void) const { return mpDialog; }
Ptr<CMergeView> CIDEMergeTool::GetView(void) const { return mpView; }

