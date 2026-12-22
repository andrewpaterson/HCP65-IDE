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
#include "CppCompilerLib/CPPSyntaxes.h"
#include "CppCompilerLib/CPPSyntaxEnums.h"
#include "CppCompilerLib/CppTokens.h"
#include "IDEContent.h"
#include "IDEText.h"
#include "IDESafeDelete.h"
#include "IDEConflicts.h"
#include "IDEContextActions.h"
#include "IDERemoveVariable.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDERemoval::Init(void)
{
	szKey.Init();
	szName.Init();
	bField = false;
	bStatic = false;
	bDestructor = false;
	uiDeclarations = 0;
	uiWrites = 0;
	uiEffects = 0;
	aszConflicts.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDERemoval::Kill(void)
{
	aszConflicts.Kill();
	szName.Kill();
	szKey.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcNode does something besides giving a value (CIDEEffectFinder).
//
//////////////////////////////////////////////////////////////////////////
static bool HasIDEEffects(CCPPSyntax* pcNode)
{
	CIDEEffectFinder	cFinder;

	cFinder.mbEffects = false;
	cFinder.Look(pcNode);
	return cFinder.mbEffects;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
class CIDEEffectCollector : public CCPPSyntaxChildVisitor
{
public:
	CIDERefactorUnit*	mpcUnit;
	const char*			mszText;
	CArrayChars*		mpaszDest;

	void	Visit(CCPPSyntax* pcChild) override	{ Collect(pcChild); }

	void	Take(CCPPSyntax* pcNode)
	{
		size	uiStart;
		size	uiEnd;

		if (mpcUnit->GetTokensOffsets(mszText, pcNode->miFirstToken, pcNode->miLastToken, &uiStart, &uiEnd))
		{
			mpaszDest->Add(mszText, uiStart, uiEnd);
		}
	}

	void	Collect(CCPPSyntax* pcNode)
	{
		ECppTokens	eOperator;

		switch (pcNode->GetKind())
		{
		case CPPS_CallExpression:
		case CPPS_NewExpression:
		case CPPS_DeleteExpression:
		case CPPS_ThrowExpression:
			Take(pcNode);
			return;
		case CPPS_UnaryExpression:
			eOperator = ((CCPPSyntaxUnaryExpression*)pcNode)->meOperator;
			if ((eOperator == CT_Increment) || (eOperator == CT_Decrement))
			{
				Take(pcNode);
				return;
			}
			break;
		case CPPS_BinaryExpression:
			eOperator = ((CCPPSyntaxBinaryExpression*)pcNode)->meOperator;
			if (IsCPPAssignment(eOperator) || (((eOperator == CT_LogicalAnd) || (eOperator == CT_LogicalOr)) && HasIDEEffects(pcNode)))
			{
				//What a && or a || does is done only as its left side says: it is kept whole.
				Take(pcNode);
				return;
			}
			break;
		case CPPS_ConditionalExpression:
			if (HasIDEEffects(pcNode))
			{
				Take(pcNode);
				return;
			}
			break;
		case CPPS_LambdaExpression:
		case CPPS_SizeofExpression:
		case CPPS_NoexceptExpression:
		case CPPS_DecltypeSpecifier:
		case CPPS_TypeidExpression:
			//Not run where it is written.
			return;
		default:
			break;
		}
		pcNode->VisitFields(this);
	}
};


//////////////////////////////////////////////////////////////////////////
//
// What pcNode does besides giving a value, each as it is written in
// szText, the unit's file's text, in paszDest: a call, a new, a delete,
// a throw, a ++ or --, an assignment, or a ?:, && or || that holds one.
// IntelliJ's Extract possible side effects keeps each as a statement.
// How many were added.
//
//////////////////////////////////////////////////////////////////////////
size FindIDEEffects(CIDERefactorUnit* pcUnit, const char* szText, CCPPSyntax* pcNode, CArrayChars* paszDest)
{
	CIDEEffectCollector	cCollector;
	size				uiBefore;

	if (!pcNode)
	{
		return 0;
	}
	uiBefore = paszDest->NumElements();
	cCollector.mpcUnit = pcUnit;
	cCollector.mszText = szText;
	cCollector.mpaszDest = paszDest;
	cCollector.Collect(pcNode);
	return paszDest->NumElements() - uiBefore;
}


//////////////////////////////////////////////////////////////////////////
//
// The statements written in place of one that starts at uiAt in szText:
// each with its semicolon, on lines of their own at its line's
// indentation if it starts its line, else on its line.
//
//////////////////////////////////////////////////////////////////////////
void JoinIDEStatements(const char* szText, size uiAt, CArrayChars* paszStatements, CChars* pszDest)
{
	CChars	szBetween;
	size	uiLineStart;
	size	i;

	szBetween.Init();
	uiLineStart = SkipIDEBlanksBack(szText, uiAt);
	if ((uiLineStart == 0) || (szText[uiLineStart - 1] == '\n'))
	{
		szBetween.Append('\n')->AppendSubString(szText, uiLineStart, uiAt);
	}
	else
	{
		szBetween.Append(' ');
	}
	for (i = 0; i < paszStatements->NumElements(); i++)
	{
		if (i > 0)
		{
			pszDest->Append(szBetween);
		}
		pszDest->Append(paszStatements->GetText(i))->Append(';');
	}
	szBetween.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where a member's key's last scope starts, the "::" before its name
// ("CVat::miCount", "CHolder<ns::CVat>::mx"), NULL if it has none.
//
//////////////////////////////////////////////////////////////////////////
static const char* FindLastIDEScope(const char* szKey)
{
	const char*	szLast;
	int			iDepth;

	szLast = NULL;
	iDepth = 0;
	for (; *szKey != '\0'; szKey++)
	{
		iDepth += (*szKey == '<') ? 1 : ((*szKey == '>') ? -1 : 0);
		if ((iDepth == 0) && (szKey[0] == ':') && (szKey[1] == ':'))
		{
			szLast = szKey;
			szKey++;
		}
	}
	return szLast;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDERemoveVariable::Init(CIDEContent* pcContent)
{
	PreInit();
	mpcContent = pcContent;
	mcUnits.Init(pcContent, true);
	mszProblem.Init();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDERemoveVariable::Class(void)
{
	CIDEFeature::Class();
	U_Unknown(CIDERefactorUnits, mcUnits);
	M_Pointer(mpChooser);
	U_Unknown(CChars, mszProblem);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDERemoveVariable::Free(void)
{
	mszProblem.Kill();
	mcUnits.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// IntelliJ has it only as a quick fix: it has no key and isn't in the
// Refactor menu.  Show Context Actions and a finding's Apply Fix run it.
//
//////////////////////////////////////////////////////////////////////////
void CIDERemoveVariable::AddCommands(Ptr<CCommandSet> pCommands)
{
	pCommands->AddPosted("Refactor.RemoveVariable", "Remove Unused Variable", "", Ptr<CImageCel>(), this, &CIDERemoveVariable::RemoveQueued)->SetEnabledCheck(this, &CIDERemoveVariable::CanRemove);
}


//////////////////////////////////////////////////////////////////////////
//
// Show Context Actions: "Remove field 'mx'" on a field that is written
// but never read, "Remove variable 'i'" on a local that is, or that is
// never used; on its declaration or any place it is named.
//
//////////////////////////////////////////////////////////////////////////
void CIDERemoveVariable::AddContextActions(SIDECaretContext* psContext)
{
	CChars	szCaption;
	CChars	szName;

	if (!psContext->bSymbol || !IsRemovableKind(psContext->szKey.Text(), psContext->uiKind) || !IsWrittenOnly(mpcContent->GetCodeModel(), psContext->szKey.Text(), psContext->uiKind))
	{
		return;
	}
	szName.Init();
	GetIDESymbolName(psContext->szKey.Text(), &szName);
	szCaption.Init((psContext->uiKind == CPPSK_Field) ? "Remove field '" : "Remove variable '");
	szCaption.Append(szName)->Append('\'');
	psContext->OfferAs("Refactor.RemoveVariable", szCaption.Text());
	szCaption.Kill();
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CIDERemoveVariable::CanRemove(void)
{
	return IsSymbolAtCaret();
}


//////////////////////////////////////////////////////////////////////////
//
// A field, or a function's own variable (its key is its place, "@...").
//
//////////////////////////////////////////////////////////////////////////
bool CIDERemoveVariable::IsRemovableKind(const char* szKey, uint8 uiKind)
{
	return (uiKind == CPPSK_Field) || ((uiKind == CPPSK_Variable) && (szKey[0] == '@'));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the index has szKey only written, never read (the unused
// checks' test, CAnalysis::GetUses), and named by no documentation page;
// a local named nowhere but its declaration is too.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERemoveVariable::IsWrittenOnly(CIDECodeModel* pcModel, const char* szKey, uint8 uiKind)
{
	CArrayIDELocations	asLocations;
	SIDELocation*		psLocation;
	uint8				uiFound;
	size				i;
	size				uiWrites;
	bool				bResult;

	asLocations.Init();
	bResult = pcModel->GetSymbolLocations(szKey, &asLocations, &uiFound);
	uiWrites = 0;
	for (i = 0; (i < asLocations.NumElements()) && bResult; i++)
	{
		psLocation = asLocations.Get(i);
		if (psLocation->uiRole != CPPIR_Reference)
		{
			continue;
		}
		if ((psLocation->uiUsage != CPPUT_Write) || (psLocation->uiFlags & CPPIF_WRITE_READ))
		{
			bResult = false;
		}
		uiWrites++;
	}
	KillIDELocations(&asLocations);
	return bResult && ((uiWrites > 0) || (uiKind != CPPSK_Field));
}


void CIDERemoveVariable::RemoveQueued(void) { Remove(IRE_Ask, true); }
void CIDERemoveVariable::ExtractQueued(void) { Remove(IRE_Extract, true); }
void CIDERemoveVariable::DeleteQueued(void) { Remove(IRE_Delete, true); }
Ptr<CMenuContainer> CIDERemoveVariable::GetChooser(void) const { return mpChooser; }
bool CIDERemoveVariable::Refuse(const char* szWhyNot, const char* szFileName, int32 iLine) { return KeepIDERefusal(&mszProblem, szWhyNot, szFileName, iLine); }


//////////////////////////////////////////////////////////////////////////
//
// The chooser's rows: its title, then Extract and Delete.  What is
// chosen is done at the next tick, as Problems Detected may be shown.
//
//////////////////////////////////////////////////////////////////////////
void CIDERemoveVariable::ChooserClicked(CMenuItem* pcItem)
{
	if (&mpChooser->GetItem(1) == pcItem)
	{
		mpcContent->GetWindow()->Post(this, &CIDERemoveVariable::ExtractQueued);
	}
	else if (&mpChooser->GetItem(2) == pcItem)
	{
		mpcContent->GetWindow()->Post(this, &CIDERemoveVariable::DeleteQueued);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The field or local at the caret removed, with every place it is
// written (CIDERemoveVariable's comment).  eEffects says what is done
// with what its writes do besides: IRE_Ask shows the chooser if they do
// anything, and nothing is changed until a row of it is clicked.  bAsk:
// a person asked, so Problems Detected can be shown; otherwise what it
// would show is a reason not to.  False if nothing was changed.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERemoveVariable::Remove(EIDERemoveEffects eEffects, bool bAsk, CChars* pszStatus)
{
	SIDERemoval		sRemoval;
	CIDEFileEdits	cFiles;
	CChars			szMessage;
	bool			bResult;

	mszProblem.Clear();
	sRemoval.Init();
	cFiles.Init(mpcContent);
	bResult = FindRemoval(&sRemoval, (eEffects == IRE_Ask) ? IRE_Extract : eEffects, &cFiles);
	if (bResult && (eEffects == IRE_Ask) && (sRemoval.uiEffects > 0))
	{
		//IntelliJ's chooser, its first row its title.
		if (mpChooser.IsNull())
		{
			OTMallocHeld<CMenuContainer>(mpChooser, mpcContent->GetWindow(), mpcContent->GetTheme());
			mpChooser->GetItemClickEvent()->Add(this, &CIDERemoveVariable::ChooserClicked);
		}
		mpChooser->RemoveAllItems();
		mpChooser->AddItem("Remove Unused Variable")->SetEnabled(false);
		mpChooser->AddItem("Extract possible side effects");
		mpChooser->AddItem("Delete possible side effects");
		mpcContent->GetDocuments()->OpenCaretMenu(mpChooser, 1);
		cFiles.Kill();
		sRemoval.Kill();
		mcUnits.Clear();
		return false;
	}
	if (bResult && cFiles.HasOverlap())
	{
		mszProblem.Set(IDE_EDITS_OVERLAP);
		bResult = false;
	}
	if (bResult && (cFiles.CountNewErrors() > 0))
	{
		bResult = Refuse("the code doesn't compile without it");
	}
	if (bResult && (sRemoval.aszConflicts.NumElements() > 0))
	{
		if (!bAsk)
		{
			//The first, without its full stop: the status line's sentence ends it.
			szMessage.Init(sRemoval.aszConflicts.GetText(0));
			szMessage.RemoveLastCharacter();
			bResult = Refuse(szMessage.Text());
			szMessage.Kill();
		}
		else if (!mpcContent->GetConflicts()->ShowConflicts(&sRemoval.aszConflicts))
		{
			cFiles.Kill();
			sRemoval.Kill();
			mcUnits.Clear();
			return false;
		}
	}

	szMessage.Init();
	if (bResult)
	{
		cFiles.Apply();
		szMessage.Append(sRemoval.bField ? "Removed field " : "Removed variable ")->Append(sRemoval.szName)->Append(": ");
		AppendIDECount(&szMessage, sRemoval.uiDeclarations, " declaration", " declarations");
		if (sRemoval.uiWrites > 0)
		{
			AppendIDECount(szMessage.Append(" and "), sRemoval.uiWrites, " write", " writes");
		}
		if (sRemoval.uiEffects > 0)
		{
			AppendIDECount(szMessage.Append(", "), sRemoval.uiEffects, " side effect", " side effects")->Append((eEffects == IRE_Delete) ? " deleted" : " kept");
		}
		szMessage.Append('.');
	}
	else
	{
		if (sRemoval.szName.Empty() && !sRemoval.szKey.Empty())
		{
			GetIDESymbolName(sRemoval.szKey.Text(), &sRemoval.szName);
		}
		szMessage.Append("Can't remove ")->Append(sRemoval.szName.Empty() ? "what is at the caret" : sRemoval.szName.Text())->Append(": ")->Append(mszProblem)->Append('.');
	}
	mpcContent->ShowStatus(szMessage.Text(), pszStatus);
	szMessage.Kill();
	cFiles.Kill();
	sRemoval.Kill();
	mcUnits.Clear();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The field or local at the caret, and the edits that take it out
// (pcFiles), with eEffects (IRE_Extract or IRE_Delete) saying what is
// done with what its writes do besides.  False, with why in mszProblem,
// if it can't be removed.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERemoveVariable::FindRemoval(SIDERemoval* psDest, EIDERemoveEffects eEffects, CIDEFileEdits* pcFiles)
{
	CIDECodeModel*		pcModel;
	CArrayIDELocations	asLocations;
	SIDELocation*		psLocation;
	uint8				uiKind;
	size				i;
	bool				bResult;

	pcModel = mpcContent->GetCodeModel();
	if (!FindCaretSymbol(&psDest->szKey, &uiKind))
	{
		return Refuse("there is no variable at the caret");
	}
	if (!IsRemovableKind(psDest->szKey.Text(), uiKind))
	{
		return Refuse("only a field or a function's own variable can be");
	}
	psDest->bField = (uiKind == CPPSK_Field);
	if (psDest->bField)
	{
		GetIDEScopedName(psDest->szKey.Text(), &psDest->szName);
	}
	else
	{
		GetIDESymbolName(psDest->szKey.Text(), &psDest->szName);
	}

	//What reads it, or can't be changed, first: nothing is planned for a variable that can't be removed.
	asLocations.Init();
	bResult = pcModel->GetSymbolLocations(psDest->szKey.Text(), &asLocations, &uiKind);
	for (i = 0; (i < asLocations.NumElements()) && bResult; i++)
	{
		psLocation = asLocations.Get(i);
		if ((psLocation->uiRole == CPPIR_Reference) && (psLocation->uiUsage == CPPUT_Documentation))
		{
			bResult = Refuse("a documentation page names it", psLocation->szFileName.Text(), psLocation->iLine);
		}
		else if ((psLocation->uiRole == CPPIR_Reference) && ((psLocation->uiUsage != CPPUT_Write) || (psLocation->uiFlags & CPPIF_WRITE_READ)))
		{
			bResult = Refuse("it is read", psLocation->szFileName.Text(), psLocation->iLine);
		}
		else if (psLocation->uiFlags & CPPIF_MACRO)
		{
			bResult = Refuse("a macro names it", psLocation->szFileName.Text(), psLocation->iLine);
		}
		else if (pcModel->FindProjectOfFile(psLocation->szFileName.Text()) == WORKSPACE_NO_PROJECT)
		{
			bResult = Refuse("it is named in a file that isn't in the solution", psLocation->szFileName.Text(), psLocation->iLine);
		}
	}
	if (!bResult && mszProblem.Empty())
	{
		Refuse("the index doesn't have it");
	}

	for (i = 0; (i < asLocations.NumElements()) && bResult; i++)
	{
		psLocation = asLocations.Get(i);
		if (psLocation->uiRole == CPPIR_Reference)
		{
			bResult = PlanWrite(psLocation, eEffects, pcFiles, &psDest->uiEffects);
			psDest->uiWrites++;
		}
		else
		{
			bResult = PlanDeclaration(psDest, psLocation, eEffects, pcFiles, &psDest->uiEffects);
			psDest->uiDeclarations++;
		}
	}
	KillIDELocations(&asLocations);
	if (bResult && psDest->bDestructor)
	{
		bResult = Refuse("its class has a destructor: what it does as it is made and destroyed would go with it");
	}
	if (bResult && psDest->bField && !psDest->bStatic)
	{
		FindLayoutConflicts(psDest);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The edit that takes out a write of the variable at psLocation: a
// statement that is the write alone goes (it is left an empty statement
// where it is a loop's or an if's whole body, as IntelliJ leaves it); a
// for statement's increment, or a side of a comma whose value isn't
// used, goes from its expression.  With eEffects IRE_Extract, what the
// write does besides stays in its place, a statement each.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERemoveVariable::PlanWrite(SIDELocation* psLocation, EIDERemoveEffects eEffects, CIDEFileEdits* pcFiles, size* puiEffects)
{
	CIDERefactorUnit*			pcUnit;
	CIDETextEdits*				pcEdits;
	const char*					szFileName;
	const char*					szText;
	int32						iToken;
	CCPPSyntax*					pcNode;
	CCPPSyntax*					pcAt;
	CCPPSyntax*					pcWrite;
	CCPPSyntax*					pcOuter;
	CCPPSyntax*					pcParent;
	CCPPSyntax*					pcAbove;
	CCPPSyntaxBinaryExpression*	pcBinary;
	CCPPSyntaxBinaryExpression*	pcComma;
	CArrayChars					aszEffects;
	CChars						szReplacement;
	size						uiStart;
	size						uiEnd;
	size						uiOther;
	size						uiOtherEnd;
	bool						bStop;
	bool						bKeep;
	bool						bUnused;
	bool						bResult;
	ECPPSyntax					eKind;

	szFileName = psLocation->szFileName.Text();
	pcUnit = mcUnits.Get(szFileName);
	if (!pcUnit)
	{
		return Refuse("a file it is written in couldn't be parsed", szFileName, psLocation->iLine);
	}
	szText = pcFiles->GetText(szFileName);
	pcEdits = pcFiles->GetEdits(szFileName);
	iToken = pcUnit->FindTokenAt(psLocation->iLine, psLocation->iColumn);
	pcNode = (iToken != -1) ? pcUnit->FindNodeOfTokens(iToken, iToken) : NULL;
	if (!pcNode || !szText)
	{
		return Refuse("it is written where a macro makes the code, or the configuration leaves it out", szFileName, psLocation->iLine);
	}

	//The write: the nearest assignment its name is on the left of, a ++ or -- of it, or an initialiser list's entry.
	pcWrite = NULL;
	bStop = false;
	for (pcAt = pcNode; pcAt && !pcWrite && !bStop; pcAt = pcAt->mpcParent)
	{
		switch (pcAt->GetKind())
		{
		case CPPS_BinaryExpression:
			pcBinary = (CCPPSyntaxBinaryExpression*)pcAt;
			if (IsCPPAssignment(pcBinary->meOperator) && pcBinary->mpcLeft && (pcBinary->mpcLeft->miFirstToken <= iToken) && (iToken <= pcBinary->mpcLeft->miLastToken))
			{
				pcWrite = pcAt;
			}
			break;
		case CPPS_UnaryExpression:
			if ((((CCPPSyntaxUnaryExpression*)pcAt)->meOperator == CT_Increment) || (((CCPPSyntaxUnaryExpression*)pcAt)->meOperator == CT_Decrement))
			{
				pcWrite = pcAt;
			}
			break;
		case CPPS_MemberInitializer:
			pcWrite = pcAt;
			break;
		case CPPS_ExpressionStatement:
		case CPPS_DeclarationStatement:
		case CPPS_FunctionDefinition:
		case CPPS_LambdaExpression:
			bStop = true;
			break;
		default:
			break;
		}
	}
	if (!pcWrite)
	{
		return Refuse("a place it is written isn't an assignment, a ++ or a --", szFileName, psLocation->iLine);
	}
	if (pcWrite->GetKind() == CPPS_MemberInitializer)
	{
		return PlanInitializer(pcUnit, szText, pcWrite, eEffects, pcEdits, puiEffects, psLocation);
	}

	//What the write does besides: what its target's expression does ("Next()->mx"), and its value.
	aszEffects.Init();
	if (pcWrite->GetKind() == CPPS_BinaryExpression)
	{
		FindIDEEffects(pcUnit, szText, ((CCPPSyntaxBinaryExpression*)pcWrite)->mpcLeft, &aszEffects);
		FindIDEEffects(pcUnit, szText, ((CCPPSyntaxBinaryExpression*)pcWrite)->mpcRight, &aszEffects);
	}
	else
	{
		FindIDEEffects(pcUnit, szText, ((CCPPSyntaxUnaryExpression*)pcWrite)->mpcOperand, &aszEffects);
	}
	*puiEffects += aszEffects.NumElements();
	bKeep = (eEffects == IRE_Extract) && (aszEffects.NumElements() > 0);

	pcOuter = pcWrite;
	while (pcOuter->mpcParent && (pcOuter->mpcParent->GetKind() == CPPS_ParenthesisedExpression))
	{
		pcOuter = pcOuter->mpcParent;
	}
	pcParent = pcOuter->mpcParent;
	eKind = pcParent ? pcParent->GetKind() : CPPS_NumKinds;
	szReplacement.Init();
	bResult = true;
	if (eKind == CPPS_ExpressionStatement)
	{
		bResult = pcUnit->GetTokensOffsets(szText, pcParent->miFirstToken, pcParent->miLastToken, &uiStart, &uiEnd);
		if (bResult && bKeep)
		{
			JoinIDEStatements(szText, uiStart, &aszEffects, &szReplacement);
			pcEdits->Replace(uiStart, uiEnd, szReplacement.Text());
		}
		else if (bResult && pcParent->mpcParent && (pcParent->mpcParent->GetKind() == CPPS_CompoundStatement))
		{
			ExtendIDEDeletion(szText, &uiStart, &uiEnd, true);
			pcEdits->Replace(uiStart, uiEnd, "");
		}
		else if (bResult)
		{
			pcEdits->Replace(uiStart, uiEnd, ";");
		}
	}
	else if ((eKind == CPPS_ForStatement) && (((CCPPSyntaxForStatement*)pcParent)->mpcIncrement == pcOuter))
	{
		bResult = pcUnit->GetTokensOffsets(szText, pcOuter->miFirstToken, pcOuter->miLastToken, &uiStart, &uiEnd);
		if (bResult && bKeep)
		{
			szReplacement.Append(aszEffects.GetText(0));
			for (uiOther = 1; uiOther < aszEffects.NumElements(); uiOther++)
			{
				szReplacement.Append(", ")->Append(aszEffects.GetText(uiOther));
			}
			pcEdits->Replace(uiStart, uiEnd, szReplacement.Text());
		}
		else if (bResult)
		{
			pcEdits->Replace(SkipIDEBlanksBack(szText, uiStart), uiEnd, "");
		}
	}
	else if ((eKind == CPPS_BinaryExpression) && (((CCPPSyntaxBinaryExpression*)pcParent)->meOperator == CT_Comma))
	{
		//A comma's left side's value is never used; its right side's is if the comma's is.
		pcComma = (CCPPSyntaxBinaryExpression*)pcParent;
		bUnused = (pcComma->mpcLeft == pcOuter);
		for (pcAbove = pcComma; !bUnused && pcAbove; pcAbove = pcAbove->mpcParent)
		{
			pcAt = pcAbove;
			while (pcAt->mpcParent && (pcAt->mpcParent->GetKind() == CPPS_ParenthesisedExpression))
			{
				pcAt = pcAt->mpcParent;
			}
			if (!pcAt->mpcParent)
			{
				break;
			}
			eKind = pcAt->mpcParent->GetKind();
			if ((eKind == CPPS_ExpressionStatement) || ((eKind == CPPS_ForStatement) && (((CCPPSyntaxForStatement*)pcAt->mpcParent)->mpcIncrement == pcAt)) ||
				((eKind == CPPS_BinaryExpression) && (((CCPPSyntaxBinaryExpression*)pcAt->mpcParent)->meOperator == CT_Comma) && (((CCPPSyntaxBinaryExpression*)pcAt->mpcParent)->mpcLeft == pcAt)))
			{
				bUnused = true;
			}
			else if (!((eKind == CPPS_BinaryExpression) && (((CCPPSyntaxBinaryExpression*)pcAt->mpcParent)->meOperator == CT_Comma)))
			{
				break;
			}
			pcAbove = pcAt;
		}
		if (!bUnused)
		{
			bResult = Refuse("it is written in an expression whose value is used", szFileName, psLocation->iLine);
		}
		else
		{
			bResult = pcUnit->GetTokensOffsets(szText, pcOuter->miFirstToken, pcOuter->miLastToken, &uiStart, &uiEnd);
			if (bResult && bKeep)
			{
				szReplacement.Append(aszEffects.GetText(0));
				for (uiOther = 1; uiOther < aszEffects.NumElements(); uiOther++)
				{
					szReplacement.Append(", ")->Append(aszEffects.GetText(uiOther));
				}
				pcEdits->Replace(uiStart, uiEnd, szReplacement.Text());
			}
			else if (bResult && (pcComma->mpcLeft == pcOuter))
			{
				//"mx = 3, i++" is left "i++".
				bResult = pcUnit->GetTokensOffsets(szText, pcComma->mpcRight->miFirstToken, pcComma->mpcRight->miLastToken, &uiOther, &uiOtherEnd);
				pcEdits->Replace(uiStart, uiOther, "");
			}
			else if (bResult)
			{
				//"i++, mx = 3" is left "i++".
				bResult = pcUnit->GetTokensOffsets(szText, pcComma->mpcLeft->miFirstToken, pcComma->mpcLeft->miLastToken, &uiOther, &uiOtherEnd);
				pcEdits->Replace(uiOtherEnd, uiEnd, "");
			}
		}
	}
	else
	{
		bResult = Refuse("it is written in an expression whose value is used", szFileName, psLocation->iLine);
	}
	if (!bResult && mszProblem.Empty())
	{
		Refuse("a place it is written is partly made by a macro", szFileName, psLocation->iLine);
	}
	szReplacement.Kill();
	aszEffects.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The edit that takes an entry of a constructor's initialiser list out,
// with its comma, or with the colon if it is the only one.  With
// eEffects IRE_Extract, what its value does besides goes first in the
// constructor's body, a statement each.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERemoveVariable::PlanInitializer(CIDERefactorUnit* pcUnit, const char* szText, CCPPSyntax* pcEntry, EIDERemoveEffects eEffects, CIDETextEdits* pcEdits, size* puiEffects, SIDELocation* psLocation)
{
	CCPPSyntaxFunctionDefinition*	pcDefinition;
	CCPPSyntaxCompoundStatement*	pcBody;
	CArraySyntax*					papcEntries;
	CCPPSyntax*						pcOther;
	CArrayChars						aszEffects;
	CChars							szStatement;
	size							uiEntry;
	size							uiStart;
	size							uiEnd;
	size							uiOther;
	size							uiOtherEnd;
	size							uiAt;
	size							i;
	bool							bResult;
	bool							bIn;

	pcDefinition = (CCPPSyntaxFunctionDefinition*)pcUnit->FindAncestor(pcEntry, CPPS_FunctionDefinition);
	if (!pcDefinition)
	{
		return Refuse("an initialiser list it is written in can't be read", psLocation->szFileName.Text(), psLocation->iLine);
	}
	papcEntries = &pcDefinition->macpMemberInitializers;
	for (uiEntry = 0; (uiEntry < papcEntries->NumElements()) && (papcEntries->GetPtr(uiEntry) != pcEntry); uiEntry++)
	{
	}
	if (!pcUnit->GetTokensOffsets(szText, pcEntry->miFirstToken, pcEntry->miLastToken, &uiStart, &uiEnd) || (uiEntry == papcEntries->NumElements()))
	{
		return Refuse("an initialiser list it is written in is partly made by a macro", psLocation->szFileName.Text(), psLocation->iLine);
	}

	aszEffects.Init();
	FindIDEEffects(pcUnit, szText, ((CCPPSyntaxMemberInitializer*)pcEntry)->mpcInitializer, &aszEffects);
	*puiEffects += aszEffects.NumElements();
	bResult = true;
	if (papcEntries->NumElements() == 1)
	{
		//With the colon, and the blanks before it: "CVat::CVat() : mx(0)" is left "CVat::CVat()".
		bResult = pcUnit->IsToken(pcEntry->miFirstToken - 1, ":") && pcUnit->GetTokensOffsets(szText, pcEntry->miFirstToken - 1, pcEntry->miFirstToken - 1, &uiOther, &uiOtherEnd);
		uiStart = SkipIDEWhiteSpaceBack(szText, uiOther);
	}
	else if (uiEntry + 1 < papcEntries->NumElements())
	{
		//With the comma after it: what follows takes its place.
		pcOther = papcEntries->GetPtr(uiEntry + 1);
		bResult = pcUnit->GetTokensOffsets(szText, pcOther->miFirstToken, pcOther->miLastToken, &uiOther, &uiOtherEnd);
		uiEnd = uiOther;
	}
	else
	{
		//The last: with the comma before it.
		pcOther = papcEntries->GetPtr(uiEntry - 1);
		bResult = pcUnit->GetTokensOffsets(szText, pcOther->miFirstToken, pcOther->miLastToken, &uiOther, &uiOtherEnd);
		uiStart = uiOtherEnd;
	}
	if (!bResult)
	{
		aszEffects.Kill();
		return Refuse("an initialiser list it is written in is partly made by a macro", psLocation->szFileName.Text(), psLocation->iLine);
	}
	pcEdits->Replace(uiStart, uiEnd, "");

	if ((eEffects == IRE_Extract) && (aszEffects.NumElements() > 0))
	{
		pcBody = (CCPPSyntaxCompoundStatement*)pcDefinition->mpcBody;
		if (!pcBody || (pcBody->GetKind() != CPPS_CompoundStatement))
		{
			aszEffects.Kill();
			return Refuse("its constructor's body isn't a block its initialiser's side effects can be kept in", psLocation->szFileName.Text(), psLocation->iLine);
		}
		bIn = (pcBody->macpStatements.NumElements() == 0);
		pcOther = bIn ? NULL : pcBody->macpStatements.GetPtr(0);
		if (bIn)
		{
			bResult = pcUnit->GetTokensOffsets(szText, pcBody->miLastToken, pcBody->miLastToken, &uiAt, &uiOtherEnd);
		}
		else
		{
			bResult = pcUnit->GetTokensOffsets(szText, pcOther->miFirstToken, pcOther->miFirstToken, &uiAt, &uiOtherEnd);
		}
		szStatement.Init();
		for (i = 0; (i < aszEffects.NumElements()) && bResult; i++)
		{
			szStatement.Set(aszEffects.GetText(i));
			szStatement.Append(';');
			InsertIDELineBefore(pcEdits, szText, uiAt, szStatement.Text(), bIn);
		}
		szStatement.Kill();
		if (!bResult)
		{
			Refuse("its constructor's body is partly made by a macro", psLocation->szFileName.Text(), psLocation->iLine);
		}
	}
	aszEffects.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The edit that takes out a declaration or a definition of the variable,
// as Safe Delete takes one out (FindIDEDeclarationRange): the whole
// declaration with its comment lines, or one declarator of several with
// its comma.  A value it is given that does something is kept, with
// eEffects IRE_Extract, where a local's declaration was; there is
// nowhere for one where a field is declared, or a static one defined.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERemoveVariable::PlanDeclaration(SIDERemoval* psRemoval, SIDELocation* psLocation, EIDERemoveEffects eEffects, CIDEFileEdits* pcFiles, size* puiEffects)
{
	CIDERefactorUnit*				pcUnit;
	CIDETextEdits*					pcEdits;
	const char*						szFileName;
	const char*						szText;
	const char*						szWhyNot;
	int32							iToken;
	CCPPSyntax*						pcNode;
	CCPPSyntaxInitDeclarator*		pcInit;
	CCPPSyntax*						pcStatement;
	CCPPSyntaxSimpleDeclaration*	pcSimple;
	SIDEFileRange					sRange;
	CArrayChars						aszEffects;
	CChars							szReplacement;
	size							uiStart;
	size							uiEnd;
	size							uiAfter;
	size							i;
	bool							bStatement;
	bool							bForward;

	szFileName = psLocation->szFileName.Text();
	pcUnit = mcUnits.Get(szFileName);
	szText = pcFiles->GetText(szFileName);
	pcEdits = pcFiles->GetEdits(szFileName);
	iToken = pcUnit ? pcUnit->FindTokenAt(psLocation->iLine, psLocation->iColumn) : -1;
	pcNode = (iToken != -1) ? pcUnit->FindNodeOfTokens(iToken, iToken) : NULL;
	pcInit = pcNode ? (CCPPSyntaxInitDeclarator*)pcUnit->FindAncestor(pcNode, CPPS_InitDeclarator) : NULL;
	if (!pcInit || !szText)
	{
		return Refuse(pcUnit ? "a declaration of it is made by a macro, or is left out by the configuration" : "a file it is declared in couldn't be parsed", szFileName, psLocation->iLine);
	}
	pcStatement = pcUnit->FindAncestor(pcInit, CPPS_DeclarationStatement);
	if (pcStatement && pcStatement->mpcParent && (pcStatement->mpcParent->GetKind() == CPPS_ForStatement) && (((CCPPSyntaxForStatement*)pcStatement->mpcParent)->mpcInitialiser == pcStatement))
	{
		return Refuse("it is declared in a for statement", szFileName, psLocation->iLine);
	}
	pcSimple = (CCPPSyntaxSimpleDeclaration*)pcInit->mpcParent;
	if (pcSimple && (pcSimple->GetKind() == CPPS_SimpleDeclaration) && pcSimple->mpcSpecifiers && (pcSimple->mpcSpecifiers->muiFlags & CPPDS_STATIC) && psRemoval->bField)
	{
		psRemoval->bStatic = true;
	}
	if (!psRemoval->bDestructor && HasDestructor(pcUnit, pcInit, szFileName))
	{
		psRemoval->bDestructor = true;
	}

	sRange.Init(szFileName, 0, 0, 0, 0);
	if (!FindIDEDeclarationRange(pcUnit, psLocation, &sRange, &bStatement, &bForward, &szWhyNot))
	{
		sRange.Kill();
		return Refuse(szWhyNot, szFileName, psLocation->iLine);
	}
	uiStart = FindIDETextOffset(szText, sRange.iLine, sRange.iColumn);
	uiEnd = FindIDETextOffset(szText, sRange.iEndLine, sRange.iEndColumn);
	sRange.Kill();

	aszEffects.Init();
	FindIDEEffects(pcUnit, szText, pcInit->mpcInitializer, &aszEffects);
	*puiEffects += aszEffects.NumElements();
	if ((eEffects == IRE_Extract) && (aszEffects.NumElements() > 0))
	{
		if (psRemoval->bField || !pcStatement)
		{
			aszEffects.Kill();
			return Refuse("the value it is given where it is declared does something, which has nowhere to be kept", szFileName, psLocation->iLine);
		}
		if (!bStatement)
		{
			aszEffects.Kill();
			return Refuse("it is declared with others, and the value it is given does something", szFileName, psLocation->iLine);
		}
		uiAfter = SkipSourceBlanks(szText, uiEnd);
		if (szText[uiAfter] == ';')
		{
			uiEnd = uiAfter + 1;
		}
		szReplacement.Init();
		JoinIDEStatements(szText, uiStart, &aszEffects, &szReplacement);
		pcEdits->Replace(uiStart, uiEnd, szReplacement.Text());
		szReplacement.Kill();
		aszEffects.Kill();
		return true;
	}
	aszEffects.Kill();

	ExtendIDEDeletion(szText, &uiStart, &uiEnd, bStatement);
	if (pcStatement && bStatement)
	{
		//A function's only declaration: the blank line that kept its declarations from its statements goes too.
		i = SkipIDEWhiteSpaceBack(szText, uiStart);
		if ((i > 0) && (szText[i - 1] == '{') && (uiStart > 0) && (szText[uiStart - 1] == '\n'))
		{
			i = SkipIDEBlanksAndReturns(szText, uiEnd);
			if (szText[i] == '\n')
			{
				uiEnd = i + 1;
			}
		}
	}
	pcEdits->Replace(uiStart, uiEnd, "");
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the declarator pcInit declares an object (not a pointer or a
// reference) of a class that has a destructor: a guard, or a holder,
// does its work as it is made and destroyed, which its writes don't show
// (UnusedLocal leaves them out for that).
//
//////////////////////////////////////////////////////////////////////////
bool CIDERemoveVariable::HasDestructor(CIDERefactorUnit* pcUnit, CCPPSyntax* pcInit, const char* szFileName)
{
	CCPPSyntaxSimpleDeclaration*	pcSimple;
	CCPPSyntaxInitDeclarator*		pcDeclarator;
	SCPPSyntaxRange					sRange;
	CChars							szKey;
	CChars							szDestructor;
	CChars							szName;
	uint8							uiKind;
	int32							iToken;
	bool							bResult;

	pcSimple = (CCPPSyntaxSimpleDeclaration*)pcInit->mpcParent;
	pcDeclarator = (CCPPSyntaxInitDeclarator*)pcInit;
	if (!pcSimple || (pcSimple->GetKind() != CPPS_SimpleDeclaration) || !pcSimple->mpcSpecifiers || !pcDeclarator->mpcDeclarator)
	{
		return false;
	}
	for (iToken = pcDeclarator->mpcDeclarator->miFirstToken; iToken < pcDeclarator->mpcDeclarator->miLastToken; iToken++)
	{
		if (pcUnit->IsToken(iToken, "*") || pcUnit->IsToken(iToken, "&") || pcUnit->IsToken(iToken, "&&"))
		{
			return false;
		}
	}

	bResult = false;
	szKey.Init();
	for (iToken = pcSimple->mpcSpecifiers->miFirstToken; (iToken <= pcSimple->mpcSpecifiers->miLastToken) && !bResult; iToken++)
	{
		szKey.Clear();
		if (pcUnit->GetTokensRange(iToken, iToken, &sRange) && mpcContent->GetCodeModel()->GetSymbolAt(szFileName, sRange.iLine, sRange.iColumn, &szKey, &uiKind) && IsCPPClassKind(uiKind))
		{
			szName.Init();
			GetIDESymbolName(szKey.Text(), &szName);
			szDestructor.Init(szKey);
			szDestructor.Append("::~")->Append(szName)->Append("()");
			bResult = mpcContent->GetCodeModel()->HasSymbol(szDestructor.Text());
			szDestructor.Kill();
			szName.Kill();
		}
	}
	szKey.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Each place the size of the field's class is taken (sizeof of the
// class, or of a variable of it), a line of psRemoval->aszConflicts: a
// file's or a device's layout may be the class's, which losing a field
// changes.  Found from the text and the index: the sizeof's operand
// names the class, or names a variable whose declaration's line names
// the class before it (a pointer to it only dereferenced, *p or p[0]).
//
//////////////////////////////////////////////////////////////////////////
void CIDERemoveVariable::FindLayoutConflicts(SIDERemoval* psRemoval)
{
	CIDECodeModel*				pcModel;
	CArrayIDELocations			asClass;
	CArrayIDENameOccurrences	asOccurrences;
	SIDENameOccurrence*			psOccurrence;
	SIDELineCounter				sLines;
	CTextFile					cFile;
	CChars						szClassKey;
	CChars						szClassName;
	CChars						szConflict;
	const char*					szFileName;
	const char*					szText;
	const char*					szLast;
	size						uiLength;
	size						uiStart;
	size						uiEnd;
	size						i;
	size						j;
	int							iDepth;
	uint8						uiKind;

	szLast = FindLastIDEScope(psRemoval->szKey.Text());
	if (!szLast)
	{
		return;
	}
	pcModel = mpcContent->GetCodeModel();
	szClassKey.Init(psRemoval->szKey.Text(), 0, (size)(szLast - psRemoval->szKey.Text()));
	szClassName.Init();
	GetIDESymbolName(szClassKey.Text(), &szClassName);
	asClass.Init();
	pcModel->GetSymbolLocations(szClassKey.Text(), &asClass, &uiKind);
	for (i = 0; i < pcModel->NumProjectFiles(); i++)
	{
		szFileName = pcModel->GetProjectFile(i);
		if (FindSourceFileKind(szFileName) == SFK_Other)
		{
			continue;
		}
		cFile.Init();
		asOccurrences.Init();
		if (mpcContent->GetDocuments()->GetFileText(szFileName, &cFile, &szText, &uiLength) && strstr(szText, "sizeof"))
		{
			sLines.Init(szText);
			FindIDECppOccurrences(szText, uiLength, "sizeof", true, false, &sLines, &asOccurrences);
			for (j = 0; j < asOccurrences.NumElements(); j++)
			{
				psOccurrence = asOccurrences.Get(j);
				if (psOccurrence->bComment)
				{
					continue;
				}
				//Its operand: what its parentheses hold, or the expression after it.
				uiStart = SkipSourceBlanks(szText, psOccurrence->uiStart + 6);
				uiEnd = uiStart;
				if (szText[uiStart] == '(')
				{
					iDepth = 0;
					do
					{
						iDepth += (szText[uiEnd] == '(') ? 1 : ((szText[uiEnd] == ')') ? -1 : 0);
						uiEnd++;
					}
					while ((iDepth > 0) && (szText[uiEnd] != '\0'));
				}
				else
				{
					while ((szText[uiEnd] == '*') || IsAsciiNameCharacter(szText[uiEnd]))
					{
						uiEnd++;
					}
				}
				sLines.Init(szText);
				if (IsLayoutOperand(szText, uiStart, uiEnd, &sLines, szFileName, &asClass))
				{
					sLines.Init(szText);
					sLines.MoveTo(psOccurrence->uiStart);
					szConflict.Init(FindPathFileName(szFileName));
					szConflict.Append(" line ")->Append((int32)(psOccurrence->iLine + 1))->Append(" takes the size of ")->Append(szClassName)->Append(" (");
					szConflict.AppendSubString(szText, psOccurrence->uiStart, uiEnd)->Append("): without ")->Append(psRemoval->szName)->Append(" its layout changes, which a file or a device may depend on.");
					psRemoval->aszConflicts.Add(szConflict.Text());
					szConflict.Kill();
				}
			}
		}
		asOccurrences.Kill();
		cFile.Kill();
	}
	KillIDELocations(&asClass);
	szClassName.Kill();
	szClassKey.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a sizeof's operand, szText from uiStart to uiEnd, is the class
// whose places are pasClass, or a variable of it.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERemoveVariable::IsLayoutOperand(const char* szText, size uiStart, size uiEnd, SIDELineCounter* psLines, const char* szFileName, CArrayIDELocations* pasClass)
{
	CArrayIDELocations	asVariable;
	SIDELocation*		psLocation;
	SIDELocation*		psDeclaration;
	CTextFile			cFile;
	CChars				szKey;
	const char*			szDeclarationText;
	size				uiLength;
	size				uiName;
	size				uiLineStart;
	size				uiClassEnd;
	size				uiDeclaration;
	size				i;
	size				j;
	int32				iLine;
	int32				iColumn;
	uint8				uiKind;
	bool				bDereferenced;
	bool				bPointer;
	bool				bResult;

	//The class named in it.
	for (i = 0; i < pasClass->NumElements(); i++)
	{
		psLocation = pasClass->Get(i);
		if (psLocation->szFileName.Equals(szFileName))
		{
			uiName = FindIDETextOffset(szText, psLocation->iLine, psLocation->iColumn);
			if ((uiStart <= uiName) && (uiName < uiEnd))
			{
				return true;
			}
		}
	}

	//A variable named first in it: "sizeof(sHeader)", "sizeof(*psHeader)", "sizeof(asHeaders)".
	bDereferenced = false;
	for (uiName = uiStart; (uiName < uiEnd) && !IsAsciiNameStart(szText[uiName]); uiName++)
	{
		bDereferenced |= (szText[uiName] == '*');
	}
	if (uiName == uiEnd)
	{
		return false;
	}
	for (i = uiName; (i < uiEnd) && IsAsciiNameCharacter(szText[i]); i++)
	{
	}
	bDereferenced |= (SkipSourceBlanks(szText, i) < uiEnd) && ((szText[SkipSourceBlanks(szText, i)] == '[') || (szText[SkipSourceBlanks(szText, i)] == '-'));
	psLines->Init(szText);
	psLines->MoveTo(uiName);
	iLine = psLines->iLine;
	iColumn = (int32)(uiName - psLines->uiLineStart);
	szKey.Init();
	bResult = false;
	if (mpcContent->GetCodeModel()->GetSymbolAt(szFileName, iLine, iColumn, &szKey, &uiKind) && ((uiKind == CPPSK_Variable) || (uiKind == CPPSK_Field) || (uiKind == CPPSK_Parameter)))
	{
		asVariable.Init();
		mpcContent->GetCodeModel()->GetSymbolLocations(szKey.Text(), &asVariable, &uiKind);
		psDeclaration = NULL;
		for (i = 0; (i < asVariable.NumElements()) && !psDeclaration; i++)
		{
			psDeclaration = (asVariable.Get(i)->uiRole != CPPIR_Reference) ? asVariable.Get(i) : NULL;
		}
		for (j = 0; psDeclaration && (j < pasClass->NumElements()) && !bResult; j++)
		{
			psLocation = pasClass->Get(j);
			if (psLocation->szFileName.Equals(psDeclaration->szFileName) && (psLocation->iLine == psDeclaration->iLine) && (psLocation->iColumn < psDeclaration->iColumn))
			{
				//Its declaration names the class before it: a pointer to it counts only dereferenced (a reference's
				//size is its class's).
				cFile.Init();
				if (mpcContent->GetDocuments()->GetFileText(psDeclaration->szFileName.Text(), &cFile, &szDeclarationText, &uiLength))
				{
					uiLineStart = FindIDETextOffset(szDeclarationText, psDeclaration->iLine, 0);
					uiClassEnd = uiLineStart + (size)psLocation->iColumn + (size)psLocation->iLength;
					uiDeclaration = uiLineStart + (size)psDeclaration->iColumn;
					bPointer = false;
					for (i = uiClassEnd; i < uiDeclaration; i++)
					{
						bPointer |= (szDeclarationText[i] == '*');
					}
					bResult = !bPointer || bDereferenced;
				}
				cFile.Kill();
			}
		}
		KillIDELocations(&asVariable);
	}
	szKey.Kill();
	return bResult;
}

