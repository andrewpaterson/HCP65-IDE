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
#include <ctype.h>
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "BaseLib/TextNavigation.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "Analysis.h"
#include "ClassBodies.h"
#include "SymbolInspection.h"
#include "ByValueParameter.h"


//The tokens after a name that change it.
static const char* gaszByValueParameterChanges[] = { "=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>=", "++", "--", NULL };

//The members that only read, and the starts of names that only read: a call of another may change the copy.
static const char* gaszByValueParameterReading[] = { "Text", "Length", "Empty", "Equals", "EqualsIgnoreCase", "StartsWith", "EndsWith", "Contains", "ContainsIgnoreCase", "Find", "FindFromEnd", "GetChar", "Compare", "CompareIgnoreCase", "Dump", "Print", "Last", NULL };
static const char* gaszByValueParameterReadingStarts[] = { "Get", "Is", "Has", "Find", "Count", "Num", "Equals", "Compare", "Print", "Dump", "Contains", NULL };

//The words before a parameter's type that don't change what it is.
static const char* gaszByValueParameterQualifiers[] = { "const", "struct", "class", NULL };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CByValueParameter::GetName(void)
{
	return "ByValueParameter";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CByValueParameter::GetFinds(void)
{
	return "A [`CChars`], or a struct of more than four fields, passed by value and never changed: a `#!text "
		"CChars`'s copy shares its caller's buffer, a struct's is made on every call.  Changed is assigned, "
		"incremented, its address taken, a field of it assigned or a member called that doesn't only read.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CByValueParameter::GetDo(void)
{
	return "Pass it as a `#!text const` reference.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CByValueParameter::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CByValueParameter::Start(void)
{
	mcFields.Init(mpcIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CByValueParameter::Stop(void)
{
	mcFields.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The definition's parameters, read from its text from the function's
// name's ( to its ), over BY_VALUE_PARAMETER_MOST_LINES lines at most.
//
//////////////////////////////////////////////////////////////////////////
void CByValueParameter::InspectBody(void)
{
	const char*	szFileName;
	const char*	szLine;
	const char*	szLocal;
	CChars		szParameter;
	int32		iLine;
	int32		iColumn;
	int32		iStartLine;
	int32		iStartColumn;
	int			iDepth;

	szLocal = CClassBodies::GetLocalName(mpsBody);
	szFileName = mpcIndex->GetFileName(mpsBody->uiFile);
	iLine = mpsBody->iLine;
	szLine = mcLines.GetLine(szFileName, iLine);
	if ((szLine == NULL) || !IsAsciiNameStart(szLocal[0]) || StartsWithWholeWord(szLocal, "operator"))
	{
		return;
	}
	iColumn = FindOpen(szLine, szLocal);
	if (iColumn < 0)
	{
		return;
	}
	szParameter.Init();
	iDepth = 0;
	iStartLine = iLine;
	iStartColumn = iColumn;
	for (;;)
	{
		if (szLine[iColumn] == '\0')
		{
			iLine++;
			szLine = mcLines.GetLine(szFileName, iLine);
			if ((szLine == NULL) || (iLine - mpsBody->iLine >= BY_VALUE_PARAMETER_MOST_LINES))
			{
				break;
			}
			iColumn = 0;
			szParameter.Append(' ');
			continue;
		}
		if ((iDepth == 0) && ((szLine[iColumn] == ',') || (szLine[iColumn] == ')')))
		{
			InspectParameter(&szParameter, iStartLine, iStartColumn);
			if (szLine[iColumn] == ')')
			{
				break;
			}
			szParameter.Clear();
			iStartLine = iLine;
			iStartColumn = iColumn + 1;
		}
		else
		{
			iDepth += ((szLine[iColumn] == '(') || (szLine[iColumn] == '<')) ? 1 : (((szLine[iColumn] == ')') || (szLine[iColumn] == '>')) ? -1 : 0);
			szParameter.Append(szLine[iColumn]);
		}
		iColumn++;
	}
	szParameter.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The column just after the ( of the parameter list of szName on szLine,
// -1 if the line hasn't szName followed by one.
//
//////////////////////////////////////////////////////////////////////////
int32 CByValueParameter::FindOpen(const char* szLine, const char* szName)
{
	const char*	szFound;
	const char*	szAfter;
	size		uiLength;

	uiLength = strlen(szName);
	for (szFound = strstr(szLine, szName); szFound != NULL; szFound = strstr(szFound + 1, szName))
	{
		szAfter = SkipBlanks(szFound + uiLength);
		if ((*szAfter == '(') && ((szFound == szLine) || !CTextNavigation::IsWordChar(szFound[-1])))
		{
			return (int32)(szAfter - szLine) + 1;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// One parameter's text, "const CChars sz", begun at iLine and iColumn:
// reported if it is a copy worth saying that the body never changes.
//
//////////////////////////////////////////////////////////////////////////
void CByValueParameter::InspectParameter(CChars* pszParameter, int32 iLine, int32 iColumn)
{
	CChars		szText;
	CChars		szType;
	CChars		szWhy;
	CChars		szMessage;
	const char*	szName;
	const char*	szStart;
	int			iDefault;

	szText.Init(*pszParameter);
	iDefault = (int)szText.Find('=');
	if (iDefault >= 0)
	{
		szText.SetLength((size)iDefault);
	}
	iColumn += (int32)(SkipBlanks(pszParameter->Text()) - pszParameter->Text());
	szText.StripWhitespace();
	szName = szText.Text() + szText.Length();
	while ((szName > szText.Text()) && CTextNavigation::IsWordChar(szName[-1]))
	{
		szName--;
	}
	szStart = SkipBlanks(szText.Text());
	while (IsQualified(szStart))
	{
		while (CTextNavigation::IsWordChar(*szStart))
		{
			szStart++;
		}
		szStart = SkipBlanks(szStart);
	}
	if ((szName <= szStart) || (strpbrk(szStart, "*&[(<.") != NULL))
	{
		szText.Kill();
		return;
	}
	szType.Init(szStart, 0, (size)(szName - szStart));
	szType.StripWhitespace();
	szWhy.Init();
	if (GetCopied(szType.Text(), &szWhy) && !IsChanged(szName))
	{
		szMessage.Init("Parameter ");
		szMessage.AppendList(szName, " of ", mpsBody->szName.Text(), " is ", szWhy.Text(), "  Pass const ", szType.Text(), "& instead.", NULL);
		mpcAnalysis->AddBodyFinding(this, mpsBody, iLine, iColumn, szMessage.Text());
		szMessage.Kill();
	}
	szWhy.Kill();
	szType.Kill();
	szText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a parameter of szType is a copy worth saying, and what it is
// and why, appended to pszDest: a CChars, or a struct (an S name) of more
// than BY_VALUE_PARAMETER_MOST_FIELDS fields.
//
//////////////////////////////////////////////////////////////////////////
bool CByValueParameter::GetCopied(const char* szType, CChars* pszDest)
{
	CCPPIndexSymbol*	pcType;
	size				uiFields;

	if (StringCompare(szType, "CChars") == 0)
	{
		pszDest->Append("a CChars passed by value and never changed: its copy shares the caller's buffer.");
		return true;
	}
	if ((szType[0] != 'S') || !isupper((unsigned char)szType[1]))
	{
		return false;
	}
	pcType = CSymbolInspection::FindScopedType(mpcIndex, mpsBody->szName.Text(), szType);
	if ((pcType == NULL) || !IsCPPClassKind(pcType->meKind))
	{
		return false;
	}
	uiFields = mcFields.Count(pcType->mszKey.Text());
	if (uiFields <= BY_VALUE_PARAMETER_MOST_FIELDS)
	{
		return false;
	}
	pszDest->AppendList("an ", szType, " (", NULL);
	pszDest->Append(uiFields);
	pszDest->Append(" fields) passed by value and never changed: it is copied on every call.");
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the body may change the parameter szName: assigns it or one of
// its fields, increments it, takes its address or calls a member of it
// that doesn't only read.
//
//////////////////////////////////////////////////////////////////////////
bool CByValueParameter::IsChanged(const char* szName)
{
	const char*	szBefore;
	const char*	szAfter;
	int32		i;

	for (i = 0; i < (int32)mpsBody->maiTokens.NumElements(); i++)
	{
		if (StringCompare(mpcBodies->GetTokenText(mpsBody, i), szName) != 0)
		{
			continue;
		}
		szBefore = mpcBodies->GetTokenText(mpsBody, i - 1);
		szAfter = mpcBodies->GetTokenText(mpsBody, i + 1);
		if ((StringCompare(szBefore, "&") == 0) || (StringCompare(szBefore, "++") == 0) || (StringCompare(szBefore, "--") == 0) || IsStringInList(szAfter, gaszByValueParameterChanges))
		{
			return true;
		}
		if ((StringCompare(szAfter, ".") == 0) && ((StringCompare(mpcBodies->GetTokenText(mpsBody, i + 3), "(") == 0) ? !IsReadingCall(mpcBodies->GetTokenText(mpsBody, i + 2)) : IsStringInList(mpcBodies->GetTokenText(mpsBody, i + 3), gaszByValueParameterChanges)))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a call of the member szMember only reads its object.
//
//////////////////////////////////////////////////////////////////////////
bool CByValueParameter::IsReadingCall(const char* szMember)
{
	return IsStringInList(szMember, gaszByValueParameterReading) || (FindPrefixInList(szMember, gaszByValueParameterReadingStarts) != ARRAY_ELEMENT_NOT_FOUND);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szText starts with a word that qualifies a type, "const".
//
//////////////////////////////////////////////////////////////////////////
bool CByValueParameter::IsQualified(const char* szText)
{
	size	i;

	for (i = 0; gaszByValueParameterQualifiers[i] != NULL; i++)
	{
		if (StartsWithWholeWord(szText, gaszByValueParameterQualifiers[i]))
		{
			return true;
		}
	}
	return false;
}
