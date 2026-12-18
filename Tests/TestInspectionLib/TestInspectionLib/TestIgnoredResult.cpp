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
#include "CppCompilerLib/CPPIndex.h"
#include "InspectionLib/CallOutcomes.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A result ignored where the call's other calls test it.
//
//////////////////////////////////////////////////////////////////////////
void TestIgnoredResultFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "IgnoredResult");
	cText.AddWritten("Output/IgnoredResult/A.cpp", "\
bool Open(int i);\n\
bool Read(int i);\n\
bool Clip(int i);\n\
void Log(int i);\n\
\n\
bool A(int i)\n\
{\n\
	if (!Read(i))\n\
	{\n\
		return false;\n\
	}\n\
	if (Read(i + 1))\n\
	{\n\
		Log(i);\n\
	}\n\
	if (!Read(i + 2))\n\
		return false;\n\
	if (!Read(i + 3))\n\
	{\n\
		Log(i);\n\
	}\n\
	if (Read(i + 4))\n\
	{\n\
		return true;\n\
	}\n\
	Read(i + 5);\n\
	return true;\n\
}\n\
\n\
bool B(int i)\n\
{\n\
	if (!Read(i))\n\
		return false;\n\
	if (!Read(i + 1))\n\
		return false;\n\
	if (Read(i + 2))\n\
		Log(i);\n\
	if (!Read(i + 3))\n\
		Log(i);\n\
	if (!Read(i + 4))\n\
		Log(i);\n\
	return true;\n\
}\n");
	AssertString("\
Output/IgnoredResult/A.cpp:26:2: note: [IgnoredResult] Read's result is ignored here, where 10 of its 11 calls that are statements or an if's condition test it.  Test it, or say why this call can't fail.\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  IgnoredResult (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A result ignored too often for a rule (Open: 5 tested, 2 ignored); a
// function never tested (Log).
//
//////////////////////////////////////////////////////////////////////////
void TestIgnoredResultNotFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "IgnoredResult");
	cText.AddWritten("Output/IgnoredResult/A.cpp", "\
bool Open(int i);\n\
bool Read(int i);\n\
bool Clip(int i);\n\
void Log(int i);\n\
\n\
bool A(int i)\n\
{\n\
	if (!Open(i))\n\
	{\n\
		return false;\n\
	}\n\
	if (Open(i + 1))\n\
	{\n\
		Log(i);\n\
	}\n\
	if (!Open(i + 2))\n\
		return false;\n\
	if (!Open(i + 3))\n\
	{\n\
		Log(i);\n\
	}\n\
	if (Open(i + 4))\n\
	{\n\
		return true;\n\
	}\n\
	Open(i + 5);\n\
	Open(i + 6);\n\
	Log(i);\n\
	return true;\n\
}\n");
	AssertString("\
Analysed 1 files: 0 warnings, 0 for review, 0 suppressed.\n\
  IgnoredResult (review): 0\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Two functions of one name and argument count are two rules: a call is
// counted by the function it resolves to.
// CFile::Read is tested ten times and ignored once, which is found;
// CLog::Read is never tested, so its two ignored calls aren't.  Counted
// by name, Read's three ignored calls in thirteen were no rule.
//
//////////////////////////////////////////////////////////////////////////
void TestIgnoredResultSameName(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "IgnoredResult");
	cText.AddWritten("Output/IgnoredResult/A.cpp", "\
class CFile\n\
{\n\
public:\n\
	bool Read(int i);\n\
};\n\
\n\
class CLog\n\
{\n\
public:\n\
	bool Read(int i);\n\
};\n\
\n\
bool A(CFile* pcFile, CLog* pcLog, int i)\n\
{\n\
	if (!pcFile->Read(i))\n\
		return false;\n\
	if (!pcFile->Read(i + 1))\n\
		return false;\n\
	if (!pcFile->Read(i + 2))\n\
		return false;\n\
	if (!pcFile->Read(i + 3))\n\
		return false;\n\
	if (!pcFile->Read(i + 4))\n\
		return false;\n\
	if (!pcFile->Read(i + 5))\n\
		return false;\n\
	if (!pcFile->Read(i + 6))\n\
		return false;\n\
	if (!pcFile->Read(i + 7))\n\
		return false;\n\
	if (!pcFile->Read(i + 8))\n\
		return false;\n\
	if (pcFile->Read(i + 9))\n\
		pcLog->Read(i);\n\
	pcLog->Read(i + 1);\n\
	pcFile->Read(i + 10);\n\
	return true;\n\
}\n");
	AssertString("\
Output/IgnoredResult/A.cpp:36:2: note: [IgnoredResult] Read's result is ignored here, where 10 of its 11 calls that are statements or an if's condition test it.  Test it, or say why this call can't fail.\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  IgnoredResult (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// An override's calls are counted with its base's: ten tests through the
// base and one ignored through the derived class make a rule the one
// breaks.
//
//////////////////////////////////////////////////////////////////////////
void TestIgnoredResultOverride(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "IgnoredResult");
	cText.AddWritten("Output/IgnoredResult/A.cpp", "\
class CFile\n\
{\n\
public:\n\
	virtual bool Read(int i);\n\
};\n\
\n\
class CDiskFile : public CFile\n\
{\n\
public:\n\
	bool Read(int i) override;\n\
};\n\
\n\
bool A(CFile* pcFile, CDiskFile* pcDisk, int i)\n\
{\n\
	if (!pcFile->Read(i))\n\
		return false;\n\
	if (!pcFile->Read(i + 1))\n\
		return false;\n\
	if (!pcFile->Read(i + 2))\n\
		return false;\n\
	if (!pcFile->Read(i + 3))\n\
		return false;\n\
	if (!pcFile->Read(i + 4))\n\
		return false;\n\
	if (!pcFile->Read(i + 5))\n\
		return false;\n\
	if (!pcFile->Read(i + 6))\n\
		return false;\n\
	if (!pcFile->Read(i + 7))\n\
		return false;\n\
	if (!pcFile->Read(i + 8))\n\
		return false;\n\
	if (!pcFile->Read(i + 9))\n\
		return false;\n\
	pcDisk->Read(i + 10);\n\
	return true;\n\
}\n");
	AssertString("\
Output/IgnoredResult/A.cpp:35:2: note: [IgnoredResult] Read's result is ignored here, where 10 of its 11 calls that are statements or an if's condition test it.  Test it, or say why this call can't fail.\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  IgnoredResult (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A keyword and its brackets aren't a call: return (i);, while (F(i));
// and if (sizeof(i)) give no site, so the only one is if (!F(...))'s.
//
//////////////////////////////////////////////////////////////////////////
void TestIgnoredResultKeywords(void)
{
	CCPPIndex		cIndex;
	CCallOutcomes	cOutcomes;
	CChars			sz;
	size			i;

	cIndex.Init();
	IndexText(&cIndex, "A.cpp", "\
bool F(int i);\n\
\n\
int A(int i)\n\
{\n\
	while (F(i));\n\
	if (sizeof(i))\n\
		F(i + 1);\n\
	if (!F(i + 2))\n\
		return 0;\n\
	return (i);\n\
}\n");
	cOutcomes.Init(&cIndex);
	sz.Init();
	for (i = 0; i < cOutcomes.NumSites(); i++)
	{
		cOutcomes.AppendSiteKey(cOutcomes.GetSite(i), &sz);
		sz.Append(" ");
	}
	AssertString("F(int) ", sz.Text());
	sz.Kill();
	cOutcomes.Kill();
	cIndex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestIgnoredResult(void)
{
	BeginTests();

	TestIgnoredResultFound();
	TestIgnoredResultNotFound();
	TestIgnoredResultSameName();
	TestIgnoredResultKeywords();
	TestIgnoredResultOverride();

	TestStatistics();
}
