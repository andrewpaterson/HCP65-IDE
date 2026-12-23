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
#include "TautologicalAssert.h"


//TestLib's asserts whose first two arguments are both expected values, a vector's x and y, with the actual third
//(AssertInt32Vec2(16, 16, &sSize)): the same tokens there say nothing.
static const char*	gaszExpectedPairAsserts[] = { "PrivateAssertIntVec2", "PrivateAssertInt32Vec2", NULL };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CTautologicalAssert::GetName(void)
{
	return "TautologicalAssert";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CTautologicalAssert::GetFinds(void)
{
	return "A test's TestLib assert that can't fail: its expected and actual the same tokens (`#!text AssertInt(i, "
		"i)`, `#!text AssertTrue(true)`).  Not `#!text AssertTrue(false)`, a test's \"not reached\".  The tests' "
		"files only.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CTautologicalAssert::GetDo(void)
{
	return "Assert what the test computed.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CTautologicalAssert::GetTier(void)
{
	return IT_Review;
}


//////////////////////////////////////////////////////////////////////////
//
// The tests' bodies.
//
//////////////////////////////////////////////////////////////////////////
bool CTautologicalAssert::IsForTests(void)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A call of TestLib's asserts (PrivateAssert..., which the Assert macros
// expand to: AssertTrue(a) is PrivateAssertBool(true, a, ...)) whose
// expected and actual are the same.  Two constants that differ always fail
// (AssertTrue(false), a test's "not reached"), which is meant.  Not an
// assert whose first two arguments are both expected
// (gaszExpectedPairAsserts).
//
//////////////////////////////////////////////////////////////////////////
void CTautologicalAssert::InspectToken(int32 iToken)
{
	int32	iFirst;
	int32	iFirstLast;
	int32	iSecond;
	int32	iSecondLast;
	CChars	szMessage;

	if (!StringStartsWith(Text(iToken), "PrivateAssert") || !IsCall(iToken, Text(iToken)))
	{
		return;
	}
	if (IsStringInList(Text(iToken), gaszExpectedPairAsserts))
	{
		return;
	}
	iFirst = FindArgument(iToken + 1, 0, &iFirstLast);
	iSecond = FindArgument(iToken + 1, 1, &iSecondLast);
	if ((iFirst < 0) || (iSecond < 0))
	{
		return;
	}
	if (IsSame(iFirst, iFirstLast, iSecond, iSecondLast) && !Mentions(iFirst, iFirstLast, "++") && !Mentions(iFirst, iFirstLast, "--"))
	{
		szMessage.Init("This assert compares ");
		AppendTokens(&szMessage, iFirst, iFirstLast);
		szMessage.Append(" with itself: it can't fail.  Compare what the test computed with what it should be.");
		Report(iToken, szMessage.Text());
		szMessage.Kill();
	}
}

