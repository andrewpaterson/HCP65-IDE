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
#include "BaseLib/Regex.h"
#include "WindowLib/FillContainer.h"
#include "IDEContent.h"
#include "IDETodoPage.h"


//////////////////////////////////////////////////////////////////////////
//
// The page shows the patterns as they are, one on each line.
//
//////////////////////////////////////////////////////////////////////////
void CIDETodoPage::Init(CIDEContent* pcContent, Ptr<CDialog> pDialog)
{
	Ptr<CWindow>	pWindow;
	SDialogLook*	psLook;
	CArrayChars*	paszPatterns;
	Ptr<CLabel>		pLabel;
	CChars			szText;
	size			i;

	PreInit();
	CSettingsPage::Init();
	mpcContent = pcContent;
	mpDialog = pDialog;
	pWindow = pDialog->GetWindow();
	psLook = pDialog->GetLook();

	szText.Init();
	paszPatterns = pcContent->GetTodo()->GetPatterns();
	for (i = 0; i < paszPatterns->NumElements(); i++)
	{
		szText.Append(paszPatterns->GetText(i))->Append('\n');
	}
	OMallocHeld<CCodeEditor>(mpPatterns, pWindow, psLook->pcTheme, pcContent->GetCodeFamily(), szText.Text());
	mpPatterns->SetAlignment(CSH_Stretch, CSV_Stretch);
	szText.Kill();
	pLabel = OMalloc<CLabel>(pWindow, psLook->pcTheme->GetFont(), "Patterns, a regular expression on each line, case not mattering (\\bTODO\\b):");
	pLabel->SetAlignment(CSH_Left, CSV_Top);
	OMallocHeld<CLabel>(mpError, pWindow, psLook->pcTheme->GetFont(), "");
	mpError->SetAlignment(CSH_Left, CSV_Top);

	OMallocHeld<CGridContainer>(mpBody, pWindow);
	mpBody->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpBody->AddComponent(pLabel, 0, 0, 1, 1, 1, 0);
	mpBody->AddComponent(mpPatterns, 0, 1, 1, 1, 1, 1);
	mpBody->AddComponent(mpError, 0, 2, 1, 1, 1, 0);
	mpPatterns->GetChangeEvent()->Add(this, &CIDETodoPage::TextChanged);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDETodoPage::Class(void)
{
	CSettingsPage::Class();
	U_Pointer(mpcContent);
	M_Pointer(mpDialog);
	M_Pointer(mpPatterns);
	M_Pointer(mpError);
	M_Pointer(mpBody);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDETodoPage::Free(void)
{
	if (mpPatterns.IsNotNull())
	{
		mpPatterns->GetChangeEvent()->Remove(this);
	}
	CSettingsPage::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// The patterns typed that are regular expressions, each line's without
// the white space around it; pszError says the first that isn't, empty
// if all are.
//
//////////////////////////////////////////////////////////////////////////
void CIDETodoPage::ReadPatterns(CArrayChars* paszDest, CChars* pszError)
{
	CArrayChars	aszLines;
	CRegex		cRegex;
	CChars*		pszLine;
	size		i;

	aszLines.Init();
	aszLines.Split(mpPatterns->GetTextArea()->GetText(), '\n');
	for (i = 0; i < aszLines.NumElements(); i++)
	{
		pszLine = aszLines.Get(i);
		pszLine->StripWhitespace();
		if (pszLine->Empty())
		{
			continue;
		}
		cRegex.Init();
		if (cRegex.Compile(pszLine->Text(), false))
		{
			paszDest->Add(pszLine->Text());
		}
		else if (pszError->Empty())
		{
			pszError->Append("[")->Append(pszLine->Text())->Append("] isn't a regular expression: ")->Append(cRegex.GetError());
		}
		cRegex.Kill();
	}
	aszLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// As the patterns are typed: the first that isn't a regular expression.
//
//////////////////////////////////////////////////////////////////////////
void CIDETodoPage::TextChanged(void)
{
	CArrayChars	aszPatterns;
	CChars		szError;

	aszPatterns.Init();
	szError.Init();
	ReadPatterns(&aszPatterns, &szError);
	mpError->SetText(szError.Text());
	szError.Kill();
	aszPatterns.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// OK: the patterns that are regular expressions (all of them gone keeps
// what there was), the open editors coloured with them, and the settings
// written.
//
//////////////////////////////////////////////////////////////////////////
void CIDETodoPage::Keep(void)
{
	CArrayChars	aszPatterns;
	CChars		szError;
	size		i;

	aszPatterns.Init();
	szError.Init();
	ReadPatterns(&aszPatterns, &szError);
	if (aszPatterns.NumElements() > 0)
	{
		mpcContent->GetTodo()->SetPatterns(&aszPatterns);
		for (i = 0; i < mpcContent->GetDocuments()->NumTabs(); i++)
		{
			mpcContent->GetDocuments()->GetTab(i)->Recolour(&mpcContent->GetTodo());
		}
		mpcContent->GetSettings()->WriteSettings();
	}
	szError.Kill();
	aszPatterns.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The IDE's checks' edits, as if typed (HCP65_IDE_TODO_EDITS): "clear"
// empties the patterns and "pattern:<regular expression>" adds a line,
// "clear;pattern:\bHACK\b;pattern:\bTODO\b".
//
//////////////////////////////////////////////////////////////////////////
void CIDETodoPage::ApplyEdits(const char* szEdits)
{
	CArrayChars	aszEdits;
	CChars		szText;
	size		i;
	char*		sz;
	const char*	szArgument;

	szText.Init(mpPatterns->GetTextArea()->GetText());
	aszEdits.Init();
	aszEdits.Split(szEdits, ';');
	for (i = 0; i < aszEdits.NumElements(); i++)
	{
		sz = aszEdits.GetText(i);
		if (StringCompare(sz, "clear") == 0)
		{
			szText.Clear();
		}
		else if ((szArgument = FindIDEStepArgument(sz, "pattern:")) != NULL)
		{
			szText.Append(szArgument)->Append('\n');
		}
	}
	aszEdits.Kill();
	mpPatterns->GetTextArea()->SetText(szText.Text());
	szText.Kill();
	TextChanged();
}


bool CIDETodoPage::Save(CObjectWriter* pcFile) { return false; }
bool CIDETodoPage::Load(CObjectReader* pcFile) { return false; }
const char* CIDETodoPage::GetTitle(void) const { return "TODO"; }
Ptr<CComponent> CIDETodoPage::GetBody(void) const { return mpBody; }
Ptr<CComponent> CIDETodoPage::GetFirstEditor(void) const { return mpPatterns; }
