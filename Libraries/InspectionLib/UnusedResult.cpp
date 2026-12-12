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
#include <string.h>
#include "BaseLib/Chars.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/TextNavigation.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "Analysis.h"
#include "UnusedResult.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnusedResult::GetName(void)
{
	return "UnusedResult";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CUnusedResult::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Each function returning a value no call reads, at its declaration.
//
//////////////////////////////////////////////////////////////////////////
void CUnusedResult::Inspect(CAnalysis* pcAnalysis)
{
	CCPPIndexSymbol*	pcFunction;
	SCPPIndexLocation*	psDeclaration;
	const char*			szFileName;
	size				i;
	size				uiCalls;
	const char*			szKey;
	size				uiName;
	size				uiOpen;
	CChars				szName;
	bool				bDiscarded;
	bool				bPointer;
	CChars				szMessage;

	mpcIndex = pcAnalysis->GetIndex();
	mpcBodies = mpcIndex->GetBodies();
	mcLines.Init();
	FindCalls();
	FindReadFamilies();
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		if (pcAnalysis->IsCancelled())
		{
			break;
		}
		pcFunction = mpcIndex->GetSymbol(i);
		if (!IsCPPFunctionKind(pcFunction->meKind) || !CAnalysis::IsOwnSignature(mpcIndex, pcFunction))
		{
			continue;
		}
		szKey = pcFunction->mszKey.Text();
		uiName = CAnalysis::FindFunctionName(szKey, &uiOpen);
		szName.Init(szKey, uiName, uiOpen);
		bDiscarded = mcNames.Get(szName.Text(), 0) == 1;
		szName.Kill();
		if (!bDiscarded || IsAddressTaken(pcFunction))
		{
			continue;
		}
		psDeclaration = pcFunction->GetDeclaration();
		if (psDeclaration == NULL)
		{
			psDeclaration = pcFunction->GetDefinition();
		}
		szFileName = psDeclaration ? mpcIndex->GetFileName(psDeclaration->uiFile) : NULL;
		if ((szFileName == NULL) || !pcAnalysis->IsAnalysed(szFileName) || CAnalysis::IsTestFile(szFileName) || !ReturnsValue(pcFunction, psDeclaration, &bPointer) || (bPointer && IsInReadFamily(pcFunction)))
		{
			continue;
		}
		uiCalls = CountCalls(pcFunction);
		if ((uiCalls == 0) || pcAnalysis->IsNamedUnseen(pcFunction))
		{
			continue;
		}

		szMessage.Init("No call of ");
		szMessage.Append(pcFunction->mszKey);
		szMessage.Append(" (");
		szMessage.Append(uiCalls);
		szMessage.Append(uiCalls == 1 ? " call" : " calls");
		if (!pcAnalysis->IsProgramFile(szFileName))
		{
			szMessage.Append(" in this solution");
		}
		szMessage.Append(") reads its result.  Make it return void, or use the result where it is called.");
		pcAnalysis->AddFinding(this, szFileName, psDeclaration->iLine, psDeclaration->iColumn, szMessage.Text(), IF_ReturnVoid, pcFunction->mszKey.Text());
		szMessage.Kill();
	}
	mcFamilies.Kill();
	mcNames.Kill();
	mcLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every name a body calls, in mcNames: 1 while each of its calls is a
// statement of its own, 0 once one isn't.
//
//////////////////////////////////////////////////////////////////////////
void CUnusedResult::FindCalls(void)
{
	SCPPIndexBody*	psBody;
	size			i;
	int32			j;
	int32			iTokens;
	CArrayInt		aiDiscarded;
	const char*		szText;
	bool			bDiscarded;

	mcNames.Init();
	for (i = 0; i < mpcBodies->NumBodies(); i++)
	{
		psBody = mpcBodies->GetBody(i);
		aiDiscarded.Init();
		FindDiscarded(psBody, &aiDiscarded);
		iTokens = (int32)psBody->maiTokens.NumElements();
		for (j = 0; j + 1 < iTokens; j++)
		{
			szText = GetText(psBody, j);
			if (!CTextNavigation::IsWordChar(szText[0]) || ((szText[0] >= '0') && (szText[0] <= '9')) || (StringCompare(GetText(psBody, j + 1), "(") != 0))
			{
				continue;
			}
			bDiscarded = aiDiscarded.Find(j) != ARRAY_ELEMENT_NOT_FOUND;
			if (!bDiscarded)
			{
				mcNames.Put(szText, 0);
			}
			else if (mcNames.Get(szText, -1) == -1)
			{
				mcNames.Put(szText, 1);
			}
		}
		aiDiscarded.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The families whose results are read, in mcFamilies: a class's functions
// whose names start with the same word (CGerberCommands' Add...), one of
// whose names is read somewhere.
//
//////////////////////////////////////////////////////////////////////////
void CUnusedResult::FindReadFamilies(void)
{
	CCPPIndexSymbol*	pcFunction;
	size				i;
	CChars				szFamily;
	CChars				szName;
	size				uiName;
	size				uiOpen;

	mcFamilies.Init();
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcFunction = mpcIndex->GetSymbol(i);
		if (!IsCPPFunctionKind(pcFunction->meKind))
		{
			continue;
		}
		uiName = CAnalysis::FindFunctionName(pcFunction->mszKey.Text(), &uiOpen);
		szName.Init(pcFunction->mszKey.Text(), uiName, uiOpen);
		if (mcNames.Get(szName.Text(), 1) == 0)
		{
			szFamily.Init();
			GetFamily(pcFunction, &szFamily);
			mcFamilies.Put(szFamily.Text(), 1);
			szFamily.Kill();
		}
		szName.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcFunction's family (GetFamily) has a function whose result is
// read: one returning a pointer is then a builder's, returning what it
// made for the callers that want it.
//
//////////////////////////////////////////////////////////////////////////
bool CUnusedResult::IsInReadFamily(CCPPIndexSymbol* pcFunction)
{
	CChars	szFamily;
	bool	bRead;

	szFamily.Init();
	GetFamily(pcFunction, &szFamily);
	bRead = mcFamilies.Get(szFamily.Text(), 0) == 1;
	szFamily.Kill();
	return bRead;
}


//////////////////////////////////////////////////////////////////////////
//
// pcFunction's class and its name's first word, "CGerberCommands::Add" of
// "CGerberCommands::AddModeSet(...)".
//
//////////////////////////////////////////////////////////////////////////
void CUnusedResult::GetFamily(CCPPIndexSymbol* pcFunction, CChars* pszDest)
{
	const char*	szKey;
	size		uiName;
	size		uiOpen;
	size		uiEnd;

	szKey = pcFunction->mszKey.Text();
	uiName = CAnalysis::FindFunctionName(szKey, &uiOpen);
	uiEnd = uiName + 1;
	while ((uiEnd < uiOpen) && !((szKey[uiEnd] >= 'A') && (szKey[uiEnd] <= 'Z')) && (szKey[uiEnd] != '_'))
	{
		uiEnd++;
	}
	pszDest->Append(szKey, uiEnd);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something names pcFunction without calling it (&CIDEDebugging::
// StartDebugging given to a command): what it is given to may read the
// result.
//
//////////////////////////////////////////////////////////////////////////
bool CUnusedResult::IsAddressTaken(CCPPIndexSymbol* pcFunction)
{
	SCPPIndexLocation*	psLocation;
	size				i;

	for (i = 0; i < pcFunction->NumLocations(); i++)
	{
		psLocation = pcFunction->GetLocation(i);
		if ((psLocation->uiRole == CPPIR_Reference) && (psLocation->uiUsage != CPPUT_Call) && (psLocation->uiUsage != CPPUT_Documentation))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The called names' tokens in psBody whose statements are only the call:
// a chain of names joined by ., -> or :: ending in Name(...), then ;.
//
//////////////////////////////////////////////////////////////////////////
void CUnusedResult::FindDiscarded(SCPPIndexBody* psBody, CArrayInt* paiDest)
{
	SCPPIndexStatement*	psStatement;
	size				i;
	int32				j;
	int32				iDepth;
	const char*			szText;
	bool				bName;
	int32				iName;

	for (i = 0; i < psBody->masStatements.NumElements(); i++)
	{
		psStatement = psBody->masStatements.Get(i);
		if ((psStatement->iLast - psStatement->iFirst < 3) || (StringCompare(GetText(psBody, psStatement->iLast), ";") != 0) || (StringCompare(GetText(psBody, psStatement->iLast - 1), ")") != 0))
		{
			continue;
		}
		bName = false;
		iName = -1;
		for (j = psStatement->iFirst; j < psStatement->iLast; j++)
		{
			szText = GetText(psBody, j);
			if (!bName && CTextNavigation::IsWordChar(szText[0]) && !((szText[0] >= '0') && (szText[0] <= '9')))
			{
				bName = true;
				iName = j;
			}
			else if (bName && ((StringCompare(szText, ".") == 0) || (StringCompare(szText, "->") == 0) || (StringCompare(szText, "::") == 0)))
			{
				bName = false;
			}
			else
			{
				break;
			}
		}
		if (!bName || (StringCompare(GetText(psBody, j), "(") != 0))
		{
			continue;
		}
		iDepth = 0;
		for (; j < psStatement->iLast; j++)
		{
			szText = GetText(psBody, j);
			if (StringCompare(szText, "(") == 0)
			{
				iDepth++;
			}
			else if (StringCompare(szText, ")") == 0)
			{
				iDepth--;
				if (iDepth == 0)
				{
					break;
				}
			}
		}
		if (j == psStatement->iLast - 1)
		{
			paiDest->Add(iName);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcFunction's declaration, read from its line, returns a value:
// not void, not a pointer or reference to its own class, nor one of a
// parameter's type (the destination it was given, for chained calls).
// *pbPointer says if it returns a pointer or reference.
//
//////////////////////////////////////////////////////////////////////////
bool CUnusedResult::ReturnsValue(CCPPIndexSymbol* pcFunction, SCPPIndexLocation* psDeclaration, bool* pbPointer)
{
	CArrayChars*	paszLines;
	const char*		szLine;
	const char*		szEnd;
	const char*		szStart;
	bool			bIndirect;
	CChars			szType;
	CChars			szClass;
	const char*		szKey;
	size			uiName;
	size			uiOpen;
	size			uiClass;
	bool			bValue;

	*pbPointer = false;
	paszLines = mcLines.Get(mpcIndex->GetFileName(psDeclaration->uiFile));
	if ((paszLines == NULL) || (psDeclaration->iLine < 0) || ((size)psDeclaration->iLine >= paszLines->NumElements()) || (psDeclaration->uiFlags & CPPIF_MACRO))
	{
		return false;
	}
	szLine = paszLines->GetText((size)psDeclaration->iLine);
	if ((size)psDeclaration->iColumn > strlen(szLine))
	{
		return false;
	}
	szEnd = szLine + psDeclaration->iColumn;
	while ((szEnd - szLine >= 2) && (szEnd[-1] == ':') && (szEnd[-2] == ':'))
	{
		szEnd -= 2;
		while ((szEnd > szLine) && (CTextNavigation::IsWordChar(szEnd[-1]) || (szEnd[-1] == '>') || (szEnd[-1] == '<')))
		{
			szEnd--;
		}
	}
	bIndirect = false;
	while ((szEnd > szLine) && (CTextNavigation::IsSpaceOrTab(szEnd[-1]) || (szEnd[-1] == '*') || (szEnd[-1] == '&')))
	{
		bIndirect |= (szEnd[-1] == '*') || (szEnd[-1] == '&');
		szEnd--;
	}
	szStart = szEnd;
	while ((szStart > szLine) && CTextNavigation::IsWordChar(szStart[-1]))
	{
		szStart--;
	}
	if (szStart == szEnd)
	{
		return false;
	}
	szType.Init(szStart, 0, (size)(szEnd - szStart));
	bValue = !(szType.Equals("void") && !bIndirect) && !szType.Equals("virtual") && !szType.Equals("static") && !szType.Equals("inline") && !szType.Equals("explicit");
	if (bValue && bIndirect)
	{
		szKey = pcFunction->mszKey.Text();
		uiName = CAnalysis::FindFunctionName(szKey, &uiOpen);
		if (uiName >= 2)
		{
			uiClass = uiName - 2;
			while ((uiClass > 0) && (szKey[uiClass - 1] != ':'))
			{
				uiClass--;
			}
			szClass.Init(szKey, uiClass, uiName - 2);
			bValue = !szClass.Equals(szType);
			szClass.Kill();
		}
		if (bValue)
		{
			bValue = !IsParameterReturned(szKey + uiOpen, &szType);
		}
	}
	szType.Kill();
	*pbPointer = bIndirect;
	return bValue;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szParameters, a key's parameters ("(SVec3*, SVec3 const*)"),
// has a pointer or reference to pszType that isn't const.
//
//////////////////////////////////////////////////////////////////////////
bool CUnusedResult::IsParameterReturned(const char* szParameters, CChars* pszType)
{
	const char*	sz;
	const char*	szAfter;

	sz = szParameters;
	for (;;)
	{
		sz = strstr(sz, pszType->Text());
		if (sz == NULL)
		{
			return false;
		}
		szAfter = sz + pszType->Length();
		if (!CTextNavigation::IsWordChar(sz[-1]) && ((*szAfter == '*') || (*szAfter == '&')))
		{
			return true;
		}
		sz = szAfter;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many calls of pcFunction the index has.
//
//////////////////////////////////////////////////////////////////////////
size CUnusedResult::CountCalls(CCPPIndexSymbol* pcFunction)
{
	size	i;
	size	uiCalls;

	uiCalls = 0;
	for (i = 0; i < pcFunction->NumLocations(); i++)
	{
		if ((pcFunction->GetLocation(i)->uiRole == CPPIR_Reference) && (pcFunction->GetLocation(i)->uiUsage == CPPUT_Call))
		{
			uiCalls++;
		}
	}
	return uiCalls;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CUnusedResult::GetText(SCPPIndexBody* psBody, int32 iToken)
{
	return mpcBodies->GetText(psBody->maiTokens.GetValue((size)iToken));
}
