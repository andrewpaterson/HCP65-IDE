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
#include "InspectionLib/SupersededCall.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A call of a function whose comment says not to call it is reported
// once a calling function: a comment above a group of declarations, one
// on the declaration's line, one above a definition and [[deprecated]].
// A call from the function's own class is not, nor from a wrapper's
// function of the same name, nor a call of a function whose comment only
// says "use" in passing or names [[deprecated]].
//
//////////////////////////////////////////////////////////////////////////
void TestSupersededCallFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "SupersededCall");
	cText.AddWritten("Output/SupersededCall/A.cpp", "\
class CFile\n\
{\n\
public:\n\
	void	WriteData(int i);\n\
\n\
	//Generally you shouldn't use these.  Use WriteData instead.\n\
	void	Write(int i);\n\
	void	Read(int i);\n\
\n\
	void	Other(void);  //Use Better instead.\n\
	void	Better(void);\n\
	//The ways that don't use it don't load it.\n\
	void	Fine(void);\n\
};\n\
void CFile::WriteData(int i) { Write(i); }\n\
void CFile::Write(int i) {}\n\
void CFile::Read(int i) {}\n\
void CFile::Other(void) {}\n\
void CFile::Better(void) {}\n\
void CFile::Fine(void) {}\n\
// Do not use this method.  I can't remember why.\n\
void Old(void) {}\n\
[[deprecated]] void Older(void);\n\
void Older(void) {}\n\
//Warns of a name marked [[deprecated]].\n\
void WarnDeprecated(void) {}\n\
class CWrapper\n\
{\n\
public:\n\
	CFile	mcFile;\n\
	void	Write(int i) { mcFile.Write(i); }\n\
};\n\
void Caller(CFile* pcFile)\n\
{\n\
	pcFile->Write(1);\n\
	pcFile->Write(2);\n\
	pcFile->Read(3);\n\
	pcFile->Other();\n\
	pcFile->Fine();\n\
	Old();\n\
	Older();\n\
	WarnDeprecated();\n\
}\n");

	AssertString("\
Output/SupersededCall/A.cpp:35:10: note: [SupersededCall] Caller(CFile*) calls CFile::Write(int), which its comment says not to call: \"Generally you shouldn't use these.  Use WriteData instead.\".  Call what it names instead.\n\
Output/SupersededCall/A.cpp:37:10: note: [SupersededCall] Caller(CFile*) calls CFile::Read(int), which its comment says not to call: \"Generally you shouldn't use these.  Use WriteData instead.\".  Call what it names instead.\n\
Output/SupersededCall/A.cpp:38:10: note: [SupersededCall] Caller(CFile*) calls CFile::Other(), which its comment says not to call: \"Use Better instead.\".  Call what it names instead.\n\
Output/SupersededCall/A.cpp:40:2: note: [SupersededCall] Caller(CFile*) calls Old(), which its comment says not to call: \"Do not use this method.  I can't remember why.\".  Call what it names instead.\n\
Output/SupersededCall/A.cpp:41:2: note: [SupersededCall] Caller(CFile*) calls Older(), which is marked [[deprecated]].  Call what replaces it.\n\
Analysed 1 files: 0 warnings, 5 for review, 0 suppressed.\n\
  SupersededCall (review): 5\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The comments IsMark takes as saying not to call a function.
//
//////////////////////////////////////////////////////////////////////////
void TestSupersededCallIsMark(void)
{
	AssertTrue(CSupersededCall::IsMark("Use CHashMapString instead."));
	AssertTrue(CSupersededCall::IsMark("Not for new code: CHashMapString<int32>."));
	AssertTrue(CSupersededCall::IsMark("Do NOT use this."));
	AssertTrue(CSupersededCall::IsMark("Superseded by WriteData."));
	AssertFalse(CSupersededCall::IsMark("The ways that don't use it don't load it."));
	AssertFalse(CSupersededCall::IsMark("Callers use this.  The other is used instead of a lock."));
	AssertFalse(CSupersededCall::IsMark("Because a mouse may be used instead."));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestSupersededCall(void)
{
	BeginTests();

	TestSupersededCallFound();
	TestSupersededCallIsMark();

	TestStatistics();
}

