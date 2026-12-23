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
#include "CppCompilerLib/CppTokens.h"
#include "InspectionLib/VariableTypes.h"
#include "IDEContent.h"
#include "IDEText.h"
#include "IDESafeDelete.h"
#include "IDEConflicts.h"
#include "IDELayout.h"
#include "IDEBuilding.h"
#include "IDEFindingFixes.h"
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
//
//////////////////////////////////////////////////////////////////////////
void FindIDEEffects(CIDERefactorUnit* pcUnit, const char* szText, CCPPSyntax* pcNode, CArrayChars* paszDest)
{
	CIDEEffectCollector	cCollector;

	if (!pcNode)
	{
		return;
	}
	cCollector.mpcUnit = pcUnit;
	cCollector.mszText = szText;
	cCollector.mpaszDest = paszDest;
	cCollector.Collect(pcNode);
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
// As JoinIDEStatements, for a statement that is an if's or a loop's whole
// body: several are put in a block, its braces at the indentation of the
// line pcParent's own statement (at uiParent) starts, as only the first
// would be the body.  *puiStart is moved back to where the text goes.
//
//////////////////////////////////////////////////////////////////////////
static void JoinIDEBody(const char* szText, size uiParent, size* puiStart, CArrayChars* paszStatements, CChars* pszDest)
{
	CChars	szIndent;
	size	uiLineStart;

	uiLineStart = SkipIDEBlanksBack(szText, *puiStart);
	if ((uiLineStart > 0) && (szText[uiLineStart - 1] != '\n'))
	{
		//On the if's own line: "if (b) { First(); Second(); }".
		pszDest->Append("{ ");
		JoinIDEStatements(szText, *puiStart, paszStatements, pszDest);
		pszDest->Append(" }");
		return;
	}
	while ((uiParent > 0) && (szText[uiParent - 1] != '\n'))
	{
		uiParent--;
	}
	szIndent.Init();
	szIndent.AppendSubString(szText, uiParent, SkipSourceBlanks(szText, uiParent));
	pszDest->Append(szIndent)->Append("{\n");
	pszDest->AppendSubString(szText, uiLineStart, *puiStart);
	JoinIDEStatements(szText, *puiStart, paszStatements, pszDest);
	pszDest->Append('\n')->Append(szIndent)->Append('}');
	szIndent.Kill();
	*puiStart = uiLineStart;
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
	mszRemoved.Init();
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
	U_Unknown(CChars, mszRemoved);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CIDERemoveVariable::Free(void)
{
	mszRemoved.Kill();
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

	if (!psContext->bSymbol || !IsRemovableKind(psContext->szKey.Text(), psContext->uiKind) || !IsWrittenOnly(psContext->szKey.Text(), psContext->uiKind))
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
// a local named nowhere but its declaration is too.  A write whose value
// is used may be one if it is an assignment, which its value can be left
// of ("if ((mx = Next()) != 0)").
//
//////////////////////////////////////////////////////////////////////////
bool CIDERemoveVariable::IsWrittenOnly(const char* szKey, uint8 uiKind)
{
	CArrayIDELocations	asLocations;
	SIDELocation*		psLocation;
	uint8				uiFound;
	size				i;
	size				uiWrites;
	bool				bResult;

	asLocations.Init();
	bResult = mpcContent->GetCodeModel()->GetSymbolLocations(szKey, &asLocations, &uiFound);
	uiWrites = 0;
	for (i = 0; (i < asLocations.NumElements()) && bResult; i++)
	{
		psLocation = asLocations.Get(i);
		if (psLocation->uiRole != CPPIR_Reference)
		{
			continue;
		}
		if ((psLocation->uiUsage != CPPUT_Write) || ((psLocation->uiFlags & CPPIF_WRITE_READ) && !IsAssigned(psLocation)))
		{
			bResult = false;
		}
		uiWrites++;
	}
	KillIDELocations(&asLocations);
	return bResult && ((uiWrites > 0) || (uiKind != CPPSK_Field));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an = follows the name at psLocation in its file's text.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERemoveVariable::IsAssigned(SIDELocation* psLocation)
{
	CTextFile	cFile;
	const char*	szText;
	size		uiLength;
	size		uiAt;
	bool		bResult;

	cFile.Init();
	bResult = mpcContent->GetDocuments()->GetFileText(psLocation->szFileName.Text(), &cFile, &szText, &uiLength);
	if (bResult)
	{
		uiAt = SkipSourceBlanks(szText, FindIDETextOffset(szText, psLocation->iLine, psLocation->iColumn) + (size)psLocation->iLength);
		bResult = (szText[uiAt] == '=') && (szText[uiAt + 1] != '=');
	}
	cFile.Kill();
	return bResult;
}


void CIDERemoveVariable::RemoveQueued(void) { Remove(IRE_Ask, true); }
void CIDERemoveVariable::ExtractQueued(void) { RemoveChosen(IRE_Extract); }
void CIDERemoveVariable::DeleteQueued(void) { RemoveChosen(IRE_Delete); }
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
// The chooser's choice made.  Once the variable is gone a finding of
// Analyse Solution's for it has no fix left, as when a fix is applied
// without a chooser (CIDEFindingFixes::Apply).
//
//////////////////////////////////////////////////////////////////////////
void CIDERemoveVariable::RemoveChosen(EIDERemoveEffects eEffects)
{
	if (Remove(eEffects, true))
	{
		mpcContent->GetBuilding()->GetFixes()->ForgetRemoved(mszRemoved.Text());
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
		mszRemoved.Set(sRemoval.szKey);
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
		else if ((psLocation->uiRole == CPPIR_Reference) && (psLocation->uiUsage != CPPUT_Write))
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
		psDest->uiWrites += (psLocation->uiRole == CPPIR_Reference) ? 1 : 0;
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
		}
		else
		{
			bResult = PlanDeclaration(psDest, psLocation, eEffects, pcFiles, &psDest->uiEffects);
			psDest->uiDeclarations++;
		}
	}
	KillIDELocations(&asLocations);
	if (bResult && psDest->bField)
	{
		FindIDELayoutConflicts(mpcContent, psDest->szKey.Text(), &psDest->aszConflicts);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The outermost parentheses round pcNode with nothing else in them, or
// pcNode itself.
//
//////////////////////////////////////////////////////////////////////////
static CCPPSyntax* FindOuterParentheses(CCPPSyntax* pcNode)
{
	while (pcNode->mpcParent && (pcNode->mpcParent->GetKind() == CPPS_ParenthesisedExpression))
	{
		pcNode = pcNode->mpcParent;
	}
	return pcNode;
}


//////////////////////////////////////////////////////////////////////////
//
// The write that pcNode, the variable's name at iToken, is written by: the
// nearest assignment it is on the left of, a ++ or -- of it, or an
// initialiser list's entry.  NULL if its statement has none.
//
//////////////////////////////////////////////////////////////////////////
static CCPPSyntax* FindWrite(CCPPSyntax* pcNode, int32 iToken)
{
	CCPPSyntaxBinaryExpression*	pcBinary;
	CCPPSyntaxUnaryExpression*	pcUnary;

	for (; pcNode; pcNode = pcNode->mpcParent)
	{
		switch (pcNode->GetKind())
		{
		case CPPS_BinaryExpression:
			pcBinary = (CCPPSyntaxBinaryExpression*)pcNode;
			if (IsCPPAssignment(pcBinary->meOperator) && pcBinary->mpcLeft && (pcBinary->mpcLeft->miFirstToken <= iToken) && (iToken <= pcBinary->mpcLeft->miLastToken))
			{
				return pcNode;
			}
			break;
		case CPPS_UnaryExpression:
			pcUnary = (CCPPSyntaxUnaryExpression*)pcNode;
			if ((pcUnary->meOperator == CT_Increment) || (pcUnary->meOperator == CT_Decrement))
			{
				return pcNode;
			}
			break;
		case CPPS_MemberInitializer:
			return pcNode;
		case CPPS_ExpressionStatement:
		case CPPS_DeclarationStatement:
		case CPPS_FunctionDefinition:
		case CPPS_LambdaExpression:
			return NULL;
		default:
			break;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether nothing uses the value of pcSide, a side of the comma pcComma:
// its left side's never is; its right side's is if the comma's is.
//
//////////////////////////////////////////////////////////////////////////
static bool IsCommaSideUnused(CCPPSyntaxBinaryExpression* pcComma, CCPPSyntax* pcSide)
{
	CCPPSyntax*					pcParent;
	CCPPSyntaxBinaryExpression*	pcAbove;

	while (pcComma->mpcLeft != pcSide)
	{
		pcSide = FindOuterParentheses(pcComma);
		pcParent = pcSide->mpcParent;
		if (!pcParent)
		{
			return false;
		}
		if ((pcParent->GetKind() == CPPS_ExpressionStatement) || ((pcParent->GetKind() == CPPS_ForStatement) && (((CCPPSyntaxForStatement*)pcParent)->mpcIncrement == pcSide)))
		{
			return true;
		}
		pcAbove = (pcParent->GetKind() == CPPS_BinaryExpression) ? (CCPPSyntaxBinaryExpression*)pcParent : NULL;
		if (!pcAbove || (pcAbove->meOperator != CT_Comma))
		{
			return false;
		}
		pcComma = pcAbove;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The edit that takes out the statement pcStatement, a write alone.  What
// the write does besides, aszEffects, stays in its place, a statement
// each: in braces where it was a loop's or an if's whole body, which is
// left an empty statement if there is nothing to keep.  False if a macro
// makes part of it.
//
//////////////////////////////////////////////////////////////////////////
static bool PlanStatement(CIDERefactorUnit* pcUnit, const char* szText, CCPPSyntax* pcStatement, CArrayChars* paszEffects, CIDETextEdits* pcEdits)
{
	CCPPSyntax*	pcParent;
	CChars		szReplacement;
	size		uiStart;
	size		uiEnd;
	size		uiOther;
	size		uiOtherEnd;
	bool		bWholeBody;
	bool		bResult;

	if (!pcUnit->GetTokensOffsets(szText, pcStatement->miFirstToken, pcStatement->miLastToken, &uiStart, &uiEnd))
	{
		return false;
	}
	pcParent = pcStatement->mpcParent;
	bWholeBody = !pcParent || (pcParent->GetKind() != CPPS_CompoundStatement);
	bResult = true;
	szReplacement.Init();
	if ((paszEffects->NumElements() > 1) && pcParent && bWholeBody)
	{
		bResult = pcUnit->GetTokensOffsets(szText, pcParent->miFirstToken, pcParent->miFirstToken, &uiOther, &uiOtherEnd);
		JoinIDEBody(szText, bResult ? uiOther : uiStart, &uiStart, paszEffects, &szReplacement);
	}
	else if (paszEffects->NumElements() > 0)
	{
		JoinIDEStatements(szText, uiStart, paszEffects, &szReplacement);
	}
	else if (bWholeBody)
	{
		szReplacement.Append(";");
	}
	else
	{
		ExtendIDEDeletion(szText, &uiStart, &uiEnd, true);
	}
	pcEdits->Replace(uiStart, uiEnd, szReplacement.Text());
	szReplacement.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The edit that takes the write pcWrite out of the expression it is in: a
// for statement's increment, or, with pcComma, that comma's side.  What it
// does besides, aszEffects, stays in its place, with commas between.  False
// if a macro makes part of it.
//
//////////////////////////////////////////////////////////////////////////
static bool PlanExpression(CIDERefactorUnit* pcUnit, const char* szText, CCPPSyntax* pcWrite, CCPPSyntaxBinaryExpression* pcComma, CArrayChars* paszEffects, CIDETextEdits* pcEdits)
{
	CCPPSyntax*	pcOther;
	CChars		szReplacement;
	size		uiStart;
	size		uiEnd;
	size		uiOther;
	size		uiOtherEnd;

	if (!pcUnit->GetTokensOffsets(szText, pcWrite->miFirstToken, pcWrite->miLastToken, &uiStart, &uiEnd))
	{
		return false;
	}
	if (paszEffects->NumElements() > 0)
	{
		szReplacement.Init();
		paszEffects->Join(&szReplacement, ", ");
		pcEdits->Replace(uiStart, uiEnd, szReplacement.Text());
		szReplacement.Kill();
		return true;
	}
	if (!pcComma)
	{
		pcEdits->Replace(SkipIDEBlanksBack(szText, uiStart), uiEnd, "");
		return true;
	}

	//"mx = 3, i++" and "i++, mx = 3" are both left "i++".
	pcOther = (pcComma->mpcLeft == pcWrite) ? pcComma->mpcRight : pcComma->mpcLeft;
	if (!pcUnit->GetTokensOffsets(szText, pcOther->miFirstToken, pcOther->miLastToken, &uiOther, &uiOtherEnd))
	{
		return false;
	}
	if (pcOther == pcComma->mpcRight)
	{
		pcEdits->Replace(uiStart, uiOther, "");
	}
	else
	{
		pcEdits->Replace(uiOtherEnd, uiEnd, "");
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The edit that takes out a write of the variable at psLocation: a
// statement that is the write alone goes (it is left an empty statement
// where it is a loop's or an if's whole body, as IntelliJ leaves it); a
// for statement's increment, or a side of a comma whose value isn't
// used, goes from its expression.  With eEffects IRE_Extract, what the
// write does besides stays in its place, a statement each.  An assignment
// whose value is used is left that value (PlanValue).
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
	CCPPSyntax*					pcWrite;
	CCPPSyntax*					pcOuter;
	CCPPSyntax*					pcParent;
	CCPPSyntaxBinaryExpression*	pcComma;
	CArrayChars					aszEffects;
	ECPPSyntax					eKind;
	bool						bResult;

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
	pcWrite = FindWrite(pcNode, iToken);
	if (!pcWrite)
	{
		return Refuse("a place it is written isn't an assignment, a ++ or a --", szFileName, psLocation->iLine);
	}
	if (pcWrite->GetKind() == CPPS_MemberInitializer)
	{
		return PlanInitializer(pcUnit, szText, pcWrite, eEffects, pcEdits, puiEffects, psLocation);
	}

	if (psLocation->uiFlags & CPPIF_WRITE_READ)
	{
		return PlanValue(psLocation, szText, pcEdits);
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
	if (eEffects != IRE_Extract)
	{
		aszEffects.ReInit();
	}

	pcOuter = FindOuterParentheses(pcWrite);
	pcParent = pcOuter->mpcParent;
	eKind = pcParent ? pcParent->GetKind() : CPPS_NumKinds;
	pcComma = (eKind == CPPS_BinaryExpression) ? (CCPPSyntaxBinaryExpression*)pcParent : NULL;
	if (eKind == CPPS_ExpressionStatement)
	{
		bResult = PlanStatement(pcUnit, szText, pcParent, &aszEffects, pcEdits);
	}
	else if ((eKind == CPPS_ForStatement) && (((CCPPSyntaxForStatement*)pcParent)->mpcIncrement == pcOuter))
	{
		bResult = PlanExpression(pcUnit, szText, pcOuter, NULL, &aszEffects, pcEdits);
	}
	else if (pcComma && (pcComma->meOperator == CT_Comma) && IsCommaSideUnused(pcComma, pcOuter))
	{
		bResult = PlanExpression(pcUnit, szText, pcOuter, pcComma, &aszEffects, pcEdits);
	}
	else
	{
		bResult = Refuse("it is written in an expression whose value is used", szFileName, psLocation->iLine);
	}
	if (!bResult && mszProblem.Empty())
	{
		Refuse("a place it is written is partly made by a macro", szFileName, psLocation->iLine);
	}
	aszEffects.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The edits that leave an assignment whose value is used that value, as
// IntelliJ does: "if ((mx = Next()) != 0)" is left "if (Next() != 0)", in
// the parentheses it had only if it is more than one thing.  Refused for
// any other write (++, +=), which reads the variable; where the variable's
// type would change the value; where what is assigned to does something
// ("Next()->mx = 3"); and where the assignment is used as the variable
// itself (its address, a reference to it).
//
//////////////////////////////////////////////////////////////////////////
bool CIDERemoveVariable::PlanValue(SIDELocation* psLocation, const char* szText, CIDETextEdits* pcEdits)
{
	CIDERefactorUnit*			pcUnit;
	CCPPSyntaxBinaryExpression*	pcWrite;
	CCPPSyntax*					pcNode;
	CCPPSyntax*					pcOuter;
	SCPP65Type*					psVariable;
	SCPP65Type*					psValue;
	CArrayChars					aszEffects;
	CChars						szVariable;
	CChars						szValue;
	const char*					szFileName;
	size						uiStart;
	size						uiEnd;
	size						uiValue;
	size						uiValueEnd;
	int32						iToken;
	bool						bResult;

	//What a value's type is, is asked of the file checked.
	szFileName = psLocation->szFileName.Text();
	pcUnit = mcUnits.Get(szFileName);
	iToken = pcUnit ? pcUnit->FindTokenAt(psLocation->iLine, psLocation->iColumn) : -1;
	pcNode = (iToken != -1) ? pcUnit->FindNodeOfTokens(iToken, iToken) : NULL;
	pcWrite = pcNode ? (CCPPSyntaxBinaryExpression*)FindWrite(pcNode, iToken) : NULL;
	if (!pcWrite || !pcUnit->IsChecked())
	{
		return Refuse("a file it is written in couldn't be checked", szFileName, psLocation->iLine);
	}
	if ((pcWrite->GetKind() != CPPS_BinaryExpression) || (pcWrite->meOperator != CT_Assignment))
	{
		return Refuse("it is read", szFileName, psLocation->iLine);
	}

	aszEffects.Init();
	FindIDEEffects(pcUnit, szText, pcWrite->mpcLeft, &aszEffects);
	bResult = (aszEffects.NumElements() == 0);
	aszEffects.Kill();
	if (!bResult)
	{
		return Refuse("it is written in an expression whose value is used, and what it is written by does something", szFileName, psLocation->iLine);
	}

	pcOuter = FindOuterParentheses(pcWrite);
	psVariable = pcUnit->GetPass()->GetType(pcWrite->mpcLeft);
	psValue = pcUnit->GetPass()->GetType(pcWrite->mpcRight);
	szVariable.Init();
	szValue.Init();
	bResult = psVariable && psValue && !psVariable->IsClass() && pcUnit->GetPass()->AppendType(psVariable->Unqualified(), &szVariable) && pcUnit->GetPass()->AppendType(psValue->Unqualified(), &szValue) && szVariable.Equals(szValue.Text());
	szValue.Kill();
	szVariable.Kill();
	if (!bResult)
	{
		return Refuse("it is written in an expression whose value is used, and its type may change the value", szFileName, psLocation->iLine);
	}
	if (pcUnit->GetPass()->FindChanges(pcOuter) != 0)
	{
		return Refuse("the expression it is written in is used as the variable itself", szFileName, psLocation->iLine);
	}

	if (!pcUnit->GetTokensOffsets(szText, pcOuter->miFirstToken, pcOuter->miLastToken, &uiStart, &uiEnd) || !pcUnit->GetTokensOffsets(szText, pcWrite->mpcRight->miFirstToken, pcWrite->mpcRight->miLastToken, &uiValue, &uiValueEnd))
	{
		return Refuse("a place it is written is partly made by a macro", szFileName, psLocation->iLine);
	}
	szValue.Init();
	szValue.AppendSubString(szText, uiValue, uiValueEnd);
	if ((pcOuter != pcWrite) && (IsIDECompoundText(szValue.Text()) || ((uiStart > 0) && IsAsciiNameCharacter(szText[uiStart - 1]))))
	{
		//"return(mx = 3);" is left "return(3);".
		pcUnit->GetTokensOffsets(szText, pcWrite->miFirstToken, pcWrite->miLastToken, &uiStart, &uiEnd);
	}
	szValue.Kill();
	pcEdits->Replace(uiStart, uiValue, "");
	if (uiEnd > uiValueEnd)
	{
		pcEdits->Replace(uiValueEnd, uiEnd, "");
	}
	return true;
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
	szWhyNot = FindTypeRefusal(pcUnit, pcInit, iToken, szFileName, psRemoval);
	if (szWhyNot)
	{
		return Refuse(szWhyNot, szFileName, psLocation->iLine);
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
// Why a variable of the type the declarator pcInit gives it, its name the
// token iToken, can't be removed though nothing reads it, as its writes do
// something (UnusedLocal, UnusedField and UnusedPrivateMember have no fix
// for such variables: CVariableTypes): NULL if they don't.  A reference
// nothing writes may still keep an object with a destructor.
//
//////////////////////////////////////////////////////////////////////////
const char* CIDERemoveVariable::FindTypeRefusal(CIDERefactorUnit* pcUnit, CCPPSyntax* pcInit, int32 iToken, const char* szFileName, SIDERemoval* psRemoval)
{
	CCPPSyntaxSimpleDeclaration*	pcSimple;
	CCPPSyntax*						pcAt;
	CChars							szBefore;
	bool							bIndirect;
	bool							bReference;
	bool							bVolatile;

	pcSimple = (CCPPSyntaxSimpleDeclaration*)pcInit->mpcParent;
	if (!pcSimple || (pcSimple->GetKind() != CPPS_SimpleDeclaration) || !pcSimple->mpcSpecifiers)
	{
		return NULL;
	}
	szBefore.Init();
	pcUnit->AppendTokens(pcSimple->miFirstToken, iToken - 1, &szBefore);
	CVariableTypes::ReadDeclarator(szBefore.Text(), szBefore.Length(), &bIndirect, &bReference, &bVolatile);
	szBefore.Kill();
	if (bReference && (psRemoval->uiWrites > 0))
	{
		return "it is a reference: a write to it is a write to what it is bound to";
	}
	if (bVolatile)
	{
		return "it is volatile: a write to it may do something in a device";
	}
	for (pcAt = pcSimple; psRemoval->bField && pcAt; pcAt = pcAt->mpcParent)
	{
		if ((pcAt->GetKind() == CPPS_ClassSpecifier) && (((CCPPSyntaxClassSpecifier*)pcAt)->meKey == CT_union))
		{
			return "it is a union's: another field of it may read what is written to it";
		}
	}
	if ((!bIndirect || bReference) && HasDestructor(pcUnit, pcSimple, szFileName))
	{
		return "its class has a destructor: what it does as it is made and destroyed would go with it";
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the class the declaration names as its type (not one of its
// template's arguments) has a destructor, its own or a base's: a guard, or
// a holder, does its work as it is made and destroyed, which its writes
// don't show.
//
//////////////////////////////////////////////////////////////////////////
bool CIDERemoveVariable::HasDestructor(CIDERefactorUnit* pcUnit, CCPPSyntaxSimpleDeclaration* pcSimple, const char* szFileName)
{
	SCPPSyntaxRange	sRange;
	CChars			szKey;
	uint8			uiKind;
	int32			iToken;
	int				iDepth;
	bool			bResult;

	szKey.Init();
	iDepth = 0;
	bResult = false;
	for (iToken = pcSimple->mpcSpecifiers->miFirstToken; (iToken <= pcSimple->mpcSpecifiers->miLastToken) && !bResult; iToken++)
	{
		if (pcUnit->IsToken(iToken, "<") || pcUnit->IsToken(iToken, ">") || pcUnit->IsToken(iToken, ">>"))
		{
			iDepth += pcUnit->IsToken(iToken, "<") ? 1 : (pcUnit->IsToken(iToken, ">") ? -1 : -2);
			continue;
		}
		szKey.Clear();
		if ((iDepth == 0) && pcUnit->GetTokensRange(iToken, iToken, &sRange) && mpcContent->GetCodeModel()->GetSymbolAt(szFileName, sRange.iLine, sRange.iColumn, &szKey, &uiKind) && IsCPPClassKind(uiKind))
		{
			bResult = mpcContent->GetCodeModel()->HasDestructor(szKey.Text());
		}
	}
	szKey.Kill();
	return bResult;
}

