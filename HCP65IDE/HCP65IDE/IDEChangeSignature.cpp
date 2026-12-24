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
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "CppCompilerLib/CPPIndex.h"
#include "BaseLib/TextNavigation.h"
#include "BaseLib/ArrayRecords.h"
#include "CppCompilerLib/CPPNameCharacters.h"
#include "IDEContent.h"
#include "IDERename.h"
#include "IDESafeDelete.h"
#include "IDEIntroduceVariable.h"
#include "IDERenameAssembly.h"
#include "IDEChangeSignatureDialog.h"
#include "IDESignatures.h"
#include "IDEChangeSignature.h"
#include "IDEContextActions.h"




//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsAllTabs(const char* szText, size uiStart, size uiEnd)
{
	size	i;

	for (i = uiStart; i < uiEnd; i++)
	{
		if (szText[i] != '\t')
		{
			return false;
		}
	}
	return uiEnd > uiStart;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDENewParameter::Init(int32 iOldIndex)
{
	iOld = iOldIndex;
	szType.Init();
	szName.Init();
	szDefault.Init();
	bDefaultChanged = false;
	szCallValue.Init();
	aiValueStarts.Init();
	aiValueEnds.Init();
	aiValueParameters.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDENewParameter::Kill(void)
{
	aiValueParameters.Kill();
	aiValueEnds.Kill();
	aiValueStarts.Kill();
	szCallValue.Kill();
	szDefault.Kill();
	szName.Kill();
	szType.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void KillIDENewParameters(CArrayIDENewParameters* pasParameters)
{
	KillRecords(pasParameters);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDESignatureChange::Init(void)
{
	asParameters.Init();
	szName.Init();
	szReturn.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDESignatureChange::Kill(void)
{
	szReturn.Kill();
	szName.Kill();
	KillIDENewParameters(&asParameters);
}


//////////////////////////////////////////////////////////////////////////
//
// A parameter's type for comparing with another however each is written:
// without white space, and with a const that starts it after what it is
// of, as the index's keys have it ("const char*" and "char const *" are
// both "charconst*").
//
//////////////////////////////////////////////////////////////////////////
void NormaliseIDEParameterType(const char* szType, CChars* pszDest)
{
	CChars	szPacked;
	size	i;
	size	uiEnd;
	bool	bConst;

	//A const that starts it is a word of its own as it is written: const_iterator starts with no const.
	for (i = 0; (szType[i] == ' ') || (szType[i] == '\t') || (szType[i] == '\r') || (szType[i] == '\n'); i++)
	{
	}
	bConst = (strncmp(&szType[i], "const", 5) == 0) && !IsAsciiNameCharacter(szType[i + 5]);
	szPacked.Init();
	for (i = 0; szType[i] != '\0'; i++)
	{
		if ((szType[i] != ' ') && (szType[i] != '\t') && (szType[i] != '\r') && (szType[i] != '\n'))
		{
			szPacked.Append(szType[i]);
		}
	}
	if ((strncmp(szPacked.Text(), "const", 5) == 0) && (szPacked.Length() > 5) && !IsAsciiNameCharacter(szPacked.Text()[5]))
	{
		//Nothing before it to be const: "const" alone starts no type.
		pszDest->Append(szPacked);
	}
	else if (bConst)
	{
		for (uiEnd = 5; (uiEnd < szPacked.Length()) && (szPacked.Text()[uiEnd] != '*') && (szPacked.Text()[uiEnd] != '&'); uiEnd++)
		{
		}
		pszDest->AppendSubString(szPacked.Text(), 5, uiEnd);
		pszDest->Append("const");
		pszDest->Append(&szPacked.Text()[uiEnd]);
	}
	else
	{
		pszDest->Append(szPacked);
	}
	szPacked.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mszExtraFile = NULL;
	mpaiExtraStarts = NULL;
	mpaiExtraEnds = NULL;
	mszExtraText = NULL;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::Class(void)
{
	CIDEFeature::Class();
	M_Pointer(mpSignatureDialog);
}


//////////////////////////////////////////////////////////////////////////
//
// Change Signature (Ctrl+F6, as IntelliJ IDEA's), while a symbol is named
// at the caret.
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->AddPosted("Refactor.ChangeSignature", "Change Signature...", "Control+F6", Ptr<CImageCel>(), this, &CIDEChangeSignature::ShowChangeSignature)->SetEnabledCheck(this, &CIDEChangeSignature::CanChangeSignature);
	pCommands->AddPosted("Refactor.UnifyParameterNames", "Unify Parameter Names", "", Ptr<CImageCel>(), this, &CIDEChangeSignature::UnifyNamesQueued)->SetEnabledCheck(this, &CIDEChangeSignature::CanChangeSignature);
}


//////////////////////////////////////////////////////////////////////////
//
// The editors' context menu's Refactor gets Change Signature.
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::AddEditorItems(Ptr<CMenuContainer> pRefactor)
{
	pRefactor->AddItem(mpcContent->GetCommands()->Find("Refactor.ChangeSignature"));
	pRefactor->AddItem(mpcContent->GetCommands()->Find("Refactor.UnifyParameterNames"));
}


//////////////////////////////////////////////////////////////////////////
//
// Show Context Actions: Change Signature is for a function, wherever it
// is named.
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::AddContextActions(SIDECaretContext* psContext)
{
	if (psContext->bFunction)
	{
		psContext->Offer("Refactor.ChangeSignature");
	}
	if (psContext->bFunction && psContext->bParameters && psContext->bDeclared && psContext->bDefined)
	{
		//Declared and defined apart: the two may name its parameters differently.
		psContext->Offer("Refactor.UnifyParameterNames");
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDEChangeSignature::CanChangeSignature(void)
{
	return IsSymbolAtCaret();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a change changes nothing: every parameter kept as it is, in
// its place, and no new name or return type.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEChangeSignature::IsUnchanged(SIDESignature* psSignature, SIDESignatureChange* psChange)
{
	SIDENewParameter*	psNew;
	size				i;

	if (!psChange->szName.Empty() || !psChange->szReturn.Empty() || (psChange->asParameters.NumElements() != psSignature->aszOldTypes.NumElements()))
	{
		return false;
	}
	for (i = 0; i < psChange->asParameters.NumElements(); i++)
	{
		psNew = psChange->asParameters.Get(i);
		if ((psNew->iOld != (int32)i) || !psNew->szType.Empty() || !psNew->szName.Empty() || psNew->bDefaultChanged)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Edits to be made with the next Change, as one edit of the file with
// the change's own (they don't touch): each range of the file's text
// becomes szText.  Introduce Parameter replaces the expression with the
// parameter's name so.  They are forgotten once the change is made.
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::SetExtraEdits(const char* szFileName, CArrayInt* paiStarts, CArrayInt* paiEnds, const char* szText)
{
	mszExtraFile = szFileName;
	mpaiExtraStarts = paiStarts;
	mpaiExtraEnds = paiEnds;
	mszExtraText = szText;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether [uiStart, uiEnd), in the file of the extra edits (bInFile), is
// inside what one of them replaces.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEChangeSignature::IsInExtraOffsets(bool bInFile, size uiStart, size uiEnd)
{
	size	i;

	for (i = 0; bInFile && (i < mpaiExtraStarts->NumElements()); i++)
	{
		if (((size)mpaiExtraStarts->GetValue(i) <= uiStart) && (uiEnd <= (size)mpaiExtraEnds->GetValue(i)))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a place in a file is in a range the extra edits replace.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEChangeSignature::IsInExtraEdits(const char* szFileName, int32 iLine, int32 iColumn)
{
	Ptr<CIDEEditorTab>	pTab;
	const char*			szText;
	size				uiAt;
	size				i;

	if (!mszExtraFile || (StringInsensitiveCompare(mszExtraFile, szFileName) != 0))
	{
		return false;
	}
	pTab = mpcContent->GetDocuments()->FindTab(szFileName);
	szText = pTab.IsNotNull() ? pTab->GetEditor()->GetText() : NULL;
	if (!szText)
	{
		return false;
	}
	uiAt = FindIDETextOffset(szText, iLine, iColumn);
	for (i = 0; i < mpaiExtraStarts->NumElements(); i++)
	{
		if ((uiAt >= (size)mpaiExtraStarts->GetValue(i)) && (uiAt < (size)mpaiExtraEnds->GetValue(i)))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// IntelliJ's Change Signature for the function at the caret: its dialog,
// then, if anything stands in the way of what was asked for, Problems
// Detected, and then the change.  False if nothing was changed.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEChangeSignature::ShowChangeSignature(void)
{
	SIDESignature		sSignature;
	SIDESignatureChange	sChange;
	CArrayChars			aszConflicts;
	CChars				szMessage;
	size				i;
	bool				bResult;

	sSignature.Init();
	if (!mpcContent->GetSignatures()->FindSignature(&sSignature))
	{
		mpcContent->ShowStatus("There is no function at the caret to change the signature of.");
		sSignature.Kill();
		return false;
	}
	if (!sSignature.bChangeable)
	{
		szMessage.Init("Can't change ");
		szMessage.Append(sSignature.szName);
		szMessage.Append("'s signature: ");
		szMessage.Append(sSignature.szWhyNot);
		szMessage.Append(".");
		mpcContent->ShowStatus(szMessage.Text());
		szMessage.Kill();
		sSignature.Kill();
		return false;
	}

	bResult = false;
	OTMallocHeld<CIDEChangeSignatureDialog>(mpSignatureDialog, mpcContent->GetWindow(), mpcContent->GetDialogLook(), this, &sSignature);
	if (mpcContent->GetScript()->GetVariables()->szSignatureEdits != NULL)
	{
		mpSignatureDialog->ApplyEdits(mpcContent->GetScript()->GetVariables()->szSignatureEdits);
	}
	if (mpSignatureDialog->Show())
	{
		sChange.Init();
		mpSignatureDialog->GetChange(&sChange);
		mpSignatureDialog = NULL;
		if (IsUnchanged(&sSignature, &sChange))
		{
			mpcContent->ShowStatus("The signature is as it was: nothing was changed.");
		}
		else
		{
			aszConflicts.Init();
			FindConflicts(&sSignature, &sChange, &aszConflicts);
			for (i = 0; i < aszConflicts.NumElements(); i++)
			{
				mpcContent->GetScript()->PrintConflict(aszConflicts.GetText(i));
			}
			if ((aszConflicts.NumElements() == 0) || mpcContent->GetConflicts()->ShowConflicts(&aszConflicts))
			{
				bResult = Change(&sSignature, &sChange);
			}
			aszConflicts.Kill();
		}
		sChange.Kill();
	}
	mpSignatureDialog = NULL;
	sSignature.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A change to the signature from a written list, for scripting: items
// separated by ; each
//   - an old parameter kept, by its number from 0: "1"; kept and
//     renamed, "1=iCount"; or kept with a new name, type and default
//     value, "1|name|type|default", where an empty name or type keeps
//     it and the default value is kept unless that part is written
//     (written empty, it has none);
//   - a new parameter, "+type|name|call value|default value" (the last
//     two may be empty);
//   - the function's new name, "name=Start", or what it is to return,
//     "return=int";
//   - "-", for no parameters at all.
// A list that names no parameter and has no "-" keeps the parameters as
// they are ("return=void" changes only what is returned).
// False, with why, if it isn't such a list or can't be the signature
// (FindProblem).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEChangeSignature::ParseChange(SIDESignature* psSignature, const char* szSpec, SIDESignatureChange* psDest, CChars* pszProblem)
{
	CChars				szAll;
	CArrayChars			aszItems;
	CArrayChars			aszParts;
	SIDENewParameter*	psNew;
	CChars*				pszItem;
	const char*			szEquals;
	size				i;
	size				j;
	int					iOld;
	bool				bResult;
	bool				bParameters;

	szAll.Init(szSpec);
	aszItems.Init();
	szAll.Split(&aszItems, ';');
	bResult = true;
	bParameters = false;
	for (i = 0; bResult && (i < aszItems.NumElements()); i++)
	{
		pszItem = aszItems.Get(i);
		pszItem->StripWhitespace();
		if (pszItem->Empty())
		{
			continue;
		}
		aszParts.Init();
		pszItem->Split(&aszParts, '|');
		for (j = 0; j < aszParts.NumElements(); j++)
		{
			aszParts.Get(j)->StripWhitespace();
		}
		if (pszItem->StartsWith("name="))
		{
			psDest->szName.Set(&pszItem->Text()[5]);
		}
		else if (pszItem->StartsWith("return="))
		{
			psDest->szReturn.Set(&pszItem->Text()[7]);
		}
		else if (pszItem->Equals("-"))
		{
			bParameters = true;
		}
		else if (pszItem->Text()[0] == '+')
		{
			bParameters = true;
			psNew = psDest->asParameters.Add();
			psNew->Init(-1);
			psNew->szType.Set(&aszParts.GetText(0)[1]);
			psNew->szType.StripWhitespace();
			if (aszParts.NumElements() > 1)
			{
				psNew->szName.Set(aszParts.GetText(1));
			}
			if (aszParts.NumElements() > 2)
			{
				psNew->szCallValue.Set(aszParts.GetText(2));
			}
			if (aszParts.NumElements() > 3)
			{
				psNew->szDefault.Set(aszParts.GetText(3));
			}
		}
		else
		{
			bParameters = true;
			iOld = atoi(pszItem->Text());
			szEquals = strchr(pszItem->Text(), '=');
			if ((pszItem->Text()[0] < '0') || (pszItem->Text()[0] > '9') || (iOld < 0) || ((size)iOld >= psSignature->aszOldTypes.NumElements()))
			{
				pszProblem->Set("The function has no such parameter: ");
				pszProblem->Append(pszItem);
				bResult = false;
			}
			else
			{
				psNew = psDest->asParameters.Add();
				psNew->Init(iOld);
				if (aszParts.NumElements() > 1)
				{
					psNew->szName.Set(aszParts.GetText(1));
					if (aszParts.NumElements() > 2)
					{
						psNew->szType.Set(aszParts.GetText(2));
					}
					if (aszParts.NumElements() > 3)
					{
						psNew->szDefault.Set(aszParts.GetText(3));
						psNew->bDefaultChanged = true;
					}
				}
				else if (szEquals)
				{
					psNew->szName.Set(szEquals + 1);
					psNew->szName.StripWhitespace();
				}
			}
		}
		aszParts.Kill();
	}
	if (bResult && !bParameters)
	{
		for (i = 0; i < psSignature->aszOldTypes.NumElements(); i++)
		{
			psDest->asParameters.Add()->Init((int)i);
		}
	}
	aszItems.Kill();
	szAll.Kill();
	return bResult && !FindProblem(psSignature, psDest, pszProblem);
}


//////////////////////////////////////////////////////////////////////////
//
// Why a change can't be the function's signature, in pszProblem; false
// if it can.  A parameter given twice; a new one without a type or a
// name; a name that isn't one, or two parameters' the same; the
// function's name not a name; nothing to return written for a function
// that returns something.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEChangeSignature::FindProblem(SIDESignature* psSignature, SIDESignatureChange* psChange, CChars* pszProblem)
{
	CArrayChars			aszNames;
	SIDENewParameter*	psNew;
	const char*			szName;
	const char*			szProblem;
	size				i;
	size				j;

	szProblem = NULL;
	aszNames.Init();
	for (i = 0; !szProblem && (i < psChange->asParameters.NumElements()); i++)
	{
		psNew = psChange->asParameters.Get(i);
		for (j = 0; (psNew->iOld >= 0) && (j < i); j++)
		{
			if (psChange->asParameters.Get(j)->iOld == psNew->iOld)
			{
				szProblem = "A parameter is given twice.";
			}
		}
		if ((psNew->iOld < 0) && (psNew->szType.Empty() || psNew->szName.Empty()))
		{
			szProblem = "A new parameter needs a type and a name.";
		}
		szName = (psNew->szName.Empty() && (psNew->iOld >= 0)) ? psSignature->aszOldNames.GetText((size)psNew->iOld) : psNew->szName.Text();
		if (!szProblem && !psNew->szName.Empty() && !IsIDEName(psNew->szName.Text()))
		{
			pszProblem->Set("A parameter's name isn't a name: ");
			pszProblem->Append(psNew->szName);
			aszNames.Kill();
			return true;
		}
		if (!szProblem && (szName[0] != '\0') && aszNames.Contains(szName))
		{
			pszProblem->Set("Two parameters are named ");
			pszProblem->Append(szName);
			pszProblem->Append(".");
			aszNames.Kill();
			return true;
		}
		aszNames.Add(szName);
	}
	aszNames.Kill();
	if (!szProblem && !psChange->szName.Empty() && !IsIDEName(psChange->szName.Text()))
	{
		szProblem = "The function's name isn't a name.";
	}
	if (!szProblem && !psChange->szReturn.Empty() && psSignature->szOldReturn.Empty())
	{
		szProblem = "It is a constructor or a destructor: it returns nothing to change.";
	}
	if (szProblem)
	{
		pszProblem->Set(szProblem);
	}
	return szProblem != NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// What stands in the way of giving the function the new parameters, each
// as a line to show (see the class).  None if nothing does.
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::FindConflicts(SIDESignature* psSignature, SIDESignatureChange* psChange, CArrayChars* paszDest)
{
	CArrayIDENewParameters*	pasNew;
	CIDECodeModel*			pcModel;
	CArrayIDELocations		asLocations;
	SIDESignatureSite*		psSite;
	SIDESignatureCall*		psCall;
	SIDEWrittenParameter*	psWritten;
	SIDENewParameter*		psNew;
	CChars					szLine;
	CChars					szNewTypes;
	CChars					szOther;
	CChars					szPacked;
	const char*				szParameters;
	size					i;
	size					j;
	size					k;
	size					uiUses;
	size					uiOld;
	uint8					uiKind;
	bool					bKept;
	bool					bDefault;
	bool					bAfterDefault;
	bool					bMoved;

	pcModel = mpcContent->GetCodeModel();
	pasNew = &psChange->asParameters;
	uiOld = psSignature->aszOldTypes.NumElements();

	//A parameter taken out that a body still uses, and its arguments that do something.
	for (i = 0; i < uiOld; i++)
	{
		bKept = false;
		for (j = 0; j < pasNew->NumElements(); j++)
		{
			bKept |= (pasNew->Get(j)->iOld == (int32)i);
		}
		if (bKept)
		{
			continue;
		}
		for (j = 0; j < psSignature->apsSites.NumElements(); j++)
		{
			psSite = psSignature->apsSites.GetPtr(j);
			psWritten = (i < psSite->asParameters.NumElements()) ? psSite->asParameters.Get(i) : NULL;
			if (!psSite->bDefinition || !psWritten || psWritten->szKey.Empty())
			{
				continue;
			}
			asLocations.Init();
			pcModel->GetSymbolLocations(psWritten->szKey.Text(), &asLocations, &uiKind);
			uiUses = 0;
			szLine.Init();
			for (k = 0; k < asLocations.NumElements(); k++)
			{
				//A use the extra edits replace (Introduce Parameter's expression) isn't one any more.
				if ((asLocations.Get(k)->uiRole == CPPIR_Reference) && !IsInExtraEdits(asLocations.Get(k)->szFileName.Text(), asLocations.Get(k)->iLine, asLocations.Get(k)->iColumn))
				{
					if (uiUses == 0)
					{
						GetIDEScopedName(psSite->szKey.Text(), &szLine);
						szLine.Append(" still uses the parameter taken out, ");
						szOther.Init();
						GetIDESymbolName(psWritten->szKey.Text(), &szOther);
						szLine.Append(szOther);
						szOther.Kill();
						szLine.Append(", at ");
						AppendIDEPlace(asLocations.Get(k)->szFileName.Text(), asLocations.Get(k)->iLine, &szLine);
					}
					uiUses++;
				}
			}
			if (uiUses > 0)
			{
				if (uiUses > 1)
				{
					AppendIDECount(szLine.Append(" and "), uiUses - 1, " more place", " more places");
				}
				szLine.Append(".");
				paszDest->Add(szLine.Text());
			}
			szLine.Kill();
			KillIDELocations(&asLocations);
		}
		bMoved = false;
		for (j = 0; j < pasNew->NumElements(); j++)
		{
			bMoved |= (pasNew->Get(j)->aiValueParameters.Find((int)i) != ARRAY_ELEMENT_NOT_FOUND);
		}
		for (j = 0; !bMoved && (j < psSignature->apsCalls.NumElements()); j++)
		{
			//An argument a new parameter's value takes in (bMoved) isn't lost.
			psCall = psSignature->apsCalls.GetPtr(j);
			if ((i < psCall->aiEffects.NumElements()) && (psCall->aiEffects.GetValue(i) != 0))
			{
				szLine.Init("The argument taken out of the call at ");
				AppendIDEPlace(psCall->szFileName.Text(), psCall->iLine, &szLine);
				szLine.Append(" does something (a call, an assignment or the like), which goes with it.");
				paszDest->Add(szLine.Text());
				szLine.Kill();
			}
		}
	}

	//Named but not called.  Not by a page's reference: it names the function, and is changed with it if it writes
	//the parameters (EditPageReferences).
	for (i = 0; i < psSignature->asOtherUses.NumElements(); i++)
	{
		if (psSignature->asOtherUses.Get(i)->uiUsage == CPPUT_Documentation)
		{
			continue;
		}
		szLine.Init("It is named without being called at ");
		AppendIDEPlace(psSignature->asOtherUses.Get(i)->szFileName.Text(), psSignature->asOtherUses.Get(i)->iLine, &szLine);
		szLine.Append(" (its address, or a pointer to it): what it is used as there isn't changed.");
		paszDest->Add(szLine.Text());
		szLine.Kill();
	}

	//Its name in the code of a unit that didn't parse: a call or a definition there, if it is one, isn't changed.
	asLocations.Init();
	szOther.Init();
	uiUses = FindUnparsedOccurrences(psSignature->szKey.Text(), &asLocations, &szOther);
	if (uiUses > 0)
	{
		szLine.Init(szOther);
		szLine.Append(" didn't parse and ")->Append((asLocations.NumElements() > 1) && szOther.Contains(" and ") ? "name" : "names")->Append(" it at ");
		AppendIDEPlace(asLocations.Get(0)->szFileName.Text(), asLocations.Get(0)->iLine, &szLine);
		if (uiUses > 1)
		{
			AppendIDECount(szLine.Append(" and "), uiUses - 1, " more place", " more places");
		}
		szLine.Append(": what is there isn't changed.");
		paszDest->Add(szLine.Text());
		szLine.Kill();
	}
	szOther.Kill();
	KillIDELocations(&asLocations);

	//A default value before a parameter without one; a new parameter the calls have no value for.
	bAfterDefault = false;
	for (j = 0; j < pasNew->NumElements(); j++)
	{
		psNew = pasNew->Get(j);
		bDefault = ((psNew->iOld >= 0) && !psNew->bDefaultChanged) ? !psSignature->aszOldDefaults.Get((size)psNew->iOld)->Empty() : !psNew->szDefault.Empty();
		if (bAfterDefault && !bDefault)
		{
			szLine.Init("A parameter with a default value is before one without: ");
			szLine.Append((psNew->iOld >= 0) ? psSignature->aszOldNames.GetText((size)psNew->iOld) : psNew->szName.Text());
			szLine.Append(" needs one, or to come first.");
			paszDest->Add(szLine.Text());
			szLine.Kill();
		}
		bAfterDefault |= bDefault;
		if ((psNew->iOld < 0) && psNew->szCallValue.Empty() && psNew->szDefault.Empty() && (psSignature->apsCalls.NumElements() > 0))
		{
			szLine.Init("No value is given for the new parameter ");
			szLine.Append(psNew->szName);
			szLine.Append(" in the ");
			szLine.Append((uint32)psSignature->apsCalls.NumElements());
			szLine.Append(psSignature->apsCalls.NumElements() == 1 ? " call there is." : " calls there are.");
			paszDest->Add(szLine.Text());
			szLine.Kill();
		}
	}

	//Another function of its name in its scope with the new parameters.
	szNewTypes.Init();
	for (j = 0; j < pasNew->NumElements(); j++)
	{
		psNew = pasNew->Get(j);
		szNewTypes.Append((j > 0) ? "," : "");
		NormaliseIDEParameterType(((psNew->iOld >= 0) && psNew->szType.Empty()) ? psSignature->aszOldTypes.GetText((size)psNew->iOld) : psNew->szType.Text(), &szNewTypes);
	}
	for (i = 0; i < psSignature->aszOverloads.NumElements(); i++)
	{
		if (psSignature->aszOverloads.Get(i)->Equals(psSignature->szKey))
		{
			continue;
		}
		szParameters = strchr(psSignature->aszOverloads.GetText(i), '(');
		if (!szParameters)
		{
			continue;
		}
		szOther.Init(szParameters + 1);
		if (szOther.Contains(")"))
		{
			szOther.SetLength(szOther.Find(")"));
		}
		szPacked.Init();
		NormaliseIDEParameterType(szOther.Text(), &szPacked);
		if (szPacked.Equals(&szNewTypes))
		{
			szLine.Init("There is another ");
			GetIDEScopedName(psSignature->aszOverloads.GetText(i), &szLine);
			szLine.Append(" with these parameters: ");
			szLine.Append(psSignature->aszOverloads.GetText(i));
			szLine.Append(".");
			paszDest->Add(szLine.Text());
			szLine.Kill();
		}
		szPacked.Kill();
		szOther.Kill();
	}
	szNewTypes.Kill();

	//To return nothing, where a call uses what it returns, or a macro makes a return of its body.
	if (psChange->szReturn.Equals("void") && !psSignature->szOldReturn.Equals("void"))
	{
		for (j = 0; j < psSignature->apsSites.NumElements(); j++)
		{
			psSite = psSignature->apsSites.GetPtr(j);
			if (!psSite->bReturnsRead)
			{
				szLine.Init("A macro makes the return at ");
				AppendIDEPlace(psSite->szFileName.Text(), psSite->iUnreadReturn, &szLine);
				szLine.Append(": it still returns something.");
				paszDest->Add(szLine.Text());
				szLine.Kill();
			}
		}
		for (j = 0; j < psSignature->apsCalls.NumElements(); j++)
		{
			psCall = psSignature->apsCalls.GetPtr(j);
			if (psCall->bValueUsed)
			{
				szLine.Init("What it returns is used by the call at ");
				AppendIDEPlace(psCall->szFileName.Text(), psCall->iLine, &szLine);
				szLine.Append(".");
				paszDest->Add(szLine.Text());
				szLine.Kill();
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A declaration's or definition's parameters as they are to be, from
// what it writes now (szText is its file's text): each kept parameter's
// own text, with its name, its type or its default value changed if they
// are to be, and each new one's type and name, with its default value
// where its symbol is first declared (bFirst): an override's declaration
// has it too, for the calls made on its class.  A changed default value
// is written where the parameter had one, or where the symbol is first
// declared if it had none.  With no parameters, "void", as the house
// style writes it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::AppendSiteParameters(SIDESignature* psSignature, SIDESignatureSite* psSite, bool bFirst, CArrayIDENewParameters* pasNew, const char* szText, CChars* pszDest)
{
	SIDENewParameter*		psNew;
	SIDEWrittenParameter*	psWritten;
	SCPPSyntaxRange			sRange;
	CChars					szPart;
	size					uiWritten;
	size					j;

	uiWritten = 0;
	for (j = 0; j < pasNew->NumElements(); j++)
	{
		psNew = pasNew->Get(j);
		if (psNew->iOld >= 0)
		{
			if ((size)psNew->iOld >= psSite->asParameters.NumElements())
			{
				continue;
			}
			psWritten = psSite->asParameters.Get((size)psNew->iOld);
			pszDest->Append((uiWritten > 0) ? ", " : "");

			//Its type and name: what it writes up to its default value, or its new type and its name.
			if (!psNew->szType.Empty())
			{
				pszDest->Append(psNew->szType);
				szPart.Init();
				if (psNew->szName.Empty())
				{
					AppendIDERangeText(szText, &psWritten->sName, &szPart);
				}
				else
				{
					szPart.Append(psNew->szName);
				}
				if (!szPart.Empty())
				{
					pszDest->Append(' ')->Append(szPart);
				}
				szPart.Kill();
			}
			else
			{
				sRange = psWritten->sAll;
				sRange.iEndLine = psWritten->sName.iLine;
				sRange.iEndColumn = psWritten->sName.iColumn;
				AppendIDERangeText(szText, &sRange, pszDest);
				if (psNew->szName.Empty() || !psWritten->bName)
				{
					AppendIDERangeText(szText, &psWritten->sName, pszDest);
				}
				else
				{
					pszDest->Append(psNew->szName);
				}
				sRange = psWritten->sAll;
				sRange.iLine = psWritten->sName.iEndLine;
				sRange.iColumn = psWritten->sName.iEndColumn;
				sRange.iEndLine = psWritten->sDefault.iLine;
				sRange.iEndColumn = psWritten->sDefault.iColumn;
				szPart.Init();
				AppendIDERangeText(szText, &sRange, &szPart);
				szPart.StripWhitespace();
				pszDest->Append(szPart);
				szPart.Kill();
			}

			//Its default value.
			if (!psNew->bDefaultChanged)
			{
				if (psWritten->bDefault)
				{
					pszDest->Append(' ');
					AppendIDERangeText(szText, &psWritten->sDefault, pszDest);
				}
			}
			else if (!psNew->szDefault.Empty() && (psWritten->bDefault || (bFirst && psSignature->aszOldDefaults.Get((size)psNew->iOld)->Empty())))
			{
				pszDest->Append(" = ")->Append(psNew->szDefault);
			}
		}
		else
		{
			pszDest->Append((uiWritten > 0) ? ", " : "");
			pszDest->Append(psNew->szType)->Append(' ')->Append(psNew->szName);
			if (bFirst && !psNew->szDefault.Empty())
			{
				pszDest->Append(" = ")->Append(psNew->szDefault);
			}
		}
		uiWritten++;
	}
	if (uiWritten == 0)
	{
		pszDest->Append("void");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The function as its first declaration would say it with a change
// made, on one line, for showing: "int CBrush::Mix(int iBlue, int iRed)".
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::AppendNewSignature(SIDESignature* psSignature, SIDESignatureChange* psChange, CChars* pszDest)
{
	SIDENewParameter*	psNew;
	const char*			szText;
	size				uiScope;
	size				j;

	szText = psChange->szReturn.Empty() ? psSignature->szOldReturn.Text() : psChange->szReturn.Text();
	if (szText[0] != '\0')
	{
		pszDest->Append(szText)->Append(' ');
	}
	if (psChange->szName.Empty())
	{
		pszDest->Append(psSignature->szName);
	}
	else
	{
		uiScope = psSignature->szName.Length() - psSignature->szOldName.Length();
		pszDest->AppendSubString(psSignature->szName.Text(), 0, uiScope);
		pszDest->Append(psChange->szName);
	}
	pszDest->Append('(');
	for (j = 0; j < psChange->asParameters.NumElements(); j++)
	{
		psNew = psChange->asParameters.Get(j);
		pszDest->Append((j > 0) ? ", " : "");
		pszDest->Append(((psNew->iOld >= 0) && psNew->szType.Empty()) ? psSignature->aszOldTypes.GetText((size)psNew->iOld) : psNew->szType.Text());
		szText = ((psNew->iOld >= 0) && psNew->szName.Empty()) ? psSignature->aszOldNames.GetText((size)psNew->iOld) : psNew->szName.Text();
		if (szText[0] != '\0')
		{
			pszDest->Append(' ')->Append(szText);
		}
		szText = ((psNew->iOld >= 0) && !psNew->bDefaultChanged) ? psSignature->aszOldDefaults.GetText((size)psNew->iOld) : psNew->szDefault.Text();
		if (szText[0] != '\0')
		{
			pszDest->Append(" = ")->Append(szText);
		}
	}
	if (psChange->asParameters.NumElements() == 0)
	{
		pszDest->Append("void");
	}
	pszDest->Append(')');
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an argument's text can go into an expression as it is: a name,
// or names joined by . and -> ("pcCalc->miScale"), with no operator that
// could bind to what is round it.
//
//////////////////////////////////////////////////////////////////////////
static bool IsIDESimpleArgument(const char* szArgument)
{
	size	i;

	if (szArgument[0] == '\0')
	{
		return false;
	}
	for (i = 0; szArgument[i] != '\0'; i++)
	{
		if ((szArgument[i] == '-') && (szArgument[i + 1] == '>'))
		{
			i++;
		}
		else if (!IsAsciiNameCharacter(szArgument[i]) && (szArgument[i] != '.'))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The calls' argument ranges (with their calls' indexes) put in order of
// their length, the shortest first: a call inside another's arguments is
// before it.
//
//////////////////////////////////////////////////////////////////////////
static void SortIDECallsBySize(CArrayInt* paiStarts, CArrayInt* paiEnds, CArrayInt* paiOrder)
{
	size	i;
	size	j;
	int		iStart;
	int		iEnd;
	int		iOrder;

	for (i = 1; i < paiStarts->NumElements(); i++)
	{
		iStart = paiStarts->GetValue(i);
		iEnd = paiEnds->GetValue(i);
		iOrder = paiOrder->GetValue(i);
		for (j = i; (j > 0) && (paiEnds->GetValue(j - 1) - paiStarts->GetValue(j - 1) > iEnd - iStart); j--)
		{
			paiStarts->SetValue(j, paiStarts->GetValue(j - 1));
			paiEnds->SetValue(j, paiEnds->GetValue(j - 1));
			paiOrder->SetValue(j, paiOrder->GetValue(j - 1));
		}
		paiStarts->SetValue(j, iStart);
		paiEnds->SetValue(j, iEnd);
		paiOrder->SetValue(j, iOrder);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The text of psRange of szText, with the edits of pasInner that are in
// it made (NULL for none): the outermost of them, an edit inside one
// taken being already in its text.  A call's arguments as they are once
// a rename in them, or a call in them, is made (before, the two edits
// overlapped: Fact(n - 1) with n renamed iN became Fact(iNn - 1)).
//
//////////////////////////////////////////////////////////////////////////
static void AppendIDEEditedRangeText(const char* szText, SCPPSyntaxRange* psRange, CArrayIDETextEdits* pasInner, CChars* pszDest)
{
	SIDETextEdit*	psEdit;
	SIDETextEdit*	psNext;
	size			uiStart;
	size			uiEnd;
	size			uiAt;
	size			i;

	FindIDERangeOffsets(szText, psRange, &uiStart, &uiEnd);
	uiAt = uiStart;
	while (pasInner)
	{
		psNext = NULL;
		for (i = 0; i < pasInner->NumElements(); i++)
		{
			psEdit = pasInner->Get(i);
			if ((psEdit->uiStart >= uiAt) && (psEdit->uiEnd <= uiEnd) && (!psNext || (psEdit->uiStart < psNext->uiStart) || ((psEdit->uiStart == psNext->uiStart) && (psEdit->uiEnd > psNext->uiEnd))))
			{
				psNext = psEdit;
			}
		}
		if (!psNext)
		{
			break;
		}
		pszDest->AppendSubString(szText, uiAt, psNext->uiStart);
		pszDest->Append(psNext->szText);
		uiAt = (psNext->uiEnd > uiAt) ? psNext->uiEnd : uiAt;
		if (psNext->uiEnd == psNext->uiStart)
		{
			//An insert: what follows it is next, past it.
			if (uiAt >= uiEnd)
			{
				break;
			}
			pszDest->Append(szText[uiAt]);
			uiAt++;
		}
	}
	if (uiEnd > uiAt)
	{
		pszDest->AppendSubString(szText, uiAt, uiEnd);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An edit of [uiStart, uiEnd) kept as one to be made inside a call's
// arguments, not as one of the file's edits.
//
//////////////////////////////////////////////////////////////////////////
static void AddIDEInnerEdit(CArrayIDETextEdits* pasInner, size uiStart, size uiEnd, const char* szText)
{
	SIDETextEdit*	psEdit;

	psEdit = pasInner->Add();
	psEdit->uiStart = uiStart;
	psEdit->uiEnd = uiEnd;
	psEdit->szText.Init(szText);
}


//////////////////////////////////////////////////////////////////////////
//
// The index of the range of paiStarts and paiEnds that [uiStart, uiEnd)
// is inside (and is not), MAX_SIZE if none.
//
//////////////////////////////////////////////////////////////////////////
static size FindIDEOuterRange(size uiStart, size uiEnd, CArrayInt* paiStarts, CArrayInt* paiEnds)
{
	size	i;

	for (i = 0; i < paiStarts->NumElements(); i++)
	{
		if (((size)paiStarts->GetValue(i) <= uiStart) && (uiEnd <= (size)paiEnds->GetValue(i)) && !(((size)paiStarts->GetValue(i) == uiStart) && ((size)paiEnds->GetValue(i) == uiEnd)))
		{
			return i;
		}
	}
	return MAX_SIZE;
}


//////////////////////////////////////////////////////////////////////////
//
// A new parameter's value in one call: its szCallValue, with the call's
// argument for each old parameter it names put in (aiValueStarts), in
// brackets if it is more than a name; a parameter the call leaves to its
// default value has that.
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::AppendCallValue(SIDESignature* psSignature, SIDESignatureCall* psCall, SIDENewParameter* psNew, const char* szText, CArrayIDETextEdits* pasInner, CChars* pszDest)
{
	CChars	szArgument;
	size	uiAt;
	size	uiParameter;
	size	i;

	uiAt = 0;
	for (i = 0; i < psNew->aiValueStarts.NumElements(); i++)
	{
		pszDest->AppendSubString(psNew->szCallValue.Text(), uiAt, (size)psNew->aiValueStarts.GetValue(i));
		uiParameter = (size)psNew->aiValueParameters.GetValue(i);
		szArgument.Init();
		if (uiParameter < psCall->asArguments.NumElements())
		{
			AppendIDEEditedRangeText(szText, psCall->asArguments.Get(uiParameter), pasInner, &szArgument);
		}
		else if (uiParameter < psSignature->aszOldDefaults.NumElements())
		{
			szArgument.Append(psSignature->aszOldDefaults.GetText(uiParameter));
		}
		szArgument.StripWhitespace();
		if (IsIDESimpleArgument(szArgument.Text()))
		{
			pszDest->Append(szArgument);
		}
		else
		{
			pszDest->Append('(')->Append(szArgument)->Append(')');
		}
		szArgument.Kill();
		uiAt = (size)psNew->aiValueEnds.GetValue(i);
	}
	pszDest->Append(&psNew->szCallValue.Text()[uiAt]);
}


//////////////////////////////////////////////////////////////////////////
//
// A call's arguments as they are to be, from what it writes now: each
// kept parameter's argument, each new one's value.  An argument the call
// left to a default value, and a new parameter with no value given, are
// left out while nothing follows them; where an argument follows one,
// its default value is written (the first declaration's, or the new
// parameter's), and so it is where the parameter is to have no default
// value any more.  Arguments past the function's parameters (a variadic
// function's) stay at the end.
//
// The call's layout is kept: what was
// before its first argument and after its last, and before each
// argument it keeps what was before it (its comma, and a new line if it
// started one); ", " before the others.  So a call none of whose
// arguments change is written as it was.
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::AppendCallArguments(SIDESignature* psSignature, SIDESignatureCall* psCall, CArrayIDENewParameters* pasNew, const char* szText, CArrayIDETextEdits* pasInner, CChars* pszDest)
{
	CArrayChars			aszArguments;
	CArrayInt			aiGiven;
	CArrayInt			aiWritten;
	SIDENewParameter*	psNew;
	CChars				szArgument;
	size				uiOld;
	size				uiLast;
	size				uiWritten;
	size				uiStart;
	size				uiEnd;
	size				uiFrom;
	size				j;

	aszArguments.Init();
	aiGiven.Init();
	aiWritten.Init();
	uiOld = psSignature->aszOldTypes.NumElements();
	for (j = 0; j < pasNew->NumElements(); j++)
	{
		psNew = pasNew->Get(j);
		szArgument.Init();
		if ((psNew->iOld >= 0) && ((size)psNew->iOld < psCall->asArguments.NumElements()))
		{
			AppendIDEEditedRangeText(szText, psCall->asArguments.Get((size)psNew->iOld), pasInner, &szArgument);
			aiGiven.Add(1);
			aiWritten.Add(psNew->iOld);
		}
		else if (psNew->iOld >= 0)
		{
			//Left to its default value: it still is, unless the parameter is to have none.
			szArgument.Append(psSignature->aszOldDefaults.GetText((size)psNew->iOld));
			aiGiven.Add((psNew->bDefaultChanged && psNew->szDefault.Empty()) ? 1 : 0);
			aiWritten.Add(-1);
		}
		else if (!psNew->szCallValue.Empty())
		{
			AppendCallValue(psSignature, psCall, psNew, szText, pasInner, &szArgument);
			aiGiven.Add(1);
			aiWritten.Add(-1);
		}
		else
		{
			szArgument.Append(psNew->szDefault);
			aiGiven.Add(0);
			aiWritten.Add(-1);
		}
		aszArguments.Add(szArgument.Text());
		szArgument.Kill();
	}
	for (j = uiOld; j < psCall->asArguments.NumElements(); j++)
	{
		szArgument.Init();
		AppendIDEEditedRangeText(szText, psCall->asArguments.Get(j), pasInner, &szArgument);
		aszArguments.Add(szArgument.Text());
		aiGiven.Add(1);
		aiWritten.Add((int)j);
		szArgument.Kill();
	}

	//Up to the last that is given.
	uiLast = 0;
	for (j = 0; j < aiGiven.NumElements(); j++)
	{
		if (aiGiven.GetValue(j) != 0)
		{
			uiLast = j + 1;
		}
	}
	uiWritten = psCall->asArguments.NumElements();
	if ((uiLast > 0) && (uiWritten > 0))
	{
		//What was before its first argument: a new line, where its arguments start on one.
		uiFrom = FindIDETextOffset(szText, psCall->sArguments.iLine, psCall->sArguments.iColumn);
		FindIDERangeOffsets(szText, psCall->asArguments.Get(0), &uiStart, &uiEnd);
		pszDest->AppendSubString(szText, uiFrom, uiStart);
	}
	for (j = 0; j < uiLast; j++)
	{
		if ((j > 0) && (aiWritten.GetValue(j) > 0) && ((size)aiWritten.GetValue(j) < uiWritten))
		{
			FindIDERangeOffsets(szText, psCall->asArguments.Get((size)aiWritten.GetValue(j) - 1), &uiStart, &uiFrom);
			FindIDERangeOffsets(szText, psCall->asArguments.Get((size)aiWritten.GetValue(j)), &uiStart, &uiEnd);
			pszDest->AppendSubString(szText, uiFrom, uiStart);
		}
		else if (j > 0)
		{
			pszDest->Append(", ");
		}
		pszDest->Append(aszArguments.GetText(j));
	}
	if ((uiLast > 0) && (uiWritten > 0))
	{
		//And after its last: the new line before a ) on a line of its own.
		FindIDERangeOffsets(szText, psCall->asArguments.Get(uiWritten - 1), &uiStart, &uiFrom);
		uiEnd = FindIDETextOffset(szText, psCall->sArguments.iEndLine, psCall->sArguments.iEndColumn);
		pszDest->AppendSubString(szText, uiFrom, uiEnd);
	}
	aiWritten.Kill();
	aiGiven.Kill();
	aszArguments.Kill();
}


void CIDEChangeSignature::UnifyNamesQueued(void) { UnifyNames(); }


//////////////////////////////////////////////////////////////////////////
//
// Unify Parameter Names, for the function at the caret: its parameters
// are named in every declaration and definition as they are named where
// the caret is (the declaration's names taken by the definition, or the
// definition's by the declaration; the first declaration's, from a call),
// and a definition's body names them so too.  It is Change Signature with
// nothing changed but the names.  The status says what was done, or that
// they are the same already.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEChangeSignature::UnifyNames(CChars* pszStatus)
{
	SIDESignature			sSignature;
	SIDESignatureChange		sChange;
	SIDESignatureSite*		psSite;
	SIDESignatureSite*		psModel;
	SIDEWrittenParameter*	psWritten;
	SIDENewParameter*		psNew;
	Ptr<CIDEEditorTab>		pTab;
	CTextFile				cFile;
	CArrayChars				aszNames;
	CChars					szName;
	CChars					szMessage;
	const char*				szText;
	size					uiLength;
	size					uiDifferent;
	size					i;
	size					j;
	int						iLine;
	int						iColumn;
	uint8					uiRole;
	bool					bResult;

	sSignature.Init();
	if (!mpcContent->GetSignatures()->FindSignature(&sSignature) || !sSignature.bChangeable || (sSignature.apsSites.NumElements() == 0))
	{
		szMessage.Init(sSignature.szWhyNot.Empty() ? "There is no function at the caret." : "Can't unify its parameters' names: ");
		szMessage.Append(sSignature.szWhyNot)->Append(sSignature.szWhyNot.Empty() ? "" : ".");
		mpcContent->ShowStatus(szMessage.Text(), pszStatus);
		szMessage.Kill();
		sSignature.Kill();
		return false;
	}

	//The declaration or definition the caret is on, whose names the others take: the first declaration, from elsewhere.
	psModel = sSignature.apsSites.GetPtr(0);
	pTab = mpcContent->GetDocuments()->GetActiveTab();
	if (pTab.IsNotNull() && mpcContent->GetDocuments()->FindSymbolPlace(&iLine, &iColumn, &uiRole))
	{
		for (i = 0; i < sSignature.apsSites.NumElements(); i++)
		{
			psSite = sSignature.apsSites.GetPtr(i);
			if ((psSite->iLine == iLine) && (StringInsensitiveCompare(psSite->szFileName.Text(), pTab->GetFileName()) == 0) && psSite->szKey.Equals(sSignature.szKey.Text()))
			{
				psModel = psSite;
			}
		}
	}

	//Its names, and how many of the others' differ.
	aszNames.Init();
	uiDifferent = 0;
	for (i = 0; i <= sSignature.apsSites.NumElements(); i++)
	{
		//The one whose names they are first, then each of the others.
		psSite = (i == 0) ? psModel : sSignature.apsSites.GetPtr(i - 1);
		if ((i > 0) && (psSite == psModel))
		{
			continue;
		}
		cFile.Init();
		if (mpcContent->GetDocuments()->GetFileText(psSite->szFileName.Text(), &cFile, &szText, &uiLength))
		{
			for (j = 0; j < psSite->asParameters.NumElements(); j++)
			{
				psWritten = psSite->asParameters.Get(j);
				szName.Init();
				if (psWritten->bName)
				{
					szName.AppendSubString(szText, FindIDETextOffset(szText, psWritten->sName.iLine, psWritten->sName.iColumn), FindIDETextOffset(szText, psWritten->sName.iEndLine, psWritten->sName.iEndColumn));
				}
				if (psSite == psModel)
				{
					aszNames.Add(szName.Text());
				}
				else if ((j < aszNames.NumElements()) && !aszNames.Get(j)->Empty() && !szName.Empty() && !szName.Equals(aszNames.GetText(j)))
				{
					uiDifferent++;
				}
				szName.Kill();
			}
		}
		cFile.Kill();
	}

	bResult = uiDifferent > 0;
	if (!bResult)
	{
		szMessage.Init("The parameters of ");
		szMessage.Append(sSignature.szName)->Append(" have the same names wherever it is declared and defined.");
		mpcContent->ShowStatus(szMessage.Text(), pszStatus);
		szMessage.Kill();
	}
	else
	{
		sChange.Init();
		for (i = 0; i < sSignature.aszOldTypes.NumElements(); i++)
		{
			psNew = sChange.asParameters.Add();
			psNew->Init((int32)i);
			if ((i < aszNames.NumElements()) && !aszNames.Get(i)->Empty())
			{
				psNew->szName.Set(aszNames.GetText(i));
			}
		}
		szMessage.Init();
		bResult = Change(&sSignature, &sChange, &szMessage);
		sChange.Kill();
		if (bResult || szMessage.Empty())
		{
			szMessage.Kill();
			szMessage.Init(bResult ? "Unified the names of " : "Couldn't unify the names of ");
			szMessage.Append(sSignature.szName)->Append("'s parameters");
			if (bResult)
			{
				AppendIDECount(szMessage.Append(": "), uiDifferent, " was named differently, and is as it is named here now.", " were named differently, and are as they are named here now.");
			}
			else
			{
				szMessage.Append('.');
			}
		}
		mpcContent->ShowStatus(szMessage.Text(), pszStatus);
		szMessage.Kill();
	}
	aszNames.Kill();
	sSignature.Kill();
	return bResult;
}


//A Change Signature as it is made: the files it changes, the assembly's labels and where the function's name goes.
struct SIDESignatureEditing
{
	SIDESignature*			psSignature;
	SIDESignatureChange*	psChange;
	CArrayIDENewParameters*	pasNew;				//The new parameters.
	CArrayChars				aszFiles;			//The files changed, each opened.
	bool					bLabels;			//The assembly names the functions by labels:
	CArrayChars				aszOldLabels;		//the W65C816's as they were,
	CArrayChars				aszOtherOldLabels;	//and the 65C64's.
	size					uiLabels;			//The labels changed.
	size					uiName;				//Where the function's name is once the edits are made, if it is renamed.
	bool					bNameFound;			//It was found, and then that Rename renamed it.
	CArrayChars				aszNotes;			//What is left for the user where it now returns nothing (FindReturnNotes),
	CArrayChars				aszNoteFiles;		//the file each is about,
	CArrayInt				aiNotePlaces;		//where in the file's text as it was,
	CArrayInt				aiNoteLines;		//and its line
	CArrayInt				aiNoteColumns;		//and column (from 0) once the edits are made (PlaceNotes): -1 until then.
	bool					bTypes;				//The parameters' types change: a page's reference that writes them is written again.
	size					uiPages;			//The pages' references written again.
	bool					bListed;			//A parameter is renamed, moved or taken out: a description's list of them is too.
	size					uiLists;			//The descriptions' lists written again.

	void	Init(SIDESignature* psSignature, SIDESignatureChange* psChange);
	void	Kill(void);
	void	AddNote(const char* szFileName, size uiPlace, const char* szNote);
};


//What Change Signature does in one file: its edits, and its calls' arguments, which edits inside them are made in.
struct SIDESignatureFile
{
	const char*			szFileName;
	const char*			szText;				//Its editor's text.
	CIDETextEdits*		pcEdits;
	CArrayInt			aiCallStarts;		//Where its calls' arguments are,
	CArrayInt			aiCallEnds;
	CArrayInt			aiOrder;			//and which calls they are (in the signature's apsCalls).
	CArrayIDETextEdits	asInner;			//Edits inside a call's arguments, made in its new arguments.
	bool				bInExtra;			//Introduce Parameter's text to replace is in it.
	CArrayInt			aiGoneStarts;		//What its returns gave that is taken out (EditSiteReturns): a parameter
	CArrayInt			aiGoneEnds;			//renamed there isn't.

	void	Init(const char* szFileName, const char* szText, CIDETextEdits* pcEdits);
	void	Kill(void);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDESignatureEditing::Init(SIDESignature* psSignature, SIDESignatureChange* psChange)
{
	this->psSignature = psSignature;
	this->psChange = psChange;
	pasNew = &psChange->asParameters;
	aszFiles.Init();
	bLabels = false;
	aszOldLabels.Init();
	aszOtherOldLabels.Init();
	uiLabels = 0;
	uiName = 0;
	bNameFound = false;
	aszNotes.Init();
	aszNoteFiles.Init();
	aiNotePlaces.Init();
	aiNoteLines.Init();
	aiNoteColumns.Init();
	bTypes = false;
	uiPages = 0;
	bListed = false;
	uiLists = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDESignatureEditing::Kill(void)
{
	aiNoteColumns.Kill();
	aiNoteLines.Kill();
	aiNotePlaces.Kill();
	aszNoteFiles.Kill();
	aszNotes.Kill();
	aszOtherOldLabels.Kill();
	aszOldLabels.Kill();
	aszFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A note about uiPlace of a file's text as it is before the edits.
//
//////////////////////////////////////////////////////////////////////////
void SIDESignatureEditing::AddNote(const char* szFileName, size uiPlace, const char* szNote)
{
	aszNotes.Add(szNote);
	aszNoteFiles.Add(szFileName);
	aiNotePlaces.Add((int)uiPlace);
	aiNoteLines.Add(-1);
	aiNoteColumns.Add(-1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDESignatureFile::Init(const char* szFileName, const char* szText, CIDETextEdits* pcEdits)
{
	this->szFileName = szFileName;
	this->szText = szText;
	this->pcEdits = pcEdits;
	aiCallStarts.Init();
	aiCallEnds.Init();
	aiOrder.Init();
	asInner.Init();
	bInExtra = false;
	aiGoneStarts.Init();
	aiGoneEnds.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDESignatureFile::Kill(void)
{
	size	i;

	for (i = 0; i < asInner.NumElements(); i++)
	{
		asInner.Get(i)->szText.Kill();
	}
	aiGoneEnds.Kill();
	aiGoneStarts.Kill();
	asInner.Kill();
	aiOrder.Kill();
	aiCallEnds.Kill();
	aiCallStarts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The function given the new parameters, whatever stands in the way:
// every declaration's and definition's parameters, every call's
// arguments, and a renamed parameter's uses in each definition's body,
// each file as one edit of its editor (opened, not shown, if it isn't
// open) and all of them as one undo group.  Nothing is saved.  False if a
// file couldn't be opened; nothing is changed then.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEChangeSignature::Change(SIDESignature* psSignature, SIDESignatureChange* psChange, CChars* pszStatus)
{
	SIDESignatureEditing	sEditing;
	bool					bOpened;
	bool					bOverlap;

	sEditing.Init(psSignature, psChange);
	sEditing.bTypes = ChangesTypes(psSignature, psChange);
	sEditing.bListed = ChangesListed(psSignature, psChange);
	KeepFirstNames(psSignature, sEditing.pasNew);
	ReadOldLabels(&sEditing);
	bOpened = OpenSignatureFiles(&sEditing, pszStatus);
	bOverlap = false;
	if (bOpened)
	{
		FindReturnNotes(&sEditing);
		//One undo group, ended on every path below.
		mpcContent->GetEdit()->BeginUndoGroup();
		bOverlap = !MakeSignatureEdits(&sEditing);
		if (!bOverlap)
		{
			ChangeSignatureLabels(&sEditing);
			RenameChanged(&sEditing);
		}
		mpcContent->GetEdit()->EndUndoGroup();
		if (!bOverlap)
		{
			ShowNotes(&sEditing);
		}
		ShowSignatureChangedStatus(&sEditing, bOverlap, pszStatus);
	}
	sEditing.Kill();
	mszExtraFile = NULL;
	return bOpened && !bOverlap;
}


//////////////////////////////////////////////////////////////////////////
//
// A parameter that is kept, and not renamed, has the first
// declaration's name in every declaration and definition from now on:
// where one called it something else, it and its uses there are
// renamed.
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::KeepFirstNames(SIDESignature* psSignature, CArrayIDENewParameters* pasNew)
{
	SIDENewParameter*	psNew;
	size				i;

	for (i = 0; i < pasNew->NumElements(); i++)
	{
		psNew = pasNew->Get(i);
		if ((psNew->iOld >= 0) && psNew->szName.Empty() && ((size)psNew->iOld < psSignature->aszOldNames.NumElements()))
		{
			psNew->szName.Set(psSignature->aszOldNames.GetText((size)psNew->iOld));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The labels the assembly names them by, as they are now: both
// processors', whatever is selected.  bLabels only if the assembly
// writes one of them, as only then are their new ones found.
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::ReadOldLabels(SIDESignatureEditing* psEditing)
{
	psEditing->bLabels = mpcContent->GetRenameAssembly()->HasAssembly();
	if (psEditing->bLabels)
	{
		mpcContent->GetRenameAssembly()->FindLabels(psEditing->psSignature, CBuildConfiguration::GetToolchainTarget(BT_W65C816), false, &psEditing->aszOldLabels);
		mpcContent->GetRenameAssembly()->FindLabels(psEditing->psSignature, CBuildConfiguration::GetToolchainTarget(BT_65C64), false, &psEditing->aszOtherOldLabels);
		psEditing->bLabels = mpcContent->GetRenameAssembly()->IsAnyLabelWritten(&psEditing->aszOldLabels, &psEditing->aszOtherOldLabels);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every file's editor first: nothing is changed unless all can be.
// False, said, if one couldn't be opened.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEChangeSignature::OpenSignatureFiles(SIDESignatureEditing* psEditing, CChars* pszStatus)
{
	SIDESignature*		psSignature;
	Ptr<CIDEEditorTab>	pTab;
	CChars				szMessage;
	const char*			szFileName;
	size				i;
	size				uiCode;
	bool				bOpened;

	psSignature = psEditing->psSignature;
	bOpened = true;
	uiCode = psSignature->apsSites.NumElements() + psSignature->apsCalls.NumElements();
	for (i = 0; bOpened && (i < uiCode + psSignature->asOtherUses.NumElements()); i++)
	{
		if (i >= uiCode)
		{
			//A page whose reference, or a description whose list of the parameters, is to be written again.
			if ((!psEditing->bTypes && !psEditing->bListed) || (psSignature->asOtherUses.Get(i - uiCode)->uiUsage != CPPUT_Documentation))
			{
				continue;
			}
			szFileName = psSignature->asOtherUses.Get(i - uiCode)->szFileName.Text();
		}
		else
		{
			szFileName = (i < psSignature->apsSites.NumElements()) ? psSignature->apsSites.GetPtr(i)->szFileName.Text() : psSignature->apsCalls.GetPtr(i - psSignature->apsSites.NumElements())->szFileName.Text();
		}
		if (psEditing->aszFiles.ContainsIgnoreCase(szFileName))
		{
			continue;
		}
		pTab = mpcContent->GetDocuments()->OpenFileTab(szFileName, false);
		bOpened = pTab.IsNotNull();
		if (bOpened)
		{
			psEditing->aszFiles.Add(szFileName);
		}
		else if (i >= uiCode)
		{
			//A page that can't be opened keeps its reference as it was: the code is still changed.
			bOpened = true;
		}
		else
		{
			szMessage.Init("Change Signature stopped: ");
			mpcContent->GetPaths()->AppendShown(&szMessage, szFileName);
			szMessage.Append(" couldn't be opened.");
			mpcContent->ShowStatus(szMessage.Text(), pszStatus);
			szMessage.Kill();
		}
	}
	return bOpened;
}


//////////////////////////////////////////////////////////////////////////
//
// Each file's edits worked out, then every file's made only if none
// overlap (CIDETextEdits::Replace): a renamed parameter in a call's
// arguments, a call in another's, would otherwise be garbled.  False
// if they overlap, when nothing is changed.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEChangeSignature::MakeSignatureEdits(SIDESignatureEditing* psEditing)
{
	CArrayTemplatePtr<CIDETextEdits>	apcEdits;
	CIDETextEdits*						pcEdits;
	Ptr<CTextArea>						pEditor;
	size								uiFile;
	bool								bOverlap;

	apcEdits.Init();
	for (uiFile = 0; uiFile < psEditing->aszFiles.NumElements(); uiFile++)
	{
		pEditor = mpcContent->GetDocuments()->FindTab(psEditing->aszFiles.GetText(uiFile))->GetEditor();
		pcEdits = NewMalloc<CIDETextEdits>();
		pcEdits->Init();
		apcEdits.Add(pcEdits);
		EditSignatureFile(psEditing, psEditing->aszFiles.GetText(uiFile), pEditor->GetText(), pcEdits);
	}

	bOverlap = false;
	for (uiFile = 0; uiFile < apcEdits.NumElements(); uiFile++)
	{
		bOverlap = bOverlap || apcEdits.GetPtr(uiFile)->HasOverlap();
	}
	for (uiFile = 0; uiFile < apcEdits.NumElements(); uiFile++)
	{
		pcEdits = apcEdits.GetPtr(uiFile);
		if (!bOverlap)
		{
			pcEdits->Apply(mpcContent->GetDocuments()->FindTab(psEditing->aszFiles.GetText(uiFile))->GetEditor());
		}
		pcEdits->Kill();
		free(pcEdits);
	}
	apcEdits.Kill();
	return !bOverlap;
}


//////////////////////////////////////////////////////////////////////////
//
// A file's edits worked out: Introduce Parameter's, each declaration's
// and definition's, then the calls'; and where each one's name is once
// they are made.
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::EditSignatureFile(SIDESignatureEditing* psEditing, const char* szFileName, const char* szText, CIDETextEdits* pcEdits)
{
	SIDESignature*		psSignature;
	SIDESignatureSite*	psSite;
	SIDESignatureFile	sFile;
	size				i;

	psSignature = psEditing->psSignature;
	sFile.Init(szFileName, szText, pcEdits);
	FindCallArguments(psSignature, &sFile);
	EditExtraRanges(&sFile);
	for (i = 0; i < psSignature->apsSites.NumElements(); i++)
	{
		psSite = psSignature->apsSites.GetPtr(i);
		if (StringInsensitiveCompare(psSite->szFileName.Text(), szFileName) == 0)
		{
			EditSite(psEditing, psSite, &sFile);
		}
	}
	EditCalls(psEditing, &sFile);
	EditPageReferences(psEditing, &sFile);
	EditParameterLists(psEditing, &sFile);
	sFile.Kill();
	FindNewNamePlaces(psEditing, szFileName, szText, pcEdits);
	PlaceNotes(psEditing, szFileName, szText, pcEdits);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the change gives the function other parameter types, in order:
// one taken out, added, moved, or given another type.  Its key in the
// index changes then, and so does a page's reference that writes them.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEChangeSignature::ChangesTypes(SIDESignature* psSignature, SIDESignatureChange* psChange)
{
	SIDENewParameter*	psNew;
	size				i;

	if (psChange->asParameters.NumElements() != psSignature->aszOldTypes.NumElements())
	{
		return true;
	}
	for (i = 0; i < psChange->asParameters.NumElements(); i++)
	{
		psNew = psChange->asParameters.Get(i);
		if ((psNew->iOld != (int32)i) || !psNew->szType.Empty())
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a page's reference writes the function's parameters, if it does:
// between the ( just after its name (psLocation is the name's place in
// the page) and the ) that closes it.  [`CShape::Init(int)`] does,
// [`CShape::Init`] doesn't.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEChangeSignature::FindPageParameters(const char* szText, SIDELocation* psLocation, size* puiStart, size* puiEnd)
{
	size	uiAt;
	int32	iDepth;

	uiAt = FindIDETextOffset(szText, psLocation->iLine, psLocation->iColumn) + (size)psLocation->iLength;
	if (szText[uiAt] != '(')
	{
		return false;
	}
	*puiStart = uiAt + 1;
	iDepth = 0;
	for (; (szText[uiAt] != '\0') && (szText[uiAt] != '\n') && (szText[uiAt] != '`'); uiAt++)
	{
		if (szText[uiAt] == '(')
		{
			iDepth++;
		}
		else if (szText[uiAt] == ')')
		{
			iDepth--;
			if (iDepth == 0)
			{
				*puiEnd = uiAt;
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The pages' references in this file that write the function's
// parameters, written with the new ones' types (each kept one's as the
// first declaration writes it, unless it is given another), where they
// change.
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::EditPageReferences(SIDESignatureEditing* psEditing, SIDESignatureFile* psFile)
{
	SIDESignature*		psSignature;
	SIDELocation*		psLocation;
	SIDENewParameter*	psNew;
	CChars				szTypes;
	size				uiStart;
	size				uiEnd;
	size				i;
	size				j;

	psSignature = psEditing->psSignature;
	for (i = 0; psEditing->bTypes && (i < psSignature->asOtherUses.NumElements()); i++)
	{
		psLocation = psSignature->asOtherUses.Get(i);
		if ((psLocation->uiUsage != CPPUT_Documentation) || (StringInsensitiveCompare(psLocation->szFileName.Text(), psFile->szFileName) != 0) ||
			!FindPageParameters(psFile->szText, psLocation, &uiStart, &uiEnd))
		{
			continue;
		}
		szTypes.Init();
		for (j = 0; j < psEditing->pasNew->NumElements(); j++)
		{
			psNew = psEditing->pasNew->Get(j);
			szTypes.Append((j > 0) ? ", " : "");
			szTypes.Append(((psNew->iOld >= 0) && psNew->szType.Empty()) ? psSignature->aszOldTypes.GetText((size)psNew->iOld) : psNew->szType.Text());
		}
		psFile->pcEdits->Replace(uiStart, uiEnd, szTypes.Text());
		psEditing->uiPages++;
		szTypes.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the change renames, moves or takes out a parameter the
// function has: a description's list of them follows it.  An added one
// isn't listed (the list is of the parameters worth explaining).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEChangeSignature::ChangesListed(SIDESignature* psSignature, SIDESignatureChange* psChange)
{
	SIDENewParameter*	psNew;
	size				i;
	int32				iNext;

	iNext = 0;
	for (i = 0; i < psChange->asParameters.NumElements(); i++)
	{
		psNew = psChange->asParameters.Get(i);
		if (psNew->iOld < 0)
		{
			continue;
		}
		if ((psNew->iOld != iNext) || (!psNew->szName.Empty() && !psNew->szName.Equals(psSignature->aszOldNames.GetText((size)psNew->iOld))))
		{
			return true;
		}
		iNext++;
	}
	return (size)iNext != psSignature->aszOldNames.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// A line of a description's list of a function's parameters, "- `pCel`:
// ..." (or "* "), its name from *puiStart to *puiEnd; false for any
// other line.
//
//////////////////////////////////////////////////////////////////////////
static bool FindListedParameter(const char* szLine, size* puiStart, size* puiEnd)
{
	size	uiAt;

	if (((szLine[0] != '-') && (szLine[0] != '*')) || (szLine[1] != ' ') || (szLine[2] != '`'))
	{
		return false;
	}
	uiAt = 3;
	while (IsIdentifierCharacter(szLine[uiAt]))
	{
		uiAt++;
	}
	if ((uiAt == 3) || (szLine[uiAt] != '`') || (szLine[uiAt + 1] != ':'))
	{
		return false;
	}
	*puiStart = 3;
	*puiEnd = uiAt;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The descriptions' lists of the function's parameters in this file:
// each under a ### heading naming it, written again with the new names in
// the new order, those taken out gone.
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::EditParameterLists(SIDESignatureEditing* psEditing, SIDESignatureFile* psFile)
{
	SIDELocation*	psLocation;
	size			uiLine;
	size			i;

	for (i = 0; psEditing->bListed && (i < psEditing->psSignature->asOtherUses.NumElements()); i++)
	{
		psLocation = psEditing->psSignature->asOtherUses.Get(i);
		if ((psLocation->uiUsage != CPPUT_Documentation) || (StringInsensitiveCompare(psLocation->szFileName.Text(), psFile->szFileName) != 0))
		{
			continue;
		}
		uiLine = FindIDETextOffset(psFile->szText, psLocation->iLine, 0);
		if ((strncmp(&psFile->szText[uiLine], "### [`", 6) == 0) && EditParameterList(psEditing, psFile, uiLine))
		{
			psEditing->uiLists++;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The list of the function's parameters in the section whose heading
// starts at uiSection, up to the next heading: its items (a bullet line
// and the indented lines after it) written again, each old parameter's
// in its new place with its new name.  True if it changed; a list naming
// something that isn't a parameter is left (the site's build reports
// it).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEChangeSignature::EditParameterList(SIDESignatureEditing* psEditing, SIDESignatureFile* psFile, size uiSection)
{
	const char*			szText;
	CArrayInt			aiItemStarts;
	CArrayInt			aiItemEnds;
	CArrayInt			aiItemNames;
	CChars				szList;
	SIDENewParameter*	psNew;
	size				uiLine;
	size				uiStart;
	size				uiEnd;
	size				uiListEnd;
	size				uiOld;
	size				i;
	size				j;
	int					iOld;
	bool				bChanged;

	szText = psFile->szText;
	aiItemStarts.Init();
	aiItemEnds.Init();
	aiItemNames.Init();
	uiListEnd = 0;
	iOld = 0;
	uiLine = FindIDENextLine(szText, uiSection);
	while ((szText[uiLine] != '\0') && (szText[uiLine] != '#') && (iOld >= 0))
	{
		if (FindListedParameter(&szText[uiLine], &uiStart, &uiEnd))
		{
			uiOld = psEditing->psSignature->aszOldNames.GetIndex(&szText[uiLine + uiStart], uiEnd - uiStart);
			iOld = (uiOld == ARRAY_ELEMENT_NOT_FOUND) ? -1 : (int)uiOld;
			//noinspection RepeatedExpression: an item's start and its parameter, one value each to two arrays read side by side.
			aiItemStarts.Add((int)uiLine);
			aiItemNames.Add(iOld);
			for (uiLine = FindIDENextLine(szText, uiLine); CTextNavigation::IsSpaceOrTab(szText[uiLine]); uiLine = FindIDENextLine(szText, uiLine))
			{
			}
			aiItemEnds.Add((int)uiLine);
			uiListEnd = uiLine;
			continue;
		}
		if (aiItemStarts.NumElements() > 0)
		{
			break;
		}
		uiLine = FindIDENextLine(szText, uiLine);
	}

	bChanged = false;
	if ((iOld >= 0) && (aiItemStarts.NumElements() > 0))
	{
		szList.Init();
		for (i = 0; i < psEditing->pasNew->NumElements(); i++)
		{
			psNew = psEditing->pasNew->Get(i);
			j = (psNew->iOld < 0) ? ARRAY_ELEMENT_NOT_FOUND : aiItemNames.Find(psNew->iOld);
			if (j == ARRAY_ELEMENT_NOT_FOUND)
			{
				continue;
			}
			uiStart = (size)aiItemStarts.GetValue(j);
			FindListedParameter(&szText[uiStart], &uiLine, &uiEnd);
			szList.AppendSubString(&szText[uiStart], 0, uiLine);
			szList.Append(psNew->szName.Empty() ? psEditing->psSignature->aszOldNames.GetText((size)psNew->iOld) : psNew->szName.Text());
			szList.AppendSubString(&szText[uiStart + uiEnd], 0, (size)aiItemEnds.GetValue(j) - uiStart - uiEnd);
		}
		uiStart = (size)aiItemStarts.GetValue(0);
		bChanged = (szList.Length() != uiListEnd - uiStart) || (strncmp(szList.Text(), &szText[uiStart], szList.Length()) != 0);
		if (bChanged)
		{
			psFile->pcEdits->Replace(uiStart, uiListEnd, szList.Text());
		}
		szList.Kill();
	}
	aiItemNames.Kill();
	aiItemEnds.Kill();
	aiItemStarts.Kill();
	return bChanged;
}


//////////////////////////////////////////////////////////////////////////
//
// Where this file's calls' arguments are: an edit inside them is made in
// the call's new arguments, not as one of its own, as the two would
// overlap.
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::FindCallArguments(SIDESignature* psSignature, SIDESignatureFile* psFile)
{
	SIDESignatureCall*	psCall;
	size				i;

	for (i = 0; i < psSignature->apsCalls.NumElements(); i++)
	{
		psCall = psSignature->apsCalls.GetPtr(i);
		if (StringInsensitiveCompare(psCall->szFileName.Text(), psFile->szFileName) == 0)
		{
			psFile->aiCallStarts.Add((int)FindIDETextOffset(psFile->szText, psCall->sArguments.iLine, psCall->sArguments.iColumn));
			psFile->aiCallEnds.Add((int)FindIDETextOffset(psFile->szText, psCall->sArguments.iEndLine, psCall->sArguments.iEndColumn));
			psFile->aiOrder.Add((int)i);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Introduce Parameter's: what it replaces is written so, a call or a
// rename in it not at all.
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::EditExtraRanges(SIDESignatureFile* psFile)
{
	size	uiStart;
	size	uiEnd;
	size	i;

	psFile->bInExtra = mszExtraFile && (StringInsensitiveCompare(mszExtraFile, psFile->szFileName) == 0);
	for (i = 0; psFile->bInExtra && (i < mpaiExtraStarts->NumElements()); i++)
	{
		uiStart = (size)mpaiExtraStarts->GetValue(i);
		uiEnd = (size)mpaiExtraEnds->GetValue(i);
		if (FindIDEOuterRange(uiStart, uiEnd, &psFile->aiCallStarts, &psFile->aiCallEnds) != MAX_SIZE)
		{
			AddIDEInnerEdit(&psFile->asInner, uiStart, uiEnd, mszExtraText);
		}
		else
		{
			psFile->pcEdits->Replace(uiStart, uiEnd, mszExtraText);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A declaration or definition in the file changed: its parameters, what
// it returns, and a renamed parameter where its body uses it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::EditSite(SIDESignatureEditing* psEditing, SIDESignatureSite* psSite, SIDESignatureFile* psFile)
{
	const char*	szText;
	CChars		szNew;

	szText = psFile->szText;
	szNew.Init();
	AppendSiteParameters(psEditing->psSignature, psSite, psSite->bFirst, psEditing->pasNew, szText, &szNew);
	psFile->pcEdits->Replace(FindIDETextOffset(szText, psSite->sParameters.iLine, psSite->sParameters.iColumn), FindIDETextOffset(szText, psSite->sParameters.iEndLine, psSite->sParameters.iEndColumn), szNew.Text());
	szNew.Kill();
	if (!psEditing->psChange->szReturn.Empty() && psSite->bReturn)
	{
		ChangeSiteReturn(psEditing->psChange, psSite, psFile);
		if (psEditing->psChange->szReturn.Equals("void") && !psEditing->psSignature->szOldReturn.Equals("void"))
		{
			EditSiteReturns(psSite, psFile);
		}
	}
	RenameSiteParameters(psEditing, psSite, psFile);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the text from uiStart to uiEnd is spaces and tabs only (or
// nothing).
//
//////////////////////////////////////////////////////////////////////////
static bool IsAllBlanks(const char* szText, size uiStart, size uiEnd)
{
	size	i;

	for (i = uiStart; i < uiEnd; i++)
	{
		if ((szText[i] != ' ') && (szText[i] != '\t'))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A definition that is to return nothing: its body's returns of
// something written again (see the class).  What a return gave stays
// where it is in the text, so an edit inside it (a call's arguments)
// is still made; only what is around it is changed.  A return on a line
// of its own has what replaces it on lines of their own, at its
// indentation, and braces round them where it was all an if or a loop
// ran; one that shares its line stays on it.
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::EditSiteReturns(SIDESignatureSite* psSite, SIDESignatureFile* psFile)
{
	SIDESignatureReturn*	psReturn;
	const char*				szText;
	CChars					szIndent;
	CChars					szOuter;
	CChars					szOpen;
	CChars					szMiddle;
	CChars					szClose;
	const char*				szUnit;
	size					uiStart;
	size					uiEnd;
	size					uiValue;
	size					uiValueEnd;
	size					uiLeft;
	size					uiLeftEnd;
	size					uiRight;
	size					uiRightEnd;
	size					uiLine;
	size					uiFrom;
	size					uiBefore;
	size					k;
	size					i;
	bool					bLines;
	bool					bWrap;

	szText = psFile->szText;
	for (i = 0; i < psSite->asReturns.NumElements(); i++)
	{
		psReturn = psSite->asReturns.Get(i);
		FindIDERangeOffsets(szText, &psReturn->sStatement, &uiStart, &uiEnd);
		FindIDERangeOffsets(szText, &psReturn->sValue, &uiValue, &uiValueEnd);
		k = SkipIDEWhiteSpace(szText, uiValueEnd);
		if ((uiEnd <= uiValueEnd) && (szText[k] == ';'))
		{
			uiEnd = k + 1;
		}
		uiLine = FindSourceLineStart(szText, uiStart);
		bLines = IsAllBlanks(szText, uiLine, uiStart);
		szIndent.Init();
		if (bLines)
		{
			szIndent.AppendSubString(szText, uiLine, uiStart);
		}
		szUnit = (szIndent.Empty() || (szIndent.Text()[szIndent.Length() - 1] == '\t')) ? "\t" : "    ";
		szOuter.Init(szIndent);
		if (szOuter.EndsWith(szUnit))
		{
			szOuter.RemoveFromEnd(strlen(szUnit));
		}
		bWrap = !psReturn->bInBlock && (psReturn->uiShape != IDE_RETURN_PLAIN);

		//What goes before what it gave, and after it.
		szOpen.Init();
		szMiddle.Init();
		szClose.Init(";");
		uiFrom = uiStart;
		if (bWrap && bLines)
		{
			uiFrom = uiLine;
			szOpen.Append(szOuter)->Append("{\n")->Append(szIndent);
		}
		else if (bWrap)
		{
			szOpen.Append("{ ");
		}
		if ((psReturn->uiShape == IDE_RETURN_AND) || (psReturn->uiShape == IDE_RETURN_OR))
		{
			//"if (a)" and "if (!(a))"; with a in brackets already, "if (a)" and "if (!(a))" of them.
			if (psReturn->bLeftBracketed)
			{
				szOpen.Append((psReturn->uiShape == IDE_RETURN_AND) ? "if " : "if (!");
				szMiddle.Append((psReturn->uiShape == IDE_RETURN_AND) ? "" : ")");
			}
			else
			{
				szOpen.Append((psReturn->uiShape == IDE_RETURN_AND) ? "if (" : "if (!(");
				szMiddle.Append((psReturn->uiShape == IDE_RETURN_AND) ? ")" : "))");
			}
			if (bLines)
			{
				szMiddle.Append("\n")->Append(szIndent)->Append("{\n")->Append(szIndent)->Append(szUnit);
				szClose.Append("\n")->Append(szIndent)->Append("}");
			}
			else
			{
				szMiddle.Append(" { ");
				szClose.Append(" }");
			}
		}
		if (!psReturn->bLast)
		{
			if (bLines)
			{
				szClose.Append("\n")->Append(szIndent)->Append("return;");
			}
			else
			{
				szClose.Append(" return;");
			}
		}
		if (bWrap && bLines)
		{
			szClose.Append("\n")->Append(szOuter)->Append("}");
		}
		else if (bWrap)
		{
			szClose.Append(" }");
		}

		if (psReturn->uiShape == IDE_RETURN_PLAIN)
		{
			psFile->aiGoneStarts.Add((int)uiValue);
			psFile->aiGoneEnds.Add((int)uiValueEnd);
			if (!psReturn->bLast)
			{
				//"return;"
				psFile->pcEdits->Replace(uiStart + strlen("return"), uiEnd - 1, "");
			}
			else if (bLines && IsAllBlanks(szText, uiEnd, FindIDELineEnd(szText, uiEnd)))
			{
				//Its line goes, and the empty lines before it, which would be left before the body's }.
				uiFrom = uiLine;
				for (;;)
				{
					if (uiFrom == 0)
					{
						break;
					}
					uiBefore = FindSourceLineStart(szText, uiFrom - 1);
					if (!IsAllBlanks(szText, uiBefore, FindIDELineEnd(szText, uiBefore)))
					{
						break;
					}
					uiFrom = uiBefore;
				}
				psFile->pcEdits->Replace(uiFrom, FindIDENextLine(szText, uiEnd), "");
			}
			else
			{
				psFile->pcEdits->Replace(uiStart, uiEnd, "");
			}
		}
		else if (psReturn->uiShape == IDE_RETURN_EFFECTS)
		{
			psFile->pcEdits->Replace(uiFrom, uiValue, szOpen.Text());
			psFile->pcEdits->Replace(uiValueEnd, uiEnd, szClose.Text());
		}
		else
		{
			FindIDERangeOffsets(szText, &psReturn->sLeft, &uiLeft, &uiLeftEnd);
			FindIDERangeOffsets(szText, &psReturn->sRight, &uiRight, &uiRightEnd);
			psFile->pcEdits->Replace(uiFrom, uiLeft, szOpen.Text());
			psFile->pcEdits->Replace(uiLeftEnd, uiRight, szMiddle.Text());
			psFile->pcEdits->Replace(uiRightEnd, uiEnd, szClose.Text());
		}
		szClose.Kill();
		szMiddle.Kill();
		szOpen.Kill();
		szOuter.Kill();
		szIndent.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What is left for the user where the function is to return nothing,
// found before the edits are made: the variables of each body that its
// returns alone read, and the comments above its declarations and
// definitions that say what it returns.  Shown after the change.
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::FindReturnNotes(SIDESignatureEditing* psEditing)
{
	SIDESignature*		psSignature;
	SIDESignatureSite*	psSite;
	Ptr<CIDEEditorTab>	pTab;
	size				i;

	psSignature = psEditing->psSignature;
	if (!psEditing->psChange->szReturn.Equals("void") || psSignature->szOldReturn.Equals("void"))
	{
		return;
	}
	for (i = 0; i < psSignature->apsSites.NumElements(); i++)
	{
		psSite = psSignature->apsSites.GetPtr(i);
		pTab = mpcContent->GetDocuments()->FindTab(psSite->szFileName.Text());
		if (pTab.IsNotNull() && psSite->bReturn)
		{
			FindLocalsLeftAssigned(psEditing, psSite, pTab->GetEditor()->GetText());
			FindReturnComment(psEditing, psSite, pTab->GetEditor()->GetText());
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The body's own variables that only what its returns gave read, where
// that is taken out: each is left assigned and never read, which the
// Analyse command's UnusedLocal would say next.
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::FindLocalsLeftAssigned(SIDESignatureEditing* psEditing, SIDESignatureSite* psSite, const char* szText)
{
	CIDECodeModel*			pcModel;
	SIDESignatureReturn*	psReturn;
	CArrayIDELocations		asLocations;
	SIDELocation*			psLocation;
	CArrayChars				aszKeys;
	CChars					szKey;
	CChars					szNote;
	size					uiBody;
	size					uiBodyEnd;
	size					uiValue;
	size					uiValueEnd;
	size					uiAt;
	size					uiName;
	size					uiPlace;
	size					uiDeclared;
	size					i;
	size					j;
	size					k;
	int32					iLine;
	int32					iColumn;
	uint8					uiKind;
	bool					bLocal;
	bool					bRead;
	bool					bGone;

	if (!psSite->bDefinition || !psSite->bBody)
	{
		return;
	}
	pcModel = mpcContent->GetCodeModel();
	FindIDERangeOffsets(szText, &psSite->sBody, &uiBody, &uiBodyEnd);
	aszKeys.Init();
	for (i = 0; i < psSite->asReturns.NumElements(); i++)
	{
		psReturn = psSite->asReturns.Get(i);
		if (psReturn->uiShape != IDE_RETURN_PLAIN)
		{
			continue;
		}
		FindIDERangeOffsets(szText, &psReturn->sValue, &uiValue, &uiValueEnd);
		for (uiAt = uiValue; uiAt < uiValueEnd; uiAt = (uiName > uiAt) ? uiName : uiAt + 1)
		{
			uiName = FindIDENameEnd(szText, uiAt);
			if ((uiName == uiAt) || ((szText[uiAt] >= '0') && (szText[uiAt] <= '9')))
			{
				continue;
			}
			FindIDELineColumn(szText, uiAt, &iLine, &iColumn);
			szKey.Init();
			if (pcModel->GetSymbolAt(psSite->szFileName.Text(), iLine, iColumn, &szKey, &uiKind) && (uiKind == CPPSK_Variable) && !aszKeys.Contains(szKey.Text()))
			{
				aszKeys.Add(szKey.Text());
			}
			szKey.Kill();
		}
	}

	for (i = 0; i < aszKeys.NumElements(); i++)
	{
		asLocations.Init();
		pcModel->GetSymbolLocations(aszKeys.GetText(i), &asLocations, &uiKind);
		bLocal = false;
		bRead = false;
		uiDeclared = uiBody;
		for (j = 0; j < asLocations.NumElements(); j++)
		{
			psLocation = asLocations.Get(j);
			if (StringInsensitiveCompare(psLocation->szFileName.Text(), psSite->szFileName.Text()) != 0)
			{
				bRead = true;
				continue;
			}
			uiPlace = FindIDETextOffset(szText, psLocation->iLine, psLocation->iColumn);
			if (psLocation->uiRole != CPPIR_Reference)
			{
				if (!bLocal && (uiPlace >= uiBody) && (uiPlace < uiBodyEnd))
				{
					bLocal = true;
					uiDeclared = uiPlace;
				}
				continue;
			}
			bGone = false;
			for (k = 0; k < psSite->asReturns.NumElements(); k++)
			{
				psReturn = psSite->asReturns.Get(k);
				FindIDERangeOffsets(szText, &psReturn->sValue, &uiValue, &uiValueEnd);
				bGone = bGone || ((psReturn->uiShape == IDE_RETURN_PLAIN) && (uiPlace >= uiValue) && (uiPlace < uiValueEnd));
			}
			bRead = bRead || (!bGone && ((psLocation->uiUsage != CPPUT_Write) || ((psLocation->uiFlags & CPPIF_WRITE_READ) != 0)));
		}
		if (bLocal && !bRead)
		{
			szNote.Init();
			GetIDESymbolName(aszKeys.GetText(i), &szNote);
			szNote.Append(" is now only assigned in ");
			GetIDEScopedName(psSite->szKey.Text(), &szNote);
			szNote.Append(".");
			psEditing->AddNote(psSite->szFileName.Text(), uiDeclared, szNote.Text());
			szNote.Kill();
		}
		KillIDELocations(&asLocations);
	}
	aszKeys.Kill();
}


//The words a comment that says what a function returns has in it.
static const char*	gaszIDEReturnWords[] = { "return", "returns", "returned", "returning", "true", "false", "result" };


//////////////////////////////////////////////////////////////////////////
//
// The comment above a declaration or a definition (the lines of // just
// before it), where it says what the function returns: it is the
// user's to write again, and is only named.
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::FindReturnComment(SIDESignatureEditing* psEditing, SIDESignatureSite* psSite, const char* szText)
{
	CChars	szComment;
	CChars	szNote;
	size	uiStart;
	size	uiEnd;
	size	uiLine;
	size	uiFirst;
	size	uiBefore;
	size	uiWord;
	size	i;
	bool	bFound;

	FindIDERangeOffsets(szText, &psSite->sAll, &uiStart, &uiEnd);
	uiLine = FindSourceLineStart(szText, uiStart);
	uiFirst = uiLine;
	while (uiFirst > 0)
	{
		uiBefore = FindSourceLineStart(szText, uiFirst - 1);
		uiWord = SkipIDEWhiteSpace(szText, uiBefore);
		if ((szText[uiWord] != '/') || (szText[uiWord + 1] != '/') || (uiWord >= uiFirst))
		{
			break;
		}
		uiFirst = uiBefore;
	}
	if (uiFirst == uiLine)
	{
		return;
	}
	szComment.Init();
	szComment.AppendSubString(szText, uiFirst, uiLine);
	szComment.LowerCase();
	bFound = false;
	for (i = 0; i < sizeof(gaszIDEReturnWords) / sizeof(char*); i++)
	{
		bFound = bFound || ContainsWholeWord(szComment.Text(), gaszIDEReturnWords[i]);
	}
	szComment.Kill();
	if (bFound)
	{
		szNote.Init("This comment says what ");
		szNote.Append(psEditing->psSignature->szName);
		szNote.Append(" returned.");
		psEditing->AddNote(psSite->szFileName.Text(), SkipIDEWhiteSpace(szText, uiFirst), szNote.Text());
		szNote.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What it returns, the white space that was before its name kept (one
// space if there was none).
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::ChangeSiteReturn(SIDESignatureChange* psChange, SIDESignatureSite* psSite, SIDESignatureFile* psFile)
{
	const char*	szText;
	CChars		szReturn;
	size		uiStart;
	size		uiEnd;
	size		uiLine;
	size		k;

	szText = psFile->szText;
	FindIDERangeOffsets(szText, &psSite->sReturn, &uiStart, &uiEnd);
	for (k = uiEnd; (k > uiStart) && ((szText[k - 1] == ' ') || (szText[k - 1] == '\t') || (szText[k - 1] == '\r') || (szText[k - 1] == '\n')); k--)
	{
	}
	szReturn.Init(psChange->szReturn);
	if (k == uiEnd)
	{
		szReturn.Append(' ');
	}
	else if (IsAllTabs(szText, k, uiEnd))
	{
		//Lined up with tabs, as a class's functions are: its name stays in its column if the type allows.
		uiLine = FindSourceLineStart(szText, uiStart);
		AppendIDETabsTo(&szReturn, FindIDEVisualColumn(szText, uiLine, uiStart, IDE_TAB_WIDTH) + psChange->szReturn.Length(), FindIDEVisualColumn(szText, uiLine, uiEnd, IDE_TAB_WIDTH), IDE_TAB_WIDTH);
	}
	else
	{
		szReturn.AppendSubString(szText, k, uiEnd);
	}
	psFile->pcEdits->Replace(uiStart, uiEnd, szReturn.Text());
	szReturn.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A renamed parameter, where a definition's body uses it: in a call's
// arguments, in its new arguments.
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::RenameSiteParameters(SIDESignatureEditing* psEditing, SIDESignatureSite* psSite, SIDESignatureFile* psFile)
{
	CIDECodeModel*			pcModel;
	CArrayIDENewParameters*	pasNew;
	CArrayIDELocations		asLocations;
	SIDEWrittenParameter*	psWritten;
	SIDENewParameter*		psNew;
	SIDELocation*			psLocation;
	CChars					szOldName;
	const char*				szText;
	size					uiStart;
	size					j;
	size					k;
	uint8					uiKind;

	pcModel = mpcContent->GetCodeModel();
	pasNew = psEditing->pasNew;
	szText = psFile->szText;
	for (j = 0; psSite->bDefinition && (j < pasNew->NumElements()); j++)
	{
		psNew = pasNew->Get(j);
		psWritten = ((psNew->iOld >= 0) && ((size)psNew->iOld < psSite->asParameters.NumElements())) ? psSite->asParameters.Get((size)psNew->iOld) : NULL;
		if (!psWritten || psNew->szName.Empty() || psWritten->szKey.Empty())
		{
			continue;
		}
		szOldName.Init();
		AppendIDERangeText(szText, &psWritten->sName, &szOldName);
		if (!szOldName.Equals(psNew->szName))
		{
			asLocations.Init();
			pcModel->GetSymbolLocations(psWritten->szKey.Text(), &asLocations, &uiKind);
			for (k = 0; k < asLocations.NumElements(); k++)
			{
				psLocation = asLocations.Get(k);
				uiStart = FindIDETextOffset(szText, psLocation->iLine, psLocation->iColumn);
				if ((psLocation->uiRole == CPPIR_Reference) && (StringInsensitiveCompare(psLocation->szFileName.Text(), psFile->szFileName) == 0) &&
					(strncmp(&szText[uiStart], szOldName.Text(), szOldName.Length()) == 0) && !IsInExtraOffsets(psFile->bInExtra, uiStart, uiStart + szOldName.Length()) &&
					(FindIDEOuterRange(uiStart, uiStart + szOldName.Length(), &psFile->aiGoneStarts, &psFile->aiGoneEnds) == MAX_SIZE))
				{
					if (FindIDEOuterRange(uiStart, uiStart + szOldName.Length(), &psFile->aiCallStarts, &psFile->aiCallEnds) != MAX_SIZE)
					{
						AddIDEInnerEdit(&psFile->asInner, uiStart, uiStart + szOldName.Length(), psNew->szName.Text());
					}
					else
					{
						psFile->pcEdits->Replace(uiStart, uiStart + szOldName.Length(), psNew->szName.Text());
					}
				}
			}
			KillIDELocations(&asLocations);
		}
		szOldName.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The calls innermost first, so a call in another's arguments is in them
// as it is to be.  Not one in what Introduce Parameter replaces, nor one
// whose arguments come out as they were.
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::EditCalls(SIDESignatureEditing* psEditing, SIDESignatureFile* psFile)
{
	SIDESignatureCall*	psCall;
	CChars				szNew;
	size				uiCall;
	size				uiOuter;
	size				uiStart;
	size				uiEnd;

	SortIDECallsBySize(&psFile->aiCallStarts, &psFile->aiCallEnds, &psFile->aiOrder);
	for (uiCall = 0; uiCall < psFile->aiOrder.NumElements(); uiCall++)
	{
		psCall = psEditing->psSignature->apsCalls.GetPtr((size)psFile->aiOrder.GetValue(uiCall));
		uiStart = (size)psFile->aiCallStarts.GetValue(uiCall);
		uiEnd = (size)psFile->aiCallEnds.GetValue(uiCall);
		if (IsInExtraOffsets(psFile->bInExtra, uiStart, uiEnd))
		{
			continue;
		}
		szNew.Init();
		AppendCallArguments(psEditing->psSignature, psCall, psEditing->pasNew, psFile->szText, &psFile->asInner, &szNew);
		if (psCall->bBare && !szNew.Empty())
		{
			szNew.Insert(0, "(");
			szNew.Append(')');
		}
		uiOuter = FindIDEOuterRange(uiStart, uiEnd, &psFile->aiCallStarts, &psFile->aiCallEnds);
		if (psEditing->psChange->szName.Empty() && (szNew.Length() == uiEnd - uiStart) && (strncmp(szNew.Text(), &psFile->szText[uiStart], uiEnd - uiStart) == 0))
		{
			//Its arguments are as they were: it isn't edited.  (With a new name it is, though the text is the same: its
			//file is indexed again for it, with the declaration's new parameters, and Rename then finds the call.)
		}
		else if (uiOuter != MAX_SIZE)
		{
			AddIDEInnerEdit(&psFile->asInner, uiStart, uiEnd, szNew.Text());
		}
		else
		{
			psFile->pcEdits->Replace(uiStart, uiEnd, szNew.Text());
		}
		szNew.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where each note about the file is once its edits are made: the line and
// column the Build tab's line of it goes to (ShowNotes).
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::PlaceNotes(SIDESignatureEditing* psEditing, const char* szFileName, const char* szText, CIDETextEdits* pcEdits)
{
	CChars	szNew;
	size	i;
	int32	iLine;
	int32	iColumn;
	bool	bApplied;

	bApplied = false;
	for (i = 0; i < psEditing->aszNotes.NumElements(); i++)
	{
		if (StringInsensitiveCompare(psEditing->aszNoteFiles.GetText(i), szFileName) != 0)
		{
			continue;
		}
		if (!bApplied)
		{
			szNew.Init();
			pcEdits->ApplyTo(szText, &szNew);
			bApplied = true;
		}
		FindIDELineColumn(szNew.Text(), pcEdits->AdjustPosition((size)psEditing->aiNotePlaces.GetValue(i)), &iLine, &iColumn);
		psEditing->aiNoteLines.SetValue(i, iLine);
		psEditing->aiNoteColumns.SetValue(i, iColumn);
	}
	if (bApplied)
	{
		szNew.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The notes as lines of the Build tab, after what it has (an Analyse
// Solution's findings stay, with their fixes): "file:line:column: note:
// [ChangeSignature] ...", which go to their places as a build's messages
// do.  The status line only counts them (ShowSignatureChangedStatus).
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::ShowNotes(SIDESignatureEditing* psEditing)
{
	CArrayChars	aszLines;
	CChars		szLine;
	size		i;

	if (psEditing->aszNotes.NumElements() == 0)
	{
		return;
	}
	aszLines.Init();
	for (i = 0; i < psEditing->aszNotes.NumElements(); i++)
	{
		szLine.Init(psEditing->aszNoteFiles.GetText(i));
		if (psEditing->aiNoteLines.GetValue(i) >= 0)
		{
			szLine.Append(':')->Append(psEditing->aiNoteLines.GetValue(i) + 1)->Append(':')->Append(psEditing->aiNoteColumns.GetValue(i) + 1);
		}
		szLine.Append(": note: [ChangeSignature] ")->Append(psEditing->aszNotes.GetText(i));
		aszLines.Add(szLine.Text());
		szLine.Kill();
	}
	mpcContent->GetBuilding()->ShowNotes(&aszLines);
	aszLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where each one's name in the file is once the edits are made: for its
// new label, and for renaming the function.
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::FindNewNamePlaces(SIDESignatureEditing* psEditing, const char* szFileName, const char* szText, CIDETextEdits* pcEdits)
{
	SIDESignature*		psSignature;
	SIDESignatureSite*	psSite;
	size				i;

	psSignature = psEditing->psSignature;
	for (i = 0; i < psSignature->apsSites.NumElements(); i++)
	{
		psSite = psSignature->apsSites.GetPtr(i);
		if (StringInsensitiveCompare(psSite->szFileName.Text(), szFileName) == 0)
		{
			psSite->uiNewName = pcEdits->AdjustPosition(FindIDETextOffset(szText, psSite->iLine, psSite->iColumn));
		}
	}
	if (!psEditing->psChange->szName.Empty() && (StringInsensitiveCompare(psSignature->apsSites.GetPtr(0)->szFileName.Text(), szFileName) == 0))
	{
		psEditing->uiName = psSignature->apsSites.GetPtr(0)->uiNewName;
		psEditing->bNameFound = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The assembly's labels, from what they were to what the compiler gives
// the functions now.
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::ChangeSignatureLabels(SIDESignatureEditing* psEditing)
{
	CArrayChars	aszNewLabels;
	CArrayChars	aszOtherNewLabels;

	if (psEditing->bLabels)
	{
		aszNewLabels.Init();
		aszOtherNewLabels.Init();
		mpcContent->GetRenameAssembly()->FindLabels(psEditing->psSignature, CBuildConfiguration::GetToolchainTarget(BT_W65C816), true, &aszNewLabels);
		mpcContent->GetRenameAssembly()->FindLabels(psEditing->psSignature, CBuildConfiguration::GetToolchainTarget(BT_65C64), true, &aszOtherNewLabels);
		psEditing->uiLabels = mpcContent->GetRenameAssembly()->ChangeLabels(psEditing->psSignature, &psEditing->aszOldLabels, &aszNewLabels, &psEditing->aszOtherOldLabels, &aszOtherNewLabels);
		aszOtherNewLabels.Kill();
		aszNewLabels.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its name, by Rename, once the index has what was just changed: the
// overrides, the family and the assembly's labels are renamed as Rename
// renames them.  bNameFound says whether it was.
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::RenameChanged(SIDESignatureEditing* psEditing)
{
	SIDESignature*		psSignature;
	SIDERenameTarget	sTarget;
	Ptr<CIDEEditorTab>	pNameTab;
	Ptr<CTextArea>		pEditor;
	CChars				szMessage;
	size				uiLine;

	psSignature = psEditing->psSignature;
	if (psEditing->bNameFound)
	{
		mpcContent->GetEditedFiles()->UpdateEditedTabsNow();
		pNameTab = mpcContent->GetDocuments()->FindTab(psSignature->apsSites.GetPtr(0)->szFileName.Text());
	}
	if (psEditing->bNameFound && pNameTab.IsNotNull())
	{
		//(Its file was opened for the edits above; asked anyway, as it isn't found through them.)
		pEditor = pNameTab->GetEditor();
		uiLine = pEditor->FindLine(psEditing->uiName);
		sTarget.Init();
		if (mpcContent->GetCodeModel()->FindRenameTarget(psSignature->apsSites.GetPtr(0)->szFileName.Text(), (int)uiLine, (int)(psEditing->uiName - pEditor->GetLineStart(uiLine)), &sTarget) && sTarget.bRenamable)
		{
			szMessage.Init();
			psEditing->bNameFound = mpcContent->GetRename()->RenameSymbol(&sTarget, psEditing->psChange->szName.Text(), NULL, &szMessage);
			szMessage.Kill();
		}
		sTarget.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What was done said: the declarations and definitions, the calls and
// the files, the assembly's labels, the family and the new name; or that
// the edits overlapped.
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::ShowSignatureChangedStatus(SIDESignatureEditing* psEditing, bool bOverlap, CChars* pszStatus)
{
	SIDESignature*	psSignature;
	CChars			szMessage;

	psSignature = psEditing->psSignature;
	if (bOverlap)
	{
		szMessage.Init("Can't change ");
		szMessage.Append(psSignature->szName)->Append("'s signature: ")->Append(IDE_EDITS_OVERLAP)->Append('.');
	}
	else
	{
		szMessage.Init("Changed ");
		szMessage.Append(psSignature->szName);
		szMessage.Append("'s signature: ");
		szMessage.Append((uint32)psSignature->apsSites.NumElements());
		szMessage.Append(psSignature->apsSites.NumElements() == 1 ? " declaration" : " declarations and definitions");
		if (psSignature->uiOverrides > 0)
		{
			AppendIDECount(szMessage.Append(" ("), psSignature->uiOverrides, " override)", " overrides)");
		}
		szMessage.Append(", ");
		szMessage.Append((uint32)psSignature->apsCalls.NumElements());
		szMessage.Append(psSignature->apsCalls.NumElements() == 1 ? " call in " : " calls in ");
		szMessage.Append((uint32)psEditing->aszFiles.NumElements());
		szMessage.Append(psEditing->aszFiles.NumElements() == 1 ? " file." : " files.");
		if (psEditing->uiLabels > 0)
		{
			AppendIDECount(szMessage.Append("  "), psEditing->uiLabels, " label in assembly.", " labels in assembly.");
		}
		if (psEditing->uiPages > 0)
		{
			AppendIDECount(szMessage.Append("  "), psEditing->uiPages, " reference in a page.", " references in pages.");
		}
		if (psEditing->uiLists > 0)
		{
			AppendIDECount(szMessage.Append("  "), psEditing->uiLists, " list of its parameters in a description.", " lists of its parameters in descriptions.");
		}
		if (psSignature->uiFamily > 0)
		{
			szMessage.Append("  With ")->Append(psSignature->szFamily)->Append(", which a template calls with it by one name.");
		}
		if (psEditing->bNameFound)
		{
			szMessage.Append("  It is now ")->Append(psEditing->psChange->szName)->Append(".");
		}
		if (psEditing->aszNotes.NumElements() > 0)
		{
			szMessage.Append("  ")->Append((uint32)psEditing->aszNotes.NumElements());
			szMessage.Append(psEditing->aszNotes.NumElements() == 1 ? " thing left to look at, in the Build tab." : " things left to look at, in the Build tab.");
		}
	}
	mpcContent->ShowStatus(szMessage.Text(), pszStatus);
	szMessage.Kill();
}
