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
#include "BaseLib/ArrayInt.h"
#include "CppCompilerLib/CPPIndex.h"
#include "Analysis.h"
#include "ShadowedName.h"


//The tokens that may follow a declared name.
static const char* gaszShadowedNameAfter[] = { ";", "=", "[", ",", "(", "{", ":", ")", NULL };

//The words a declaration's type may start with or have between its names.
static const char* gaszShadowedNameQualifiers[] = { "const", "volatile", "static", "struct", "class", "enum", "typename", "register", "constexpr", NULL };

//The keywords a declaration's type may end with.
static const char* gaszShadowedNameTypes[] = { "int", "char", "unsigned", "signed", "short", "long", "float", "double", "bool", "auto", "void", NULL };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CShadowedName::GetName(void)
{
	return "ShadowedName";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CShadowedName::GetFinds(void)
{
	return "A local declared again inside the scope of another of its name, or named as one of its function's "
		"parameters (GCC's `-Wshadow`).  Two loops' `#!text i` in sibling scopes aren't.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CShadowedName::GetDo(void)
{
	return "Rename one.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CShadowedName::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// The bodies, with the functions by their names and their parameters'
// names.
//
//////////////////////////////////////////////////////////////////////////
void CShadowedName::Inspect(CAnalysis* pcAnalysis)
{
	mpcAnalysis = pcAnalysis;
	mcFunctions.Init();
	mcParameters.Init();
	CAnalysis::FindBodyFunctions(pcAnalysis->GetIndex(), &mcFunctions);
	FindParameters();
	CBodyPattern::Inspect(pcAnalysis);
	mcParameters.Kill();
	mcFunctions.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each function's parameters' names, from the index's parameters (a
// declaration's and a definition's both).
//
//////////////////////////////////////////////////////////////////////////
void CShadowedName::FindParameters(void)
{
	CCPPIndex*			pcIndex;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psDeclaration;
	CChars				szKey;
	size				i;

	pcIndex = mpcAnalysis->GetIndex();
	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		psDeclaration = CAnalysis::GetDefinitionParameter(pcIndex, i, &pcSymbol);
		if (!psDeclaration)
		{
			continue;
		}
		szKey.Init();
		szKey.Append(psDeclaration->iContainer);
		szKey.Append(':');
		szKey.Append(CAnalysis::GetLocalName(pcSymbol));
		mcParameters.FindOrAddIndex(szKey.Text());
		szKey.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each declaration of a local inside the scope of an earlier one of its
// name, or of the function's parameter.
//
//////////////////////////////////////////////////////////////////////////
void CShadowedName::InspectBody(void)
{
	CArrayInt	aiDeclarations;
	CArrayInt	aiEnds;
	int32		i;
	size		j;
	int32		iEarlier;
	CChars		szMessage;

	aiDeclarations.Init();
	aiEnds.Init();
	for (i = 1; i < miTokens; i++)
	{
		if (!IsLocal(i) || !IsDeclaration(i))
		{
			continue;
		}
		for (j = 0; j < aiDeclarations.NumElements(); j++)
		{
			iEarlier = aiDeclarations.GetValue(j);
			if ((StringCompare(Text(iEarlier), Text(i)) == 0) && (i <= aiEnds.GetValue(j)))
			{
				break;
			}
		}
		if (j < aiDeclarations.NumElements())
		{
			szMessage.Init(Text(i));
			szMessage.Append(" is declared again inside the scope of the ");
			szMessage.Append(Text(i));
			szMessage.Append(" above it, which it hides.  Rename one.");
			Report(i, szMessage.Text());
			szMessage.Kill();
		}
		else if (IsParameter(i))
		{
			szMessage.Init(Text(i));
			szMessage.Append(" is declared with the name of a parameter of its function, which it hides.  Rename it.");
			Report(i, szMessage.Text());
			szMessage.Kill();
		}
		aiDeclarations.Add(i);
		aiEnds.Add(FindScopeEnd(i));
	}
	aiEnds.Kill();
	aiDeclarations.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the local at iToken is declared there: a type's last token
// before it (* and & passed over), or a comma after an earlier name the
// same statement declares, and a declared name's follower after it.
//
//////////////////////////////////////////////////////////////////////////
bool CShadowedName::IsDeclaration(int32 iToken)
{
	int32	i;
	int32	iDepth;

	if (!IsStringInList(Text(iToken + 1), gaszShadowedNameAfter))
	{
		return false;
	}
	i = iToken - 1;
	while (Is(i, "*") || Is(i, "&") || Is(i, "&&") || Is(i, "const") || Is(i, "volatile"))
	{
		i--;
	}
	if (IsTypeEnd(i))
	{
		return IsTypeStart(FindTypeStart(i));
	}
	if (!Is(i, ","))
	{
		return false;
	}

	//int i, j;: the statement's first name declared.
	iDepth = 0;
	for (i = i - 1; i > 0; i--)
	{
		if (Is(i, ")") || Is(i, "]") || Is(i, "}"))
		{
			iDepth++;
		}
		else if (Is(i, "(") || Is(i, "[") || Is(i, "{"))
		{
			if (iDepth == 0)
			{
				break;
			}
			iDepth--;
		}
		else if (Is(i, ";") && (iDepth == 0))
		{
			break;
		}
	}
	if (Is(i, "(") && !Is(i - 1, "for"))
	{
		return false;
	}
	for (i = i + 1; i < iToken; i++)
	{
		if (IsLocal(i))
		{
			return (i != iToken) && IsTypeEnd(i - 1) && IsTypeStart(FindTypeStart(i - 1));
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a type can end at the token: a name that isn't a local, a type's
// keyword, or a template's >.
//
//////////////////////////////////////////////////////////////////////////
bool CShadowedName::IsTypeEnd(int32 iToken)
{
	return (IsName(iToken) && !IsLocal(iToken)) || IsStringInList(Text(iToken), gaszShadowedNameTypes) || (Is(iToken, ">") && (GetRank(iToken) == 0));
}


//////////////////////////////////////////////////////////////////////////
//
// The first token of the type ending at iLast: back over names, type
// keywords, ::, and a template's <...>.
//
//////////////////////////////////////////////////////////////////////////
int32 CShadowedName::FindTypeStart(int32 iLast)
{
	int32	i;
	int32	iDepth;

	i = iLast;
	for (;;)
	{
		if (Is(i, ">"))
		{
			iDepth = 0;
			for (; i > 0; i--)
			{
				if (Is(i, ">"))
				{
					iDepth++;
				}
				else if (Is(i, ">>"))
				{
					iDepth += 2;
				}
				else if (Is(i, "<"))
				{
					iDepth--;
					if (iDepth == 0)
					{
						break;
					}
				}
			}
			i--;
		}
		if (!((IsName(i) && !IsLocal(i)) || IsStringInList(Text(i), gaszShadowedNameTypes) || IsStringInList(Text(i), gaszShadowedNameQualifiers)))
		{
			return i + 1;
		}
		if (Is(i - 1, "::"))
		{
			i -= 2;
		}
		else if (IsStringInList(Text(i - 1), gaszShadowedNameQualifiers) || IsStringInList(Text(i - 1), gaszShadowedNameTypes))
		{
			i--;
		}
		else
		{
			return i;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a declaration's type may start at the token: a statement's
// start, or the first of a for's, a catch's or a lambda's parameters.
//
//////////////////////////////////////////////////////////////////////////
bool CShadowedName::IsTypeStart(int32 iToken)
{
	if (Is(iToken - 1, "("))
	{
		return Is(iToken - 2, "for") || Is(iToken - 2, "catch") || Is(iToken - 2, "]");
	}
	return IsStatementStart(iToken);
}


//////////////////////////////////////////////////////////////////////////
//
// The last token of the scope a declaration at iToken is in: its block's
// }, or the statement a for's, an if's, a while's, a switch's or a catch's
// parentheses start.
//
//////////////////////////////////////////////////////////////////////////
int32 CShadowedName::FindScopeEnd(int32 iToken)
{
	int32	i;
	int32	iDepth;
	int32	iClose;

	iDepth = 0;
	for (i = iToken - 1; i >= 0; i--)
	{
		if (Is(i, ")") || Is(i, "]") || Is(i, "}"))
		{
			iDepth++;
		}
		else if (Is(i, "(") || Is(i, "[") || Is(i, "{"))
		{
			if (iDepth == 0)
			{
				break;
			}
			iDepth--;
		}
	}
	if (i < 0)
	{
		return miTokens - 1;
	}
	if (Is(i, "{"))
	{
		return FindClose(i);
	}
	if (Is(i, "(") && (Is(i - 1, "for") || Is(i - 1, "if") || Is(i - 1, "while") || Is(i - 1, "switch")))
	{
		return FindStatementEnd(i - 1);
	}
	iClose = FindClose(i);
	if (Is(i, "(") && (iClose > 0) && (Is(i - 1, "catch") || Is(i - 1, "]") || Is(i - 1, ">")) && Is(iClose + 1, "{"))
	{
		return FindClose(iClose + 1);
	}
	return iClose;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the local at iToken is named as a parameter: no declaration of
// its name comes before it in the body, and its function has a parameter
// of the name.
//
//////////////////////////////////////////////////////////////////////////
bool CShadowedName::IsParameter(int32 iToken)
{
	int32	iFunction;
	int32	i;
	CChars	szKey;
	bool	bParameter;

	iFunction = CAnalysis::GetInt(&mcFunctions, mpsBody->szName.Text(), -1);
	if (iFunction < 0)
	{
		return false;
	}
	for (i = 1; i < iToken; i++)
	{
		if (IsLocal(i) && (StringCompare(Text(i), Text(iToken)) == 0))
		{
			break;
		}
	}
	if ((i == iToken) || IsDeclaration(i))
	{
		return false;
	}
	szKey.Init();
	szKey.Append(iFunction);
	szKey.Append(':');
	szKey.Append(Text(iToken));
	bParameter = mcParameters.HasKey(szKey.Text());
	szKey.Kill();
	return bParameter;
}

