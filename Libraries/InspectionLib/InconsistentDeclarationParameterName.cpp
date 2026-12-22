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
#include "BaseLib/FileUtil.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "Analysis.h"
#include "InconsistentDeclarationParameterName.h"


//Words that are a parameter's type, never its name.
static const char* gaszTypeWords[] =
{
	"int", "char", "short", "long", "unsigned", "signed", "float", "double", "bool", "void", "auto", "wchar_t", "char16_t",
	"char32_t", "const", "volatile", "struct", "class", "enum", "typename", "register", NULL
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsParameterTypeWord(const char* szWord, size uiLength)
{
	return IsStringInList(szWord, uiLength, gaszTypeWords);
}


//////////////////////////////////////////////////////////////////////////
//
// A word that is part of a type but no type alone: const CFoo is a type
// with no name after it.
//
//////////////////////////////////////////////////////////////////////////
static bool IsParameterQualifier(const char* szWord, size uiLength)
{
	static const char*	aszQualifiers[] = {"const", "volatile", "struct", "class", "enum", "typename", "register", NULL};

	return IsStringInList(szWord, uiLength, aszQualifiers);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsParameterNameChar(char c)
{
	return IsAsciiNameStart(c) || ((c >= '0') && (c <= '9'));
}


//////////////////////////////////////////////////////////////////////////
//
// Two names that differ only in their prefix (iLen and uiLen, pcNode and
// psNode) or their letters' case (pcinterruptVector): drift the readers
// judged not worth a finding.
//
//////////////////////////////////////////////////////////////////////////
static bool IsPrefixOrCaseOnly(const char* szLeft, const char* szRight)
{
	const char*	szLeftRest;
	const char*	szRightRest;

	if (StringInsensitiveCompare(szLeft, szRight) == 0)
	{
		return true;
	}
	szLeftRest = szLeft;
	while ((*szLeftRest >= 'a') && (*szLeftRest <= 'z'))
	{
		szLeftRest++;
	}
	szRightRest = szRight;
	while ((*szRightRest >= 'a') && (*szRightRest <= 'z'))
	{
		szRightRest++;
	}
	return (*szLeftRest != '\0') && (StringCompare(szLeftRest, szRightRest) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the declared and defined names differ in a way to report.
//
//////////////////////////////////////////////////////////////////////////
static bool IsRenamed(const char* szDeclared, const char* szDefined)
{
	return (szDeclared[0] != '\0') && (szDefined[0] != '\0') && !IsPrefixOrCaseOnly(szDeclared, szDefined);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CInconsistentDeclarationParameterName::GetName(void)
{
	return "InconsistentDeclarationParameterName";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CInconsistentDeclarationParameterName::GetFinds(void)
{
	return "A function's declaration that names a parameter otherwise than its definition does, by position.  Not a "
		"parameter one of them leaves unnamed, nor names differing only in their prefix or case (iLen and uiLen).";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CInconsistentDeclarationParameterName::GetDo(void)
{
	return "Rename the parameter where it is wrong, usually in the header.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CInconsistentDeclarationParameterName::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Every function with a definition and a declaration apart from it.
//
//////////////////////////////////////////////////////////////////////////
void CInconsistentDeclarationParameterName::Inspect(CAnalysis* pcAnalysis)
{
	CCPPIndexSymbol*	pcSymbol;
	size				i;

	mpcAnalysis = pcAnalysis;
	mpcIndex = pcAnalysis->GetIndex();
	mcLines.Init();
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcSymbol = mpcIndex->GetSymbol(i);
		if (IsCPPFunctionKind(pcSymbol->meKind))
		{
			InspectFunction(pcSymbol);
		}
	}
	mcLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each declaration of the function against its definition, position by
// position: one finding a declaration whose names differ.
//
//////////////////////////////////////////////////////////////////////////
void CInconsistentDeclarationParameterName::InspectFunction(CCPPIndexSymbol* pcFunction)
{
	SCPPIndexLocation*	psDefinition;
	SCPPIndexLocation*	psLocation;
	CArrayChars			aszDefinition;
	CArrayChars			aszDeclaration;
	CChars				szMessage;
	CChars				szFile;
	CFileUtil			cFileUtil;
	size				i;
	size				j;
	size				uiDiffer;
	const char*			szDeclared;
	const char*			szDefined;

	psDefinition = pcFunction->GetDefinition();
	if ((psDefinition == NULL) || (psDefinition->uiFlags & CPPIF_MACRO))
	{
		return;
	}
	aszDefinition.Init();
	if (!ReadParameterNames(psDefinition, &aszDefinition))
	{
		aszDefinition.Kill();
		return;
	}

	for (i = 0; i < pcFunction->NumLocations(); i++)
	{
		psLocation = pcFunction->GetLocation(i);
		if ((psLocation->uiRole != CPPIR_Declaration) || (psLocation->uiFlags & CPPIF_MACRO))
		{
			continue;
		}
		if ((psLocation->uiFile == psDefinition->uiFile) && (psLocation->iLine == psDefinition->iLine))
		{
			continue;
		}
		if (!mpcAnalysis->IsAnalysed(mpcIndex->GetFileName(psLocation->uiFile)))
		{
			continue;
		}
		aszDeclaration.Init();
		if (!ReadParameterNames(psLocation, &aszDeclaration) || (aszDeclaration.NumElements() != aszDefinition.NumElements()))
		{
			aszDeclaration.Kill();
			continue;
		}

		uiDiffer = 0;
		for (j = 0; j < aszDeclaration.NumElements(); j++)
		{
			szDeclared = aszDeclaration.GetText(j);
			szDefined = aszDefinition.GetText(j);
			if (IsRenamed(szDeclared, szDefined))
			{
				uiDiffer++;
			}
		}
		if (uiDiffer > 0)
		{
			szMessage.Init(pcFunction->mszKey.Text());
			szMessage.Append(" is declared with ");
			for (j = 0; j < aszDeclaration.NumElements(); j++)
			{
				szDeclared = aszDeclaration.GetText(j);
				szDefined = aszDefinition.GetText(j);
				if (IsRenamed(szDeclared, szDefined))
				{
					szMessage.Append(szDeclared);
					szMessage.Append(", ");
				}
			}
			szMessage.RemoveFromEnd(2);
			szMessage.Append(" where its definition (");
			szFile.Init();
			cFileUtil.GetFileName(&szFile, mpcIndex->GetFileName(psDefinition->uiFile));
			szMessage.Append(szFile);
			szFile.Kill();
			szMessage.Append(':');
			szMessage.Append(psDefinition->iLine + 1);
			szMessage.Append(") has ");
			for (j = 0; j < aszDeclaration.NumElements(); j++)
			{
				szDeclared = aszDeclaration.GetText(j);
				szDefined = aszDefinition.GetText(j);
				if (IsRenamed(szDeclared, szDefined))
				{
					szMessage.Append(szDefined);
					szMessage.Append(", ");
				}
			}
			szMessage.RemoveFromEnd(2);
			szMessage.Append(": one was renamed and the other left.  Rename to match.");
			mpcAnalysis->AddFinding(this, mpcIndex->GetFileName(psLocation->uiFile), psLocation->iLine, psLocation->iColumn, szMessage.Text(), IF_UnifyNames, pcFunction->mszKey.Text());
			szMessage.Kill();
		}
		aszDeclaration.Kill();
	}
	aszDefinition.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The names of the parameters after the name at psLocation, "" for one
// left unnamed.  False if the list can't be read.
//
//////////////////////////////////////////////////////////////////////////
bool CInconsistentDeclarationParameterName::ReadParameterNames(SCPPIndexLocation* psLocation, CArrayChars* paszDest)
{
	CChars		szList;
	CChars		szName;
	const char*	sz;
	size		uiStart;
	size		i;
	int			iDepth;
	char		c;

	szList.Init();
	if (!ReadParameterList(psLocation, &szList))
	{
		szList.Kill();
		return false;
	}
	sz = szList.Text();
	if (SkipBlanks(sz)[0] == '\0')
	{
		szList.Kill();
		return true;
	}

	iDepth = 0;
	uiStart = 0;
	for (i = 0; ; i++)
	{
		c = sz[i];
		if ((c == '(') || (c == '[') || (c == '{') || (c == '<'))
		{
			iDepth++;
		}
		else if ((c == ')') || (c == ']') || (c == '}') || (c == '>'))
		{
			iDepth--;
		}
		if (((c == ',') && (iDepth == 0)) || (c == '\0'))
		{
			szName.Init();
			ReadParameterName(&sz[uiStart], i - uiStart, &szName);
			paszDest->Add(szName.Text());
			szName.Kill();
			uiStart = i + 1;
		}
		if (c == '\0')
		{
			break;
		}
	}
	szList.Kill();
	return iDepth == 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The text between the ( after the name at psLocation and its ), on one
// line or more, comments left out.  False if there is no ( or no ).
//
//////////////////////////////////////////////////////////////////////////
bool CInconsistentDeclarationParameterName::ReadParameterList(SCPPIndexLocation* psLocation, CChars* pszDest)
{
	CArrayChars*	paszLines;
	const char*		sz;
	size			uiLine;
	size			uiColumn;
	int				iDepth;
	bool			bStarted;
	bool			bComment;
	char			cQuote;
	char			c;

	paszLines = mcLines.Get(mpcIndex->GetFileName(psLocation->uiFile));
	if ((paszLines == NULL) || (psLocation->iLine < 0) || ((size)psLocation->iLine >= paszLines->NumElements()))
	{
		return false;
	}

	iDepth = 0;
	bStarted = false;
	bComment = false;
	cQuote = '\0';
	uiColumn = (size)(psLocation->iColumn + psLocation->iLength);
	for (uiLine = (size)psLocation->iLine; (uiLine < paszLines->NumElements()) && (uiLine < (size)psLocation->iLine + PARAMETER_LIST_MOST_LINES); uiLine++)
	{
		sz = paszLines->GetText(uiLine);
		if (uiColumn > strlen(sz))
		{
			return false;
		}
		for (; sz[uiColumn] != '\0'; uiColumn++)
		{
			c = sz[uiColumn];
			if (bComment)
			{
				if ((c == '*') && (sz[uiColumn + 1] == '/'))
				{
					bComment = false;
					uiColumn++;
				}
				continue;
			}
			if (cQuote != '\0')
			{
				pszDest->Append(c);
				if (c == '\\')
				{
					if (sz[uiColumn + 1] != '\0')
					{
						uiColumn++;
						pszDest->Append(sz[uiColumn]);
					}
				}
				else if (c == cQuote)
				{
					cQuote = '\0';
				}
				continue;
			}
			if ((c == '/') && (sz[uiColumn + 1] == '/'))
			{
				break;
			}
			if ((c == '/') && (sz[uiColumn + 1] == '*'))
			{
				bComment = true;
				uiColumn++;
				continue;
			}
			if (!bStarted)
			{
				if ((c == ' ') || (c == '\t'))
				{
					continue;
				}
				if (c != '(')
				{
					return false;
				}
				bStarted = true;
				iDepth = 1;
				continue;
			}
			if ((c == '"') || (c == '\''))
			{
				cQuote = c;
			}
			else if (c == '(')
			{
				iDepth++;
			}
			else if (c == ')')
			{
				iDepth--;
				if (iDepth == 0)
				{
					return true;
				}
			}
			pszDest->Append(c);
		}
		pszDest->Append(' ');
		uiColumn = 0;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A parameter's name: its last word, when a type comes before it and it
// isn't one of the type's words; a function pointer's the word after its
// (* or (&.  Its default value and array bounds are left out.  "" for a
// parameter left unnamed.
//
//////////////////////////////////////////////////////////////////////////
void CInconsistentDeclarationParameterName::ReadParameterName(const char* szParameter, size uiLength, CChars* pszDest)
{
	size		i;
	size		uiEnd;
	size		uiWord;
	size		uiLast;
	size		uiLastLength;
	bool		bType;
	bool		bLastWord;
	int			iDepth;
	char		c;

	//The default value is left out.
	iDepth = 0;
	uiEnd = uiLength;
	for (i = 0; i < uiLength; i++)
	{
		c = szParameter[i];
		if ((c == '(') || (c == '[') || (c == '{') || (c == '<'))
		{
			iDepth++;
		}
		else if ((c == ')') || (c == ']') || (c == '}') || (c == '>'))
		{
			iDepth--;
		}
		else if ((c == '=') && (iDepth == 0))
		{
			uiEnd = i;
			break;
		}
	}

	//A function pointer: the word after (* or (&.
	for (i = 0; i + 1 < uiEnd; i++)
	{
		if ((szParameter[i] == '(') && ((szParameter[i + 1] == '*') || (szParameter[i + 1] == '&')))
		{
			i = (size)(SkipBlanks(&szParameter[i + 2]) - szParameter);
			uiWord = i;
			while ((i < uiEnd) && IsParameterNameChar(szParameter[i]))
			{
				i++;
			}
			pszDest->Append(&szParameter[uiWord], i - uiWord);
			return;
		}
	}

	//Array bounds are left out.
	while (uiEnd > 0)
	{
		uiEnd = SkipBlanksBack(szParameter, uiEnd, 0);
		if ((uiEnd == 0) || (szParameter[uiEnd - 1] != ']'))
		{
			break;
		}
		while ((uiEnd > 0) && (szParameter[uiEnd - 1] != '['))
		{
			uiEnd--;
		}
		if (uiEnd > 0)
		{
			uiEnd--;
		}
	}

	//The last word, if a word of a type comes before it: a word something follows is the type's, unless it is only a
	//qualifier (const CFoo is unnamed, CFoo* pc and unsigned i are named).
	uiLast = 0;
	uiLastLength = 0;
	bType = false;
	bLastWord = false;
	i = 0;
	while (i < uiEnd)
	{
		c = szParameter[i];
		if ((c == ' ') || (c == '\t'))
		{
			i++;
			continue;
		}
		if (bLastWord && !IsParameterQualifier(&szParameter[uiLast], uiLastLength))
		{
			bType = true;
		}
		if (IsAsciiNameStart(c))
		{
			uiWord = i;
			while ((i < uiEnd) && IsParameterNameChar(szParameter[i]))
			{
				i++;
			}
			uiLast = uiWord;
			uiLastLength = i - uiWord;
			bLastWord = true;
		}
		else
		{
			bLastWord = false;
			i++;
		}
	}
	if (bLastWord && bType && !IsParameterTypeWord(&szParameter[uiLast], uiLastLength))
	{
		pszDest->Append(&szParameter[uiLast], uiLastLength);
	}
}
