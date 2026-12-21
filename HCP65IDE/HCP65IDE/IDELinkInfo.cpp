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
#include "IDELinkInfo.h"



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDELinkInfo::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	msLink.Init();
	muiLinkEnd = 0;
	mszLinkName.Init();
	meLinkCursor = NC_Text;
	msAsked.Init();
	msAsked.uiPosition = MAX_SIZE;
	mbLinkHeld = false;
	OTMallocHeld<CInfoPopup>(mpLinkPopup, pcContent->GetWindow(), pcContent->GetTheme(), pcContent->GetCodeFamily());
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDELinkInfo::Class(void)
{
	CIDEFeature::Class();
	M_Pointer(mpLinkPopup);
	M_Pointer(mpLinkTab);
	U_Data(SIDEEditorPlace, msLink);
	U_Size(muiLinkEnd);
	U_String(mszLinkName);
	U_Enum(meLinkCursor);
	M_Pointer(mpAskedTab);
	U_Data(SIDEEditorPlace, msAsked);
	U_Bool(mbLinkHeld);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDELinkInfo::Free(void)
{
	mszLinkName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// With Control held (alone) and the pointer on a character of the active
// editor, the name there is looked up once for each place the pointer
// rests on; otherwise nothing is underlined.
//
//////////////////////////////////////////////////////////////////////////
void CIDELinkInfo::Poll(void)
{
	Ptr<CIDEEditorTab>	pTab;
	Ptr<CTextArea>		pEditor;
	CComponentInput*	pcInput;
	CInt32Rect			cBounds;
	SInt32Vec2			sPointer;
	size				uiPosition;
	bool				bOver;

	if (mbLinkHeld)
	{
		return;
	}
	pTab = mpcContent->GetDocuments()->GetActiveTab();
	pcInput = mpcContent->GetWindow()->GetComponentInput();
	uiPosition = 0;
	bOver = pTab.IsNotNull() && pcInput->IsControl() && !pcInput->IsShift() && !pcInput->IsAlt() && mpcContent->GetWindow()->GetFocus()->IsPointerIn();
	if (bOver)
	{
		pEditor = pTab->GetEditor();
		bOver = mpcContent->GetWindow()->GetFocus()->GetMouseOverComponent() == pEditor;
	}
	if (bOver)
	{
		pEditor->GetActualBounds(&cBounds);
		sPointer = mpcContent->GetWindow()->GetFocus()->GetPointer();
		bOver = pEditor->FindCharacterAt(sPointer.x - cBounds.GetLeft(), sPointer.y - cBounds.GetTop(), &uiPosition);
	}
	if (!bOver)
	{
		ClearLink();
		mpAskedTab = NULL;
		msAsked.uiPosition = MAX_SIZE;
		return;
	}
	if ((mpAskedTab == pTab) && (msAsked.uiPosition == uiPosition) && (msAsked.uiChanges == pEditor->GetChangeCount()))
	{
		return;
	}
	mpAskedTab = pTab;
	msAsked.uiPosition = uiPosition;
	msAsked.uiChanges = pEditor->GetChangeCount();
	if ((mpLinkTab == pTab) && (uiPosition >= msLink.uiPosition) && (uiPosition < muiLinkEnd) && (msLink.uiChanges == pEditor->GetChangeCount()))
	{
		return;
	}
	ShowLinkAt(pTab, uiPosition);
}


//////////////////////////////////////////////////////////////////////////
//
// The name at uiPosition of pTab's text, if it is a symbol the index has
// declared somewhere, is underlined, the pointer is a hand over the
// editor, and its declaration is shown under it with where it is
// declared.  A name the index hasn't that is a macro's shows its #define
// the same way (CIDEConvertMacro::FindDefine).  False, with nothing
// underlined, if it is neither.
//
//////////////////////////////////////////////////////////////////////////
bool CIDELinkInfo::ShowLinkAt(Ptr<CIDEEditorTab> pTab, size uiPosition)
{
	Ptr<CTextArea>	pEditor;
	SIDESymbolInfo	sInfo;
	SIDELocation	sDefine;
	STextRange		sRange;
	CInt32Rect		cBounds;
	CInt32Rect		cLine;
	SInt32Vec2		sPoint;
	CChars			szKey;
	CChars			szText;
	CChars			szName;
	size			uiStart;
	size			uiEnd;
	size			uiLine;
	uint8			uiKind;
	bool			bResult;

	ClearLink();
	pEditor = pTab->GetEditor();
	if (!FindIDENameAt(pEditor->GetText(), uiPosition, &uiStart, &uiEnd))
	{
		return false;
	}
	mpcContent->GetEditedFiles()->UpdateEditedTabsNow();
	uiLine = pEditor->FindLine(uiStart);
	szKey.Init();
	sInfo.Init();
	bResult = mpcContent->GetCodeModel()->GetSymbolAt(pTab->GetFileName(), (int)uiLine, (int)(uiStart - pEditor->GetLineStart(uiLine)), &szKey, &uiKind) &&
			  ReadIDESymbolInfo(mpcContent, szKey.Text(), &sInfo);
	if (!bResult)
	{
		//Not a symbol: a macro, perhaps, whose #define is its declaration.
		szName.Init();
		szName.Append(&pEditor->GetText()[uiStart], uiEnd - uiStart);
		if (mpcContent->GetConvertMacro()->FindDefine(szName.Text(), &sDefine))
		{
			sInfo.szDeclaration.Clear();
			sInfo.szWhere.Clear();
			bResult = mpcContent->GetConvertMacro()->ReadDefineInfo(&sDefine, &sInfo.szDeclaration, &sInfo.szWhere);
			sDefine.szFileName.Kill();
		}
		szName.Kill();
	}
	if (bResult)
	{
		sRange.uiStart = uiStart;
		sRange.uiEnd = uiEnd;
		pEditor->SetHighlightRanges(pTab->GetLinkLayer(IDE_LINK_COLOUR), &sRange, 1);
		meLinkCursor = pEditor->GetCursor();
		pEditor->SetCursor(NC_Hand);
		mpLinkTab = pTab;
		msLink.uiPosition = uiStart;
		muiLinkEnd = uiEnd;
		msLink.uiChanges = pEditor->GetChangeCount();
		mszLinkName.Set("");
		mszLinkName.Append(&pEditor->GetText()[uiStart], uiEnd - uiStart);

		szText.Init(sInfo.szDeclaration);
		szText.Append('\n');
		szText.Append(sInfo.szWhere);
		mpLinkPopup->SetText(szText.Text());
		mpLinkPopup->AddSpan(sInfo.szDeclaration.Length() + 1, sInfo.szWhere.Length(), mpcContent->GetTheme()->GetColour(TC_DimText));
		szText.Kill();

		mpcContent->GetWindow()->Layout();
		pEditor->GetActualBounds(&cBounds);
		pEditor->GetLineBounds(uiLine, &cLine);
		sPoint.Init(cBounds.GetLeft() + pEditor->GetPositionX(uiStart, false), cBounds.GetTop() + cLine.GetBottom());
		mpLinkPopup->Show(sPoint, false);
	}
	sInfo.Kill();
	szKey.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// For a check's script: what ShowLinkAt showed stays though Control isn't
// down, until it is let go.
//
//////////////////////////////////////////////////////////////////////////
void CIDELinkInfo::HoldLink(bool bHeld)
{
	mbLinkHeld = bHeld;
	if (!bHeld)
	{
		ClearLink();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing is underlined, no declaration is shown and the pointer is the
// editor's own shape again.  False if nothing was.
//
//////////////////////////////////////////////////////////////////////////
bool CIDELinkInfo::ClearLink(void)
{
	if (mpLinkTab.IsNull())
	{
		return false;
	}
	mpLinkTab->GetEditor()->ClearHighlightRanges(mpLinkTab->GetLinkLayer(IDE_LINK_COLOUR));
	if (mpLinkTab->GetEditor()->GetCursor() == NC_Hand)
	{
		mpLinkTab->GetEditor()->SetCursor(meLinkCursor);
	}
	mpLinkTab = NULL;
	mpLinkPopup->Hide();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A tab is closing: no link is shown in it, nor asked about.
//
//////////////////////////////////////////////////////////////////////////
void CIDELinkInfo::TabClosed(Ptr<CIDEEditorTab> pTab)
{
	if (mpLinkTab == pTab)
	{
		mpLinkTab = NULL;
		mpLinkPopup->Hide();
	}
	if (mpAskedTab == pTab)
	{
		mpAskedTab = NULL;
		msAsked.uiPosition = MAX_SIZE;
	}
}


static const char* GetIDECursorName(ENativeCursor eCursor)
{
	return (eCursor == NC_Hand) ? "hand" : ((eCursor == NC_Text) ? "text" : ((eCursor == NC_Arrow) ? "arrow" : "other"));
}


//////////////////////////////////////////////////////////////////////////
//
// For checking: "Link: [Area] virtual int Area(void) = 0 | CShape,
// Shape.h:15", "none" if it isn't shown; then "Pointer: hand" while a
// link has the editor's pointer, ", hand over it" with the pointer there
// too.
//
//////////////////////////////////////////////////////////////////////////
void CIDELinkInfo::Print(CChars* pszDest)
{
	Ptr<CIDEEditorTab>	pTab;
	CChars				szText;

	pszDest->Append("Link: ");
	if (IsLinkShown())
	{
		szText.Init(mpLinkPopup->GetText());
		szText.Replace("\n", " | ");
		pszDest->Append('[');
		pszDest->Append(mszLinkName);
		pszDest->Append("] ");
		pszDest->Append(szText);
		szText.Kill();
	}
	else
	{
		pszDest->Append("none");
	}
	//"Pointer: hand" while a link has the editor's pointer, "Pointer: hand, hand over it" with the pointer there too.
	pTab = mpcContent->GetDocuments()->GetActiveTab();
	if (pTab.IsNotNull())
	{
		pszDest->Append("\nPointer: ");
		pszDest->Append(GetIDECursorName(pTab->GetEditor()->GetCursor()));
		if (mpcContent->GetWindow()->GetFocus()->GetMouseOverComponent() == pTab->GetEditor())
		{
			pszDest->Append(", ");
			pszDest->Append(GetIDECursorName(mpcContent->GetWindow()->GetNativeWindow()->GetCursor()));
			pszDest->Append(" over it");
		}
	}
	pszDest->Append('\n');
}


bool CIDELinkInfo::IsLinkShown(void) { return mpLinkTab.IsNotNull() && mpLinkPopup->IsShown(); }
