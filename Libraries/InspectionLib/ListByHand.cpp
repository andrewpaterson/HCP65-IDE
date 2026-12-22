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
#include "BaseLib/StringHelper.h"
#include "CppCompilerLib/CPPNameCharacters.h"
#include "Analysis.h"
#include "ListByHand.h"


//What a sibling field's name starts with, if it doesn't have Next or Prev in it (IsSiblingField).
static const char*	gaszListByHandSiblingStarts[] = { "next", "prev", NULL };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CListByHand::GetName(void)
{
	return "ListByHand";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CListByHand::GetFinds(void)
{
	return "A for or while loop stepping a pointer along a field of what it points at (`#!text p = p->psNext`), the "
		"field's name saying it is the next or previous element (Next or Prev in it; a parent's, an owner's or "
		"an outer scope's is a tree's): once a field name, at its first walk in the files' order, with how many "
		"loops walk it.  Not a test's, nor BaseLib's own collections.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CListByHand::GetDo(void)
{
	return "A [`CArrayTemplatePtr`] if the list is only added to, a [`CLinkedListTemplate`] if elements leave its "
		"middle; keep the finding out if it is a chain hanging off a map's entry (the next of the same key), "
		"saying so.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CListByHand::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// The walks of every body of the analysed files but the tests' and
// BaseLib's, then a finding for each field walked, at its first walk.
//
//////////////////////////////////////////////////////////////////////////
void CListByHand::Inspect(CAnalysis* pcAnalysis)
{
	SCPPIndexBody*		psBody;
	SCPPIndexStatement*	psStatement;
	SListByHandWalk*	psWalk;
	CChars				szMessage;
	size				i;

	mpcAnalysis = pcAnalysis;
	mpcBodies = pcAnalysis->GetIndex()->GetBodies();
	masWalks.Init();
	for (i = 0; i < mpcBodies->NumBodies(); i++)
	{
		psBody = mpcBodies->GetBody(i);
		if (!pcAnalysis->IsAnalysedBody(psBody) || CAnalysis::HasPathPart(pcAnalysis->GetIndex()->GetFileName(psBody->uiFile), "BaseLib", true))
		{
			continue;
		}
		InspectBody(i);
	}

	for (i = 0; i < masWalks.NumElements(); i++)
	{
		psWalk = masWalks.Get(i);
		psBody = mpcBodies->GetBody(psWalk->uiBody);
		psStatement = psBody->masStatements.Get(psWalk->uiStatement);
		szMessage.Init();
		szMessage.Append(psBody->szName.Text());
		szMessage.Append(" walks a list by hand along ");
		szMessage.Append(mpcBodies->GetText(psWalk->iField));
		if (psWalk->uiWalks > 1)
		{
			szMessage.Append(" (");
			szMessage.Append(psWalk->uiWalks);
			szMessage.Append(" loops walk it)");
		}
		szMessage.Append(".  A CArrayTemplatePtr does it if the list is only added to, a CLinkedListTemplate if elements leave its middle (BaseLib's Choosing a Collection).  Use one, or keep the finding out if the list is a chain hanging off a map's entry (the next of the same key), saying so.");
		mpcAnalysis->AddStatementFinding(this, psBody, psStatement, szMessage.Text());
		szMessage.Kill();
	}
	masWalks.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each "p = p -> f" in the body inside a for or while statement, f a
// sibling's field: a walk along f, at the innermost such loop.
//
//////////////////////////////////////////////////////////////////////////
void CListByHand::InspectBody(size uiBody)
{
	SCPPIndexBody*	psBody;
	int32			i;
	int32			iPointer;
	size			uiLoop;

	psBody = mpcBodies->GetBody(uiBody);
	for (i = 0; i + 4 < (int32)psBody->maiTokens.NumElements(); i++)
	{
		iPointer = psBody->maiTokens.GetValue((size)i);
		if (!IsCPPNameStart(mpcBodies->GetText(iPointer)[0]) || !mpcBodies->IsFixedToken(psBody, i + 1, "=") || (psBody->maiTokens.GetValue((size)(i + 2)) != iPointer) || !mpcBodies->IsFixedToken(psBody, i + 3, "->"))
		{
			continue;
		}
		if (mpcBodies->IsFixedToken(psBody, i - 1, ".") || mpcBodies->IsFixedToken(psBody, i - 1, "->") || mpcBodies->IsFixedToken(psBody, i + 5, "(") || mpcBodies->IsFixedToken(psBody, i + 5, "->") || mpcBodies->IsFixedToken(psBody, i + 5, ".") || mpcBodies->IsFixedToken(psBody, i + 5, "[") ||
			!IsSiblingField(mpcBodies->GetText(psBody->maiTokens.GetValue((size)(i + 4)))))
		{
			continue;
		}
		uiLoop = FindLoop(psBody, i);
		if (uiLoop != ARRAY_ELEMENT_NOT_FOUND)
		{
			AddWalk(psBody->maiTokens.GetValue((size)(i + 4)), uiBody, uiLoop);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The walk along iField at the loop uiStatement of the body uiBody:
// counted with the field's others, and kept as its place if it is the
// first in the files' order.
//
//////////////////////////////////////////////////////////////////////////
void CListByHand::AddWalk(int32 iField, size uiBody, size uiStatement)
{
	SListByHandWalk*	psWalk;
	size				i;

	for (i = 0; i < masWalks.NumElements(); i++)
	{
		psWalk = masWalks.Get(i);
		if (psWalk->iField == iField)
		{
			psWalk->uiWalks++;
			if (IsEarlier(uiBody, uiStatement, psWalk))
			{
				psWalk->uiBody = uiBody;
				psWalk->uiStatement = uiStatement;
			}
			return;
		}
	}
	psWalk = masWalks.Add();
	psWalk->iField = iField;
	psWalk->uiBody = uiBody;
	psWalk->uiStatement = uiStatement;
	psWalk->uiWalks = 1;
}


//////////////////////////////////////////////////////////////////////////
//
// The fewest-token for or while statement of the body holding the token
// iToken, or ARRAY_ELEMENT_NOT_FOUND.
//
//////////////////////////////////////////////////////////////////////////
size CListByHand::FindLoop(SCPPIndexBody* psBody, int32 iToken)
{
	SCPPIndexStatement*	psStatement;
	SCPPIndexStatement*	psInnermost;
	size				uiInnermost;
	size				i;

	psInnermost = NULL;
	uiInnermost = ARRAY_ELEMENT_NOT_FOUND;
	for (i = 0; i < psBody->masStatements.NumElements(); i++)
	{
		psStatement = psBody->masStatements.Get(i);
		if ((psStatement->iFirst > iToken) || (iToken > psStatement->iLast) || (!mpcBodies->IsFixedToken(psBody, psStatement->iFirst, "for") && !mpcBodies->IsFixedToken(psBody, psStatement->iFirst, "while")))
		{
			continue;
		}
		if ((psInnermost == NULL) || (psStatement->iLast - psStatement->iFirst < psInnermost->iLast - psInnermost->iFirst))
		{
			psInnermost = psStatement;
			uiInnermost = i;
		}
	}
	return uiInnermost;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the loop uiStatement of the body uiBody comes before the walk's
// place: by file name, then line, then column.
//
//////////////////////////////////////////////////////////////////////////
bool CListByHand::IsEarlier(size uiBody, size uiStatement, SListByHandWalk* psWalk)
{
	SCPPIndexBody*		psBody;
	SCPPIndexBody*		psOtherBody;
	SCPPIndexStatement*	psStatement;
	SCPPIndexStatement*	psOther;

	psBody = mpcBodies->GetBody(uiBody);
	psOtherBody = mpcBodies->GetBody(psWalk->uiBody);
	psStatement = psBody->masStatements.Get(uiStatement);
	psOther = psOtherBody->masStatements.Get(psWalk->uiStatement);
	return CAnalysis::ComparePlaces(mpcAnalysis->GetIndex()->GetFileName(psBody->uiFile), psStatement->iLine, psStatement->iColumn,
									mpcAnalysis->GetIndex()->GetFileName(psOtherBody->uiFile), psOther->iLine, psOther->iColumn) < 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a field's name says it points at the next or previous element
// of a list: Next or Prev in it, or starting next or prev (psNext,
// mpcPrevious, next).  mpcParent, mpcOuter and mpOwner climb a tree.
//
//////////////////////////////////////////////////////////////////////////
bool CListByHand::IsSiblingField(const char* szField)
{
	return (strstr(szField, "Next") != NULL) || (strstr(szField, "Prev") != NULL) || (FindPrefixInList(szField, gaszListByHandSiblingStarts) != ARRAY_ELEMENT_NOT_FOUND);
}


