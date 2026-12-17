/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TestInspectionLib

Codaphela TestInspectionLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TestInspectionLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TestInspectionLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/Chars.h"
#include "TestLib/Assert.h"
#include "InspectionLib/NamingConvention.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A class not named C, a struct named C and an enum not named E are
// reported, and parameters whose prefix isn't their type's; not those
// that follow it, nor a parameter with no prefix.
//
//////////////////////////////////////////////////////////////////////////
void TestNamingConventionFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "NamingConvention");
	cText.AddWritten("Output/NamingConvention/A.cpp", "\
class CChars {};\n\
class CGood {};\n\
class Bad {};\n\
struct SGood {};\n\
struct S65Good {};\n\
struct CWrong {};\n\
enum EGood { EG_One };\n\
enum Colour { C_Red };\n\
void Go(CGood* pcGood, CGood* pszWrong, int iCount, int bWrong, const char* szText, CChars& szName, int x)\n\
{\n\
}\n");

	AssertString("\
Output/NamingConvention/A.cpp:3:7: note: [NamingConvention] Bad is a class, so its name starts C and a capital or a digit.  Rename it CBad.\n\
Output/NamingConvention/A.cpp:6:8: note: [NamingConvention] CWrong is a struct, so its name starts S and a capital or a digit.  Rename it SWrong.\n\
Output/NamingConvention/A.cpp:8:6: note: [NamingConvention] Colour is an enum, so its name starts E and a capital or a digit.  Rename it EColour.\n\
Output/NamingConvention/A.cpp:9:31: note: [NamingConvention] Parameter pszWrong's type is CGood*, so its prefix is pc, not psz.  Rename it pcWrong.\n\
Output/NamingConvention/A.cpp:9:57: note: [NamingConvention] Parameter bWrong's type is int, so its prefix is i, not b.  Rename it iWrong.\n\
Analysed 1 files: 0 warnings, 5 for review, 0 suppressed.\n\
  NamingConvention (review): 5\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A parameter's prefix is its lower case letters before a capital; where
// a parameter starts is after the ( or , before it, outside < >.
//
//////////////////////////////////////////////////////////////////////////
void TestNamingConventionReading(void)
{
	CChars	szPrefix;

	AssertTrue(CNamingConvention::ReadLowerPrefix("pcFile", 0, &szPrefix));
	AssertString("pc", szPrefix.Text());
	szPrefix.Kill();
	AssertTrue(CNamingConvention::ReadLowerPrefix("mpcFile", 1, &szPrefix));
	AssertString("pc", szPrefix.Text());
	szPrefix.Kill();
	AssertFalse(CNamingConvention::ReadLowerPrefix("index", 0, &szPrefix));
	AssertFalse(CNamingConvention::ReadLowerPrefix("Name", 0, &szPrefix));
	AssertInt(15, CNamingConvention::FindParameterStart("void Go(int iA, CMap<int, int>* pcMap)", 32));
	AssertInt(8, CNamingConvention::FindParameterStart("void Go(int iA, CMap<int, int>* pcMap)", 12));
	AssertInt(0, CNamingConvention::FindParameterStart("	int iA", 6));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNamingConvention(void)
{
	BeginTests();

	TestNamingConventionFound();
	TestNamingConventionReading();

	TestStatistics();
}

