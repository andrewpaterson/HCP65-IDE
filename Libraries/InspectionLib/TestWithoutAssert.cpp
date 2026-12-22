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
#include "BaseLib/ArrayInt.h"
#include "CppCompilerLib/CPPIndex.h"
#include "Analysis.h"
#include "TestWithoutAssert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CTestWithoutAssert::GetName(void)
{
	return "TestWithoutAssert";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CTestWithoutAssert::GetFinds(void)
{
	return "A test (what a suite's runner calls between `#!text BeginTests` and `#!text TestStatistics`, named "
		"`#!text Test...`, with no parameters) that asserts nothing, itself or through anything of the tests' it "
		"calls, at any depth: it passes whatever the code does.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CTestWithoutAssert::GetDo(void)
{
	return "Assert what it should find.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CTestWithoutAssert::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// The tests' bodies.
//
//////////////////////////////////////////////////////////////////////////
bool CTestWithoutAssert::IsForTests(void)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The tests' functions that assert found, to a fixed point; then each
// test function not among them reported.
//
//////////////////////////////////////////////////////////////////////////
void CTestWithoutAssert::Inspect(CAnalysis* pcAnalysis)
{
	CArrayInt	aiBodies;
	size		i;
	bool		bChanged;
	const char*	szName;

	mpcAnalysis = pcAnalysis;
	mpcBodies = pcAnalysis->GetIndex()->GetBodies();
	mcAsserting.Init();
	mcFunctions.Init();
	mcTests.Init();
	CAnalysis::FindBodyFunctions(pcAnalysis->GetIndex(), &mcFunctions);
	aiBodies.Init();
	for (i = 0; i < mpcBodies->NumBodies(); i++)
	{
		mpsBody = mpcBodies->GetBody(i);
		if (pcAnalysis->IsAnalysed(pcAnalysis->GetIndex()->GetFileName(mpsBody->uiFile)) && !pcAnalysis->IsAnalysedBody(mpsBody))
		{
			aiBodies.Add((int32)i);
		}
	}
	FindTests(&aiBodies);
	do
	{
		bChanged = false;
		for (i = 0; i < aiBodies.NumElements(); i++)
		{
			mpsBody = mpcBodies->GetBody((size)aiBodies.GetValue(i));
			miTokens = (int32)mpsBody->maiTokens.NumElements();
			szName = GetFunctionName();
			if (!mcAsserting.HasKey(szName) && IsAsserting())
			{
				mcAsserting.FindOrAddIndex(szName);
				bChanged = true;
			}
		}
	}
	while (bChanged);

	for (i = 0; i < aiBodies.NumElements(); i++)
	{
		mpsBody = mpcBodies->GetBody((size)aiBodies.GetValue(i));
		miTokens = (int32)mpsBody->maiTokens.NumElements();
		szName = GetFunctionName();
		if (StringStartsWith(szName, "Test") && (szName[4] >= 'A') && (szName[4] <= 'Z') && !mcAsserting.HasKey(szName) && mcTests.HasKey(szName) && IsWithoutParameters())
		{
			ReportBody("This test asserts nothing, nor does anything it calls: it passes whatever the code does.  Assert what it should find.");
		}
	}
	aiBodies.Kill();
	mcTests.Kill();
	mcFunctions.Kill();
	mcAsserting.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The tests: what a suite's runner (a body calling BeginTests, a macro of
// PrivateBeginTests) calls before TestStatistics, by name.  A function named Test... that only a
// test calls is a helper.
//
//////////////////////////////////////////////////////////////////////////
void CTestWithoutAssert::FindTests(CArrayInt* paiBodies)
{
	size	i;
	int32	j;
	int32	iBegin;

	for (i = 0; i < paiBodies->NumElements(); i++)
	{
		mpsBody = mpcBodies->GetBody((size)paiBodies->GetValue(i));
		miTokens = (int32)mpsBody->maiTokens.NumElements();
		for (iBegin = 0; (iBegin < miTokens) && !IsCall(iBegin, "BeginTests") && !IsCall(iBegin, "PrivateBeginTests"); iBegin++)
		{
		}
		for (j = iBegin + 1; (j < miTokens) && !IsCall(j, "TestStatistics"); j++)
		{
			if (IsName(j) && Is(j + 1, "(") && StringStartsWith(Text(j), "Test"))
			{
				mcTests.FindOrAddIndex(Text(j));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the body's function takes no parameters, as a test does: one
// that takes some is a helper (TestKernalRead32(ppuiMemory)).  Its
// symbol by its name; an overloaded name is taken as a helper's.
//
//////////////////////////////////////////////////////////////////////////
bool CTestWithoutAssert::IsWithoutParameters(void)
{
	CCPPIndexSymbol*	pcSymbol;
	const char*			szKey;
	size				uiOpen;

	pcSymbol = GetBodySymbol(&mcFunctions);
	if (pcSymbol == NULL)
	{
		return false;
	}
	szKey = pcSymbol->mszKey.Text();
	CAnalysis::FindFunctionName(szKey, &uiOpen);
	return CAnalysis::CountParameters(szKey, uiOpen) == 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the body calls an Assert function (the Assert macros expand to
// PrivateAssert...), or a function of the tests found to assert.
//
//////////////////////////////////////////////////////////////////////////
bool CTestWithoutAssert::IsAsserting(void)
{
	int32	i;

	for (i = 0; i < miTokens; i++)
	{
		if (IsName(i) && Is(i + 1, "(") && (StringStartsWith(Text(i), "Assert") || StringStartsWith(Text(i), "PrivateAssert") || mcAsserting.HasKey(Text(i))))
		{
			return true;
		}
	}
	return false;
}

