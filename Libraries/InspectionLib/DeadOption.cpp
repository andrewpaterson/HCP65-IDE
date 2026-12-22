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
#include "BaseLib/StringHelper.h"
#include "BaseLib/TextNavigation.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "Analysis.h"
#include "DeadOption.h"


//What ReadWrite finds at a write.
#define DEAD_OPTION_NOT_CONSTANT	0	//Something other than a constant, or a write that can't be read.
#define DEAD_OPTION_CONSTANT		1
#define DEAD_OPTION_NONE			2	//A declaration with no initialiser.


//The names of the functions that start an object's fields, at their start.
static const char*	gaszInitNames[] = { "Init", "Clear", "Reset", "Zero", NULL };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CDeadOption::GetName(void)
{
	return "DeadOption";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CDeadOption::GetFinds(void)
{
	return "A `bool` or enum field that is read, but that every assignment and its initialiser set to the same "
		"constant, one of them where the object starts (its initialiser, a constructor, or an `Init`, `Clear`, "
		"`Reset` or `Zero` member).  Not one whose address is taken.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CDeadOption::GetDo(void)
{
	return "Set it where it should change, or make it a constant and delete the code that tests it.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CDeadOption::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Each read bool or enum field only ever set to one constant, at its
// declaration.
//
//////////////////////////////////////////////////////////////////////////
void CDeadOption::Inspect(CAnalysis* pcAnalysis)
{
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psDeclaration;
	size				i;
	const char*			szFileName;
	CChars				szValue;
	size				uiWrites;
	CChars				szMessage;

	mpcIndex = pcAnalysis->GetIndex();
	mcLines.Init();
	mcEnums.Init();
	mcEnumerators.Init();
	CAnalysis::FindEnumerators(mpcIndex, &mcEnumerators);
	mcUnparsedNames.Init();
	pcAnalysis->FindUnparsedNames(&mcUnparsedNames);
	FindZeroedClasses();
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcSymbol = mpcIndex->GetSymbol(i);
		if (pcSymbol->meKind == CPPSK_Enum)
		{
			mcEnums.Put(CAnalysis::GetLocalName(pcSymbol), 1);
		}
	}

	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcSymbol = mpcIndex->GetSymbol(i);
		if ((pcSymbol->meKind != CPPSK_Field) || !(CAnalysis::GetUses(pcSymbol, -1) & ANALYSIS_USE_READ) || (mcUnparsedNames.Get(CAnalysis::GetLocalName(pcSymbol), 0) == 1))
		{
			continue;
		}
		psDeclaration = CAnalysis::GetFirstPlace(pcSymbol);
		szFileName = psDeclaration ? mpcIndex->GetFileName(psDeclaration->uiFile) : NULL;
		if ((szFileName == NULL) || !pcAnalysis->IsAnalysedCode(szFileName) || !IsOption(psDeclaration) || IsZeroed(pcSymbol))
		{
			continue;
		}
		szValue.Init();
		if (FindOnlyValue(pcSymbol, &szValue, &uiWrites))
		{
			szMessage.Init();
			AppendMessage(pcSymbol, &szValue, uiWrites, &szMessage);
			pcAnalysis->AddFinding(this, szFileName, psDeclaration->iLine, psDeclaration->iColumn, szMessage.Text());
			szMessage.Kill();
		}
		szValue.Kill();
	}
	mcZeroedClasses.Kill();
	mcUnparsedNames.Kill();
	mcEnumerators.Kill();
	mcEnums.Kill();
	mcLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The finding's text for pcField, only ever set to pszValue in uiWrites
// places.
//
//////////////////////////////////////////////////////////////////////////
void CDeadOption::AppendMessage(CCPPIndexSymbol* pcField, CChars* pszValue, size uiWrites, CChars* pszDest)
{
	pszDest->Append(pcField->mszKey);
	pszDest->Append(" is only ever set to ");
	pszDest->Append(*pszValue);
	pszDest->Append(" (");
	pszDest->Append(uiWrites);
	pszDest->Append(uiWrites == 1 ? " place)" : " places)");
	pszDest->Append(", so the code that tests it for another value never runs.  Set it where it should change, or make it a constant and delete that code.");
}


//////////////////////////////////////////////////////////////////////////
//
// Whether every write must be where the object starts: DeadOption lets a
// later write set the same value.
//
//////////////////////////////////////////////////////////////////////////
bool CDeadOption::IsOnlyInInit(void)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Each class one of whose members zeroes it ("memset(this, ...)"), in
// mcZeroedClasses: a field it zeroes has 0 as a value no write names.
//
//////////////////////////////////////////////////////////////////////////
void CDeadOption::FindZeroedClasses(void)
{
	CCPPIndexBodies*	pcBodies;
	SCPPIndexBody*		psBody;
	size				i;
	size				j;
	const char*			szName;
	const char*			szLocal;
	CChars				szClass;

	mcZeroedClasses.Init();
	pcBodies = mpcIndex->GetBodies();
	for (i = 0; i < pcBodies->NumBodies(); i++)
	{
		psBody = pcBodies->GetBody(i);
		szName = psBody->szName.Text();
		szLocal = strrchr(szName, ':');
		if ((szLocal == NULL) || (szLocal - szName < 2))
		{
			continue;
		}
		for (j = 0; j + 2 < psBody->maiTokens.NumElements(); j++)
		{
			if ((StringCompare(pcBodies->GetText(psBody->maiTokens.GetValue(j)), "memset") == 0) &&
				(StringCompare(pcBodies->GetText(psBody->maiTokens.GetValue(j + 1)), "(") == 0) &&
				(StringCompare(pcBodies->GetText(psBody->maiTokens.GetValue(j + 2)), "this") == 0))
			{
				szClass.Init(szName, 0, (size)(szLocal - 1 - szName));
				mcZeroedClasses.Put(szClass.Text(), 1);
				szClass.Kill();
				break;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcField's class zeroes itself (FindZeroedClasses).
//
//////////////////////////////////////////////////////////////////////////
bool CDeadOption::IsZeroed(CCPPIndexSymbol* pcField)
{
	const char*	szKey;
	size		uiScope;
	CChars		szClass;
	bool		bZeroed;

	szKey = pcField->mszKey.Text();
	uiScope = (size)(CAnalysis::GetLocalName(pcField) - szKey);
	if (uiScope < 2)
	{
		return false;
	}
	szClass.Init(szKey, 0, uiScope - 2);
	bZeroed = mcZeroedClasses.Get(szClass.Text(), 0) == 1;
	szClass.Kill();
	return bZeroed;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the field psDeclaration declares is a bool or an enum.
//
//////////////////////////////////////////////////////////////////////////
bool CDeadOption::IsOption(SCPPIndexLocation* psDeclaration)
{
	CChars	szType;
	bool	bOption;

	szType.Init();
	bOption = GetType(psDeclaration, &szType) && IsOptionType(&szType);
	szType.Kill();
	return bOption;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pszType is bool or an enum's name.
//
//////////////////////////////////////////////////////////////////////////
bool CDeadOption::IsOptionType(CChars* pszType)
{
	return pszType->Equals("bool") || (mcEnums.Get(pszType->Text(), 0) == 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The type of the field psDeclaration declares, in pszDest: the name
// before its own on its line.  False if there is none (a pointer's * is
// there, or it is on another line).
//
//////////////////////////////////////////////////////////////////////////
bool CDeadOption::GetType(SCPPIndexLocation* psDeclaration, CChars* pszDest)
{
	const char*	szLine;
	const char*	szEnd;
	const char*	szStart;

	szLine = GetLine(psDeclaration);
	if (szLine == NULL)
	{
		return false;
	}
	szEnd = szLine + psDeclaration->iColumn;
	while ((szEnd > szLine) && CTextNavigation::IsSpaceOrTab(szEnd[-1]))
	{
		szEnd--;
	}
	szStart = szEnd;
	while ((szStart > szLine) && (CTextNavigation::IsWordChar(szStart[-1])))
	{
		szStart--;
	}
	if (szStart == szEnd)
	{
		return false;
	}
	pszDest->Append(szStart, (size)(szEnd - szStart));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether every write of pcField, its initialiser too, is the same
// constant (in pszValue, puiWrites of them), and its address isn't taken.
//
//////////////////////////////////////////////////////////////////////////
bool CDeadOption::FindOnlyValue(CCPPIndexSymbol* pcField, CChars* pszValue, size* puiWrites)
{
	SCPPIndexLocation*	psLocation;
	size				i;
	CChars				szValue;
	int					iWrite;
	bool				bWrite;
	bool				bDeclaration;
	bool				bInitialised;
	bool				bInInit;

	*puiWrites = 0;
	bInitialised = false;
	for (i = 0; i < pcField->NumLocations(); i++)
	{
		psLocation = pcField->GetLocation(i);
		if (psLocation->uiUsage == CPPUT_Documentation)
		{
			continue;
		}
		if (psLocation->uiFlags & CPPIF_MACRO)
		{
			return false;
		}
		bDeclaration = (psLocation->uiRole == CPPIR_Declaration) || (psLocation->uiRole == CPPIR_Definition);
		bWrite = (psLocation->uiRole == CPPIR_Reference) && (psLocation->uiUsage == CPPUT_Write);
		if (!bDeclaration && !bWrite)
		{
			if (IsAddressTaken(psLocation))
			{
				return false;
			}
			continue;
		}
		szValue.Init();
		iWrite = ReadWrite(psLocation, bDeclaration, &szValue);
		if (iWrite == DEAD_OPTION_CONSTANT)
		{
			bInInit = bDeclaration || IsInInit(pcField, psLocation->iContainer);
			bInitialised |= bInInit;
			if (!bInInit && IsOnlyInInit())
			{
				iWrite = DEAD_OPTION_NOT_CONSTANT;
			}
			if (*puiWrites == 0)
			{
				pszValue->Append(szValue);
			}
			else if ((iWrite == DEAD_OPTION_CONSTANT) && !pszValue->Equals(szValue))
			{
				iWrite = DEAD_OPTION_NOT_CONSTANT;
			}
			(*puiWrites)++;
		}
		szValue.Kill();
		if (iWrite == DEAD_OPTION_NOT_CONSTANT)
		{
			return false;
		}
	}
	return bInitialised;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether iContainer, the function a write of pcField is in, is where its
// class starts it: a constructor, or a member of its class whose name
// starts Init, Clear, Reset or Zero.  A field set only elsewhere may get
// its other value from its object being zeroed (memset, "= {}").
//
//////////////////////////////////////////////////////////////////////////
bool CDeadOption::IsInInit(CCPPIndexSymbol* pcField, int32 iContainer)
{
	CCPPIndexSymbol*	pcFunction;
	const char*			szKey;
	const char*			szField;
	size				uiOpen;
	size				uiName;
	size				uiScope;
	size				uiClass;

	if (iContainer < 0)
	{
		return false;
	}
	pcFunction = mpcIndex->GetSymbol((size)iContainer);
	if (!IsCPPFunctionKind(pcFunction->meKind))
	{
		return false;
	}
	szKey = pcFunction->mszKey.Text();
	uiName = CAnalysis::FindFunctionName(szKey, &uiOpen);
	szField = pcField->mszKey.Text();
	uiScope = (size)(CAnalysis::GetLocalName(pcField) - szField);
	if ((uiScope < 2) || (uiName != uiScope) || (strncmp(szKey, szField, uiScope) != 0))
	{
		return false;
	}
	if (FindPrefixInList(szKey + uiName, gaszInitNames) != ARRAY_ELEMENT_NOT_FOUND)
	{
		return true;
	}
	uiClass = uiScope - 2;
	while ((uiClass > 0) && (szField[uiClass - 1] != ':'))
	{
		uiClass--;
	}
	return (uiOpen - uiName == uiScope - 2 - uiClass) && (strncmp(szKey + uiName, szField + uiClass, uiOpen - uiName) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The constant the write (or the declaration) psLocation gives its field,
// from its line: "= value" ended by ; , or ), or an initialiser list's
// "(value)" or "{value}".
//
//////////////////////////////////////////////////////////////////////////
int CDeadOption::ReadWrite(SCPPIndexLocation* psLocation, bool bDeclaration, CChars* pszValue)
{
	const char*	szLine;
	const char*	sz;
	const char*	szStart;
	char		cClose;
	int			iDepth;

	szLine = GetLine(psLocation);
	if ((szLine == NULL) || ((size)(psLocation->iColumn + psLocation->iLength) > strlen(szLine)))
	{
		return DEAD_OPTION_NOT_CONSTANT;
	}
	sz = szLine + psLocation->iColumn + psLocation->iLength;
	while (CTextNavigation::IsSpaceOrTab(*sz))
	{
		sz++;
	}
	if ((sz[0] == '=') && (sz[1] != '='))
	{
		cClose = '\0';
	}
	else if (*sz == '(')
	{
		cClose = ')';
	}
	else if (*sz == '{')
	{
		cClose = '}';
	}
	else
	{
		return bDeclaration ? DEAD_OPTION_NONE : DEAD_OPTION_NOT_CONSTANT;
	}
	sz++;
	szStart = sz;
	iDepth = 0;
	for (; *sz != '\0'; sz++)
	{
		if ((*sz == '(') || (*sz == '{') || (*sz == '['))
		{
			iDepth++;
		}
		else if ((iDepth > 0) && ((*sz == ')') || (*sz == '}') || (*sz == ']')))
		{
			iDepth--;
		}
		else if ((iDepth == 0) && ((*sz == cClose) || ((cClose == '\0') && ((*sz == ';') || (*sz == ',') || (*sz == ')')))))
		{
			break;
		}
	}
	if (*sz == '\0')
	{
		return DEAD_OPTION_NOT_CONSTANT;
	}
	pszValue->Append(szStart, (size)(sz - szStart));
	pszValue->StripWhitespace();
	return IsConstant(pszValue) ? DEAD_OPTION_CONSTANT : DEAD_OPTION_NOT_CONSTANT;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pszValue is true, false, a number or an enumerator; an
// enumerator's scope is taken off.
//
//////////////////////////////////////////////////////////////////////////
bool CDeadOption::IsConstant(CChars* pszValue)
{
	const char*	szText;
	const char*	szLocal;
	size		i;

	szText = pszValue->Text();
	if (pszValue->Equals("true") || pszValue->Equals("false"))
	{
		return true;
	}
	if (((szText[0] >= '0') && (szText[0] <= '9')) || ((szText[0] == '-') && (szText[1] >= '0') && (szText[1] <= '9')))
	{
		for (i = 1; szText[i] != '\0'; i++)
		{
			if (!CTextNavigation::IsWordChar(szText[i]))
			{
				return false;
			}
		}
		return true;
	}
	szLocal = strrchr(szText, ':');
	szLocal = szLocal ? szLocal + 1 : szText;
	for (i = 0; szLocal[i] != '\0'; i++)
	{
		if (!CTextNavigation::IsWordChar(szLocal[i]))
		{
			return false;
		}
	}
	if ((szLocal[0] == '\0') || (mcEnumerators.Get(szLocal, 0) != 1))
	{
		return false;
	}
	if (szLocal != szText)
	{
		pszValue->RemoveFromStart((size)(szLocal - szText));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the reference psLocation has & before it ("&mbX", "&pc->mbX",
// "&this->mbX", "&CClass::mbX"), is a macro's argument, or can't be read.
//
//////////////////////////////////////////////////////////////////////////
bool CDeadOption::IsAddressTaken(SCPPIndexLocation* psLocation)
{
	const char*	szLine;
	const char*	sz;

	szLine = GetLine(psLocation);
	if (szLine == NULL)
	{
		return true;
	}
	sz = szLine + psLocation->iColumn;
	for (;;)
	{
		while ((sz > szLine) && CTextNavigation::IsSpaceOrTab(sz[-1]))
		{
			sz--;
		}
		if ((sz - szLine >= 2) && (((sz[-2] == '-') && (sz[-1] == '>')) || ((sz[-2] == ':') && (sz[-1] == ':'))))
		{
			sz -= 2;
		}
		else if ((sz > szLine) && (sz[-1] == '.'))
		{
			sz--;
		}
		else
		{
			break;
		}
		while ((sz > szLine) && CTextNavigation::IsSpaceOrTab(sz[-1]))
		{
			sz--;
		}
		while ((sz > szLine) && (CTextNavigation::IsWordChar(sz[-1]) || (sz[-1] == ']') || (sz[-1] == '[')))
		{
			sz--;
		}
	}
	if ((sz > szLine) && (sz[-1] == '&') && ((sz - szLine < 2) || (sz[-2] != '&')))
	{
		return true;
	}
	return IsMacroArgument(szLine, sz);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether sz, in szLine, is a macro's argument: a macro's name and ( before
// it, perhaps after other arguments ("U_Enum(meAddress)").  What the
// macro does with it isn't known.
//
//////////////////////////////////////////////////////////////////////////
bool CDeadOption::IsMacroArgument(const char* szLine, const char* sz)
{
	const char*	szEnd;
	int			iDepth;
	CChars		szMacro;
	bool		bMacro;

	iDepth = 0;
	while (sz > szLine)
	{
		sz--;
		if (*sz == ')')
		{
			iDepth++;
		}
		else if ((*sz == '(') && (iDepth > 0))
		{
			iDepth--;
		}
		else if (*sz == '(')
		{
			szEnd = sz;
			while ((szEnd > szLine) && CTextNavigation::IsSpaceOrTab(szEnd[-1]))
			{
				szEnd--;
			}
			sz = szEnd;
			while ((sz > szLine) && CTextNavigation::IsWordChar(sz[-1]))
			{
				sz--;
			}
			if (sz == szEnd)
			{
				continue;
			}
			szMacro.Init("#");
			szMacro.Append(sz, (size)(szEnd - sz));
			bMacro = mpcIndex->FindSymbol(szMacro.Text()) != NULL;
			szMacro.Kill();
			if (bMacro)
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// psLocation's line, NULL if it can't be read.
//
//////////////////////////////////////////////////////////////////////////
const char* CDeadOption::GetLine(SCPPIndexLocation* psLocation)
{
	CArrayChars*	paszLines;

	paszLines = mcLines.Get(mpcIndex->GetFileName(psLocation->uiFile));
	if ((paszLines == NULL) || (psLocation->iLine < 0) || ((size)psLocation->iLine >= paszLines->NumElements()))
	{
		return NULL;
	}
	return paszLines->GetText((size)psLocation->iLine);
}
