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
#include "BaseLib/StringHelper.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/Timer.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "CppCompilerLib/CPPIndex.h"
#include "IDEContent.h"
#include "IDEIntroduceVariable.h"
#include "IDELocationPreview.h"
#include "IDEResultsPane.h"
#include "IDEQuickDocumentation.h"



#define IDE_QUICK_COLOURS		64		//The most coloured parts of a declaration.
#define IDE_DOCUMENTED_IN		"Documentation:"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEQuickDocumentation::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	msDocumentation.Init();
	mbDocumentationPinned = false;
	mszDocumentationName.Init();
	mszDocumentationEntry.Init();
	masDocumentationLinks.Init();
	mbDocumentationPressed = false;
	muiDocumentationPressed = MAX_SIZE;
	mszTipName.Init();
	mbToolTips = true;
	mbTipHeld = false;
	msRest.Init();
	muiRestCaret = 0;
	msRestPointer.Init(0, 0);
	miRestTime = 0;
	mbRestDone = false;
	mpDocumentation = OMalloc<CInfoPopup>(pcContent->GetWindow(), pcContent->GetTheme(), pcContent->GetCodeFamily());
	mpDocumentation->SetTakesPointer(true);
	mpDocumentation->GetPressEvent()->Add(this, &CIDEQuickDocumentation::DocumentationPressed);
	mpTip = OMalloc<CInfoPopup>(pcContent->GetWindow(), pcContent->GetTheme(), pcContent->GetCodeFamily());
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEQuickDocumentation::Class(void)
{
	CIDEFeature::Class();
	M_Pointer(mpDocumentation);
	M_Pointer(mpDocumentationTab);
	U_Data(SIDEEditorPlace, msDocumentation);
	U_Bool(mbDocumentationPinned);
	U_String(mszDocumentationName);
	U_String(mszDocumentationEntry);
	U_Unknown(CArrayIDEDocumentationLinks, masDocumentationLinks);
	U_Bool(mbDocumentationPressed);
	U_Size(muiDocumentationPressed);
	M_Pointer(mpTip);
	M_Pointer(mpTipTab);
	U_String(mszTipName);
	U_Bool(mbToolTips);
	U_Bool(mbTipHeld);
	M_Pointer(mpRestTab);
	U_Data(SIDEEditorPlace, msRest);
	U_Size(muiRestCaret);
	U_Data(SInt32Vec2, msRestPointer);
	U_Data(int64, miRestTime);
	U_Bool(mbRestDone);
}


//////////////////////////////////////////////////////////////////////////
//
// An object's memory is freed without its destructor running, so it
// takes itself off what it listens to.
//
//////////////////////////////////////////////////////////////////////////
void CIDEQuickDocumentation::Free(void)
{
	if (mpDocumentation.IsNotNull())
	{
		mpDocumentation->GetPressEvent()->Remove(this);
	}
	mszTipName.Kill();
	KillDocumentationLinks();
	masDocumentationLinks.Kill();
	mszDocumentationEntry.Kill();
	mszDocumentationName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// View's, with IntelliJ IDEA's key.
//
//////////////////////////////////////////////////////////////////////////
void CIDEQuickDocumentation::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->Add("View.QuickDocumentation", "Quick Documentation", "Control+Q", Ptr<CImageCel>(), this, &CIDEQuickDocumentation::ShowQuickDocumentation)->SetEnabledCheck(this, &CIDEQuickDocumentation::HasEditor);
}


bool CIDEQuickDocumentation::HasEditor(void) { return HasActiveTab(); }


//////////////////////////////////////////////////////////////////////////
//
// Each window tick: Quick Documentation as the caret moves, and the tool
// tip of the name the pointer rests on.  How long until the tip is due,
// -1 if none is waited for.
//
//////////////////////////////////////////////////////////////////////////
int64 CIDEQuickDocumentation::Poll(int64 iNow)
{
	PollDocumentation();
	return PollTip(iNow);
}


//////////////////////////////////////////////////////////////////////////
//
// A tab is closing: what is shown for it goes.
//
//////////////////////////////////////////////////////////////////////////
void CIDEQuickDocumentation::TabClosed(Ptr<CIDEEditorTab> pTab)
{
	if (mpDocumentationTab == pTab)
	{
		HideDocumentation();
	}
	if (mpTipTab == pTab)
	{
		HideTip();
	}
	if (mpRestTab == pTab)
	{
		mpRestTab = NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What is written about the name at uiPosition of pTab's text (or ending
// there, as a name the caret is after): the symbol the index has there,
// or a macro's #define and the comment over that.  The name and where it
// starts are given too.  False if it is neither, or there is no name
// there.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEQuickDocumentation::FindDocumented(Ptr<CIDEEditorTab> pTab, size uiPosition, SIDESymbolDocumentation* psDest, CChars* pszName, size* puiStart)
{
	Ptr<CTextArea>	pEditor;
	SIDELocation	sDefine;
	CTextFile		cFile;
	CChars			szKey;
	CChars			szName;
	const char*		szFileText;
	size			uiFileLength;
	size			uiStart;
	size			uiEnd;
	size			uiLine;
	uint8			uiKind;
	bool			bResult;

	pEditor = pTab->GetEditor();
	if (!FindIDENameAt(pEditor->GetText(), uiPosition, &uiStart, &uiEnd) && ((uiPosition == 0) || !FindIDENameAt(pEditor->GetText(), uiPosition - 1, &uiStart, &uiEnd)))
	{
		return false;
	}
	mpcContent->GetEditedFiles()->UpdateEditedTabsNow();
	uiLine = pEditor->FindLine(uiStart);
	szKey.Init();
	bResult = mpcContent->GetCodeModel()->GetSymbolAt(pTab->GetFileName(), (int)uiLine, (int)(uiStart - pEditor->GetLineStart(uiLine)), &szKey, &uiKind) &&
			  ReadIDESymbolDocumentation(mpcContent, szKey.Text(), psDest);
	szKey.Kill();
	if (!bResult)
	{
		//Not a symbol: a macro, perhaps, whose #define is its declaration, with the comment over it.
		szName.Init();
		szName.Append(&pEditor->GetText()[uiStart], uiEnd - uiStart);
		if (mpcContent->GetConvertMacro()->FindDefine(szName.Text(), &sDefine))
		{
			psDest->sInfo.szDeclaration.Clear();
			psDest->sInfo.szWhere.Clear();
			bResult = mpcContent->GetConvertMacro()->ReadDefineInfo(&sDefine, &psDest->sInfo.szDeclaration, &psDest->sInfo.szWhere);
			if (bResult)
			{
				psDest->sInfo.sPlace.szFileName.Set(sDefine.szFileName);
				psDest->sInfo.sPlace.iLine = sDefine.iLine;
				psDest->sInfo.sPlace.iColumn = sDefine.iColumn;
				psDest->sInfo.sPlace.iLength = sDefine.iLength;
				cFile.Init();
				if (mpcContent->GetDocuments()->GetFileText(sDefine.szFileName.Text(), &cFile, &szFileText, &uiFileLength))
				{
					ReadIDEComment(szFileText, uiFileLength, FindIDETextOffset(szFileText, sDefine.iLine, sDefine.iColumn), &psDest->szComment);
				}
				cFile.Kill();
			}
			sDefine.szFileName.Kill();
		}
		szName.Kill();
	}
	if (bResult)
	{
		pszName->Set("");
		pszName->Append(&pEditor->GetText()[uiStart], uiEnd - uiStart);
		*puiStart = uiStart;
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// What is written about a symbol (psDocumented) set as pPopup's text and
// coloured: its declaration in the code's colours, where it is declared,
// dim, the comment over it, and (not for a tip) the documentation pages
// that name it.  A tip has only the first IDE_TIP_COMMENT_LINES of the
// comment.  Not a tip, the places that can be gone to are kept
// (masDocumentationLinks): where it is declared, and each page.
//
//////////////////////////////////////////////////////////////////////////
void CIDEQuickDocumentation::WriteDocumented(SIDESymbolDocumentation* psDocumented, bool bTip, Ptr<CInfoPopup> pPopup)
{
	SIDEDocumentationLink*	psLink;
	SIDELocation*			psPage;
	SIDELineColour			asColours[IDE_QUICK_COLOURS];
	CChars					szText;
	const char*				szComment;
	const char*				szFile;
	size					uiCommentEnd;
	size					uiColours;
	size					uiWhere;
	size					uiHeading;
	size					uiLines;
	size					uiPlace;
	size					i;
	bool					bMore;

	//The declaration, where it is, the comment (a tip's cut to its first lines), the pages.
	szText.Init(psDocumented->sInfo.szDeclaration);
	szText.Append('\n');
	uiWhere = szText.Length();
	szText.Append(psDocumented->sInfo.szWhere);
	bMore = false;
	if (!psDocumented->szComment.Empty())
	{
		szText.Append("\n\n");
		szComment = psDocumented->szComment.Text();
		uiCommentEnd = psDocumented->szComment.Length();
		if (bTip)
		{
			uiLines = 0;
			for (i = 0; i < uiCommentEnd; i++)
			{
				if (szComment[i] == '\n')
				{
					uiLines++;
					if (uiLines == IDE_TIP_COMMENT_LINES)
					{
						uiCommentEnd = i;
						bMore = true;
					}
				}
			}
		}
		szText.Append(szComment, uiCommentEnd);
		if (bMore)
		{
			szText.Append("\n...");
		}
	}
	if (!bTip)
	{
		KillDocumentationLinks();
		//Where it is declared goes there: its file and line, after its scope.
		szFile = strrchr(psDocumented->sInfo.szWhere.Text(), ' ');
		uiPlace = (szFile != NULL) ? (size)(szFile + 1 - psDocumented->sInfo.szWhere.Text()) : 0;
		psLink = masDocumentationLinks.Add();
		psLink->uiStart = uiWhere + uiPlace;
		psLink->uiLength = psDocumented->sInfo.szWhere.Length() - uiPlace;
		psLink->sPlace = psDocumented->sInfo.sPlace;
		psLink->sPlace.szFileName.Init(psDocumented->sInfo.sPlace.szFileName);
	}
	uiHeading = 0;
	if (!bTip && (psDocumented->asPages.NumElements() > 0))
	{
		szText.Append("\n\n");
		uiHeading = szText.Length();
		szText.Append(IDE_DOCUMENTED_IN);
		for (i = 0; i < psDocumented->asPages.NumElements(); i++)
		{
			psPage = psDocumented->asPages.Get(i);
			szText.Append("\n  ");
			psLink = masDocumentationLinks.Add();
			psLink->uiStart = szText.Length();
			szText.Append(GetIDEFileNamePart(psPage->szFileName.Text()));
			szText.Append(':');
			szText.Append((int32)(psPage->iLine + 1));
			psLink->uiLength = szText.Length() - psLink->uiStart;
			psLink->sPlace = *psPage;
			psLink->sPlace.szFileName.Init(psPage->szFileName);
		}
	}

	pPopup->SetText(szText.Text());
	uiColours = FindIDELineColours(szText.Text(), psDocumented->sInfo.szDeclaration.Length(), asColours, IDE_QUICK_COLOURS);
	for (i = 0; i < uiColours; i++)
	{
		pPopup->AddSpan(asColours[i].uiStart, asColours[i].uiLength, GetHighlightColour(asColours[i].eKind));
	}
	pPopup->AddSpan(uiWhere, psDocumented->sInfo.szWhere.Length(), mpcContent->GetTheme()->GetColour(TC_DimText));
	if (bMore)
	{
		pPopup->AddSpan(szText.Length() - 3, 3, mpcContent->GetTheme()->GetColour(TC_DimText));
	}
	if (uiHeading > 0)
	{
		pPopup->AddSpan(uiHeading, strlen(IDE_DOCUMENTED_IN), mpcContent->GetTheme()->GetColour(TC_DimText));
	}
	if (!bTip)
	{
		for (i = 0; i < masDocumentationLinks.NumElements(); i++)
		{
			psLink = masDocumentationLinks.Get(i);
			pPopup->AddSpan(psLink->uiStart, psLink->uiLength, IDE_LINK_COLOUR);
		}
	}
	szText.Kill();
}


void CIDEQuickDocumentation::KillDocumentationLinks(void)
{
	size	i;

	for (i = 0; i < masDocumentationLinks.NumElements(); i++)
	{
		masDocumentationLinks.Get(i)->sPlace.szFileName.Kill();
	}
	masDocumentationLinks.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// Quick Documentation (Control+Q): what is written about the symbol at
// the caret, under the caret's line.  While it shows for where the caret
// is, the command again keeps it: it follows the caret from then, and the
// command once more lets it go with the caret again.  False, the status
// line saying so, if nothing at the caret has a declaration the index or
// a #define gives.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEQuickDocumentation::ShowQuickDocumentation(void)
{
	Ptr<CIDEEditorTab>	pTab;

	pTab = mpcContent->GetDocuments()->GetActiveTab();
	if (pTab.IsNull())
	{
		return false;
	}
	if (mpcContent->GetCompletion()->IsOpen())
	{
		//Of the entry selected in completion's list, beside the list.
		if (!ShowEntryDocumentation())
		{
			HideDocumentation();
			mpcContent->ShowStatus("Nothing is known about the entry selected.");
			return false;
		}
		return true;
	}
	if (IsDocumentationShown() && (mpDocumentationTab == pTab) && (pTab->GetEditor()->GetCaretPosition() == msDocumentation.uiPosition) && (pTab->GetEditor()->GetChangeCount() == msDocumentation.uiChanges))
	{
		mbDocumentationPinned = !mbDocumentationPinned;
		mpcContent->ShowStatus(mbDocumentationPinned ? "Quick Documentation follows the caret until Escape." : "Quick Documentation goes when the caret moves.");
		return true;
	}
	mbDocumentationPinned = false;
	if (!ShowDocumentationAt(pTab, pTab->GetEditor()->GetCaretPosition()))
	{
		HideDocumentation();
		mpcContent->ShowStatus("Nothing is known about what is at the caret.");
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Quick Documentation of the entry selected in completion's list, shown
// beside the list; it follows the selection from then (PollDocumentation)
// and goes with the list.  False if the entry is no symbol (a word of the
// language, a file) or nothing is known of it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEQuickDocumentation::ShowEntryDocumentation(void)
{
	SIDESymbolDocumentation	sDocumented;
	Ptr<CIDEEditorTab>		pTab;
	Ptr<CTextArea>			pEditor;
	CInt32Rect				cLine;
	CChars					szKey;
	SInt32Vec2				sPoint;
	bool					bResult;

	pTab = mpcContent->GetDocuments()->GetActiveTab();
	szKey.Init();
	sDocumented.Init();
	bResult = pTab.IsNotNull() && mpcContent->GetCompletion()->GetSelectedSymbol(&szKey, &sPoint) && ReadIDESymbolDocumentation(mpcContent, szKey.Text(), &sDocumented);
	if (bResult)
	{
		WriteDocumented(&sDocumented, false, mpDocumentation);
		mszDocumentationName.Clear();
		GetIDESymbolName(szKey.Text(), &mszDocumentationName);
		mszDocumentationEntry.Set(szKey);
		HideTip();
		pEditor = pTab->GetEditor();
		mpDocumentationTab = pTab;
		msDocumentation.uiPosition = pEditor->GetCaretPosition();
		msDocumentation.uiChanges = pEditor->GetChangeCount();
		mbDocumentationPinned = false;
		mbDocumentationPressed = false;
		pEditor->GetLineBounds(0, &cLine);
		mpDocumentation->SetMaximumHeight(IDE_DOCUMENTATION_LINES * cLine.GetHeight());
		mpDocumentation->Show(sPoint, false);
	}
	sDocumented.Kill();
	szKey.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Quick Documentation of the name at uiPosition of pTab's text, shown
// under the caret's line, its left at the name.  False, with what was
// shown left, if there is nothing to show for it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEQuickDocumentation::ShowDocumentationAt(Ptr<CIDEEditorTab> pTab, size uiPosition)
{
	SIDESymbolDocumentation	sDocumented;
	Ptr<CTextArea>	pEditor;
	CInt32Rect		cBounds;
	CInt32Rect		cLine;
	SInt32Vec2		sPoint;
	size			uiStart;

	sDocumented.Init();
	if (!FindDocumented(pTab, uiPosition, &sDocumented, &mszDocumentationName, &uiStart))
	{
		sDocumented.Kill();
		return false;
	}
	WriteDocumented(&sDocumented, false, mpDocumentation);
	sDocumented.Kill();
	mszDocumentationEntry.Set("");
	HideTip();
	pEditor = pTab->GetEditor();
	mpDocumentationTab = pTab;
	msDocumentation.uiPosition = pEditor->GetCaretPosition();
	msDocumentation.uiChanges = pEditor->GetChangeCount();
	mbDocumentationPressed = false;

	mpcContent->GetWindow()->Layout();
	pEditor->GetActualBounds(&cBounds);
	pEditor->GetLineBounds(pEditor->FindLine(uiStart), &cLine);
	mpDocumentation->SetMaximumHeight(IDE_DOCUMENTATION_LINES * cLine.GetHeight());
	sPoint.Init(cBounds.GetLeft() + pEditor->GetPositionX(uiStart, false), cBounds.GetTop() + cLine.GetBottom());
	mpDocumentation->Show(sPoint, false);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Quick Documentation follows the caret: it goes when the caret moves or
// the text changes, or once kept (Control+Q again) it shows what the
// caret has come to, staying as it is where that is nothing.  It goes
// with its tab, when the editor hasn't the keys, and is forgotten if a
// press closed it.  A press on it, seen here a tick later so that the
// press isn't the editor's too, goes where the part pressed goes, or
// gives the editor back the keys the press took.
//
//////////////////////////////////////////////////////////////////////////
void CIDEQuickDocumentation::PollDocumentation(void)
{
	Ptr<CIDEEditorTab>		pTab;
	Ptr<CTextArea>			pEditor;
	SIDEDocumentationLink*	psLink;
	SIDELocation			sPlace;
	SInt32Vec2				sPoint;
	CChars					szKey;
	size					i;

	if (mpDocumentationTab.IsNull())
	{
		return;
	}
	pTab = mpcContent->GetDocuments()->GetActiveTab();
	if (mbDocumentationPressed)
	{
		mbDocumentationPressed = false;
		for (i = 0; i < masDocumentationLinks.NumElements(); i++)
		{
			psLink = masDocumentationLinks.Get(i);
			if ((muiDocumentationPressed >= psLink->uiStart) && (muiDocumentationPressed < psLink->uiStart + psLink->uiLength))
			{
				sPlace = psLink->sPlace;
				sPlace.szFileName.Init(psLink->sPlace.szFileName);
				HideDocumentation();
				mpcContent->GetDocuments()->OpenLocation(&sPlace);
				sPlace.szFileName.Kill();
				return;
			}
		}
		if ((pTab == mpDocumentationTab) && mpDocumentation->IsShown())
		{
			mpcContent->GetWindow()->GetFocus()->SetFocus(pTab->GetEditor());
		}
	}
	if (!mpDocumentation->IsShown() || (pTab != mpDocumentationTab) || (mpcContent->GetWindow()->GetFocus()->GetFocussedComponent() != pTab->GetEditor()))
	{
		HideDocumentation();
		return;
	}
	if (!mszDocumentationEntry.Empty())
	{
		//Of an entry of completion's list: it follows the selection there, and goes with the list.
		szKey.Init();
		if (!mpcContent->GetCompletion()->IsOpen() || !mpcContent->GetCompletion()->GetSelectedSymbol(&szKey, &sPoint) || (!szKey.Equals(mszDocumentationEntry) && !ShowEntryDocumentation()))
		{
			HideDocumentation();
		}
		szKey.Kill();
		return;
	}
	pEditor = pTab->GetEditor();
	if ((pEditor->GetCaretPosition() == msDocumentation.uiPosition) && (pEditor->GetChangeCount() == msDocumentation.uiChanges))
	{
		return;
	}
	if (!mbDocumentationPinned)
	{
		HideDocumentation();
		return;
	}
	if (!ShowDocumentationAt(pTab, pEditor->GetCaretPosition()))
	{
		msDocumentation.uiPosition = pEditor->GetCaretPosition();
		msDocumentation.uiChanges = pEditor->GetChangeCount();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A press on Quick Documentation, told before the press is given to
// anything: kept for the next tick (PollDocumentation).
//
//////////////////////////////////////////////////////////////////////////
void CIDEQuickDocumentation::DocumentationPressed(CInfoPopup* pcPopup, size uiPosition)
{
	mbDocumentationPressed = true;
	muiDocumentationPressed = uiPosition;
}


//////////////////////////////////////////////////////////////////////////
//
// For a check's script: as a press on the uiLink'th part of Quick
// Documentation that goes somewhere (0 is where the symbol is declared,
// the pages follow).  False if it isn't shown or has no such part.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEQuickDocumentation::PressDocumentationLink(size uiLink)
{
	if (!IsDocumentationShown() || (uiLink >= masDocumentationLinks.NumElements()))
	{
		return false;
	}
	DocumentationPressed(&mpDocumentation, masDocumentationLinks.Get(uiLink)->uiStart);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Quick Documentation is taken away.  False if it wasn't shown.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEQuickDocumentation::HideDocumentation(void)
{
	bool	bShown;

	bShown = IsDocumentationShown();
	mpDocumentationTab = NULL;
	mszDocumentationEntry.Set("");
	mbDocumentationPinned = false;
	mbDocumentationPressed = false;
	mpDocumentation->Hide();
	KillDocumentationLinks();
	return bShown;
}


//////////////////////////////////////////////////////////////////////////
//
// Page Up, Page Down, and Control with Up and Down in an editor: Quick
// Documentation is scrolled if it is shown with more than it shows at
// once.  Otherwise they are the editor's own.
//
//////////////////////////////////////////////////////////////////////////
void CIDEQuickDocumentation::ScrollAction(SComponentInputEvent* psEvent)
{
	bool	bScrolled;

	bScrolled = false;
	if (IsDocumentationShown())
	{
		switch (psEvent->eCommand)
		{
		case CIC_PageUp:	bScrolled = mpDocumentation->ScrollPages(-1);	break;
		case CIC_PageDown:	bScrolled = mpDocumentation->ScrollPages(1);	break;
		case CIC_LineUp:	bScrolled = mpDocumentation->Scroll(-1);		break;
		case CIC_LineDown:	bScrolled = mpDocumentation->Scroll(1);			break;
		default:															break;
		}
	}
	if (!bScrolled)
	{
		psEvent->bPass = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The tool tip of the name the pointer rests on.  With the settings'
// tick, and the pointer on a name of the active editor, which has the
// keys, with no modifier held and no other popup open: once the pointer
// has stayed still on the name for IDE_TIP_DELAY its tip is shown, and
// stays while the pointer is on the name.  The caret moving or the text
// changing takes it away, and it isn't shown again (nor looked for again,
// where the name had none) until the pointer is on another name.  How
// long until it is due, -1 if nothing is waited for.
//
//////////////////////////////////////////////////////////////////////////
int64 CIDEQuickDocumentation::PollTip(int64 iNow)
{
	Ptr<CIDEEditorTab>	pTab;
	Ptr<CTextArea>		pEditor;
	CComponentInput*	pcInput;
	Ptr<CFocus>			pFocus;
	CInt32Rect			cBounds;
	SInt32Vec2			sPointer;
	size				uiPosition;
	size				uiStart;
	size				uiEnd;
	bool				bOver;

	if (mbTipHeld)
	{
		return -1;
	}
	pTab = mpcContent->GetDocuments()->GetActiveTab();
	pcInput = mpcContent->GetWindow()->GetComponentInput();
	pFocus = mpcContent->GetWindow()->GetFocus();
	uiPosition = 0;
	uiStart = 0;
	sPointer.Init(0, 0);
	bOver = mbToolTips && pTab.IsNotNull() && !pcInput->IsControl() && !pcInput->IsShift() && !pcInput->IsAlt() && pFocus->IsPointerIn() &&
			CanShowRestingTip(mpTip->IsShown());
	if (bOver)
	{
		pEditor = pTab->GetEditor();
		bOver = (pFocus->GetMouseOverComponent() == pEditor) && (pFocus->GetFocussedComponent() == pEditor);
	}
	if (bOver)
	{
		pEditor->GetActualBounds(&cBounds);
		sPointer = pFocus->GetPointer();
		bOver = pEditor->FindCharacterAt(sPointer.x - cBounds.GetLeft(), sPointer.y - cBounds.GetTop(), &uiPosition) && FindIDENameAt(pEditor->GetText(), uiPosition, &uiStart, &uiEnd);
	}
	if (!bOver)
	{
		HideTip();
		mpRestTab = NULL;
		return -1;
	}

	if ((mpRestTab != pTab) || (msRest.uiPosition != uiStart) || (msRest.uiChanges != pEditor->GetChangeCount()))
	{
		//Another name (or the text has changed under this one): the wait starts again.
		HideTip();
		mpRestTab = pTab;
		msRest.uiPosition = uiStart;
		msRest.uiChanges = pEditor->GetChangeCount();
		muiRestCaret = pEditor->GetCaretPosition();
		msRestPointer = sPointer;
		miRestTime = iNow;
		mbRestDone = false;
	}
	else if (muiRestCaret != pEditor->GetCaretPosition())
	{
		//A key or a press moved the caret: not again on this name.
		HideTip();
		muiRestCaret = pEditor->GetCaretPosition();
		mbRestDone = true;
	}
	else if (!mbRestDone && ((msRestPointer.x != sPointer.x) || (msRestPointer.y != sPointer.y)))
	{
		msRestPointer = sPointer;
		miRestTime = iNow;
	}
	if (mbRestDone)
	{
		return -1;
	}
	if (iNow - miRestTime < IDE_TIP_DELAY)
	{
		return IDE_TIP_DELAY - (iNow - miRestTime);
	}
	mbRestDone = true;
	ShowTipAt(pTab, uiPosition);
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The tool tip of the name at uiPosition of pTab's text, shown under the
// name: its declaration, where it is declared and the first lines of the
// comment over it.  False, with no tip shown, if the name is no symbol
// the index has declared and no macro.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEQuickDocumentation::ShowTipAt(Ptr<CIDEEditorTab> pTab, size uiPosition)
{
	SIDESymbolDocumentation	sDocumented;
	Ptr<CTextArea>	pEditor;
	CInt32Rect		cBounds;
	CInt32Rect		cLine;
	SInt32Vec2		sPoint;
	size			uiStart;

	HideTip();
	sDocumented.Init();
	if (!FindDocumented(pTab, uiPosition, &sDocumented, &mszTipName, &uiStart))
	{
		sDocumented.Kill();
		return false;
	}
	WriteDocumented(&sDocumented, true, mpTip);
	sDocumented.Kill();
	pEditor = pTab->GetEditor();
	mpTipTab = pTab;
	mpcContent->GetWindow()->Layout();
	pEditor->GetActualBounds(&cBounds);
	pEditor->GetLineBounds(pEditor->FindLine(uiStart), &cLine);
	sPoint.Init(cBounds.GetLeft() + pEditor->GetPositionX(uiStart, false), cBounds.GetTop() + cLine.GetBottom());
	mpTip->Show(sPoint, false);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// For a check's script: what ShowTipAt showed stays wherever the pointer
// is, until it is let go.
//
//////////////////////////////////////////////////////////////////////////
void CIDEQuickDocumentation::HoldTip(bool bHeld)
{
	mbTipHeld = bHeld;
	if (!bHeld)
	{
		HideTip();
	}
}


bool CIDEQuickDocumentation::HideTip(void)
{
	bool	bShown;

	bShown = IsTipShown();
	mpTipTab = NULL;
	mpTip->Hide();
	return bShown;
}


//////////////////////////////////////////////////////////////////////////
//
// The Settings page's: whether a name the pointer rests on has a tool
// tip.  Written with the settings by whoever sets it (CIDEStructure's
// <Editor>).
//
//////////////////////////////////////////////////////////////////////////
void CIDEQuickDocumentation::SetToolTips(bool bToolTips)
{
	mbToolTips = bToolTips;
	if (!bToolTips)
	{
		HideTip();
		mpRestTab = NULL;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// For checking: "Documentation: [Area]" (", kept" once it follows the
// caret, ", scrolled 3" by its lines) with its lines under it, what goes
// somewhere in square brackets; "Tip: [Area] ..." on one line; "none"
// for each that isn't shown.
//
//////////////////////////////////////////////////////////////////////////
void CIDEQuickDocumentation::Print(CChars* pszDest)
{
	CInt32Rect	cLine;
	CChars		szText;
	size		i;

	pszDest->Append("Documentation: ");
	if (IsDocumentationShown())
	{
		pszDest->Append('[');
		pszDest->Append(mszDocumentationName);
		pszDest->Append(mbDocumentationPinned ? "], kept" : "]");
		if ((mpDocumentation->GetScrollPosition() > 0) && mpDocumentation->GetTextArea()->GetLineBounds(0, &cLine))
		{
			pszDest->Append(", scrolled ");
			pszDest->Append((int32)(mpDocumentation->GetScrollPosition() / cLine.GetHeight()));
		}
		szText.Init(mpDocumentation->GetText());
		for (i = masDocumentationLinks.NumElements(); i >= 1; i--)
		{
			szText.Insert(masDocumentationLinks.Get(i - 1)->uiStart + masDocumentationLinks.Get(i - 1)->uiLength, "]");
			szText.Insert(masDocumentationLinks.Get(i - 1)->uiStart, "[");
		}
		szText.Replace("\n", "\n  ");
		pszDest->Append("\n  ");
		pszDest->Append(szText);
		szText.Kill();
	}
	else
	{
		pszDest->Append("none");
	}
	pszDest->Append("\nTip: ");
	if (IsTipShown())
	{
		szText.Init(mpTip->GetText());
		szText.Replace("\n", " | ");
		pszDest->Append('[');
		pszDest->Append(mszTipName);
		pszDest->Append("] ");
		pszDest->Append(szText);
		szText.Kill();
	}
	else
	{
		pszDest->Append("none");
	}
	pszDest->Append('\n');
}


bool CIDEQuickDocumentation::IsDocumentationShown(void) { return mpDocumentationTab.IsNotNull() && mpDocumentation->IsShown(); }


bool CIDEQuickDocumentation::IsTipShown(void) { return mpTipTab.IsNotNull() && mpTip->IsShown(); }


bool CIDEQuickDocumentation::IsToolTips(void) const { return mbToolTips; }
