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
#include "InspectionLib/ParameterPrefix.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// Parameters whose prefix isn't their type's are reported; not those
// that follow it, nor a parameter with no prefix.  A pointer to a value
// class is ps, as to a struct.
//
//////////////////////////////////////////////////////////////////////////
void TestParameterPrefixFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "ParameterPrefix");
	cText.AddWritten("Output/ParameterPrefix/A.cpp", "\
class CChars {};\n\
class CGood {};\n\
class SValue { public: float x; };\n\
void Go(CGood* pcGood, CGood* pszWrong, int iCount, int bWrong, const char* szText, CChars& szName, int x)\n\
{\n\
}\n\
void Add(SValue* psDest, SValue* pV, CChars* szDest)\n\
{\n\
}\n");

	AssertString("\
Output/ParameterPrefix/A.cpp:4:31: note: [ParameterPrefix] Parameter pszWrong's type is CGood*, so its prefix is pc, not psz.  Rename it pcWrong.\n\
Output/ParameterPrefix/A.cpp:4:57: note: [ParameterPrefix] Parameter bWrong's type is int, so its prefix is i, not b.  Rename it iWrong.\n\
Output/ParameterPrefix/A.cpp:7:34: note: [ParameterPrefix] Parameter pV's type is SValue*, so its prefix is ps, not p.  Rename it psV.\n\
Output/ParameterPrefix/A.cpp:7:46: note: [ParameterPrefix] Parameter szDest's type is CChars*, so its prefix is psz, not sz.  Rename it pszDest.\n\
Analysed 1 files: 0 warnings, 4 for review, 0 suppressed.\n\
  ParameterPrefix (review): 4\n", cText.Run(&sz));

	//Each one's fix is Rename, of the parameter by its key (its place), to the name the message gives.
	AssertInt(IF_Rename, cText.mcAnalysis.GetFinding(0)->eFix);
	AssertString("@Output/ParameterPrefix/A.cpp:4:24:pszWrong", cText.mcAnalysis.GetFinding(0)->szSymbol.Text());
	AssertString("pcWrong", cText.mcAnalysis.GetFinding(0)->szNewName.Text());
	AssertString("psV", cText.mcAnalysis.GetFinding(2)->szNewName.Text());
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A parameter's prefix is its lower case letters before a capital; where
// a parameter starts is after the ( or , before it, outside < >.
//
//////////////////////////////////////////////////////////////////////////
void TestParameterPrefixReading(void)
{
	CChars	szPrefix;

	AssertTrue(CParameterPrefix::ReadLowerPrefix("pcFile", 0, &szPrefix));
	AssertString("pc", szPrefix.Text());
	szPrefix.Kill();
	AssertTrue(CParameterPrefix::ReadLowerPrefix("mpcFile", 1, &szPrefix));
	AssertString("pc", szPrefix.Text());
	szPrefix.Kill();
	AssertFalse(CParameterPrefix::ReadLowerPrefix("index", 0, &szPrefix));
	AssertFalse(CParameterPrefix::ReadLowerPrefix("Name", 0, &szPrefix));
	AssertInt(15, CParameterPrefix::FindParameterStart("void Go(int iA, CMap<int, int>* pcMap)", 32));
	AssertInt(8, CParameterPrefix::FindParameterStart("void Go(int iA, CMap<int, int>* pcMap)", 12));
	AssertInt(0, CParameterPrefix::FindParameterStart("	int iA", 6));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestParameterPrefix(void)
{
	BeginTests();

	TestParameterPrefixFound();
	TestParameterPrefixReading();

	TestStatistics();
}

