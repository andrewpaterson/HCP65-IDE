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
// class is ps, as to a struct.  An axis letter stays in the name: x1 is
// fX1, not f1 as y1 would be too; so does a letter with only digits
// after it, a row's label: c1 is iC1.  A char* is text, sz, or one char
// read or written through it, pc; a char** is neither.
//
//////////////////////////////////////////////////////////////////////////
void TestParameterPrefixFound(void)
{
	CIndexedText	cText;
	CChars			sz;
	CChars			szKey;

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
}\n\
void Line(float x1, float y1, int xStart)\n\
{\n\
}\n\
void Corner(int c1, float b2)\n\
{\n\
}\n\
void Read(char* pcDest, char* szName, char** pcList)\n\
{\n\
}\n");

	AssertString("\
Output/ParameterPrefix/A.cpp:4:31: warning: [ParameterPrefix] Parameter pszWrong's type is CGood*, so its prefix is pc, not psz.  Rename it pcWrong.\n\
Output/ParameterPrefix/A.cpp:4:57: warning: [ParameterPrefix] Parameter bWrong's type is int, so its prefix is i, not b.  Rename it iWrong.\n\
Output/ParameterPrefix/A.cpp:7:34: warning: [ParameterPrefix] Parameter pV's type is SValue*, so its prefix is ps, not p.  Rename it psV.\n\
Output/ParameterPrefix/A.cpp:7:46: warning: [ParameterPrefix] Parameter szDest's type is CChars*, so its prefix is psz, not sz.  Rename it pszDest.\n\
Output/ParameterPrefix/A.cpp:10:17: warning: [ParameterPrefix] Parameter x1's type is float, so its prefix is f.  Rename it fX1.\n\
Output/ParameterPrefix/A.cpp:10:27: warning: [ParameterPrefix] Parameter y1's type is float, so its prefix is f.  Rename it fY1.\n\
Output/ParameterPrefix/A.cpp:10:35: warning: [ParameterPrefix] Parameter xStart's type is int, so its prefix is i.  Rename it iXStart.\n\
Output/ParameterPrefix/A.cpp:13:17: warning: [ParameterPrefix] Parameter c1's type is int, so its prefix is i.  Rename it iC1.\n\
Output/ParameterPrefix/A.cpp:13:27: warning: [ParameterPrefix] Parameter b2's type is float, so its prefix is f.  Rename it fB2.\n\
Output/ParameterPrefix/A.cpp:16:46: warning: [ParameterPrefix] Parameter pcList's type is char**, so its prefix is psz, not pc.  Rename it pszList.\n\
Analysed 1 files: 10 warnings, 0 for review, 0 suppressed.\n\
  ParameterPrefix (warning): 10\n", cText.Run(&sz));

	//Each one's fix is Rename, of the parameter by its key (its place), to the name the message gives.
	AssertInt(IF_Rename, cText.mcAnalysis.GetFinding(0)->eFix);
	szKey.Init(cText.mcAnalysis.GetFinding(0)->szSymbol);
	PortableFindingFiles(&szKey);
	AssertString("@Output/ParameterPrefix/A.cpp:4:24:pszWrong", szKey.Text());
	szKey.Kill();
	AssertString("pcWrong", cText.mcAnalysis.GetFinding(0)->szNewName.Text());
	AssertString("psV", cText.mcAnalysis.GetFinding(2)->szNewName.Text());
	AssertString("fX1", cText.mcAnalysis.GetFinding(4)->szNewName.Text());
	AssertString("iXStart", cText.mcAnalysis.GetFinding(6)->szNewName.Text());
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

