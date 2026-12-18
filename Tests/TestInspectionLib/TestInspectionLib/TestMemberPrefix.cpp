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
#include "InspectionLib/MemberPrefix.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A member whose prefix doesn't follow its type is reported with the one
// it should have; one that does is not, nor one of a typedef's type or a
// collection's, nor one a ruling accepts both ways (a size as i, a class
// as s).
//
//////////////////////////////////////////////////////////////////////////
void TestMemberPrefixFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "MemberPrefix");
	cText.AddWritten("Output/MemberPrefix/A.cpp", "\
typedef unsigned int uint32;\n\
typedef unsigned long size;\n\
typedef int TD;\n\
template<class M> class Ptr {};\n\
class CA {};\n\
struct SB {};\n\
enum EC { EC_X };\n\
class CArrayFoo {};\n\
class CHolder : public CArrayFoo {};\n\
class CChars {};\n\
class CLargeChars {};\n\
typedef unsigned char uint8;\n\
union UValue { int i; float f; };\n\
class CAtomicInt { public: int miValue; };\n\
class SValue { public: float x; };\n\
class CThing\n\
{\n\
public:\n\
	int			miGood;\n\
	uint32		miBad;\n\
	size		miSize;\n\
	bool		mbFlag;\n\
	bool		miFlag;\n\
	CA			mcA;\n\
	CA			msA;\n\
	SB			msB;\n\
	SB			mcB;\n\
	CA*			mpcA;\n\
	CA*			mpA;\n\
	CA*			macA;\n\
	EC			meC;\n\
	EC			miC;\n\
	char*		mszName;\n\
	char		mszBuffer[32];\n\
	char*		mpcText;\n\
	TD			mbT;\n\
	CArrayFoo	maiFoo;\n\
	CHolder		mlcHolder;\n\
	void*		mpvData;\n\
	CChars		mszText;\n\
	CChars		mcText;\n\
	Ptr<CA>		mpPtr;\n\
	uint32		mbBit : 1;\n\
	unsigned	muiU;\n\
	unsigned	miU;\n\
	const CA*	mpcConst;\n\
	CA**		mppcA;\n\
	int			miArray[4];\n\
	int			mName;\n\
	int			mutex;\n\
	UValue		muValue;\n\
	UValue		mcValue;\n\
	SB			maasB[2][3];\n\
	SB			masB[2][3];\n\
	size*		mpauiCounts;\n\
	uint8*		mszUTF8;\n\
	CLargeChars	mszLarge;\n\
	CAtomicInt	miCount;\n\
	CAtomicInt	mcCount;\n\
	SValue		msValue;\n\
	SValue		mcValue2;\n\
};\n\
struct VkThing\n\
{\n\
	uint32	maxCount;\n\
};\n");

	AssertString("\
Output/MemberPrefix/A.cpp:20:10: warning: [MemberPrefix] CThing::miBad's type is uint32, so its prefix is ui, not i.  Rename it muiBad.\n\
Output/MemberPrefix/A.cpp:23:8: warning: [MemberPrefix] CThing::miFlag's type is bool, so its prefix is b, not i.  Rename it mbFlag.\n\
Output/MemberPrefix/A.cpp:27:7: warning: [MemberPrefix] CThing::mcB's type is SB, so its prefix is s, not c.  Rename it msB.\n\
Output/MemberPrefix/A.cpp:29:8: warning: [MemberPrefix] CThing::mpA's type is CA*, so its prefix is pc, not p.  Rename it mpcA.\n\
Output/MemberPrefix/A.cpp:32:7: warning: [MemberPrefix] CThing::miC's type is EC, so its prefix is e, not i.  Rename it meC.\n\
Output/MemberPrefix/A.cpp:35:9: warning: [MemberPrefix] CThing::mpcText's type is char*, so its prefix is sz, not pc.  Rename it mszText.\n\
Output/MemberPrefix/A.cpp:45:11: warning: [MemberPrefix] CThing::miU's type is unsigned int, so its prefix is ui, not i.  Rename it muiU.\n\
Output/MemberPrefix/A.cpp:48:8: warning: [MemberPrefix] CThing::miArray's type is int[], so its prefix is ai, not i.  Rename it maiArray.\n\
Output/MemberPrefix/A.cpp:52:10: warning: [MemberPrefix] CThing::mcValue's type is UValue, so its prefix is u, not c.  Rename it muValue.\n\
Output/MemberPrefix/A.cpp:54:7: warning: [MemberPrefix] CThing::masB's type is SB[][], so its prefix is aas, not as.  Rename it maasB.\n\
Output/MemberPrefix/A.cpp:59:13: warning: [MemberPrefix] CThing::mcCount's type is CAtomicInt, so its prefix is i, not c.  Rename it miCount.\n\
Output/MemberPrefix/A.cpp:61:10: warning: [MemberPrefix] CThing::mcValue2's type is SValue, so its prefix is s, not c.  Rename it msValue2.\n\
Analysed 1 files: 12 warnings, 0 for review, 0 suppressed.\n\
  MemberPrefix (warning): 12\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The prefixes ReadPrefix takes from a member's name.
//
//////////////////////////////////////////////////////////////////////////
void TestMemberPrefixReadPrefix(void)
{
	CChars	sz;

	AssertTrue(CMemberPrefix::ReadPrefix("mpcIndex", &sz));
	AssertString("pc", sz.Text());
	sz.Kill();
	AssertTrue(CMemberPrefix::ReadPrefix("mui2", &sz));
	AssertString("ui", sz.Text());
	sz.Kill();
	AssertFalse(CMemberPrefix::ReadPrefix("mName", &sz));
	AssertFalse(CMemberPrefix::ReadPrefix("mutex", &sz));
	AssertFalse(CMemberPrefix::ReadPrefix("piCount", &sz));
}


//////////////////////////////////////////////////////////////////////////
//
// The declarations ReadDeclaration reads, and those it leaves.
//
//////////////////////////////////////////////////////////////////////////
void TestMemberPrefixReadDeclaration(void)
{
	SMemberDeclaration	s;

	AssertTrue(CMemberPrefix::ReadDeclaration("\tstatic const CFoo**\tmppcFoo;", 21, &s));
	AssertString("CFoo", s.szType.Text());
	AssertInt(2, s.iPointers);
	AssertInt(0, s.iArrays);
	s.szType.Kill();
	AssertTrue(CMemberPrefix::ReadDeclaration("\tunsigned long long\tmuiX[4];", 20, &s));
	AssertString("long long", s.szType.Text());
	AssertTrue(s.bUnsigned);
	AssertInt(1, s.iArrays);
	s.szType.Kill();
	AssertTrue(CMemberPrefix::ReadDeclaration("\tCArrayTemplate<SFoo, 4>\tmasFoo;", 25, &s));
	AssertString("CArrayTemplate<SFoo, 4>", s.szType.Text());
	s.szType.Kill();
	AssertTrue(CMemberPrefix::ReadDeclaration("\tSFoo\tmaasFoo[2][3];", 6, &s));
	AssertInt(2, s.iArrays);
	s.szType.Kill();
	AssertTrue(CMemberPrefix::ReadDeclaration("\tuint32\tmbOn : 1;", 8, &s));
	AssertInt(1, s.iBits);
	s.szType.Kill();
	AssertFalse(CMemberPrefix::ReadDeclaration("\tvoid (*mfCall)(int);", 8, &s));
	AssertFalse(CMemberPrefix::ReadDeclaration("\tCFoo&\tmcFoo;", 7, &s));
	AssertFalse(CMemberPrefix::ReadDeclaration("\tint\tmiA, miB;", 10, &s));
}


//////////////////////////////////////////////////////////////////////////
//
// The forms a declaration allows, the house's first.
//
//////////////////////////////////////////////////////////////////////////
void TestMemberPrefixMakeForms(void)
{
	SMemberDeclaration	s;
	CArrayChars			aszLetters;
	CArrayChars			aszForms;
	CChars				sz;

	AssertTrue(CMemberPrefix::ReadDeclaration("\tchar*\tmszName;", 7, &s));
	aszLetters.Init();
	AssertTrue(CMemberPrefix::GetPrimitiveLetters(&s, &aszLetters));
	aszForms.Init();
	CMemberPrefix::MakeForms(&s, &aszLetters, &aszForms);
	sz.Init();
	aszForms.Print(&sz);
	AssertString("sz\nac\npsz\npac\n", sz.Text());
	sz.Kill();
	aszForms.Kill();
	aszLetters.Kill();
	s.szType.Kill();

	AssertTrue(CMemberPrefix::ReadDeclaration("\tsize\tmauiCounts[4];", 6, &s));
	aszLetters.Init();
	AssertTrue(CMemberPrefix::GetPrimitiveLetters(&s, &aszLetters));
	aszForms.Init();
	CMemberPrefix::MakeForms(&s, &aszLetters, &aszForms);
	sz.Init();
	aszForms.Print(&sz);
	AssertString("aui\nai\n", sz.Text());
	sz.Kill();
	aszForms.Kill();
	aszLetters.Kill();
	s.szType.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The class names IsCollectionName takes for a collection's.
//
//////////////////////////////////////////////////////////////////////////
void TestMemberPrefixIsCollectionName(void)
{
	AssertTrue(CMemberPrefix::IsCollectionName("CArrayInt"));
	AssertTrue(CMemberPrefix::IsCollectionName("CIdentifierArray"));
	AssertTrue(CMemberPrefix::IsCollectionName("CHashMapString"));
	AssertTrue(CMemberPrefix::IsCollectionName("CSetInputDevice"));
	AssertFalse(CMemberPrefix::IsCollectionName("CSettings"));
	AssertFalse(CMemberPrefix::IsCollectionName("CIndexedFile"));
	AssertFalse(CMemberPrefix::IsCollectionName("CListener"));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMemberPrefix(void)
{
	BeginTests();

	TestMemberPrefixFound();
	TestMemberPrefixReadPrefix();
	TestMemberPrefixReadDeclaration();
	TestMemberPrefixMakeForms();
	TestMemberPrefixIsCollectionName();

	TestStatistics();
}

