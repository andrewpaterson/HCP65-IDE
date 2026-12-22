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
#include "IDEContent.h"
#include "IDEText.h"
#include "IDELayout.h"


//////////////////////////////////////////////////////////////////////////
//
// Whether c is in szText from uiStart to uiEnd.
//
//////////////////////////////////////////////////////////////////////////
static bool FindIDEChar(const char* szText, size uiStart, size uiEnd, char c)
{
	for (; uiStart < uiEnd; uiStart++)
	{
		if (szText[uiStart] == c)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a sizeof's operand, szText from uiStart to uiEnd, is the class
// whose places are pasClass, or a variable of it.
//
//////////////////////////////////////////////////////////////////////////
static bool IsLayoutOperand(CIDEContent* pcContent, const char* szText, size uiStart, size uiEnd, SIDELineCounter* psLines, const char* szFileName, CArrayIDELocations* pasClass)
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
				//"sizeof(SHeader*)" is a pointer's, though "sizeof(*(SHeader*)pv)" is the class's, and
				//"sizeof(SHeader::miMagic)" is the field's.
				i = SkipSourceBlanks(szText, uiName + (size)psLocation->iLength);
				return !((szText[i] == '*') && !FindIDEChar(szText, uiStart, uiName, '*')) && (szText[i] != ':');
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
	if (pcContent->GetCodeModel()->GetSymbolAt(szFileName, iLine, iColumn, &szKey, &uiKind) && ((uiKind == CPPSK_Variable) || (uiKind == CPPSK_Field) || (uiKind == CPPSK_Parameter)))
	{
		asVariable.Init();
		pcContent->GetCodeModel()->GetSymbolLocations(szKey.Text(), &asVariable, &uiKind);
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
				if (pcContent->GetDocuments()->GetFileText(psDeclaration->szFileName.Text(), &cFile, &szDeclarationText, &uiLength))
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


//////////////////////////////////////////////////////////////////////////
//
// Each sizeof in the project's files that takes the size of szClass (its
// places, pasClass), as a conflict in paszDest.
//
//////////////////////////////////////////////////////////////////////////
static void FindSizeConflicts(CIDEContent* pcContent, const char* szField, const char* szClass, CArrayIDELocations* pasClass, CArrayChars* paszDest)
{
	CIDECodeModel*				pcModel;
	CArrayIDENameOccurrences	asOccurrences;
	SIDENameOccurrence*			psOccurrence;
	SIDELineCounter				sLines;
	CTextFile					cFile;
	CChars						szConflict;
	const char*					szFileName;
	const char*					szText;
	size						uiLength;
	size						uiStart;
	size						uiEnd;
	size						i;
	size						j;
	int							iDepth;

	pcModel = pcContent->GetCodeModel();
	for (i = 0; i < pcModel->NumProjectFiles(); i++)
	{
		szFileName = pcModel->GetProjectFile(i);
		if (FindSourceFileKind(szFileName) == SFK_Other)
		{
			continue;
		}
		cFile.Init();
		asOccurrences.Init();
		if (pcContent->GetDocuments()->GetFileText(szFileName, &cFile, &szText, &uiLength) && strstr(szText, "sizeof"))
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
				if (IsLayoutOperand(pcContent, szText, uiStart, uiEnd, &sLines, szFileName, pasClass))
				{
					sLines.Init(szText);
					sLines.MoveTo(psOccurrence->uiStart);
					szConflict.Init(FindPathFileName(szFileName));
					szConflict.Append(" line ")->Append((int32)(psOccurrence->iLine + 1))->Append(" takes the size of ")->Append(szClass)->Append(" (");
					szConflict.AppendSubString(szText, psOccurrence->uiStart, uiEnd)->Append("): without ")->Append(szField)->Append(" its layout changes, which a file or a device may depend on.");
					paszDest->Add(szConflict.Text());
					szConflict.Kill();
				}
			}
		}
		asOccurrences.Kill();
		cFile.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the braces that open at uiOpen give values in order: anything
// but nothing, zeros ("{0}", "{NULL}", "{{0}}") or fields by name
// ("{.iX = 1}").  *puiAfter is past their end.
//
//////////////////////////////////////////////////////////////////////////
static bool IsOrderedValues(const char* szText, size uiOpen, size* puiAfter)
{
	size	uiAt;
	size	uiWord;
	int		iDepth;
	bool	bValues;

	iDepth = 0;
	bValues = false;
	uiAt = uiOpen;
	do
	{
		if ((szText[uiAt] == '"') || (szText[uiAt] == '\''))
		{
			//A string's or a character's braces and commas are its own.
			bValues = true;
			uiWord = uiAt;
			for (uiAt++; (szText[uiAt] != '\0') && (szText[uiAt] != szText[uiWord]); uiAt++)
			{
				uiAt += ((szText[uiAt] == '\\') && (szText[uiAt + 1] != '\0')) ? 1 : 0;
			}
			uiAt += (szText[uiAt] != '\0') ? 1 : 0;
			continue;
		}
		iDepth += (szText[uiAt] == '{') ? 1 : ((szText[uiAt] == '}') ? -1 : 0);
		if (IsAsciiNameCharacter(szText[uiAt]))
		{
			uiWord = uiAt;
			while (IsAsciiNameCharacter(szText[uiAt]))
			{
				uiAt++;
			}
			bValues |= !(((uiAt - uiWord == 1) && (szText[uiWord] == '0')) || ((uiAt - uiWord == 4) && (strncmp(&szText[uiWord], "NULL", 4) == 0)) || ((uiAt - uiWord == 7) && (strncmp(&szText[uiWord], "nullptr", 7) == 0)));
			continue;
		}
		uiAt++;
	}
	while ((iDepth > 0) && (szText[uiAt] != '\0'));
	*puiAfter = uiAt;
	return bValues && (szText[SkipSourceBlanks(szText, uiOpen + 1)] != '.');
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what follows a class's name at uiAt in szText ("sRow = {1, 2};",
// "asRows[] = {{1, 2}};", "{1, 2}" constructing one) gives an object of it
// its values in order.  A pointer's braces ("SRow* apsRows[] = {&a, &b}")
// don't.
//
//////////////////////////////////////////////////////////////////////////
static bool HasOrderedValues(const char* szText, size uiAt)
{
	bool	bIndirect;

	bIndirect = false;
	while (szText[uiAt] != '\0')
	{
		switch (szText[uiAt])
		{
		case ';':
		case '(':
		case ')':
		case '}':
			return false;
		case '*':
		case '&':
			bIndirect = true;
			uiAt++;
			break;
		case ',':
			bIndirect = false;
			uiAt++;
			break;
		case '=':
			uiAt = SkipSourceBlanks(szText, uiAt + 1);
			if (szText[uiAt] != '{')
			{
				return false;
			}
			break;
		case '{':
			if (IsOrderedValues(szText, uiAt, &uiAt) && !bIndirect)
			{
				return true;
			}
			break;
		default:
			uiAt++;
			break;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Each place that gives an object of szClass its values in order, as a
// conflict in paszDest: without the field each value after its own goes to
// another, which often compiles.
//
//////////////////////////////////////////////////////////////////////////
static void FindValueConflicts(CIDEContent* pcContent, const char* szField, const char* szClass, CArrayIDELocations* pasClass, CArrayChars* paszDest)
{
	SIDELocation*	psLocation;
	CTextFile		cFile;
	CChars			szConflict;
	const char*		szText;
	size			uiLength;
	size			i;

	for (i = 0; i < pasClass->NumElements(); i++)
	{
		psLocation = pasClass->Get(i);
		if ((psLocation->uiRole != CPPIR_Reference) || ((psLocation->uiUsage != CPPUT_Local) && (psLocation->uiUsage != CPPUT_Global) && (psLocation->uiUsage != CPPUT_Field) && (psLocation->uiUsage != CPPUT_TypeInExpression)))
		{
			continue;
		}
		cFile.Init();
		if (pcContent->GetDocuments()->GetFileText(psLocation->szFileName.Text(), &cFile, &szText, &uiLength) && HasOrderedValues(szText, FindIDETextOffset(szText, psLocation->iLine, psLocation->iColumn) + (size)psLocation->iLength))
		{
			szConflict.Init(FindPathFileName(psLocation->szFileName.Text()));
			szConflict.Append(" line ")->Append((int32)(psLocation->iLine + 1))->Append(" gives the fields of ")->Append(szClass)->Append(" their values in order: without ")->Append(szField)->Append(" the values after its own go to other fields.");
			paszDest->Add(szConflict.Text());
			szConflict.Kill();
		}
		cFile.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the field is declared static, from its declaration's line: its
// class's objects don't have it.
//
//////////////////////////////////////////////////////////////////////////
static bool IsStaticField(CIDEContent* pcContent, const char* szFieldKey)
{
	CArrayIDELocations	asField;
	SIDELocation*		psLocation;
	CTextFile			cFile;
	const char*			szText;
	size				uiLength;
	size				uiName;
	size				uiAt;
	size				i;
	uint8				uiKind;
	bool				bStatic;

	asField.Init();
	pcContent->GetCodeModel()->GetSymbolLocations(szFieldKey, &asField, &uiKind);
	bStatic = false;
	for (i = 0; (i < asField.NumElements()) && !bStatic; i++)
	{
		psLocation = asField.Get(i);
		if (psLocation->uiRole == CPPIR_Reference)
		{
			continue;
		}
		cFile.Init();
		if (pcContent->GetDocuments()->GetFileText(psLocation->szFileName.Text(), &cFile, &szText, &uiLength))
		{
			uiName = FindIDETextOffset(szText, psLocation->iLine, psLocation->iColumn);
			for (uiAt = FindIDETextOffset(szText, psLocation->iLine, 0); (uiAt + 6 < uiName) && !bStatic; uiAt++)
			{
				bStatic = (strncmp(&szText[uiAt], "static", 6) == 0) && !IsAsciiNameCharacter(szText[uiAt + 6]) && ((uiAt == 0) || !IsAsciiNameCharacter(szText[uiAt - 1]));
			}
		}
		cFile.Kill();
	}
	KillIDELocations(&asField);
	return bStatic;
}


//////////////////////////////////////////////////////////////////////////
//
// Each place that taking the field szFieldKey out of its class would
// change without an error, a line each in paszDest: none for a static one.
//
//////////////////////////////////////////////////////////////////////////
void FindIDELayoutConflicts(CIDEContent* pcContent, const char* szFieldKey, CArrayChars* paszDest)
{
	CArrayIDELocations	asClass;
	CChars				szClassKey;
	CChars				szClass;
	CChars				szField;
	uint8				uiKind;

	szClassKey.Init();
	GetIDESymbolScope(szFieldKey, &szClassKey);
	if (!szClassKey.Empty() && !IsStaticField(pcContent, szFieldKey))
	{
		szClass.Init();
		szField.Init();
		asClass.Init();
		GetIDESymbolName(szClassKey.Text(), &szClass);
		GetIDEScopedName(szFieldKey, &szField);
		if (pcContent->GetCodeModel()->GetSymbolLocations(szClassKey.Text(), &asClass, &uiKind))
		{
			SortIDELocations(&asClass);
			FindSizeConflicts(pcContent, szField.Text(), szClass.Text(), &asClass, paszDest);
			if (!pcContent->GetCodeModel()->HasConstructor(szClassKey.Text()))
			{
				FindValueConflicts(pcContent, szField.Text(), szClass.Text(), &asClass, paszDest);
			}
		}
		KillIDELocations(&asClass);
		szField.Kill();
		szClass.Kill();
	}
	szClassKey.Kill();
}

