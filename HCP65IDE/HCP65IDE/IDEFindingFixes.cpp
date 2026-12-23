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
#include "BaseLib/StringHelper.h"
#include "IDEContent.h"
#include "IDEFindingFixes.h"


#define IDE_FIX_POLL	50	//Milliseconds between looks at the index while a finding of several symbols is fixed.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEFindingFix::Init(SInspectionFinding* psFinding, size uiIndex)
{
	uiFinding = uiIndex;
	szFile.Init(psFinding->szFile);
	szCheck.Init(psFinding->szName);
	szMessage.Init(psFinding->szMessage);
	eFix = psFinding->eFix;
	szSymbol.Init(psFinding->szSymbol);
	szStatements.Init(psFinding->szStatements);
	iParameter = psFinding->iParameter;
	szNewName.Init(psFinding->szNewName);
	szFunction.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDEFindingFix::Kill(void)
{
	szFunction.Kill();
	szNewName.Kill();
	szStatements.Kill();
	szSymbol.Kill();
	szMessage.Kill();
	szCheck.Kill();
	szFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindingFixes::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	masFixes.Init();
	mszConfiguration.Init();
	maszPending.Init();
	mbPendingAsk = false;
	mbDeleting = false;
	mszFixingAll.Init();
	muiNextOfAll = 0;
	muiFixedOfAll = 0;
	maszNotFixed.Init();
	muiFixedFinding = 0;
	muiChanges = 0;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindingFixes::Class(void)
{
	CIDEFeature::Class();
	U_Unknown(CArrayIDEFindingFixes, masFixes);
	U_String(mszConfiguration);
	U_Unknown(CArrayChars, maszPending);
	U_Bool(mbPendingAsk);
	U_Bool(mbDeleting);
	U_String(mszFixingAll);
	U_Size(muiNextOfAll);
	U_Size(muiFixedOfAll);
	U_Unknown(CArrayChars, maszNotFixed);
	U_Size(muiFixedFinding);
	U_Size(muiChanges);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindingFixes::Free(void)
{
	Clear();
	maszNotFixed.Kill();
	mszFixingAll.Kill();
	maszPending.Kill();
	mszConfiguration.Kill();
	masFixes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A run's findings that have a fix kept in place of the last run's, with
// the configuration it read.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindingFixes::Keep(CAnalysis* pcAnalysis)
{
	SInspectionFinding*	psFinding;
	size				i;

	Clear();
	mszConfiguration.Set(mpcContent->GetBuildConfigurations()->GetConfigurationName());
	for (i = 0; i < pcAnalysis->NumFindings(); i++)
	{
		psFinding = pcAnalysis->GetFinding(i);
		if (psFinding->eFix != IF_None)
		{
			masFixes.Add()->Init(psFinding, i);
			FindLocalFunction(masFixes.Get(masFixes.NumElements() - 1));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindingFixes::Clear(void)
{
	size	i;

	for (i = 0; i < masFixes.NumElements(); i++)
	{
		masFixes.Get(i)->Kill();
	}
	masFixes.ReInit();
	muiChanges++;
	StopFixing();
}


//////////////////////////////////////////////////////////////////////////
//
// What is being fixed over several ticks (Continue) goes no further: a
// new run is starting, whose findings will take the place of these.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindingFixes::StopFixing(void)
{
	maszPending.ReInit();
	mszFixingAll.Clear();
}


size CIDEFindingFixes::NumFixes(void) const { return masFixes.NumElements(); }
size CIDEFindingFixes::NumChanges(void) const { return muiChanges; }
size CIDEFindingFixes::GetFinding(size uiFix) { return masFixes.Get(uiFix)->uiFinding; }  //Its index in the run.
bool CIDEFindingFixes::IsFixing(void) const { return (maszPending.NumElements() > 0) || !mszFixingAll.Empty(); }
size CIDEFindingFixes::NumNotFixed(void) const { return maszNotFixed.NumElements(); }
const char* CIDEFindingFixes::GetNotFixed(size uiIndex) { return maszNotFixed.GetText(uiIndex); }


//////////////////////////////////////////////////////////////////////////
//
// The fix of a finding (its index in the run), -1 if it has none, or has
// had it.
//
//////////////////////////////////////////////////////////////////////////
int32 CIDEFindingFixes::FindFixOf(size uiFinding)
{
	size	i;

	for (i = 0; i < masFixes.NumElements(); i++)
	{
		if (masFixes.Get(i)->uiFinding == uiFinding)
		{
			return (int32)i;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a fix is one Fix All of a check makes: that check's, of a finding
// that isn't excluded in the Inspection Results tab.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindingFixes::IsFixOfCheck(size uiFix, const char* szCheck)
{
	SIDEFindingFix*	psFix;

	psFix = masFixes.Get(uiFix);
	return psFix->szCheck.Equals(szCheck) && mpcContent->GetInspectionResults()->IsFindingOpen(psFix->uiFinding);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether any finding of a check still has a fix, for Fix All.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindingFixes::HasFixOfCheck(const char* szCheck)
{
	size	i;

	for (i = 0; i < masFixes.NumElements(); i++)
	{
		if (IsFixOfCheck(i, szCheck))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the configuration chosen is the one the run read: the fixes are
// refused in any other (D4).
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindingFixes::IsForConfiguration(void)
{
	return mszConfiguration.Equals(mpcContent->GetBuildConfigurations()->GetConfigurationName());
}


//////////////////////////////////////////////////////////////////////////
//
// The first fix whose finding, "[Check] message", has szText in it; -1
// if none (the script's fixfinding).
//
//////////////////////////////////////////////////////////////////////////
int32 CIDEFindingFixes::FindFixWith(const char* szText)
{
	SIDEFindingFix*	psFix;
	CChars			szFinding;
	size			i;
	int32			iResult;

	iResult = -1;
	for (i = 0; (i < masFixes.NumElements()) && (iResult == -1); i++)
	{
		psFix = masFixes.Get(i);
		szFinding.Init("[");
		szFinding.Append(psFix->szCheck);
		szFinding.Append("] ");
		szFinding.Append(psFix->szMessage);
		if (szFinding.Contains(szText))
		{
			iResult = (int32)i;
		}
		szFinding.Kill();
	}
	return iResult;
}


//////////////////////////////////////////////////////////////////////////
//
// What a fix does, as a menu would say it: "Safe Delete Sum(int*, int)".
//
//////////////////////////////////////////////////////////////////////////
char* CIDEFindingFixes::AppendFixName(size uiFix, CChars* pszDest)
{
	SIDEFindingFix*	psFix;
	CChars			szSymbols;
	CArrayChars		aszKeys;
	CFileUtil		cFileUtil;

	psFix = masFixes.Get(uiFix);
	szSymbols.Init(psFix->szSymbol);
	szSymbols.Replace("\n", ", ");
	switch (psFix->eFix)
	{
	case IF_SafeDelete:
		pszDest->Append("Safe Delete ")->Append(szSymbols);
		break;
	case IF_RemoveParameter:
		pszDest->Append("Remove parameter ")->Append(psFix->iParameter + 1)->Append(" of ")->Append(szSymbols);
		break;
	case IF_ReturnVoid:
		pszDest->Append("Make ")->Append(szSymbols)->Append(" return void");
		break;
	case IF_UnifyNames:
		pszDest->Append("Unify Parameter Names of ")->Append(szSymbols);
		break;
	case IF_OptimiseIncludes:
		szSymbols.Set(psFix->szFile);
		cFileUtil.RemovePath(&szSymbols);
		pszDest->Append("Optimise #includes of ")->Append(szSymbols);
		break;
	case IF_Rename:
		pszDest->Append("Rename ")->Append(szSymbols)->Append(" to ")->Append(psFix->szNewName);
		break;
	case IF_RemoveVariable:
		if (szSymbols.StartsWith("@"))
		{
			//A local's key is its place: its name is what a person knows it by.
			szSymbols.Clear();
			GetIDESymbolName(psFix->szSymbol.Text(), &szSymbols);
			pszDest->Append("Remove variable ")->Append(szSymbols);
		}
		else
		{
			pszDest->Append("Remove field ")->Append(szSymbols);
		}
		break;
	case IF_MergeDuplicates:
		aszKeys.Init();
		psFix->szSymbol.Split(&aszKeys, '\n');
		if (!psFix->szStatements.Empty())
		{
			pszDest->Append("Extract Method");
			if (aszKeys.NumElements() > 1)
			{
				pszDest->Append(" from ")->Append((uint32)aszKeys.NumElements())->Append(" places");
			}
			aszKeys.Kill();
			break;
		}
		GetIDEScopedName(aszKeys.GetText(0), pszDest->Append("Merge "));
		pszDest->Append("() and ");
		if (aszKeys.NumElements() == 2)
		{
			GetIDEScopedName(aszKeys.GetText(1), pszDest);
			pszDest->Append("()");
		}
		else
		{
			pszDest->Append((uint32)(aszKeys.NumElements() - 1))->Append(" others");
		}
		aszKeys.Kill();
		break;
	default:
		break;
	}
	szSymbols.Kill();
	return pszDest->Text();
}


//////////////////////////////////////////////////////////////////////////
//
// A fix applied: true if its refactoring was made (for a finding of
// several symbols, the first of them; the rest follow, IsFixing).  bAsk
// for the refactoring's own dialogs, as a person is asked; without, what
// would be asked about stops it and the status line says why.  The fix
// is then forgotten, so its line has none.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindingFixes::Apply(size uiFix, bool bAsk)
{
	SIDEFindingFix*	psFix;
	CChars			szMessage;
	bool			bResult;

	if (!IsForConfiguration())
	{
		szMessage.Init("Analyse Solution read ");
		szMessage.Append(mszConfiguration);
		szMessage.Append(" and the configuration is now ");
		szMessage.Append(mpcContent->GetBuildConfigurations()->GetConfigurationName());
		szMessage.Append(": run it again for this configuration's findings.");
		mpcContent->ShowStatus(szMessage.Text());
		szMessage.Kill();
		return false;
	}
	if (mpcContent->GetBuilding()->IsAnalysing())
	{
		mpcContent->ShowStatus("Analyse Solution is running: its findings will take the place of these.");
		return false;
	}
	if ((maszPending.NumElements() > 0) || IsIndexBusy())
	{
		mpcContent->ShowStatus("The index is being brought up to date: apply the fix when it is.");
		return false;
	}

	psFix = masFixes.Get(uiFix);
	switch (psFix->eFix)
	{
	case IF_SafeDelete:
		maszPending.ReInit();
		psFix->szSymbol.Split(&maszPending, '\n');
		mbPendingAsk = bAsk;
		bResult = DeleteNext();
		break;
	case IF_RemoveParameter:
	case IF_ReturnVoid:
		bResult = ChangeSignature(psFix, bAsk);
		break;
	case IF_UnifyNames:
		bResult = UnifyNames(psFix);
		break;
	case IF_OptimiseIncludes:
		bResult = OptimiseIncludes(psFix);
		break;
	case IF_Rename:
		bResult = Rename(psFix);
		break;
	case IF_RemoveVariable:
		bResult = RemoveVariable(psFix, bAsk);
		break;
	case IF_MergeDuplicates:
		//Its own fix goes with those of the other copies' findings (ForgetMerged).
		return psFix->szStatements.Empty() ? MergeDuplicates(psFix, bAsk) : ExtractRuns(psFix, bAsk);
	default:
		bResult = false;
		break;
	}
	if (bResult)
	{
		RemoveFix(uiFix);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Each tick while a finding of several symbols is being fixed: the next
// is deleted once the index has the last one's edit.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindingFixes::Continue(void)
{
	if (!IsFixing() || mbDeleting)
	{
		return;
	}
	if (IsIndexBusy())
	{
		mpcContent->GetWindow()->RequestTick(IDE_FIX_POLL);
		return;
	}
	if ((maszPending.NumElements() > 0) && mbPendingAsk)
	{
		//Its dialog can't be shown from the tick.
		mpcContent->GetWindow()->Post(this, &CIDEFindingFixes::DeletePosted);
	}
	else if (maszPending.NumElements() > 0)
	{
		DeletePending();
	}
	else
	{
		ApplyNextOfAll();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindingFixes::IsIndexBusy(void)
{
	return mpcContent->GetCodeModel()->IsIndexing() || !mpcContent->GetEditedFiles()->IsCaughtUp();
}


//////////////////////////////////////////////////////////////////////////
//
// A symbol's place now, its definition or else its first declaration,
// opened in its editor with the caret on its name; false if the index
// no longer has it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindingFixes::OpenSymbol(const char* szKey)
{
	SIDELocation	sChosen;
	bool			bResult;

	bResult = mpcContent->GetCodeModel()->FindDefinition(szKey, &sChosen, true);
	if (bResult)
	{
		bResult = mpcContent->GetDocuments()->OpenLocation(&sChosen);
		sChosen.Kill();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindingFixes::ShowGone(const char* szKey)
{
	CChars	szMessage;

	szMessage.Init(szKey);
	szMessage.Append(" is no longer in the code: it was fixed or changed since Analyse Solution ran.");
	mpcContent->ShowStatus(szMessage.Text());
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The next of the symbols to delete that the code still has, deleted by
// Safe Delete: with its dialog if a person asked; else only if nothing
// is left using it and no layout changes (FindLayoutConflicts).  One
// that isn't deleted ends the fix.  True if it was deleted.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindingFixes::DeleteNext(void)
{
	SIDESafeDeletion	sDeletion;
	CArrayChars			aszConflicts;
	CChars				szKey;
	CChars				szMessage;
	bool				bResult;

	szKey.Init();
	while ((maszPending.NumElements() > 0) && szKey.Empty())
	{
		szKey.Set(maszPending.GetText(0));
		maszPending.Remove((size)0);
		if (!mpcContent->GetCodeModel()->HasSymbol(szKey.Text()))
		{
			if (maszPending.NumElements() == 0)
			{
				ShowGone(szKey.Text());
			}
			szKey.Clear();
		}
	}
	if (szKey.Empty() || !OpenSymbol(szKey.Text()))
	{
		szKey.Kill();
		maszPending.ReInit();
		return false;
	}
	szKey.Kill();

	mbDeleting = true;
	if (mbPendingAsk)
	{
		bResult = mpcContent->GetSafeDelete()->ShowSafeDelete();
	}
	else
	{
		bResult = false;
		sDeletion.Init();
		szMessage.Init();
		if (!mpcContent->GetSafeDelete()->FindDeletion(&sDeletion))
		{
			mpcContent->ShowStatus("Nothing to delete at the caret.");
		}
		else if (!sDeletion.bDeletable)
		{
			AppendIDECannot(&szMessage, "delete ", sDeletion.szName.Text(), sDeletion.szWhyNot.Text());
			mpcContent->ShowStatus(szMessage.Text());
		}
		else if (sDeletion.NumUsages() > 0)
		{
			AppendIDECount(szMessage.Append(sDeletion.szName)->Append(" is used in "), sDeletion.NumUsages(), " place", " places")->Append(": nothing was deleted (Safe Delete shows them).");
			mpcContent->ShowStatus(szMessage.Text());
		}
		else
		{
			aszConflicts.Init();
			mpcContent->GetSafeDelete()->FindLayoutConflicts(&sDeletion, &aszConflicts);
			if (aszConflicts.NumElements() > 0)
			{
				//The first, without its full stop: the status line's sentence ends it.
				szKey.Init(aszConflicts.GetText(0));
				szKey.RemoveLastCharacter();
				AppendIDECannot(&szMessage, "delete ", sDeletion.szName.Text(), szKey.Text());
				szKey.Kill();
				mpcContent->ShowStatus(szMessage.Text());
			}
			else
			{
				bResult = mpcContent->GetSafeDelete()->Delete(&sDeletion);
			}
			aszConflicts.Kill();
		}
		szMessage.Kill();
		sDeletion.Kill();
	}
	mbDeleting = false;
	if (!bResult)
	{
		maszPending.ReInit();
	}
	else if (maszPending.NumElements() > 0)
	{
		mpcContent->GetWindow()->RequestTick(IDE_FIX_POLL);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Continue's next deletion that asks, on its own from the window's posted
// calls.  What it waited for may have gone since: the index busy again, the
// symbols forgotten by a new run.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindingFixes::DeletePosted(void)
{
	if ((maszPending.NumElements() > 0) && !mbDeleting && !IsIndexBusy())
	{
		DeletePending();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Another symbol of the finding being fixed: its undo is of that fix too.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindingFixes::DeletePending(void)
{
	if (DeleteNext())
	{
		mpcContent->GetInspectionResults()->FixMade(muiFixedFinding);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// UnusedParameter's and UnusedResult's fix: Change Signature's change
// with the one parameter taken out, or void returned, made at once.
// What stands in the way is shown as Problems Detected (bAsk), or stops
// it.  With a parameter gone the function has another key, which the
// other fixes kept for it are given.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindingFixes::ChangeSignature(SIDEFindingFix* psFix, bool bAsk)
{
	SIDESignature		sSignature;
	SIDESignatureChange	sChange;
	CArrayChars			aszConflicts;
	CChars				szSpec;
	CChars				szProblem;
	CChars				szOldKey;
	CChars				szNewKey;
	size				i;
	size				uiParameters;
	bool				bResult;

	if (!OpenSymbol(psFix->szSymbol.Text()))
	{
		ShowGone(psFix->szSymbol.Text());
		return false;
	}
	bResult = false;
	sSignature.Init();
	szProblem.Init();
	if (!mpcContent->GetSignatures()->FindSignature(&sSignature))
	{
		mpcContent->ShowStatus("There is no function at the caret.");
	}
	else if (!sSignature.bChangeable)
	{
		AppendIDECannot(&szProblem, "change ", sSignature.szName.Text(), sSignature.szWhyNot.Text());
		mpcContent->ShowStatus(szProblem.Text());
	}
	else
	{
		szSpec.Init();
		uiParameters = sSignature.aszOldNames.NumElements();
		if (psFix->eFix == IF_ReturnVoid)
		{
			szSpec.Append("return=void");
		}
		else if (uiParameters <= 1)
		{
			szSpec.Append("-");
		}
		else
		{
			for (i = 0; i < uiParameters; i++)
			{
				if ((int32)i != psFix->iParameter)
				{
					szSpec.Append(szSpec.Empty() ? "" : ";")->Append((int32)i);
				}
			}
		}
		sChange.Init();
		aszConflicts.Init();
		if (((psFix->eFix == IF_RemoveParameter) && (psFix->iParameter >= (int32)uiParameters)) || !mpcContent->GetChangeSignature()->ParseChange(&sSignature, szSpec.Text(), &sChange, &szProblem))
		{
			ShowGone(psFix->szSymbol.Text());
		}
		else
		{
			mpcContent->GetChangeSignature()->FindConflicts(&sSignature, &sChange, &aszConflicts);
			for (i = 0; i < aszConflicts.NumElements(); i++)
			{
				mpcContent->GetScript()->PrintConflict(aszConflicts.GetText(i));
			}
			if (aszConflicts.NumElements() == 0)
			{
				bResult = true;
			}
			else if (bAsk)
			{
				bResult = mpcContent->GetConflicts()->ShowConflicts(&aszConflicts);
			}
			else
			{
				szProblem.Append(aszConflicts.GetText(0));
				szProblem.Append("  Nothing was changed (Change Signature shows what stands in the way).");
				mpcContent->ShowStatus(szProblem.Text());
			}
			if (bResult)
			{
				szOldKey.Init(psFix->szSymbol);
				bResult = mpcContent->GetChangeSignature()->Change(&sSignature, &sChange);
				szNewKey.Init();
				if (bResult && (psFix->eFix == IF_RemoveParameter) && RemoveKeyParameter(szOldKey.Text(), (size)psFix->iParameter, &szNewKey))
				{
					KeyChanged(szOldKey.Text(), szNewKey.Text(), psFix->iParameter);
				}
				szNewKey.Kill();
				szOldKey.Kill();
			}
		}
		aszConflicts.Kill();
		sChange.Kill();
		szSpec.Kill();
	}
	szProblem.Kill();
	sSignature.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A function's key without one of its parameters, from 0: "Sum(int*,
// int)" without the second is "Sum(int*)".  The parameters are the first
// brackets after its name (CAnalysis::FindParametersClose), split at
// the commas outside any brackets of their own (SplitSourceTopLevel),
// the others joined again with ", " as the compiler writes them.  False
// if it has no such parameter.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindingFixes::RemoveKeyParameter(const char* szKey, size uiParameter, CChars* pszDest)
{
	CArrayChars	aszParameters;
	size		uiOpen;
	size		uiClose;
	bool		bResult;

	CAnalysis::FindFunctionName(szKey, &uiOpen);
	uiClose = CAnalysis::FindParametersClose(szKey, uiOpen);
	if (uiClose == 0)
	{
		return false;
	}
	aszParameters.Init();
	SplitSourceTopLevel(&szKey[uiOpen + 1], uiClose - uiOpen - 1, true, &aszParameters);
	bResult = (uiParameter < aszParameters.NumElements()) && !aszParameters.Get(uiParameter)->Empty();
	if (bResult)
	{
		aszParameters.Remove(uiParameter);
		pszDest->Clear();
		pszDest->AppendSubString(szKey, 0, uiOpen + 1);
		aszParameters.Join(pszDest, ", ");
		pszDest->Append(&szKey[uiClose]);
	}
	aszParameters.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A function's key is another now that its parameter iRemoved is gone:
// the fixes kept for it are for the new key, and those for a parameter
// after the one removed are for the one before.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindingFixes::KeyChanged(const char* szOldKey, const char* szNewKey, int32 iRemoved)
{
	SIDEFindingFix*	psFix;
	CChars			szOldLine;
	CChars			szNewLine;
	size			i;

	for (i = 0; i < masFixes.NumElements(); i++)
	{
		psFix = masFixes.Get(i);
		if (psFix->szFunction.Equals(szOldKey))
		{
			psFix->szFunction.Set(szNewKey);
		}
		if (psFix->szSymbol.Equals(szOldKey))
		{
			psFix->szSymbol.Set(szNewKey);
			if ((psFix->eFix == IF_RemoveParameter) && (psFix->iParameter > iRemoved))
			{
				psFix->iParameter--;
			}
		}
		else if (psFix->eFix == IF_MergeDuplicates)
		{
			psFix->szSymbol.Insert(0, '\n');
			psFix->szSymbol.Append('\n');
			szOldLine.Init("\n");
			szOldLine.Append(szOldKey)->Append('\n');
			szNewLine.Init("\n");
			szNewLine.Append(szNewKey)->Append('\n');
			psFix->szSymbol.Replace(szOldLine.Text(), szNewLine.Text());
			psFix->szSymbol.RemoveFromStart(1);
			psFix->szSymbol.RemoveLastCharacter();
			szNewLine.Kill();
			szOldLine.Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// InconsistentDeclarationParameterName's fix: Unify Parameter Names at
// the function's definition.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindingFixes::UnifyNames(SIDEFindingFix* psFix)
{
	if (!OpenSymbol(psFix->szSymbol.Text()))
	{
		ShowGone(psFix->szSymbol.Text());
		return false;
	}
	//Names that are already the same are the finding gone, as much as names made the same.
	mpcContent->GetChangeSignature()->UnifyNames();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// IncludeHygiene's fix: Optimise #includes of the finding's file, which
// takes out every #include of it that isn't needed, not this one alone.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindingFixes::OptimiseIncludes(SIDEFindingFix* psFix)
{
	SIDELocation	sLocation;
	SIDEIncludePlan	sPlan;
	bool			bResult;

	sLocation.Init(psFix->szFile.Text());
	sLocation.iLine = 0;
	sLocation.iColumn = 0;
	bResult = mpcContent->GetDocuments()->OpenLocation(&sLocation);
	sLocation.Kill();
	if (!bResult)
	{
		mpcContent->ShowStatus("The finding's file can't be opened.");
		return false;
	}
	sPlan.Init();
	bResult = mpcContent->GetIncludes()->FindPlanOrSay(&sPlan) && mpcContent->GetIncludes()->Optimise(&sPlan);
	sPlan.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// MemberPrefix's and ParameterPrefix's fix: Rename, without its dialog,
// to the name the finding gives.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindingFixes::Rename(SIDEFindingFix* psFix)
{
	if (!OpenSymbol(psFix->szSymbol.Text()))
	{
		ShowGone(psFix->szSymbol.Text());
		return false;
	}
	return mpcContent->GetRename()->RenameAtCaret(psFix->szNewName.Text());
}


//////////////////////////////////////////////////////////////////////////
//
// UnusedField's, UnusedPrivateMember's and UnusedLocal's fix for a field
// or local nothing reads: Remove field (or Remove variable) at its
// declaration.  Asked (bAsk), its chooser is shown if its writes do
// something besides, and the fix stays until what is chosen there has
// removed it (ForgetRemoved); otherwise
// what they do is kept (Extract), and a layout Problems Detected would
// show stops it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindingFixes::RemoveVariable(SIDEFindingFix* psFix, bool bAsk)
{
	if (psFix->szSymbol.StartsWith("@"))
	{
		if (!FindLocal(psFix))
		{
			return false;
		}
	}
	if (!OpenSymbol(psFix->szSymbol.Text()))
	{
		ShowGone(psFix->szSymbol.Text());
		return false;
	}
	return mpcContent->GetRemoveVariable()->Remove(bAsk ? IRE_Ask : IRE_Extract, bAsk);
}


//////////////////////////////////////////////////////////////////////////
//
// DuplicatedCode's fix for whole bodies: Merge Duplicates of the finding's
// copies.  Asked (bAsk), its dialog says which is kept; otherwise the one
// suggested is, and every copy that can be is merged.  False if the
// finding's own function wasn't, though others were.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindingFixes::MergeDuplicates(SIDEFindingFix* psFix, bool bAsk)
{
	Ptr<CIDEMergeDuplicates>	pMerge;
	SIDEMerging					sMerging;
	CArrayChars					aszKeys;
	CChars						szWhyNot;
	CChars						szName;
	size						uiFinding;
	size						uiOwn;
	bool						bResult;

	pMerge = mpcContent->GetMergeDuplicates();
	uiFinding = psFix->uiFinding;
	aszKeys.Init();
	psFix->szSymbol.Split(&aszKeys, '\n');
	sMerging.Init();
	pMerge->FindMerging(&aszKeys, &sMerging, bAsk);
	if (bAsk || !sMerging.bPossible)
	{
		bResult = pMerge->ShowMerging(&sMerging);
	}
	else
	{
		bResult = pMerge->Merge(&sMerging);
		for (uiOwn = 0; (uiOwn < sMerging.apsCopies.NumElements()) && !sMerging.apsCopies.GetPtr(uiOwn)->szKey.Equals(aszKeys.GetText(0)); uiOwn++);
		if (bResult && (FindFixOf(uiFinding) != -1) && (uiOwn < sMerging.apsCopies.NumElements()))
		{
			szWhyNot.Init((uiOwn == sMerging.uiKept) ? "another copy of it is left" : sMerging.GetPair(sMerging.uiKept, uiOwn)->szWhyNot.Text());
			szName.Init();
			GetIDEScopedName(aszKeys.GetText(0), &szName);
			mpcContent->ShowCannot("merge ", szName.Text(), szWhyNot.Text());
			szName.Kill();
			szWhyNot.Kill();
			bResult = false;
		}
	}
	sMerging.Kill();
	aszKeys.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// DuplicatedCode's fix for a run of statements: Extract Method from the
// places the finding has, with its dialog.  Not without asking (bAsk): the
// function needs a name.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindingFixes::ExtractRuns(SIDEFindingFix* psFix, bool bAsk)
{
	CArrayChars			aszKeys;
	CArrayChars			aszStatements;
	CArrayChars			aszGone;
	CArrayChars			aszGoneStatements;
	CArrayIDEFileRanges	asFound;
	CArrayIDEFileRanges	asPlaces;
	CArrayInt			aiPlaces;
	SIDEExtractRuns		sRuns;
	SIDEFileRange*		psRange;
	size				uiPlace;
	size				i;
	bool				bResult;

	if (!bAsk)
	{
		mpcContent->ShowStatus("Extract Method needs a name for the function: apply its fix from the finding.");
		return false;
	}
	aszKeys.Init();
	aszStatements.Init();
	psFix->szSymbol.Split(&aszKeys, '\n');
	psFix->szStatements.Split(&aszStatements, '\n');
	asFound.Init();
	asPlaces.Init();
	aiPlaces.Init();
	mpcContent->GetEditedFiles()->UpdateEditedTabsNow();
	mpcContent->GetCodeModel()->FindFixRuns(&aszKeys, &aszStatements, &asFound);
	for (i = 0; i < asFound.NumElements(); i++)
	{
		psRange = asFound.Get(i);
		if (!psRange->szFileName.Empty())
		{
			asPlaces.Add()->Init(psRange->szFileName.Text(), psRange->iLine, psRange->iColumn, psRange->iEndLine, psRange->iEndColumn);
			aiPlaces.Add((int)i);
		}
	}

	sRuns.Init();
	bResult = false;
	if (asPlaces.NumElements() < 2)
	{
		mpcContent->ShowCannot("extract ", "a method", "the statements aren't in two places any more: run Analyse Solution again to see what they are the same as now");
	}
	else if (!mpcContent->GetExtractMethod()->FindRuns(&asPlaces, &sRuns))
	{
		mpcContent->ShowCannot("extract ", "a method", sRuns.sExtraction.bPossible ? sRuns.aszLeft.GetText(0) : sRuns.sExtraction.szWhyNot.Text());
	}
	else if (mpcContent->GetExtractMethod()->ShowExtraction(&sRuns.sExtraction, &sRuns))
	{
		bResult = true;
		aszGone.Init();
		aszGoneStatements.Init();
		for (i = 0; i <= sRuns.apsDuplicates.NumElements(); i++)
		{
			if ((i == sRuns.apsDuplicates.NumElements()) || sRuns.apsDuplicates.GetPtr(i)->bChosen)
			{
				uiPlace = (size)aiPlaces.GetValue((i == sRuns.apsDuplicates.NumElements()) ? sRuns.uiPlace : sRuns.apsDuplicates.GetPtr(i)->uiPlace);
				aszGone.Add(aszKeys.GetText(uiPlace));
				aszGoneStatements.Add(aszStatements.GetText(uiPlace));
			}
		}
		ForgetCopies(&aszGone, &aszGoneStatements);
		aszGoneStatements.Kill();
		aszGone.Kill();
	}
	sRuns.Kill();
	aiPlaces.Kill();
	KillIDEFileRanges(&asPlaces);
	KillIDEFileRanges(&asFound);
	aszStatements.Kill();
	aszKeys.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Copies have been merged, from a finding or from the caret: the findings
// of each, of its whole body or of a run in it, are resolved.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindingFixes::ForgetMerged(SIDEMerging* psMerging)
{
	CArrayChars	aszKeys;
	size		i;

	aszKeys.Init();
	for (i = 0; i < psMerging->apsCopies.NumElements(); i++)
	{
		if (psMerging->IsMerged(i))
		{
			aszKeys.Add(psMerging->apsCopies.GetPtr(i)->szKey.Text());
		}
	}
	ForgetCopies(&aszKeys, NULL);
	aszKeys.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Functions' bodies (or the runs paszStatements in them) are written there
// no longer.  A Merge Duplicates finding of one is resolved; one of a copy
// that is left has the others it can still be merged with, and is resolved
// if there are none.  Not one of a run: that is written in the function the
// others became, which the next Analyse finds.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindingFixes::ForgetCopies(CArrayChars* paszKeys, CArrayChars* paszStatements)
{
	SIDEFindingFix*	psFix;
	CArrayChars		aszKeys;
	CArrayChars		aszStatements;
	size			i;
	size			j;
	size			k;
	bool			bGone;
	bool			bOwn;

	for (i = masFixes.NumElements(); i > 0; i--)
	{
		psFix = masFixes.Get(i - 1);
		if ((psFix->eFix != IF_MergeDuplicates) || (paszStatements && psFix->szStatements.Empty()))
		{
			continue;
		}
		aszKeys.Init();
		aszStatements.Init();
		psFix->szSymbol.Split(&aszKeys, '\n');
		psFix->szStatements.Split(&aszStatements, '\n');
		bOwn = false;
		for (j = aszKeys.NumElements(); j > 0; j--)
		{
			bGone = false;
			for (k = 0; (k < paszKeys->NumElements()) && !bGone; k++)
			{
				bGone = paszKeys->Get(k)->Equals(aszKeys.GetText(j - 1)) && (!paszStatements || paszStatements->Get(k)->Equals(aszStatements.GetText(j - 1)));
			}
			if (bGone)
			{
				bOwn |= (j == 1);
				aszKeys.Remove(j - 1);
				if (!psFix->szStatements.Empty())
				{
					aszStatements.Remove(j - 1);
				}
			}
		}
		if (bOwn || ((aszKeys.NumElements() < 2) && psFix->szStatements.Empty()))
		{
			RemoveFix(i - 1);
		}
		else
		{
			psFix->szSymbol.Clear();
			for (k = 0; k < aszKeys.NumElements(); k++)
			{
				psFix->szSymbol.Append((k > 0) ? "\n" : "")->Append(aszKeys.GetText(k));
			}
			if (!psFix->szStatements.Empty())
			{
				psFix->szStatements.Clear();
				for (k = 0; k < aszStatements.NumElements(); k++)
				{
					psFix->szStatements.Append((k > 0) ? "\n" : "")->Append(aszStatements.GetText(k));
				}
			}
			muiChanges++;
		}
		aszStatements.Kill();
		aszKeys.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The function a local's fix is in, kept for FindLocal: nothing for any
// other fix.
//
//////////////////////////////////////////////////////////////////////////
//noinspection RepeatedPattern: the calls are how a symbol's places are asked for; what is done with them differs.
void CIDEFindingFixes::FindLocalFunction(SIDEFindingFix* psFix)
{
	CArrayIDELocations	asLocations;
	uint8				uiKind;
	size				i;

	if ((psFix->eFix != IF_RemoveVariable) || !psFix->szSymbol.StartsWith("@"))
	{
		return;
	}
	asLocations.Init();
	mpcContent->GetCodeModel()->GetSymbolLocations(psFix->szSymbol.Text(), &asLocations, &uiKind);
	for (i = 0; (i < asLocations.NumElements()) && psFix->szFunction.Empty(); i++)
	{
		if ((asLocations.Get(i)->uiRole != CPPIR_Reference) && (asLocations.Get(i)->iContainer >= 0))
		{
			mpcContent->GetCodeModel()->GetSymbolKey(asLocations.Get(i)->iContainer, &psFix->szFunction, &uiKind);
		}
	}
	KillIDELocations(&asLocations);
}


//////////////////////////////////////////////////////////////////////////
//
// Where a local a fix is for is now: its key is its place, which an edit
// above it moves, so it is found by its function and its name, and the fix
// given its key.  False, and the status line says why, if the function has
// no local of that name, or has several and none is where it was.
//
//////////////////////////////////////////////////////////////////////////
bool CIDEFindingFixes::FindLocal(SIDEFindingFix* psFix)
{
	CArrayChars	aszKeys;
	CChars		szName;
	CChars		szMessage;
	bool		bResult;

	szName.Init();
	GetIDESymbolName(psFix->szSymbol.Text(), &szName);
	aszKeys.Init();
	mpcContent->GetCodeModel()->FindLocals(psFix->szFunction.Text(), psFix->szFile.Text(), szName.Text(), &aszKeys);
	bResult = aszKeys.Contains(psFix->szSymbol.Text());
	if (!bResult && (aszKeys.NumElements() == 1))
	{
		psFix->szSymbol.Set(aszKeys.GetText(0));
		bResult = true;
	}
	else if (!bResult && (aszKeys.NumElements() == 0))
	{
		ShowGone(szName.Text());
	}
	else if (!bResult)
	{
		szMessage.Init(psFix->szFunction);
		szMessage.Append(" has ")->Append((int32)aszKeys.NumElements())->Append(" variables named ")->Append(szName)->Append(", moved since Analyse Solution ran: run it again.");
		mpcContent->ShowStatus(szMessage.Text());
		szMessage.Kill();
	}
	aszKeys.Kill();
	szName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A field or local was removed by what was chosen in Remove Variable's
// chooser, after its fix was applied: the fix is forgotten.  Not while Fix
// All goes through the fixes by their places.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindingFixes::ForgetRemoved(const char* szKey)
{
	size	i;

	if (IsFixing())
	{
		return;
	}
	for (i = masFixes.NumElements(); i > 0; i--)
	{
		if ((masFixes.Get(i - 1)->eFix == IF_RemoveVariable) && masFixes.Get(i - 1)->szSymbol.Equals(szKey))
		{
			RemoveFix(i - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every fix of szCheck's findings applied, one at a time on the window's
// tick (Continue), each once the index has the last one's edit; from the
// last (the findings are in place order) back, since a parameter's key
// is its place, and renaming one moves only what comes after it on its
// function's lines.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindingFixes::ApplyAll(const char* szCheck)
{
	if (IsFixing())
	{
		mpcContent->ShowStatus("Fixes are being applied: fix all when they are done.");
		return;
	}
	mszFixingAll.Set(szCheck);
	muiNextOfAll = masFixes.NumElements();
	muiFixedOfAll = 0;
	maszNotFixed.ReInit();
	mpcContent->GetWindow()->RequestTick(IDE_FIX_POLL);
}


//////////////////////////////////////////////////////////////////////////
//
// Fix All's next fix applied; one that isn't made keeps its fix and why
// is kept.  At the end the status line counts them.
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindingFixes::ApplyNextOfAll(void)
{
	CChars	szMessage;
	size	uiFix;
	size	uiFixes;
	bool	bResult;

	while ((muiNextOfAll > 0) && !IsFixOfCheck(muiNextOfAll - 1, mszFixingAll.Text()))
	{
		muiNextOfAll--;
	}
	if (muiNextOfAll == 0)
	{
		szMessage.Init("Fixed ");
		AppendIDECount(&szMessage, muiFixedOfAll, " finding", " findings")->Append(" of ")->Append(mszFixingAll);
		if (maszNotFixed.NumElements() > 0)
		{
			szMessage.Append("; ");
			AppendIDECount(&szMessage, maszNotFixed.NumElements(), " wasn't (it keeps its fix)", " weren't (they keep their fix)");
		}
		szMessage.Append(".");
		mszFixingAll.Clear();
		mpcContent->ShowStatus(szMessage.Text());
		szMessage.Kill();
		return;
	}

	uiFix = muiNextOfAll - 1;
	szMessage.Init();
	AppendFixName(uiFix, &szMessage);
	muiNextOfAll = uiFix;
	uiFixes = masFixes.NumElements();
	bResult = Apply(uiFix, false);
	muiFixedOfAll += uiFixes - masFixes.NumElements();
	if (!bResult)
	{
		szMessage.Append(": ")->Append(mpcContent->GetStatus());
		maszNotFixed.Add(szMessage.Text());
	}
	szMessage.Kill();
	mpcContent->GetWindow()->RequestTick(IDE_FIX_POLL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDEFindingFixes::RemoveFix(size uiFix)
{
	muiFixedFinding = masFixes.Get(uiFix)->uiFinding;
	mpcContent->GetInspectionResults()->FixMade(muiFixedFinding);
	masFixes.Get(uiFix)->Kill();
	masFixes.RemoveAt(uiFix, true);
	if (uiFix < muiNextOfAll)
	{
		muiNextOfAll--;
	}
	muiChanges++;
	mpcContent->GetWindow()->RequestTick(0);
}

