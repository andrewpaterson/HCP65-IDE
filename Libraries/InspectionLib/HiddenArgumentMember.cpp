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
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "BaseLib/ArrayChars.h"
#include "CppCompilerLib/CPPIndexBodies.h"
#include "Analysis.h"
#include "HiddenArgumentMember.h"


//Words a "(" follows that aren't calls.
static const char*	gaszHiddenArgumentNotCalls[] = { "if", "while", "for", "switch", "return", "sizeof", "catch", NULL };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CHiddenArgumentMember::GetName(void)
{
	return "HiddenArgumentMember";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CHiddenArgumentMember::GetFinds(void)
{
	return "A function setting one of its class's members round the calls it makes and putting it back after "
		"(saving it to a local, or setting a flag and resetting it): the code those calls run reads it as an "
		"argument it isn't given.  Not a member only ifs' conditions read (a guard); one set so in three "
		"functions of its class or more (its context); one no other function reads or more than two do; nor a "
		"function saving three members or more.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CHiddenArgumentMember::GetDo(void)
{
	return "Pass the member's value to the code that reads it as a parameter.";
}


//////////////////////////////////////////////////////////////////////////
//
// New: Review until a sample of its findings has been read.
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CHiddenArgumentMember::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// Each body of a file analysed.
//
//////////////////////////////////////////////////////////////////////////
void CHiddenArgumentMember::Inspect(CAnalysis* pcAnalysis)
{
	SCPPIndexBody*	psBody;
	size			i;

	mpcAnalysis = pcAnalysis;
	mpcBodies = pcAnalysis->GetIndex()->GetBodies();
	mcLines.Init();
	maiFoundBodies.Init();
	maiFoundPlaces.Init();
	maszFoundMembers.Init();
	for (i = 0; i < mpcBodies->NumBodies(); i++)
	{
		psBody = mpcBodies->GetBody(i);
		if (pcAnalysis->IsAnalysed(pcAnalysis->GetIndex()->GetFileName(psBody->uiFile)))
		{
			InspectBody((int32)i, psBody);
		}
	}
	Report();
	maszFoundMembers.Kill();
	maiFoundPlaces.Kill();
	maiFoundBodies.Kill();
	mcLines.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The members found, by body: one finding per body, naming its members,
// but not a member found in HIDDEN_ARGUMENT_CONTEXT_FUNCTIONS functions of
// its class or more (a parser's scope, its "no >" flag: the class's
// context, saved round each nested parse).
//
//////////////////////////////////////////////////////////////////////////
void CHiddenArgumentMember::Report(void)
{
	CMapStringInt	cCounts;	//"CClass::member" to how many bodies set it round calls.
	CArrayChars		aszMembers;
	CChars			szKey;
	CChars			szMessage;
	SCPPIndexBody*	psBody;
	size			i;
	size			j;
	size			k;
	size			uiMembers;
	size			uiPlace;

	cCounts.Init();
	for (i = 0; i < maszFoundMembers.NumElements(); i++)
	{
		GetMemberKey((size)maiFoundBodies.GetValue(i), maszFoundMembers.GetText(i), &szKey);
		cCounts.Put(szKey.Text(), cCounts.Get(szKey.Text(), 0) + 1);
		szKey.Kill();
	}
	i = 0;
	while (i < maszFoundMembers.NumElements())
	{
		aszMembers.Init();
		uiPlace = i;
		for (j = i; (j < maszFoundMembers.NumElements()) && (maiFoundBodies.GetValue(j) == maiFoundBodies.GetValue(i)); j++)
		{
			GetMemberKey((size)maiFoundBodies.GetValue(j), maszFoundMembers.GetText(j), &szKey);
			if (cCounts.Get(szKey.Text(), 0) < HIDDEN_ARGUMENT_CONTEXT_FUNCTIONS)
			{
				if (aszMembers.NumElements() == 0)
				{
					uiPlace = j;
				}
				aszMembers.Add(maszFoundMembers.GetText(j));
			}
			szKey.Kill();
		}
		uiMembers = aszMembers.NumElements();
		if ((uiMembers > 0) && (j - i < HIDDEN_ARGUMENT_SNAPSHOT_MEMBERS))
		{
			psBody = mpcBodies->GetBody((size)maiFoundBodies.GetValue(i));
			szMessage.Init(psBody->szName.Text());
			szMessage.Append(" sets ");
			for (k = 0; k < uiMembers; k++)
			{
				if (k > 0)
				{
					szMessage.Append((k + 1 == uiMembers) ? " and " : ", ");
				}
				szMessage.Append(aszMembers.GetText(k));
			}
			szMessage.Append(" round the calls it makes and puts ");
			szMessage.Append((uiMembers == 1) ? "it" : "them");
			szMessage.Append(" back after: ");
			szMessage.Append((uiMembers == 1) ? "a hidden argument" : "hidden arguments");
			szMessage.Append(" to the code those calls run.  Pass ");
			szMessage.Append((uiMembers == 1) ? "it as a parameter instead." : "them as parameters, or a small struct of them, instead.");
			mpcAnalysis->AddBodyFinding(this, psBody, maiFoundPlaces.GetValue(uiPlace * 2), maiFoundPlaces.GetValue(uiPlace * 2 + 1), szMessage.Text());
			szMessage.Kill();
		}
		aszMembers.Kill();
		i = j;
	}
	cCounts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// "CClass::member" for a member a body sets (its class from the body's
// name; a member reached through another object keeps its text).
//
//////////////////////////////////////////////////////////////////////////
void CHiddenArgumentMember::GetMemberKey(size uiBody, const char* szMember, CChars* pszDest)
{
	SCPPIndexBody*	psBody;
	const char*		szClass;

	psBody = mpcBodies->GetBody(uiBody);
	szClass = strstr(psBody->szName.Text(), "::");
	pszDest->Init();
	if (szClass != NULL)
	{
		pszDest->Append(psBody->szName.Text(), (int)(szClass - psBody->szName.Text()));
	}
	pszDest->Append("::");
	pszDest->Append(szMember);
}


//////////////////////////////////////////////////////////////////////////
//
// A body's members saved, set and put back, or set and reset, round a
// call in one block, kept with the first's place.
//
//////////////////////////////////////////////////////////////////////////
void CHiddenArgumentMember::InspectBody(int32 iBody, SCPPIndexBody* psBody)
{
	SCPPIndexStatement*	psStatement;
	SCPPIndexStatement*	psLater;
	CArrayChars			aszMembers;
	CChars				szLocal;
	CChars				szMember;
	CChars				szValue;
	CChars				szLaterMember;
	CChars				szLaterValue;
	size				i;
	size				j;
	bool				bFound;
	const char*			szOpposite;

	aszMembers.Init();
	for (i = 0; i < psBody->masStatements.NumElements(); i++)
	{
		psStatement = psBody->masStatements.Get(i);
		bFound = false;
		if (IsSaved(psBody, psStatement, &szLocal, &szMember))
		{
			for (j = i + 1; j < psBody->masStatements.NumElements(); j++)
			{
				psLater = psBody->masStatements.Get(j);
				if ((psLater->iBlock == psStatement->iBlock) && IsRestored(psBody, psLater, szMember.Text(), szLocal.Text()))
				{
					bFound = HasWrite(psBody, psStatement->iLast + 1, psLater->iFirst - 1, szMember.Text(), szLocal.Text()) && HasCall(psBody, psStatement->iLast + 1, psLater->iFirst - 1) && !IsGuard(psBody, szMember.Text());
					break;
				}
			}
			szLocal.Kill();
		}
		else if (IsSet(psBody, psStatement, &szMember, &szValue))
		{
			szOpposite = szValue.Equals("true") ? "false" : (szValue.Equals("1") ? "0" : (szValue.Equals("0") ? "1" : NULL));
			for (j = i + 1; (szOpposite != NULL) && (j < psBody->masStatements.NumElements()); j++)
			{
				psLater = psBody->masStatements.Get(j);
				if ((psLater->iBlock == psStatement->iBlock) && IsSet(psBody, psLater, &szLaterMember, &szLaterValue))
				{
					if (szLaterMember.Equals(szMember.Text()))
					{
						bFound = szLaterValue.Equals(szOpposite) && HasCall(psBody, psStatement->iLast + 1, psLater->iFirst - 1) && !HasWrite(psBody, psStatement->iLast + 1, psLater->iFirst - 1, szMember.Text(), NULL) && !IsGuard(psBody, szMember.Text());
						szLaterMember.Kill();
						szLaterValue.Kill();
						break;
					}
					szLaterMember.Kill();
					szLaterValue.Kill();
				}
			}
			szValue.Kill();
		}
		else
		{
			continue;
		}
		if (bFound && !aszMembers.Contains(szMember.Text()) && IsFewReaders(psBody, szMember.Text()))
		{
			aszMembers.Add(szMember.Text());
			maiFoundBodies.Add(iBody);
			maiFoundPlaces.Add(psStatement->iLine);
			maiFoundPlaces.Add(psStatement->iColumn);
			maszFoundMembers.Add(szMember.Text());
		}
		szMember.Kill();
	}
	aszMembers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a statement is "local = member;": its local and member
// (initialised) when it is.
//
//////////////////////////////////////////////////////////////////////////
bool CHiddenArgumentMember::IsSaved(SCPPIndexBody* psBody, SCPPIndexStatement* psStatement, CChars* pszLocal, CChars* pszMember)
{
	int32	iEnd;
	CChars	szMember;

	if ((psStatement->iLast - psStatement->iFirst < 3) || ((psBody->maiTokens.GetValue((size)psStatement->iFirst) & CPP_BODY_TOKEN_KIND_MASK) != CPPBT_Local) || (StringCompare(mpcBodies->GetTokenText(psBody, psStatement->iFirst + 1), "=") != 0))
	{
		return false;
	}
	szMember.Init();
	iEnd = MatchMember(psBody, psStatement->iFirst + 2, psStatement->iLast, &szMember);
	if ((iEnd != psStatement->iLast) || (StringCompare(mpcBodies->GetTokenText(psBody, iEnd), ";") != 0))
	{
		szMember.Kill();
		return false;
	}
	pszMember->Init(szMember.Text());
	szMember.Kill();
	pszLocal->Init(mpcBodies->GetTokenText(psBody, psStatement->iFirst));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a statement is "member = value;" with value true, false, 1 or
// 0: its member and value (initialised) when it is.
//
//////////////////////////////////////////////////////////////////////////
bool CHiddenArgumentMember::IsSet(SCPPIndexBody* psBody, SCPPIndexStatement* psStatement, CChars* pszMember, CChars* pszValue)
{
	CChars		szMember;
	int32		iEnd;
	const char*	szValue;

	szMember.Init();
	iEnd = MatchMember(psBody, psStatement->iFirst, psStatement->iLast, &szMember);
	if ((iEnd < 0) || (iEnd + 2 != psStatement->iLast) || (StringCompare(mpcBodies->GetTokenText(psBody, iEnd), "=") != 0) || (StringCompare(mpcBodies->GetTokenText(psBody, iEnd + 2), ";") != 0))
	{
		szMember.Kill();
		return false;
	}
	szValue = mpcBodies->GetTokenText(psBody, iEnd + 1);
	if ((StringCompare(szValue, "true") != 0) && (StringCompare(szValue, "false") != 0) && (StringCompare(szValue, "1") != 0) && (StringCompare(szValue, "0") != 0))
	{
		szMember.Kill();
		return false;
	}
	pszMember->Init(szMember.Text());
	szMember.Kill();
	pszValue->Init(szValue);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a statement is "member = local;".
//
//////////////////////////////////////////////////////////////////////////
bool CHiddenArgumentMember::IsRestored(SCPPIndexBody* psBody, SCPPIndexStatement* psStatement, const char* szMember, const char* szLocal)
{
	CChars	szFound;
	int32	iEnd;
	bool	bRestored;

	szFound.Init();
	iEnd = MatchMember(psBody, psStatement->iFirst, psStatement->iLast, &szFound);
	bRestored = (iEnd >= 0) && (iEnd + 2 == psStatement->iLast) && szFound.Equals(szMember) && (StringCompare(mpcBodies->GetTokenText(psBody, iEnd), "=") == 0) && (StringCompare(mpcBodies->GetTokenText(psBody, iEnd + 1), szLocal) == 0) && (StringCompare(mpcBodies->GetTokenText(psBody, iEnd + 2), ";") == 0);
	szFound.Kill();
	return bRestored;
}


//////////////////////////////////////////////////////////////////////////
//
// A member at iFirst, perhaps through others ("mpcState->miDepth",
// "this->mbBusy"), its text appended to pszDest: the token after it, or
// -1 if there isn't one (by iLast).
//
//////////////////////////////////////////////////////////////////////////
int32 CHiddenArgumentMember::MatchMember(SCPPIndexBody* psBody, int32 iFirst, int32 iLast, CChars* pszDest)
{
	int32		i;
	const char*	szToken;
	const char*	szLast;

	szLast = NULL;
	for (i = iFirst; i < iLast; i += 2)
	{
		szToken = mpcBodies->GetTokenText(psBody, i);
		if (!IsAsciiNameStart(szToken[0]))
		{
			return -1;
		}
		pszDest->Append(szToken);
		szLast = szToken;
		if ((StringCompare(mpcBodies->GetTokenText(psBody, i + 1), "->") != 0) && (StringCompare(mpcBodies->GetTokenText(psBody, i + 1), ".") != 0))
		{
			return CAnalysis::IsFieldName(szLast) ? i + 1 : -1;
		}
		pszDest->Append(mpcBodies->GetTokenText(psBody, i + 1));
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the tokens iFirst to iLast call something: a name a "("
// follows, not a keyword's.
//
//////////////////////////////////////////////////////////////////////////
bool CHiddenArgumentMember::HasCall(SCPPIndexBody* psBody, int32 iFirst, int32 iLast)
{
	int32		i;
	const char*	szToken;
	bool		bKeyword;

	for (i = iFirst; i < iLast; i++)
	{
		szToken = mpcBodies->GetTokenText(psBody, i);
		if ((StringCompare(mpcBodies->GetTokenText(psBody, i + 1), "(") != 0) || !IsAsciiNameStart(szToken[0]))
		{
			continue;
		}
		bKeyword = IsStringInList(szToken, gaszHiddenArgumentNotCalls);
		if (!bKeyword)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the tokens iFirst to iLast assign szMember ("member =", not
// "=="), from anything but szExcept when it is given.
//
//////////////////////////////////////////////////////////////////////////
bool CHiddenArgumentMember::HasWrite(SCPPIndexBody* psBody, int32 iFirst, int32 iLast, const char* szMember, const char* szExcept)
{
	int32	i;
	int32	iEnd;
	CChars	szFound;
	bool	bWrite;

	bWrite = false;
	for (i = iFirst; !bWrite && (i <= iLast); i++)
	{
		szFound.Init();
		iEnd = MatchMember(psBody, i, iLast, &szFound);
		if ((iEnd > 0) && szFound.Equals(szMember) && (StringCompare(mpcBodies->GetTokenText(psBody, iEnd), "=") == 0))
		{
			bWrite = (szExcept == NULL) || (iEnd + 1 > iLast) || (StringCompare(mpcBodies->GetTokenText(psBody, iEnd + 1), szExcept) != 0);
		}
		szFound.Kill();
	}
	return bWrite;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a member of the body's own class is only read in ifs'
// conditions, "if (mbBusy) return;", "if (!mbUpdating && mbOpen)": an
// event, re-entrancy or update guard, not an argument.  A macro's mention
// (a class's U_Bool list) isn't a read.
//
//////////////////////////////////////////////////////////////////////////
bool CHiddenArgumentMember::IsGuard(SCPPIndexBody* psBody, const char* szMember)
{
	CCPPIndex*			pcIndex;
	CCPPIndexSymbol*	pcField;
	SCPPIndexLocation*	psLocation;
	CArrayChars*		paszLines;
	const char*			szLine;
	const char*			szFound;
	size				i;
	size				uiLine;
	bool				bGuard;
	int					iReads;

	pcIndex = mpcAnalysis->GetIndex();
	pcField = FindField(psBody, szMember);
	if (pcField == NULL)
	{
		return false;
	}
	bGuard = true;
	iReads = 0;
	for (i = 0; bGuard && (i < pcField->NumLocations()); i++)
	{
		psLocation = pcField->GetLocation(i);
		if ((psLocation->uiRole != CPPIR_Reference) || (psLocation->uiUsage == CPPUT_Write) || (psLocation->uiUsage == CPPUT_Documentation) || (psLocation->uiFlags & CPPIF_MACRO))
		{
			continue;
		}
		if (IsInClassList(pcIndex, psLocation))
		{
			continue;
		}
		iReads++;
		paszLines = mcLines.Get(pcIndex->GetFileName(psLocation->uiFile));
		uiLine = (size)psLocation->iLine;
		if ((paszLines == NULL) || (uiLine >= paszLines->NumElements()))
		{
			bGuard = false;
			break;
		}
		szLine = paszLines->GetText(uiLine);
		if ((psLocation->iColumn < 0) || ((size)(psLocation->iColumn + psLocation->iLength) > strlen(szLine)))
		{
			bGuard = false;
			break;
		}
		szFound = strstr(szLine, "if");
		if ((szFound == NULL) || (szFound > szLine + psLocation->iColumn))
		{
			bGuard = false;
			break;
		}
	}
	return bGuard && (iReads > 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The field a member of the body's own class names ("mbBusy",
// "this->mbBusy"), NULL if it names another object's or none.
//
//////////////////////////////////////////////////////////////////////////
CCPPIndexSymbol* CHiddenArgumentMember::FindField(SCPPIndexBody* psBody, const char* szMember)
{
	CCPPIndex*	pcIndex;
	const char*	szName;
	const char*	szClass;
	int32		iField;

	szName = (strncmp(szMember, "this->", 6) == 0) ? szMember + 6 : szMember;
	szClass = strstr(psBody->szName.Text(), "::");
	if ((strchr(szName, '.') != NULL) || (strstr(szName, "->") != NULL) || (szClass == NULL))
	{
		return NULL;
	}
	pcIndex = mpcAnalysis->GetIndex();
	iField = CAnalysis::FindScopedSymbolIndex(pcIndex, psBody->szName.Text(), (size)(szClass - psBody->szName.Text()), szName);
	if (iField < 0)
	{
		return NULL;
	}
	return pcIndex->GetSymbol((size)iField);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a member is the body's own class's (not another object's, as a
// test's "cTest.mbAllow"), and other functions read it, and no more than
// HIDDEN_ARGUMENT_MOST_READERS of them: an argument has a reader or two
// near the call; a member no other function reads isn't one (it's dead),
// and one read widely is the class's state.  Its mentions in Class() and
// the body's own reads aren't counted.
//
//////////////////////////////////////////////////////////////////////////
bool CHiddenArgumentMember::IsFewReaders(SCPPIndexBody* psBody, const char* szMember)
{
	CCPPIndex*			pcIndex;
	CCPPIndexSymbol*	pcField;
	SCPPIndexLocation*	psLocation;
	CArrayInt			aiReaders;
	const char*			szKey;
	size				i;
	size				uiName;
	bool				bFew;

	pcField = FindField(psBody, szMember);
	if (pcField == NULL)
	{
		return false;
	}
	pcIndex = mpcAnalysis->GetIndex();
	uiName = psBody->szName.Length();
	aiReaders.Init();
	for (i = 0; i < pcField->NumLocations(); i++)
	{
		psLocation = pcField->GetLocation(i);
		if ((psLocation->uiRole != CPPIR_Reference) || (psLocation->uiUsage == CPPUT_Write) || (psLocation->uiUsage == CPPUT_Documentation) || (psLocation->uiFlags & CPPIF_MACRO) || (psLocation->iContainer < 0) || IsInClassList(pcIndex, psLocation))
		{
			continue;
		}
		szKey = pcIndex->GetSymbol((size)psLocation->iContainer)->mszKey.Text();
		if ((strncmp(szKey, psBody->szName.Text(), uiName) == 0) && ((szKey[uiName] == '\0') || (szKey[uiName] == '(')))
		{
			continue;
		}
		if (aiReaders.Find(psLocation->iContainer) == ARRAY_ELEMENT_NOT_FOUND)
		{
			aiReaders.Add(psLocation->iContainer);
		}
	}
	bFew = (aiReaders.NumElements() > 0) && (aiReaders.NumElements() <= HIDDEN_ARGUMENT_MOST_READERS);
	aiReaders.Kill();
	return bFew;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a place is in a class's Class(), its U_ list of fields: their
// mention there isn't a read.
//
//////////////////////////////////////////////////////////////////////////
bool CHiddenArgumentMember::IsInClassList(CCPPIndex* pcIndex, SCPPIndexLocation* psLocation)
{
	const char*	szName;
	const char*	szClass;

	if (psLocation->iContainer < 0)
	{
		return false;
	}
	szName = pcIndex->GetSymbol((size)psLocation->iContainer)->mszKey.Text();
	szClass = strstr(szName, "::Class");
	return (szClass != NULL) && ((szClass[7] == '\0') || (szClass[7] == '('));
}


