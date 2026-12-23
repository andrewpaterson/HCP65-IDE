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
#include "BaseLib/ArrayRecords.h"
#include "CppCompilerLib/CPPSyntaxCaseStatement.h"
#include "CppCompilerLib/CPPSyntaxInitDeclarator.h"
#include "CppCompilerLib/CPPSyntaxSimpleDeclaration.h"
#include "CppCompilerLib/CPPSyntaxUnaryExpression.h"
#include "InspectionLib/DuplicatedCode.h"
#include "IDEContent.h"
#include "IDEDuplicateMatcher.h"
#include "IDEIntroduceVariable.h"
#include "IDEText.h"
#include "IDELiterals.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDELiteralDifference::Init(void)
{
	uiStart = 0;
	uiEnd = 0;
	szHere.Init();
	szThere.Init();
	szType.Init();
	szName.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDELiteralDifference::Kill(void)
{
	szName.Kill();
	szType.Kill();
	szThere.Kill();
	szHere.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDELiteralParameter::Init(void)
{
	aiStarts.Init();
	aiEnds.Init();
	szValue.Init();
	aszValues.Init();
	szType.Init();
	szName.Init();
	bNeeded = true;
	bNamed = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SIDELiteralParameter::Kill(void)
{
	szName.Kill();
	szType.Kill();
	aszValues.Kill();
	szValue.Kill();
	aiEnds.Kill();
	aiStarts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether any of a node's tokens is szText.
//
//////////////////////////////////////////////////////////////////////////
static bool HasIDEToken(CIDERefactorUnit* pcUnit, CCPPSyntax* pcNode, const char* szText)
{
	int32	i;

	for (i = pcNode->miFirstToken; (i >= 0) && (i <= pcNode->miLastToken); i++)
	{
		if (pcUnit->IsToken(i, szText))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Why a literal can't be a variable where it is written, NULL if it can: the
// compiler has to know its value there, or what it is written in would be
// something else with a variable in it.
//
//////////////////////////////////////////////////////////////////////////
static const char* GetIDELiteralPlaceProblem(CIDERefactorUnit* pcUnit, CCPPSyntax* pcLiteral, bool bString)
{
	CCPPSyntaxInitDeclarator*		pcInit;
	CCPPSyntaxSimpleDeclaration*	pcDeclaration;
	CCPPSyntax*						pcChild;
	CCPPSyntax*						pcParent;

	pcChild = pcLiteral;
	for (pcParent = pcLiteral->mpcParent; pcParent && (pcParent->GetKind() != CPPS_FunctionDefinition); pcParent = pcParent->mpcParent)
	{
		switch (pcParent->GetKind())
		{
			case CPPS_CaseStatement:
				if (((CCPPSyntaxCaseStatement*)pcParent)->mpcValue == pcChild)
				{
					return "a case's value has to be a constant";
				}
				break;

			case CPPS_ArraySuffix:
				return "an array's size has to be a constant";

			case CPPS_InitDeclarator:
				pcInit = (CCPPSyntaxInitDeclarator*)pcParent;
				pcDeclaration = pcInit->GetDeclaration();
				if (bString && pcInit->mpcDeclarator && HasIDEToken(pcUnit, pcInit->mpcDeclarator, "["))
				{
					return "an array is given it";
				}
				if (pcDeclaration && (HasIDEToken(pcUnit, pcDeclaration, "constexpr") || (!bString && pcUnit->IsToken(pcDeclaration->miFirstToken, "const"))))
				{
					return "a constant is given it";
				}
				break;

			case CPPS_Name:
			case CPPS_NameComponent:
			case CPPS_TypeId:
				return "a template's argument has to be a constant";

			case CPPS_InitializerList:
				return "it is written in { }";

			case CPPS_LambdaExpression:
			case CPPS_ClassSpecifier:
				return "it is in a function in the function";

			case CPPS_SizeofExpression:
			case CPPS_StaticAssert:
			case CPPS_EnumSpecifier:
			case CPPS_AlignasSpecifier:
			case CPPS_DecltypeSpecifier:
			case CPPS_NoexceptExpression:
			case CPPS_TypeidExpression:
			case CPPS_TypeTraitExpression:
			case CPPS_Attribute:
			case CPPS_SkippedStatement:
				return "it has to be a constant where it is";

			default:
				break;
		}
		pcChild = pcParent;
	}
	return pcParent ? NULL : "it isn't in a function";
}


//////////////////////////////////////////////////////////////////////////
//
// A literal's node with a number's - in front of it, and its type in a checked
// unit; NULL, and why, if it can't be a parameter.
//
//////////////////////////////////////////////////////////////////////////
static CCPPSyntax* FindIDELiteral(CIDEContent* pcContent, CIDERefactorUnit* pcUnit, int32 iToken, SIDEIntroduction* psIntroduction, SCPPSyntaxRange* psRange, const char** pszWhyNot)
{
	CCPPSyntax*	pcLiteral;
	SCPP65Type*	psType;
	bool		bString;
	bool		bWritten;

	pcLiteral = pcUnit->FindNodeOfTokens(iToken, iToken);
	if (!pcLiteral || ((pcLiteral->GetKind() != CPPS_LiteralExpression) && (pcLiteral->GetKind() != CPPS_StringExpression)))
	{
		*pszWhyNot = "it can't be read";
		return NULL;
	}
	if (pcLiteral->miFirstToken != pcLiteral->miLastToken)
	{
		*pszWhyNot = "it is part of a longer string";
		return NULL;
	}
	bString = pcLiteral->GetKind() == CPPS_StringExpression;
	if (pcLiteral->mpcParent && (pcLiteral->mpcParent->GetKind() == CPPS_UnaryExpression) && (((CCPPSyntaxUnaryExpression*)pcLiteral->mpcParent)->meOperator == CT_Subtract))
	{
		pcLiteral = pcLiteral->mpcParent;
	}
	if (!pcUnit->GetTokensRange(pcLiteral->miFirstToken, pcLiteral->miLastToken, psRange))
	{
		*pszWhyNot = "a macro has it";
		return NULL;
	}
	*pszWhyNot = GetIDELiteralPlaceProblem(pcUnit, pcLiteral, bString);
	if (*pszWhyNot)
	{
		return NULL;
	}

	//A string's is const char*, not the array it is.
	psType = pcUnit->GetPass()->GetType(pcLiteral);
	bWritten = false;
	if (psType && psType->IsArray())
	{
		bWritten = pcUnit->GetPass()->AppendType(psType->psBase, &psIntroduction->szType);
		psIntroduction->szType.Append('*');
	}
	else if (psType)
	{
		bWritten = pcUnit->GetPass()->AppendType(psType->Unqualified(), &psIntroduction->szType);
	}
	if (!bWritten)
	{
		*pszWhyNot = "its type couldn't be worked out";
		return NULL;
	}
	pcContent->GetIntroduceVariable()->SuggestName(pcUnit, pcLiteral, psIntroduction);
	return pcLiteral;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether any literal of some code is another in a copy of it, which is the
// same but for them and its variables' names.
//
//////////////////////////////////////////////////////////////////////////
bool IsIDELiteralDifferent(CIDERefactorUnit* pcHere, int32 iHere, int32 iTokens, CIDERefactorUnit* pcThere, int32 iThere)
{
	CChars	szHere;
	CChars	szThere;
	int32	i;
	char	cKind;
	bool	bDifferent;

	bDifferent = false;
	for (i = 0; (i < iTokens) && !bDifferent; i++)
	{
		if (CIDEDuplicateMatcher::IsLiteral(pcHere, iHere + i, &cKind))
		{
			szHere.Init();
			szThere.Init();
			pcHere->AppendTokens(iHere + i, iHere + i, &szHere);
			pcThere->AppendTokens(iThere + i, iThere + i, &szThere);
			bDifferent = !szHere.Equals(szThere);
			szThere.Kill();
			szHere.Kill();
		}
	}
	return bDifferent;
}


//////////////////////////////////////////////////////////////////////////
//
// The literals that differ between some code and a copy of it, which are the
// same but for their literals and their variables' names, in checked units.
// pszWhyNot, empty before, says why if one can't be a parameter, or if they
// would take more of them than there may be.
//
//////////////////////////////////////////////////////////////////////////
void FindIDELiteralDifferences(CIDEContent* pcContent, CIDERefactorUnit* pcHere, int32 iHere, int32 iTokens, CIDERefactorUnit* pcThere, int32 iThere, CArrayIDELiteralDifferences* pasDest, CChars* pszWhyNot)
{
	CArrayIDELiteralCopies		apasCopies;
	CArrayIDELiteralParameters	asParameters;
	CArrayChars					aszUsed;
	CArrayInt					aiLeft;
	SIDELiteralDifference*		psDifference;
	SIDEIntroduction			sHere;
	SIDEIntroduction			sThere;
	CCPPSyntax*					pcLiteral;
	SCPPSyntaxRange				sRange;
	SCPPSyntaxRange				sRangeThere;
	CTextFile					cFile;
	CChars						szHere;
	CChars						szThere;
	const char*					szText;
	const char*					szProblem;
	size						uiLength;
	int32						i;
	char						cKind;

	cFile.Init();
	if (!pcContent->GetDocuments()->GetFileText(pcHere->GetFileName(), &cFile, &szText, &uiLength))
	{
		pszWhyNot->Append("its file can't be read");
		cFile.Kill();
		return;
	}
	for (i = 0; (i < iTokens) && pszWhyNot->Empty(); i++)
	{
		if (!CIDEDuplicateMatcher::IsLiteral(pcHere, iHere + i, &cKind))
		{
			continue;
		}
		szHere.Init();
		szThere.Init();
		pcHere->AppendTokens(iHere + i, iHere + i, &szHere);
		pcThere->AppendTokens(iThere + i, iThere + i, &szThere);
		if (!szHere.Equals(szThere))
		{
			sHere.Init();
			sThere.Init();
			szProblem = NULL;
			pcLiteral = FindIDELiteral(pcContent, pcHere, iHere + i, &sHere, &sRange, &szProblem);
			if (pcLiteral && FindIDELiteral(pcContent, pcThere, iThere + i, &sThere, &sRangeThere, &szProblem))
			{
				if (!sHere.szType.Equals(sThere.szType))
				{
					szProblem = "they are of two types";
				}
				else
				{
					psDifference = pasDest->Add();
					psDifference->Init();
					FindIDERangeOffsets(szText, &sRange, &psDifference->uiStart, &psDifference->uiEnd);
					pcHere->AppendTokens(pcLiteral->miFirstToken, pcLiteral->miLastToken, &psDifference->szHere);
					pcThere->AppendTokens(iThere + pcLiteral->miFirstToken - iHere, iThere + pcLiteral->miLastToken - iHere, &psDifference->szThere);
					psDifference->szType.Set(sHere.szType);
					psDifference->szName.Set(sHere.szSuggested);
				}
			}
			if (szProblem)
			{
				pszWhyNot->Append("its literals differ (")->Append(szThere)->Append(" for ")->Append(szHere)->Append(") where they can't be a parameter: ")->Append(szProblem);
			}
			sThere.Kill();
			sHere.Kill();
		}
		szThere.Kill();
		szHere.Kill();
	}
	cFile.Kill();

	if (pszWhyNot->Empty())
	{
		apasCopies.Init();
		apasCopies.Add(pasDest);
		aszUsed.Init();
		asParameters.Init();
		aiLeft.Init();
		ChooseIDELiteralParameters(&apasCopies, &aszUsed, &asParameters, &aiLeft);
		if (aiLeft.GetValue(0) > DUPLICATED_CODE_MAXIMUM_LITERALS)
		{
			pszWhyNot->Append((int32)aiLeft.GetValue(0))->Append(" of its literals differ, and at most ")->Append((int32)DUPLICATED_CODE_MAXIMUM_LITERALS)->Append(" can be made parameters");
		}
		aiLeft.Kill();
		KillRecords(&asParameters);
		aszUsed.Kill();
		apasCopies.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The parameters that code takes for some of its copies: one for all of its
// literals that are the same there and the same in each copy.
//
//////////////////////////////////////////////////////////////////////////
static void MakeIDELiteralParameters(CArrayIDELiteralCopies* papasCopies, CArrayInt* paiLeft, CArrayIDELiteralParameters* pasDest)
{
	CArrayIDELiteralParameters	asPlaces;
	SIDELiteralDifference*		psDifference;
	SIDELiteralParameter*		psPlace;
	SIDELiteralParameter*		psParameter;
	size						uiPlace;
	size						i;
	size						j;
	size						k;
	bool						bSame;

	//Each place first, by where it is, with what each copy has there.
	asPlaces.Init();
	for (i = 0; i < papasCopies->NumElements(); i++)
	{
		for (j = 0; (paiLeft->GetValue(i) == 0) && (j < papasCopies->GetPtr(i)->NumElements()); j++)
		{
			psDifference = papasCopies->GetPtr(i)->Get(j);
			for (uiPlace = 0; (uiPlace < asPlaces.NumElements()) && ((size)asPlaces.Get(uiPlace)->aiStarts.GetValue(0) < psDifference->uiStart); uiPlace++);
			if ((uiPlace == asPlaces.NumElements()) || ((size)asPlaces.Get(uiPlace)->aiStarts.GetValue(0) != psDifference->uiStart))
			{
				psPlace = asPlaces.InsertAt(uiPlace);
				psPlace->Init();
				psPlace->aiStarts.Add((int)psDifference->uiStart);
				psPlace->aiEnds.Add((int)psDifference->uiEnd);
				psPlace->szValue.Set(psDifference->szHere);
				psPlace->szType.Set(psDifference->szType);
				psPlace->szName.Set(psDifference->szName);
				for (k = 0; k < papasCopies->NumElements(); k++)
				{
					psPlace->aszValues.Add(psDifference->szHere.Text());
				}
			}
			asPlaces.Get(uiPlace)->aszValues.Get(i)->Set(psDifference->szThere);
		}
	}

	for (i = 0; i < asPlaces.NumElements(); i++)
	{
		psPlace = asPlaces.Get(i);
		bSame = false;
		for (j = 0; (j < pasDest->NumElements()) && !bSame; j++)
		{
			psParameter = pasDest->Get(j);
			bSame = psParameter->szValue.Equals(psPlace->szValue) && psParameter->szType.Equals(psPlace->szType);
			for (k = 0; (k < psPlace->aszValues.NumElements()) && bSame; k++)
			{
				bSame = psParameter->aszValues.Get(k)->Equals(psPlace->aszValues.GetText(k));
			}
			if (bSame)
			{
				psParameter->aiStarts.Add(psPlace->aiStarts.GetValue(0));
				psParameter->aiEnds.Add(psPlace->aiEnds.GetValue(0));
			}
		}
		if (bSame)
		{
			psPlace->Kill();
		}
		else
		{
			*pasDest->Add() = *psPlace;
		}
	}
	asPlaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The parameters code takes for as many of its copies as it can without there
// being too many, in their order, each with a name nothing in paszUsed has.
// paiLeft is given 0 for each copy it is for, and for one it isn't how many
// there would be with it.
//
//////////////////////////////////////////////////////////////////////////
void ChooseIDELiteralParameters(CArrayIDELiteralCopies* papasCopies, CArrayChars* paszUsed, CArrayIDELiteralParameters* pasDest, CArrayInt* paiLeft)
{
	CArrayIDELiteralParameters	asTried;
	SIDELiteralParameter*		psParameter;
	CChars						szBase;
	size						i;
	size						j;
	int32						iNumber;
	bool						bTaken;

	paiLeft->ReInit();
	for (i = 0; i < papasCopies->NumElements(); i++)
	{
		paiLeft->Add(1);
	}
	for (i = 0; i < papasCopies->NumElements(); i++)
	{
		paiLeft->SetValue(i, 0);
		asTried.Init();
		MakeIDELiteralParameters(papasCopies, paiLeft, &asTried);
		if (asTried.NumElements() > DUPLICATED_CODE_MAXIMUM_LITERALS)
		{
			paiLeft->SetValue(i, (int)asTried.NumElements());
		}
		KillRecords(&asTried);
	}
	MakeIDELiteralParameters(papasCopies, paiLeft, pasDest);
	for (i = 0; i < pasDest->NumElements(); i++)
	{
		psParameter = pasDest->Get(i);
		szBase.Init(psParameter->szName);
		iNumber = 1;
		do
		{
			bTaken = paszUsed->Contains(psParameter->szName.Text());
			for (j = 0; j < i; j++)
			{
				bTaken |= pasDest->Get(j)->szName.Equals(psParameter->szName);
			}
			if (bTaken)
			{
				iNumber++;
				psParameter->szName.Set(szBase);
				psParameter->szName.Append(iNumber);
			}
		}
		while (bTaken);
		szBase.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Which of the parameters the copies being replaced need (paiMerged, by their
// numbers): one of the others may be the only one with another literal there.
//
//////////////////////////////////////////////////////////////////////////
void FindIDELiteralsNeeded(CArrayIDELiteralParameters* pasParameters, CArrayInt* paiMerged)
{
	SIDELiteralParameter*	psParameter;
	size					i;
	size					j;

	for (i = 0; i < pasParameters->NumElements(); i++)
	{
		psParameter = pasParameters->Get(i);
		psParameter->bNeeded = false;
		for (j = 0; j < paiMerged->NumElements(); j++)
		{
			psParameter->bNeeded |= !psParameter->aszValues.Get((size)paiMerged->GetValue(j))->Equals(psParameter->szValue);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each literal a parameter is in place of made its name, in the text of the
// code's file.
//
//////////////////////////////////////////////////////////////////////////
void ReplaceIDELiterals(CArrayIDELiteralParameters* pasParameters, const char* szText, CIDETextEdits* pcEdits)
{
	SIDELiteralParameter*	psParameter;
	CChars					szName;
	size					uiStart;
	size					i;
	size					j;

	for (i = 0; i < pasParameters->NumElements(); i++)
	{
		psParameter = pasParameters->Get(i);
		for (j = 0; psParameter->bNeeded && (j < psParameter->aiStarts.NumElements()); j++)
		{
			//"return-1" has nothing between them.
			uiStart = (size)psParameter->aiStarts.GetValue(j);
			szName.Init(((uiStart > 0) && IsAsciiNameCharacter(szText[uiStart - 1])) ? " " : "");
			szName.Append(psParameter->szName);
			pcEdits->Replace(uiStart, (size)psParameter->aiEnds.GetValue(j), szName.Text());
			szName.Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The parameters as the function declares them after its others ("int iCount,
// int iValue"), or by themselves (bFirst).  How many.
//
//////////////////////////////////////////////////////////////////////////
size AppendIDELiteralDeclarations(CArrayIDELiteralParameters* pasParameters, bool bFirst, CChars* pszDest)
{
	SIDELiteralParameter*	psParameter;
	size					uiCount;
	size					i;

	uiCount = 0;
	for (i = 0; i < pasParameters->NumElements(); i++)
	{
		psParameter = pasParameters->Get(i);
		if (psParameter->bNeeded)
		{
			pszDest->Append((bFirst && (uiCount == 0)) ? "" : ", ")->Append(psParameter->szType)->Append(' ')->Append(psParameter->szName);
			uiCount++;
		}
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
// What a call gives them, after its other arguments or by themselves: a
// copy's values, or the code's own (uiCopy MAX_SIZE).  How many.
//
//////////////////////////////////////////////////////////////////////////
size AppendIDELiteralArguments(CArrayIDELiteralParameters* pasParameters, size uiCopy, bool bFirst, CChars* pszDest)
{
	SIDELiteralParameter*	psParameter;
	size					uiCount;
	size					i;

	uiCount = 0;
	for (i = 0; i < pasParameters->NumElements(); i++)
	{
		psParameter = pasParameters->Get(i);
		if (psParameter->bNeeded)
		{
			pszDest->Append((bFirst && (uiCount == 0)) ? "" : ", ")->Append((uiCopy == MAX_SIZE) ? psParameter->szValue.Text() : psParameter->aszValues.GetText(uiCopy));
			uiCount++;
		}
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
// ", given 3 and "a"": what a copy gives the parameters, after what else is
// said of it; nothing if there are none.
//
//////////////////////////////////////////////////////////////////////////
void AppendIDELiteralsGiven(CArrayIDELiteralParameters* pasParameters, size uiCopy, CChars* pszDest)
{
	size	i;

	for (i = 0; i < pasParameters->NumElements(); i++)
	{
		pszDest->Append((i == 0) ? ", given " : " and ")->Append(pasParameters->Get(i)->aszValues.GetText(uiCopy));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// ", with 5 for 3 and "b" for "a"": what a copy has in place of the code's own
// literals, each pair once; nothing if they are the same.
//
//////////////////////////////////////////////////////////////////////////
void AppendIDELiteralsThere(CArrayIDELiteralDifferences* pasDifferences, CChars* pszDest)
{
	CArrayChars	aszPairs;
	CChars		szPair;
	size		i;

	aszPairs.Init();
	for (i = 0; i < pasDifferences->NumElements(); i++)
	{
		szPair.Init(pasDifferences->Get(i)->szThere);
		szPair.Append(" for ")->Append(pasDifferences->Get(i)->szHere);
		aszPairs.AddIfUnique(szPair.Text());
		szPair.Kill();
	}
	for (i = 0; i < aszPairs.NumElements(); i++)
	{
		pszDest->Append((i == 0) ? ", with " : " and ")->Append(aszPairs.GetText(i));
	}
	aszPairs.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What a parameter is in place of: "2, 3 and 8", each value once.
//
//////////////////////////////////////////////////////////////////////////
void AppendIDELiteralValues(SIDELiteralParameter* psParameter, CChars* pszDest)
{
	CArrayChars	aszValues;
	size		i;

	aszValues.Init();
	aszValues.Add(psParameter->szValue.Text());
	for (i = 0; i < psParameter->aszValues.NumElements(); i++)
	{
		aszValues.AddIfUnique(psParameter->aszValues.GetText(i));
	}
	for (i = 0; i < aszValues.NumElements(); i++)
	{
		pszDest->Append((i == 0) ? "" : ((i + 1 == aszValues.NumElements()) ? " and " : ", "))->Append(aszValues.GetText(i));
	}
	aszValues.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Why the parameters can't have their names, NULL if they can.
//
//////////////////////////////////////////////////////////////////////////
const char* GetIDELiteralNameProblem(CArrayIDELiteralParameters* pasParameters, CArrayChars* paszUsed)
{
	SIDELiteralParameter*	psParameter;
	size					i;
	size					j;

	for (i = 0; i < pasParameters->NumElements(); i++)
	{
		psParameter = pasParameters->Get(i);
		if (!psParameter->bNeeded)
		{
			continue;
		}
		if (!IsIDEName(psParameter->szName.Text()))
		{
			return "A parameter's name isn't a name.";
		}
		if (paszUsed->Contains(psParameter->szName.Text()))
		{
			return "A parameter's name is used already.";
		}
		for (j = 0; j < i; j++)
		{
			if (pasParameters->Get(j)->bNeeded && pasParameters->Get(j)->szName.Equals(psParameter->szName))
			{
				return "Two parameters have the same name.";
			}
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The parameters' table in a dialog: a name for each, and what it is in place
// of (ShowIDELiterals).
//
//////////////////////////////////////////////////////////////////////////
Ptr<CTable> AddIDELiteralsTable(Ptr<CDialog> pDialog)
{
	Ptr<CTable>	pTable;

	pTable = pDialog->CreateTable();
	pTable->AddColumn("Parameter", TCK_Text, 1);
	pTable->AddColumn("Type", TCK_Text, 1);
	pTable->AddColumn("In place of", TCK_Text, 2);
	pTable->SetColumnEditable(1, false);
	pTable->SetColumnEditable(2, false);
	pTable->SetVisibleRows(DUPLICATED_CODE_MAXIMUM_LITERALS);
	pTable->SetAlignment(CSH_Stretch, CSV_Top);
	pDialog->AddEditor(NULL, pTable);
	return pTable;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ShowIDELiterals(Ptr<CTable> pTable, CArrayIDELiteralParameters* pasParameters)
{
	SIDELiteralParameter*	psParameter;
	CChars					szValues;
	size					i;

	pTable->RemoveAllRows();
	for (i = 0; i < pasParameters->NumElements(); i++)
	{
		psParameter = pasParameters->Get(i);
		szValues.Init();
		AppendIDELiteralValues(psParameter, &szValues);
		pTable->AddRow();
		pTable->SetCellText((int32)i, 0, psParameter->szName.Text());
		pTable->SetCellText((int32)i, 1, psParameter->szType.Text());
		pTable->SetCellText((int32)i, 2, szValues.Text());
		szValues.Kill();
	}
	pTable->SelectCell(0, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The names as the table has them.
//
//////////////////////////////////////////////////////////////////////////
void ReadIDELiterals(Ptr<CTable> pTable, CArrayIDELiteralParameters* pasParameters)
{
	SIDELiteralParameter*	psParameter;
	CChars					szName;
	size					i;

	for (i = 0; i < pasParameters->NumElements(); i++)
	{
		psParameter = pasParameters->Get(i);
		szName.Init(pTable->GetCellText((int32)i, 0));
		szName.StripWhitespace();
		if (!szName.Equals(psParameter->szName))
		{
			psParameter->szName.Set(szName);
			psParameter->bNamed = true;
		}
		szName.Kill();
	}
}

