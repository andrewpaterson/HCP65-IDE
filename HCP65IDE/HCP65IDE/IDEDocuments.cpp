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
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/PointerFunctions.h"
#include "BaseLib/Logger.h"
#include "BaseLib/Timer.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/TextFile.h"
#include "StandardLib/SimpleTextDiff.h"
#include "StandardLib/TextDiffProducer.h"
#include "StandardLib/Objects.h"
#include "StandardLib/ObjectReader.h"
#include "StandardLib/ObjectWriter.h"
#include "SupportLib/ImageColour.h"
#include "SupportLib/ImageColourConverter.h"
#include "SupportLib/TrueTypeFont.h"
#include "SupportLib/TrueTypeFontFactory.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/FillContainer.h"
#include "WindowLib/ScrollPane.h"
#include "WindowLib/Label.h"
#include "WindowLib/JewelTheme.h"
#include "WindowLib/JewelImageGenerator.h"
#include "IDEGit.h"
#include "StandardLib/ClassDefines.h"
#include "IDEContent.h"
#include "IDEDocuments.h"


//Milliseconds between looks at the edits thread while it is busy.
#define IDE_FIND_FILE_MAXIMUM			(8 MB)	//Bigger files aren't searched.
#define IDE_FIND_BINARY_CHECK			4096	//A file with a zero in its first bytes isn't text, and isn't searched.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEDocuments::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	maTabs.Init();
	mpActive = NULL;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEDocuments::Class(void)
{
	CIDEFeature::Class();
	M_Embedded(maTabs);
	M_Pointer(mpActive);
}


//////////////////////////////////////////////////////////////////////////
//
// The anchors are taken off the editors when their files close
// (RemoveTab); any left are only freed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDocuments::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
// Shows szFileName as a document of its own, active: the one it is
// already in if it is open.  A file of the solution's project uiProject
// is highlighted as that project builds it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDocuments::OpenFile(const char* szFileName, size uiProject)
{
	Ptr<CIDEEditorTab>	pTab;
	SIDENavigationPlace	sFrom;
	bool				bRecord;

	//A jump: where it leaves goes on Back (CIDENavigationHistory).
	bRecord = mpcContent->GetNavigationHistory()->BeginJump(&sFrom);
	pTab = OpenFileTab(szFileName, uiProject, true);
	if (pTab.IsNull())
	{
		mpcContent->GetNavigationHistory()->EndJump(&sFrom, false);
		return false;
	}
	mpcContent->GetDock()->Activate(pTab->GetDockPane());
	SetActiveTab(pTab);
	mpcContent->GetDiffs()->SetActiveDiff(NULL);
	mpcContent->GetGitStatus()->ShowBranch();
	mpcContent->GetNavigationHistory()->EndJump(&sFrom, bRecord);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The editor of szFileName, opened in the project the code model has it
// in if it isn't open (before, eight callers worked the project
// out, and seven asked FindTab first, which OpenFileTab does).
//
//////////////////////////////////////////////////////////////////////////
Ptr<CIDEEditorTab> CIDEDocuments::OpenFileTab(const char* szFileName, bool bShow)
{
	Ptr<CIDEEditorTab>	pTab;

	pTab = FindTab(szFileName);
	if (pTab.IsNotNull())
	{
		return pTab;
	}
	return OpenFileTab(szFileName, mpcContent->GetCodeModel()->FindProjectOfFile(szFileName), bShow);
}


//////////////////////////////////////////////////////////////////////////
//
// The index of szFileName in paszFiles, added with its editor opened
// (not shown) if it isn't open.  MAX_SIZE if it can't be opened.  A
// refactoring's files are kept so (Rename and Rename
// File had their own copies).
//
//////////////////////////////////////////////////////////////////////////
size CIDEDocuments::FindEditedFile(CArrayChars* paszFiles, const char* szFileName)
{
	size				uiFile;
	Ptr<CIDEEditorTab>	pTab;

	for (uiFile = 0; uiFile < paszFiles->NumElements(); uiFile++)
	{
		if (StringCompare(paszFiles->GetText(uiFile), szFileName) == 0)
		{
			return uiFile;
		}
	}
	pTab = OpenFileTab(szFileName, false);
	if (pTab.IsNull())
	{
		return MAX_SIZE;
	}
	paszFiles->Add(szFileName);
	return uiFile;
}


//////////////////////////////////////////////////////////////////////////
//
// The editor of szFileName, read into a document pane if it isn't open.
// Without bShow the pane isn't put anywhere, for a layout being read to
// place.  NULL if the file can't be read.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CIDEEditorTab> CIDEDocuments::OpenFileTab(const char* szFileName, size uiProject, bool bShow)
{
	CTextFile			cFile;
	CFileUtil			cFileUtil;
	CChars				szName;
	CChars				szID;
	Ptr<CIDEEditorTab>	pTab;
	Ptr<CDockPane>		pPane;

	pTab = FindTab(szFileName);
	if (pTab.IsNotNull())
	{
		return pTab;
	}

	cFile.Init();
	if (!cFile.Read(szFileName))
	{
		cFile.Kill();
		gcLogger.Error2(__METHOD__, " Could not read [", szFileName, "].", NULL);
		return NULL;
	}
	pTab = OTMalloc<CIDEEditorTab>(mpcContent->GetWindow(), mpcContent->GetTheme(), mpcContent->GetFontColours()->GetFont(mpcContent->GetTheme()->GetColour(TC_Icon)), mpcContent->GetCodeFamily(), mpcContent->GetTheme()->GetColour(TC_Text), szFileName, uiProject, cFile.Text());
	cFile.Kill();
	pTab->GetSyntaxBehindEvent()->Add(&mpcContent->GetEditedFiles(), &CIDEEditedFiles::UpdateEditedSyntaxNow);
	maTabs.Add(pTab);
	mpcContent->GetExternalChanges()->HeldFilesChanged(false);
	mpcContent->GetMarkdownPreviews()->TabOpened(pTab);
	RequestHighlight(pTab);
	if (mpcContent->GetBuilding()->GetListings()->NumListings() > 0)
	{
		pTab->SetListings(mpcContent->GetBuilding()->GetListings());
	}

	szName.Init();
	cFileUtil.GetFileName(&szName, (char*)szFileName);
	szID.Init(IDE_DOCUMENT_PREFIX);
	szID.Append(szFileName);
	pPane = mpcContent->GetDock()->AddPane(szID.Text(), szName.Text(), mpcContent->GetFileTypeIcon(FindSourceFileKind(szFileName)), pTab->GetHolder(), DPK_Document, NULL, bShow);
	szID.Kill();
	szName.Kill();
	pTab->SetDockPane(pPane);

	//Activating the document, or clicking its tab, gives its editor the keys with its caret where it was.
	pPane->SetFocusTarget(pTab->GetEditor());

	//The right button: Rename and Refactor.
	pTab->GetEditor()->SetContextMenu(mpcContent->GetEditorMenu());
	pTab->GetCodeEditor()->SetGutterContextMenu(mpcContent->GetBookmarks()->GetGutterMenu());
	pTab->GetCodeEditor()->GetChangeBarClickEvent()->Add(&mpcContent->GetGitStatus(), &CIDEGitStatus::ChangeBarClicked);
	pTab->GetCodeEditor()->GetGlyphClickEvent()->Add(&mpcContent->GetBreakpoints(), &CIDEBreakpoints::GlyphClicked);
	pTab->GetEditor()->GetUndoEvent()->Add(&mpcContent->GetEdit(), &CIDEEdit::EditorUndoChanged);
	pTab->GetEditor()->GetUndoEvent()->Add(&mpcContent->GetBreakpoints(), &CIDEBreakpoints::EditorUndoChanged);
	pTab->GetEditor()->GetUndoEvent()->Add(&mpcContent->GetInspectionResults(), &CIDEInspectionResults::EditorUndoChanged);
	pTab->GetEditor()->SetUndoPresser(&mpcContent->GetEdit());

	//Control+click on a name goes where Go to Source would from it, as IntelliJ's.
	pTab->GetEditor()->SetLinkEvent(true);
	pTab->GetEditor()->GetLinkEvent()->Add(&mpcContent->GetNavigator(), &CIDENavigator::LinkPressed);
	pTab->GetCodeEditor()->GetIconClickEvent()->Add(&mpcContent->GetBookmarks(), &CIDEBookmarks::IconClicked);
	pTab->GetCodeEditor()->GetIconClickEvent()->Add(&mpcContent->GetMarks(), &CIDEMarks::IconClicked);
	pTab->GetCodeEditor()->GetAnnotationClickEvent()->Add(&mpcContent->GetAnnotate(), &CIDEAnnotate::AnnotationClicked);
	pTab->GetEditor()->AddInputAction(CIC_ClearSelection, &mpcContent->GetMarks(), &CIDEMarks::EscapeAction);
	pTab->GetEditor()->AddInputAction(CIC_ClearSelection, mpcContent, &CIDEContent::QuickInfoEscapeAction);
	//Page Up and Down, and Control with Up and Down, scroll Quick Documentation while it shows more than fits: its
	//actions go before the editor's own, which don't get what they take.
	pTab->GetEditor()->AddInputAction(CIC_PageUp, &mpcContent->GetQuickDocumentation(), &CIDEQuickDocumentation::ScrollAction)->SetGoesFirst(true);
	pTab->GetEditor()->AddInputAction(CIC_PageDown, &mpcContent->GetQuickDocumentation(), &CIDEQuickDocumentation::ScrollAction)->SetGoesFirst(true);
	pTab->GetEditor()->AddInputAction(CIC_LineUp, &mpcContent->GetQuickDocumentation(), &CIDEQuickDocumentation::ScrollAction)->SetGoesFirst(true);
	pTab->GetEditor()->AddInputAction(CIC_LineDown, &mpcContent->GetQuickDocumentation(), &CIDEQuickDocumentation::ScrollAction)->SetGoesFirst(true);
	mpcContent->GetCompletion()->AddEditorActions(pTab->GetEditor());
	mpcContent->GetBreakpoints()->ShowGutter(pTab);
	mpcContent->GetBookmarks()->ShowBookmarks(pTab);
	mpcContent->GetGitStatus()->ReadGitBase(pTab);
	mpcContent->GetGitStatus()->UpdateChangeBars(pTab);
	pPane->SetTabFont(GetGitStateFont(mpcContent->GetFontColours(), pTab->GetGitState()));
	mpcContent->GetDocumentAnchors()->Add(pTab);
	return pTab;
}


//////////////////////////////////////////////////////////////////////////
//
// Closes szFileName's document.  False if it isn't open.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDocuments::CloseFile(const char* szFileName)
{
	Ptr<CIDEEditorTab>	pTab;

	pTab = FindTab(szFileName);
	if (pTab.IsNull())
	{
		return false;
	}
	return mpcContent->GetDock()->Close(pTab->GetDockPane());
}


//////////////////////////////////////////////////////////////////////////
//
// Every open file's and diff's document is closed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDocuments::CloseAllFiles(void)
{
	size	i;

	//Closing the document lets its file go (PaneClosed); one with changes is asked about first (PaneClosing).
	for (i = maTabs.NumElements(); i > 0; i--)
	{
		if (i <= maTabs.NumElements())
		{
			mpcContent->GetDock()->Close(maTabs.Get(i - 1)->GetDockPane());
		}
	}
	mpcContent->GetDiffs()->CloseAllDiffs();
}


//////////////////////////////////////////////////////////////////////////
//
// Writes the tab's text to its file if it has changed since it was opened
// or saved, then reads its repository's status again.  False if it
// couldn't be written.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDocuments::SaveFile(Ptr<CIDEEditorTab> pTab)
{
	if (!pTab->IsModified())
	{
		return true;
	}
	if (!pTab->SaveFile())
	{
		return gcLogger.Error2(__METHOD__, " Could not save [", pTab->GetFileName(), "].", NULL);
	}
	mpcContent->GetExternalChanges()->FileWritten(pTab->GetFileName());
	mpcContent->GetGitStatus()->GitFileSaved(pTab->GetFileName());
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The tab shows its file as it is on the disk, if that is different and
// the tab has no edits of its own, or bOverEdits (one deleted on the disk
// and put back is read again too).  Read again it is one edit, so the places kept in
// it keep their lines (ReloadTab) and its repository's status is read
// again.  The Claude tab's reload and files changed outside the IDE are
// read again with it.
//
//////////////////////////////////////////////////////////////////////////
EIDEDiskReload CIDEDocuments::ReloadFromDisk(Ptr<CIDEEditorTab> pTab, bool bOverEdits)
{
	CTextFile	cFile;

	cFile.Init();
	if (!cFile.Read(pTab->GetFileName()))
	{
		cFile.Kill();
		return IDR_Missing;
	}
	if (SameIDEText(cFile.Text(), pTab->GetEditor()->GetText()))
	{
		cFile.Kill();
		if (pTab->IsDeleted())
		{
			//Put back as the tab has it.
			pTab->SetDeleted(false);
		}
		return IDR_Same;
	}
	if (pTab->HasUnsavedEdits() && !bOverEdits)
	{
		cFile.Kill();
		return IDR_Edited;
	}

	mpcContent->GetDocumentAnchors()->ReloadTab(pTab, cFile.Text());
	cFile.Kill();
	mpcContent->GetGitStatus()->GitFileSaved(pTab->GetFileName());
	return IDR_Reloaded;
}


//////////////////////////////////////////////////////////////////////////
//
// Saves the selected tab's file.  True if there is none.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDocuments::SaveActiveFile(void)
{
	if (mpActive.IsNull())
	{
		return true;
	}
	return SaveFile(mpActive);
}


//////////////////////////////////////////////////////////////////////////
//
// Saves every open file that has changed.  False if any couldn't be.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDocuments::SaveAllFiles(void)
{
	size	i;
	bool	bResult;

	bResult = true;
	for (i = 0; i < maTabs.NumElements(); i++)
	{
		if (!SaveFile(maTabs.Get(i)))
		{
			bResult = false;
		}
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A tab's text coloured by what the parser found each part of it to be,
// as its file is or as it has been edited to, soon: on the code model's
// edits thread (see UpdateEditedTabs), not holding the window up.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDocuments::RequestHighlight(Ptr<CIDEEditorTab> pTab)
{
	pTab->RequestRecolour();
	mpcContent->GetWindow()->RequestTick(0);
}



//////////////////////////////////////////////////////////////////////////
//
// The tab szFileName is open in, NULL if it isn't open.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CIDEEditorTab> CIDEDocuments::FindTab(const char* szFileName)
{
	size	i;

	for (i = 0; i < maTabs.NumElements(); i++)
	{
		if (StringCompare(maTabs.Get(i)->GetFileName(), szFileName) == 0)
		{
			return maTabs.Get(i);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The file shown in a document pane, NULL if it isn't one of them.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CIDEEditorTab> CIDEDocuments::FindTab(CDockPane* pcPane)
{
	size	i;

	for (i = 0; i < maTabs.NumElements(); i++)
	{
		if (&maTabs.Get(i)->GetDockPane() == pcPane)
		{
			return maTabs.Get(i);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The tab whose editor pcEditor is, NULL if none.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CIDEEditorTab> CIDEDocuments::FindTab(CTextArea* pcEditor)
{
	size	i;

	for (i = 0; i < maTabs.NumElements(); i++)
	{
		if (&maTabs.Get(i)->GetEditor() == pcEditor)
		{
			return maTabs.Get(i);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The tab whose code editor is pcEditor, NULL if none.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CIDEEditorTab> CIDEDocuments::FindTab(CCodeEditor* pcEditor)
{
	size	i;

	for (i = 0; i < maTabs.NumElements(); i++)
	{
		if (&maTabs.Get(i)->GetCodeEditor() == pcEditor)
		{
			return maTabs.Get(i);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A file's text: as its editor has it if it is open (pcFile isn't used),
// else read into pcFile.  False if it can't be read, is too big or isn't
// text.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDocuments::GetFileText(const char* szFileName, CTextFile* pcFile, const char** pszText, size* puiLength)
{
	Ptr<CIDEEditorTab>	pTab;

	pTab = FindTab(szFileName);
	if (pTab.IsNotNull())
	{
		*pszText = pTab->GetEditor()->GetText();
		*puiLength = strlen(*pszText);
		return true;
	}
	return GetDiskFileText(szFileName, pcFile, pszText, puiLength);
}


//////////////////////////////////////////////////////////////////////////
//
// A file's text as the disk has it, read into pcFile, on any thread.
// False if it can't be read, is too big or isn't text.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDocuments::GetDiskFileText(const char* szFileName, CTextFile* pcFile, const char** pszText, size* puiLength)
{
	CFileUtil	cFileUtil;
	size		uiCheck;

	if ((cFileUtil.Size(szFileName) > IDE_FIND_FILE_MAXIMUM) || !pcFile->Read(szFileName))
	{
		return false;
	}
	*pszText = pcFile->Text();
	*puiLength = (size)pcFile->Length();
	uiCheck = (*puiLength < IDE_FIND_BINARY_CHECK) ? *puiLength : IDE_FIND_BINARY_CHECK;
	return memchr(*pszText, '\0', uiCheck) == NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A file's text appended to pszDest: as its editor has it if it is open,
// else as the disk has it, whatever its size; *puiChanges, if given, its
// editor's change count, or MAX_SIZE from the disk.  False if it can't be
// read.  A diff, a preview, the debugger's source and Undo's kept texts
// read so (there were four copies of it, without GetFileText's
// limits, which are Find's).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDocuments::ReadFileText(const char* szFileName, CChars* pszDest, size* puiChanges)
{
	Ptr<CIDEEditorTab>	pTab;
	CTextFile			cFile;
	bool				bResult;

	pTab = FindTab(szFileName);
	if (pTab.IsNotNull())
	{
		pszDest->Append(pTab->GetEditor()->GetText());
		if (puiChanges)
		{
			*puiChanges = pTab->GetEditor()->GetChangeCount();
		}
		return true;
	}
	if (puiChanges)
	{
		*puiChanges = MAX_SIZE;
	}
	cFile.Init();
	bResult = cFile.Read(szFileName);
	if (bResult)
	{
		pszDest->AppendSubString(cFile.Text(), (size)cFile.Length());
	}
	cFile.Kill();
	return bResult;
}


Ptr<CTextArea> CIDEDocuments::GetEditor(void) { return mpActive.IsNotNull() ? mpActive->GetEditor() : Ptr<CTextArea>(); }


Ptr<CScrollPane> CIDEDocuments::GetEditorPane(void) { return mpActive.IsNotNull() ? mpActive->GetPane() : Ptr<CScrollPane>(); }


//////////////////////////////////////////////////////////////////////////
//
// The tab whose file was selected last, NULL if none is (a diff is).
//
//////////////////////////////////////////////////////////////////////////
Ptr<CIDEEditorTab> CIDEDocuments::GetActiveTab(void) const { return mpActive; }


//////////////////////////////////////////////////////////////////////////
//
// The active file's editor is given the keys, as IntelliJ's has them
// after anything that goes to a file.  False if no file is active.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDocuments::FocusActiveEditor(void)
{
	if (mpActive.IsNull())
	{
		return false;
	}
	mpcContent->GetWindow()->GetFocus()->SetFocus(mpActive->GetEditor());
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The open documents' tabs.
//
//////////////////////////////////////////////////////////////////////////
size CIDEDocuments::NumTabs(void) { return maTabs.NumElements(); }


Ptr<CIDEEditorTab> CIDEDocuments::GetTab(size uiIndex) { return maTabs.Get(uiIndex); }


//////////////////////////////////////////////////////////////////////////
//
// The file the location is in, in its tab, with the caret on it and its
// editor given the keys.  With bSelectName the name there is selected,
// the caret at its end, as a step through the usages shows what it went
// to while the tool window keeps the keys.  A file that isn't one of the
// solution's projects' items is highlighted as part of the project of the
// file it was found from.  False, the status line saying so and nothing
// selected, if the file can't be opened or no longer has the line.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDocuments::OpenLocation(SIDELocation* psLocation, bool bSelectName)
{
	size				uiProject;
	SIDENavigationPlace	sFrom;
	CChars				szStatus;
	bool				bRecord;

	//A jump, the file opened with it: where it leaves goes on Back (CIDENavigationHistory).
	bRecord = mpcContent->GetNavigationHistory()->BeginJump(&sFrom);
	uiProject = mpcContent->GetCodeModel()->FindProjectOfFile(psLocation->szFileName.Text());
	if ((uiProject == WORKSPACE_NO_PROJECT) && mpActive.IsNotNull())
	{
		uiProject = mpActive->GetProject();
	}
	if (!OpenFile(psLocation->szFileName.Text(), uiProject) || !SetCaretPlace(psLocation->iLine, psLocation->iColumn))
	{
		mpcContent->GetNavigationHistory()->EndJump(&sFrom, false);
		szStatus.Init("Couldn't go to ");
		szStatus.Append(FindPathFileName(psLocation->szFileName.Text()));
		szStatus.Append(':');
		szStatus.Append(psLocation->iLine + 1);
		szStatus.Append(": the file can't be opened or no longer has that line.");
		mpcContent->ShowStatus(szStatus.Text());
		szStatus.Kill();
		return false;
	}
	if (bSelectName)
	{
		SelectAtCaret((size)psLocation->iLength);
	}
	FocusActiveEditor();
	mpcContent->GetNavigationHistory()->EndJump(&sFrom, bRecord);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The active editor's text from its caret, uiLength bytes of it and no
// further than the end of its line, selected, the caret at its end.
// Nothing is selected for 0.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDocuments::SelectAtCaret(size uiLength)
{
	Ptr<CTextArea>	pEditor;
	size			uiStart;
	size			uiEnd;
	size			uiLineEnd;

	if (mpActive.IsNull() || (uiLength == 0))
	{
		return;
	}
	pEditor = mpActive->GetEditor();
	uiStart = pEditor->GetCaretPosition();
	uiEnd = uiStart + uiLength;
	uiLineEnd = pEditor->GetLineEnd(pEditor->FindLine(uiStart));
	pEditor->Select(uiStart, (uiEnd < uiLineEnd) ? uiEnd : uiLineEnd);
}


//////////////////////////////////////////////////////////////////////////
//
// The name (letters, digits and underscores) starting at the active
// editor's caret selected, as a step through build messages selects what
// the message is at.  Nothing if no name starts there.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDocuments::SelectWordAtCaret(void)
{
	const char*	szText;
	size		uiStart;
	size		uiEnd;
	char		c;

	if (mpActive.IsNull())
	{
		return;
	}
	szText = mpActive->GetEditor()->GetText();
	uiStart = mpActive->GetEditor()->GetCaretPosition();
	for (uiEnd = uiStart; szText[uiEnd] != '\0'; uiEnd++)
	{
		c = szText[uiEnd];
		if (!IsAsciiNameCharacter(c))
		{
			break;
		}
	}
	SelectAtCaret(uiEnd - uiStart);
}


//////////////////////////////////////////////////////////////////////////
//
// The caret's line and column (0 based, the column in bytes) in the
// selected tab.  False if no file is open.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDocuments::GetCaretPlace(int* piLine, int* piColumn)
{
	if (mpActive.IsNull())
	{
		return false;
	}
	return mpActive->GetCaretPlace(piLine, piColumn);
}


//////////////////////////////////////////////////////////////////////////
//
// Puts the selected tab's caret at a line and column (0 based, the
// column in bytes) and scrolls to show it.  False if no file is open or
// it hasn't that line.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDocuments::SetCaretPlace(int iLine, int iColumn)
{
	bool	bResult;

	if (mpActive.IsNull())
	{
		return false;
	}
	bResult = mpActive->SetCaretPlace(iLine, iColumn);

	//Put there by the IDE, not moved by the user: not a move to go back from.
	mpcContent->GetNavigationHistory()->CaretPlaced();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The point of the window under the active editor's caret, its left and
// its bottom: where a popup about what is at the caret opens.  False if
// there is no editor.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDocuments::GetCaretPoint(SInt32Vec2* psPoint)
{
	Ptr<CTextArea>	pEditor;
	CInt32Rect		cBounds;
	CInt32Rect		cCaret;

	if (mpActive.IsNull())
	{
		return false;
	}
	pEditor = mpActive->GetEditor();
	pEditor->GetActualBounds(&cBounds);
	pEditor->GetCaretBounds(&cCaret);
	psPoint->Init(cBounds.GetLeft() + cCaret.GetLeft(), cBounds.GetTop() + cCaret.GetBottom());
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A menu opened as a popup under the active editor's caret, its item
// uiSelected selected: Alt+Enter's actions, or a chooser that is a menu
// (Introduce Variable's expressions).  It is at most a third of the
// screen's height and no taller than the editor's view: more rows scroll.
// A press anywhere outside it closes it, in the editor too.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDocuments::OpenCaretMenu(Ptr<CMenuContainer> pMenu, size uiSelected)
{
	Ptr<CPopup>		pPopup;
	CInt32Rect		cScreen;
	SInt32Vec2		sPosition;
	int32			iMaximum;
	int32			iView;

	if (!GetCaretPoint(&sPosition))
	{
		return;
	}
	pPopup = pMenu->Open(sPosition, mpActive->GetEditor(), true);

	//Its owner is the editor, most of the window: a press there closes it, as one anywhere else outside it does.
	pPopup->SetOwnerPressKeepsOpen(false);

	iMaximum = -1;
	if (mpcContent->GetWindow()->GetScreenArea(&cScreen) && (cScreen.GetHeight() > 0))
	{
		iMaximum = cScreen.GetHeight() / 3;
	}
	iView = mpActive->GetPane()->GetActualSize().y;
	if ((iView > 0) && ((iMaximum < 0) || (iView < iMaximum)))
	{
		iMaximum = iView;
	}
	if (iMaximum > 0)
	{
		pPopup->SetMaximumHeight(iMaximum, mpcContent->GetTheme());
	}
	pMenu->Select((int32)uiSelected);
}


//////////////////////////////////////////////////////////////////////////
//
// Where a symbol is named in the active editor: at its caret, or just
// before it (as after the name is typed), or where its selection starts.
// Its line and a column in the name (0 based), and how it is named there
// (ECPPIndexRole: declared, defined or used).  False if none is.  Every
// command that works on the symbol at the caret finds it here, so they
// all agree on where that is.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEDocuments::FindSymbolPlace(int* piLine, int* piColumn, uint8* puiRole)
{
	Ptr<CTextArea>	pEditor;
	size			uiStart;
	size			uiEnd;
	size			uiLine;
	int				iColumn;
	bool			bSelected;

	if (mpActive.IsNull())
	{
		return false;
	}
	pEditor = mpActive->GetEditor();
	bSelected = pEditor->GetSelection(&uiStart, &uiEnd);
	if (!bSelected)
	{
		uiStart = pEditor->GetCaretPosition();
	}
	uiLine = pEditor->FindLine(uiStart);
	iColumn = (int)(uiStart - pEditor->GetLineStart(uiLine));
	if (!mpcContent->GetCodeModel()->FindRoleAt(mpActive->GetFileName(), (int)uiLine, iColumn, puiRole))
	{
		if (bSelected || (iColumn == 0) || !mpcContent->GetCodeModel()->FindRoleAt(mpActive->GetFileName(), (int)uiLine, iColumn - 1, puiRole))
		{
			return false;
		}
		iColumn--;
	}
	*piLine = (int)uiLine;
	*piColumn = iColumn;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The text of a file's line (0 based) appended to pszDest, as its editor
// has it if it is open, else as it is on the disk; without the white
// space at its ends, tabs as spaces.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDocuments::GetFileLine(const char* szFileName, int iLine, CChars* pszDest)
{
	CIDEFileLines	cLines;

	cLines.Init(this);
	cLines.AppendLine(szFileName, iLine, pszDest);
	cLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEFileLines::Init(CIDEDocuments* pcDocuments)
{
	mpcDocuments = pcDocuments;
	mszFileName.Init();
	mcFile.Init();
	mauiLineStarts.Init();
	mbRead = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEFileLines::Kill(void)
{
	mauiLineStarts.Kill();
	mcFile.Kill();
	mszFileName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The text from szStart up to szEnd appended to pszDest without the white
// space at its ends, its tabs as spaces.  How much white space was left
// off its start.
//
//////////////////////////////////////////////////////////////////////////
static size AppendIDETrimmedLine(CChars* pszDest, const char* szStart, const char* szEnd)
{
	const char*	szLine;
	size		uiPosition;

	szLine = szStart;
	while ((szStart < szEnd) && ((*szStart == ' ') || (*szStart == '\t')))
	{
		szStart++;
	}
	while ((szEnd > szStart) && ((szEnd[-1] == ' ') || (szEnd[-1] == '\t') || (szEnd[-1] == '\r')))
	{
		szEnd--;
	}
	uiPosition = pszDest->Length();
	pszDest->AppendSubString(szStart, szEnd);
	for (; uiPosition < pszDest->Length(); uiPosition++)
	{
		if (pszDest->Text()[uiPosition] == '\t')
		{
			pszDest->Text()[uiPosition] = ' ';
		}
	}
	return (size)(szStart - szLine);
}


//////////////////////////////////////////////////////////////////////////
//
// The text of a file's line (0 based) appended to pszDest, without the
// white space at its ends, tabs as spaces.  Nothing if the file hasn't
// the line or can't be read.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFileLines::AppendLine(const char* szFileName, int iLine, CChars* pszDest, size* puiTrimmed)
{
	Ptr<CIDEEditorTab>	pTab;
	Ptr<CTextArea>		pEditor;
	size				uiLine;
	size				uiEnd;
	size				uiTrimmed;

	if (puiTrimmed)
	{
		*puiTrimmed = 0;
	}
	uiLine = (size)iLine;
	pTab = mpcDocuments->FindTab(szFileName);
	if (pTab.IsNotNull())
	{
		pEditor = pTab->GetEditor();
		if ((iLine >= 0) && (uiLine < pEditor->NumLines()))
		{
			uiTrimmed = AppendIDETrimmedLine(pszDest, &pEditor->GetText()[pEditor->GetLineStart(uiLine)], &pEditor->GetText()[pEditor->GetLineEnd(uiLine)]);
			if (puiTrimmed)
			{
				*puiTrimmed = uiTrimmed;
			}
		}
		return;
	}

	if (!mszFileName.Equals(szFileName))
	{
		Read(szFileName);
	}
	if (mbRead && (iLine >= 0) && (uiLine < mauiLineStarts.NumElements()))
	{
		uiEnd = (uiLine + 1 < mauiLineStarts.NumElements()) ? *mauiLineStarts.Get(uiLine + 1) - 1 : (size)mcFile.Length();
		uiTrimmed = AppendIDETrimmedLine(pszDest, mcFile.Text() + *mauiLineStarts.Get(uiLine), mcFile.Text() + uiEnd);
		if (puiTrimmed)
		{
			*puiTrimmed = uiTrimmed;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// szFileName read from the disk, in place of the file read before, and
// where each of its lines starts.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFileLines::Read(const char* szFileName)
{
	char*	szText;
	size	uiLength;
	size	uiStart;
	size	i;

	mszFileName.Set(szFileName);
	mauiLineStarts.ReInit();
	mcFile.Kill();
	mcFile.Init();
	mbRead = mcFile.Read(szFileName);
	if (mbRead)
	{
		szText = mcFile.Text();
		uiLength = (size)mcFile.Length();
		uiStart = 0;
		mauiLineStarts.Add(&uiStart);
		for (i = 0; i < uiLength; i++)
		{
			if (szText[i] == '\n')
			{
				uiStart = i + 1;
				mauiLineStarts.Add(&uiStart);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The editor in front, NULL for none (a diff is): its file is the most
// recent, and Solution Explorer selects it if it is set to.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDocuments::SetActiveTab(Ptr<CIDEEditorTab> pTab)
{
	bool	bChanged;

	bChanged = mpActive != pTab;
	mpActive = pTab;
	if (bChanged && pTab.IsNotNull() && mpcContent->GetRecent().IsNotNull())
	{
		mpcContent->GetRecent()->FileShown(pTab);
		mpcContent->GetSolutions()->FileShown();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pTab's pane has closed: it is forgotten.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDocuments::RemoveTab(Ptr<CIDEEditorTab> pTab)
{
	if (mpActive == pTab)
	{
		mpActive = NULL;
	}
	mpcContent->GetDocumentAnchors()->Remove(pTab);
	maTabs.Remove(pTab);
}


//////////////////////////////////////////////////////////////////////////
//
// For each line of szEdited, the line of szSaved it is (from 0), or -1
// less that line for one that was changed: by a diff of the two.  A line
// the edits added has the saved line it was added before, as changed.
//
//////////////////////////////////////////////////////////////////////////
void MakeIDESavedLines(const char* szEdited, const char* szSaved, CArrayInt* paiLines)
{
	CTextDiffProducer	cProducer;
	CSimpleTextDiff		cDiff;
	STextDiffBlock*		psBlock;
	const char*			sz;
	lsize				uiBlock;
	int32				iEditedLines;
	int32				iEdited;
	int32				iSaved;
	int32				iChanged;

	cDiff.Init("");
	cProducer.Init();
	cProducer.ProduceFromText(&cDiff, "", szEdited, "", szSaved);

	iEditedLines = 1;
	for (sz = szEdited; *sz != '\0'; sz++)
	{
		iEditedLines += (*sz == '\n') ? 1 : 0;
	}
	iEdited = 0;
	iSaved = 0;
	for (uiBlock = 0; uiBlock <= cDiff.NumBlocks(); uiBlock++)
	{
		//The lines before the block (or after the last) are the same in both.
		psBlock = (uiBlock < cDiff.NumBlocks()) ? cDiff.GetBlock(uiBlock) : NULL;
		while (iEdited < (psBlock ? (int32)psBlock->uiStartLine1 : iEditedLines))
		{
			paiLines->Add(iSaved);
			iEdited++;
			iSaved++;
		}
		if (psBlock)
		{
			for (; iEdited < (int32)psBlock->uiEndLine1; iEdited++)
			{
				iChanged = (int32)psBlock->uiStartLine2 + (iEdited - (int32)psBlock->uiStartLine1);
				if ((iChanged >= (int32)psBlock->uiEndLine2) && (psBlock->uiEndLine2 > psBlock->uiStartLine2))
				{
					iChanged = (int32)psBlock->uiEndLine2 - 1;
				}
				paiLines->Add(-iChanged - 1);
			}
			iSaved = (int32)psBlock->uiEndLine2;
		}
	}
	cProducer.Kill();
	cDiff.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A place (a line and column, 0 based) in a file moved by an edit of the
// file, to stay on the text it was on.  Text put in before it on its line
// moves it along, or down with the rest of its line if lines were put in;
// lines put in above it move it down.  Text taken out before it moves it
// back; a place in what was taken out goes to where that was.  (Lines
// taken out up to the middle of its line leave its column that much too
// far along: the edit doesn't say how much of that line went.)  A change
// with no edit puts it back where it was saved (see SIDEPlaceChange).
// True if it moved.
//
//////////////////////////////////////////////////////////////////////////
bool AdjustIDEPlace(int32* piLine, int32* piColumn, SIDEPlaceChange* psChange)
{
	int32	iLine;
	int32	iColumn;
	int32	iChangeLine;
	int32	iLines;
	int32	iLength;

	iLine = *piLine;
	iColumn = *piColumn;
	if (psChange->psChange == NULL)
	{
		//Put back where it is in the file as it was saved.
		if ((psChange->paiLines->NumElements() == 0) || (iLine < 0))
		{
			return false;
		}
		iLine = psChange->paiLines->GetValue((iLine < (int32)psChange->paiLines->NumElements()) ? iLine : (int32)psChange->paiLines->NumElements() - 1);
		if (iLine < 0)
		{
			iLine = -iLine - 1;
			iColumn = 0;
		}
		if ((iLine == *piLine) && (iColumn == *piColumn))
		{
			return false;
		}
		*piLine = iLine;
		*piColumn = iColumn;
		return true;
	}
	iChangeLine = (int32)psChange->psChange->uiLine;
	iLines = (int32)psChange->psChange->uiLines;
	iLength = (int32)psChange->psChange->Length();
	if (psChange->psChange->eChange == TDC_Inserted)
	{
		if (iLine > iChangeLine)
		{
			iLine += iLines;
		}
		else if ((iLine == iChangeLine) && (iColumn >= psChange->iColumn))
		{
			iColumn = (iLines == 0) ? iColumn + iLength : iColumn - psChange->iColumn + psChange->iLastLength;
			iLine += iLines;
		}
	}
	else if (iLine > iChangeLine + iLines)
	{
		iLine -= iLines;
	}
	else if (iLine > iChangeLine)
	{
		//On a line taken out, or the rest of the last one, which is now after where the text was.
		iColumn = (iLine == iChangeLine + iLines) ? psChange->iColumn + iColumn : psChange->iColumn;
		iLine = iChangeLine;
	}
	else if ((iLine == iChangeLine) && (iColumn > psChange->iColumn))
	{
		iColumn = ((iLines == 0) && (iColumn - iLength > psChange->iColumn)) ? iColumn - iLength : psChange->iColumn;
	}

	if ((iLine == *piLine) && (iColumn == *piColumn))
	{
		return false;
	}
	*piLine = iLine;
	*piColumn = iColumn;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Save (Control+S) and Save All (Control+Shift+S), and Close All
// Documents.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDocuments::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->Add("File.Save", "Save", "Control+S", Ptr<CImageCel>(), this, &CIDEDocuments::SaveActiveFile);
	pCommands->Add("File.SaveAll", "Save All", "Control+Shift+S", Ptr<CImageCel>(), this, &CIDEDocuments::SaveAllFiles);
	pCommands->Add("Window.CloseAllDocuments", "Close All Documents", NULL, Ptr<CImageCel>(), this, &CIDEDocuments::CloseAllFiles);
	pCommands->Add("Document.CopyPath", "Copy Path", NULL, Ptr<CImageCel>(), this, &CIDEDocuments::CopyMenuFilePath)->SetEnabledCheck(this, &CIDEDocuments::HasMenuFile);
	pCommands->Add("Document.SelectInExplorer", "Select in Solution Explorer", NULL, Ptr<CImageCel>(), this, &CIDEDocuments::SelectMenuFileInExplorer)->SetEnabledCheck(this, &CIDEDocuments::HasMenuFile);
}


//////////////////////////////////////////////////////////////////////////
//
// The documents' tab menu's Copy Path and Select in Solution Explorer
// (see CDockManagerListener::DocumentMenuCreated), of the file whose
// tab's menu it is; dim on a tab that isn't a file's (a diff).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDocuments::AddDocumentItems(Ptr<CMenuContainer> pMenu)
{
	pMenu->AddSeparator();
	pMenu->AddItem(mpcContent->GetCommands()->Find("Document.CopyPath"));
	pMenu->AddItem(mpcContent->GetCommands()->Find("Document.SelectInExplorer"));
}


//////////////////////////////////////////////////////////////////////////
//
// The file of the document whose tab menu was opened last, NULL if that
// tab isn't a file's.
//
//////////////////////////////////////////////////////////////////////////
const char* CIDEDocuments::GetMenuFile(void)
{
	Ptr<CDockPane>	pPane;
	size			uiPrefix;

	pPane = mpcContent->GetDock()->GetMenuPane();
	uiPrefix = strlen(IDE_DOCUMENT_PREFIX);
	if (pPane.IsNull() || (strncmp(pPane->GetID(), IDE_DOCUMENT_PREFIX, uiPrefix) != 0))
	{
		return NULL;
	}
	return pPane->GetID() + uiPrefix;
}


bool CIDEDocuments::HasMenuFile(void) { return GetMenuFile() != NULL; }


void CIDEDocuments::CopyMenuFilePath(void)
{
	if (HasMenuFile())
	{
		mpcContent->GetWindow()->GetClipboard()->SetText(GetMenuFile());
	}
}


void CIDEDocuments::SelectMenuFileInExplorer(void)
{
	Ptr<CIDEEditorTab>	pTab;

	pTab = HasMenuFile() ? FindTab(GetMenuFile()) : Ptr<CIDEEditorTab>();
	if (pTab.IsNull() || !mpcContent->GetSolutions()->ShowFileInExplorer(pTab))
	{
		mpcContent->ShowStatus("Solution Explorer doesn't list that file.");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// File's Save and Save All.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDocuments::AddFileItems(Ptr<CMenuContainer> pFile)
{
	pFile->AddItem(mpcContent->GetCommands()->Find("File.Save"));
	pFile->AddItem(mpcContent->GetCommands()->Find("File.SaveAll"));
}


//////////////////////////////////////////////////////////////////////////
//
// Window's Close All Documents.
//
//////////////////////////////////////////////////////////////////////////
void CIDEDocuments::AddWindowItems(Ptr<CMenuContainer> pWindowMenu)
{
	pWindowMenu->AddItem(mpcContent->GetCommands()->Find("Window.CloseAllDocuments"));
}


//////////////////////////////////////////////////////////////////////////
//
// A file renamed (Rename File, its undo and redo): everything that keeps
// its name follows, as AdjustPlaces's places follow its edits: the
// navigation history, recent files and edit locations, bookmarks, source
// breakpoints and the results windows (before, they kept the old
// name, and lost the file).
//
//////////////////////////////////////////////////////////////////////////
void CIDEDocuments::FileRenamed(const char* szFrom, const char* szTo)
{
	mpcContent->GetNavigationHistory()->FileRenamed(szFrom, szTo);
	mpcContent->GetRecent()->FileRenamed(szFrom, szTo);
	mpcContent->GetBookmarks()->FileRenamed(szFrom, szTo);
	mpcContent->GetBreakpoints()->FileRenamed(szFrom, szTo);
	mpcContent->GetUsages()->FileRenamed(szFrom, szTo);
	mpcContent->GetFindWindow()->FileRenamed(szFrom, szTo);
	mpcContent->GetDuplicates()->FileRenamed(szFrom, szTo);
	mpcContent->GetProblems()->FileRenamed(szFrom, szTo);
	mpcContent->GetInspectionResults()->FileRenamed(szFrom, szTo);
	mpcContent->GetHierarchy()->FileRenamed(szFrom, szTo);
}
