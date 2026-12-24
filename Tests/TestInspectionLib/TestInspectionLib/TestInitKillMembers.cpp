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


//The classes both tests read: a list with a Kill, a vector without one, and a class inited and killed.
static const char* gszInitKillMembersText = "\
class CList\n\
{\n\
public:\n\
	void Init(void);\n\
	void Kill(void);\n\
};\n\
typedef CList CNames;\n\
struct SVector\n\
{\n\
	float x;\n\
	void Init(float f);\n\
};\n\
class CBox\n\
{\n\
public:\n\
	int	miX;\n\
	void Init(void);\n\
	void Kill(void);\n\
};\n\
void CBox::Kill(void)\n\
{\n\
	miX = 0;\n\
}\n\
class CHolder\n\
{\n\
public:\n\
	CList	mcFirst;\n\
	CNames	mcSecond;\n\
	CList	mcThird;\n\
	SVector	msPlace;\n\
	CBox	mcBox;\n\
	int		miCount;\n\
	int		miLeft;\n\
	static int	siShared;\n\
	int		miGiven = 3;\n\
\n\
	void Init(void);\n\
	void Kill(void);\n\
	void Free(void);\n\
};\n\
void CHolder::Init(void)\n\
{\n\
	mcFirst.Init();\n\
	mcSecond.Init(&mcFirst);\n\
	mcThird.Init();\n\
	msPlace.Init(1.0f);\n\
	mcBox.Init();\n\
	mcFirst.Init();\n\
	miCount = 0;\n\
}\n\
void CHolder::Kill(void)\n\
{\n\
	mcFirst.Kill();\n\
	mcSecond.Kill();\n\
	Free();\n\
}\n\
void CHolder::Free(void)\n\
{\n\
	miLeft = 0;\n\
}\n\
class CCleared\n\
{\n\
public:\n\
	int	miA;\n\
	int	miB;\n\
	void Init(void);\n\
};\n\
void CCleared::Init(void)\n\
{\n\
	memset(this, 0, sizeof(CCleared));\n\
}\n\
class CReaches\n\
{\n\
public:\n\
	int	miA;\n\
	int	miB;\n\
	void Init(void);\n\
	void Clear(void);\n\
};\n\
void CReaches::Init(void)\n\
{\n\
	Clear();\n\
}\n\
void CReaches::Clear(void)\n\
{\n\
	miA = 0;\n\
	miB = 0;\n\
}\n";


//////////////////////////////////////////////////////////////////////////
//
// mcThird is inited and never killed (mcFirst and mcSecond, through the
// typedef, are; msPlace's type has no Kill, and mcBox's only sets a
// field); mcFirst is inited twice; and Kill kills mcFirst before
// mcSecond, whose Init was given it.
//
//////////////////////////////////////////////////////////////////////////
void TestInitKillMembersFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "InitKillMembers");
	cText.AddWritten("Output/InitKillMembers/A.cpp", gszInitKillMembersText);

	AssertString("\
Output/InitKillMembers/A.cpp:45:2: note: [InitKillMembers] CHolder::Init inits mcThird, which has a Kill, but nothing CHolder::Kill runs names it: what it holds is leaked when a CHolder is killed.  Kill it in Kill.\n\
Output/InitKillMembers/A.cpp:48:2: note: [InitKillMembers] CHolder::Init inits mcFirst twice, every time it runs: what the first Init made is leaked, or the second is a slip for another field.  Init it once.\n\
Output/InitKillMembers/A.cpp:53:2: note: [InitKillMembers] CHolder::Kill kills mcFirst before mcSecond, whose Init CHolder::Init gives it to: mcSecond may still use it as it is killed.  Kill mcSecond first.\n\
Analysed 1 files: 0 warnings, 3 for review, 0 suppressed.\n\
  InitKillMembers (review): 3\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// CHolder::Init doesn't set miLeft (Free, which Kill calls, does): not
// siShared, a static, nor miGiven, given where it is declared.  CBox's
// has no body, so isn't looked at.  CCleared's
// Init clears it whole; CReaches' sets its fields in what it calls.
//
//////////////////////////////////////////////////////////////////////////
void TestMemberNotInitialisedFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "MemberNotInitialised");
	cText.AddWritten("Output/MemberNotInitialised/A.cpp", gszInitKillMembersText);

	AssertString("\
Output/MemberNotInitialised/A.cpp:41:1: note: [MemberNotInitialised] CHolder::Init doesn't set miLeft, nor does anything it calls: NewMalloc zeroes a heap object, but one on the stack, embedded in one that isn't, or inited again after Kill keeps what its memory held.  Set it in Init.\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  MemberNotInitialised (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The link class's mcClient is inited by Connect and killed only if it
// was, so Init needn't; its mcServer is killed whether Connect ran or
// not, and nothing inits mcNever.
//
//////////////////////////////////////////////////////////////////////////
void TestMemberNotInitialisedLater(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "MemberNotInitialised");
	cText.AddWritten("Output/MemberNotInitialised/Later.cpp", "\
class CList\n\
{\n\
public:\n\
	void Init(void);\n\
	void Kill(void);\n\
};\n\
class CLink\n\
{\n\
public:\n\
	CList	mcClient;\n\
	CList	mcServer;\n\
	CList	mcNever;\n\
	bool	mbConnected;\n\
\n\
	void Init(void);\n\
	void Kill(void);\n\
	void Connect(void);\n\
};\n\
void CLink::Init(void)\n\
{\n\
	mbConnected = false;\n\
}\n\
void CLink::Kill(void)\n\
{\n\
	if (mbConnected)\n\
	{\n\
		mcClient.Kill();\n\
	}\n\
	mcServer.Kill();\n\
}\n\
void CLink::Connect(void)\n\
{\n\
	mcClient.Init();\n\
	mcServer.Init();\n\
	mbConnected = true;\n\
}\n");

	AssertString("\
Output/MemberNotInitialised/Later.cpp:19:1: note: [MemberNotInitialised] CLink::Init doesn't set mcServer or mcNever, nor does anything it calls: NewMalloc zeroes a heap object, but one on the stack, embedded in one that isn't, or inited again after Kill keeps what its memory held.  Set them in Init.\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  MemberNotInitialised (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestInitKillMembers(void)
{
	BeginTests();

	TestInitKillMembersFound();
	TestMemberNotInitialisedFound();
	TestMemberNotInitialisedLater();

	TestStatistics();
}

