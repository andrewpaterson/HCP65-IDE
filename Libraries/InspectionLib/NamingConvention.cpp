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
const char* CNamingConvention::GetFinds(void)
{
	return "A class not named C, a struct not named S or an enum not named E, then a capital or a digit.  A value "
		"class may be named S though declared `#!text class`: it, its bases and the classes derived from it all "
		"named S (BaseLib's `#!text SFloat32Vec3`, from `#!text SVec3`).";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CNamingConvention::GetDo(void)
{
	return "Rename it, or keep it with a `//noinspection` saying why (the object system's [`Ptr`]).";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CNamingConvention::GetTier(void)
{
	return IT_Warning;
}


//////////////////////////////////////////////////////////////////////////
//
// Classes and enums.
//
//////////////////////////////////////////////////////////////////////////
bool CNamingConvention::IsInspectedKind(ECPPSymbolKind eKind)
{
	return IsCPPClassKind(eKind) || (eKind == CPPSK_Enum);
}


//////////////////////////////////////////////////////////////////////////
//
// pcSymbol at its definition in the analysed code, else its declaration:
// a name is fixed (or kept, saying why) where the type is written.  Not
// a type nothing here defines (struct pollfd, another system's), nor one
// of namespace std: neither name is the house's.
//
//////////////////////////////////////////////////////////////////////////
void CNamingConvention::InspectSymbol(CCPPIndexSymbol* pcSymbol)
{
	SCPPIndexLocation*	psPlace;

	psPlace = pcSymbol->GetDefinition();
	if ((psPlace == NULL) || (strncmp(pcSymbol->mszKey.Text(), "std::", 5) == 0))
	{
		return;
	}
	if (!mpcAnalysis->IsAnalysed(mpcIndex->GetFileName(psPlace->uiFile)))
	{
		psPlace = mpcAnalysis->GetAnalysedDeclaredPlace(pcSymbol);
	}
	if (psPlace != NULL)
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
// capital or a digit (S65C64Operand); a value class may be named S
// (IsValueClass).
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
	if ((cLetter == '\0') || !isalpha((unsigned char)szName[0]) || ((szName[0] == cLetter) && (isupper((unsigned char)szName[1]) || isdigit((unsigned char)szName[1]))) || IsValueClass(pcType))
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

