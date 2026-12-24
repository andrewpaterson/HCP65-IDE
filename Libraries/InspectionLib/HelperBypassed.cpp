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
#include "CppCompilerLib/CPPSymbol.h"
#include "CppCompilerLib/CPPIndex.h"
#include "Analysis.h"
#include "ProjectLayers.h"
#include "HelperBypassed.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsHelperName(const char* szText)
{
	static const char*	aszKeywords[] = { "return", "case", "else", "do", "throw", "new", "delete", "sizeof", "true", "false", "this", "const",
											  "int", "char", "unsigned", "signed", "short", "long", "float", "double", "bool", "void", "auto",
											  "static_cast", "reinterpret_cast", "const_cast", "dynamic_cast", NULL };
	char				c;

	c = szText[0];
	if (!IsAsciiNameStart(c))
	{
		return false;
	}
	return !IsStringInList(szText, aszKeywords);
}


//////////////////////////////////////////////////////////////////////////
//
// Where the last "::" before iEnd (a length) is in szText, -1 if none.
//
//////////////////////////////////////////////////////////////////////////
static int32 FindLastHelperScope(const char* szText, int32 iEnd)
{
	int32	i;

	for (i = iEnd - 2; i >= 0; i--)
	{
		if ((szText[i] == ':') && (szText[i + 1] == ':'))
		{
			return i;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHelperBypassed::Init(void)
{
	mpcAnalysis = NULL;
	mpcIndex = NULL;
	mpcBodies = NULL;
	mpcLayers = NULL;
	masHelpers.Init();
	mcMembers.Init();
	mcClasses.Init();
	mcDefinitions.Init();
	maiCounts.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHelperBypassed::Kill(void)
{
	size	i;

	maiCounts.Kill();
	mcDefinitions.Kill();
	mcClasses.Kill();
	mcMembers.Kill();
	for (i = 0; i < masHelpers.NumElements(); i++)
	{
		masHelpers.Get(i)->maiParts.Kill();
	}
	masHelpers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CHelperBypassed::GetName(void)
{
	return "HelperBypassed";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CHelperBypassed::GetFinds(void)
{
	return "An expression written out that a short function already returns: a function whose body is `return "
		"expression;`, its parameters filled by any operand.  Its class's members count only in that class, one "
		"derived from it, or after an object of it.  A static function another file writes out is to be moved; "
		"two such functions returning the same are duplicates.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CHelperBypassed::GetDo(void)
{
	return "Call the function the finding names (for the object it names); move a static one where both can call "
		"it; keep one of two duplicates.";
}


//////////////////////////////////////////////////////////////////////////
//
// 70% of a sample were real before S6's changes; Review until measured
// again (Docs/ide/design/analysis.md).
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CHelperBypassed::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHelperBypassed::Inspect(CAnalysis* pcAnalysis)
{
	mpcAnalysis = pcAnalysis;
	mpcIndex = pcAnalysis->GetIndex();
	mpcBodies = mpcIndex->GetBodies();
	mpcLayers = pcAnalysis->GetProjectLayers();
	IndexSymbols();
	FindHelpers();
	FindDuplicates();
	Search();
}


//////////////////////////////////////////////////////////////////////////
//
// The classes' members, the classes by name, the functions' definitions
// by place, and how many tokens of each text the bodies have.
//
//////////////////////////////////////////////////////////////////////////
void CHelperBypassed::IndexSymbols(void)
{
	size				i;
	size				j;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	CChars				szKey;
	int32				iBracket;
	int32				iScope;
	const char*			szName;
	char				szPlace[64];
	SCPPIndexBody*		psBody;
	int32				iText;

	for (i = 0; i < mpcIndex->NumSymbols(); i++)
	{
		pcSymbol = mpcIndex->GetSymbol(i);
		if ((pcSymbol->meKind == CPPSK_Field) || IsCPPFunctionKind(pcSymbol->meKind))
		{
			szKey.Init(pcSymbol->mszKey.Text());
			for (iBracket = 0; (szKey.Text()[iBracket] != '\0') && (szKey.Text()[iBracket] != '('); iBracket++)
			{
			}
			szKey.SetLength((size)iBracket);
			if ((FindLastHelperScope(szKey.Text(), iBracket) >= 0) && (mcMembers.Get(szKey.Text(), -1) < 0))
			{
				mcMembers.Put(szKey.Text(), (int32)i);
			}
			szKey.Kill();
		}
		if (IsCPPClassKind(pcSymbol->meKind))
		{
			iScope = FindLastHelperScope(pcSymbol->mszKey.Text(), (int32)pcSymbol->mszKey.Length());
			szName = (iScope >= 0) ? pcSymbol->mszKey.Text() + iScope + 2 : pcSymbol->mszKey.Text();
			if (mcClasses.Get(szName, -2) == -2)
			{
				mcClasses.Put(szName, (int32)i);
			}
			else if (mcClasses.Get(szName, -2) != (int32)i)
			{
				mcClasses.Put(szName, -1);
			}
		}
		if (IsCPPFunctionKind(pcSymbol->meKind))
		{
			for (j = 0; j < pcSymbol->NumLocations(); j++)
			{
				psLocation = pcSymbol->GetLocation(j);
				if (psLocation->uiRole == CPPIR_Definition)
				{
					IntToString(szPlace, 32, (int32)psLocation->uiFile);
					StrCatSafe(szPlace, ":", 64);
					IntToString(szPlace + StrLen(szPlace), 32, psLocation->iLine);
					mcDefinitions.Put(szPlace, (int32)i);
				}
			}
		}
	}

	maiCounts.Resize(mpcBodies->NumTexts());
	maiCounts.SetArrayValues(0);
	for (i = 0; i < mpcBodies->NumBodies(); i++)
	{
		psBody = mpcBodies->GetBody(i);
		for (j = 0; j < psBody->maiTokens.NumElements(); j++)
		{
			iText = psBody->maiTokens.GetValue(j) >> CPP_BODY_TOKEN_KIND_BITS;
			maiCounts.SetValue((size)iText, maiCounts.GetValue((size)iText) + 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHelperBypassed::FindHelpers(void)
{
	size		i;
	SHelper		sHelper;

	for (i = 0; i < mpcBodies->NumBodies(); i++)
	{
		sHelper.maiParts.Init();
		if (MakeHelper((int32)i, &sHelper))
		{
			masHelpers.Add(&sHelper);
		}
		else
		{
			sHelper.maiParts.Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A body "{ return expression; }" whose expression has an operator, a
// parameter or a member (not a constant: a macro's expansion), and names
// something (three or more parts that aren't parameters or brackets, one
// of them a name that isn't a type, a member, or a string or character),
// and isn't a chain of compares with values (RepeatedValueSet's).  A
// static one of only parameters and literals ("c >= '0' && c <= '9'") is
// too small to move for another file: its first sample's readers judged
// all seven such places right as they were.
//
//////////////////////////////////////////////////////////////////////////
bool CHelperBypassed::MakeHelper(int32 iBody, SHelper* psHelper)
{
	static const char*	aszOperators[] = { "==", "!=", "<", ">", "<=", ">=", "&&", "||", "!", "+", "-", "*", "/", "%", "&", "|", "^", "<<", ">>", "?", "~", NULL };
	static const char*	aszBrackets[] = { "(", ")", ",", NULL };
	SCPPIndexBody*		psBody;
	int32				iTokens;
	int32				i;
	int32				iToken;
	int32				iKind;
	const char*			szText;
	int32				iFixed;
	int32				iNamed;
	int32				iHoles;
	int32				iNamedTokens;
	int32				iOperators;
	int32				iCompares;
	bool				bValueChain;
	int32				iDepth;
	int32				iRank;
	EHelperPart			ePart;
	int32				iAnchorCount;
	int32				iText;
	char				szPlace[64];
	int32				iSymbol;
	SCPPIndexLocation*	psLocation;
	size				j;

	psBody = mpcBodies->GetBody((size)iBody);
	iTokens = (int32)psBody->maiTokens.NumElements();
	if ((iTokens < 4 + HELPER_BYPASSED_MINIMUM_TOKENS) || !mpcBodies->IsFixedToken(psBody, 1, "return") || !mpcBodies->IsFixedToken(psBody, iTokens - 2, ";"))
	{
		return false;
	}
	if (psBody->szName.Contains("operator"))
	{
		return false;
	}
	psHelper->iBody = iBody;
	psHelper->iFirst = 2;
	psHelper->iLast = iTokens - 3;
	psHelper->iDuplicate = -1;
	psHelper->iClass = FindClass(psBody->szName.Text());
	if (psHelper->iClass == -2)
	{
		return false;
	}

	iFixed = 0;
	iNamed = 0;
	iNamedTokens = 0;
	iHoles = 0;
	iOperators = 0;
	iCompares = 0;
	bValueChain = true;
	iDepth = 0;
	iRank = HELPER_BYPASSED_PRIMARY;
	psHelper->iAnchor = -1;
	iAnchorCount = 0;
	for (i = psHelper->iFirst; i <= psHelper->iLast; i++)
	{
		iToken = psBody->maiTokens.GetValue((size)i);
		iKind = iToken & CPP_BODY_TOKEN_KIND_MASK;
		szText = mpcBodies->GetText(iToken);
		ePart = HP_Token;
		if (iKind == CPPBT_Local)
		{
			ePart = HP_Parameter;
		}
		else if ((iKind == CPPBT_Fixed) && IsHelperName(szText) && (psHelper->iClass >= 0) &&
				 !mpcBodies->IsFixedToken(psBody, i - 1, ".") && !mpcBodies->IsFixedToken(psBody, i - 1, "->") && !mpcBodies->IsFixedToken(psBody, i - 1, "::") && !mpcBodies->IsFixedToken(psBody, i + 1, "::") &&
				 (FindMember(psHelper->iClass, szText) >= 0))
		{
			ePart = HP_Member;
			iNamed++;
			iFixed++;
		}
		psHelper->maiParts.Add(ePart);
		if (ePart != HP_Token)
		{
			iHoles++;
			continue;
		}

		if ((iKind == CPPBT_Fixed) && IsStringInList(szText, aszOperators))
		{
			iOperators++;
			if ((StringCompare(szText, "==") == 0) || (StringCompare(szText, "!=") == 0))
			{
				iCompares++;
			}
			else if ((StringCompare(szText, "||") != 0) && (StringCompare(szText, "&&") != 0))
			{
				bValueChain = false;
			}
			if ((iDepth == 0) && (GetRank(psBody, i) > 0) && IsOperandEnd(psBody, i - 1) && (GetRank(psBody, i) < iRank))
			{
				iRank = GetRank(psBody, i);
			}
		}
		if (!IsStringInList(szText, aszBrackets) || (iKind != CPPBT_Fixed))
		{
			iFixed++;
		}
		if (mpcBodies->IsFixedToken(psBody, i, "(") || mpcBodies->IsFixedToken(psBody, i, "["))
		{
			iDepth++;
		}
		else if (mpcBodies->IsFixedToken(psBody, i, ")") || mpcBodies->IsFixedToken(psBody, i, "]"))
		{
			iDepth--;
		}
		if ((iKind != CPPBT_Fixed) || IsHelperName(szText))
		{
			if ((iKind == CPPBT_String) || (iKind == CPPBT_Character) || ((iKind == CPPBT_Fixed) && !IsType(szText)))
			{
				iNamed++;
			}
			if ((iKind == CPPBT_Fixed) && !IsType(szText))
			{
				iNamedTokens++;
			}
			iText = iToken >> CPP_BODY_TOKEN_KIND_BITS;
			if ((psHelper->iAnchor < 0) || (maiCounts.GetValue((size)iText) < iAnchorCount))
			{
				psHelper->iAnchor = i - psHelper->iFirst;
				iAnchorCount = maiCounts.GetValue((size)iText);
			}
		}
	}
	psHelper->iRank = iRank;
	if ((iOperators == 0) || (iNamed == 0) || (iFixed < 3) || (psHelper->iAnchor < 0) || (iHoles == 0))
	{
		return false;
	}
	if (bValueChain && (iCompares >= 3))
	{
		return false;
	}

	psHelper->bInternal = false;
	for (i = 0; i <= 2; i++)
	{
		IntToString(szPlace, 32, (int32)psBody->uiFile);
		StrCatSafe(szPlace, ":", 64);
		IntToString(szPlace + StrLen(szPlace), 32, psBody->iLine + i);
		iSymbol = mcDefinitions.Get(szPlace, -1);
		if (iSymbol >= 0)
		{
			for (j = 0; j < mpcIndex->GetSymbol((size)iSymbol)->NumLocations(); j++)
			{
				psLocation = mpcIndex->GetSymbol((size)iSymbol)->GetLocation(j);
				if ((psLocation->uiRole == CPPIR_Definition) && (psLocation->uiFile == psBody->uiFile) && (psLocation->uiFlags & CPPIF_INTERNAL))
				{
					psHelper->bInternal = true;
				}
			}
			break;
		}
	}
	if (psHelper->bInternal && (iNamedTokens == 0) && !HasMembers(psHelper))
	{
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a name is a type the index has (a class, enum or typedef): a
// cast's names nothing the expression is about.
//
//////////////////////////////////////////////////////////////////////////
bool CHelperBypassed::IsType(const char* szName)
{
	CCPPIndexSymbol*	pcSymbol;
	int32				iClass;

	iClass = mcClasses.Get(szName, -3);
	if (iClass != -3)
	{
		return true;
	}
	pcSymbol = mpcIndex->FindSymbol(szName);
	if (pcSymbol == NULL)
	{
		return false;
	}
	return (pcSymbol->meKind == CPPSK_Typedef) || (pcSymbol->meKind == CPPSK_Enum) || (pcSymbol->meKind == CPPSK_BuiltinType) || IsCPPClassKind(pcSymbol->meKind);
}


//////////////////////////////////////////////////////////////////////////
//
// Helpers whose expressions are the same, parameters renamed one for one
// (and of one class when they use members): each after the first is its
// duplicate.  The first is the one most code can call (SortHelpers).
//
//////////////////////////////////////////////////////////////////////////
void CHelperBypassed::FindDuplicates(void)
{
	CArrayInt		aiPairs;
	size			i;
	size			j;
	int32			k;
	size			l;
	SHelper*		psFirst;
	SHelper*		psSecond;
	SCPPIndexBody*	psFirstBody;
	SCPPIndexBody*	psSecondBody;
	int32			iLeft;
	int32			iRight;
	bool			bSame;
	bool			bFound;

	aiPairs.Init();
	SortHelpers();
	for (i = 0; i < masHelpers.NumElements(); i++)
	{
		psFirst = masHelpers.Get(i);
		if (psFirst->iDuplicate >= 0)
		{
			continue;
		}
		psFirstBody = mpcBodies->GetBody((size)psFirst->iBody);
		for (j = i + 1; j < masHelpers.NumElements(); j++)
		{
			psSecond = masHelpers.Get(j);
			if ((psSecond->iDuplicate >= 0) || (psSecond->iLast - psSecond->iFirst != psFirst->iLast - psFirst->iFirst) || ((psSecond->iClass != psFirst->iClass) && (HasMembers(psFirst) || HasMembers(psSecond))))
			{
				continue;
			}
			psSecondBody = mpcBodies->GetBody((size)psSecond->iBody);
			aiPairs.ReInit();
			bSame = true;
			for (k = 0; bSame && (k <= psFirst->iLast - psFirst->iFirst); k++)
			{
				iLeft = psFirstBody->maiTokens.GetValue((size)(psFirst->iFirst + k));
				iRight = psSecondBody->maiTokens.GetValue((size)(psSecond->iFirst + k));
				if (psFirst->maiParts.GetValue((size)k) != psSecond->maiParts.GetValue((size)k))
				{
					bSame = false;
				}
				else if (psFirst->maiParts.GetValue((size)k) == HP_Parameter)
				{
					bFound = false;
					for (l = 0; l < aiPairs.NumElements(); l += 2)
					{
						if ((aiPairs.GetValue(l) == iLeft) || (aiPairs.GetValue(l + 1) == iRight))
						{
							bFound = true;
							bSame = (aiPairs.GetValue(l) == iLeft) && (aiPairs.GetValue(l + 1) == iRight);
							break;
						}
					}
					if (!bFound)
					{
						aiPairs.Add(iLeft);
						aiPairs.Add(iRight);
					}
				}
				else
				{
					bSame = iLeft == iRight;
				}
			}
			if (bSame && (StringCompare(psFirstBody->szName.Text(), psSecondBody->szName.Text()) != 0))
			{
				psSecond->iDuplicate = (int32)i;
				ReportDuplicate(psSecond);
			}
		}
	}
	aiPairs.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CHelperBypassed::HasMembers(SHelper* psHelper)
{
	return psHelper->maiParts.Find(HP_Member) != ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
// The helpers in order of who can call them: a class's members and those
// headers define, then other files' free functions, then static ones;
// in order of body within each.  Each helper's parts are moved, not
// copied.
//
//////////////////////////////////////////////////////////////////////////
void CHelperBypassed::SortHelpers(void)
{
	CArrayHelpers	asSorted;
	int32			iReach;
	size			i;

	asSorted.Init();
	for (iReach = 0; iReach < 3; iReach++)
	{
		for (i = 0; i < masHelpers.NumElements(); i++)
		{
			if (GetReach(masHelpers.Get(i)) == iReach)
			{
				asSorted.Add(masHelpers.Get(i));
			}
		}
	}
	masHelpers.ReInit();
	for (i = 0; i < asSorted.NumElements(); i++)
	{
		masHelpers.Add(asSorted.Get(i));
	}
	asSorted.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// 0 for a helper any file can call, 1 for one a .cpp file defines, 2 for
// a static one.
//
//////////////////////////////////////////////////////////////////////////
int32 CHelperBypassed::GetReach(SHelper* psHelper)
{
	SCPPIndexBody*	psBody;
	CChars			szFile;

	if (psHelper->bInternal)
	{
		return 2;
	}
	psBody = mpcBodies->GetBody((size)psHelper->iBody);
	if (psBody->szName.Contains("::"))
	{
		return 0;
	}
	szFile.Fake(mpcIndex->GetFileName(psBody->uiFile));
	return (szFile.EndsWithIgnoreCase(".h") || szFile.EndsWithIgnoreCase(".hpp")) ? 0 : 1;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether uiFile's code can call the helper as the projects are now: a
// library isn't told to call what only a library or program above it, or
// beside it, has.
//
//////////////////////////////////////////////////////////////////////////
bool CHelperBypassed::CanCall(uint32 uiFile, SHelper* psHelper)
{
	uint32	uiHelperFile;

	uiHelperFile = mpcBodies->GetBody((size)psHelper->iBody)->uiFile;
	if ((mpcLayers == NULL) || (uiFile == uiHelperFile))
	{
		return true;
	}
	return mpcLayers->CanUse(mpcIndex->GetFileName(uiFile), mpcIndex->GetFileName(uiHelperFile));
}


//////////////////////////////////////////////////////////////////////////
//
// The helper, or the first of its duplicates, that uiFile's code can
// call; NULL if there is none.
//
//////////////////////////////////////////////////////////////////////////
SHelper* CHelperBypassed::FindCallable(SHelper* psHelper, uint32 uiFile)
{
	SHelper*	psOther;
	size		i;

	if (CanCall(uiFile, psHelper))
	{
		return psHelper;
	}
	for (i = 0; i < masHelpers.NumElements(); i++)
	{
		psOther = masHelpers.Get(i);
		if ((psOther->iDuplicate >= 0) && (masHelpers.Get((size)psOther->iDuplicate) == psHelper) && CanCall(uiFile, psOther))
		{
			return psOther;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The helper to keep instead of psDuplicate: the first with its
// expression that one of the two's files can call the other of; NULL if
// there is none, when each is its own project's.
//
//////////////////////////////////////////////////////////////////////////
SHelper* CHelperBypassed::FindKept(SHelper* psDuplicate)
{
	SHelper*	psOther;
	uint32		uiFile;
	size		i;

	uiFile = mpcBodies->GetBody((size)psDuplicate->iBody)->uiFile;
	for (i = 0; i < masHelpers.NumElements(); i++)
	{
		psOther = masHelpers.Get(i);
		if ((psOther == psDuplicate) || (((int32)i != psDuplicate->iDuplicate) && (psOther->iDuplicate != psDuplicate->iDuplicate)))
		{
			continue;
		}
		if (CanCall(uiFile, psOther) || CanCall(mpcBodies->GetBody((size)psOther->iBody)->uiFile, psDuplicate))
		{
			return psOther;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Each helper's rarest token's places in the bodies, and the helper tried
// at each.
//
//////////////////////////////////////////////////////////////////////////
void CHelperBypassed::Search(void)
{
	CArrayInt		aiSlots;	//Each text's slot in aiStarts, -1 if no helper's anchor is it.
	CArrayInt		aiStarts;	//Each slot's first posting, then the end.
	CArrayInt		aiPostings;	//Pairs: body, token.
	CArrayInt		aiFill;
	size			i;
	size			j;
	SHelper*		psHelper;
	SCPPIndexBody*	psBody;
	int32			iText;
	int32			iSlot;
	int32			iSlots;
	int32			iTotal;

	aiSlots.Init();
	aiSlots.Resize(mpcBodies->NumTexts());
	aiSlots.SetArrayValues(-1);
	iSlots = 0;
	for (i = 0; i < masHelpers.NumElements(); i++)
	{
		psHelper = masHelpers.Get(i);
		psBody = mpcBodies->GetBody((size)psHelper->iBody);
		iText = psBody->maiTokens.GetValue((size)(psHelper->iFirst + psHelper->iAnchor)) >> CPP_BODY_TOKEN_KIND_BITS;
		if (aiSlots.GetValue((size)iText) < 0)
		{
			aiSlots.SetValue((size)iText, iSlots);
			iSlots++;
		}
	}

	aiStarts.Init();
	aiStarts.Resize((size)(iSlots + 1));
	aiStarts.SetArrayValues(0);
	for (i = 0; i < mpcBodies->NumBodies(); i++)
	{
		psBody = mpcBodies->GetBody(i);
		for (j = 0; j < psBody->maiTokens.NumElements(); j++)
		{
			iSlot = aiSlots.GetValue((size)(psBody->maiTokens.GetValue(j) >> CPP_BODY_TOKEN_KIND_BITS));
			if (iSlot >= 0)
			{
				aiStarts.SetValue((size)(iSlot + 1), aiStarts.GetValue((size)(iSlot + 1)) + 2);
			}
		}
	}
	iTotal = 0;
	for (i = 0; i <= (size)iSlots; i++)
	{
		iTotal += aiStarts.GetValue(i);
		aiStarts.SetValue(i, iTotal);
	}
	aiPostings.Init();
	aiPostings.Resize((size)iTotal);
	aiFill.Init();
	aiFill.Copy(&aiStarts);
	for (i = 0; i < mpcBodies->NumBodies(); i++)
	{
		psBody = mpcBodies->GetBody(i);
		for (j = 0; j < psBody->maiTokens.NumElements(); j++)
		{
			iSlot = aiSlots.GetValue((size)(psBody->maiTokens.GetValue(j) >> CPP_BODY_TOKEN_KIND_BITS));
			if (iSlot >= 0)
			{
				aiPostings.SetValue((size)aiFill.GetValue((size)iSlot), (int32)i);
				aiPostings.SetValue((size)aiFill.GetValue((size)iSlot) + 1, (int32)j);
				aiFill.SetValue((size)iSlot, aiFill.GetValue((size)iSlot) + 2);
			}
		}
	}
	aiFill.Kill();

	for (i = 0; i < masHelpers.NumElements(); i++)
	{
		if (mpcAnalysis->IsCancelled())
		{
			break;
		}
		psHelper = masHelpers.Get(i);
		if (psHelper->iDuplicate < 0)
		{
			psBody = mpcBodies->GetBody((size)psHelper->iBody);
			iText = psBody->maiTokens.GetValue((size)(psHelper->iFirst + psHelper->iAnchor)) >> CPP_BODY_TOKEN_KIND_BITS;
			iSlot = aiSlots.GetValue((size)iText);
			aiFill.Init();
			aiFill.Add(aiStarts.GetValue((size)iSlot));
			aiFill.Add(aiStarts.GetValue((size)(iSlot + 1)));
			SearchHelper(psHelper, &aiPostings, &aiFill);
			aiFill.Kill();
		}
	}
	aiPostings.Kill();
	aiStarts.Kill();
	aiSlots.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The helper tried at each place of its anchor (paiStarts: the first
// posting and the end): starting where the anchor is its own distance
// in, or further back when parameters or members before it may be
// longer than a token.
//
//////////////////////////////////////////////////////////////////////////
void CHelperBypassed::SearchHelper(SHelper* psHelper, CArrayInt* paiPostings, CArrayInt* paiStarts)
{
	int32			i;
	int32			iBody;
	int32			iToken;
	int32			iStart;
	int32			iLowest;
	int32			k;
	bool			bFixedBefore;
	SHelperMatch	sMatch;
	SHelper*		psCallable;

	bFixedBefore = true;
	for (k = 0; k < psHelper->iAnchor; k++)
	{
		if (psHelper->maiParts.GetValue((size)k) != HP_Token)
		{
			bFixedBefore = false;
		}
	}
	for (i = paiStarts->GetValue(0); i < paiStarts->GetValue(1); i += 2)
	{
		iBody = paiPostings->GetValue((size)i);
		iToken = paiPostings->GetValue((size)(i + 1));
		if (iBody == psHelper->iBody)
		{
			continue;
		}
		iStart = iToken - psHelper->iAnchor;
		iLowest = bFixedBefore ? iStart : iStart - HELPER_BYPASSED_SEARCH;
		if (iLowest < 1)
		{
			iLowest = 1;
		}
		for (; iStart >= iLowest; iStart--)
		{
			sMatch.maiBound.Init();
			if (TryMatch(psHelper, iBody, iStart, iToken, &sMatch))
			{
				psCallable = FindCallable(psHelper, mpcBodies->GetBody((size)iBody)->uiFile);
				if (psCallable)
				{
					Report(psCallable, iBody, iStart, &sMatch);
				}
				sMatch.maiBound.Kill();
				break;
			}
			sMatch.maiBound.Kill();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CHelperBypassed::TryMatch(SHelper* psHelper, int32 iBody, int32 iStart, int32 iAnchorAt, SHelperMatch* psMatch)
{
	SCPPIndexBody*	psBody;

	psBody = mpcBodies->GetBody((size)iBody);
	if (!MatchParts(psHelper, psBody, iStart, psMatch))
	{
		return false;
	}
	if (psMatch->iAnchorAt != iAnchorAt)
	{
		return false;
	}
	if (!IsBoundary(psHelper, psBody, iStart, psMatch->iEnd))
	{
		return false;
	}
	if (IsWholeHelper(iBody, iStart, psMatch->iEnd))
	{
		return false;
	}
	if ((psHelper->iRank == 8) && IsLoopCondition(psBody, iStart))
	{
		return false;
	}
	return CheckMembers(psHelper, iBody, iStart, psMatch);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether iToken is in a for or while statement's brackets: a loop's
// bound ("i < sz.Length()") stays a bound, though a helper compares the
// same.
//
//////////////////////////////////////////////////////////////////////////
bool CHelperBypassed::IsLoopCondition(SCPPIndexBody* psBody, int32 iToken)
{
	int32	i;
	int32	iDepth;

	iDepth = 0;
	for (i = iToken - 1; i >= 0; i--)
	{
		if (mpcBodies->IsFixedToken(psBody, i, ")"))
		{
			iDepth++;
		}
		else if (mpcBodies->IsFixedToken(psBody, i, "("))
		{
			if (iDepth == 0)
			{
				if (mpcBodies->IsFixedToken(psBody, i - 1, "for") || mpcBodies->IsFixedToken(psBody, i - 1, "while"))
				{
					return true;
				}
			}
			else
			{
				iDepth--;
			}
		}
		else if (mpcBodies->IsFixedToken(psBody, i, "{") || mpcBodies->IsFixedToken(psBody, i, "}") || (mpcBodies->IsFixedToken(psBody, i, ";") && (iDepth == 0) && !IsInFor(psBody, i)))
		{
			return false;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the ; at iToken separates a for's clauses.
//
//////////////////////////////////////////////////////////////////////////
bool CHelperBypassed::IsInFor(SCPPIndexBody* psBody, int32 iToken)
{
	int32	i;
	int32	iDepth;

	iDepth = 0;
	for (i = iToken - 1; i >= 0; i--)
	{
		if (mpcBodies->IsFixedToken(psBody, i, ")"))
		{
			iDepth++;
		}
		else if (mpcBodies->IsFixedToken(psBody, i, "("))
		{
			if (iDepth == 0)
			{
				return mpcBodies->IsFixedToken(psBody, i - 1, "for");
			}
			iDepth--;
		}
		else if (mpcBodies->IsFixedToken(psBody, i, "{") || mpcBodies->IsFixedToken(psBody, i, "}") || (mpcBodies->IsFixedToken(psBody, i, ";") && (iDepth == 0)))
		{
			if (mpcBodies->IsFixedToken(psBody, i, ";"))
			{
				continue;
			}
			return false;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The helper's expression's parts against the body's tokens from iStart.
//
//////////////////////////////////////////////////////////////////////////
bool CHelperBypassed::MatchParts(SHelper* psHelper, SCPPIndexBody* psBody, int32 iStart, SHelperMatch* psMatch)
{
	SCPPIndexBody*	psHelperBody;
	int32			iTokens;
	int32			i;
	int32			j;
	int32			iPart;
	int32			iToken;
	size			k;
	int32			iFirst;
	int32			iCount;
	int32			iEnd;
	int32			l;
	bool			bBound;

	psHelperBody = mpcBodies->GetBody((size)psHelper->iBody);
	iTokens = (int32)psBody->maiTokens.NumElements();
	psMatch->iObject = -2;
	psMatch->iObjectCount = 0;
	psMatch->iAnchorAt = -1;
	j = iStart;
	for (i = 0; i <= psHelper->iLast - psHelper->iFirst; i++)
	{
		if (j >= iTokens - 1)
		{
			return false;
		}
		iPart = psHelper->maiParts.GetValue((size)i);
		iToken = psHelperBody->maiTokens.GetValue((size)(psHelper->iFirst + i));
		if (i == psHelper->iAnchor)
		{
			psMatch->iAnchorAt = j;
		}
		if (iPart == HP_Token)
		{
			if (psBody->maiTokens.GetValue((size)j) != iToken)
			{
				return false;
			}
			j++;
		}
		else if (iPart == HP_Parameter)
		{
			bBound = false;
			for (k = 0; k < psMatch->maiBound.NumElements(); k += 3)
			{
				if (psMatch->maiBound.GetValue(k) == iToken)
				{
					iFirst = psMatch->maiBound.GetValue(k + 1);
					iCount = psMatch->maiBound.GetValue(k + 2);
					if (j + iCount > iTokens)
					{
						return false;
					}
					for (l = 0; l < iCount; l++)
					{
						if (psBody->maiTokens.GetValue((size)(j + l)) != psBody->maiTokens.GetValue((size)(iFirst + l)))
						{
							return false;
						}
					}
					j += iCount;
					bBound = true;
					break;
				}
			}
			if (!bBound)
			{
				iEnd = ParseOperand(psBody, j);
				if (iEnd < 0)
				{
					return false;
				}
				psMatch->maiBound.Add(iToken);
				psMatch->maiBound.Add(j);
				psMatch->maiBound.Add(iEnd - j);
				j = iEnd;
			}
		}
		else
		{
			if ((psBody->maiTokens.GetValue((size)j) == iToken) && (psMatch->iObject < 0))
			{
				psMatch->iObject = -1;
				j++;
			}
			else
			{
				if (psMatch->iObject == -1)
				{
					return false;
				}
				iEnd = ParseOperand(psBody, j, iToken);
				if ((iEnd < 0) || !(mpcBodies->IsFixedToken(psBody, iEnd, "->") || mpcBodies->IsFixedToken(psBody, iEnd, ".")) || (psBody->maiTokens.GetValue((size)(iEnd + 1)) != iToken))
				{
					return false;
				}
				if (psMatch->iObject >= 0)
				{
					if (iEnd - j != psMatch->iObjectCount)
					{
						return false;
					}
					for (l = 0; l < psMatch->iObjectCount; l++)
					{
						if (psBody->maiTokens.GetValue((size)(j + l)) != psBody->maiTokens.GetValue((size)(psMatch->iObject + l)))
						{
							return false;
						}
					}
				}
				else
				{
					psMatch->iObject = j;
					psMatch->iObjectCount = iEnd - j;
				}
				j = iEnd + 2;
			}
		}
	}
	psMatch->iEnd = j;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the tokens from iStart to before iEnd are a whole expression
// where they are: what is either side binds less tightly than the
// helper's expression's loosest operator.
//
//////////////////////////////////////////////////////////////////////////
bool CHelperBypassed::IsBoundary(SHelper* psHelper, SCPPIndexBody* psBody, int32 iStart, int32 iEnd)
{
	static const char*	aszBefore[] = { "(", ",", "return", "=", "{", "}", ";", "[", "+=", "-=", "*=", "/=", "|=", "&=", "^=", "<<=", ">>=", "case", NULL };
	static const char*	aszAfter[] = { ")", ",", ";", "]", NULL };
	static const char*	aszPostfix[] = { ".", "->", "[", "(", "::", "=", "++", "--", NULL };
	const char*			szBefore;
	const char*			szAfter;
	bool				bBefore;
	bool				bAfter;

	szBefore = mpcBodies->GetTokenText(psBody, iStart - 1);
	szAfter = mpcBodies->GetTokenText(psBody, iEnd);
	if ((StringCompare(szBefore, ".") == 0) || (StringCompare(szBefore, "->") == 0) || (StringCompare(szBefore, "::") == 0))
	{
		return false;
	}
	if (psHelper->iRank == HELPER_BYPASSED_PRIMARY)
	{
		return !IsStringInList(szAfter, aszPostfix);
	}
	bBefore = IsStringInList(szBefore, aszBefore) ||
			  (((StringCompare(szBefore, "?") == 0) || (StringCompare(szBefore, ":") == 0)) && (psHelper->iRank > 1)) ||
			  ((GetRank(psBody, iStart - 1) > 0) && IsOperandEnd(psBody, iStart - 2) && (GetRank(psBody, iStart - 1) < psHelper->iRank));
	bAfter = IsStringInList(szAfter, aszAfter) ||
			 (((StringCompare(szAfter, "?") == 0) || (StringCompare(szAfter, ":") == 0)) && (psHelper->iRank > 1)) ||
			 ((GetRank(psBody, iEnd) > 0) && (GetRank(psBody, iEnd) < psHelper->iRank));
	return bBefore && bAfter;
}


//////////////////////////////////////////////////////////////////////////
//
// Members alone: the body is the helper's class's, or one derived from
// it.  Members after an object: the index has a reference to each at the
// place's statement.
//
//////////////////////////////////////////////////////////////////////////
bool CHelperBypassed::CheckMembers(SHelper* psHelper, int32 iBody, int32 iStart, SHelperMatch* psMatch)
{
	SCPPIndexBody*		psBody;
	SCPPIndexBody*		psHelperBody;
	int32				iClass;
	int32				i;
	int32				iSymbol;
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	size				j;
	int32				iLine;
	int32				iColumn;
	int32				iLastLine;
	bool				bFound;

	if (psMatch->iObject == -2)
	{
		return true;
	}
	psBody = mpcBodies->GetBody((size)iBody);
	if (psMatch->iObject == -1)
	{
		iClass = FindClass(psBody->szName.Text());
		return (iClass >= 0) && IsDerived(iClass, psHelper->iClass);
	}

	psHelperBody = mpcBodies->GetBody((size)psHelper->iBody);
	GetStatement(psBody, iStart, &iLine, &iColumn, &iLastLine);
	for (i = 0; i <= psHelper->iLast - psHelper->iFirst; i++)
	{
		if (psHelper->maiParts.GetValue((size)i) != HP_Member)
		{
			continue;
		}
		iSymbol = FindMember(psHelper->iClass, mpcBodies->GetTokenText(psHelperBody, psHelper->iFirst + i));
		pcSymbol = mpcIndex->GetSymbol((size)iSymbol);
		bFound = false;
		for (j = 0; j < pcSymbol->NumLocations(); j++)
		{
			psLocation = pcSymbol->GetLocation(j);
			if ((psLocation->uiRole == CPPIR_Reference) && (psLocation->uiFile == psBody->uiFile) && (psLocation->iLine >= iLine) && (psLocation->iLine <= iLastLine))
			{
				bFound = true;
				break;
			}
		}
		if (!bFound)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the match is the whole of a body that is itself a helper: the
// same expression, a duplicate or an overload, not one written out.
//
//////////////////////////////////////////////////////////////////////////
bool CHelperBypassed::IsWholeHelper(int32 iBody, int32 iStart, int32 iEnd)
{
	SCPPIndexBody*	psBody;
	int32			iTokens;
	int32			i;

	psBody = mpcBodies->GetBody((size)iBody);
	iTokens = (int32)psBody->maiTokens.NumElements();
	if (!mpcBodies->IsFixedToken(psBody, 1, "return") || !mpcBodies->IsFixedToken(psBody, iTokens - 2, ";"))
	{
		return false;
	}
	for (i = 2; i < iStart; i++)
	{
		if (!mpcBodies->IsFixedToken(psBody, i, "("))
		{
			return false;
		}
	}
	for (i = iEnd; i < iTokens - 2; i++)
	{
		if (!mpcBodies->IsFixedToken(psBody, i, ")"))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A finding at the statement the expression is in.
//
//////////////////////////////////////////////////////////////////////////
void CHelperBypassed::Report(SHelper* psHelper, int32 iBody, int32 iStart, SHelperMatch* psMatch)
{
	SCPPIndexBody*	psBody;
	SCPPIndexBody*	psHelperBody;
	const char*		szFileName;
	CChars			szMessage;
	int32			iLine;
	int32			iColumn;
	int32			iLastLine;

	psBody = mpcBodies->GetBody((size)iBody);
	szFileName = mpcIndex->GetFileName(psBody->uiFile);
	if (!mpcAnalysis->IsAnalysed(szFileName))
	{
		return;
	}
	psHelperBody = mpcBodies->GetBody((size)psHelper->iBody);
	szMessage.Init("This is what ");
	AppendHelperPlace(psHelper, &szMessage);
	szMessage.Append(" returns");
	if (psMatch->iObject >= 0)
	{
		szMessage.Append(" for ");
		AppendTokens(psBody, psMatch->iObject, psMatch->iObjectCount, &szMessage);
	}
	if (psHelper->bInternal && (psHelperBody->uiFile != psBody->uiFile))
	{
		szMessage.Append(", but it is static in its file.  Move it where both can call it, and call it.");
	}
	else
	{
		szMessage.Append(".  Call it.");
	}
	GetStatement(psBody, iStart, &iLine, &iColumn, &iLastLine);
	mpcAnalysis->AddFinding(this, szFileName, iLine, iColumn, szMessage.Text());
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHelperBypassed::ReportDuplicate(SHelper* psHelper)
{
	SCPPIndexBody*	psBody;
	SHelper*		psKept;
	const char*		szFileName;
	CChars			szMessage;

	psBody = mpcBodies->GetBody((size)psHelper->iBody);
	szFileName = mpcIndex->GetFileName(psBody->uiFile);
	if (!mpcAnalysis->IsAnalysed(szFileName))
	{
		return;
	}
	psKept = FindKept(psHelper);
	if (psKept == NULL)
	{
		return;
	}
	szMessage.Init(psBody->szName.Text());
	szMessage.Append(" returns what ");
	AppendHelperPlace(psKept, &szMessage);
	szMessage.Append(" does.  Keep one.");
	mpcAnalysis->AddFinding(this, szFileName, psBody->iLine, psBody->iColumn, szMessage.Text());
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The end of an operand from iToken: * and & before it, a name (perhaps
// qualified), a literal or a bracketed expression, then member accesses,
// subscripts and calls.  -1 if there is none.  With iStopMember, it stops
// at a . or -> before that token, and returns where.
//
//////////////////////////////////////////////////////////////////////////
int32 CHelperBypassed::ParseOperand(SCPPIndexBody* psBody, int32 iToken, int32 iStopMember)
{
	int32	iTokens;
	int32	i;
	int32	iKind;

	iTokens = (int32)psBody->maiTokens.NumElements();
	i = iToken;
	while ((i < iTokens) && (mpcBodies->IsFixedToken(psBody, i, "*") || mpcBodies->IsFixedToken(psBody, i, "&")))
	{
		i++;
	}
	if (i >= iTokens - 1)
	{
		return -1;
	}
	iKind = psBody->maiTokens.GetValue((size)i) & CPP_BODY_TOKEN_KIND_MASK;
	if (mpcBodies->IsFixedToken(psBody, i, "("))
	{
		i = SkipBrackets(psBody, i);
		if (i < 0)
		{
			return -1;
		}
	}
	else if ((iKind != CPPBT_Fixed) || IsHelperName(mpcBodies->GetTokenText(psBody, i)) || mpcBodies->IsFixedToken(psBody, i, "this"))
	{
		i++;
		while (mpcBodies->IsFixedToken(psBody, i, "::") && IsIdentifier(psBody, i + 1))
		{
			i += 2;
		}
	}
	else
	{
		return -1;
	}

	for (;;)
	{
		if ((mpcBodies->IsFixedToken(psBody, i, ".") || mpcBodies->IsFixedToken(psBody, i, "->")) && IsIdentifier(psBody, i + 1))
		{
			if ((iStopMember >= 0) && (psBody->maiTokens.GetValue((size)(i + 1)) == iStopMember))
			{
				return i;
			}
			i += 2;
		}
		else if (mpcBodies->IsFixedToken(psBody, i, "[") || mpcBodies->IsFixedToken(psBody, i, "("))
		{
			i = SkipBrackets(psBody, i);
			if (i < 0)
			{
				return -1;
			}
		}
		else
		{
			break;
		}
	}
	return i;
}


//////////////////////////////////////////////////////////////////////////
//
// The token after the bracket that closes the one at iToken, -1 if none.
//
//////////////////////////////////////////////////////////////////////////
int32 CHelperBypassed::SkipBrackets(SCPPIndexBody* psBody, int32 iToken)
{
	int32	iTokens;
	int32	iDepth;
	int32	i;

	iTokens = (int32)psBody->maiTokens.NumElements();
	iDepth = 0;
	for (i = iToken; i < iTokens; i++)
	{
		if (mpcBodies->IsFixedToken(psBody, i, "(") || mpcBodies->IsFixedToken(psBody, i, "["))
		{
			iDepth++;
		}
		else if (mpcBodies->IsFixedToken(psBody, i, ")") || mpcBodies->IsFixedToken(psBody, i, "]"))
		{
			iDepth--;
			if (iDepth == 0)
			{
				return i + 1;
			}
		}
		else if (mpcBodies->IsFixedToken(psBody, i, ";") || mpcBodies->IsFixedToken(psBody, i, "{") || mpcBodies->IsFixedToken(psBody, i, "}"))
		{
			return -1;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The symbol of a field or member function of the class, or of a class it
// derives from, -1 if none.
//
//////////////////////////////////////////////////////////////////////////
int32 CHelperBypassed::FindMember(int32 iClass, const char* szName)
{
	CCPPIndexSymbol*	pcClass;
	CChars				szKey;
	int32				iSymbol;
	size				i;

	pcClass = mpcIndex->GetSymbol((size)iClass);
	szKey.Init(pcClass->mszKey.Text());
	szKey.Append("::");
	szKey.Append(szName);
	iSymbol = mcMembers.Get(szKey.Text(), -1);
	szKey.Kill();
	for (i = 0; (iSymbol < 0) && (i < pcClass->maiBases.NumElements()); i++)
	{
		if (pcClass->maiBases.GetValue(i) != iClass)
		{
			iSymbol = FindMember(pcClass->maiBases.GetValue(i), szName);
		}
	}
	return iSymbol;
}


//////////////////////////////////////////////////////////////////////////
//
// A body's class (its name's part before the function's, template
// arguments left out), -1 for a free function (or one in a namespace), -2
// for a class name two classes have or one the index hasn't: its members
// can't be told from other names.
//
//////////////////////////////////////////////////////////////////////////
int32 CHelperBypassed::FindClass(const char* szBodyName)
{
	CChars				szName;
	CChars				szClass;
	int32				iScope;
	int32				iClass;
	int32				iDepth;
	const char*			sz;
	CCPPIndexSymbol*	pcSymbol;

	iScope = FindLastHelperScope(szBodyName, (int32)StrLen(szBodyName));
	if (iScope < 0)
	{
		return -1;
	}
	szName.Init(szBodyName);
	szName.SetLength((size)iScope);
	szClass.Init();
	iDepth = 0;
	for (sz = szName.Text(); *sz; sz++)
	{
		if (*sz == '<')
		{
			iDepth++;
		}
		else if (*sz == '>')
		{
			iDepth--;
		}
		else if (iDepth == 0)
		{
			szClass.Append(*sz);
		}
	}
	szName.Kill();
	iScope = FindLastHelperScope(szClass.Text(), (int32)szClass.Length());
	iClass = mcClasses.Get((iScope >= 0) ? szClass.Text() + iScope + 2 : szClass.Text(), -3);
	if (iClass == -3)
	{
		pcSymbol = mpcIndex->FindSymbol(szClass.Text());
		szClass.Kill();
		return (pcSymbol && (pcSymbol->meKind == CPPSK_Namespace)) ? -1 : -2;
	}
	szClass.Kill();
	if (iClass == -1)
	{
		return -2;
	}
	return iClass;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CHelperBypassed::IsDerived(int32 iClass, int32 iBase)
{
	CCPPIndexSymbol*	pcClass;
	size				i;

	if (iClass == iBase)
	{
		return true;
	}
	pcClass = mpcIndex->GetSymbol((size)iClass);
	for (i = 0; i < pcClass->maiBases.NumElements(); i++)
	{
		if ((pcClass->maiBases.GetValue(i) != iClass) && IsDerived(pcClass->maiBases.GetValue(i), iBase))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A binary operator's rank, looser low: ? 1, || 2 ... * / % 11; 0 for
// another token.
//
//////////////////////////////////////////////////////////////////////////
int32 CHelperBypassed::GetRank(SCPPIndexBody* psBody, int32 iToken)
{
	static const char*	aszRanks[] = { "?", "||", "&&", "|", "^", "&", "==", "!=", "<", ">", "<=", ">=", "<<", ">>", "+", "-", "*", "/", "%", NULL };
	static const int32	aiRanks[] = { 1, 2, 3, 4, 5, 6, 7, 7, 8, 8, 8, 8, 9, 9, 10, 10, 11, 11, 11 };
	const char*			szText;
	size				i;

	if ((iToken < 0) || (iToken >= (int32)psBody->maiTokens.NumElements()) || ((psBody->maiTokens.GetValue((size)iToken) & CPP_BODY_TOKEN_KIND_MASK) != CPPBT_Fixed))
	{
		return 0;
	}
	szText = mpcBodies->GetTokenText(psBody, iToken);
	i = FindStringInList(szText, aszRanks);
	return (i != ARRAY_ELEMENT_NOT_FOUND) ? aiRanks[i] : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an operand can end at iToken: a name, a literal, a closing
// bracket.  An operator after it is binary.
//
//////////////////////////////////////////////////////////////////////////
bool CHelperBypassed::IsOperandEnd(SCPPIndexBody* psBody, int32 iToken)
{
	int32	iKind;

	if ((iToken < 0) || (iToken >= (int32)psBody->maiTokens.NumElements()))
	{
		return false;
	}
	iKind = psBody->maiTokens.GetValue((size)iToken) & CPP_BODY_TOKEN_KIND_MASK;
	if (iKind != CPPBT_Fixed)
	{
		return true;
	}
	return IsHelperName(mpcBodies->GetTokenText(psBody, iToken)) || mpcBodies->IsFixedToken(psBody, iToken, ")") || mpcBodies->IsFixedToken(psBody, iToken, "]") || mpcBodies->IsFixedToken(psBody, iToken, "this");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CHelperBypassed::IsIdentifier(SCPPIndexBody* psBody, int32 iToken)
{
	int32	iKind;

	if ((iToken < 0) || (iToken >= (int32)psBody->maiTokens.NumElements()))
	{
		return false;
	}
	iKind = psBody->maiTokens.GetValue((size)iToken) & CPP_BODY_TOKEN_KIND_MASK;
	return (iKind == CPPBT_Local) || ((iKind == CPPBT_Fixed) && IsHelperName(mpcBodies->GetTokenText(psBody, iToken)));
}


//////////////////////////////////////////////////////////////////////////
//
// The innermost statement a token is in: its first line and column and
// its last line.  The body's place if none.
//
//////////////////////////////////////////////////////////////////////////
void CHelperBypassed::GetStatement(SCPPIndexBody* psBody, int32 iToken, int32* piLine, int32* piColumn, int32* piLastLine)
{
	SCPPIndexStatement*	psInnermost;

	psInnermost = CAnalysis::FindInnermostStatement(psBody, iToken);
	if (psInnermost)
	{
		*piLine = psInnermost->iLine;
		*piColumn = psInnermost->iColumn;
		*piLastLine = psInnermost->iLastLine;
	}
	else
	{
		*piLine = psBody->iLine;
		*piColumn = psBody->iColumn;
		*piLastLine = psBody->iLine;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHelperBypassed::AppendHelperPlace(SHelper* psHelper, CChars* pszDest)
{
	SCPPIndexBody*	psBody;

	psBody = mpcBodies->GetBody((size)psHelper->iBody);
	CAnalysis::AppendPlace(psBody->szName.Text(), mpcIndex->GetFileName(psBody->uiFile), psBody->iLine, pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// Tokens' texts, a space only between two names.
//
//////////////////////////////////////////////////////////////////////////
void CHelperBypassed::AppendTokens(SCPPIndexBody* psBody, int32 iFirst, int32 iCount, CChars* pszDest)
{
	int32	i;

	for (i = 0; i < iCount; i++)
	{
		if ((i > 0) && IsIdentifier(psBody, iFirst + i - 1) && IsIdentifier(psBody, iFirst + i))
		{
			pszDest->Append(' ');
		}
		pszDest->Append(mpcBodies->GetTokenText(psBody, iFirst + i));
	}
}
