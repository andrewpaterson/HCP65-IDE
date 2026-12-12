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
#include "IDEQuickDefinition.h"



//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEQuickDefinition::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEQuickDefinition::Class(void)
{
	CIDEFeature::Class();
	M_Pointer(mpDefinitions);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEQuickDefinition::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
// The IDE is closing: the chooser's preview lets go of the edits thread.
//
//////////////////////////////////////////////////////////////////////////
void CIDEQuickDefinition::Detach(void)
{
	if (mpDefinitions.IsNotNull())
	{
		mpDefinitions->Detach();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// View's, with IntelliJ IDEA's key.
//
//////////////////////////////////////////////////////////////////////////
void CIDEQuickDefinition::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->Add("View.QuickDefinition", "Quick Definition", "Control+Shift+I", Ptr<CImageCel>(), this, &CIDEQuickDefinition::ShowQuickDefinition)->SetEnabledCheck(this, &CIDEQuickDefinition::HasEditor);
}


bool CIDEQuickDefinition::HasEditor(void) { return HasActiveTab(); }


//////////////////////////////////////////////////////////////////////////
//
// Quick Definition (Control+Shift+I): the definition of the symbol at the
// caret (its declaration if it has none) and what implements it, in a
// chooser that previews the code of the one selected; Enter goes to it.
// A macro's is its #defines (read from the text in a file the index
// hasn't).
// False, the status line saying so, if there is no symbol there or the
// index has it declared nowhere.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEQuickDefinition::ShowQuickDefinition(void)
{
	CArrayIDETargets	asTargets;
	SIDETarget*			psTarget;
	CChars				szKey;
	CChars				szTitle;
	size				i;
	size				j;
	uint8				uiKind;
	bool				bResult;

	if (!HasEditor())
	{
		return false;
	}
	szKey.Init();
	asTargets.Init();
	if (mpcContent->GetNavigator()->FindCaretSymbol(&szKey, &uiKind))
	{
		mpcContent->GetCodeModel()->FindTarget(szKey.Text(), &asTargets);
		mpcContent->GetCodeModel()->FindImplementations(szKey.Text(), &asTargets);
	}
	else
	{
		psTarget = asTargets.Add();
		psTarget->szKey.Init();
		psTarget->uiKind = 0;
		if (!mpcContent->GetConvertMacro()->FindDefineAtCaret(&szKey, &psTarget->sLocation))
		{
			psTarget->szKey.Kill();
			asTargets.Kill();
			szKey.Kill();
			mpcContent->ShowStatus("There is no symbol at the caret to show the definition of.");
			return false;
		}
		psTarget->szKey.Set(szKey);
	}

	//One place once.
	for (i = asTargets.NumElements(); i > 1; i--)
	{
		psTarget = asTargets.Get(i - 1);
		for (j = 0; j < i - 1; j++)
		{
			if ((asTargets.Get(j)->sLocation.iLine == psTarget->sLocation.iLine) && asTargets.Get(j)->sLocation.szFileName.Equals(psTarget->sLocation.szFileName))
			{
				psTarget->szKey.Kill();
				psTarget->sLocation.szFileName.Kill();
				asTargets.RemoveAt(i - 1);
				break;
			}
		}
	}

	szTitle.Init("Definition of ");
	GetIDEScopedName(szKey.Text(), &szTitle);
	bResult = asTargets.NumElements() > 0;
	if (bResult)
	{
		if (asTargets.NumElements() > 1)
		{
			szTitle.Append("  ");
			szTitle.Append((uint32)asTargets.NumElements());
		}
		if (mpDefinitions.IsNull())
		{
			OMallocHeld<CIDEChooser>(mpDefinitions, mpcContent);
		}
		mpDefinitions->Begin(szTitle.Text(), false, true, NULL);
		mpDefinitions->SetSelectName(true);
		for (i = 0; i < asTargets.NumElements(); i++)
		{
			mpDefinitions->AddTarget(asTargets.Get(i));
		}
		bResult = mpDefinitions->OpenAtCaret();
	}
	else
	{
		szTitle.Insert(0, "No ");
		szTitle.SetChar(3, 'd');
		szTitle.Append(" is known to the index.");
		mpcContent->ShowStatus(szTitle.Text());
	}
	szTitle.Kill();
	KillIDETargets(&asTargets);
	szKey.Kill();
	return bResult;
}
