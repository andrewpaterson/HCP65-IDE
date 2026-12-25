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
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A local Init and returned from before its Kill; one Killed twice; one
// used after its Kill; one that runs to the end of the function Init; a
// Read that fails of one already Init.
//
//////////////////////////////////////////////////////////////////////////
void TestKillPathsFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "KillPaths");
	cText.AddWritten("Output/KillPaths/A.cpp", "\
class CList\n\
{\n\
public:\n\
	int		miCount;\n\
\n\
	void	Init(void);\n\
	void	Kill(void);\n\
	int		Count(void);\n\
};\n\
\n\
bool Leaks(int a)\n\
{\n\
	CList	cList;\n\
\n\
	cList.Init();\n\
	if (a > 0)\n\
	{\n\
		return false;\n\
	}\n\
	cList.Kill();\n\
	return true;\n\
}\n\
\n\
void Twice(int a)\n\
{\n\
	CList	cList;\n\
\n\
	cList.Init();\n\
	if (a > 0)\n\
	{\n\
		cList.Kill();\n\
	}\n\
	cList.Kill();\n\
}\n\
\n\
int After(void)\n\
{\n\
	CList	cList;\n\
\n\
	cList.Init();\n\
	cList.Kill();\n\
	return cList.Count();\n\
}\n\
\n\
void FallsOff(void)\n\
{\n\
	CList	cList;\n\
\n\
	cList.Init();\n\
	cList.Count();\n\
}\n\
\n\
class CText\n\
{\n\
public:\n\
	CText*	Init(void);\n\
	CText*	Append(int i);\n\
	void	DumpKill(void);\n\
	void	Kill(void);\n\
	bool	ReadString(int i);\n\
};\n\
\n\
bool Reads(int i)\n\
{\n\
	CText	cText;\n\
\n\
	cText.Init();\n\
	if (!cText.ReadString(i))\n\
	{\n\
		return false;\n\
	}\n\
	cText.Kill();\n\
	return true;\n\
}");
	AssertString("\
Output/KillPaths/A.cpp:18:3: note: [KillPaths] cList is Init on a path to this return and isn't Killed: what it holds is lost.  Kill it first.\n\
Output/KillPaths/A.cpp:33:2: note: [KillPaths] cList may be Killed twice: a path reaches this Kill after another with no Init between.  Kill it once.\n\
Output/KillPaths/A.cpp:42:9: note: [KillPaths] cList is used after its Kill on a path to here.  Use it before the Kill, or Init it again first.\n\
Output/KillPaths/A.cpp:51:1: note: [KillPaths] cList is Init on a path to the end of the function and isn't Killed: what it holds is lost.  Kill it first.\n\
Output/KillPaths/A.cpp:70:3: note: [KillPaths] cText is Init on a path to this return and isn't Killed: what it holds is lost.  Kill it first.\n\
Analysed 1 files: 0 warnings, 5 for review, 0 suppressed.\n\
  KillPaths (review): 5\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Killed on every path; handed on to a function by its address; returned
// as a whole; a class with no Kill; an Init that failed; Killed by
// CreateAndKill; Init again by a Read after its Kill; a class whose Kill
// is {}, in the class or outside it; Killed through what its Init
// returns; a Read that was to Init it failing.
//
//////////////////////////////////////////////////////////////////////////
void TestKillPathsNotFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "KillPaths");
	cText.AddWritten("Output/KillPaths/A.cpp", "\
class CList\n\
{\n\
public:\n\
	int		miCount;\n\
\n\
	void	Init(void);\n\
	void	Kill(void);\n\
	int		Count(void);\n\
};\n\
\n\
class CView\n\
{\n\
public:\n\
	void	Init(void);\n\
};\n\
\n\
int Fine(int a)\n\
{\n\
	CList	cList;\n\
	int		iCount;\n\
\n\
	cList.Init();\n\
	if (a > 0)\n\
	{\n\
		cList.Kill();\n\
		return 0;\n\
	}\n\
	iCount = cList.Count();\n\
	cList.Kill();\n\
	return iCount;\n\
}\n\
\n\
void KillList(CList* pcList);\n\
void HandedOn(void)\n\
{\n\
	CList	cList;\n\
\n\
	cList.Init();\n\
	KillList(&cList);\n\
}\n\
\n\
CList Made(void)\n\
{\n\
	CList	cList;\n\
\n\
	cList.Init();\n\
	return cList;\n\
}\n\
\n\
void Viewed(void)\n\
{\n\
	CView	cView;\n\
\n\
	cView.Init();\n\
}\n\
class CMaker\n\
{\n\
public:\n\
	bool	Init(int i);\n\
	int		CreateAndKill(void);\n\
	void	Kill(void);\n\
	bool	ReadString(int i);\n\
};\n\
\n\
int Made(int i)\n\
{\n\
	CMaker	cMaker;\n\
\n\
	if (!cMaker.Init(i))\n\
	{\n\
		return 0;\n\
	}\n\
	return cMaker.CreateAndKill();\n\
}\n\
\n\
class CRect\n\
{\n\
public:\n\
	int		miLeft;\n\
\n\
	void	Init(int iLeft);\n\
	void	Kill(void) {}\n\
};\n\
\n\
template<class V>\n\
class CSpan\n\
{\n\
public:\n\
	V		mLeft;\n\
\n\
	void	Init(V left);\n\
	void	Kill(void);\n\
};\n\
\n\
template<class V>\n\
void CSpan<V>::Kill(void)\n\
{\n\
}\n\
\n\
int Bounds(int i)\n\
{\n\
	CRect		cRect;\n\
	CSpan<int>	cSpan;\n\
\n\
	cRect.Init(i);\n\
	cSpan.Init(i);\n\
	return cRect.miLeft + cSpan.mLeft;\n\
}\n\
\n\
bool Reread(int n)\n\
{\n\
	CMaker	cMaker;\n\
	int		i;\n\
\n\
	for (i = 0; i < n; i++)\n\
	{\n\
		cMaker.ReadString(i);\n\
		cMaker.Kill();\n\
	}\n\
	return true;\n\
}\n\
\n\
class CText\n\
{\n\
public:\n\
	CText*	Init(void);\n\
	CText*	Append(int i);\n\
	void	DumpKill(void);\n\
	void	Kill(void);\n\
	bool	ReadString(int i);\n\
};\n\
\n\
void Dumped(int i)\n\
{\n\
	CText	cText;\n\
\n\
	cText.Init()->Append(i)->DumpKill();\n\
}\n\
\n\
bool Fresh(int i)\n\
{\n\
	CText	cText;\n\
\n\
	if (!cText.ReadString(i))\n\
	{\n\
		return false;\n\
	}\n\
	cText.Kill();\n\
	return true;\n\
}");
	AssertString("\
Analysed 1 files: 0 warnings, 0 for review, 0 suppressed.\n\
  KillPaths (review): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A local Init under a condition and Killed under it again isn't left
// Init: the condition repeated, a flag set with its Init.  It is if the
// condition's local is written between, and where a result written
// again is tested on the way out.
//
//////////////////////////////////////////////////////////////////////////
void TestKillPathsConditions(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "KillPaths");
	cText.AddWritten("Output/KillPaths/A.cpp", "\
class CList\n\
{\n\
public:\n\
	void	Init(void);\n\
	void	Kill(void);\n\
	void	Add(int i);\n\
};\n\
\n\
void Work(void);\n\
bool Get(void);\n\
\n\
void Uses(int iUses)\n\
{\n\
	CList	cList;\n\
\n\
	if (iUses > 0)\n\
	{\n\
		cList.Init();\n\
	}\n\
	Work();\n\
	if (iUses > 0)\n\
	{\n\
		cList.Add(1);\n\
		cList.Kill();\n\
	}\n\
}\n\
\n\
void Flag(int* pi, int n)\n\
{\n\
	CList	cList;\n\
	bool	bMade;\n\
	int		i;\n\
\n\
	bMade = false;\n\
	for (i = 0; i < n; i++)\n\
	{\n\
		if (!bMade)\n\
		{\n\
			cList.Init();\n\
			bMade = true;\n\
		}\n\
		cList.Add(pi[i]);\n\
	}\n\
	if (bMade)\n\
	{\n\
		cList.Kill();\n\
	}\n\
}\n\
\n\
void Written(bool p)\n\
{\n\
	CList	cList;\n\
\n\
	if (p)\n\
	{\n\
		cList.Init();\n\
	}\n\
	p = Get();\n\
	if (p)\n\
	{\n\
		cList.Kill();\n\
	}\n\
}\n\
\n\
enum EResult { R_Success, R_Fail };\n\
EResult Check(void);\n\
\n\
EResult Validated(void)\n\
{\n\
	CList	cList;\n\
	EResult	eResult;\n\
\n\
	cList.Init();\n\
	eResult = Check();\n\
	if (eResult == R_Success)\n\
	{\n\
		eResult = Check();\n\
		if (eResult != R_Success) { return eResult; }\n\
	}\n\
	cList.Kill();\n\
	return eResult;\n\
}\n\
");
	AssertString("\
Output/KillPaths/A.cpp:63:1: note: [KillPaths] cList is Init on a path to the end of the function and isn't Killed: what it holds is lost.  Kill it first.\n\
Output/KillPaths/A.cpp:78:31: note: [KillPaths] cList is Init on a path to this return and isn't Killed: what it holds is lost.  Kill it first.\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
  KillPaths (review): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A question about a Kill (CanKill) and a setting (KillElements) aren't
// Kills; what a test asserts after one is what the Kill leaves; a member
// set after it fills the local again; a class with a destructor, its own
// or its base's, cleans itself up.  A use outside the assert is still one,
// and a ~ that isn't a destructor's name isn't one.
//
//////////////////////////////////////////////////////////////////////////
void TestKillPathsLeft(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "KillPaths");
	cText.AddWritten("Output/KillPaths/A.cpp", "\
class CList\n\
{\n\
public:\n\
	int		miCount;\n\
\n\
	void	Init(void);\n\
	void	Kill(void);\n\
	int		Count(void);\n\
	bool	CanKill(void);\n\
	void	KillElements(bool bKill);\n\
};\n\
\n\
void PrivateAssertInt(int iExpected, int iActual);\n\
\n\
void Asked(void)\n\
{\n\
	CList	cList;\n\
\n\
	cList.Init();\n\
	cList.KillElements(false);\n\
	cList.Count();\n\
	cList.CanKill();\n\
	cList.Kill();\n\
	PrivateAssertInt(0, cList.Count());\n\
	PrivateAssertInt(0, cList.miCount);\n\
}\n\
\n\
void Filled(int n)\n\
{\n\
	CList	cList;\n\
	int		i;\n\
\n\
	for (i = 0; i < n; i++)\n\
	{\n\
		cList.miCount = i;\n\
		cList.Count();\n\
		cList.Kill();\n\
	}\n\
}\n\
\n\
class CBase;\n\
class CBase\n\
{\n\
public:\n\
	int		miHeld;\n\
\n\
	~CBase();\n\
	void	Init(void);\n\
	void	Kill(void);\n\
};\n\
\n\
class CDerived : public CBase\n\
{\n\
public:\n\
	int		miMore;\n\
};\n\
\n\
void Leaves(void)\n\
{\n\
	CBase		cBase;\n\
	CDerived	cDerived;\n\
\n\
	cBase.Init();\n\
	cDerived.Init();\n\
}\n\
\n\
int Used(void)\n\
{\n\
	CList	cList;\n\
\n\
	cList.Init();\n\
	cList.Kill();\n\
	PrivateAssertInt(0, cList.Count());\n\
	return cList.miCount;\n\
}\n\
\n\
int Masked(int i)\n\
{\n\
	CList	cList;\n\
\n\
	cList.Init();\n\
	return ~i;\n\
}\n");
	AssertString("\
Output/KillPaths/A.cpp:74:9: note: [KillPaths] cList is used after its Kill on a path to here.  Use it before the Kill, or Init it again first.\n\
Output/KillPaths/A.cpp:82:2: note: [KillPaths] cList is Init on a path to this return and isn't Killed: what it holds is lost.  Kill it first.\n\
Analysed 1 files: 0 warnings, 2 for review, 0 suppressed.\n\
  KillPaths (review): 2\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A local whose own functions make it ready and end it: a store's Open
// and Close, in its class or its base, by the functions they call, but
// not those that Init and Kill only a local of theirs.  A Read tested
// by == false (ReturnOnFalse) or asserted false holds nothing; a Fake
// after a Kill may be used.  A comment before the } keeps what is found
// there.
//
//////////////////////////////////////////////////////////////////////////
void TestKillPathsReadied(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "KillPaths");
	cText.AddWritten("Output/KillPaths/A.cpp", "\
class CList\n\
{\n\
public:\n\
	int		miCount;\n\
\n\
	void	Init(void);\n\
	void	Kill(void);\n\
	int		Count(void);\n\
	bool	ReadList(int i);\n\
	void	Fake(void);\n\
};\n\
\n\
struct SStore\n\
{\n\
	CList	cList;\n\
\n\
	void Open(void)\n\
	{\n\
		cList.Init();\n\
	}\n\
\n\
	void Close(void)\n\
	{\n\
		KillList();\n\
	}\n\
\n\
	void Kill(void)\n\
	{\n\
		cList.Kill();\n\
	}\n\
\n\
	void Look(void)\n\
	{\n\
		CList	cOther;\n\
\n\
		cOther.Init();\n\
		cOther.Kill();\n\
	}\n\
\n\
private:\n\
	void KillList(void)\n\
	{\n\
		cList.Kill();\n\
	}\n\
};\n\
\n\
struct SMade : public SStore\n\
{\n\
	void Init(void)\n\
	{\n\
		Open();\n\
	}\n\
};\n\
\n\
void PrivateAssertBool(bool bExpected, bool bActual);\n\
\n\
void Reopened(void)\n\
{\n\
	SStore	sStore;\n\
\n\
	sStore.Open();\n\
	sStore.Kill();\n\
	sStore.Open();\n\
	sStore.Look();\n\
	sStore.Kill();\n\
}\n\
\n\
void Closed(void)\n\
{\n\
	SMade	sMade;\n\
\n\
	sMade.Init();\n\
	sMade.Close();\n\
}\n\
\n\
void Looked(void)\n\
{\n\
	SMade	sMade;\n\
\n\
	sMade.Init();\n\
	sMade.Kill();\n\
	sMade.Look();\n\
}\n\
\n\
void Left(void)\n\
{\n\
	SMade	sMade;\n\
\n\
	sMade.Init();\n\
	sMade.Look();\n\
}\n\
\n\
bool Tested(int i)\n\
{\n\
	CList	cList;\n\
\n\
	if (cList.ReadList(i) == false)\n\
	{\n\
		return false;\n\
	}\n\
	cList.Kill();\n\
	return true;\n\
}\n\
\n\
bool TestedOther(int i)\n\
{\n\
	CList	cList;\n\
\n\
	if (cList.ReadList(i) == true)\n\
	{\n\
		return false;\n\
	}\n\
	cList.Kill();\n\
	return true;\n\
}\n\
\n\
void Asserted(int i)\n\
{\n\
	CList	cList;\n\
\n\
	PrivateAssertBool(false, cList.ReadList(i));\n\
}\n\
\n\
void AssertedRead(int i)\n\
{\n\
	CList	cList;\n\
\n\
	PrivateAssertBool(true, cList.ReadList(i));\n\
}\n\
\n\
void Borrowed(void)\n\
{\n\
	CList	cList;\n\
\n\
	cList.Init();\n\
	cList.Kill();\n\
	cList.Fake();\n\
	cList.Count();\n\
	cList.Kill();\n\
}\n\
\n\
void Kept(void)\n\
{\n\
	CList	cList;\n\
\n\
	cList.Init();\n\
	//noinspection KillPaths: kept.\n\
}\n");
	AssertString("\
Output/KillPaths/A.cpp:82:2: note: [KillPaths] sMade is used after its Kill on a path to here.  Use it before the Kill, or Init it again first.\n\
Output/KillPaths/A.cpp:91:1: note: [KillPaths] sMade is Init on a path to the end of the function and isn't Killed: what it holds is lost.  Kill it first.\n\
Output/KillPaths/A.cpp:111:3: note: [KillPaths] cList is Init on a path to this return and isn't Killed: what it holds is lost.  Kill it first.\n\
Output/KillPaths/A.cpp:129:1: note: [KillPaths] cList is Init on a path to the end of the function and isn't Killed: what it holds is lost.  Kill it first.\n\
Analysed 1 files: 0 warnings, 4 for review, 1 suppressed.\n\
  KillPaths (review): 4, 1 suppressed\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestKillPaths(void)
{
	BeginTests();

	TestKillPathsFound();
	TestKillPathsNotFound();
	TestKillPathsConditions();
	TestKillPathsLeft();
	TestKillPathsReadied();

	TestStatistics();
}
