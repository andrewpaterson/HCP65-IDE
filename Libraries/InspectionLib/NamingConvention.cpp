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
#include "BaseLib/ArrayChars.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "Analysis.h"
#include "NamingConvention.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CNamingConvention::GetName(void)
{
	return "NamingConvention";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CNamingConvention::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Classes, enums and parameters.
//
//////////////////////////////////////////////////////////////////////////
bool CNamingConvention::IsInspectedKind(ECPPSymbolKind eKind)
{
	return IsCPPClassKind(eKind) || (eKind == CPPSK_Enum) || (eKind == CPPSK_Parameter);
}


//////////////////////////////////////////////////////////////////////////
//
// pcSymbol at its declaration in the analysed code, not a third party's.
//
//////////////////////////////////////////////////////////////////////////
void CNamingConvention::InspectSymbol(CCPPIndexSymbol* pcSymbol)
{
	SCPPIndexLocation*	psPlace;

	psPlace = mpcAnalysis->GetAnalysedDeclaredPlace(pcSymbol);
	if ((psPlace == NULL) || CAnalysis::HasPathPart(mpcIndex->GetFileName(psPlace->uiFile), "ThirdParty", true))
	{
		return;
	}
	if (pcSymbol->meKind == CPPSK_Parameter)
	{
		InspectParameter(pcSymbol, psPlace);
	}
	else
	{
		InspectType(pcSymbol, psPlace);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The letter a type's name starts with: C for a class, S for a struct, E
// for an enum; '\0' for another (a union).
//
//////////////////////////////////////////////////////////////////////////
char CNamingConvention::GetTypeLetter(ECPPSymbolKind eKind, const char* szClassKey)
{
	if (eKind == CPPSK_Enum)
	{
		return 'E';
	}
	if (StringCompare(szClassKey, "class") == 0)
	{
		return 'C';
	}
	if (StringCompare(szClassKey, "struct") == 0)
	{
		return 'S';
	}
	return '\0';
}


//////////////////////////////////////////////////////////////////////////
//
// Whether c is a letter the house's type names start with: C, S or E
// (GetTypeLetter's).
//
//////////////////////////////////////////////////////////////////////////
bool CNamingConvention::IsTypeLetter(char c)
{
	return (c == 'C') || (c == 'S') || (c == 'E');
}


//////////////////////////////////////////////////////////////////////////
//
// A class's, a struct's or an enum's name against its letter, then a
// capital or a digit (S65C64Operand).
//
//////////////////////////////////////////////////////////////////////////
void CNamingConvention::InspectType(CCPPIndexSymbol* pcType, SCPPIndexLocation* psPlace)
{
	const char*	szName;
	const char*	szKind;
	CChars		szMessage;
	char		cLetter;

	szName = CAnalysis::GetLocalName(pcType);
	szKind = (pcType->meKind == CPPSK_Enum) ? "enum" : GetClassKey(pcType);
	cLetter = GetTypeLetter(pcType->meKind, szKind);
	if ((cLetter == '\0') || !isalpha((unsigned char)szName[0]) || ((szName[0] == cLetter) && (isupper((unsigned char)szName[1]) || isdigit((unsigned char)szName[1]))))
	{
		return;
	}
	szMessage.Init(pcType->mszKey);
	szMessage.AppendList(" is ", (cLetter == 'E') ? "an " : "a ", szKind, ", so its name starts ", NULL);
	szMessage.Append(cLetter);
	szMessage.Append(" and a capital or a digit.  Rename it ");
	szMessage.Append(cLetter);
	if (IsTypeLetter(szName[0]) && isupper((unsigned char)szName[1]))
	{
		szName++;
	}
	szMessage.Append((char)toupper((unsigned char)szName[0]));
	szMessage.AppendList(&szName[1], ".", NULL);
	mpcAnalysis->AddPlaceFinding(this, psPlace, szMessage.Text());
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A parameter's prefix against the forms its type gives, read from its
// declaration's own text (from the ( or , before it).
//
//////////////////////////////////////////////////////////////////////////
void CNamingConvention::InspectParameter(CCPPIndexSymbol* pcParameter, SCPPIndexLocation* psPlace)
{
	SMemberDeclaration	sDeclaration;
	CArrayChars			aszLetters;
	CArrayChars			aszForms;
	CChars				szPrefix;
	CChars				szText;
	CChars				szSubject;
	const char*			szLine;
	int32				iStart;

	szLine = mcLines.GetPlaceLine(mpcIndex, psPlace);
	if ((szLine == NULL) || (psPlace->iColumn <= 0) || ((size)psPlace->iColumn > strlen(szLine)) || !ReadLowerPrefix(CAnalysis::GetLocalName(pcParameter), 0, &szPrefix))
	{
		return;
	}
	iStart = FindParameterStart(szLine, psPlace->iColumn);
	szText.Init(szLine, (size)iStart, (size)psPlace->iColumn);
	szText.Replace('&', ' ');
	if (ReadDeclaration(szText.Text(), psPlace->iColumn - iStart, &sDeclaration))
	{
		aszLetters.Init();
		if (GetLetters(pcParameter, &sDeclaration, &aszLetters))
		{
			aszForms.Init();
			MakeForms(&sDeclaration, &aszLetters, &aszForms);
			if ((aszForms.NumElements() > 0) && !aszForms.Contains(szPrefix.Text()))
			{
				szSubject.Init("Parameter ");
				szSubject.Append(CAnalysis::GetLocalName(pcParameter));
				Report(pcParameter, szSubject.Text(), psPlace, &sDeclaration, "", szPrefix.Text(), aszForms.Get(0)->Text());
				szSubject.Kill();
			}
			aszForms.Kill();
		}
		aszLetters.Kill();
		sDeclaration.szType.Kill();
	}
	szText.Kill();
	szPrefix.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where the parameter whose name is at iColumn of szLine starts: after
// the ( or , before it, outside < >; 0 if the line has neither.
//
//////////////////////////////////////////////////////////////////////////
int32 CNamingConvention::FindParameterStart(const char* szLine, int32 iColumn)
{
	int32	i;
	int		iDepth;

	iDepth = 0;
	for (i = iColumn - 1; i >= 0; i--)
	{
		if (szLine[i] == '>')
		{
			iDepth++;
		}
		else if (szLine[i] == '<')
		{
			iDepth--;
		}
		else if ((iDepth == 0) && ((szLine[i] == '(') || (szLine[i] == ',')))
		{
			return i + 1;
		}
	}
	return 0;
}

