/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela InspectionLib

Codaphela InspectionLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela InspectionLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela InspectionLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/

#include "BaseLib/Chars.h"
#include "BaseLib/StringHelper.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "ValueTests.h"


//An enum's definition, for finding each enumerator's.
struct SValueEnum
{
	uint32	uiFile;
	int32	iLine;
	int32	iColumn;
	int32	iSymbol;
};

typedef CArrayTemplate<SValueEnum>	CArrayValueEnums;


//A compare of an expression with a value: the expression's first token, the operator's, the token after the value.
struct SValueCompare
{
	int32	iStart;
	int32	iOperator;
	int32	iEnd;
	int32	iText;
	bool	bEquals;
};

typedef CArrayTemplate<SValueCompare>	CArrayValueCompares;


//////////////////////////////////////////////////////////////////////////
//
// The index's bodies' value tests, the index unchanged while they are
// used.
//
//////////////////////////////////////////////////////////////////////////
void CValueTests::Init(CCPPIndex* pcIndex)
{
	size	i;

	mpcIndex = pcIndex;
	mpcBodies = pcIndex->GetBodies();
	masTests.Init();
	maiValues.Init();
	maiTextKinds.Init();
	maiTextEnums.Init();
	ClassifyTexts();
	for (i = 0; i < mpcBodies->NumBodies(); i++)
	{
		ScanBody((int32)i);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CValueTests::Kill(void)
{
	maiTextEnums.Kill();
	maiTextKinds.Kill();
	maiValues.Kill();
	masTests.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CValueTests::NumTests(void)
{
	return masTests.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SValueTest* CValueTests::GetTest(size uiIndex)
{
	return masTests.Get(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// A test's value, its text's index.
//
//////////////////////////////////////////////////////////////////////////
int32 CValueTests::GetValue(SValueTest* psTest, int32 iValue)
{
	return maiValues.GetValue((size)(psTest->iValues + iValue));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EValueTextKind CValueTests::GetTextKind(int32 iText)
{
	return (EValueTextKind)maiTextKinds.GetValue((size)iText);
}


//////////////////////////////////////////////////////////////////////////
//
// An enumerator's enum's symbol, -1 for another value or an enumerator
// whose name more than one enum has.
//
//////////////////////////////////////////////////////////////////////////
int32 CValueTests::GetEnum(int32 iText)
{
	return maiTextEnums.GetValue((size)iText);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CValueTests::GetValueText(int32 iText)
{
	return mpcBodies->GetText(iText << CPP_BODY_TOKEN_KIND_BITS);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CValueTests::SameValues(SValueTest* psFirst, SValueTest* psSecond)
{
	int32	i;

	if (psFirst->iNumValues != psSecond->iNumValues)
	{
		return false;
	}
	for (i = 0; i < psFirst->iNumValues; i++)
	{
		if (GetValue(psFirst, i) != GetValue(psSecond, i))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a test is: the innermost statement its first token is in.
//
//////////////////////////////////////////////////////////////////////////
void CValueTests::GetPlace(SValueTest* psTest, int32* piLine, int32* piColumn)
{
	SCPPIndexBody*		psBody;
	SCPPIndexStatement*	psStatement;
	SCPPIndexStatement*	psInnermost;
	size				i;

	psBody = mpcBodies->GetBody((size)psTest->iBody);
	psInnermost = NULL;
	for (i = 0; i < psBody->masStatements.NumElements(); i++)
	{
		psStatement = psBody->masStatements.Get(i);
		if ((psStatement->iFirst <= psTest->iFirst) && (psTest->iFirst <= psStatement->iLast))
		{
			if ((psInnermost == NULL) || (psStatement->iLast - psStatement->iFirst < psInnermost->iLast - psInnermost->iFirst))
			{
				psInnermost = psStatement;
			}
		}
	}
	if (psInnermost)
	{
		*piLine = psInnermost->iLine;
		*piColumn = psInnermost->iColumn;
	}
	else
	{
		*piLine = psBody->iLine;
		*piColumn = psBody->iColumn;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each text's kind as a value, and an enumerator's enum.
//
//////////////////////////////////////////////////////////////////////////
void CValueTests::ClassifyTexts(void)
{
	CArrayInt		aiNameEnums;
	CMapStringInt	cNames;
	size			i;
	const char*		szText;
	size			uiLength;
	int32			iName;
	EValueTextKind	eKind;
	int32			iEnum;
	CChars			szMacro;
	CCPPIndexSymbol*	pcMacro;

	aiNameEnums.Init();
	cNames.Init();
	FindEnums(&aiNameEnums, &cNames);
	for (i = 0; i < mpcBodies->NumTexts(); i++)
	{
		szText = GetValueText((int32)i);
		uiLength = StrLen(szText);
		eKind = VXK_None;
		iEnum = -1;
		if ((uiLength >= 2) && (szText[uiLength - 1] == '"'))
		{
			eKind = VXK_String;
		}
		else if ((uiLength >= 3) && (szText[uiLength - 1] == '\''))
		{
			eKind = VXK_Character;
		}
		else if ((uiLength > 0) && (((szText[0] >= 'a') && (szText[0] <= 'z')) || ((szText[0] >= 'A') && (szText[0] <= 'Z')) || (szText[0] == '_')))
		{
			iName = cNames.Get(szText, -1);
			if (iName >= 0)
			{
				iEnum = aiNameEnums.GetValue((size)iName);
				eKind = VXK_Enumerator;
			}
			else
			{
				szMacro.Init("#");
				szMacro.Append(szText);
				pcMacro = mpcIndex->FindSymbol(szMacro.Text());
				if (pcMacro && (pcMacro->meKind == CPPSK_Macro))
				{
					eKind = VXK_Macro;
				}
				szMacro.Kill();
			}
		}
		maiTextKinds.Add(eKind);
		maiTextEnums.Add(iEnum);
	}
	cNames.Kill();
	aiNameEnums.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each enumerator's name (pcNames, to its index in paiNameEnums) and its
// enum: the last enum defined before it in its file.  A name two enums
// have is -1.
//
//////////////////////////////////////////////////////////////////////////
void CValueTests::FindEnums(CArrayInt* paiNameEnums, CMapStringInt* pcNames)
{
	CArrayValueEnums	asEnums;
	SValueEnum*			psEnum;
	SValueEnum*			psBest;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	size				i;
	size				j;
	const char*			szName;
	const char*			szScope;
	int32				iName;
	int32				iEnum;

	asEnums.Init();
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcSymbol = mpcIndex->GetSymbol(i);
		if (pcSymbol->meKind == CPPSK_Enum)
		{
			psLocation = pcSymbol->GetDefinition();
			if (psLocation)
			{
				psEnum = asEnums.Add();
				psEnum->uiFile = psLocation->uiFile;
				psEnum->iLine = psLocation->iLine;
				psEnum->iColumn = psLocation->iColumn;
				psEnum->iSymbol = (int32)i;
			}
		}
	}

	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcSymbol = mpcIndex->GetSymbol(i);
		if (pcSymbol->meKind != CPPSK_Enumerator)
		{
			continue;
		}
		psLocation = pcSymbol->GetDefinition();
		if (psLocation == NULL)
		{
			psLocation = pcSymbol->GetDeclaration();
		}
		if (psLocation == NULL)
		{
			continue;
		}
		psBest = NULL;
		for (j = 0; j < asEnums.NumElements(); j++)
		{
			psEnum = asEnums.Get(j);
			if ((psEnum->uiFile == psLocation->uiFile) && ((psEnum->iLine < psLocation->iLine) || ((psEnum->iLine == psLocation->iLine) && (psEnum->iColumn < psLocation->iColumn))))
			{
				if ((psBest == NULL) || (psEnum->iLine > psBest->iLine) || ((psEnum->iLine == psBest->iLine) && (psEnum->iColumn > psBest->iColumn)))
				{
					psBest = psEnum;
				}
			}
		}
		iEnum = psBest ? psBest->iSymbol : -1;

		szName = pcSymbol->mszKey.Text();
		for (szScope = szName; *szScope; szScope++)
		{
			if ((szScope[0] == ':') && (szScope[1] == ':'))
			{
				szName = szScope + 2;
			}
		}
		iName = pcNames->Get(szName, -1);
		if (iName < 0)
		{
			pcNames->Put(szName, (int32)paiNameEnums->NumElements());
			paiNameEnums->Add(iEnum);
		}
		else if (paiNameEnums->GetValue((size)iName) != iEnum)
		{
			paiNameEnums->SetValue((size)iName, -1);
		}
	}
	asEnums.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A body's case groups, and its compares and their chains.
//
//////////////////////////////////////////////////////////////////////////
void CValueTests::ScanBody(int32 iBody)
{
	SCPPIndexBody*	psBody;
	int32			i;
	int32			iTokens;

	psBody = mpcBodies->GetBody((size)iBody);
	iTokens = (int32)psBody->maiTokens.NumElements();
	i = 0;
	while (i < iTokens)
	{
		if (IsText(psBody, i, "case"))
		{
			i = ScanCaseGroup(psBody, iBody, i);
		}
		else
		{
			i++;
		}
	}
	ScanCompares(psBody, iBody);
}


//////////////////////////////////////////////////////////////////////////
//
// The case labels together from iCase: a group of values, unless one
// isn't a value or default is among them.  Returns the token after them.
//
//////////////////////////////////////////////////////////////////////////
int32 CValueTests::ScanCaseGroup(SCPPIndexBody* psBody, int32 iBody, int32 iCase)
{
	CArrayInt	aiValues;
	int32		i;
	int32		iEnd;
	int32		iText;
	bool		bValues;
	int32		iTrueFalse;
	SValueTest*	psTest;

	aiValues.Init();
	bValues = true;
	i = iCase;
	for (;;)
	{
		if (IsText(psBody, i, "case"))
		{
			iEnd = ParseValue(psBody, i + 1, &iText);
			if ((iEnd < 0) || !IsText(psBody, iEnd, ":"))
			{
				aiValues.Kill();
				return i + 1;
			}
			aiValues.Add(iText);
			i = iEnd + 1;
		}
		else if (IsText(psBody, i, "default") && IsText(psBody, i + 1, ":"))
		{
			bValues = false;
			i += 2;
		}
		else
		{
			break;
		}
	}
	if (bValues)
	{
		iTrueFalse = FindTrueFalse(psBody, i);
		psTest = AddTest(iBody, iCase, (iTrueFalse >= 0) ? iTrueFalse : i - 1, &aiValues, VTK_CaseGroup, iTrueFalse >= 0);
		psTest->bFact = IsFact(psBody, i);
	}
	aiValues.Kill();
	return i;
}


//////////////////////////////////////////////////////////////////////////
//
// The body's compares with a value, each a test, and those chained with
// || (==) or && (!=) over the same expression's tokens.
//
//////////////////////////////////////////////////////////////////////////
void CValueTests::ScanCompares(SCPPIndexBody* psBody, int32 iBody)
{
	CArrayValueCompares	asCompares;
	SValueCompare*		psCompare;
	SValueCompare*		psPrevious;
	SValueCompare*		psFirst;
	CArrayInt			aiValues;
	int32				i;
	int32				j;
	int32				iTokens;
	int32				iEnd;
	int32				iText;
	int32				iStart;
	const char*			szText;
	const char*			szJoin;
	int32				iJoins;
	bool				bChained;
	size				uiFirst;
	size				k;

	asCompares.Init();
	aiValues.Init();
	iTokens = (int32)psBody->maiTokens.NumElements();
	for (i = 1; i < iTokens - 1; i++)
	{
		if (!IsText(psBody, i, "==") && !IsText(psBody, i, "!="))
		{
			continue;
		}
		iEnd = ParseValue(psBody, i + 1, &iText);
		if (iEnd < 0)
		{
			continue;
		}
		szText = GetTokenText(psBody, iEnd);
		if ((StringCompare(szText, "||") != 0) && (StringCompare(szText, "&&") != 0) && (StringCompare(szText, ")") != 0) &&
			(StringCompare(szText, ";") != 0) && (StringCompare(szText, "?") != 0) && (StringCompare(szText, ",") != 0))
		{
			continue;
		}
		iStart = FindExpressionStart(psBody, i);
		if (iStart < 0)
		{
			continue;
		}
		if (IsJoinedBy(psBody, iStart, iEnd, IsText(psBody, i, "==") ? "&&" : "||"))
		{
			continue;
		}
		psCompare = asCompares.Add();
		psCompare->iStart = iStart;
		psCompare->iOperator = i;
		psCompare->iEnd = iEnd;
		psCompare->iText = iText;
		psCompare->bEquals = IsText(psBody, i, "==");

		aiValues.ReInit();
		aiValues.Add(iText);
		AddTest(iBody, iStart, iEnd - 1, &aiValues, VTK_Compare, false);
	}

	uiFirst = 0;
	while (uiFirst < asCompares.NumElements())
	{
		psFirst = asCompares.Get(uiFirst);
		psPrevious = psFirst;
		for (k = uiFirst + 1; k < asCompares.NumElements(); k++)
		{
			psCompare = asCompares.Get(k);
			bChained = (psCompare->bEquals == psFirst->bEquals) && (psCompare->iOperator - psCompare->iStart == psFirst->iOperator - psFirst->iStart);
			szJoin = psFirst->bEquals ? "||" : "&&";
			iJoins = 0;
			for (j = psPrevious->iEnd; bChained && (j < psCompare->iStart); j++)
			{
				if (IsText(psBody, j, szJoin))
				{
					iJoins++;
				}
				else if (!IsText(psBody, j, "(") && !IsText(psBody, j, ")"))
				{
					bChained = false;
				}
			}
			bChained = bChained && (iJoins == 1);
			for (j = 0; bChained && (j < psFirst->iOperator - psFirst->iStart); j++)
			{
				bChained = psBody->maiTokens.GetValue((size)(psFirst->iStart + j)) == psBody->maiTokens.GetValue((size)(psCompare->iStart + j));
			}
			if (!bChained)
			{
				break;
			}
			psPrevious = psCompare;
		}
		if (k - uiFirst >= 2)
		{
			aiValues.ReInit();
			for (j = (int32)uiFirst; j < (int32)k; j++)
			{
				aiValues.Add(asCompares.Get((size)j)->iText);
			}
			AddTest(iBody, psFirst->iStart, psPrevious->iEnd - 1, &aiValues, VTK_Chain, true);
		}
		uiFirst = k;
	}
	aiValues.Kill();
	asCompares.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A value at iToken: an enumerator or a macro (its name, qualified or
// not), or a string or character literal.  Returns the token after it,
// or -1 if it isn't one, *piText its text's index.
//
//////////////////////////////////////////////////////////////////////////
int32 CValueTests::ParseValue(SCPPIndexBody* psBody, int32 iToken, int32* piText)
{
	int32			iTokens;
	int32			iValue;
	int32			iKind;
	EValueTextKind	eKind;

	iTokens = (int32)psBody->maiTokens.NumElements();
	if (IsText(psBody, iToken, "::"))
	{
		iToken++;
	}
	while ((iToken + 2 < iTokens) && IsText(psBody, iToken + 1, "::"))
	{
		iToken += 2;
	}
	if (iToken >= iTokens)
	{
		return -1;
	}
	iValue = psBody->maiTokens.GetValue((size)iToken);
	iKind = iValue & CPP_BODY_TOKEN_KIND_MASK;
	if ((iKind == CPPBT_Local) || (iKind == CPPBT_Number))
	{
		return -1;
	}
	*piText = iValue >> CPP_BODY_TOKEN_KIND_BITS;
	eKind = GetTextKind(*piText);
	if (eKind == VXK_None)
	{
		return -1;
	}
	if ((eKind == VXK_String) && (iToken + 1 < iTokens) && (GetTextKind(psBody->maiTokens.GetValue((size)(iToken + 1)) >> CPP_BODY_TOKEN_KIND_BITS) == VXK_String))
	{
		return -1;
	}
	return iToken + 1;
}


//////////////////////////////////////////////////////////////////////////
//
// The first token of the expression an operator at iOperator compares:
// back to an open bracket it is in, or an operator that binds less
// tightly.  -1 if there is none.
//
//////////////////////////////////////////////////////////////////////////
int32 CValueTests::FindExpressionStart(SCPPIndexBody* psBody, int32 iOperator)
{
	static const char*	aszBoundaries[] = { "||", "&&", "return", "=", ",", ";", "{", "}", "?", ":", "!", "==", "!=", "+=", "-=", "|=", "&=", "case", NULL };
	int32				i;
	int32				iDepth;
	const char*			szText;
	int32				j;
	bool				bBoundary;

	iDepth = 0;
	for (i = iOperator - 1; i >= 0; i--)
	{
		szText = GetTokenText(psBody, i);
		if ((StringCompare(szText, ")") == 0) || (StringCompare(szText, "]") == 0))
		{
			iDepth++;
		}
		else if ((StringCompare(szText, "(") == 0) || (StringCompare(szText, "[") == 0))
		{
			if (iDepth == 0)
			{
				break;
			}
			iDepth--;
		}
		else if (iDepth == 0)
		{
			bBoundary = false;
			for (j = 0; aszBoundaries[j]; j++)
			{
				if (StringCompare(szText, aszBoundaries[j]) == 0)
				{
					bBoundary = true;
					break;
				}
			}
			if (bBoundary)
			{
				break;
			}
		}
	}
	if (i + 1 >= iOperator)
	{
		return -1;
	}
	return i + 1;
}


//////////////////////////////////////////////////////////////////////////
//
// The last token of the statement at iToken when it returns true or
// false, or assigns one ("{ return true; ", "bFound = false;"), else -1.
//
//////////////////////////////////////////////////////////////////////////
int32 CValueTests::FindTrueFalse(SCPPIndexBody* psBody, int32 iToken)
{
	int32	i;
	int32	iTokens;

	iTokens = (int32)psBody->maiTokens.NumElements();
	while (IsText(psBody, iToken, "{"))
	{
		iToken++;
	}
	if (IsText(psBody, iToken, "return"))
	{
		i = iToken + 1;
	}
	else
	{
		for (i = iToken; (i < iTokens) && (i < iToken + 8); i++)
		{
			if (IsText(psBody, i, ";") || IsText(psBody, i, "{") || IsText(psBody, i, "}"))
			{
				return -1;
			}
			if (IsText(psBody, i, "="))
			{
				break;
			}
		}
		if (!IsText(psBody, i, "="))
		{
			return -1;
		}
		i++;
	}
	if ((IsText(psBody, i, "true") || IsText(psBody, i, "false")) && IsText(psBody, i + 1, ";"))
	{
		return i + 1;
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the statement at iToken, after a case group, returns or
// assigns an expression that calls nothing ("return 2;", "{ iSize = 4;
// break; }"): a fact about the values, not work to do for them.
//
//////////////////////////////////////////////////////////////////////////
bool CValueTests::IsFact(SCPPIndexBody* psBody, int32 iToken)
{
	int32	i;
	int32	iTokens;
	bool	bAssigned;

	iTokens = (int32)psBody->maiTokens.NumElements();
	while (IsText(psBody, iToken, "{"))
	{
		iToken++;
	}
	bAssigned = !IsText(psBody, iToken, "return");
	for (i = bAssigned ? iToken : iToken + 1; i < iTokens; i++)
	{
		if (IsText(psBody, i, ";"))
		{
			break;
		}
		if (IsText(psBody, i, "(") || IsText(psBody, i, "{") || IsText(psBody, i, "}"))
		{
			return false;
		}
		if (IsText(psBody, i, "="))
		{
			if (!bAssigned || (i == iToken))
			{
				return false;
			}
			bAssigned = false;
		}
	}
	return !bAssigned && (i < iTokens);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a compare (iStart to before iEnd), in its own brackets or not,
// is an operand of szOther, the other logical operator: "c == '/' &&
// d == '/'" isn't a test of c alone.
//
//////////////////////////////////////////////////////////////////////////
bool CValueTests::IsJoinedBy(SCPPIndexBody* psBody, int32 iStart, int32 iEnd, const char* szOther)
{
	int32	iOpen;
	int32	iClose;
	int32	iBrackets;

	for (iOpen = 0; IsText(psBody, iStart - 1 - iOpen, "("); iOpen++)
	{
	}
	for (iClose = 0; IsText(psBody, iEnd + iClose, ")"); iClose++)
	{
	}
	iBrackets = (iOpen < iClose) ? iOpen : iClose;
	return IsText(psBody, iStart - 1 - iBrackets, szOther) || IsText(psBody, iEnd + iBrackets, szOther);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CValueTests::IsText(SCPPIndexBody* psBody, int32 iToken, const char* szText)
{
	int32	iValue;

	if ((iToken < 0) || (iToken >= (int32)psBody->maiTokens.NumElements()))
	{
		return false;
	}
	iValue = psBody->maiTokens.GetValue((size)iToken);
	if ((iValue & CPP_BODY_TOKEN_KIND_MASK) != CPPBT_Fixed)
	{
		return false;
	}
	return StringCompare(mpcBodies->GetText(iValue), szText) == 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CValueTests::GetTokenText(SCPPIndexBody* psBody, int32 iToken)
{
	if ((iToken < 0) || (iToken >= (int32)psBody->maiTokens.NumElements()))
	{
		return "";
	}
	return mpcBodies->GetText(psBody->maiTokens.GetValue((size)iToken));
}


//////////////////////////////////////////////////////////////////////////
//
// A test, its values sorted with each once.
//
//////////////////////////////////////////////////////////////////////////
SValueTest* CValueTests::AddTest(int32 iBody, int32 iFirst, int32 iLast, CArrayInt* paiValues, EValueTestKind eKind, bool bTrueFalse)
{
	SValueTest*	psTest;
	size		i;

	paiValues->QuickSort();
	paiValues->RemoveDuplicatesFromSorted();
	psTest = masTests.Add();
	psTest->iBody = iBody;
	psTest->iFirst = iFirst;
	psTest->iLast = iLast;
	psTest->iValues = (int32)maiValues.NumElements();
	psTest->iNumValues = (int32)paiValues->NumElements();
	psTest->eKind = eKind;
	psTest->bTrueFalse = bTrueFalse;
	psTest->bFact = false;
	for (i = 0; i < paiValues->NumElements(); i++)
	{
		maiValues.Add(paiValues->GetValue(i));
	}
	return psTest;
}
