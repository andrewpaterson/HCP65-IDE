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
#include <stdlib.h>
#include <string.h>
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/PointerFunctions.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/TextFile.h"
#include "BaseLib/TextNavigation.h"
#include "CppCompilerLib/CPPSymbol.h"
#include "IndexLib/WorkspaceIndex.h"
#include "ClassBodies.h"
#include "UnusedStaticFunction.h"
#include "DuplicatedCode.h"
#include "RepeatedValueSet.h"
#include "EnumFactScatter.h"
#include "HelperBypassed.h"
#include "UnusedLocal.h"
#include "UnusedParameter.h"
#include "UnusedPrivateMember.h"
#include "UnusedLibraryFunction.h"
#include "DeadCluster.h"
#include "ForwardingFunction.h"
#include "ConstantParameter.h"
#include "ConstantResult.h"
#include "SingleImplementation.h"
#include "NeverOverriddenVirtual.h"
#include "TemplateOneInstantiation.h"
#include "RedundantDeclaration.h"
#include "UnreachableCode.h"
#include "SelfAssignment.h"
#include "RedundantExpression.h"
#include "IdenticalBranches.h"
#include "AssignmentInCondition.h"
#include "BitwiseLogicalMix.h"
#include "SimplifyBooleanReturn.h"
#include "NoEffectStatement.h"
#include "SuspiciousMemset.h"
#include "IntegerWidth.h"
#include "UninitialisedLocal.h"
#include "KillPaths.h"
#include "DeadStore.h"
#include "SwallowedError.h"
#include "IgnoredResult.h"
#include "UnguardedParameter.h"
#include "UnboundedIndex.h"
#include "UnboundedFormat.h"
#include "TerminatorRoom.h"
#include "AllocationSizeArithmetic.h"
#include "SizeofPointer.h"
#include "StubBody.h"
#include "ShadowedName.h"
#include "CheckAfterUse.h"
#include "IntegerDivisionToFloat.h"
#include "UnnecessaryCast.h"
#include "RedundantCondition.h"
#include "SwappedArguments.h"
#include "TautologicalAssert.h"
#include "TestWithoutAssert.h"
#include "NameVariantPair.h"
#include "DeadOption.h"
#include "UnusedField.h"
#include "UnusedEnumerator.h"
#include "UnusedResult.h"
#include "FieldNeverWrittenAfterInit.h"
#include "LongParameterList.h"
#include "HiddenArgumentMember.h"
#include "DataClump.h"
#include "StringDispatch.h"
#include "NearDuplicate.h"
#include "CloneInconsistency.h"
#include "RepeatedExpression.h"
#include "RepeatedPattern.h"
#include "HandLoop.h"
#include "WordInList.h"
#include "CharacterTest.h"
#include "MallocObject.h"
#include "ScratchArray.h"
#include "ListByHand.h"
#include "NotForNewCode.h"
#include "UndescribedMethod.h"
#include "TransientMark.h"
#include "FacilityCopy.h"
#include "ClassCohesion.h"
#include "LargeClass.h"
#include "LongFunction.h"
#include "OptionalCollaborator.h"
#include "RepeatedBranch.h"
#include "ClassFieldsMissing.h"
#include "MemberPrefix.h"
#include "HouseCalls.h"
#include "SupersededCall.h"
#include "ObjectRules.h"
#include "InitKillMembers.h"
#include "InspectionProfile.h"
#include "MemberNotInitialised.h"
#include "ByValueParameter.h"
#include "NamingConvention.h"
#include "ParameterPrefix.h"
#include "CoChange.h"
#include "FeatureEnvy.h"
#include "PlanReference.h"
#include "BaseKnowsDerived.h"
#include "LookupDowncast.h"
#include "InconsistentDeclarationParameterName.h"
#include "VirtualNearMiss.h"
#include "StaleCommentName.h"
#include "HeaderIncludeCycle.h"
#include "LayerViolation.h"
#include "IncludeHygiene.h"
#include "ThreadRoleInspection.h"
#include "SharedPool.h"
#include "LockConsistency.h"
#include "SourceLines.h"
#include "ChangedLines.h"
#include "ChangeHistory.h"
#include "IndexLib/SourceText.h"
#include "Analysis.h"
#include "ProjectLayers.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int CompareInspectionNames(const void* pvLeft, const void* pvRight)
{
	return StringInsensitiveCompare((*(CInspection**)pvLeft)->GetName(), (*(CInspection**)pvRight)->GetName());
}


//////////////////////////////////////////////////////////////////////////
//
// Findings in order of file, line, column and check.
//
//////////////////////////////////////////////////////////////////////////
static int CompareInspectionFindings(const void* pvLeft, const void* pvRight)
{
	SInspectionFinding*	psLeft;
	SInspectionFinding*	psRight;
	int					iCompare;

	psLeft = (SInspectionFinding*)pvLeft;
	psRight = (SInspectionFinding*)pvRight;
	iCompare = CompareSourcePlaces(psLeft->szFile.Text(), psLeft->iLine, psLeft->iColumn, psRight->szFile.Text(), psRight->iLine, psRight->iColumn);
	return (iCompare != 0) ? iCompare : StringCompare(psLeft->szName, psRight->szName);
}


//////////////////////////////////////////////////////////////////////////
//
// The analysis of pcIndex's files under szRoot (every file if it is NULL
// or empty).  It has no checks until AddInspections or AddInspection.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::Init(CCPPIndex* pcIndex, const char* szRoot)
{
	mpcIndex = pcIndex;
	mszRoot.Init(szRoot ? szRoot : "");
	if (!mszRoot.Empty() && !mszRoot.EndsWith('/') && !mszRoot.EndsWith('\\'))
	{
		mszRoot.Append('/');
	}
	mapcInspections.Init();
	masFindings.Init();
	maiSuppressed.Init();
	maszUnparsed.Init();
	mcUnparsedNames.Init();
	mbUnparsedNames = false;
	mcLeftOut.Init();
	mcConditionalNames.Init();
	mbConditionalNames = false;
	mcLeftOutConditional.Init();
	mcProgramFiles.Init();
	maszItems.Init();
	mpcWorkspace = NULL;
	mpcTexts = NULL;
	mpcIncludeGraph = NULL;
	mpcProjectLayers = NULL;
	mpcChanged = NULL;
	mfRunGit = NULL;
	maszRepositories.Init();
	mpcHistory = NULL;
	mpcProfile = NULL;
	maiOff.Init();
	mbOffToo = false;
	miCancelled = 0;
	miInspected = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::Kill(void)
{
	size			i;
	CInspection*	pcInspection;

	maiOff.Kill();
	SafeKill(mpcProfile);
	SafeKill(mpcHistory);
	maszRepositories.Kill();
	SafeKill(mpcProjectLayers);
	SafeKill(mpcIncludeGraph);
	mcProgramFiles.Kill();
	maszItems.Kill();
	mcLeftOutConditional.Kill();
	mcConditionalNames.Kill();
	mcLeftOut.Kill();
	mcUnparsedNames.Kill();
	maszUnparsed.Kill();
	maiSuppressed.Kill();
	KillInspectionFindings(&masFindings);
	for (i = 0; i < mapcInspections.NumElements(); i++)
	{
		pcInspection = mapcInspections.GetPtr(i);
		SafeKill(pcInspection);
	}
	mapcInspections.Kill();
	mszRoot.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every check the Analyse command runs, or only the one named szOnly.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::AddInspections(const char* szOnly)
{
	CInspection*	apcInspections[101];
	size			i;

	apcInspections[0] = NewMalloc<CUnusedStaticFunction>();
	apcInspections[1] = NewMalloc<CDuplicatedCode>();
	apcInspections[2] = NewMalloc<CRepeatedValueSet>();
	apcInspections[3] = NewMalloc<CEnumFactScatter>();
	apcInspections[4] = NewMalloc<CHelperBypassed>();
	apcInspections[5] = NewMalloc<CUnusedLocal>();
	apcInspections[6] = NewMalloc<CUnusedParameter>();
	apcInspections[7] = NewMalloc<CUnusedPrivateMember>();
	apcInspections[8] = NewMalloc<CUnusedFunction>();
	apcInspections[9] = NewMalloc<CUnusedLibraryFunction>();
	apcInspections[10] = NewMalloc<CDeadCluster>();
	apcInspections[11] = NewMalloc<CForwardingFunction>();
	apcInspections[12] = NewMalloc<CConstantParameter>();
	apcInspections[13] = NewMalloc<CConstantResult>();
	apcInspections[14] = NewMalloc<CSingleImplementation>();
	apcInspections[15] = NewMalloc<CNeverOverriddenVirtual>();
	apcInspections[16] = NewMalloc<CTemplateOneInstantiation>();
	apcInspections[17] = NewMalloc<CRedundantDeclaration>();
	apcInspections[18] = NewMalloc<CUnreachableCode>();
	apcInspections[19] = NewMalloc<CNameVariantPair>();
	apcInspections[20] = NewMalloc<CDeadOption>();
	apcInspections[21] = NewMalloc<CUnusedField>();
	apcInspections[22] = NewMalloc<CUnusedEnumerator>();
	apcInspections[23] = NewMalloc<CUnusedResult>();
	apcInspections[24] = NewMalloc<CFieldNeverWrittenAfterInit>();
	apcInspections[25] = NewMalloc<CLongParameterList>();
	apcInspections[26] = NewMalloc<CHiddenArgumentMember>();
	apcInspections[27] = NewMalloc<CDataClump>();
	apcInspections[28] = NewMalloc<CStringDispatch>();
	apcInspections[29] = NewMalloc<CNearDuplicate>();
	apcInspections[30] = NewMalloc<CCloneInconsistency>();
	apcInspections[31] = NewMalloc<CRepeatedExpression>();
	apcInspections[32] = NewMalloc<CRepeatedPattern>();
	apcInspections[33] = NewMalloc<CThreadRoleInspection>();
	apcInspections[34] = NewMalloc<CSharedPool>();
	apcInspections[35] = NewMalloc<CHandLoop>();
	apcInspections[36] = NewMalloc<CLockConsistency>();
	apcInspections[37] = NewMalloc<CInconsistentDeclarationParameterName>();
	apcInspections[38] = NewMalloc<CVirtualNearMiss>();
	apcInspections[39] = NewMalloc<CStaleCommentName>();
	apcInspections[40] = NewMalloc<CHeaderIncludeCycle>();
	apcInspections[41] = NewMalloc<CLayerViolation>();
	apcInspections[42] = NewMalloc<CIncludeHygiene>();
	apcInspections[43] = NewMalloc<CWordInList>();
	apcInspections[44] = NewMalloc<CCharacterTest>();
	apcInspections[45] = NewMalloc<CMallocObject>();
	apcInspections[46] = NewMalloc<CScratchArray>();
	apcInspections[47] = NewMalloc<CListByHand>();
	apcInspections[48] = NewMalloc<CNotForNewCode>();
	apcInspections[49] = NewMalloc<CFacilityCopy>();
	apcInspections[50] = NewMalloc<CBaseKnowsDerived>();
	apcInspections[51] = NewMalloc<CLookupDowncast>();
	apcInspections[52] = NewMalloc<CPlanReference>();
	apcInspections[53] = NewMalloc<CClassFieldsMissing>();
	apcInspections[54] = NewMalloc<CRepeatedBranch>();
	apcInspections[55] = NewMalloc<COptionalCollaborator>();
	apcInspections[56] = NewMalloc<CLongFunction>();
	apcInspections[57] = NewMalloc<CLargeClass>();
	apcInspections[58] = NewMalloc<CClassCohesion>();
	apcInspections[59] = NewMalloc<CMemberPrefix>();
	apcInspections[60] = NewMalloc<CHouseCalls>();
	apcInspections[61] = NewMalloc<CSupersededCall>();
	apcInspections[62] = NewMalloc<CObjectRules>();
	apcInspections[63] = NewMalloc<CInitKillMembers>();
	apcInspections[64] = NewMalloc<CMemberNotInitialised>();
	apcInspections[65] = NewMalloc<CByValueParameter>();
	apcInspections[66] = NewMalloc<CNamingConvention>();
	apcInspections[67] = NewMalloc<CCoChange>();
	apcInspections[68] = NewMalloc<CFeatureEnvy>();
	apcInspections[69] = NewMalloc<CParameterPrefix>();
	apcInspections[70] = NewMalloc<CSelfAssignment>();
	apcInspections[71] = NewMalloc<CRedundantExpression>();
	apcInspections[72] = NewMalloc<CIdenticalBranches>();
	apcInspections[73] = NewMalloc<CAssignmentInCondition>();
	apcInspections[74] = NewMalloc<CBitwiseLogicalMix>();
	apcInspections[75] = NewMalloc<CSimplifyBooleanReturn>();
	apcInspections[76] = NewMalloc<CNoEffectStatement>();
	apcInspections[77] = NewMalloc<CSuspiciousMemset>();
	apcInspections[78] = NewMalloc<CUnboundedFormat>();
	apcInspections[79] = NewMalloc<CTerminatorRoom>();
	apcInspections[80] = NewMalloc<CAllocationSizeArithmetic>();
	apcInspections[81] = NewMalloc<CSizeofPointer>();
	apcInspections[82] = NewMalloc<CStubBody>();
	apcInspections[83] = NewMalloc<CShadowedName>();
	apcInspections[84] = NewMalloc<CCheckAfterUse>();
	apcInspections[85] = NewMalloc<CIntegerDivisionToFloat>();
	apcInspections[86] = NewMalloc<CUnnecessaryCast>();
	apcInspections[87] = NewMalloc<CRedundantCondition>();
	apcInspections[88] = NewMalloc<CSwappedArguments>();
	apcInspections[89] = NewMalloc<CTautologicalAssert>();
	apcInspections[90] = NewMalloc<CTestWithoutAssert>();
	apcInspections[91] = NewMalloc<CIntegerWidth>();
	apcInspections[92] = NewMalloc<CUninitialisedLocal>();
	apcInspections[93] = NewMalloc<CKillPaths>();
	apcInspections[94] = NewMalloc<CDeadStore>();
	apcInspections[95] = NewMalloc<CSwallowedError>();
	apcInspections[96] = NewMalloc<CIgnoredResult>();
	apcInspections[97] = NewMalloc<CUnguardedParameter>();
	apcInspections[98] = NewMalloc<CUnboundedIndex>();
	apcInspections[99] = NewMalloc<CUndescribedMethod>();
	apcInspections[100] = NewMalloc<CTransientMark>();
	for (i = 0; i < 101; i++)
	{
		apcInspections[i]->Init();
		if ((szOnly == NULL) || (StringCompare(szOnly, apcInspections[i]->GetName()) == 0))
		{
			AddInspection(apcInspections[i]);
		}
		else
		{
			SafeKill(apcInspections[i]);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pcInspection, made with NewMalloc and initialised, is killed and freed
// with the analysis.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::AddInspection(CInspection* pcInspection)
{
	mapcInspections.Add(pcInspection);
	maiSuppressed.Add(0);
}


//////////////////////////////////////////////////////////////////////////
//
// A unit that didn't parse, listed in the summary.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::AddUnparsed(const char* szFileName)
{
	maszUnparsed.Add(szFileName);
}


//////////////////////////////////////////////////////////////////////////
//
// szFileName (a full path) is one of a program's in the solution: a
// project that isn't a library lists it.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::AddProgramFile(const char* szFileName)
{
	mcProgramFiles.Put(szFileName, 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The projects' items, code or not (plans, pages): the workspace's
// (CWorkspaceIndex::GetProjectFile), or without one those AddItem gave.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::AddItem(const char* szFileName)
{
	maszItems.Add(szFileName);
}


size CAnalysis::NumItems(void)
{
	return mpcWorkspace ? mpcWorkspace->NumProjectFiles() : maszItems.NumElements();
}


const char* CAnalysis::GetItem(size uiItem)
{
	return mpcWorkspace ? mpcWorkspace->GetProjectFile(uiItem) : maszItems.GetText(uiItem);
}


//////////////////////////////////////////////////////////////////////////
//
// Every name the units that didn't parse have, added to pcDest
// (initialised): what they do with a symbol isn't in the index.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::FindUnparsedNames(CMapStringInt* pcDest)
{
	CArrayChars		aszLines;
	size			i;
	size			j;
	const char*		sz;
	const char*		szStart;
	CChars			szName;

	for (i = 0; i < maszUnparsed.NumElements(); i++)
	{
		aszLines.Init();
		CSourceLines::Read(maszUnparsed.GetText(i), &aszLines);
		for (j = 0; j < aszLines.NumElements(); j++)
		{
			sz = aszLines.GetText(j);
			while (*sz != '\0')
			{
				if (!CTextNavigation::IsWordChar(*sz))
				{
					sz++;
					continue;
				}
				szStart = sz;
				while (CTextNavigation::IsWordChar(*sz))
				{
					sz++;
				}
				szName.Init(szStart, 0, (size)(sz - szStart));
				pcDest->Put(szName.Text(), 1);
				szName.Kill();
			}
		}
		aszLines.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a symbol a check found unused is named where the index doesn't
// see (and pcWith too, if given: a parameter with its function): in a
// unit that didn't parse, or in conditional code at a place the index has
// nothing for, which is code this configuration leaves out
// (FindConditionalNames).  What is there may use it, so an unused check
// asks this last, of what it would report, and leaves the symbol out.
// Each one left out is counted for the summary (NumLeftOut,
// NumLeftOutConditional; three functions defined and called in a unit
// that didn't parse, and one with its 13 calls inside "#ifdef _WIN32",
// were reported unused).
//
//////////////////////////////////////////////////////////////////////////
bool CAnalysis::IsNamedUnseen(CCPPIndexSymbol* pcSymbol, CCPPIndexSymbol* pcWith)
{
	if (maszUnparsed.NumElements() > 0)
	{
		if (!mbUnparsedNames)
		{
			FindUnparsedNames(&mcUnparsedNames);
			mbUnparsedNames = true;
		}
		if (IsUnseenName(&mcUnparsedNames, pcSymbol) && (!pcWith || IsUnseenName(&mcUnparsedNames, pcWith)))
		{
			mcLeftOut.Put(pcSymbol->mszKey.Text(), 1);
			return true;
		}
	}
	if (!mbConditionalNames)
	{
		FindConditionalNames(&mcConditionalNames);
		mbConditionalNames = true;
	}
	if (IsUnseenName(&mcConditionalNames, pcSymbol) && (!pcWith || IsUnseenName(&mcConditionalNames, pcWith)))
	{
		mcLeftOutConditional.Put(pcSymbol->mszKey.Text(), 1);
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcNames has the symbol's own name: a function's without its
// class or its parameters ("Add" of "CList<T>::Add(int)"), another's as
// GetLocalName gives it.
//
//////////////////////////////////////////////////////////////////////////
bool CAnalysis::IsUnseenName(CMapStringInt* pcNames, CCPPIndexSymbol* pcSymbol)
{
	CChars	szName;
	size	uiName;
	size	uiOpen;
	bool	bNamed;

	if (!IsCPPFunctionKind(pcSymbol->meKind))
	{
		return pcNames->Get(GetLocalName(pcSymbol), 0) == 1;
	}
	uiName = FindFunctionName(pcSymbol->mszKey.Text(), &uiOpen);
	szName.Init(pcSymbol->mszKey.Text(), uiName, uiOpen);
	bNamed = pcNames->Get(szName.Text(), 0) == 1;
	szName.Kill();
	return bNamed;
}


//////////////////////////////////////////////////////////////////////////
//
// Makes pszWord the word at sz, after any spaces and tabs.
//
//////////////////////////////////////////////////////////////////////////
static void ReadWordAfterBlanks(const char* sz, CChars* pszWord)
{
	while ((*sz == ' ') || (*sz == '\t'))
	{
		sz++;
	}
	pszWord->Init();
	while (CTextNavigation::IsWordChar(*sz))
	{
		pszWord->Append(*sz);
		sz++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every name in conditional code that the index has no place for, added
// to pcDest (initialised).  Conditional code is the lines inside an #if,
// #ifdef or #ifndef that isn't an include guard; where this configuration
// compiles them the index has their names, so a name it has no place for
// is, nearly always, in a part the configuration leaves out (the index
// doesn't keep which lines those were).  Comments and strings aren't
// read, nor the directives' own lines.  The files are the solution's
// projects' (SetWorkspace), or without a workspace the index's under the
// root.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::FindConditionalNames(CMapStringInt* pcDest)
{
	CArrayChars		aszLines;
	CArrayInt		aiGuards;
	CChars			szWord;
	const char*		szFileName;
	const char*		sz;
	const char*		szLine;
	const char*		szStart;
	size			uiFiles;
	size			uiFile;
	size			uiLine;
	size			uiOpen;
	bool			bComment;
	bool			bGuard;
	char			cQuote;

	uiFiles = mpcWorkspace ? mpcWorkspace->NumProjectFiles() : mpcIndex->NumFiles();
	for (uiFile = 0; uiFile < uiFiles; uiFile++)
	{
		if (IsCancelled())
		{
			return;
		}
		szFileName = mpcWorkspace ? mpcWorkspace->GetProjectFile(uiFile) : mpcIndex->GetFileName(uiFile);
		aszLines.Init();
		if ((!mpcWorkspace && !IsAnalysed(szFileName)) || !CSourceLines::Read(szFileName, &aszLines))
		{
			aszLines.Kill();
			continue;
		}
		aiGuards.Init();
		uiOpen = 0;
		bComment = false;
		for (uiLine = 0; uiLine < aszLines.NumElements(); uiLine++)
		{
			szLine = aszLines.GetText(uiLine);
			sz = szLine;
			while ((*sz == ' ') || (*sz == '\t'))
			{
				sz++;
			}
			if (!bComment && (*sz == '#'))
			{
				ReadWordAfterBlanks(sz + 1, &szWord);
				if (szWord.Equals("if") || szWord.Equals("ifdef") || szWord.Equals("ifndef"))
				{
					bGuard = szWord.Equals("ifndef") && IsIncludeGuard(&aszLines, uiLine, aiGuards.NumElements() == 0);
					aiGuards.Add(bGuard ? 1 : 0);
					uiOpen += bGuard ? 0 : 1;
				}
				else if (szWord.Equals("endif") && (aiGuards.NumElements() > 0))
				{
					uiOpen -= (aiGuards.GetValue(aiGuards.NumElements() - 1) == 1) ? 0 : 1;
					aiGuards.RemoveTail();
				}
				szWord.Kill();
				continue;
			}

			//The line's code: past comments and strings.  Read outside conditional code too, for a /* left open.
			while (*sz != '\0')
			{
				if (bComment)
				{
					bComment = !((sz[0] == '*') && (sz[1] == '/'));
					sz += bComment ? 1 : 2;
				}
				else if ((sz[0] == '/') && (sz[1] == '/'))
				{
					break;
				}
				else if ((sz[0] == '/') && (sz[1] == '*'))
				{
					bComment = true;
					sz += 2;
				}
				else if ((*sz == '"') || (*sz == '\''))
				{
					cQuote = *sz;
					for (sz++; (*sz != '\0') && (*sz != cQuote); sz++)
					{
						if ((sz[0] == '\\') && (sz[1] != '\0'))
						{
							sz++;
						}
					}
					sz += (*sz == cQuote) ? 1 : 0;
				}
				else if (CTextNavigation::IsWordChar(*sz))
				{
					szStart = sz;
					while (CTextNavigation::IsWordChar(*sz))
					{
						sz++;
					}
					if ((uiOpen > 0) && ((*szStart < '0') || (*szStart > '9')) && (mpcIndex->FindSymbolAt(szFileName, (int)uiLine, (int)(szStart - szLine)) == NULL))
					{
						szWord.Init(szStart, 0, (size)(sz - szStart));
						pcDest->Put(szWord.Text(), 1);
						szWord.Kill();
					}
				}
				else
				{
					sz++;
				}
			}
		}
		aiGuards.Kill();
		aszLines.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many symbols the unused checks left out for being named in a unit
// that didn't parse.
//
//////////////////////////////////////////////////////////////////////////
size CAnalysis::NumLeftOut(void)
{
	return mcLeftOut.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// How many they left out for being named in conditional code the index
// has no place in.
//
//////////////////////////////////////////////////////////////////////////
size CAnalysis::NumLeftOutConditional(void)
{
	return mcLeftOutConditional.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CAnalysis::IsProgramFile(const char* szFileName)
{
	return mcProgramFiles.Get(szFileName, 0) != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it knows any program's files: without, every file reads as a
// library's.
//
//////////////////////////////////////////////////////////////////////////
bool CAnalysis::HasProgramFiles(void)
{
	return mcProgramFiles.NumElements() > 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Run runs the checks where an .inspections file turns them off too: one
// asked for by name.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::RunOffToo(void) { mbOffToo = true; }


//////////////////////////////////////////////////////////////////////////
//
// Runs every check the .inspections files don't turn off, then takes out
// what a //noinspection comment suppresses.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::Run(void)
{
	size	i;

	ReadProfile();
	for (i = 0; i < mapcInspections.NumElements(); i++)
	{
		if (IsCancelled())
		{
			return;
		}
		if (!IsOff(i))
		{
			mapcInspections.GetPtr(i)->Inspect(this);
		}
		AtomicStore(&miInspected, (int32)(i + 1));
	}
	if (IsCancelled())
	{
		return;
	}
	masFindings.TimSort(CompareInspectionFindings);
	Suppress();
}


//////////////////////////////////////////////////////////////////////////
//
// The .inspections files over the files analysed, up to the root, and
// which checks they leave nothing to do.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::ReadProfile(void)
{
	size	i;

	mpcProfile = NewMalloc<CInspectionProfile>();
	mpcProfile->Init(mszRoot.Text(), mpcTexts);
	for (i = 0; i < mpcIndex->NumFiles(); i++)
	{
		if (IsAnalysed(mpcIndex->GetFileName(i)))
		{
			mpcProfile->AddFolders(mpcIndex->GetFileName(i));
		}
	}
	for (i = 0; i < mapcInspections.NumElements(); i++)
	{
		maiOff.Add((mbOffToo || mpcProfile->IsOnAnywhere(mapcInspections.GetPtr(i)->GetName())) ? 0 : 1);
	}
}
bool CAnalysis::IsOff(size uiInspection) { return (uiInspection < maiOff.NumElements()) && (maiOff.GetValue(uiInspection) != 0); }
CInspectionProfile* CAnalysis::GetProfile(void) { return mpcProfile; }


//////////////////////////////////////////////////////////////////////////
//
// From any thread: Run stops at its next check, and the long checks
// within their loops (IsCancelled), so within a fraction of a second.
// The findings of a cancelled run are partial: don't print them.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::Cancel(void)
{
	AtomicStore(&miCancelled, 1);
}


bool CAnalysis::IsCancelled(void) { return AtomicLoad(&miCancelled) != 0; }


//////////////////////////////////////////////////////////////////////////
//
// From any thread: how many of the checks (NumInspections) Run has
// finished.
//
//////////////////////////////////////////////////////////////////////////
size CAnalysis::NumInspected(void) { return (size)AtomicLoad(&miInspected); }
size CAnalysis::NumInspections(void) { return mapcInspections.NumElements(); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CCPPIndex* CAnalysis::GetIndex(void)
{
	return mpcIndex;
}


//////////////////////////////////////////////////////////////////////////
//
// The workspace the index was made from, and where its files' texts come
// from: the includes checks read the files' #includes as Optimise
// #includes does.  Without it they find nothing.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::SetWorkspace(CWorkspaceIndex* pcWorkspace, CWorkspaceFileTexts* pcTexts)
{
	mpcWorkspace = pcWorkspace;
	mpcTexts = pcTexts;
}


//////////////////////////////////////////////////////////////////////////
//
// Print shows only the findings on pcChanged's lines (NULL for all), and
// says how many those are; the summary's counts are still the whole
// run's.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::SetChanged(CChangedLines* pcChanged)
{
	mpcChanged = pcChanged;
}


CChangedLines* CAnalysis::GetChanged(void) { return mpcChanged; }
CWorkspaceIndex* CAnalysis::GetWorkspace(void) { return mpcWorkspace; }
CWorkspaceFileTexts* CAnalysis::GetFileTexts(void) { return mpcTexts; }


//////////////////////////////////////////////////////////////////////////
//
// The repositories paszRepositories' histories are read with fRunGit, as
// a check first asks for them (GetHistory).
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::SetHistory(FAnalysisRunGit fRunGit, CArrayChars* paszRepositories)
{
	mfRunGit = fRunGit;
	maszRepositories.ReInit();
	maszRepositories.Copy(paszRepositories);
}


//////////////////////////////////////////////////////////////////////////
//
// The functions the repositories' recent commits changed together
// (CChangeHistory), shared by the checks that ask; NULL if SetHistory
// wasn't called.  A repository git can't read adds nothing.
//
//////////////////////////////////////////////////////////////////////////
CChangeHistory* CAnalysis::GetHistory(void)
{
	CArrayChars	aszArguments;
	CChars		szLog;
	size		i;

	if ((mfRunGit == NULL) || (mpcHistory != NULL))
	{
		return mpcHistory;
	}
	mpcHistory = NewMalloc<CChangeHistory>();
	mpcHistory->Init();
	aszArguments.Init();
	CChangeHistory::AddLogArguments(&aszArguments);
	for (i = 0; i < maszRepositories.NumElements(); i++)
	{
		szLog.Init();
		if (mfRunGit(maszRepositories.GetText(i), &aszArguments, &szLog, NULL))
		{
			mpcHistory->AddLog(szLog.Text());
		}
		szLog.Kill();
	}
	aszArguments.Kill();
	return mpcHistory;
}


//////////////////////////////////////////////////////////////////////////
//
// Which file #includes which, shared by the includes checks; NULL without
// a workspace.
//
//////////////////////////////////////////////////////////////////////////
CIncludeGraph* CAnalysis::GetIncludeGraph(void)
{
	if (!mpcWorkspace || !mpcTexts)
	{
		return NULL;
	}
	if (!mpcIncludeGraph)
	{
		mpcIncludeGraph = NewMalloc<CIncludeGraph>();
		mpcIncludeGraph->InitHeld(mpcWorkspace, mpcTexts);
	}
	return mpcIncludeGraph;
}


//////////////////////////////////////////////////////////////////////////
//
// Which projects' files #include which's, shared by the checks that ask;
// NULL without a workspace.
//
//////////////////////////////////////////////////////////////////////////
CProjectLayers* CAnalysis::GetProjectLayers(void)
{
	if (!mpcWorkspace || !mpcTexts)
	{
		return NULL;
	}
	if (!mpcProjectLayers)
	{
		mpcProjectLayers = NewMalloc<CProjectLayers>();
		mpcProjectLayers->Init(this);
	}
	return mpcProjectLayers;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szFileName is under the root.  '/' and '\' are the same
// separator: on Windows the index's files have '\' and a repository's
// root (FindGitRoot) and the root's last separator '/'.
//
//////////////////////////////////////////////////////////////////////////
bool CAnalysis::IsAnalysed(const char* szFileName)
{
	const char*	szRoot;
	size		i;

	szRoot = mszRoot.Text();
	for (i = 0; i < mszRoot.Length(); i++)
	{
		if ((szFileName[i] != szRoot[i]) && (!IsPathSeparator(szFileName[i]) || !IsPathSeparator(szRoot[i])))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szFileName is in a ThirdParty folder: code the house didn't
// write and doesn't change, read for what it declares but never reported.
//
//////////////////////////////////////////////////////////////////////////
bool CAnalysis::IsThirdParty(const char* szFileName)
{
	return HasPathPart(szFileName, "ThirdParty", true);
}


//////////////////////////////////////////////////////////////////////////
//
// A finding of pcInspection at a place (from 0), if its file is under
// the root.  eFix is the refactoring that does what the message says to,
// to the symbol with the key szSymbol (several keys: a line each) and its
// parameter iParameter, from 0.  Returns it, NULL if its file isn't
// analysed or is third-party code (IsThirdParty), or a .inspections file
// turns the check off there.
//
//////////////////////////////////////////////////////////////////////////
SInspectionFinding* CAnalysis::AddFinding(CInspection* pcInspection, const char* szFileName, int32 iLine, int32 iColumn, const char* szMessage, EInspectionFix eFix, const char* szSymbol, int32 iParameter)
{
	SInspectionFinding*	psFinding;
	EInspectionState	eState;

	if (!IsAnalysed(szFileName) || IsThirdParty(szFileName))
	{
		return NULL;
	}
	eState = mpcProfile ? mpcProfile->GetState(pcInspection->GetName(), szFileName) : IPS_On;
	if ((eState == IPS_Off) && !mbOffToo)
	{
		return NULL;
	}
	eState = (eState == IPS_Off) ? IPS_On : eState;
	psFinding = masFindings.Add();
	psFinding->szFile.Init(szFileName);
	psFinding->iLine = iLine;
	psFinding->iColumn = iColumn;
	psFinding->eTier = CInspectionProfile::GetTier(eState, pcInspection->GetTier());
	psFinding->szName = pcInspection->GetName();
	psFinding->szMessage.Init(szMessage);
	psFinding->eFix = eFix;
	psFinding->szSymbol.Init(szSymbol ? szSymbol : "");
	psFinding->iParameter = iParameter;
	psFinding->szNewName.Init();
	psFinding->szStatements.Init();
	psFinding->iPairFile = -1;
	psFinding->iPairLine = 0;
	psFinding->iPairColumn = 0;
	psFinding->bSuppressed = false;
	return psFinding;
}


//////////////////////////////////////////////////////////////////////////
//
// Takes out the findings a //noinspection comment naming their check
// applies to: the index keeps each comment with the declaration or
// statement it applies to (CCPPIndex::GetSuppression), and a check that
// reads one itself says so in its finding (bSuppressed).
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::Suppress(void)
{
	size				i;
	SInspectionFinding*	psFinding;
	CMapStringInt		cFiles;
	size				uiInspection;

	cFiles.Init();
	for (i = 0; i < mpcIndex->NumFiles(); i++)
	{
		cFiles.Put(mpcIndex->GetFileName(i), (int32)i);
	}
	i = 0;
	while (i < masFindings.NumElements())
	{
		psFinding = masFindings.Get(i);
		if (IsSuppressed(psFinding, cFiles.Get(psFinding->szFile.Text(), -1)))
		{
			uiInspection = FindInspection(psFinding->szName);
			if (uiInspection < maiSuppressed.NumElements())
			{
				maiSuppressed.SetValue(uiInspection, maiSuppressed.GetValue(uiInspection) + 1);
			}
			RemoveFinding(i);
		}
		else
		{
			i++;
		}
	}
	cFiles.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A finding taken out, the rest staying in their order.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::RemoveFinding(size uiIndex)
{
	SInspectionFinding*	psFinding;

	psFinding = masFindings.Get(uiIndex);
	psFinding->szFile.Kill();
	psFinding->szMessage.Kill();
	psFinding->szSymbol.Kill();
	psFinding->szStatements.Kill();
	psFinding->szNewName.Kill();
	masFindings.RemoveAt(uiIndex, true);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a //noinspection comment keeps the finding out: one at its
// place (in iFile, the index's, -1 if the index hasn't it), or one at
// its pair's other place (SetFindingPair).
//
//////////////////////////////////////////////////////////////////////////
bool CAnalysis::IsSuppressed(SInspectionFinding* psFinding, int32 iFile)
{
	if (psFinding->bSuppressed || IsPlaceSuppressed(psFinding->szName, iFile, psFinding->iLine, psFinding->iColumn))
	{
		return true;
	}
	return IsPlaceSuppressed(psFinding->szName, psFinding->iPairFile, psFinding->iPairLine, psFinding->iPairColumn);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a //noinspection comment in iFile (the index's, -1 for none)
// names the check szName and applies to the declaration or statement
// the place iLine, iColumn is in.
//
//////////////////////////////////////////////////////////////////////////
bool CAnalysis::IsPlaceSuppressed(const char* szName, int32 iFile, int32 iLine, int32 iColumn)
{
	size					i;
	SCPPIndexSuppression*	psSuppression;

	if (iFile < 0)
	{
		return false;
	}
	for (i = 0; i < mpcIndex->NumSuppressions(); i++)
	{
		psSuppression = mpcIndex->GetSuppression(i);
		if ((psSuppression->uiFile != (uint32)iFile) || !NamesInclude(psSuppression->szNames.Text(), szName))
		{
			continue;
		}
		if (((iLine > psSuppression->iFirstLine) || ((iLine == psSuppression->iFirstLine) && (iColumn >= psSuppression->iFirstColumn))) &&
			((iLine < psSuppression->iLastLine) || ((iLine == psSuppression->iLastLine) && (iColumn <= psSuppression->iLastColumn))))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// How pcSymbol is used (ANALYSIS_USE_READ, ANALYSIS_USE_WRITE): its
// references, but those in the definition iExcept (a function's own
// recursive calls; -1 for none) and in documentation pages.  A write
// whose value is used (if (i++ > 3)) is a read too.
//
//////////////////////////////////////////////////////////////////////////
int CAnalysis::GetUses(CCPPIndexSymbol* pcSymbol, int32 iExcept)
{
	SCPPIndexLocation*	psLocation;
	size				i;
	int					iUses;

	iUses = 0;
	for (i = 0; i < pcSymbol->NumLocations(); i++)
	{
		psLocation = pcSymbol->GetLocation(i);
		if ((psLocation->uiRole != CPPIR_Reference) || (psLocation->uiUsage == CPPUT_Documentation) || ((iExcept >= 0) && (psLocation->iContainer == iExcept)))
		{
			continue;
		}
		if (psLocation->uiUsage == CPPUT_Write)
		{
			iUses |= (psLocation->uiFlags & CPPIF_WRITE_READ) ? (ANALYSIS_USE_WRITE | ANALYSIS_USE_READ) : ANALYSIS_USE_WRITE;
		}
		else
		{
			iUses |= ANALYSIS_USE_READ;
		}
	}
	return iUses;
}


//////////////////////////////////////////////////////////////////////////
//
// "  It is named only in front-end.md:124 and 1 more place: change the
// page with it.", if a documentation page names pcSymbol (szSubject is
// "It", or its name where the finding has several).  A page's reference
// isn't a use to GetUses, so the unused checks report the symbol; it is
// one to Safe Delete, which refuses: the finding says so, and the page is
// changed with the code or the symbol kept knowingly.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::AppendPages(CCPPIndex* pcIndex, CCPPIndexSymbol* pcSymbol, const char* szSubject, CChars* pszDest)
{
	SCPPIndexLocation*	psLocation;
	SCPPIndexLocation*	psFirst;
	const char*			szFileName;
	const char*			szPart;
	size				i;
	size				uiPlaces;

	psFirst = NULL;
	uiPlaces = 0;
	for (i = 0; i < pcSymbol->NumLocations(); i++)
	{
		psLocation = pcSymbol->GetLocation(i);
		if ((psLocation->uiRole == CPPIR_Reference) && (psLocation->uiUsage == CPPUT_Documentation))
		{
			psFirst = psFirst ? psFirst : psLocation;
			uiPlaces++;
		}
	}
	if (!psFirst)
	{
		return;
	}
	szFileName = pcIndex->GetFileName(psFirst->uiFile);
	for (szPart = szFileName; *szPart != '\0'; szPart++)
	{
		if (IsPathSeparator(*szPart))
		{
			szFileName = szPart + 1;
		}
	}
	pszDest->Append("  ")->Append(szSubject)->Append(" is named only in ")->Append(szFileName)->Append(':')->Append(psFirst->iLine + 1);
	if (uiPlaces > 1)
	{
		pszDest->Append(" and ")->Append((int32)(uiPlaces - 1))->Append((uiPlaces == 2) ? " more place" : " more places");
	}
	pszDest->Append(": change the page with it.");
}


//////////////////////////////////////////////////////////////////////////
//
// A local's or a parameter's name: the end of its key, "@A.cpp:3:9:iCount".
//
//////////////////////////////////////////////////////////////////////////
const char* CAnalysis::GetLocalName(CCPPIndexSymbol* pcSymbol)
{
	const char*	szName;

	szName = strrchr(pcSymbol->mszKey.Text(), ':');
	return szName ? szName + 1 : pcSymbol->mszKey.Text();
}


//////////////////////////////////////////////////////////////////////////
//
// Where a function's key ("CList<T>::Add(int, char*)") has its name, after
// its class's, and its parameters' bracket (*puiOpen).
//
//////////////////////////////////////////////////////////////////////////
size CAnalysis::FindFunctionName(const char* szKey, size* puiOpen)
{
	size	ui;
	size	uiName;
	int		iDepth;

	iDepth = 0;
	uiName = 0;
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
			uiName = ui + 2;
			ui++;
		}
		else if ((iDepth == 0) && (szKey[ui] == '('))
		{
			break;
		}
	}
	*puiOpen = ui;
	return uiName;
}


//////////////////////////////////////////////////////////////////////////
//
// Inits pszName with the name a function's key has, without its class or
// its parameters ("Add").  The caller kills it.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::InitFunctionName(CChars* pszName, const char* szKey)
{
	size	uiName;
	size	uiOpen;

	uiName = FindFunctionName(szKey, &uiOpen);
	pszName->Init(szKey, uiName, uiOpen);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcFunction overrides or is overridden: a call through its base
// is a call of it.
//
//////////////////////////////////////////////////////////////////////////
bool CAnalysis::IsOverride(CCPPIndex* pcIndex, CCPPIndexSymbol* pcFunction)
{
	CArrayInt	aiOverrides;
	bool		bOverrides;

	aiOverrides.Init();
	bOverrides = pcIndex->FindOverrides(pcFunction, &aiOverrides);
	aiOverrides.Kill();
	return bOverrides;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the member function szKey is a constructor, a destructor or an
// operator: one made private to forbid it (copying, assigning, deleting),
// or that is called without its name.
//
//////////////////////////////////////////////////////////////////////////
bool CAnalysis::IsSpecialMember(const char* szKey)
{
	size		ui;
	size		uiStart;
	size		uiEnd;
	size		uiClass;
	size		uiClassEnd;
	int			iDepth;

	//The key is the class's, then ::, then the name and parameters: "CList<T>::CList(int)".  Each part's name ends
	//at its template arguments.
	iDepth = 0;
	uiStart = 0;
	uiEnd = 0;
	uiClass = 0;
	uiClassEnd = 0;
	for (ui = 0; szKey[ui] != '\0'; ui++)
	{
		if (szKey[ui] == '<')
		{
			if ((iDepth == 0) && (uiEnd == 0))
			{
				uiEnd = ui;
			}
			iDepth++;
		}
		else if (szKey[ui] == '>')
		{
			iDepth--;
		}
		else if ((iDepth == 0) && (szKey[ui] == ':') && (szKey[ui + 1] == ':'))
		{
			uiClass = uiStart;
			uiClassEnd = (uiEnd != 0) ? uiEnd : ui;
			uiStart = ui + 2;
			uiEnd = 0;
			ui++;
		}
		else if ((iDepth == 0) && (szKey[ui] == '('))
		{
			break;
		}
	}
	if (uiEnd == 0)
	{
		uiEnd = ui;
	}
	if ((szKey[uiStart] == '~') || (strncmp(&szKey[uiStart], "operator", 8) == 0))
	{
		return true;
	}
	return (uiStart > 0) && ((uiEnd - uiStart) == (uiClassEnd - uiClass)) && (strncmp(&szKey[uiStart], &szKey[uiClass], uiEnd - uiStart) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// How many parameters a function's key has after its bracket, uiOpen.
//
//////////////////////////////////////////////////////////////////////////
size CAnalysis::CountParameters(const char* szKey, size uiOpen)
{
	size	ui;
	size	uiCount;
	int		iDepth;

	if ((szKey[uiOpen] != '(') || (szKey[uiOpen + 1] == ')'))
	{
		return 0;
	}
	iDepth = 0;
	uiCount = 1;
	for (ui = uiOpen + 1; szKey[ui] != '\0'; ui++)
	{
		if ((szKey[ui] == '<') || (szKey[ui] == '('))
		{
			iDepth++;
		}
		else if ((szKey[ui] == '>') || (szKey[ui] == ')'))
		{
			if (iDepth == 0)
			{
				break;
			}
			iDepth--;
		}
		else if ((szKey[ui] == ',') && (iDepth == 0))
		{
			uiCount++;
		}
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
// The ) that closes a function's key's bracket, uiOpen, angle brackets
// and brackets of its own stepped over as CountParameters steps over
// them.  0 if uiOpen isn't a ( or nothing closes it.
//
//////////////////////////////////////////////////////////////////////////
size CAnalysis::FindParametersClose(const char* szKey, size uiOpen)
{
	size	ui;
	int		iDepth;

	if (szKey[uiOpen] != '(')
	{
		return 0;
	}
	iDepth = 0;
	for (ui = uiOpen + 1; szKey[ui] != '\0'; ui++)
	{
		if ((szKey[ui] == '<') || (szKey[ui] == '('))
		{
			iDepth++;
		}
		else if ((szKey[ui] == '>') || (szKey[ui] == ')'))
		{
			if (iDepth == 0)
			{
				return (szKey[ui] == ')') ? ui : 0;
			}
			iDepth--;
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The names the bodies have (their CPPBT_Fixed tokens, macros expanded),
// each with the one body that has it, or -1 if more than one has.  Only
// the bodies in the file iFile, if it isn't -1.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::FindNamesInBodies(CCPPIndexBodies* pcBodies, int64 iFile, CMapStringInt* pcDest)
{
	CArrayInt		aiBodies;
	SCPPIndexBody*	psBody;
	size			i;
	size			j;
	int				iToken;
	int				iText;
	int				iFirst;

	aiBodies.Init();
	aiBodies.Resize(pcBodies->NumTexts());
	aiBodies.SetArrayValues(-2);
	for (i = 0; i < pcBodies->NumBodies(); i++)
	{
		psBody = pcBodies->GetBody(i);
		if ((iFile >= 0) && ((int64)psBody->uiFile != iFile))
		{
			continue;
		}
		for (j = 0; j < psBody->maiTokens.NumElements(); j++)
		{
			iToken = psBody->maiTokens.GetValue(j);
			if ((iToken & CPP_BODY_TOKEN_KIND_MASK) != CPPBT_Fixed)
			{
				continue;
			}
			iText = iToken >> CPP_BODY_TOKEN_KIND_BITS;
			iFirst = aiBodies.GetValue((size)iText);
			if (iFirst == -2)
			{
				aiBodies.SetValue((size)iText, (int)i);
			}
			else if (iFirst != (int)i)
			{
				aiBodies.SetValue((size)iText, -1);
			}
		}
	}
	for (i = 0; i < aiBodies.NumElements(); i++)
	{
		if (aiBodies.GetValue(i) != -2)
		{
			pcDest->Put(pcBodies->GetText((int32)(i << CPP_BODY_TOKEN_KIND_BITS)), aiBodies.GetValue(i));
		}
	}
	aiBodies.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a body other than pcFunction's own has its name (pcNamed from
// FindNamesInBodies).  The index misses some calls: through a Ptr, a
// getter's result, a macro, an #include in a body.
//
//////////////////////////////////////////////////////////////////////////
bool CAnalysis::IsNamedElsewhere(CCPPIndexBodies* pcBodies, CMapStringInt* pcNamed, CCPPIndexSymbol* pcFunction)
{
	const char*	szKey;
	size		uiName;
	size		uiOpen;
	CChars		szName;
	int			iBody;

	szKey = pcFunction->mszKey.Text();
	uiName = CAnalysis::FindFunctionName(szKey, &uiOpen);
	szName.Init(szKey, uiName, uiOpen);
	iBody = pcNamed->Get(szName.Text(), -2);
	szName.Kill();
	if ((iBody == -1) || (iBody == -2))
	{
		return iBody == -1;
	}
	return !pcBodies->GetBody((size)iBody)->szName.Equals(szKey, uiOpen);
}


//////////////////////////////////////////////////////////////////////////
//
// Each function's name as its body has it (SCPPIndexBody::szName: its
// class's and its own, without its parameters, "CApp::Run") to its symbol,
// or -1 when several functions have it (overloads).
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::FindBodyFunctions(CCPPIndex* pcIndex, CHashMapString<int32>* pcDest)
{
	CCPPIndexSymbol*	pcSymbol;
	const char*			szKey;
	size				uiOpen;
	CChars				szName;
	int32*				piFound;
	int32				iSymbol;
	size				i;

	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		pcSymbol = pcIndex->GetSymbol(i);
		if (!IsCPPFunctionKind(pcSymbol->meKind))
		{
			continue;
		}
		szKey = pcSymbol->mszKey.Text();
		FindFunctionName(szKey, &uiOpen);
		szName.Init(szKey, 0, uiOpen);
		iSymbol = (int32)i;
		piFound = pcDest->Get(szName.Text());
		if (piFound == NULL)
		{
			pcDest->Put(szName.Text(), &iSymbol);
		}
		else if (*piFound != iSymbol)
		{
			*piFound = -1;
		}
		szName.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int CompareFunctionPlaces(const void* pvLeft, const void* pvRight)
{
	return CAnalysis::CompareStructPlaces((SFunctionPlace*)pvLeft, (SFunctionPlace*)pvRight);
}


//////////////////////////////////////////////////////////////////////////
//
// Where each function is defined, in order of file and place, for
// FindBodyFunction.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::FindFunctionPlaces(CCPPIndex* pcIndex, CArrayFunctionPlaces* pasDest)
{
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psLocation;
	SFunctionPlace*		psPlace;
	size				i;
	size				j;

	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		pcSymbol = pcIndex->GetSymbol(i);
		if (!IsCPPFunctionKind(pcSymbol->meKind))
		{
			continue;
		}
		for (j = 0; j < pcSymbol->NumLocations(); j++)
		{
			psLocation = pcSymbol->GetLocation(j);
			if (psLocation->uiRole == CPPIR_Definition)
			{
				psPlace = pasDest->Add();
				psPlace->uiFile = psLocation->uiFile;
				psPlace->iLine = psLocation->iLine;
				psPlace->iColumn = psLocation->iColumn;
				psPlace->iSymbol = (int32)i;
			}
		}
	}
	pasDest->QuickSort(CompareFunctionPlaces);
}


//////////////////////////////////////////////////////////////////////////
//
// The function a body is of, overloads told apart: the first defined at
// or after where the body's definition starts (FindFunctionPlaces), if it
// has the body's name.  NULL if it isn't in the index.
//
//////////////////////////////////////////////////////////////////////////
CCPPIndexSymbol* CAnalysis::FindBodyFunction(CCPPIndex* pcIndex, CArrayFunctionPlaces* pasPlaces, SCPPIndexBody* psBody)
{
	CCPPIndexSymbol*	pcSymbol;
	SFunctionPlace*		psPlace;
	const char*			szKey;
	const char*			szName;
	size				uiLow;
	size				uiHigh;
	size				uiMiddle;
	size				uiName;
	size				uiOpen;

	uiLow = 0;
	uiHigh = pasPlaces->NumElements();
	while (uiLow < uiHigh)
	{
		uiMiddle = (uiLow + uiHigh) / 2;
		psPlace = pasPlaces->Get(uiMiddle);
		if (CompareFilePlaces(psPlace->uiFile, psPlace->iLine, psPlace->iColumn, psBody->uiFile, psBody->iLine, psBody->iColumn) < 0)
		{
			uiLow = uiMiddle + 1;
		}
		else
		{
			uiHigh = uiMiddle;
		}
	}
	if ((uiLow == pasPlaces->NumElements()) || (pasPlaces->Get(uiLow)->uiFile != psBody->uiFile))
	{
		return NULL;
	}
	pcSymbol = pcIndex->GetSymbol((size)pasPlaces->Get(uiLow)->iSymbol);
	szKey = pcSymbol->mszKey.Text();
	uiName = FindFunctionName(szKey, &uiOpen);
	szName = CClassBodies::GetLocalName(psBody);
	return ((strlen(szName) == uiOpen - uiName) && (strncmp(szName, &szKey[uiName], uiOpen - uiName) == 0)) ? pcSymbol : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The value of the key, or iMissing when the map hasn't it (as
// CMapStringInt::Get's default).
//
//////////////////////////////////////////////////////////////////////////
int32 CAnalysis::GetInt(CHashMapString<int32>* pcMap, const char* szKey, int32 iMissing)
{
	int32*	piValue;

	piValue = pcMap->Get(szKey);
	return (piValue != NULL) ? *piValue : iMissing;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether psBody's function is another under another configuration: its
// definition is inside an #if (not an include guard), or its body has one.
// The index is made under one configuration only, so what a body does
// there may not be all it does (a platform's shim, a W65C816 version).
//
//////////////////////////////////////////////////////////////////////////
bool CAnalysis::IsConditional(const char* szFileName, SCPPIndexBody* psBody)
{
	int32	iLast;

	iLast = GetLastStatementLine(psBody) + 1;
	return IsConditional(szFileName, psBody->iLine, (iLast > psBody->iLine) ? iLast : psBody->iLine);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a name is written as a field's, in the house style: m, one to
// five small letters for its type, then a capital (mpcMain, mcMPU).
//
//////////////////////////////////////////////////////////////////////////
bool CAnalysis::IsFieldName(const char* szName)
{
	size	i;

	if (szName[0] != 'm')
	{
		return false;
	}
	for (i = 1; (szName[i] >= 'a') && (szName[i] <= 'z'); i++)
	{
	}
	return (i >= 2) && (i <= 6) && (szName[i] >= 'A') && (szName[i] <= 'Z');
}


//////////////////////////////////////////////////////////////////////////
//
// The last line of a body's statements (its } is on the line after, or
// on it), -1 if it has none.
//
//////////////////////////////////////////////////////////////////////////
int32 CAnalysis::GetLastStatementLine(SCPPIndexBody* psBody)
{
	int32	iLast;
	size	i;

	iLast = -1;
	for (i = 0; i < psBody->masStatements.NumElements(); i++)
	{
		if (psBody->masStatements.Get(i)->iLastLine > iLast)
		{
			iLast = psBody->masStatements.Get(i)->iLastLine;
		}
	}
	return iLast;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szFileName has an #if anywhere but its include guard.
//
//////////////////////////////////////////////////////////////////////////
bool CAnalysis::HasConditional(const char* szFileName)
{
	return IsConditional(szFileName, 0, INT32_MAX - 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szFileName's lines iFirst to iLast (from 0) are inside an #if
// that isn't an include guard, or have one.
//
//////////////////////////////////////////////////////////////////////////
bool CAnalysis::IsConditional(const char* szFileName, int32 iFirst, int32 iLast)
{
	CArrayChars		aszLines;
	CArrayInt		aiGuards;
	int32			iLine;
	const char*		sz;
	CChars			szWord;
	bool			bConditional;
	bool			bInRange;
	bool			bGuard;

	aszLines.Init();
	if (!CSourceLines::Read(szFileName, &aszLines))
	{
		aszLines.Kill();
		return false;
	}

	aiGuards.Init();
	bConditional = false;
	for (iLine = 0; (iLine <= iLast) && (iLine < (int32)aszLines.NumElements()) && !bConditional; iLine++)
	{
		if ((iLine == iFirst) && (aiGuards.Find(0) != ARRAY_ELEMENT_NOT_FOUND))
		{
			bConditional = true;
			break;
		}
		sz = aszLines.GetText((size)iLine);
		while ((*sz == ' ') || (*sz == '\t'))
		{
			sz++;
		}
		if (*sz != '#')
		{
			continue;
		}
		ReadWordAfterBlanks(sz + 1, &szWord);
		bInRange = iLine >= iFirst;
		if (szWord.Equals("if") || szWord.Equals("ifdef") || szWord.Equals("ifndef"))
		{
			bGuard = szWord.Equals("ifndef") && IsIncludeGuard(&aszLines, (size)iLine, aiGuards.NumElements() == 0);
			aiGuards.Add(bGuard ? 1 : 0);
			bConditional = bInRange && !bGuard;
		}
		else if (szWord.StartsWith("el"))
		{
			bConditional = bInRange;
		}
		else if (szWord.Equals("endif") && (aiGuards.NumElements() > 0))
		{
			bGuard = aiGuards.GetValue(aiGuards.NumElements() - 1) == 1;
			aiGuards.RemoveTail();
			bConditional = bInRange && !bGuard;
		}
		szWord.Kill();
	}
	aiGuards.Kill();
	aszLines.Kill();
	return bConditional;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether paszLines' line uiLine is a header's include guard: an outermost
// "#ifndef NAME" whose next directive is "#define NAME".
//
//////////////////////////////////////////////////////////////////////////
bool CAnalysis::IsIncludeGuard(CArrayChars* paszLines, size uiLine, bool bOutermost)
{
	const char*	sz;
	CChars		szName;
	size		i;
	bool		bGuard;

	sz = strstr(paszLines->GetText(uiLine), "ifndef");
	if (!bOutermost || (sz == NULL))
	{
		return false;
	}
	ReadWordAfterBlanks(sz + 6, &szName);
	bGuard = false;
	for (i = uiLine + 1; i < paszLines->NumElements(); i++)
	{
		sz = paszLines->GetText(i);
		while ((*sz == ' ') || (*sz == '\t'))
		{
			sz++;
		}
		if (*sz == '#')
		{
			sz = strstr(sz, "define");
			if (sz != NULL)
			{
				sz += 6;
				while ((*sz == ' ') || (*sz == '\t'))
				{
					sz++;
				}
				bGuard = !szName.Empty() && (strncmp(sz, szName.Text(), szName.Length()) == 0) && !CTextNavigation::IsWordChar(sz[szName.Length()]);
			}
			break;
		}
	}
	szName.Kill();
	return bGuard;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the constant psBody's tokens from iFirst to before iEnd are
// starts, -1 if they aren't one: a literal, a negative number, true,
// false, NULL, nullptr or an enumerator (pcEnumerators, FindEnumerators;
// its qualifier left out, so E::A and A are the same).
//
//////////////////////////////////////////////////////////////////////////
int32 CAnalysis::FindConstant(CCPPIndexBodies* pcBodies, SCPPIndexBody* psBody, int32 iFirst, int32 iEnd, CMapStringInt* pcEnumerators)
{
	int32		iToken;
	int32		iKind;
	const char*	szText;
	int32		iValue;

	iValue = iFirst;
	if ((iEnd - iFirst == 2) && (StringCompare(pcBodies->GetText(psBody->maiTokens.GetValue((size)iFirst)), "-") == 0))
	{
		iFirst++;
	}
	if ((iEnd - iFirst == 3) && (StringCompare(pcBodies->GetText(psBody->maiTokens.GetValue((size)iFirst + 1)), "::") == 0))
	{
		iFirst += 2;
		iValue = iFirst;
	}
	if (iEnd - iFirst != 1)
	{
		return -1;
	}
	iToken = psBody->maiTokens.GetValue((size)iFirst);
	iKind = iToken & CPP_BODY_TOKEN_KIND_MASK;
	if (IsCPPBodyLiteral(iKind))
	{
		return iValue;
	}
	if (iKind != CPPBT_Fixed)
	{
		return -1;
	}
	szText = pcBodies->GetText(iToken);
	if ((StringCompare(szText, "true") == 0) || (StringCompare(szText, "false") == 0) || (StringCompare(szText, "NULL") == 0) || (StringCompare(szText, "nullptr") == 0) || (pcEnumerators->Get(szText, 0) == 1))
	{
		return iValue;
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The enumerators' names, unqualified, each to 1.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::FindEnumerators(CCPPIndex* pcIndex, CMapStringInt* pcDest)
{
	CCPPIndexSymbol*	pcSymbol;
	size				i;

	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		pcSymbol = pcIndex->GetSymbol(i);
		if (pcSymbol->meKind == CPPSK_Enumerator)
		{
			pcDest->Put(GetLocalName(pcSymbol), 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcFunction's signature is its own to change: not a virtual
// function or an override (its base's), a constructor, destructor or
// operator, main, one with C linkage (assembly may call it) or one a macro
// wrote.
//
//////////////////////////////////////////////////////////////////////////
bool CAnalysis::IsOwnSignature(CCPPIndex* pcIndex, CCPPIndexSymbol* pcFunction)
{
	SCPPIndexLocation*	psLocation;
	size				i;
	CArrayInt			aiOverrides;
	bool				bOverrides;

	if (pcFunction->mbVirtual || pcFunction->mszKey.StartsWith("main(") || IsSpecialMember(pcFunction->mszKey.Text()))
	{
		return false;
	}
	for (i = 0; i < pcFunction->NumLocations(); i++)
	{
		psLocation = pcFunction->GetLocation(i);
		if (((psLocation->uiRole == CPPIR_Declaration) || (psLocation->uiRole == CPPIR_Definition)) && (psLocation->uiFlags & (CPPIF_C_LINKAGE | CPPIF_MACRO)))
		{
			return false;
		}
	}
	aiOverrides.Init();
	bOverrides = pcIndex->FindOverrides(pcFunction, &aiOverrides);
	aiOverrides.Kill();
	return !bOverrides;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szFileName is a test's: in a folder whose name starts Test (a
// Tests folder, TestHCP65Lib), a test project's.  A test's helpers are
// parameterised and its classes derived for the test's sake.  A Test
// folder in a Libraries folder is a library's (TestLib, the tests'
// framework, which other code links).
//
//////////////////////////////////////////////////////////////////////////
bool CAnalysis::IsTestFile(const char* szFileName)
{
	return HasFolderStarting(szFileName, "Test", "Libraries");
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a part of the path szFileName (its start, or what follows a /
// or a \) starts with szPart; with bFolder, is the folder szPart (a
// separator follows it).  The index's names have the platform's
// separator, a test's may have /.
//
//////////////////////////////////////////////////////////////////////////
bool CAnalysis::HasPathPart(const char* szFileName, const char* szPart, bool bFolder)
{
	size		uiLength;
	const char*	sz;

	uiLength = strlen(szPart);
	for (sz = szFileName; *sz != '\0'; sz++)
	{
		if (((sz == szFileName) || IsPathSeparator(sz[-1])) && (strncmp(sz, szPart, uiLength) == 0) && (!bFolder || IsPathSeparator(sz[uiLength])))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a folder of szFileName's path has a name starting szStart, one
// not directly in a folder called szNotIn.  The file's own name isn't a
// folder's.
//
//////////////////////////////////////////////////////////////////////////
bool CAnalysis::HasFolderStarting(const char* szFileName, const char* szStart, const char* szNotIn)
{
	size		uiLength;
	size		uiNotInLength;
	const char*	sz;
	const char*	szName;
	const char*	szParent;

	uiLength = strlen(szStart);
	uiNotInLength = strlen(szNotIn);
	szName = szFileName;
	szParent = NULL;
	for (sz = szFileName; *sz != '\0'; sz++)
	{
		if (IsPathSeparator(*sz))
		{
			if ((strncmp(szName, szStart, uiLength) == 0) && ((szParent == NULL) || ((size)(szName - 1 - szParent) != uiNotInLength) || (strncmp(szParent, szNotIn, uiNotInLength) != 0)))
			{
				return true;
			}
			szParent = szName;
			szName = sz + 1;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcSymbol is declared or defined in a test's file (IsTestFile).
//
//////////////////////////////////////////////////////////////////////////
bool CAnalysis::IsTestSymbol(CCPPIndex* pcIndex, CCPPIndexSymbol* pcSymbol)
{
	SCPPIndexLocation*	psLocation;
	size				i;

	for (i = 0; i < pcSymbol->NumLocations(); i++)
	{
		psLocation = pcSymbol->GetLocation(i);
		if (((psLocation->uiRole == CPPIR_Declaration) || (psLocation->uiRole == CPPIR_Definition)) && IsTestFile(pcIndex->GetFileName(psLocation->uiFile)))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether szNames ("UnusedLocal,UnusedStaticFunction") has szName.
//
//////////////////////////////////////////////////////////////////////////
bool CAnalysis::NamesInclude(const char* szNames, const char* szName)
{
	size		uiName;
	const char*	sz;
	const char*	szEnd;

	uiName = strlen(szName);
	for (sz = szNames; *sz != '\0'; sz = (*szEnd == ',') ? szEnd + 1 : szEnd)
	{
		szEnd = strchr(sz, ',');
		if (szEnd == NULL)
		{
			szEnd = sz + strlen(sz);
		}
		if (((size)(szEnd - sz) == uiName) && (strncmp(sz, szName, uiName) == 0))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The check named szName, NULL if it isn't run.
//
//////////////////////////////////////////////////////////////////////////
CInspection* CAnalysis::GetInspection(const char* szName)
{
	size	uiIndex;

	uiIndex = FindInspection(szName);
	return (uiIndex < mapcInspections.NumElements()) ? mapcInspections.GetPtr(uiIndex) : NULL;
}
CInspection* CAnalysis::GetInspection(size uiIndex) { return mapcInspections.GetPtr(uiIndex); }


//////////////////////////////////////////////////////////////////////////
//
// The checks put in the order of their names, for who lists them: a run's
// are in the order AddInspections gives them.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::SortInspections(void)
{
	mapcInspections.QuickSort(CompareInspectionNames);
}


//////////////////////////////////////////////////////////////////////////
//
// The index of the check named szName, NumElements if none is.
//
//////////////////////////////////////////////////////////////////////////
size CAnalysis::FindInspection(const char* szName)
{
	size	i;

	for (i = 0; i < mapcInspections.NumElements(); i++)
	{
		if (StringCompare(mapcInspections.GetPtr(i)->GetName(), szName) == 0)
		{
			return i;
		}
	}
	return i;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CAnalysis::NumFindings(void)
{
	return masFindings.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInspectionFinding* CAnalysis::GetFinding(size uiIndex)
{
	return masFindings.Get(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CAnalysis::NumFindings(EInspectionTier eTier)
{
	size	i;
	size	uiCount;

	uiCount = 0;
	for (i = 0; i < masFindings.NumElements(); i++)
	{
		if (masFindings.Get(i)->eTier == eTier)
		{
			uiCount++;
		}
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CAnalysis::NumSuppressed(void)
{
	size	i;
	size	uiCount;

	uiCount = 0;
	for (i = 0; i < maiSuppressed.NumElements(); i++)
	{
		uiCount += (size)maiSuppressed.GetValue(i);
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
// The files of the index under the root.
//
//////////////////////////////////////////////////////////////////////////
size CAnalysis::NumAnalysedFiles(void)
{
	size	i;
	size	uiCount;

	uiCount = 0;
	for (i = 0; i < mpcIndex->NumFiles(); i++)
	{
		if (IsAnalysed(mpcIndex->GetFileName(i)))
		{
			uiCount++;
		}
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
// Each check's findings by its name (pcDest initialised), for the next
// run's summary.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::GetCounts(CMapStringInt* pcDest)
{
	size	i;
	size	j;
	int32	iCount;

	for (i = 0; i < mapcInspections.NumElements(); i++)
	{
		if (IsOff(i))
		{
			continue;
		}
		iCount = 0;
		for (j = 0; j < masFindings.NumElements(); j++)
		{
			if (StringCompare(masFindings.Get(j)->szName, mapcInspections.GetPtr(i)->GetName()) == 0)
			{
				iCount++;
			}
		}
		pcDest->Put(mapcInspections.GetPtr(i)->GetName(), iCount);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// szFileName relative to the root if bRelative and it is under it.
//
//////////////////////////////////////////////////////////////////////////
const char* CAnalysis::Shown(const char* szFileName, bool bRelative)
{
	if (bRelative && !mszRoot.Empty() && IsAnalysed(szFileName))
	{
		return szFileName + mszRoot.Length();
	}
	return szFileName;
}


//////////////////////////////////////////////////////////////////////////
//
// The file the last run's counts are kept in, for the next run's
// summary: the solution's name with ".analysis" for its extension, beside
// it (HCP65IDE.analysis beside HCP65IDE.sln).  Git ignores it.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::GetCountsFile(const char* szSolution, CChars* pszDest)
{
	const char*	szDot;

	szDot = FindPathExtension(szSolution);
	if (szDot)
	{
		pszDest->Append(szSolution, (size)(szDot - szSolution));
	}
	else
	{
		pszDest->Append(szSolution);
	}
	pszDest->Append(".analysis");
}


//////////////////////////////////////////////////////////////////////////
//
// The counts a run wrote (WriteCounts), added to pcDest (initialised):
// a line a check, its name, a tab and its count.  False if there is no
// such file.
//
//////////////////////////////////////////////////////////////////////////
bool CAnalysis::ReadCounts(const char* szFileName, CMapStringInt* pcDest)
{
	CArrayChars	aszLines;
	size		i;
	const char*	szLine;
	const char*	szTab;
	CChars		szName;

	aszLines.Init();
	if (!CSourceLines::Read(szFileName, &aszLines))
	{
		aszLines.Kill();
		return false;
	}
	for (i = 0; i < aszLines.NumElements(); i++)
	{
		szLine = aszLines.GetText(i);
		szTab = strchr(szLine, '\t');
		if ((szTab != NULL) && (szTab > szLine))
		{
			szName.Init();
			szName.Append(szLine, (size)(szTab - szLine));
			pcDest->Put(szName.Text(), (int32)atoi(szTab + 1));
			szName.Kill();
		}
	}
	aszLines.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// This run's count of each check, for the next run (ReadCounts).
//
//////////////////////////////////////////////////////////////////////////
bool CAnalysis::WriteCounts(const char* szFileName)
{
	CMapStringInt	cCounts;
	CChars			szText;
	CTextFile		cFile;
	size			i;
	bool			bWritten;
	const char*		szName;

	cCounts.Init();
	GetCounts(&cCounts);
	szText.Init();
	for (i = 0; i < mapcInspections.NumElements(); i++)
	{
		if (IsOff(i))
		{
			continue;
		}
		szName = mapcInspections.GetPtr(i)->GetName();
		szText.Append(szName);
		szText.Append('\t');
		szText.Append(cCounts.Get(szName, 0));
		szText.AppendNewLine();
	}
	cFile.Init(szText.Text());
	bWritten = cFile.Write(szFileName);
	cFile.Kill();
	szText.Kill();
	cCounts.Kill();
	return bWritten;
}


//////////////////////////////////////////////////////////////////////////
//
// "<file>:<line>:<column>: warning: [Name] message", a Review finding's
// kind "note"; its file relative to the root if bRelative.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::PrintFinding(CChars* pszDest, SInspectionFinding* psFinding, bool bRelative)
{
	pszDest->Append(Shown(psFinding->szFile.Text(), bRelative));
	pszDest->Append(':');
	pszDest->Append(psFinding->iLine + 1);
	pszDest->Append(':');
	pszDest->Append(psFinding->iColumn + 1);
	pszDest->Append((psFinding->eTier == IT_Warning) ? ": warning: [" : ": note: [");
	pszDest->Append(psFinding->szName);
	pszDest->Append("] ");
	pszDest->Append(psFinding->szMessage.Text());
	pszDest->AppendNewLine();
}


//////////////////////////////////////////////////////////////////////////
//
// The checks as the rows of a Markdown table, a line each: its name and
// tier, what it finds and what to do (hcp65index -checks, for the page
// that lists them).  A "|" in a cell is escaped, as it ends one.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::PrintChecks(CChars* pszDest)
{
	CInspection*	pcInspection;
	CChars			szCell;
	size			i;

	for (i = 0; i < mapcInspections.NumElements(); i++)
	{
		pcInspection = mapcInspections.GetPtr(i);
		pszDest->Append("| ")->Append(pcInspection->GetName())->Append((pcInspection->GetTier() == IT_Warning) ? " (warning) | " : " (review) | ");
		szCell.Init(pcInspection->GetFinds());
		szCell.Replace("|", "\\|");
		pszDest->Append(szCell)->Append(" | ");
		szCell.Set(pcInspection->GetDo());
		szCell.Replace("|", "\\|");
		pszDest->Append(szCell)->Append(" |");
		pszDest->AppendNewLine();
		szCell.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many of a check's findings are warnings: all or none of them but
// where a .inspections file gives a folder's the other tier.
//
//////////////////////////////////////////////////////////////////////////
int32 CAnalysis::CountWarnings(const char* szName)
{
	SInspectionFinding*	psFinding;
	size				i;
	int32				iWarnings;

	iWarnings = 0;
	for (i = 0; i < masFindings.NumElements(); i++)
	{
		psFinding = masFindings.Get(i);
		if ((psFinding->eTier == IT_Warning) && (StringCompare(psFinding->szName, szName) == 0))
		{
			iWarnings++;
		}
	}
	return iWarnings;
}


//////////////////////////////////////////////////////////////////////////
//
// The tier a check has at the root: what a check with no findings is shown
// as.
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CAnalysis::GetRootTier(CInspection* pcInspection)
{
	CChars				szFile;
	EInspectionState	eState;

	if (!mpcProfile)
	{
		return pcInspection->GetTier();
	}
	szFile.Init(mszRoot);
	szFile.Append(INSPECTION_PROFILE_FILE);
	eState = mpcProfile->GetState(pcInspection->GetName(), szFile.Text());
	szFile.Kill();
	return CInspectionProfile::GetTier(eState, pcInspection->GetTier());
}


//////////////////////////////////////////////////////////////////////////
//
// The summary's lines on the .inspections files: the checks each turns
// off, so it is seen why a count is missing, and those it gives a tier;
// those a change shown (SetChanged) turns off or sets for review itself;
// and the lines that say nothing the run understands, a name that is no
// check's among them.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::PrintProfile(CChars* pszDest, bool bRelative)
{
	SInspectionProfileFile*	psFile;
	SInspectionProfileLine*	psLine;
	CChars					szOff;
	CChars					szTiers;
	CChars					szChangedOff;
	CChars					szChangedReview;
	CChars					szWrong;
	const char*				szShown;
	size					i;
	size					j;
	bool					bChanged;

	for (i = 0; mpcProfile && (i < mpcProfile->NumFiles()); i++)
	{
		psFile = mpcProfile->GetFile(i);
		szShown = Shown(psFile->szFile.Text(), bRelative);
		szOff.Init();
		szTiers.Init();
		szChangedOff.Init();
		szChangedReview.Init();
		szWrong.Init();
		for (j = 0; j < psFile->asLines.NumElements(); j++)
		{
			psLine = psFile->asLines.Get(j);
			if (FindInspection(psLine->szCheck.Text()) == mapcInspections.NumElements())
			{
				szWrong.Append(szShown)->Append(':')->Append(psLine->iLine + 1)->Append(":1: warning: ")->Append(psLine->szCheck)->Append(" is no check of Analyse's.");
				szWrong.AppendNewLine();
				continue;
			}
			if (psFile->Find(psLine->szCheck.Text()) != psLine)
			{
				continue;
			}
			bChanged = mpcChanged && mpcChanged->IsChanged(psFile->szFile.Text(), psLine->iLine);
			if (psLine->eState == IPS_Off)
			{
				szOff.Append(szOff.Empty() ? "" : ", ")->Append(psLine->szCheck);
				if (bChanged)
				{
					szChangedOff.Append(szChangedOff.Empty() ? "" : ", ")->Append(psLine->szCheck);
				}
			}
			else if (psLine->eState != IPS_On)
			{
				szTiers.Append(szTiers.Empty() ? "" : ", ")->Append(psLine->szCheck)->Append(' ')->Append(CInspectionProfile::GetStateName(psLine->eState));
				if (bChanged && (psLine->eState == IPS_Review))
				{
					szChangedReview.Append(szChangedReview.Empty() ? "" : ", ")->Append(psLine->szCheck);
				}
			}
		}
		for (j = 0; j < psFile->aiWrong.NumElements(); j++)
		{
			szWrong.Append(szShown)->Append(':')->Append(psFile->aiWrong.GetValue(j) + 1)->Append(":1: warning: a line is a check's name and on, off, warning or review.");
			szWrong.AppendNewLine();
		}
		if (!szOff.Empty())
		{
			pszDest->Append("Turned off by ")->Append(szShown)->Append(": ")->Append(szOff);
			pszDest->AppendNewLine();
		}
		if (!szTiers.Empty())
		{
			pszDest->Append("Severities set by ")->Append(szShown)->Append(": ")->Append(szTiers);
			pszDest->AppendNewLine();
		}
		if (!szChangedOff.Empty())
		{
			pszDest->Append("This change turns off: ")->Append(szChangedOff)->Append(" (")->Append(szShown)->Append(").");
			pszDest->AppendNewLine();
		}
		if (!szChangedReview.Empty())
		{
			pszDest->Append("This change sets for review: ")->Append(szChangedReview)->Append(" (")->Append(szShown)->Append(").");
			pszDest->AppendNewLine();
		}
		pszDest->Append(szWrong);
		szWrong.Kill();
		szChangedReview.Kill();
		szChangedOff.Kill();
		szTiers.Kill();
		szOff.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The Warnings, then the Review findings (neither without bFindings, for
// who shows them itself), then the summary: each check's count (against
// pcLastCounts, the last run's, if given), the suppressions, and the
// units that didn't parse.  With SetChanged's lines only the findings on
// them are shown, and counted after the summary's first line.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::Print(CChars* pszDest, bool bRelative, CMapStringInt* pcLastCounts, bool bFindings)
{
	size					i;
	size					uiTier;
	CMapStringInt			cCounts;
	CInspection*			pcInspection;
	EInspectionTier			eTier;
	int32					iCount;
	int32					iWarnings;
	int32					iLast;
	int32					iChanged;
	SInspectionFinding*		psFinding;

	iChanged = 0;
	for (uiTier = IT_Warning; bFindings && (uiTier <= IT_Review); uiTier++)
	{
		for (i = 0; i < masFindings.NumElements(); i++)
		{
			psFinding = masFindings.Get(i);
			if ((psFinding->eTier == (EInspectionTier)uiTier) && ((mpcChanged == NULL) || mpcChanged->IsChanged(psFinding->szFile.Text(), psFinding->iLine)))
			{
				PrintFinding(pszDest, psFinding, bRelative);
				iChanged++;
			}
		}
	}

	pszDest->Append("Analysed ");
	pszDest->Append((int32)NumAnalysedFiles());
	pszDest->Append(" files: ");
	pszDest->Append((int32)NumFindings(IT_Warning));
	pszDest->Append(" warnings, ");
	pszDest->Append((int32)NumFindings(IT_Review));
	pszDest->Append(" for review, ");
	pszDest->Append((int32)NumSuppressed());
	pszDest->Append(" suppressed.");
	pszDest->AppendNewLine();
	if (mpcChanged != NULL)
	{
		pszDest->Append("On the changed lines: ");
		pszDest->Append(iChanged);
		pszDest->Append((iChanged == 1) ? " finding, shown above." : " findings, shown above.");
		pszDest->AppendNewLine();
	}

	cCounts.Init();
	GetCounts(&cCounts);
	for (i = 0; i < mapcInspections.NumElements(); i++)
	{
		if (IsOff(i))
		{
			continue;
		}
		pcInspection = mapcInspections.GetPtr(i);
		iCount = cCounts.Get(pcInspection->GetName(), 0);
		iWarnings = CountWarnings(pcInspection->GetName());
		pszDest->Append("  ");
		pszDest->Append(pcInspection->GetName());
		if ((iWarnings > 0) && (iWarnings < iCount))
		{
			//The files' folders give it both tiers.
			pszDest->Append(": ")->Append(iWarnings)->Append((iWarnings == 1) ? " warning, " : " warnings, ")->Append(iCount - iWarnings)->Append(" for review");
		}
		else
		{
			eTier = (iCount == 0) ? GetRootTier(pcInspection) : ((iWarnings > 0) ? IT_Warning : IT_Review);
			pszDest->Append((eTier == IT_Warning) ? " (warning): " : " (review): ");
			pszDest->Append(iCount);
		}
		if (pcLastCounts)
		{
			iLast = pcLastCounts->Get(pcInspection->GetName(), -1);
			if (iLast >= 0)
			{
				pszDest->Append(", last run ");
				pszDest->Append(iLast);
			}
		}
		if (maiSuppressed.GetValue(i) > 0)
		{
			pszDest->Append(", ");
			pszDest->Append(maiSuppressed.GetValue(i));
			pszDest->Append(" suppressed");
		}
		pszDest->AppendNewLine();
	}
	cCounts.Kill();
	PrintProfile(pszDest, bRelative);

	if (maszUnparsed.NumElements() > 0)
	{
		pszDest->Append("Not analysed, units that didn't parse: ");
		pszDest->Append((int32)maszUnparsed.NumElements());
		pszDest->AppendNewLine();
		for (i = 0; i < maszUnparsed.NumElements(); i++)
		{
			pszDest->Append("  ");
			pszDest->Append(Shown(maszUnparsed.GetText(i), bRelative));
			pszDest->AppendNewLine();
		}
		if (NumLeftOut() > 0)
		{
			pszDest->Append("Left out of the unused checks, named in those units: ");
			pszDest->Append((int32)NumLeftOut());
			pszDest->AppendNewLine();
		}
	}
	if (NumLeftOutConditional() > 0)
	{
		pszDest->Append("Left out of the unused checks, named in code this configuration leaves out: ");
		pszDest->Append((int32)NumLeftOutConditional());
		pszDest->AppendNewLine();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where a symbol is declared, or defined if it has no declaration; NULL
// if it has neither.
//
//////////////////////////////////////////////////////////////////////////
SCPPIndexLocation* CAnalysis::GetFirstPlace(CCPPIndexSymbol* pcSymbol)
{
	SCPPIndexLocation*	psPlace;

	psPlace = pcSymbol->GetDeclaration();
	return (psPlace != NULL) ? psPlace : pcSymbol->GetDefinition();
}


//////////////////////////////////////////////////////////////////////////
//
// Where a symbol is declared, or defined if it has no declaration; NULL
// if it has neither or a macro wrote it.
//
//////////////////////////////////////////////////////////////////////////
SCPPIndexLocation* CAnalysis::GetDeclaredPlace(CCPPIndexSymbol* pcSymbol)
{
	SCPPIndexLocation*	psPlace;

	psPlace = GetFirstPlace(pcSymbol);
	if ((psPlace == NULL) || (psPlace->uiFlags & CPPIF_MACRO))
	{
		return NULL;
	}
	return psPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// GetDeclaredPlace's place if it is in the analysed code (not a test's,
// not a library's outside the root); else NULL.
//
//////////////////////////////////////////////////////////////////////////
SCPPIndexLocation* CAnalysis::GetAnalysedDeclaredPlace(CCPPIndexSymbol* pcSymbol)
{
	SCPPIndexLocation*	psPlace;

	psPlace = GetDeclaredPlace(pcSymbol);
	if ((psPlace == NULL) || !IsAnalysedCode(mpcIndex->GetFileName(psPlace->uiFile)))
	{
		return NULL;
	}
	return psPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// The index of the symbol szName in the scope szScope's first
// uiScopeLength characters (szScope::szName), -1 if the index has none.
//
//////////////////////////////////////////////////////////////////////////
int CAnalysis::FindScopedSymbolIndex(CCPPIndex* pcIndex, const char* szScope, size uiScopeLength, const char* szName)
{
	CChars	szKey;
	int		iSymbol;

	szKey.Init();
	szKey.Append(szScope, (int)uiScopeLength);
	szKey.Append("::");
	szKey.Append(szName);
	iSymbol = pcIndex->FindSymbolIndex(szKey.Text());
	szKey.Kill();
	return iSymbol;
}


//////////////////////////////////////////////////////////////////////////
//
// The class below pcClass, at any depth, whose name (its key without
// its scope) is szName; NULL if there is none.  iDepth is how far below
// the first class asked about pcClass is (0 for that class).
//
//////////////////////////////////////////////////////////////////////////
CCPPIndexSymbol* CAnalysis::FindDerivedClass(CCPPIndex* pcIndex, CCPPIndexSymbol* pcClass, const char* szName, int iDepth)
{
	CCPPIndexSymbol*	pcDerived;
	CCPPIndexSymbol*	pcFound;
	size				i;

	if (iDepth >= ANALYSIS_MOST_CLASS_DEPTH)
	{
		return NULL;
	}
	for (i = 0; i < pcClass->maiDerived.NumElements(); i++)
	{
		pcDerived = pcIndex->GetSymbol((size)pcClass->maiDerived.GetValue(i));
		if (StringCompare(GetLocalName(pcDerived), szName) == 0)
		{
			return pcDerived;
		}
		pcFound = FindDerivedClass(pcIndex, pcDerived, szName, iDepth + 1);
		if (pcFound != NULL)
		{
			return pcFound;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// "CShape::Draw (Shape.cpp:12)": a function, its file's name and a line
// (from 0) in it, as a finding names another place.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::AppendPlace(const char* szFunction, const char* szFileName, int32 iLine, CChars* pszDest)
{
	CFileUtil	cFileUtil;
	CChars		szFile;

	szFile.Init();
	cFileUtil.GetFileName(&szFile, szFileName);
	pszDest->Append(szFunction);
	pszDest->Append(" (");
	pszDest->Append(szFile);
	pszDest->Append(':');
	pszDest->Append(iLine + 1);
	pszDest->Append(')');
	szFile.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// " and 1 other place", " and 3 other places", or nothing.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::AppendOtherPlaces(size uiOthers, CChars* pszDest)
{
	if (uiOthers == 1)
	{
		pszDest->Append(" and 1 other place");
	}
	else if (uiOthers > 1)
	{
		pszDest->Append(" and ");
		pszDest->Append((int)uiOthers);
		pszDest->Append(" other places");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A finding at iLine and iColumn of the file the body is in.
//
//////////////////////////////////////////////////////////////////////////
SInspectionFinding* CAnalysis::AddBodyFinding(CInspection* pcInspection, SCPPIndexBody* psBody, int32 iLine, int32 iColumn, const char* szMessage)
{
	return AddFinding(pcInspection, mpcIndex->GetFileName(psBody->uiFile), iLine, iColumn, szMessage);
}


//////////////////////////////////////////////////////////////////////////
//
// A finding at a place of the index: a symbol's declaration, a call.
//
//////////////////////////////////////////////////////////////////////////
SInspectionFinding* CAnalysis::AddPlaceFinding(CInspection* pcInspection, SCPPIndexLocation* psPlace, const char* szMessage)
{
	return AddFinding(pcInspection, mpcIndex->GetFileName(psPlace->uiFile), psPlace->iLine, psPlace->iColumn, szMessage);
}


//////////////////////////////////////////////////////////////////////////
//
// The finding (from AddBodyFinding; NULL for none) is one of a pair:
// psPair's place (iPairLine, iPairColumn) is the only other copy it
// names.  A //noinspection comment at either place keeps both out, as
// what one says isn't a copy, the other isn't either.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::SetFindingPair(SInspectionFinding* psFinding, SCPPIndexBody* psPair, int32 iPairLine, int32 iPairColumn)
{
	if (psFinding == NULL)
	{
		return;
	}
	psFinding->iPairFile = (int32)psPair->uiFile;
	psFinding->iPairLine = iPairLine;
	psFinding->iPairColumn = iPairColumn;
}


//////////////////////////////////////////////////////////////////////////
//
// A finding at a statement of the body.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::AddStatementFinding(CInspection* pcInspection, SCPPIndexBody* psBody, SCPPIndexStatement* psStatement, const char* szMessage)
{
	AddFinding(pcInspection, mpcIndex->GetFileName(psBody->uiFile), psStatement->iLine, psStatement->iColumn, szMessage);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the file is analysed and isn't a test's: the code most checks
// read.
//
//////////////////////////////////////////////////////////////////////////
bool CAnalysis::IsAnalysedCode(const char* szFileName)
{
	return IsAnalysed(szFileName) && !IsTestFile(szFileName);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the body's file is analysed and isn't a test's (IsAnalysedCode).
//
//////////////////////////////////////////////////////////////////////////
bool CAnalysis::IsAnalysedBody(SCPPIndexBody* psBody)
{
	return IsAnalysedCode(mpcIndex->GetFileName(psBody->uiFile));
}


//////////////////////////////////////////////////////////////////////////
//
// The fewest-token statement of the body holding its token iToken (the {
// being 0), or NULL.
//
//////////////////////////////////////////////////////////////////////////
SCPPIndexStatement* CAnalysis::FindInnermostStatement(SCPPIndexBody* psBody, int32 iToken)
{
	size					i;
	SCPPIndexStatement*		psStatement;
	SCPPIndexStatement*		psInnermost;

	psInnermost = NULL;
	for (i = 0; i < psBody->masStatements.NumElements(); i++)
	{
		psStatement = psBody->masStatements.Get(i);
		if ((psStatement->iFirst <= iToken) && (iToken <= psStatement->iLast))
		{
			if ((psInnermost == NULL) || (psStatement->iLast - psStatement->iFirst < psInnermost->iLast - psInnermost->iFirst))
			{
				psInnermost = psStatement;
			}
		}
	}
	return psInnermost;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the iLength tokens of the body from iFirst are those from
// iOtherFirst, each the same.  False if either runs outside the body.
//
//////////////////////////////////////////////////////////////////////////
bool CAnalysis::IsSameTokens(SCPPIndexBody* psBody, int32 iFirst, int32 iOtherFirst, int32 iLength)
{
	int32	i;
	int32	iTokens;

	iTokens = (int32)psBody->maiTokens.NumElements();
	if ((iFirst < 0) || (iOtherFirst < 0) || (iFirst + iLength > iTokens) || (iOtherFirst + iLength > iTokens))
	{
		return false;
	}
	for (i = 0; i < iLength; i++)
	{
		if (psBody->maiTokens.GetValue((size)(iFirst + i)) != psBody->maiTokens.GetValue((size)(iOtherFirst + i)))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Places in order of file, line and column, so a finding names the same
// other place whatever order the index holds them in.
//
//////////////////////////////////////////////////////////////////////////
int CAnalysis::ComparePlaces(const char* szLeftFile, int32 iLeftLine, int32 iLeftColumn, const char* szRightFile, int32 iRightLine, int32 iRightColumn)
{
	int	iCompare;

	iCompare = StringCompare(szLeftFile, szRightFile);
	if (iCompare != 0)
	{
		return iCompare;
	}
	return CompareFilePlaces(0, iLeftLine, iLeftColumn, 0, iRightLine, iRightColumn);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something else sets pcFunction's parameters: it is virtual or
// overrides or is overridden, its address is taken (a reference that
// isn't a call: a function pointer's type is its signature), or it is
// main.
//
//////////////////////////////////////////////////////////////////////////
bool CAnalysis::IsSignatureFixed(CCPPIndex* pcIndex, CCPPIndexSymbol* pcFunction)
{
	SCPPIndexLocation*	psLocation;
	CArrayInt			aiOverrides;
	bool				bOverrides;
	size				i;

	if (pcFunction->mbVirtual || pcFunction->mszKey.StartsWith("main("))
	{
		return true;
	}
	for (i = 0; i < pcFunction->NumLocations(); i++)
	{
		psLocation = pcFunction->GetLocation(i);
		if ((psLocation->uiRole == CPPIR_Reference) && (psLocation->uiUsage != CPPUT_Call) && (psLocation->uiUsage != CPPUT_Documentation))
		{
			return true;
		}
	}
	aiOverrides.Init();
	bOverrides = pcIndex->FindOverrides(pcFunction, &aiOverrides);
	aiOverrides.Kill();
	return bOverrides;
}


//////////////////////////////////////////////////////////////////////////
//
// The index's symbol uiSymbol, in ppcSymbol, and if it is a parameter of a
// function's definition (its key starts '@') its declaration, which has its
// function as its container; NULL for any other symbol, and for a
// declaration's parameters, which have no function.
//
//////////////////////////////////////////////////////////////////////////
SCPPIndexLocation* CAnalysis::GetDefinitionParameter(CCPPIndex* pcIndex, size uiSymbol, CCPPIndexSymbol** ppcSymbol)
{
	CCPPIndexSymbol*	pcSymbol;
	SCPPIndexLocation*	psDeclaration;

	pcSymbol = pcIndex->GetSymbol(uiSymbol);
	*ppcSymbol = pcSymbol;
	if ((pcSymbol->meKind != CPPSK_Parameter) || (pcSymbol->mszKey.Text()[0] != '@'))
	{
		return NULL;
	}
	psDeclaration = pcSymbol->GetDeclaration();
	return ((psDeclaration != NULL) && (psDeclaration->iContainer >= 0)) ? psDeclaration : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Parameters by their function, then their place.
//
//////////////////////////////////////////////////////////////////////////
static int CompareDefinitionParameters(const void* pvLeft, const void* pvRight)
{
	SDefinitionParameter*	psLeft;
	SDefinitionParameter*	psRight;
	int						iCompare;

	psLeft = (SDefinitionParameter*)pvLeft;
	psRight = (SDefinitionParameter*)pvRight;
	iCompare = CAnalysis::CompareInts(psLeft->iFunction, psRight->iFunction);
	if (iCompare == 0)
	{
		iCompare = CAnalysis::CompareInts(psLeft->iLine, psRight->iLine);
	}
	if (iCompare == 0)
	{
		iCompare = CAnalysis::CompareInts(psLeft->iColumn, psRight->iColumn);
	}
	return iCompare;
}


//////////////////////////////////////////////////////////////////////////
//
// Every parameter of a function's definition (GetDefinitionParameter),
// sorted by its function and place, each with its position among the
// function's.
//
//////////////////////////////////////////////////////////////////////////
void CAnalysis::FindDefinitionParameters(CCPPIndex* pcIndex, CArrayDefinitionParameters* pasDest)
{
	CCPPIndexSymbol*		pcSymbol;
	SCPPIndexLocation*		psDeclaration;
	SDefinitionParameter*	psParameter;
	size					i;
	int32					iFunction;
	int32					iPosition;

	for (i = 0; i < pcIndex->NumSymbols(); i++)
	{
		psDeclaration = GetDefinitionParameter(pcIndex, i, &pcSymbol);
		if (!psDeclaration || !IsCPPFunctionKind(pcIndex->GetSymbol((size)psDeclaration->iContainer)->meKind))
		{
			continue;
		}
		psParameter = pasDest->Add();
		psParameter->iSymbol = (int32)i;
		psParameter->iFunction = psDeclaration->iContainer;
		psParameter->iLine = psDeclaration->iLine;
		psParameter->iColumn = psDeclaration->iColumn;
		psParameter->iPosition = 0;
	}
	pasDest->TimSort(CompareDefinitionParameters);

	iFunction = -1;
	iPosition = 0;
	for (i = 0; i < pasDest->NumElements(); i++)
	{
		psParameter = pasDest->Get(i);
		if (psParameter->iFunction != iFunction)
		{
			iFunction = psParameter->iFunction;
			iPosition = 0;
		}
		psParameter->iPosition = iPosition;
		iPosition++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// -1, 0 or 1 as iLeft is less than, the same as or more than iRight: a
// comparator's step.
//
//////////////////////////////////////////////////////////////////////////
int CAnalysis::CompareInts(int64 iLeft, int64 iRight)
{
	if (iLeft != iRight)
	{
		return (iLeft < iRight) ? -1 : 1;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// -1, 0 or 1 by a hash, unsigned, then a body, then a statement in it.
//
//////////////////////////////////////////////////////////////////////////
int CAnalysis::CompareHashPlaces(uint64 uiLeftHash, int32 iLeftBody, int32 iLeftStatement, uint64 uiRightHash, int32 iRightBody, int32 iRightStatement)
{
	int	iCompare;

	if (uiLeftHash != uiRightHash)
	{
		return (uiLeftHash < uiRightHash) ? -1 : 1;
	}
	iCompare = CompareInts(iLeftBody, iRightBody);
	if (iCompare == 0)
	{
		iCompare = CompareInts(iLeftStatement, iRightStatement);
	}
	return iCompare;
}


//////////////////////////////////////////////////////////////////////////
//
// A hash of a run of values, with the next one, uiValue, in it.
//
//////////////////////////////////////////////////////////////////////////
uint64 CAnalysis::MixHash(uint64 uiHash, uint64 uiValue)
{
	uiHash ^= uiValue + 0x9E3779B97F4A7C15ULL + (uiHash << 6) + (uiHash >> 2);
	return uiHash * 0x100000001B3ULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether iLeft in one piece of code can be iRight in the other, each
// name always the same other name.  paiPairs has the names matched
// already, two by two, and gets these if both are new.
//
//////////////////////////////////////////////////////////////////////////
bool CAnalysis::MatchRenamed(CArrayInt* paiPairs, int32 iLeft, int32 iRight)
{
	size	i;

	for (i = 0; i < paiPairs->NumElements(); i += 2)
	{
		if ((paiPairs->GetValue(i) == iLeft) || (paiPairs->GetValue(i + 1) == iRight))
		{
			return (paiPairs->GetValue(i) == iLeft) && (paiPairs->GetValue(i + 1) == iRight);
		}
	}
	paiPairs->Add(iLeft);
	paiPairs->Add(iRight);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Places in order of the index's file, line and column: where only
// grouping and an order that doesn't change matter, not the files' names'.
//
//////////////////////////////////////////////////////////////////////////
int CAnalysis::CompareFilePlaces(uint32 uiLeftFile, int32 iLeftLine, int32 iLeftColumn, uint32 uiRightFile, int32 iRightLine, int32 iRightColumn)
{
	if (uiLeftFile != uiRightFile)
	{
		return (uiLeftFile < uiRightFile) ? -1 : 1;
	}
	if (iLeftLine != iRightLine)
	{
		return (iLeftLine < iRightLine) ? -1 : 1;
	}
	if (iLeftColumn != iRightColumn)
	{
		return (iLeftColumn < iRightColumn) ? -1 : 1;
	}
	return 0;
}
