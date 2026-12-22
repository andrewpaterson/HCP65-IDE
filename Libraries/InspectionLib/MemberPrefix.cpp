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
#include <stdlib.h>
#include <string.h>
#include "BaseLib/Chars.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/TextNavigation.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "Analysis.h"
#include "MemberPrefix.h"


//The words of a declaration that don't change a member's prefix.
static const char* gaszMemberPrefixIgnoredWords[] = {"static", "const", "mutable", "volatile", "inline", "constexpr", "struct", "class", "enum", "typename", "register", "signed", NULL};

//A class whose name, or a base's, has one of these words is a collection: its prefix says what it holds (mapc, mas,
//mai, mlc, mm), so it is left out.
static const char* gaszMemberPrefixCollectionWords[] = {"Array", "List", "Set", "Map", "Queue", "Stack", "Index", "Tree", "Pool", "Cache", NULL};

//The words a class is declared with.
static const char* gaszMemberPrefixClassKeys[] = {"struct", "union", "class", NULL};

//The ways a pointer is written: p, a (to the first of many), or both.
static const char* gaszMemberPrefixPointerWays[] = {"p", "a", "pa"};

//The integer types whose pointers and arrays may be text (UTF-8's, UTF-16's), sz.
static const char* gaszMemberPrefixTextTypes[] = {"uint8", "uint16", "uint8_t", "uint16_t", NULL};

//The integer and float types, BaseLib's names with the built-in ones, by their letters.
static const char* gaszMemberPrefixInt64Types[] = {"int64", "int64_t", "long long", "long long int", NULL};
static const char* gaszMemberPrefixUint64Types[] = {"uint64", "uint64_t", NULL};
static const char* gaszMemberPrefixSizeTypes[] = {"size", "lsize", "size_t", NULL};
static const char* gaszMemberPrefixIntTypes[] = {"int", "short", "long", "short int", "long int", "int8", "int16", "int32", "int8_t", "int16_t", "int32_t", "ptrdiff_t", "intptr_t", NULL};
static const char* gaszMemberPrefixUintTypes[] = {"uint", "uint8", "uint16", "uint32", "uint8_t", "uint16_t", "uint32_t", "uintptr_t", NULL};
//BaseLib's classes that hold one integer and are read as it: i, as an int's (the user, 2026-12-17).
static const char* gaszMemberPrefixIntClasses[] = {"CAtomicInt", NULL};
static const char* gaszMemberPrefixFloatTypes[] = {"float", "double", "long double", "float32", "float64", NULL};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CMemberPrefix::GetName(void)
{
	return "MemberPrefix";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CMemberPrefix::GetFinds(void)
{
	return "A member whose prefix doesn't follow its type: an `#!text m`, then `#!text a` for each of an array's "
		"`[]`, `#!text p` for each pointer (or `#!text a`, or `#!text pa`: a pointer to the first of many), then "
		"the type's letters: `#!text c` a class, `#!text s` a struct, `#!text u` a union, `#!text e` an enum, "
		"`#!text b` bool, `#!text i` a signed integer, `#!text ui` an unsigned one, `#!text f` a float, `#!text "
		"sz` text (a [`CChars`], a `#!text char*`), `#!text v` void, `#!text p` a [`Ptr`], `#!text i` a "
		"[`CAtomicInt`].  A `#!text size` as `#!text i` and a class as `#!text s` are accepted; a value class "
		"(NamingConvention's) is `#!text s` only.  Not a typedef's type, a collection's (its prefix says what it "
		"holds), nor a field of a class not named in the house's way.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CMemberPrefix::GetDo(void)
{
	return "Rename it with the prefix the finding gives.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CMemberPrefix::GetTier(void)
{
	return IT_Warning;
}


//////////////////////////////////////////////////////////////////////////
//
// Fields.
//
//////////////////////////////////////////////////////////////////////////
bool CMemberPrefix::IsInspectedKind(ECPPSymbolKind eKind)
{
	return eKind == CPPSK_Field;
}


//////////////////////////////////////////////////////////////////////////
//
// pcField reported at its declaration if its name has a prefix, its type
// is one the house's table has letters for, and the prefix is none of the
// forms the type allows.
//
//////////////////////////////////////////////////////////////////////////
void CMemberPrefix::InspectSymbol(CCPPIndexSymbol* pcField)
{
	SCPPIndexLocation*	psPlace;
	const char*			szLine;
	CChars				szPrefix;
	SMemberDeclaration	sDeclaration;
	CArrayChars			aszLetters;
	CArrayChars			aszForms;

	psPlace = mpcAnalysis->GetAnalysedDeclaredPlace(pcField);
	if ((psPlace == NULL) || !IsHouseClassName(pcField->mszKey.Text()))
	{
		return;
	}
	if (!ReadPrefix(CAnalysis::GetLocalName(pcField), &szPrefix))
	{
		return;
	}
	szLine = mcLines.GetPlaceLine(mpcIndex, psPlace);
	if ((szLine != NULL) && ReadDeclaration(szLine, psPlace->iColumn, &sDeclaration))
	{
		aszLetters.Init();
		if (GetLetters(pcField, &sDeclaration, &aszLetters))
		{
			aszForms.Init();
			MakeForms(&sDeclaration, &aszLetters, &aszForms);
			if ((aszForms.NumElements() > 0) && !aszForms.Contains(szPrefix.Text()))
			{
				Report(pcField, pcField->mszKey.Text(), psPlace, &sDeclaration, "m", szPrefix.Text(), aszForms.Get(0)->Text());
			}
			aszForms.Kill();
		}
		aszLetters.Kill();
		sDeclaration.szType.Kill();
	}
	szPrefix.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The letters between szName's m and its first capital: "pc" of mpcIndex.
// False for a name that isn't an m, lower case letters and then a
// capital, a digit or an underscore.
//
//////////////////////////////////////////////////////////////////////////
bool CMemberPrefix::ReadPrefix(const char* szName, CChars* pszDest)
{
	if (szName[0] != 'm')
	{
		return false;
	}
	return ReadLowerPrefix(szName, 1, pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// The lower case letters of szName from uiStart, before a capital, a digit
// or _ ("pc" of pcFile from 0, of mpcFile from 1), put in pszDest; false
// if there are none, or nothing of that kind follows (index).
//
//////////////////////////////////////////////////////////////////////////
bool CMemberPrefix::ReadLowerPrefix(const char* szName, size uiStart, CChars* pszDest)
{
	size	i;

	for (i = uiStart; islower((unsigned char)szName[i]); i++)
	{
	}
	if ((i == uiStart) || !(isupper((unsigned char)szName[i]) || isdigit((unsigned char)szName[i]) || (szName[i] == '_')))
	{
		return false;
	}
	pszDest->Init(szName, uiStart, i);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The declaration on szLine of the field named at iColumn: its type's
// words, then its pointers, before the name, and its arrays' [] or a
// bit-field's width after it.  False for one MemberPrefix can't read: a
// function pointer, a reference, several fields declared together.
//
//////////////////////////////////////////////////////////////////////////
bool CMemberPrefix::ReadDeclaration(const char* szLine, int32 iColumn, SMemberDeclaration* psDest)
{
	int32		i;
	int32		iStart;
	int32		iDepth;
	CChars		szWord;
	const char*	szAfter;

	psDest->szType.Init();
	psDest->iPointers = 0;
	psDest->iArrays = 0;
	psDest->iBits = 0;
	psDest->bUnsigned = false;
	if ((iColumn < 0) || ((size)iColumn > strlen(szLine)))
	{
		psDest->szType.Kill();
		return false;
	}
	for (i = 0; i < iColumn;)
	{
		if (CTextNavigation::IsSpaceOrTab(szLine[i]))
		{
			i++;
		}
		else if (szLine[i] == '*')
		{
			psDest->iPointers++;
			i++;
		}
		else if (CTextNavigation::IsWordChar(szLine[i]) || (szLine[i] == ':'))
		{
			iStart = i;
			while ((i < iColumn) && (CTextNavigation::IsWordChar(szLine[i]) || (szLine[i] == ':')))
			{
				i++;
			}
			if ((i < iColumn) && (szLine[i] == '<'))
			{
				for (iDepth = 0; i < iColumn; i++)
				{
					iDepth += (szLine[i] == '<') ? 1 : ((szLine[i] == '>') ? -1 : 0);
					if (iDepth == 0)
					{
						i++;
						break;
					}
				}
			}
			szWord.Init(szLine, iStart, i);
			if (szWord.Equals("unsigned"))
			{
				psDest->bUnsigned = true;
			}
			else if (!IsStringInList(szWord.Text(), gaszMemberPrefixIgnoredWords))
			{
				if ((psDest->iPointers > 0) || szWord.StartsWith("::") || szWord.EndsWith(":"))
				{
					szWord.Kill();
					psDest->szType.Kill();
					return false;
				}
				if (!psDest->szType.Empty())
				{
					psDest->szType.Append(' ');
				}
				psDest->szType.Append(szWord);
			}
			szWord.Kill();
		}
		else
		{
			psDest->szType.Kill();
			return false;
		}
	}
	if (psDest->szType.Empty())
	{
		if (!psDest->bUnsigned)
		{
			psDest->szType.Kill();
			return false;
		}
		psDest->szType.Append("int");
	}
	for (szAfter = &szLine[iColumn]; CTextNavigation::IsWordChar(*szAfter); szAfter++)
	{
	}
	while (CTextNavigation::IsSpaceOrTab(*szAfter))
	{
		szAfter++;
	}
	while (*szAfter == '[')
	{
		psDest->iArrays++;
		szAfter = strchr(szAfter, ']');
		if (szAfter == NULL)
		{
			psDest->szType.Kill();
			return false;
		}
		for (szAfter++; CTextNavigation::IsSpaceOrTab(*szAfter); szAfter++)
		{
		}
	}
	if ((*szAfter == ':') && (szAfter[1] != ':'))
	{
		psDest->iBits = atoi(&szAfter[1]);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The letters of a built-in type or one of BaseLib's integer and float
// names, the house's first: b for bool, i or ui for an integer, f for a
// float.  False for any other type.
//
//////////////////////////////////////////////////////////////////////////
bool CMemberPrefix::GetPrimitiveLetters(SMemberDeclaration* psDeclaration, CArrayChars* paszDest)
{
	CChars*	pszType;

	pszType = &psDeclaration->szType;
	if (pszType->Equals("bool"))
	{
		paszDest->Add("b");
	}
	else if (pszType->Equals("char"))
	{
		paszDest->AddList(psDeclaration->bUnsigned ? "ui" : "c", psDeclaration->bUnsigned ? "uc" : NULL, NULL);
	}
	else if (IsStringInList(pszType->Text(), gaszMemberPrefixInt64Types))
	{
		paszDest->AddList(psDeclaration->bUnsigned ? "ui" : "i", psDeclaration->bUnsigned ? "ulli" : "lli", NULL);
	}
	else if (IsStringInList(pszType->Text(), gaszMemberPrefixUint64Types))
	{
		paszDest->AddList("ui", "ulli", NULL);
	}
	else if (IsStringInList(pszType->Text(), gaszMemberPrefixSizeTypes))
	{
		paszDest->AddList("ui", "i", NULL);
	}
	else if (IsStringInList(pszType->Text(), gaszMemberPrefixIntTypes))
	{
		paszDest->Add(psDeclaration->bUnsigned ? "ui" : "i");
	}
	else if (IsStringInList(pszType->Text(), gaszMemberPrefixUintTypes))
	{
		paszDest->Add("ui");
	}
	else if (IsStringInList(pszType->Text(), gaszMemberPrefixFloatTypes))
	{
		paszDest->Add("f");
	}
	else if (pszType->Equals("void"))
	{
		paszDest->Add("v");
	}
	else
	{
		return false;
	}
	if ((psDeclaration->iBits == 1) && (psDeclaration->iPointers == 0))
	{
		paszDest->Add("b");
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The letters of pcField's type, the house's first: those of a built-in
// type, p for a Ptr (or the old CPointer), sz or c for a text class
// (CChars, CLargeChars), e for an enum, s for a struct, u for a union, c
// or s for a class.  False for a type the index can't say is one of them,
// and for a collection.
//
//////////////////////////////////////////////////////////////////////////
bool CMemberPrefix::GetLetters(CCPPIndexSymbol* pcField, SMemberDeclaration* psDeclaration, CArrayChars* paszDest)
{
	CChars				szName;
	CCPPIndexSymbol*	pcType;
	const char*			szLocal;
	const char*			szKeyWord;
	int					iOpen;
	bool				bLetters;

	if (GetPrimitiveLetters(psDeclaration, paszDest))
	{
		return true;
	}
	if (psDeclaration->bUnsigned)
	{
		return false;
	}
	if (psDeclaration->szType.StartsWith("Ptr<"))
	{
		paszDest->Add("p");
		return true;
	}
	if (psDeclaration->szType.StartsWith("Weak<"))
	{
		paszDest->AddList("w", "p", NULL);
		return true;
	}
	szName.Init(psDeclaration->szType);
	iOpen = (int)szName.Find('<');
	if (iOpen >= 0)
	{
		szName.SetLength((size)iOpen);
	}
	szLocal = strrchr(szName.Text(), ':');
	szLocal = (szLocal != NULL) ? szLocal + 1 : szName.Text();
	bLetters = false;
	if (StringCompare(szLocal, "CPointer") == 0)
	{
		paszDest->Add("p");
		bLetters = true;
	}
	else if (IsStringInList(szLocal, gaszMemberPrefixIntClasses))
	{
		paszDest->Add("i");
		bLetters = true;
	}
	else if (!IsCollectionName(szLocal) && IsTextClassName(szLocal))
	{
		paszDest->AddList("sz", "c", NULL);
		bLetters = true;
	}
	else
	{
		pcType = FindType(mpcIndex, pcField, szName.Text());
		if ((pcType != NULL) && (pcType->meKind == CPPSK_Enum))
		{
			paszDest->Add("e");
			bLetters = true;
		}
		else if ((pcType != NULL) && IsCPPClassKind(pcType->meKind) && !mpcIndex->AnyBase(pcType, IsCollectionClass, NULL))
		{
			szKeyWord = GetClassKey(pcType);
			if (IsValueClass(pcType))
			{
				paszDest->Add("s");
			}
			else if (StringCompare(szKeyWord, "union") == 0)
			{
				paszDest->Add("u");
			}
			else
			{
				paszDest->AddList((StringCompare(szKeyWord, "struct") == 0) ? "s" : "c", "s", NULL);
			}
			bLetters = true;
		}
	}
	szName.Kill();
	return bLetters;
}


//////////////////////////////////////////////////////////////////////////
//
// Each prefix the declaration allows: a for each of its own [], p, a or
// pa for each pointer (a pointer may be to the first of many), then one of
// paszLetters; a char's text as sz in place of its last p or a and c, and
// first (a pointer to a char is text; an array of them may be bytes, ac);
// UTF-8's and UTF-16's text as sz too, after the others.
//
//////////////////////////////////////////////////////////////////////////
void CMemberPrefix::MakeForms(SMemberDeclaration* psDeclaration, CArrayChars* paszLetters, CArrayChars* paszDest)
{
	int		iChoices;
	int		iChoice;
	int		iPointer;
	int		iWay;
	size	i;
	CChars	szIndirection;
	CChars	szForm;
	bool	bChar;
	bool	bText;

	bChar = psDeclaration->szType.Equals("char") && !psDeclaration->bUnsigned;
	bText = IsStringInList(psDeclaration->szType.Text(), gaszMemberPrefixTextTypes) || (psDeclaration->bUnsigned && psDeclaration->szType.Equals("char"));
	iChoices = 1;
	for (iPointer = 0; iPointer < psDeclaration->iPointers; iPointer++)
	{
		iChoices *= 3;
	}
	for (iChoice = 0; iChoice < iChoices; iChoice++)
	{
		szIndirection.Init();
		szIndirection.Append('a', psDeclaration->iArrays);
		for (iPointer = 0, iWay = iChoice; iPointer < psDeclaration->iPointers; iPointer++, iWay /= 3)
		{
			szIndirection.Append(gaszMemberPrefixPointerWays[iWay % 3]);
		}
		if (bChar && (szIndirection.Length() > 0))
		{
			szForm.Init(szIndirection.Text(), 0, szIndirection.Length() - 1);
			szForm.Append("sz");
			AddForm(&szForm, paszDest);
		}
		for (i = 0; i < paszLetters->NumElements(); i++)
		{
			if (bChar && szIndirection.EndsWith('p'))
			{
				continue;
			}
			szForm.Init(szIndirection);
			szForm.Append(paszLetters->Get(i));
			AddForm(&szForm, paszDest);
		}
		if (bText && (szIndirection.Length() > 0))
		{
			szForm.Init(szIndirection.Text(), 0, szIndirection.Length() - 1);
			szForm.Append("sz");
			AddForm(&szForm, paszDest);
		}
		szIndirection.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pszForm added to paszDest if it isn't there, and killed.
//
//////////////////////////////////////////////////////////////////////////
void CMemberPrefix::AddForm(CChars* pszForm, CArrayChars* paszDest)
{
	if (!paszDest->Contains(pszForm))
	{
		paszDest->Add(pszForm->Text());
	}
	pszForm->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcClass's name is S and a capital or a digit.
//
//////////////////////////////////////////////////////////////////////////
bool CMemberPrefix::IsSNamed(CCPPIndexSymbol* pcClass)
{
	const char*	szName;

	szName = CAnalysis::GetLocalName(pcClass);
	return (szName[0] == 'S') && (isupper((unsigned char)szName[1]) || isdigit((unsigned char)szName[1]));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcClass isn't named S and a capital or a digit (AnyBase's test).
//
//////////////////////////////////////////////////////////////////////////
bool CMemberPrefix::IsNotSNamed(CCPPIndexSymbol* pcClass, const void* pvWith)
{
	return !IsSNamed(pcClass);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcClass is a value class: it, every class it derives from and
// every class derived from it named S and a capital or a digit (BaseLib's
// SFloat32Vec3, declared class, from SVec3<float32, float64>).  Its name
// is allowed and its prefix is s, as a struct's (the user, 2026-12-17).
//
//////////////////////////////////////////////////////////////////////////
bool CMemberPrefix::IsValueClass(CCPPIndexSymbol* pcClass)
{
	size	i;

	if (!IsCPPClassKind(pcClass->meKind) || mpcIndex->AnyBase(pcClass, IsNotSNamed, NULL))
	{
		return false;
	}
	for (i = 0; i < pcClass->maiDerived.NumElements(); i++)
	{
		if (!IsSNamed(mpcIndex->GetSymbol((size)pcClass->maiDerived.GetValue(i))))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The word before pcClass's name where it is defined (else declared):
// "struct", "union" or "class"; "" if it is none of them.
//
//////////////////////////////////////////////////////////////////////////
const char* CMemberPrefix::GetClassKey(CCPPIndexSymbol* pcClass)
{
	SCPPIndexLocation*	psPlace;
	const char*			szLine;
	int32				iEnd;
	int32				iStart;
	size				i;

	psPlace = pcClass->GetDefinition();
	if (psPlace == NULL)
	{
		psPlace = CAnalysis::GetDeclaredPlace(pcClass);
	}
	szLine = mcLines.GetPlaceLine(mpcIndex, psPlace);
	if ((szLine == NULL) || (psPlace->iColumn < 0) || ((size)psPlace->iColumn > strlen(szLine)))
	{
		return "";
	}
	for (iEnd = psPlace->iColumn; (iEnd > 0) && CTextNavigation::IsSpaceOrTab(szLine[iEnd - 1]); iEnd--)
	{
	}
	for (iStart = iEnd; (iStart > 0) && CTextNavigation::IsWordChar(szLine[iStart - 1]); iStart--)
	{
	}
	i = FindStringInList(&szLine[iStart], (size)(iEnd - iStart), gaszMemberPrefixClassKeys);
	return (i != ARRAY_ELEMENT_NOT_FOUND) ? gaszMemberPrefixClassKeys[i] : "";
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcClass's name is a collection's (IsCollectionName); pvWith,
// CCPPIndex::AnyBase's, isn't used.
//
//////////////////////////////////////////////////////////////////////////
bool CMemberPrefix::IsCollectionClass(CCPPIndexSymbol* pcClass, const void* pvWith)
{
	return IsCollectionName(CAnalysis::GetLocalName(pcClass));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szName has a collection's word (Array, List, Map ...) as a word
// of its own: followed by its end, a capital, a digit or a <.
//
//////////////////////////////////////////////////////////////////////////
bool CMemberPrefix::IsCollectionName(const char* szName)
{
	size		i;
	size		uiLength;
	const char*	szFound;
	char		c;

	for (i = 0; gaszMemberPrefixCollectionWords[i] != NULL; i++)
	{
		uiLength = strlen(gaszMemberPrefixCollectionWords[i]);
		for (szFound = strstr(szName, gaszMemberPrefixCollectionWords[i]); szFound != NULL; szFound = strstr(szFound + 1, gaszMemberPrefixCollectionWords[i]))
		{
			c = szFound[uiLength];
			if ((c == '\0') || isupper((unsigned char)c) || isdigit((unsigned char)c) || (c == '<') || (c == '_'))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szName is a text class's: Chars a word of it (CChars,
// CCharsImmutable, CLargeChars).
//
//////////////////////////////////////////////////////////////////////////
bool CMemberPrefix::IsTextClassName(const char* szName)
{
	const char*	szFound;
	char		c;

	for (szFound = strstr(szName, "Chars"); szFound != NULL; szFound = strstr(szFound + 1, "Chars"))
	{
		c = szFound[5];
		if ((c == '\0') || isupper((unsigned char)c) || isdigit((unsigned char)c))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the class a field's key szKey names (the scope before its last
// ::) is named in the house's way: C or S, then a capital or a digit.
// Third-party code's (VkExtent2D, timsort) isn't, and keeps its own names.
//
//////////////////////////////////////////////////////////////////////////
bool CMemberPrefix::IsHouseClassName(const char* szKey)
{
	const char*	szEnd;
	const char*	szStart;

	szEnd = strrchr(szKey, ':');
	if ((szEnd == NULL) || (szEnd - szKey < 3) || (szEnd[-1] != ':'))
	{
		return false;
	}
	szEnd--;
	for (szStart = szEnd; (szStart > szKey) && (szStart[-1] != ':'); szStart--)
	{
	}
	return (szEnd - szStart >= 2) && ((szStart[0] == 'C') || (szStart[0] == 'S')) && (isupper((unsigned char)szStart[1]) || isdigit((unsigned char)szStart[1]));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szText is one digit or more and nothing else.
//
//////////////////////////////////////////////////////////////////////////
bool CMemberPrefix::IsDigits(const char* szText)
{
	size	i;

	for (i = 0; (szText[i] >= '0') && (szText[i] <= '9'); i++)
	{
	}
	return (i > 0) && (szText[i] == '\0');
}


//////////////////////////////////////////////////////////////////////////
//
// The finding at pcField's declaration, naming the prefix szForm its type
// gives; szSubject names pcField, and szMark is what goes before the
// prefix ("m" for a member).  An axis, x, y or z, read as its prefix is
// the name's first letter: x1 is fX1 and xStart iXStart, as the house
// writes iX1 and fX, not f1 for both x1 and y1.  So is any letter with
// only digits after it, a label of a row or a corner: c1 is fC1, not f1
// beside a1's fA1.
//
//////////////////////////////////////////////////////////////////////////
void CMemberPrefix::Report(CCPPIndexSymbol* pcField, const char* szSubject, SCPPIndexLocation* psPlace, SMemberDeclaration* psDeclaration, const char* szMark, const char* szPrefix, const char* szForm)
{
	CChars				szMessage;
	const char*			szName;
	int					i;
	SInspectionFinding*	psFinding;
	CChars				szNewName;
	bool				bAxis;

	szName = CAnalysis::GetLocalName(pcField);
	bAxis = (strlen(szPrefix) == 1) && ((strchr("xyz", szPrefix[0]) != NULL) || IsDigits(&szName[strlen(szMark) + 1]));
	szNewName.Init(szMark);
	szNewName.Append(szForm);
	if (bAxis)
	{
		szNewName.Append((char)toupper((unsigned char)szPrefix[0]));
	}
	szNewName.Append(&szName[strlen(szMark) + strlen(szPrefix)]);
	szMessage.Init(szSubject);
	szMessage.Append("'s type is ");
	if (psDeclaration->bUnsigned)
	{
		szMessage.Append("unsigned ");
	}
	szMessage.Append(psDeclaration->szType);
	szMessage.Append('*', psDeclaration->iPointers);
	for (i = 0; i < psDeclaration->iArrays; i++)
	{
		szMessage.Append("[]");
	}
	szMessage.AppendList(", so its prefix is ", szForm, NULL);
	if (!bAxis)
	{
		szMessage.AppendList(", not ", szPrefix, NULL);
	}
	szMessage.AppendList(".  Rename it ", szNewName.Text(), ".", NULL);
	psFinding = mpcAnalysis->AddPlaceFinding(this, psPlace, szMessage.Text());
	if (psFinding != NULL)
	{
		//Its fix is Rename, to the name the message gives.
		psFinding->eFix = IF_Rename;
		psFinding->szSymbol.Set(pcField->mszKey);
		psFinding->szNewName.Set(szNewName);
	}
	szNewName.Kill();
	szMessage.Kill();
}

