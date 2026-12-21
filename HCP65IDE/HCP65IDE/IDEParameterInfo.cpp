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
#include "IDEParameterInfo.h"



#define IDE_QUICK_OVERLOADS		12		//The most functions of one name Parameter Info lists.
#define IDE_NO_PARAMETERS		"<no parameters>"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEParameterInfo::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	meInfo = IQI_None;
	msInfo.Init();
	muiInfoOpen = 0;
	mszInfoName.Init();
	muiInfoArgument = 0;
	masOverloads.Init();
	maiBold.Init();
	OTMallocHeld<CInfoPopup>(mpInfoPopup, pcContent->GetWindow(), pcContent->GetTheme(), pcContent->GetCodeFamily());
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEParameterInfo::Class(void)
{
	CIDEFeature::Class();
	M_Pointer(mpInfoPopup);
	U_Enum(meInfo);
	M_Pointer(mpInfoTab);
	U_Data(SIDEEditorPlace, msInfo);
	U_Size(muiInfoOpen);
	U_String(mszInfoName);
	U_Size(muiInfoArgument);
	U_Unknown(CArrayIDESymbolInfos, masOverloads);
	U_Unknown(CArrayInt, maiBold);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEParameterInfo::Free(void)
{
	maiBold.Kill();
	KillIDESymbolInfos(&masOverloads);
	mszInfoName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// View's, with IntelliJ IDEA's keys.
//
//////////////////////////////////////////////////////////////////////////
void CIDEParameterInfo::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->Add("View.ParameterInfo", "Parameter Info", "Control+P", Ptr<CImageCel>(), this, &CIDEParameterInfo::ShowParameterInfo)->SetEnabledCheck(this, &CIDEParameterInfo::HasEditor);
	pCommands->Add("View.TypeInfo", "Type Info", "Control+Shift+P", Ptr<CImageCel>(), this, &CIDEParameterInfo::ShowTypeInfo)->SetEnabledCheck(this, &CIDEParameterInfo::HasEditor);
}


bool CIDEParameterInfo::HasEditor(void) { return HasActiveTab(); }


//////////////////////////////////////////////////////////////////////////
//
// A tab is closing: the popup over its caret's line goes.
//
//////////////////////////////////////////////////////////////////////////
void CIDEParameterInfo::TabClosed(Ptr<CIDEEditorTab> pTab)
{
	if (mpInfoTab == pTab)
	{
		HideInfo();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The popup over the caret's line is taken away.  False if it wasn't
// shown.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEParameterInfo::HideInfo(void)
{
	bool	bShown;

	bShown = (meInfo != IQI_None) && mpInfoPopup->IsShown();
	meInfo = IQI_None;
	mpInfoTab = NULL;
	mpInfoPopup->Hide();
	KillOverloads();
	return bShown;
}


void CIDEParameterInfo::KillOverloads(void)
{
	KillIDESymbolInfos(&masOverloads);
	masOverloads.Init();
	maiBold.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// The popup over the caret's line follows the caret: Type Info goes when
// it moves or the text changes; Parameter Info is worked out again, and
// goes when the caret has left the call.  Either goes with its tab, and
// is forgotten if a press closed it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEParameterInfo::Poll(void)
{
	Ptr<CIDEEditorTab>	pTab;

	if (meInfo == IQI_None)
	{
		return;
	}
	pTab = mpcContent->GetDocuments()->GetActiveTab();
	if (!mpInfoPopup->IsShown() || (pTab != mpInfoTab) || (mpcContent->GetWindow()->GetFocus()->GetFocussedComponent() != pTab->GetEditor()))
	{
		HideInfo();
		return;
	}
	if ((pTab->GetEditor()->GetCaretPosition() == msInfo.uiPosition) && (pTab->GetEditor()->GetChangeCount() == msInfo.uiChanges))
	{
		return;
	}
	if (meInfo == IQI_Type)
	{
		HideInfo();
	}
	else
	{
		UpdateParameterInfo(false);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The popup is put over the line the active editor's caret is on, its
// left at the caret.
//
//////////////////////////////////////////////////////////////////////////
void CIDEParameterInfo::ShowOverCaret(void)
{
	Ptr<CTextArea>	pEditor;
	CInt32Rect		cBounds;
	CInt32Rect		cCaret;
	SInt32Vec2		sPoint;

	mpcContent->GetWindow()->Layout();
	pEditor = mpInfoTab->GetEditor();
	pEditor->GetActualBounds(&cBounds);
	pEditor->GetCaretBounds(&cCaret);
	sPoint.Init(cBounds.GetLeft() + cCaret.GetLeft(), cBounds.GetTop() + cCaret.GetTop());
	mpInfoPopup->Show(sPoint, true);
}


//////////////////////////////////////////////////////////////////////////
//
// Parameter Info (Control+P): the parameters of the call the caret is in.
// False, the status line saying why, if it is in none or what is called
// isn't a function the index has.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEParameterInfo::ShowParameterInfo(void)
{
	if (!HasEditor())
	{
		return false;
	}
	if (meInfo != IQI_None)
	{
		HideInfo();
	}
	return UpdateParameterInfo(true);
}


//////////////////////////////////////////////////////////////////////////
//
// Parameter Info for the call the caret is in, which is known to be of
// the function szKey: as completion knows of the one it has just written,
// whose call the index hasn't seen yet.  Nothing is said if it can't be
// shown.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEParameterInfo::ShowParameterInfoOf(const char* szKey)
{
	if (!HasEditor())
	{
		return false;
	}
	if (meInfo != IQI_None)
	{
		HideInfo();
	}
	return UpdateParameterInfo(false, szKey);
}


//////////////////////////////////////////////////////////////////////////
//
// The call the caret is in is found from the text; if it is the call
// shown already (its bracket where it was, the same name before it) only
// the caret's argument is looked at again, so typing an argument doesn't
// ask the index anything.  Otherwise the function called is the symbol
// its name is, with the others of that name beside it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEParameterInfo::UpdateParameterInfo(bool bSay, const char* szKey)
{
	Ptr<CIDEEditorTab>	pTab;
	Ptr<CTextArea>		pEditor;
	CChars				szFound;
	CChars				szName;
	const char*			szText;
	size				uiNameStart;
	size				uiNameEnd;
	size				uiOpen;
	size				uiArgument;
	size				uiLine;
	uint8				uiKind;
	bool				bFound;

	pTab = mpcContent->GetDocuments()->GetActiveTab();
	pEditor = pTab->GetEditor();
	szText = pEditor->GetText();
	if (!FindIDECall(szText, pEditor->GetCaretPosition(), &uiNameStart, &uiNameEnd, &uiOpen, &uiArgument))
	{
		HideInfo();
		if (bSay)
		{
			mpcContent->ShowStatus("The caret isn't among a call's arguments.");
		}
		return false;
	}

	szName.Init();
	szName.Append(&szText[uiNameStart], uiNameEnd - uiNameStart);
	if ((meInfo != IQI_Parameters) || (mpInfoTab != pTab) || (uiOpen != muiInfoOpen) || !mszInfoName.Equals(szName))
	{
		KillOverloads();
		if (szKey != NULL)
		{
			FindOverloads(szKey);
		}
		else
		{
			mpcContent->GetEditedFiles()->UpdateEditedTabsNow();
			uiLine = pEditor->FindLine(uiNameStart);
			szFound.Init();
			uiKind = 0;
			bFound = mpcContent->GetCodeModel()->GetSymbolAt(pTab->GetFileName(), (int)uiLine, (int)(uiNameStart - pEditor->GetLineStart(uiLine)), &szFound, &uiKind) &&
					 (IsCPPFunctionKind(uiKind));
			if (bFound)
			{
				FindOverloads(szFound.Text());
			}
			szFound.Kill();
		}
		if (masOverloads.NumElements() == 0)
		{
			HideInfo();
			if (bSay)
			{
				szName.Insert(0, "No parameters are known for ");
				szName.Append(": it isn't a function the index has declared.");
				mpcContent->ShowStatus(szName.Text());
			}
			szName.Kill();
			return false;
		}
		mszInfoName.Set(szName);
		muiInfoOpen = uiOpen;
	}
	szName.Kill();

	meInfo = IQI_Parameters;
	mpInfoTab = pTab;
	muiInfoArgument = uiArgument;
	msInfo.uiPosition = pEditor->GetCaretPosition();
	msInfo.uiChanges = pEditor->GetChangeCount();
	ShowParameters();
	ShowOverCaret();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The function szKey and the others of its name that its class (or, with
// no class, its file) declares beside it, in the order they are declared,
// then those its class's using-declarations bring in from its bases
// ("using CBase::Set;"): each one's parameters as they are written.
//
//////////////////////////////////////////////////////////////////////////
void CIDEParameterInfo::FindOverloads(const char* szKey)
{
	CArrayIDELocations	asDeclared;
	CArrayIDELocations	asDefined;
	CArrayChars			aszUsed;
	SIDESymbolInfo*		psInfo;
	SIDELocation*		psLocation;
	CChars				szName;
	CChars				szOtherKey;
	CChars				szOtherName;
	size				i;
	uint8				uiKind;

	psInfo = masOverloads.Add();
	psInfo->Init();
	if (!ReadIDESymbolInfo(mpcContent, szKey, psInfo))
	{
		psInfo->Kill();
		masOverloads.RemoveAt(0);
		return;
	}

	szName.Init();
	GetIDEScopedName(szKey, &szName);
	asDeclared.Init();
	asDefined.Init();
	mpcContent->GetCodeModel()->FindSiblingFunctions(szKey, masOverloads.Get(0)->sPlace.szFileName.Text(), &asDeclared, &asDefined);
	for (i = 0; i < asDeclared.NumElements(); i++)
	{
		psLocation = asDeclared.Get(i);
		szOtherKey.Init();
		szOtherName.Init();
		if (mpcContent->GetCodeModel()->GetSymbolAt(psLocation->szFileName.Text(), psLocation->iLine, psLocation->iColumn, &szOtherKey, &uiKind))
		{
			GetIDEScopedName(szOtherKey.Text(), &szOtherName);
			if (szOtherName.Equals(szName))
			{
				AddOverload(szOtherKey.Text());
			}
		}
		szOtherName.Kill();
		szOtherKey.Kill();
	}
	KillIDELocations(&asDefined);
	KillIDELocations(&asDeclared);
	szName.Kill();

	aszUsed.Init();
	mpcContent->GetCodeModel()->FindUsingFunctions(szKey, &aszUsed);
	for (i = 0; i < aszUsed.NumElements(); i++)
	{
		AddOverload(aszUsed.GetText(i));
	}
	aszUsed.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The function szKey added to the overloads shown, unless it is there
// already or there are as many as are shown.
//
//////////////////////////////////////////////////////////////////////////
void CIDEParameterInfo::AddOverload(const char* szKey)
{
	SIDESymbolInfo*	psInfo;
	size			i;

	if (masOverloads.NumElements() >= IDE_QUICK_OVERLOADS)
	{
		return;
	}
	for (i = 0; i < masOverloads.NumElements(); i++)
	{
		if (masOverloads.Get(i)->szKey.Equals(szKey))
		{
			return;
		}
	}
	psInfo = masOverloads.Add();
	psInfo->Init();
	if (!ReadIDESymbolInfo(mpcContent, szKey, psInfo))
	{
		psInfo->Kill();
		masOverloads.RemoveAt(masOverloads.NumElements() - 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The popup's text: a row for each function, its parameters with commas
// between them (or that it has none), the one the caret's argument is
// given to in the text's colour and the rest dim.
//
//////////////////////////////////////////////////////////////////////////
void CIDEParameterInfo::ShowParameters(void)
{
	SIDESymbolInfo*		psInfo;
	CChars				szText;
	size				i;
	size				j;
	int					iStart;
	int					iLength;

	szText.Init();
	maiBold.ReInit();
	for (i = 0; i < masOverloads.NumElements(); i++)
	{
		psInfo = masOverloads.Get(i);
		if (i > 0)
		{
			szText.Append('\n');
		}
		if (psInfo->aszParameters.NumElements() == 0)
		{
			szText.Append(IDE_NO_PARAMETERS);
		}
		for (j = 0; j < psInfo->aszParameters.NumElements(); j++)
		{
			if (j > 0)
			{
				szText.Append(", ");
			}
			if (j == muiInfoArgument)
			{
				iStart = (int)szText.Length();
				iLength = (int)psInfo->aszParameters.Get(j)->Length();
				maiBold.Add(iStart);
				maiBold.Add(iLength);
			}
			szText.Append(psInfo->aszParameters.Get(j)->Text());
		}
	}
	//The code's family has no bold face: the rest is dim instead.
	mpInfoPopup->SetText(szText.Text());
	if (maiBold.NumElements() > 0)
	{
		mpInfoPopup->AddSpan(0, szText.Length(), mpcContent->GetTheme()->GetColour(TC_DimText));
	}
	for (i = 0; i + 1 < maiBold.NumElements(); i += 2)
	{
		mpInfoPopup->AddSpan((size)maiBold.GetValue(i), (size)maiBold.GetValue(i + 1), mpcContent->GetTheme()->GetColour(TC_Text));
	}
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Type Info (Control+Shift+P): the type of the selected expression, as
// Introduce Variable would declare a variable for it, or with nothing
// selected the type the symbol at the caret is declared with.  Where the
// caret is on no symbol with a type (a call's bracket, an operator, a
// number), the type of the expression it is in, which is the file's
// checked parse: only then.  False, the status line saying so, if none
// gives one.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEParameterInfo::ShowTypeInfo(void)
{
	Ptr<CIDEEditorTab>	pTab;
	SIDEIntroduction	sIntroduction;
	SIDESymbolInfo		sInfo;
	CChars				szType;
	CChars				szKey;
	CChars				szExpression;
	size				uiStart;
	size				uiEnd;
	uint8				uiKind;

	pTab = mpcContent->GetDocuments()->GetActiveTab();
	if (pTab.IsNull())
	{
		return false;
	}
	HideInfo();
	szType.Init();
	if (pTab->GetEditor()->GetSelection(&uiStart, &uiEnd))
	{
		sIntroduction.Init();
		if (mpcContent->GetIntroduceVariable()->FindIntroduction(&sIntroduction))
		{
			szType.Append(sIntroduction.szType);
		}
		sIntroduction.Kill();
	}
	if (szType.Empty())
	{
		szKey.Init();
		sInfo.Init();
		if (mpcContent->GetNavigator()->FindCaretSymbol(&szKey, &uiKind) && ReadIDESymbolInfo(mpcContent, szKey.Text(), &sInfo))
		{
			AppendIDEDeclaredType(&sInfo, &szType);
		}
		sInfo.Kill();
		szKey.Kill();
	}
	if (szType.Empty() && !pTab->GetEditor()->GetSelection(&uiStart, &uiEnd))
	{
		szKey.Init();
		szExpression.Init();
		mpcContent->GetIntroduceVariable()->FindCaretExpressionType(&szExpression, &szType, &szKey);
		szExpression.Kill();
		szKey.Kill();
	}
	if (szType.Empty())
	{
		szType.Kill();
		mpcContent->ShowStatus("No type is known for what is at the caret.");
		return false;
	}

	meInfo = IQI_Type;
	mpInfoTab = pTab;
	msInfo.uiPosition = pTab->GetEditor()->GetCaretPosition();
	msInfo.uiChanges = pTab->GetEditor()->GetChangeCount();
	mpInfoPopup->SetText(szType.Text());
	szType.Kill();
	ShowOverCaret();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// For checking: "Info: parameters" (or "type") with its rows under it,
// the caret's parameter in square brackets; "none" if it isn't shown.
//
//////////////////////////////////////////////////////////////////////////
void CIDEParameterInfo::Print(CChars* pszDest)
{
	CChars	szText;
	size	i;

	pszDest->Append("Info: ");
	if (IsInfoShown())
	{
		pszDest->Append((meInfo == IQI_Parameters) ? "parameters" : "type");
		szText.Init(mpInfoPopup->GetText());
		for (i = maiBold.NumElements(); i >= 2; i -= 2)
		{
			szText.Insert((size)(maiBold.GetValue(i - 2) + maiBold.GetValue(i - 1)), "]");
			szText.Insert((size)maiBold.GetValue(i - 2), "[");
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
	pszDest->Append('\n');
}


bool CIDEParameterInfo::IsInfoShown(void) { return (meInfo != IQI_None) && mpInfoPopup->IsShown(); }
