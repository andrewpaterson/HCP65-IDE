/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela IndexLib

Codaphela IndexLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela IndexLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela IndexLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "BaseLib/TextFile.h"
#include "CppCompilerLib/CPPIndex.h"
#include "SourceText.h"
#include "WorkspaceIndex.h"
#include "ClassQuery.h"


//The types a "count" field has: the last word of its type.
static const char* gaszClassQueryIntegers[] = { "size", "lsize", "Count", "int", "int8", "int16", "int32", "int64",
	"uint", "uint8", "uint16", "uint32", "uint64", "unsigned", "long", "short", "size_t", "ptrdiff_t", NULL };

//The shapes' names, in the order of their CLASS_QUERY_ bits.
static const char* gaszClassQueryShapes[] = { "pointer", "count", "self", NULL };


//////////////////////////////////////////////////////////////////////////
//
// Two matches by their classes' keys.
//
//////////////////////////////////////////////////////////////////////////
static int CompareClassQueryMatches(const void* pvLeft, const void* pvRight)
{
	return StringCompare(((SClassQueryMatch*)pvLeft)->szKey.Text(), ((SClassQueryMatch*)pvRight)->szKey.Text());
}


//////////////////////////////////////////////////////////////////////////
//
// Where line iLine (from 0) of szText starts; its end if it has fewer.
//
//////////////////////////////////////////////////////////////////////////
static size FindClassQueryLine(const char* szText, int32 iLine)
{
	const char*	szEnd;
	size		uiLine;
	int32		i;

	uiLine = 0;
	for (i = 0; (i < iLine) && (szText[uiLine] != '\0'); i++)
	{
		szEnd = strchr(&szText[uiLine], '\n');
		uiLine = szEnd ? (size)(szEnd - szText) + 1 : uiLine + StrLen(&szText[uiLine]);
	}
	return uiLine;
}


//////////////////////////////////////////////////////////////////////////
//
// A symbol's name, after its scope's ("CList::mpsFirst" is "mpsFirst"),
// for a key with no template arguments, as CAnalysis::GetLocalName.
//
//////////////////////////////////////////////////////////////////////////
static const char* GetClassQueryName(const char* szKey)
{
	const char*	szName;

	szName = strrchr(szKey, ':');
	return szName ? szName + 1 : szKey;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void SClassQueryMatch::Init(void)
{
	szKey.Init();
	szFile.Init();
	iLine = 0;
	szComment.Init();
	szWhy.Init();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void SClassQueryMatch::Kill(void)
{
	szWhy.Kill();
	szComment.Kill();
	szFile.Kill();
	szKey.Kill();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void SClassQueryField::Init(void)
{
	szName.Init();
	szType.Init();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void SClassQueryField::Kill(void)
{
	szType.Kill();
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a field's type ("size", "unsigned int", "const int32") is an
// integer's: its last word is one.
//
//////////////////////////////////////////////////////////////////////////
bool IsClassQueryIntegerType(const char* szType)
{
	size	uiEnd;
	size	uiStart;

	uiEnd = StrLen(szType);
	while ((uiEnd > 0) && ((szType[uiEnd - 1] == ' ') || (szType[uiEnd - 1] == '\t')))
	{
		uiEnd--;
	}
	uiStart = uiEnd;
	while ((uiStart > 0) && IsAsciiNameCharacter(szType[uiStart - 1]))
	{
		uiStart--;
	}
	return (uiEnd > uiStart) && IsStringInList(&szType[uiStart], uiEnd - uiStart, gaszClassQueryIntegers);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a field's type is a pointer: it has a * outside a template's
// arguments, or it is a Ptr<> or a CPointer (StandardLib's).
//
//////////////////////////////////////////////////////////////////////////
bool IsClassQueryPointerType(const char* szType)
{
	size	i;
	int		iAngles;

	iAngles = 0;
	for (i = 0; szType[i] != '\0'; i++)
	{
		if (szType[i] == '<')
		{
			iAngles++;
		}
		else if (szType[i] == '>')
		{
			iAngles--;
		}
		else if ((szType[i] == '*') && (iAngles == 0))
		{
			return true;
		}
	}
	return ContainsWholeWord(szType, "Ptr") || ContainsWholeWord(szType, "CPointer");
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CClassQuery::Init(void)
{
	maszWords.Init();
	muiShapes = 0;
	mpcIndex = NULL;
	maszTexts.Init();
	maiTextOf.Init();
	maiOwnFile.Init();
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CClassQuery::Kill(void)
{
	maiOwnFile.Kill();
	maiTextOf.Kill();
	maszTexts.Kill();
	maszWords.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The words a class is looked for by, separated by commas or spaces
// ("pool,chunk reuse").
//
//////////////////////////////////////////////////////////////////////////
void CClassQuery::AddWords(const char* szWords)
{
	CChars	szWord;
	size	i;
	size	uiStart;

	uiStart = 0;
	for (i = 0;; i++)
	{
		if ((szWords[i] == '\0') || (szWords[i] == ',') || (szWords[i] == ' '))
		{
			if (i > uiStart)
			{
				szWord.Init();
				szWord.AppendSubString(szWords, uiStart, i);
				szWord.LowerCase();
				maszWords.AddIfUnique(szWord.Text());
				szWord.Kill();
			}
			uiStart = i + 1;
			if (szWords[i] == '\0')
			{
				break;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The shapes a class's fields must all have, by their names separated by
// commas ("pointer,count").  False if one isn't a shape's name.
//
//////////////////////////////////////////////////////////////////////////
bool CClassQuery::AddShapes(const char* szShapes)
{
	size	i;
	size	uiStart;
	size	uiShape;

	uiStart = 0;
	for (i = 0;; i++)
	{
		if ((szShapes[i] == '\0') || (szShapes[i] == ','))
		{
			if (i > uiStart)
			{
				uiShape = FindStringInList(&szShapes[uiStart], i - uiStart, gaszClassQueryShapes);
				if (uiShape == ARRAY_ELEMENT_NOT_FOUND)
				{
					return false;
				}
				muiShapes |= (1u << uiShape);
			}
			uiStart = i + 1;
			if (szShapes[i] == '\0')
			{
				break;
			}
		}
	}
	return true;
}


size CClassQuery::NumWords(void) const { return maszWords.NumElements(); }
uint32 CClassQuery::GetShapes(void) const { return muiShapes; }


//////////////////////////////////////////////////////////////////////////
//
// The classes defined in the workspace's files (not its system headers')
// that the words and the shapes find, added to pasDest in their keys'
// order: a class is found if it has one of the words (or none were
// given) and all of the shapes.  A template's instances aren't asked, as
// the template is.  The number added.  The index is read without its
// mutex: run it once the indexing is done.
//
//////////////////////////////////////////////////////////////////////////
size CClassQuery::Run(CWorkspaceIndex* pcWorkspace, CArrayClassQueryMatches* pasDest)
{
	CCPPIndexSymbol*			pcSymbol;
	CCPPIndexSymbol*			pcClass;
	SCPPIndexLocation*			psLocation;
	SClassQueryMatch*			psMatch;
	SClassQueryField*			psField;
	CArrayClassQueryFields*		pasFields;
	CArrayTemplate<CArrayClassQueryFields>	aasFields;
	CArrayInt					aiClassOf;
	CArrayInt					aiClasses;
	CChars						szComment;
	CChars						szWhy;
	const char*					szText;
	const char*					szName;
	size						uiFirst;
	size						i;
	size						j;
	int							iClass;

	mpcIndex = pcWorkspace->GetIndex();
	maiTextOf.Resize(mpcIndex->NumFiles());
	maiTextOf.SetArrayValues(-1);
	maiOwnFile.Resize(mpcIndex->NumFiles());
	maiOwnFile.SetArrayValues(-1);

	//The classes asked, each with its fields: the index's fields name the class they are in as their container.
	aiClassOf.Init();
	aiClassOf.Resize(mpcIndex->NumSymbols());
	aiClassOf.SetArrayValues(-1);
	aiClasses.Init();
	aasFields.Init();
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcSymbol = mpcIndex->GetSymbol(i);
		psLocation = pcSymbol->GetDefinition();
		if (IsCPPClassKind(pcSymbol->meKind) && psLocation && (strchr(pcSymbol->mszKey.Text(), '<') == NULL) &&
			IsOwnFile(pcWorkspace, psLocation->uiFile))
		{
			aiClassOf.SetValue(i, (int)aiClasses.NumElements());
			aiClasses.Add((int)i);
			aasFields.Add()->Init();
		}
	}
	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcSymbol = mpcIndex->GetSymbol(i);
		if (pcSymbol->meKind != CPPSK_Field)
		{
			continue;
		}
		psLocation = pcSymbol->GetDefinition() ? pcSymbol->GetDefinition() : pcSymbol->GetDeclaration();
		iClass = (psLocation && (psLocation->iContainer >= 0)) ? aiClassOf.GetValue(psLocation->iContainer) : -1;
		szText = (iClass >= 0) ? GetText(psLocation->uiFile) : NULL;
		if (szText)
		{
			psField = aasFields.Get(iClass)->Add();
			psField->Init();
			psField->szName.Init(GetClassQueryName(pcSymbol->mszKey.Text()));
			ReadFieldType(szText, psLocation, &psField->szType);
		}
	}

	uiFirst = pasDest->NumElements();
	for (i = 0; i < aiClasses.NumElements(); i++)
	{
		pcClass = mpcIndex->GetSymbol(aiClasses.GetValue(i));
		psLocation = pcClass->GetDefinition();
		szText = GetText(psLocation->uiFile);
		pasFields = aasFields.Get(i);
		szName = GetClassQueryName(pcClass->mszKey.Text());
		szComment.Init();
		if (szText)
		{
			ReadComment(szText, psLocation->iLine, &szComment);
		}
		szWhy.Init();
		if (MatchWords(szName, szComment.Text(), pasFields, &szWhy) && MatchShapes(szName, pasFields, &szWhy))
		{
			psMatch = pasDest->Add();
			psMatch->Init();
			psMatch->szKey.Init(pcClass->mszKey.Text());
			psMatch->szFile.Init(mpcIndex->GetFileName(psLocation->uiFile));
			psMatch->iLine = psLocation->iLine;
			psMatch->szComment.Init(szComment.Text());
			psMatch->szWhy.Init(szWhy.Text());
		}
		szWhy.Kill();
		szComment.Kill();
	}

	for (i = 0; i < aasFields.NumElements(); i++)
	{
		pasFields = aasFields.Get(i);
		for (j = 0; j < pasFields->NumElements(); j++)
		{
			pasFields->Get(j)->Kill();
		}
		pasFields->Kill();
	}
	aasFields.Kill();
	aiClasses.Kill();
	aiClassOf.Kill();

	pasDest->QuickSort(&CompareClassQueryMatches);
	return pasDest->NumElements() - uiFirst;
}


//////////////////////////////////////////////////////////////////////////
//																		//
//																		//
//////////////////////////////////////////////////////////////////////////
void CClassQuery::KillMatches(CArrayClassQueryMatches* pasMatches)
{
	size	i;

	for (i = 0; i < pasMatches->NumElements(); i++)
	{
		pasMatches->Get(i)->Kill();
	}
	pasMatches->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A file of the index's text, read once; NULL if it can't be read.
//
//////////////////////////////////////////////////////////////////////////
const char* CClassQuery::GetText(uint32 uiFile)
{
	CTextFile	cFile;
	int			iText;

	iText = maiTextOf.GetValue(uiFile);
	if (iText == -2)
	{
		return NULL;
	}
	if (iText == -1)
	{
		cFile.Init();
		if (cFile.Read(mpcIndex->GetFileName(uiFile)))
		{
			iText = (int)maszTexts.NumElements();
			maszTexts.Add(cFile.Text());
		}
		else
		{
			iText = -2;
		}
		cFile.Kill();
		maiTextOf.SetValue(uiFile, iText);
		if (iText == -2)
		{
			return NULL;
		}
	}
	return maszTexts.GetText(iText);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one of the workspace's solutions has a file of the index (not
// a system header's), asked once for each file.
//
//////////////////////////////////////////////////////////////////////////
bool CClassQuery::IsOwnFile(CWorkspaceIndex* pcWorkspace, uint32 uiFile)
{
	bool	bHas;
	int		iOwn;

	iOwn = maiOwnFile.GetValue(uiFile);
	if (iOwn == -1)
	{
		iOwn = (pcWorkspace->FindSolutionOfFile(mpcIndex->GetFileName(uiFile), &bHas) != NULL) ? 1 : 0;
		maiOwnFile.SetValue(uiFile, iOwn);
	}
	return iOwn == 1;
}


//////////////////////////////////////////////////////////////////////////
//
// The comment over the class whose name is on line iLine (from 0): the
// // lines directly over it, or over the template<...> line before it,
// each without its // and the blanks before it, joined by new lines.
//
//////////////////////////////////////////////////////////////////////////
void CClassQuery::ReadComment(const char* szText, int32 iLine, CChars* pszDest)
{
	size	uiLine;
	size	uiPrevious;
	size	uiStart;
	size	uiAt;
	size	uiEnd;

	uiLine = FindClassQueryLine(szText, iLine);
	if (uiLine > 0)
	{
		uiPrevious = FindSourceLineStart(szText, uiLine - 1);
		uiAt = SkipSourceBlanks(szText, uiPrevious);
		if ((strncmp(&szText[uiAt], "template", 8) == 0) && !IsAsciiNameCharacter(szText[uiAt + 8]))
		{
			uiLine = uiPrevious;
		}
	}
	uiStart = FindSourceCommentStart(szText, uiLine);
	while (uiStart < uiLine)
	{
		uiAt = SkipSourceBlanks(szText, uiStart) + 2;
		for (uiEnd = uiAt; (szText[uiEnd] != '\n') && (szText[uiEnd] != '\0'); uiEnd++)
		{
		}
		if (!pszDest->Empty())
		{
			pszDest->Append('\n');
		}
		pszDest->AppendSubString(szText, uiAt, uiEnd);
		uiStart = uiEnd + 1;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A field's type (ReadClassQueryFieldType).
//
//////////////////////////////////////////////////////////////////////////
void CClassQuery::ReadFieldType(const char* szText, SCPPIndexLocation* psLocation, CChars* pszDest)
{
	ReadClassQueryFieldType(szText, FindClassQueryLine(szText, psLocation->iLine), psLocation->iColumn, pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one of the words is in the class's name, its comment, or one of
// its fields' names or types (letters' case aside), each found word said
// in pszWhy; true if no words were given.
//
//////////////////////////////////////////////////////////////////////////
bool CClassQuery::MatchWords(const char* szName, const char* szComment, CArrayClassQueryFields* pasFields, CChars* pszWhy)
{
	SClassQueryField*	psField;
	const char*			szWord;
	size				i;
	size				j;
	bool				bFound;
	bool				bAny;

	bAny = false;
	for (i = 0; i < maszWords.NumElements(); i++)
	{
		szWord = maszWords.GetText(i);
		bFound = false;
		if (StrIStr(szName, szWord))
		{
			pszWhy->Append(pszWhy->Empty() ? "" : "; ")->Append("name \"")->Append(szWord)->Append('"');
			bFound = true;
		}
		else if (StrIStr(szComment, szWord))
		{
			pszWhy->Append(pszWhy->Empty() ? "" : "; ")->Append("comment \"")->Append(szWord)->Append('"');
			bFound = true;
		}
		for (j = 0; !bFound && (j < pasFields->NumElements()); j++)
		{
			psField = pasFields->Get(j);
			if (StrIStr(psField->szName.Text(), szWord) || StrIStr(psField->szType.Text(), szWord))
			{
				pszWhy->Append(pszWhy->Empty() ? "" : "; ")->Append("field ")->Append(psField->szName)->Append(" \"")->Append(szWord)->Append('"');
				bFound = true;
			}
		}
		bAny = bAny || bFound;
	}
	return bAny || (maszWords.NumElements() == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the class's fields have every shape asked, the first field of
// each said in pszWhy ("holds a pointer mpvData, a count miUsed").
//
//////////////////////////////////////////////////////////////////////////
bool CClassQuery::MatchShapes(const char* szName, CArrayClassQueryFields* pasFields, CChars* pszWhy)
{
	SClassQueryField*	psField;
	CChars				szHolds;
	size				uiShape;
	size				j;
	bool				bAll;
	bool				bHas;

	if (muiShapes == 0)
	{
		return true;
	}
	szHolds.Init();
	bAll = true;
	for (uiShape = 0; bAll && (gaszClassQueryShapes[uiShape] != NULL); uiShape++)
	{
		if ((muiShapes & (1u << uiShape)) == 0)
		{
			continue;
		}
		bHas = false;
		for (j = 0; !bHas && (j < pasFields->NumElements()); j++)
		{
			psField = pasFields->Get(j);
			if ((1u << uiShape) == CLASS_QUERY_POINTER)
			{
				bHas = IsClassQueryPointerType(psField->szType.Text());
			}
			else if ((1u << uiShape) == CLASS_QUERY_COUNT)
			{
				bHas = IsClassQueryIntegerType(psField->szType.Text()) && !IsClassQueryPointerType(psField->szType.Text());
			}
			else
			{
				bHas = IsClassQueryPointerType(psField->szType.Text()) && ContainsWholeWord(psField->szType.Text(), szName);
			}
			if (bHas)
			{
				szHolds.Append(szHolds.Empty() ? "holds a " : ", a ")->Append(gaszClassQueryShapes[uiShape])->Append(' ')->Append(psField->szName);
			}
		}
		bAll = bHas;
	}
	if (bAll)
	{
		pszWhy->Append(pszWhy->Empty() ? "" : "; ")->Append(szHolds);
	}
	szHolds.Kill();
	return bAll;
}


//////////////////////////////////////////////////////////////////////////
//
// A field's type: what its declaration has before its first name (at
// iColumn of the line starting at uiLine), from the start of its line
// ("CChars", "SNode*", "static int"), its blanks made single spaces.  For
// the second of "int x, y;" it is "int".
//
//////////////////////////////////////////////////////////////////////////
void ReadClassQueryFieldType(const char* szText, size uiLine, int32 iColumn, CChars* pszDest)
{
	size	uiAt;
	size	uiEnd;
	size	i;
	bool	bBlank;

	uiAt = SkipSourceBlanks(szText, uiLine);
	uiEnd = uiLine + (size)iColumn;
	for (i = uiAt; i < uiEnd; i++)
	{
		if ((szText[i] == ',') || (szText[i] == '\n') || (szText[i] == '\0'))
		{
			//The first declarator's name goes, and what is after it.
			uiEnd = i;
			while ((uiEnd > uiAt) && ((szText[uiEnd - 1] == ' ') || (szText[uiEnd - 1] == '\t')))
			{
				uiEnd--;
			}
			while ((uiEnd > uiAt) && IsAsciiNameCharacter(szText[uiEnd - 1]))
			{
				uiEnd--;
			}
			break;
		}
	}
	bBlank = false;
	for (i = uiAt; i < uiEnd; i++)
	{
		if ((szText[i] == ' ') || (szText[i] == '\t'))
		{
			bBlank = true;
		}
		else
		{
			if (bBlank && !pszDest->Empty())
			{
				pszDest->Append(' ');
			}
			bBlank = false;
			pszDest->Append(szText[i]);
		}
	}
}
