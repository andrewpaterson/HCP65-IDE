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
#include "Analysis.h"
#include "ClassCohesion.h"


//The names of the functions that start and end an object, and their like: each uses every field, so joins every
//group.  A function whose name starts with one is left out.
static const char* gaszClassCohesionLifecycle[] = { "Init", "Kill", "Reset", "Class", "Free", "Save", "Load", "Clear", "Dump", "Validate", NULL };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CClassCohesion::GetName(void)
{
	return "ClassCohesion";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CClassCohesion::GetFinds(void)
{
	return "A class of 40 member functions or more that fall into three groups or more of three or more using no "
		"field in common and not calling each other (LCOM4), the second largest of five or more.  A field more "
		"than 15% of them use, and the functions starting and ending the object (`#!text Init`, `#!text Kill`, "
		"`#!text Reset` and their like), are left out first.  The finding names the largest groups.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CClassCohesion::GetDo(void)
{
	return "Each group may be a class of its own (Extract Class).";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CClassCohesion::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// A class's functions, if it has CLASS_COHESION_FEWEST_MEMBERS or more,
// joined by the fields they use and their calls of each other, then its
// groups reported.
//
//////////////////////////////////////////////////////////////////////////
void CClassCohesion::InspectClass(SClassBodies* psClass)
{
	SCohesionGraph	sGraph;

	if (psClass->NumBodies() < CLASS_COHESION_FEWEST_MEMBERS)
	{
		return;
	}
	sGraph.cNodes.Init();
	sGraph.aiParent.Init();
	sGraph.aiJoined.Init();
	sGraph.aiFields.Init();
	sGraph.aiCounts.Init();
	sGraph.aiOwners.Init();

	AddNodes(psClass, &sGraph);
	CountFields(psClass, &sGraph);
	Join(psClass, &sGraph);
	Report(psClass, &sGraph);

	sGraph.aiOwners.Kill();
	sGraph.aiCounts.Kill();
	sGraph.aiFields.Kill();
	sGraph.aiJoined.Kill();
	sGraph.aiParent.Kill();
	sGraph.cNodes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A node for each function's name, but the lifecycle's.
//
//////////////////////////////////////////////////////////////////////////
void CClassCohesion::AddNodes(SClassBodies* psClass, SCohesionGraph* psGraph)
{
	SCPPIndexBody*	psBody;
	const char*		szName;
	size			i;
	int32			iNode;

	for (i = 0; i < psClass->NumBodies(); i++)
	{
		psBody = psClass->GetBody(i);
		szName = CClassBodies::GetLocalName(psBody);
		if (IsLifecycle(psBody) || (psGraph->cNodes.Get(szName, -1) != -1))
		{
			continue;
		}
		iNode = (int32)psGraph->aiParent.NumElements();
		psGraph->cNodes.Put(szName, iNode);
		psGraph->aiParent.Add(iNode);
		psGraph->aiJoined.Add(0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many of the functions (their bodies, an overload's each) use each
// field.
//
//////////////////////////////////////////////////////////////////////////
void CClassCohesion::CountFields(SClassBodies* psClass, SCohesionGraph* psGraph)
{
	SCPPIndexBody*	psBody;
	CArrayInt		aiUsed;
	size			i;
	size			j;
	size			uiField;
	int32			iToken;

	aiUsed.Init();
	for (i = 0; i < psClass->NumBodies(); i++)
	{
		psBody = psClass->GetBody(i);
		if (IsLifecycle(psBody))
		{
			continue;
		}
		aiUsed.ReInit();
		for (j = 0; j < psBody->maiTokens.NumElements(); j++)
		{
			iToken = psBody->maiTokens.GetValue(j);
			if (IsFieldToken(iToken))
			{
				aiUsed.AddIfUnique(iToken);
			}
		}
		for (j = 0; j < aiUsed.NumElements(); j++)
		{
			uiField = psGraph->aiFields.Find(aiUsed.GetValue(j));
			if (uiField == ARRAY_ELEMENT_NOT_FOUND)
			{
				psGraph->aiFields.Add(aiUsed.GetValue(j));
				psGraph->aiCounts.Add(1);
				psGraph->aiOwners.Add(-1);
			}
			else
			{
				psGraph->aiCounts.SetValue(uiField, psGraph->aiCounts.GetValue(uiField) + 1);
			}
		}
	}
	aiUsed.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each function joined to the last before it that used one of its
// fields (not a hub), and to each of the class's functions it calls (a
// name and a ( not after . or ->).
//
//////////////////////////////////////////////////////////////////////////
void CClassCohesion::Join(SClassBodies* psClass, SCohesionGraph* psGraph)
{
	SCPPIndexBody*	psBody;
	size			i;
	size			j;
	size			uiField;
	size			uiFunctions;
	int32			iNode;
	int32			iOther;
	int32			iToken;
	const char*		szPrevious;

	uiFunctions = 0;
	for (i = 0; i < psClass->NumBodies(); i++)
	{
		if (!IsLifecycle(psClass->GetBody(i)))
		{
			uiFunctions++;
		}
	}
	for (i = 0; i < psClass->NumBodies(); i++)
	{
		psBody = psClass->GetBody(i);
		iNode = psGraph->cNodes.Get(CClassBodies::GetLocalName(psBody), -1);
		if (iNode == -1)
		{
			continue;
		}
		for (j = 0; j < psBody->maiTokens.NumElements(); j++)
		{
			iToken = psBody->maiTokens.GetValue(j);
			if (IsFieldToken(iToken))
			{
				uiField = psGraph->aiFields.Find(iToken);
				if (psGraph->aiCounts.GetValue(uiField) * 100 > (int)(CLASS_COHESION_HUB_PERCENT * uiFunctions))
				{
					continue;
				}
				psGraph->aiJoined.SetValue((size)iNode, 1);
				iOther = psGraph->aiOwners.GetValue(uiField);
				if (iOther != -1)
				{
					Union(&psGraph->aiParent, iNode, iOther);
				}
				psGraph->aiOwners.SetValue(uiField, iNode);
			}
			else if (((iToken & CPP_BODY_TOKEN_KIND_MASK) == CPPBT_Fixed) && (j + 1 < psBody->maiTokens.NumElements()) && (StringCompare(mpcBodies->GetText(psBody->maiTokens.GetValue(j + 1)), "(") == 0))
			{
				szPrevious = (j > 0) ? mpcBodies->GetText(psBody->maiTokens.GetValue(j - 1)) : "";
				iOther = psGraph->cNodes.Get(mpcBodies->GetText(iToken), -1);
				if ((iOther != -1) && (iOther != iNode) && (StringCompare(szPrevious, ".") != 0) && (StringCompare(szPrevious, "->") != 0))
				{
					psGraph->aiJoined.SetValue((size)iNode, 1);
					psGraph->aiJoined.SetValue((size)iOther, 1);
					Union(&psGraph->aiParent, iNode, iOther);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The class, when CLASS_COHESION_FEWEST_GROUPS groups or more of joined
// functions have CLASS_COHESION_FEWEST_IN_GROUP or more, the second
// largest CLASS_COHESION_FEWEST_IN_SECOND or more (one job, with AddX,
// NumX and GetX over a collection beside it, isn't jobs to split): the
// largest named, and the hubs left out.
//
//////////////////////////////////////////////////////////////////////////
void CClassCohesion::Report(SClassBodies* psClass, SCohesionGraph* psGraph)
{
	CArrayInt		aiSizes;	//By node: its group's size, at the group's root.
	CArrayInt		aiRoots;	//The groups counted, largest first.
	SCPPIndexBody*	psBody;
	CChars			szMessage;
	size			i;
	size			j;
	size			k;
	size			uiNamed;
	size			uiNodes;
	int32			iRoot;
	int32			iNode;
	size			uiFunctions;

	uiNodes = psGraph->aiParent.NumElements();
	aiSizes.Init();
	aiSizes.GrowToAtLeastNumElements(uiNodes, true, 0);
	for (i = 0; i < uiNodes; i++)
	{
		if (psGraph->aiJoined.GetValue(i))
		{
			iRoot = FindRoot(&psGraph->aiParent, (int32)i);
			(*aiSizes.Get((size)iRoot))++;
		}
	}
	aiRoots.Init();
	for (i = 0; i < uiNodes; i++)
	{
		if (aiSizes.GetValue(i) < CLASS_COHESION_FEWEST_IN_GROUP)
		{
			continue;
		}
		for (j = 0; (j < aiRoots.NumElements()) && (aiSizes.GetValue((size)aiRoots.GetValue(j)) >= aiSizes.GetValue(i)); j++)
		{
		}
		aiRoots.InsertAt((int)i, j);
	}
	if ((aiRoots.NumElements() >= CLASS_COHESION_FEWEST_GROUPS) && (aiSizes.GetValue((size)aiRoots.GetValue(1)) >= CLASS_COHESION_FEWEST_IN_SECOND))
	{
		uiFunctions = psClass->NumBodies();
		szMessage.Init(psClass->szClass.Text());
		szMessage.Append("'s ");
		szMessage.Append((int32)uiFunctions);
		szMessage.Append(" member functions fall into ");
		szMessage.Append((int32)aiRoots.NumElements());
		szMessage.Append(" groups that use no field in common and don't call each other: ");
		for (j = 0; (j < aiRoots.NumElements()) && (j < CLASS_COHESION_NAMED_GROUPS); j++)
		{
			if (j > 0)
			{
				szMessage.Append("; ");
			}
			iRoot = aiRoots.GetValue(j);
			szMessage.Append(aiSizes.GetValue((size)iRoot));
			szMessage.Append(" (");
			uiNamed = 0;
			for (k = 0; k < psClass->NumBodies(); k++)
			{
				psBody = psClass->GetBody(k);
				iNode = psGraph->cNodes.Get(CClassBodies::GetLocalName(psBody), -1);
				if ((iNode == -1) || !psGraph->aiJoined.GetValue((size)iNode) || (FindRoot(&psGraph->aiParent, iNode) != iRoot) || (psGraph->aiJoined.GetValue((size)iNode) == 2))
				{
					continue;
				}
				psGraph->aiJoined.SetValue((size)iNode, 2);
				if (uiNamed == CLASS_COHESION_NAMED_MEMBERS)
				{
					szMessage.Append(", ...");
					break;
				}
				if (uiNamed > 0)
				{
					szMessage.Append(", ");
				}
				szMessage.Append(CClassBodies::GetLocalName(psBody));
				uiNamed++;
			}
			szMessage.Append(")");
		}
		if (aiRoots.NumElements() > CLASS_COHESION_NAMED_GROUPS)
		{
			szMessage.Append("; and ");
			szMessage.Append((int32)(aiRoots.NumElements() - CLASS_COHESION_NAMED_GROUPS));
			szMessage.Append(" more");
		}
		szMessage.Append(".  Each group may be a class of its own (Extract Class).");
		CClassBodies::AddFinding(mpcAnalysis, this, psClass, szMessage.Text());
		szMessage.Kill();
	}
	aiRoots.Kill();
	aiSizes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CClassCohesion::IsLifecycle(SCPPIndexBody* psBody)
{
	return IsLifecycleName(CClassBodies::GetLocalName(psBody));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a function named szName (its own name, no scope) starts or ends
// an object's life, or saves, loads, clears or dumps it: a function every
// field's change reaches (Init, KillChildren, Load).
//
//////////////////////////////////////////////////////////////////////////
bool CClassCohesion::IsLifecycleName(const char* szName)
{
	return FindPrefixInList(szName, gaszClassCohesionLifecycle) != ARRAY_ELEMENT_NOT_FOUND;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CClassCohesion::IsFieldToken(int32 iToken)
{
	return ((iToken & CPP_BODY_TOKEN_KIND_MASK) == CPPBT_Fixed) && CAnalysis::IsFieldName(mpcBodies->GetText(iToken));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CClassCohesion::FindRoot(CArrayInt* paiParent, int32 iNode)
{
	int32	iParent;

	for (;;)
	{
		iParent = paiParent->GetValue((size)iNode);
		if (iParent == iNode)
		{
			return iNode;
		}
		paiParent->SetValue((size)iNode, paiParent->GetValue((size)iParent));
		iNode = iParent;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClassCohesion::Union(CArrayInt* paiParent, int32 iNode, int32 iOther)
{
	paiParent->SetValue((size)FindRoot(paiParent, iNode), FindRoot(paiParent, iOther));
}
