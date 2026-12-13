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
#include "BaseLib/FileUtil.h"
#include "BaseLib/Chars.h"
#include "BaseLib/StringHelper.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "Analysis.h"
#include "SourceLines.h"
#include "StaleCommentName.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsCommentNameStart(char c)
{
	return ((c >= 'a') && (c <= 'z')) || ((c >= 'A') && (c <= 'Z')) || (c == '_');
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsCommentNameChar(char c)
{
	return IsCommentNameStart(c) || ((c >= '0') && (c <= '9'));
}


//////////////////////////////////////////////////////////////////////////
//
// CFoo, SBar, EKind: the house's class, struct and enum names.
//
//////////////////////////////////////////////////////////////////////////
static bool IsClassShaped(const char* szName, size uiLength)
{
	return (uiLength >= 4) && ((szName[0] == 'C') || (szName[0] == 'S') || (szName[0] == 'E')) && (szName[1] >= 'A') && (szName[1] <= 'Z') && (szName[2] >= 'a') && (szName[2] <= 'z');
}


//////////////////////////////////////////////////////////////////////////
//
// A name no English word is: a capital after its first letter with a
// small letter somewhere (FindOverrides, mcNames), four letters or more.
//
//////////////////////////////////////////////////////////////////////////
static bool IsCamelCase(const char* szName, size uiLength)
{
	size	i;
	bool	bInnerCapital;
	bool	bSmall;

	if (uiLength < 4)
	{
		return false;
	}
	bInnerCapital = false;
	bSmall = false;
	for (i = 0; i < uiLength; i++)
	{
		if ((szName[i] >= 'a') && (szName[i] <= 'z'))
		{
			bSmall = true;
		}
		else if ((i > 0) && (szName[i] >= 'A') && (szName[i] <= 'Z'))
		{
			bInnerCapital = true;
		}
	}
	return bInnerCapital && bSmall;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CStaleCommentName::GetName(void)
{
	return "StaleCommentName";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CStaleCommentName::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Every analysed file's comments against the index's names.
//
//////////////////////////////////////////////////////////////////////////
void CStaleCommentName::Inspect(CAnalysis* pcAnalysis)
{
	size		i;
	const char*	szFileName;

	mpcAnalysis = pcAnalysis;
	mpcIndex = pcAnalysis->GetIndex();
	mcNames.Init();
	mcMembers.Init();
	mcScopes.Init();
	mcPrefixes.Init();
	FindNames();
	for (i = 0; i < mpcIndex->NumFiles(); i++)
	{
		szFileName = mpcIndex->GetFileName(i);
		if (pcAnalysis->IsAnalysed(szFileName))
		{
			InspectFile(szFileName);
		}
	}
	mcPrefixes.Kill();
	mcScopes.Kill();
	mcMembers.Kill();
	mcNames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each symbol's name without its scope, its template arguments or its
// parameters; a macro's without its #.
//
//////////////////////////////////////////////////////////////////////////
void CStaleCommentName::FindNames(void)
{
	CCPPIndexSymbol*	pcSymbol;
	const char*			szKey;
	CChars				szName;
	size				i;
	size				ui;
	size				uiStart;
	size				uiEnd;
	size				uiScope;
	size				uiScopeEnd;
	int					iDepth;

	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcSymbol = mpcIndex->GetSymbol(i);
		szKey = pcSymbol->mszKey.Text();
		if ((szKey[0] == '@') || (pcSymbol->meKind == CPPSK_Parameter) || (pcSymbol->meKind == CPPSK_Label))
		{
			continue;
		}
		if (szKey[0] == '#')
		{
			szKey++;
		}

		//The key to its parameters' (, then from its last :: to its template arguments' <.
		iDepth = 0;
		uiStart = 0;
		for (ui = 0; szKey[ui] != '\0'; ui++)
		{
			if (szKey[ui] == '<')
			{
				iDepth++;
			}
			else if (szKey[ui] == '>')
			{
				iDepth--;
			}
			else if ((iDepth == 0) && (szKey[ui] == ':') && (szKey[ui + 1] == ':'))
			{
				uiStart = ui + 2;
				ui++;
			}
			else if ((iDepth == 0) && (szKey[ui] == '('))
			{
				break;
			}
		}
		uiEnd = uiStart;
		while ((uiEnd < ui) && (szKey[uiEnd] != '<'))
		{
			uiEnd++;
		}
		if (uiEnd > uiStart)
		{
			szName.Init();
			szName.AppendSubString(szKey, uiStart, uiEnd);
			mcNames.Put(szName.Text(), 1);
			if (IsCPPClassKind(pcSymbol->meKind) || (pcSymbol->meKind == CPPSK_Enum) || (pcSymbol->meKind == CPPSK_Namespace))
			{
				mcScopes.Put(szName.Text(), (int)i + 1);
			}
			if ((IsCPPClassKind(pcSymbol->meKind) || (pcSymbol->meKind == CPPSK_Enum)) && (uiEnd - uiStart > STALE_COMMENT_NAME_PREFIX))
			{
				szName.SetLength(STALE_COMMENT_NAME_PREFIX);
				mcPrefixes.Put(szName.Text(), mcPrefixes.Get(szName.Text(), 0) + 1);
			}
			szName.Kill();
			if (uiStart >= 2)
			{
				//The scope's own name, from its last :: or the key's start, to its template arguments.
				uiScope = uiStart - 2;
				iDepth = 0;
				while (uiScope > 0)
				{
					if (szKey[uiScope - 1] == '>')
					{
						iDepth++;
					}
					else if (szKey[uiScope - 1] == '<')
					{
						iDepth--;
					}
					else if ((iDepth == 0) && (szKey[uiScope - 1] == ':'))
					{
						break;
					}
					uiScope--;
				}
				uiScopeEnd = uiScope;
				while ((uiScopeEnd < uiStart - 2) && (szKey[uiScopeEnd] != '<'))
				{
					uiScopeEnd++;
				}
				szName.Init();
				szName.AppendSubString(szKey, uiScope, uiScopeEnd);
				szName.Append("::");
				szName.AppendSubString(szKey, uiStart, uiEnd);
				mcMembers.Put(szName.Text(), 1);
				szName.Kill();
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The file's comments, // to the line's end and /* to */, each read for
// names; strings and characters in the code skipped.
//
//////////////////////////////////////////////////////////////////////////
void CStaleCommentName::InspectFile(const char* szFileName)
{
	CArrayChars		aszLines;
	CMapStringInt	cReported;
	const char*		sz;
	const char*		szEnd;
	size			uiLine;
	size			i;
	size			uiStart;
	bool			bBlock;
	char			cQuote;

	aszLines.Init();
	if (!CSourceLines::Read(szFileName, &aszLines))
	{
		aszLines.Kill();
		return;
	}
	cReported.Init();
	bBlock = false;
	for (uiLine = 0; uiLine < aszLines.NumElements(); uiLine++)
	{
		sz = aszLines.GetText(uiLine);
		i = 0;
		while (sz[i] != '\0')
		{
			if (bBlock)
			{
				szEnd = strstr(&sz[i], "*/");
				uiStart = i;
				if (szEnd == NULL)
				{
					i = strlen(sz);
				}
				else
				{
					i = (size)(szEnd - sz);
					bBlock = false;
				}
				InspectComment(szFileName, (int32)uiLine, (int32)uiStart, &sz[uiStart], i - uiStart, &cReported);
				if (!bBlock)
				{
					i += 2;
				}
				continue;
			}
			if ((sz[i] == '"') || (sz[i] == '\''))
			{
				cQuote = sz[i];
				i++;
				while ((sz[i] != '\0') && (sz[i] != cQuote))
				{
					if ((sz[i] == '\\') && (sz[i + 1] != '\0'))
					{
						i++;
					}
					i++;
				}
				if (sz[i] != '\0')
				{
					i++;
				}
				continue;
			}
			if ((sz[i] == '/') && (sz[i + 1] == '/'))
			{
				InspectComment(szFileName, (int32)uiLine, (int32)(i + 2), &sz[i + 2], strlen(&sz[i + 2]), &cReported);
				break;
			}
			if ((sz[i] == '/') && (sz[i + 1] == '*'))
			{
				bBlock = true;
				i += 2;
				continue;
			}
			i++;
		}
	}
	cReported.Kill();
	aszLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The names in one comment shaped as code (A::B, CamelCase(, CFoo), each
// one the index doesn't have reported once a file.  Not a file's name
// (CFoo.cpp) nor one in a path or a dotted name.
//
//////////////////////////////////////////////////////////////////////////
void CStaleCommentName::InspectComment(const char* szFileName, int32 iLine, int32 iColumn, const char* szComment, size uiLength, CMapStringInt* pcReported)
{
	size		i;
	size		uiWord;
	size		uiWordEnd;
	size		uiLast;
	size		uiLastEnd;
	size		uiScopeStart;
	size		uiScopeEnd;
	bool		bQualified;
	bool		bCheck;
	CChars		szName;
	CChars		szMessage;
	char		cBefore;
	const char*	pcQuote;

	i = 0;
	while (i < uiLength)
	{
		if (szComment[i] == '"')
		{
			//A quoted example, "CShape::Draw (Shape.cpp:12)", to its closing quote.
			pcQuote = (const char*)memchr(&szComment[i + 1], '"', uiLength - i - 1);
			i = (pcQuote != NULL) ? (size)(pcQuote - szComment) + 1 : i + 1;
			continue;
		}
		if (!IsCommentNameStart(szComment[i]) || ((i > 0) && IsCommentNameChar(szComment[i - 1])))
		{
			i++;
			continue;
		}
		cBefore = (i > 0) ? szComment[i - 1] : ' ';
		uiWord = i;
		while ((i < uiLength) && IsCommentNameChar(szComment[i]))
		{
			i++;
		}
		uiWordEnd = i;

		//A chain, A::B::C: its last name is checked.
		bQualified = false;
		uiLast = uiWord;
		uiLastEnd = uiWordEnd;
		uiScopeStart = uiWord;
		uiScopeEnd = uiWordEnd;
		while ((i + 2 < uiLength) && (szComment[i] == ':') && (szComment[i + 1] == ':') && IsCommentNameStart(szComment[i + 2]))
		{
			bQualified = true;
			uiScopeStart = uiLast;
			uiScopeEnd = uiLastEnd;
			i += 2;
			uiLast = i;
			while ((i < uiLength) && IsCommentNameChar(szComment[i]))
			{
				i++;
			}
			uiLastEnd = i;
		}

		if ((cBefore == '.') || IsPathSeparator(cBefore) || (cBefore == '#') || (cBefore == '-') || ((i < uiLength) && (szComment[i] == '.') && (i + 1 < uiLength) && IsCommentNameStart(szComment[i + 1])))
		{
			continue;
		}
		if (bQualified)
		{
			//The last two names of the chain: a scope the index has, without that member.
			bCheck = IsStaleMember(&szComment[uiScopeStart], uiScopeEnd - uiScopeStart, &szComment[uiLast], uiLastEnd - uiLast);
		}
		else if ((i < uiLength) && (szComment[i] == '('))
		{
			bCheck = false;
		}
		else
		{
			//CFoos, the plural of a CFoo the index has, isn't stale, nor CFoo_Bar, an assembler's name or half of one a
			//macro pastes: the house's classes have no _.
			bCheck = IsClassShaped(&szComment[uiWord], uiWordEnd - uiWord) && IsCamelCase(&szComment[uiWord], uiWordEnd - uiWord) && IsProjectShaped(&szComment[uiWord], uiWordEnd - uiWord) && !IsKnown(&mcNames, &szComment[uiWord], uiWordEnd - uiWord);
			bCheck = bCheck && (memchr(&szComment[uiWord], '_', uiWordEnd - uiWord) == NULL);
			bCheck = bCheck && !((szComment[uiWordEnd - 1] == 's') && IsKnown(&mcNames, &szComment[uiWord], uiWordEnd - uiWord - 1));
		}
		if (!bCheck)
		{
			continue;
		}

		szName.Init();
		szName.AppendSubString(szComment, uiWord, i);
		if (pcReported->Get(szName.Text(), 0) == 0)
		{
			pcReported->Put(szName.Text(), 1);
			szMessage.Init("The comment names ");
			szMessage.Append(szName);
			szMessage.Append(", which nothing in the solution is called: renamed or deleted?  Name what it is now.");
			mpcAnalysis->AddFinding(this, szFileName, iLine, iColumn + (int32)uiWord, szMessage.Text());
			szMessage.Kill();
		}
		szName.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CStaleCommentName::IsKnown(CMapStringInt* pcMap, const char* szName, size uiLength)
{
	CChars	sz;
	bool	bKnown;

	sz.Init();
	sz.Append(szName, uiLength);
	bKnown = pcMap->Get(sz.Text(), 0) != 0;
	sz.Kill();
	return bKnown;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether Scope::Member names a class, struct, enum or namespace the
// index has (not std's, whose headers it reads only in part) without
// that member, its own or a base's.
//
//////////////////////////////////////////////////////////////////////////
bool CStaleCommentName::IsStaleMember(const char* szScope, size uiScopeLength, const char* szMember, size uiMemberLength)
{
	CChars	sz;
	int		iScope;

	if ((uiScopeLength == 3) && (memcmp(szScope, "std", 3) == 0))
	{
		return false;
	}
	sz.Init();
	sz.Append(szScope, uiScopeLength);
	iScope = mcScopes.Get(sz.Text(), 0) - 1;
	sz.Kill();
	if (iScope < 0)
	{
		return false;
	}
	return !HasMember(iScope, szMember, uiMemberLength, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the scope or one of its bases has a member of the name.
//
//////////////////////////////////////////////////////////////////////////
bool CStaleCommentName::HasMember(int iScope, const char* szMember, size uiMemberLength, int iDepth)
{
	CCPPIndexSymbol*	pcScope;
	const char*			szKey;
	CChars				sz;
	size				uiStart;
	size				uiEnd;
	size				ui;
	int					iDepthArguments;
	bool				bHas;
	size				i;

	pcScope = mpcIndex->GetSymbol(iScope);
	szKey = pcScope->mszKey.Text();

	//The scope's own name, from its last :: outside template arguments, to them.
	uiStart = 0;
	iDepthArguments = 0;
	for (ui = 0; szKey[ui] != '\0'; ui++)
	{
		if (szKey[ui] == '<')
		{
			iDepthArguments++;
		}
		else if (szKey[ui] == '>')
		{
			iDepthArguments--;
		}
		else if ((iDepthArguments == 0) && (szKey[ui] == ':') && (szKey[ui + 1] == ':'))
		{
			uiStart = ui + 2;
			ui++;
		}
	}
	uiEnd = uiStart;
	while ((szKey[uiEnd] != '\0') && (szKey[uiEnd] != '<'))
	{
		uiEnd++;
	}
	sz.Init();
	sz.AppendSubString(szKey, uiStart, uiEnd);
	sz.Append("::");
	sz.Append(szMember, uiMemberLength);
	bHas = mcMembers.Get(sz.Text(), 0) != 0;
	sz.Kill();
	if (bHas || (iDepth >= 16))
	{
		return bHas;
	}
	for (i = 0; i < pcScope->maiBases.NumElements(); i++)
	{
		if (HasMember(pcScope->maiBases.GetValue(i), szMember, uiMemberLength, iDepth + 1))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the name starts as STALE_COMMENT_NAME_FAMILY or more of the
// index's classes, structs and enums do: a project's name, not an
// example's.
//
//////////////////////////////////////////////////////////////////////////
bool CStaleCommentName::IsProjectShaped(const char* szName, size uiLength)
{
	CChars	sz;
	bool	bProject;

	if (uiLength <= STALE_COMMENT_NAME_PREFIX)
	{
		return false;
	}
	sz.Init();
	sz.Append(szName, STALE_COMMENT_NAME_PREFIX);
	bProject = mcPrefixes.Get(sz.Text(), 0) >= STALE_COMMENT_NAME_FAMILY;
	sz.Kill();
	return bProject;
}
