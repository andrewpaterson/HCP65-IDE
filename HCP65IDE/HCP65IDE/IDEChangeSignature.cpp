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
	size	i;

	for (i = 0; i < pasParameters->NumElements(); i++)
	{
		pasParameters->Get(i)->Kill();
	}
	pasParameters->Kill();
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

	szPacked.Init();
	for (i = 0; szType[i] != '\0'; i++)
	{
		if ((szType[i] != ' ') && (szType[i] != '\t') && (szType[i] != '\r') && (szType[i] != '\n'))
		{
			szPacked.Append(szType[i]);
		}
	}
	if ((strncmp(szPacked.Text(), "const", 5) == 0) && (szPacked.Length() > 5) && !IsIDENameChar(szPacked.Text()[5]))
	{
		//Nothing before it to be const: "const" alone starts no type.
		pszDest->Append(szPacked);
	}
	else if (strncmp(szPacked.Text(), "const", 5) == 0)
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
	mpSignatureDialog = OMalloc<CIDEChangeSignatureDialog>(mpcContent->GetWindow(), mpcContent->GetDialogLook(), this, &sSignature);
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
//     "return=int".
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

	szAll.Init(szSpec);
	aszItems.Init();
	szAll.Split(&aszItems, ';');
	bResult = true;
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
		else if (pszItem->Text()[0] == '+')
		{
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
		if (!szProblem && !psNew->szName.Empty() && !IsIDEIdentifier(psNew->szName.Text()))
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
	if (!szProblem && !psChange->szName.Empty() && !IsIDEIdentifier(psChange->szName.Text()))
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
			for (k = 0; k < asLocations.NumElements(); k++)
			{
				//A use the extra edits replace (Introduce Parameter's expression) isn't one any more.
				if ((asLocations.Get(k)->uiRole == CPPIR_Reference) && !IsInExtraEdits(asLocations.Get(k)->szFileName.Text(), asLocations.Get(k)->iLine, asLocations.Get(k)->iColumn))
				{
					if (uiUses == 0)
					{
						szLine.Init();
						GetIDEScopedName(psSite->szKey.Text(), &szLine);
						szLine.Append(" still uses the parameter taken out, ");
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
					szLine.Append(" and ")->Append((uint32)(uiUses - 1))->Append(uiUses == 2 ? " more place" : " more places");
				}
				szLine.Append(".");
				paszDest->Add(szLine.Text());
				szLine.Kill();
			}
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

	//Named but not called.
	for (i = 0; i < psSignature->asOtherUses.NumElements(); i++)
	{
		szLine.Init("It is named without being called at ");
		AppendIDEPlace(psSignature->asOtherUses.Get(i)->szFileName.Text(), psSignature->asOtherUses.Get(i)->iLine, &szLine);
		szLine.Append(" (its address, or a pointer to it): what it is used as there isn't changed.");
		paszDest->Add(szLine.Text());
		szLine.Kill();
	}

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

	//To return nothing, where a call uses what it returns.
	if (psChange->szReturn.Equals("void") && !psSignature->szOldReturn.Equals("void"))
	{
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
		else if (!IsIDENameChar(szArgument[i]) && (szArgument[i] != '.'))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A new parameter's value in one call: its szCallValue, with the call's
// argument for each old parameter it names put in (aiValueStarts), in
// brackets if it is more than a name; a parameter the call leaves to its
// default value has that.
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::AppendCallValue(SIDESignature* psSignature, SIDESignatureCall* psCall, SIDENewParameter* psNew, const char* szText, CChars* pszDest)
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
			AppendIDERangeText(szText, psCall->asArguments.Get(uiParameter), &szArgument);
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
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::AppendCallArguments(SIDESignature* psSignature, SIDESignatureCall* psCall, CArrayIDENewParameters* pasNew, const char* szText, CChars* pszDest)
{
	CArrayChars			aszArguments;
	CArrayInt			aiGiven;
	SIDENewParameter*	psNew;
	CChars				szArgument;
	size				uiOld;
	size				uiLast;
	size				j;

	aszArguments.Init();
	aiGiven.Init();
	uiOld = psSignature->aszOldTypes.NumElements();
	for (j = 0; j < pasNew->NumElements(); j++)
	{
		psNew = pasNew->Get(j);
		szArgument.Init();
		if ((psNew->iOld >= 0) && ((size)psNew->iOld < psCall->asArguments.NumElements()))
		{
			AppendIDERangeText(szText, psCall->asArguments.Get((size)psNew->iOld), &szArgument);
			aiGiven.Add(1);
		}
		else if (psNew->iOld >= 0)
		{
			//Left to its default value: it still is, unless the parameter is to have none.
			szArgument.Append(psSignature->aszOldDefaults.GetText((size)psNew->iOld));
			aiGiven.Add((psNew->bDefaultChanged && psNew->szDefault.Empty()) ? 1 : 0);
		}
		else if (!psNew->szCallValue.Empty())
		{
			AppendCallValue(psSignature, psCall, psNew, szText, &szArgument);
			aiGiven.Add(1);
		}
		else
		{
			szArgument.Append(psNew->szDefault);
			aiGiven.Add(0);
		}
		aszArguments.Add(szArgument.Text());
		szArgument.Kill();
	}
	for (j = uiOld; j < psCall->asArguments.NumElements(); j++)
	{
		szArgument.Init();
		AppendIDERangeText(szText, psCall->asArguments.Get(j), &szArgument);
		aszArguments.Add(szArgument.Text());
		aiGiven.Add(1);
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
	for (j = 0; j < uiLast; j++)
	{
		pszDest->Append((j > 0) ? ", " : "");
		pszDest->Append(aszArguments.GetText(j));
	}
	aiGiven.Kill();
	aszArguments.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::ShowChangeStatus(CChars* pszMessage, CChars* pszStatus)
{
	if (pszStatus)
	{
		pszStatus->Append(pszMessage);
	}
	else
	{
		mpcContent->ShowStatus(pszMessage->Text());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the solution has hand written assembly, and its build
// configuration is for a processor (*peTarget), whose labels the caret's
// label is asked for.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEChangeSignature::GetAssemblyTarget(ECPPTarget* peTarget)
{
	CBuildConfiguration*	pcConfiguration;

	pcConfiguration = mpcContent->GetBuildConfigurations()->HasConfiguration() ? mpcContent->GetBuildConfigurations()->GetConfiguration() : NULL;
	if (!pcConfiguration || !pcConfiguration->IsHCP65())
	{
		return false;
	}
	*peTarget = pcConfiguration->GetTarget();
	return HasAssembly();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the solution has hand written assembly: its labels are looked
// to whatever build configuration is selected.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEChangeSignature::HasAssembly(void) const
{
	CIDECodeModel*	pcModel;
	size			i;
	bool			bAssembly;

	pcModel = mpcContent->GetCodeModel();
	bAssembly = false;
	for (i = 0; !bAssembly && (i < pcModel->NumProjectFiles()); i++)
	{
		bAssembly = IsIDEAssemblyFile(pcModel->GetProjectFile(i));
	}
	return bAssembly;
}


//////////////////////////////////////////////////////////////////////////
//
// The processor an assembly file is written for, where a label is
// spelled one way for both and becomes two: by its name ("65C64",
// "W65C816"), or by what only the W65C816 has in its text; else the
// selected build configuration's, or the W65C816.
//
//////////////////////////////////////////////////////////////////////////
ECPPTarget CIDEChangeSignature::FindAssemblyFileTarget(const char* szFileName, const char* szText)
{
	CChars		szName;
	ECPPTarget	eTarget;
	bool		bSmall;
	bool		bLarge;

	szName.Init(GetIDEFileNamePart(szFileName));
	szName.UpperCase();
	bSmall = szName.Contains("65C64") || szName.Contains("6502") || szName.Contains("65C02");
	bLarge = szName.Contains("816");
	szName.Kill();
	if (bSmall != bLarge)
	{
		return bSmall ? CPPT_65C64 : CPPT_W65C816;
	}
	if (szText && (strstr(szText, "\trtl") || strstr(szText, "\tjsl") || strstr(szText, "\trep") || strstr(szText, "\tsep")))
	{
		return CPPT_W65C816;
	}
	return GetAssemblyTarget(&eTarget) ? eTarget : CPPT_W65C816;
}


//////////////////////////////////////////////////////////////////////////
//
// The label the compiler gives the function whose declaration's or
// definition's name the caret is on, for the build configuration's
// processor.  False if the configuration isn't for one, or no function
// is declared there.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEChangeSignature::AppendCaretLabel(CChars* pszDest)
{
	CIDERefactorUnit	cUnit;
	Ptr<CIDEEditorTab>	pTab;
	ECPPTarget			eTarget;
	int					iLine;
	int					iColumn;
	uint8				uiRole;
	bool				bResult;

	pTab = mpcContent->GetDocuments()->GetActiveTab();
	if (pTab.IsNull() || !GetAssemblyTarget(&eTarget) || !mpcContent->GetDocuments()->FindSymbolPlace(&iLine, &iColumn, &uiRole))
	{
		return false;
	}
	mpcContent->GetDocuments()->UpdateEditedTabsNow();
	cUnit.Init();
	bResult = cUnit.Parse(mpcContent->GetCodeModel(), &mpcContent->GetDocuments(), pTab->GetFileName(), true, eTarget) && cUnit.AppendFunctionLabel(iLine, iColumn, pszDest);
	cUnit.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The label of each symbol changed, asked of the compiler where the
// symbol is first declared, or with bDefinitions where it is defined (for
// a change that moves its declaration; a kept check of that file for eTarget), into
// paszDest, one for each site (empty where it has none): as it is now
// (bNew false), or as it is once the change is made, with the file
// parsed from its editor's text and the name found where it now is.
//
//////////////////////////////////////////////////////////////////////////
void CIDEChangeSignature::FindLabels(SIDESignature* psSignature, ECPPTarget eTarget, bool bNew, CArrayChars* paszDest, bool bDefinitions)
{
	CIDERefactorUnit	cUnit;
	SIDESignatureSite*	psSite;
	Ptr<CIDEEditorTab>	pTab;
	CChars				szLabel;
	size				uiLine;
	size				i;
	int					iLine;
	int					iColumn;

	if (bNew)
	{
		mpcContent->GetDocuments()->UpdateEditedTabsNow();
	}
	for (i = 0; i < psSignature->apsSites.NumElements(); i++)
	{
		psSite = psSignature->apsSites.GetPtr(i);
		szLabel.Init();
		if (bDefinitions ? psSite->bDefinition : psSite->bFirst)
		{
			iLine = psSite->iLine;
			iColumn = psSite->iColumn;
			pTab = mpcContent->GetDocuments()->FindTab(psSite->szFileName.Text());
			if (bNew && pTab.IsNotNull())
			{
				uiLine = pTab->GetEditor()->FindLine(psSite->uiNewName);
				iLine = (int)uiLine;
				iColumn = (int)(psSite->uiNewName - pTab->GetEditor()->GetLineStart(uiLine));
			}
			cUnit.Init();
			if (cUnit.Parse(mpcContent->GetCodeModel(), &mpcContent->GetDocuments(), psSite->szFileName.Text(), true, eTarget))
			{
				cUnit.AppendFunctionLabel(iLine, iColumn, &szLabel);
			}
			cUnit.Kill();
		}
		paszDest->Add(szLabel.Text());
		szLabel.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each symbol's old label changed to its new one in the solution's
// assembly, where they differ: every place it is written as a whole
// label, in each file's editor (opened, not shown, if it isn't open and
// has one).  The labels are one processor's (paszOld to paszNew, by
// site) and the other's (paszOtherOld to paszOtherNew), whatever build
// configuration is selected: where the two spell the old label
// differently each becomes its own, and where they spell it the same
// and the new ones differ, it becomes the one of the processor its file
// is written for (FindAssemblyFileTarget; paszOld's are the W65C816's).
// The number of places changed.
//
//////////////////////////////////////////////////////////////////////////
size CIDEChangeSignature::ChangeLabels(SIDESignature* psSignature, CArrayChars* paszOld, CArrayChars* paszNew, CArrayChars* paszOtherOld, CArrayChars* paszOtherNew)
{
	CIDECodeModel*		pcModel;
	CIDETextEdits		cEdits;
	CTextFile			cFile;
	Ptr<CIDEEditorTab>	pTab;
	CArrayChars*		paszFrom;
	CArrayChars*		paszTo;
	const char*			szFileName;
	const char*			szText;
	const char*			szFound;
	const char*			szOld;
	size				uiLength;
	size				uiOldLength;
	size				uiAt;
	size				uiChanged;
	size				uiInFile;
	size				uiSite;
	size				i;
	size				j;
	int					iPass;
	bool				bOther;
	bool				bSecond;

	pcModel = mpcContent->GetCodeModel();
	uiChanged = 0;
	for (i = 0; i < pcModel->NumProjectFiles(); i++)
	{
		szFileName = pcModel->GetProjectFile(i);
		if (!IsIDEAssemblyFile(szFileName))
		{
			continue;
		}

		//Looked in as it is first, so only a file that has one of the labels is opened; then its editor is changed.
		for (iPass = 0; iPass < 2; iPass++)
		{
			cFile.Init();
			cEdits.Init();
			pTab = mpcContent->GetDocuments()->FindTab(szFileName);
			if (iPass == 1)
			{
				if (pTab.IsNull())
				{
					pTab = mpcContent->GetDocuments()->OpenFileTab(szFileName, pcModel->FindProjectOfFile(szFileName), false);
				}
				szText = pTab.IsNotNull() ? pTab->GetEditor()->GetText() : NULL;
			}
			else if (!mpcContent->GetDocuments()->GetFileText(szFileName, &cFile, &szText, &uiLength))
			{
				szText = NULL;
			}
			uiInFile = 0;
			bOther = szText && (FindAssemblyFileTarget(szFileName, szText) != CPPT_W65C816);
			for (j = 0; szText && (j < 2 * psSignature->apsSites.NumElements()); j++)
			{
				//Each site's label for the file's own processor, then for the other where that is spelled differently.
				uiSite = j / 2;
				bSecond = ((j & 1) != 0);
				paszFrom = (bOther != bSecond) ? paszOtherOld : paszOld;
				paszTo = (bOther != bSecond) ? paszOtherNew : paszNew;
				szOld = paszFrom->GetText(uiSite);
				uiOldLength = paszFrom->Get(uiSite)->Length();
				if ((uiOldLength == 0) || paszTo->Get(uiSite)->Empty() || paszFrom->Get(uiSite)->Equals(paszTo->GetText(uiSite)) ||
					(bSecond && paszOld->Get(uiSite)->Equals(paszOtherOld->GetText(uiSite))))
				{
					continue;
				}
				for (szFound = strstr(szText, szOld); szFound; szFound = strstr(szFound + 1, szOld))
				{
					uiAt = (size)(szFound - szText);
					if (((uiAt == 0) || !IsIDENameChar(szText[uiAt - 1])) && !IsIDENameChar(szText[uiAt + uiOldLength]))
					{
						cEdits.Replace(uiAt, uiAt + uiOldLength, paszTo->GetText(uiSite));
						uiInFile++;
					}
				}
			}
			if ((iPass == 1) && (uiInFile > 0) && pTab.IsNotNull())
			{
				cEdits.Apply(pTab->GetEditor());
				uiChanged += uiInFile;
			}
			cEdits.Kill();
			cFile.Kill();
			if (uiInFile == 0)
			{
				break;
			}
		}
	}
	return uiChanged;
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
		ShowChangeStatus(&szMessage, pszStatus);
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
		ShowChangeStatus(&szMessage, pszStatus);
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
		szMessage.Kill();
		sChange.Kill();
		szMessage.Init(bResult ? "Unified the names of " : "Couldn't unify the names of ");
		szMessage.Append(sSignature.szName)->Append("'s parameters");
		if (bResult)
		{
			szMessage.Append(": ")->Append((uint32)uiDifferent)->Append((uiDifferent == 1) ? " was named differently, and is as it is named here now." : " were named differently, and are as they are named here now.");
		}
		else
		{
			szMessage.Append('.');
		}
		ShowChangeStatus(&szMessage, pszStatus);
		szMessage.Kill();
	}
	aszNames.Kill();
	sSignature.Kill();
	return bResult;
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
	CArrayChars				aszOldLabels;
	CArrayChars				aszNewLabels;
	CArrayChars				aszOtherOldLabels;
	CArrayChars				aszOtherNewLabels;
	size					uiLabels;
	bool					bLabels;
	CArrayIDENewParameters*	pasNew;
	SIDERenameTarget		sTarget;
	CChars					szReturn;
	size					uiEnd;
	size					uiName;
	size					uiLine;
	bool					bNameFound;
	CIDECodeModel*			pcModel;
	CArrayChars				aszFiles;
	CArrayIDELocations		asLocations;
	CIDETextEdits			cEdits;
	Ptr<CIDEEditorTab>		pTab;
	Ptr<CTextArea>			pEditor;
	SIDESignatureSite*		psSite;
	SIDESignatureCall*		psCall;
	SIDEWrittenParameter*	psWritten;
	SIDENewParameter*		psNew;
	SIDELocation*			psLocation;
	CChars					szMessage;
	CChars					szNew;
	CChars					szOldName;
	const char*				szText;
	const char*				szFileName;
	size					uiFile;
	size					uiStart;
	size					i;
	size					j;
	size					k;
	uint8					uiKind;
	bool					bOpened;

	pcModel = mpcContent->GetCodeModel();
	pasNew = &psChange->asParameters;

	//A parameter that is kept, and not renamed, has the first declaration's name in every declaration and
	//definition from now on: where one called it something else, it and its uses there are renamed.
	for (i = 0; i < pasNew->NumElements(); i++)
	{
		psNew = pasNew->Get(i);
		if ((psNew->iOld >= 0) && psNew->szName.Empty() && ((size)psNew->iOld < psSignature->aszOldNames.NumElements()))
		{
			psNew->szName.Set(psSignature->aszOldNames.GetText((size)psNew->iOld));
		}
	}
	uiName = 0;
	bNameFound = false;
	uiLabels = 0;

	//The labels the assembly names them by, as they are now: both processors', whatever is selected.
	bLabels = HasAssembly();
	aszOldLabels.Init();
	aszOtherOldLabels.Init();
	if (bLabels)
	{
		FindLabels(psSignature, CPPT_W65C816, false, &aszOldLabels);
		FindLabels(psSignature, CPPT_65C64, false, &aszOtherOldLabels);
	}

	//Every file's editor first: nothing is changed unless all can be.
	aszFiles.Init();
	bOpened = true;
	for (i = 0; bOpened && (i < psSignature->apsSites.NumElements() + psSignature->apsCalls.NumElements()); i++)
	{
		szFileName = (i < psSignature->apsSites.NumElements()) ? psSignature->apsSites.GetPtr(i)->szFileName.Text() : psSignature->apsCalls.GetPtr(i - psSignature->apsSites.NumElements())->szFileName.Text();
		for (j = 0; (j < aszFiles.NumElements()) && (StringInsensitiveCompare(aszFiles.GetText(j), szFileName) != 0); j++)
		{
		}
		if (j < aszFiles.NumElements())
		{
			continue;
		}
		pTab = mpcContent->GetDocuments()->FindTab(szFileName);
		if (pTab.IsNull())
		{
			pTab = mpcContent->GetDocuments()->OpenFileTab(szFileName, pcModel->FindProjectOfFile(szFileName), false);
		}
		bOpened = pTab.IsNotNull();
		if (bOpened)
		{
			aszFiles.Add(szFileName);
		}
		else
		{
			szMessage.Init("Change Signature stopped: ");
			szMessage.Append(szFileName);
			szMessage.Append(" couldn't be opened.");
			ShowChangeStatus(&szMessage, pszStatus);
			szMessage.Kill();
		}
	}

	if (bOpened)
	{
		mpcContent->GetEdit()->BeginUndoGroup();
		for (uiFile = 0; uiFile < aszFiles.NumElements(); uiFile++)
		{
			pEditor = mpcContent->GetDocuments()->FindTab(aszFiles.GetText(uiFile))->GetEditor();
			szText = pEditor->GetText();
			cEdits.Init();
			if (mszExtraFile && (StringInsensitiveCompare(mszExtraFile, aszFiles.GetText(uiFile)) == 0))
			{
				for (i = 0; i < mpaiExtraStarts->NumElements(); i++)
				{
					cEdits.Replace((size)mpaiExtraStarts->GetValue(i), (size)mpaiExtraEnds->GetValue(i), mszExtraText);
				}
			}
			for (i = 0; i < psSignature->apsSites.NumElements(); i++)
			{
				psSite = psSignature->apsSites.GetPtr(i);
				if (StringInsensitiveCompare(psSite->szFileName.Text(), aszFiles.GetText(uiFile)) != 0)
				{
					continue;
				}
				szNew.Init();
				AppendSiteParameters(psSignature, psSite, psSite->bFirst, pasNew, szText, &szNew);
				cEdits.Replace(FindIDETextOffset(szText, psSite->sParameters.iLine, psSite->sParameters.iColumn), FindIDETextOffset(szText, psSite->sParameters.iEndLine, psSite->sParameters.iEndColumn), szNew.Text());
				szNew.Kill();

				//What it returns, the white space that was before its name kept (one space if there was none).
				if (!psChange->szReturn.Empty() && psSite->bReturn)
				{
					uiStart = FindIDETextOffset(szText, psSite->sReturn.iLine, psSite->sReturn.iColumn);
					uiEnd = FindIDETextOffset(szText, psSite->sReturn.iEndLine, psSite->sReturn.iEndColumn);
					for (k = uiEnd; (k > uiStart) && ((szText[k - 1] == ' ') || (szText[k - 1] == '\t')); k--)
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
						uiLine = FindIDELineStart(szText, uiStart);
						AppendIDETabsTo(&szReturn, FindIDEVisualColumn(szText, uiLine, uiStart, 4) + psChange->szReturn.Length(), FindIDEVisualColumn(szText, uiLine, uiEnd, 4), 4);
					}
					else
					{
						szReturn.AppendSubString(szText, k, uiEnd);
					}
					cEdits.Replace(uiStart, uiEnd, szReturn.Text());
					szReturn.Kill();
				}

				//A renamed parameter, where the body uses it.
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
							if ((psLocation->uiRole == CPPIR_Reference) && (StringInsensitiveCompare(psLocation->szFileName.Text(), aszFiles.GetText(uiFile)) == 0) &&
								(strncmp(&szText[uiStart], szOldName.Text(), szOldName.Length()) == 0))
							{
								cEdits.Replace(uiStart, uiStart + szOldName.Length(), psNew->szName.Text());
							}
						}
						KillIDELocations(&asLocations);
					}
					szOldName.Kill();
				}
			}
			for (i = 0; i < psSignature->apsCalls.NumElements(); i++)
			{
				psCall = psSignature->apsCalls.GetPtr(i);
				if (StringInsensitiveCompare(psCall->szFileName.Text(), aszFiles.GetText(uiFile)) != 0)
				{
					continue;
				}
				szNew.Init();
				AppendCallArguments(psSignature, psCall, pasNew, szText, &szNew);
				if (psCall->bBare && !szNew.Empty())
				{
					szNew.Insert(0, "(");
					szNew.Append(')');
				}
				cEdits.Replace(FindIDETextOffset(szText, psCall->sArguments.iLine, psCall->sArguments.iColumn), FindIDETextOffset(szText, psCall->sArguments.iEndLine, psCall->sArguments.iEndColumn), szNew.Text());
				szNew.Kill();
			}
			//Where each one's name is once the edits are made: for its new label, and for renaming the function.
			for (i = 0; i < psSignature->apsSites.NumElements(); i++)
			{
				psSite = psSignature->apsSites.GetPtr(i);
				if (StringInsensitiveCompare(psSite->szFileName.Text(), aszFiles.GetText(uiFile)) == 0)
				{
					psSite->uiNewName = cEdits.AdjustPosition(FindIDETextOffset(szText, psSite->iLine, psSite->iColumn));
				}
			}
			if (!psChange->szName.Empty() && (StringInsensitiveCompare(psSignature->apsSites.GetPtr(0)->szFileName.Text(), aszFiles.GetText(uiFile)) == 0))
			{
				uiName = psSignature->apsSites.GetPtr(0)->uiNewName;
				bNameFound = true;
			}
			cEdits.Apply(pEditor);
			cEdits.Kill();
		}

		//The assembly's labels, from what they were to what the compiler gives the functions now.
		if (bLabels)
		{
			aszNewLabels.Init();
			aszOtherNewLabels.Init();
			FindLabels(psSignature, CPPT_W65C816, true, &aszNewLabels);
			FindLabels(psSignature, CPPT_65C64, true, &aszOtherNewLabels);
			uiLabels = ChangeLabels(psSignature, &aszOldLabels, &aszNewLabels, &aszOtherOldLabels, &aszOtherNewLabels);
			aszOtherNewLabels.Kill();
			aszNewLabels.Kill();
		}

		//Its name, by Rename, once the index has what was just changed: the overrides, the family and the assembly's
		//labels are renamed as Rename renames them.
		if (bNameFound)
		{
			mpcContent->GetDocuments()->UpdateEditedTabsNow();
			pEditor = mpcContent->GetDocuments()->FindTab(psSignature->apsSites.GetPtr(0)->szFileName.Text())->GetEditor();
			uiLine = pEditor->FindLine(uiName);
			sTarget.Init();
			if (pcModel->FindRenameTarget(psSignature->apsSites.GetPtr(0)->szFileName.Text(), (int)uiLine, (int)(uiName - pEditor->GetLineStart(uiLine)), &sTarget) && sTarget.bRenamable)
			{
				szMessage.Init();
				mpcContent->GetRename()->RenameSymbol(&sTarget, psChange->szName.Text(), NULL, &szMessage);
				szMessage.Kill();
			}
			sTarget.Kill();
		}
		mpcContent->GetEdit()->EndUndoGroup();

		szMessage.Init("Changed ");
		szMessage.Append(psSignature->szName);
		szMessage.Append("'s signature: ");
		szMessage.Append((uint32)psSignature->apsSites.NumElements());
		szMessage.Append(psSignature->apsSites.NumElements() == 1 ? " declaration" : " declarations and definitions");
		if (psSignature->uiOverrides > 0)
		{
			szMessage.Append(" (")->Append((uint32)psSignature->uiOverrides)->Append(psSignature->uiOverrides == 1 ? " override)" : " overrides)");
		}
		szMessage.Append(", ");
		szMessage.Append((uint32)psSignature->apsCalls.NumElements());
		szMessage.Append(psSignature->apsCalls.NumElements() == 1 ? " call in " : " calls in ");
		szMessage.Append((uint32)aszFiles.NumElements());
		szMessage.Append(aszFiles.NumElements() == 1 ? " file." : " files.");
		if (uiLabels > 0)
		{
			szMessage.Append("  ")->Append((uint32)uiLabels)->Append(uiLabels == 1 ? " label in assembly." : " labels in assembly.");
		}
		if (psSignature->uiFamily > 0)
		{
			szMessage.Append("  With ")->Append(psSignature->szFamily)->Append(", which a template calls with it by one name.");
		}
		if (bNameFound)
		{
			szMessage.Append("  It is now ")->Append(psChange->szName)->Append(".");
		}
		ShowChangeStatus(&szMessage, pszStatus);
		szMessage.Kill();
	}
	aszOtherOldLabels.Kill();
	aszOldLabels.Kill();
	aszFiles.Kill();
	mszExtraFile = NULL;
	return bOpened;
}
