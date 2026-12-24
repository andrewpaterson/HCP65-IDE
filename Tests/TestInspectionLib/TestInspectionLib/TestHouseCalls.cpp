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
#include "BaseLib/TextFile.h"
#include "BuildLib/BuildWorkspace.h"
#include "IndexLib/WorkspaceIndex.h"
#include "TestLib/Assert.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// strcmp, new and delete are reported once a function each, counted, at
// the first; a member named strcmp, new given a place, and the house's
// own StringCompare are not.
//
//////////////////////////////////////////////////////////////////////////
void TestHouseCallsFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "HouseCalls");
	cText.AddWritten("Output/HouseCalls/A.cpp", "\
int strcmp(const char* sz1, const char* sz2);\n\
int strcasecmp(const char* sz1, const char* sz2);\n\
void* operator new(unsigned long uiSize, void* pv);\n\
int StringCompare(const char* sz1, const char* sz2)\n\
{\n\
	return strcmp(sz1, sz2);\n\
}\n\
class CThing\n\
{\n\
public:\n\
	int	strcmp(int i);\n\
};\n\
void Compare(const char* sz1, const char* sz2, CThing* pcThing)\n\
{\n\
	if (strcmp(sz1, sz2) == 0)\n\
	{\n\
		pcThing->strcmp(1);\n\
	}\n\
	strcmp(sz2, sz1);\n\
	strcasecmp(sz2, sz1);\n\
}\n\
void Make(void)\n\
{\n\
	CThing*	pcThing;\n\
\n\
	pcThing = new CThing;\n\
	delete pcThing;\n\
}\n\
void Place(void* pv)\n\
{\n\
	new (pv) CThing;\n\
}\n");

	AssertString("\
Output/HouseCalls/A.cpp:15:2: warning: [HouseCalls] Compare uses strcmp 2 times where the house calls StringCompare (BaseLib/StringHelper.h), which also takes NULL.  Call it.\n\
Output/HouseCalls/A.cpp:20:2: warning: [HouseCalls] Compare uses strcasecmp where the house calls StringInsensitiveCompare (BaseLib/StringHelper.h), which is the same on every compiler and takes NULL.  Call it.\n\
Output/HouseCalls/A.cpp:26:2: warning: [HouseCalls] Make uses new where the house calls NewMalloc<T>() (BaseLib/ConstructorCall.h), which allocates through the house's allocator, zeroes the object and runs its constructor; SafeKill kills and frees it.  Call it.\n\
Output/HouseCalls/A.cpp:27:2: warning: [HouseCalls] Make uses delete where the house calls SafeKill (BaseLib/ConstructorCall.h), which kills the object (its Kill) and frees it through the house's allocator.  Call it.\n\
Analysed 1 files: 4 warnings, 0 for review, 0 suppressed.\n\
  HouseCalls (warning): 4\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// With a workspace, whose files' #includes can be followed: Bare.cpp
// reaches nothing of BaseLib and so has no StringCompare to call, and
// Housed.cpp #includes one of its headers.  Only Housed.cpp's strcmp is
// reported.
//
//////////////////////////////////////////////////////////////////////////
void TestHouseCallsReaches(void)
{
	CBuildWorkspace		cWorkspace;
	CWorkspaceIndex		cIndex;
	CDiskFileTexts		cTexts;
	CIndexedText		cText;
	CTextFile			cFile;
	CChars				sz;

	cWorkspace.Init();
	cIndex.Init(&cWorkspace);
	cText.Init(NULL, "HouseCalls");
	cText.SetWorkspace(&cIndex, &cTexts);
	cText.AddWritten("Output/HouseCallsReaches/BaseLib/Text.h", "int strcmp(const char* sz1, const char* sz2);\n");
	cText.AddWritten("Output/HouseCallsReaches/Bare.cpp", "\
int strcmp(const char* sz1, const char* sz2);\n\
bool IsBare(const char* sz)\n\
{\n\
	return strcmp(sz, \"a\") == 0;\n\
}\n");
	cText.AddWritten("Output/HouseCallsReaches/Housed.cpp", "\
int strcmp(const char* sz1, const char* sz2);\n\
bool IsHoused(const char* sz)\n\
{\n\
	return strcmp(sz, \"a\") == 0;\n\
}\n");
	cFile.Init("#include \"BaseLib/Text.h\"\n");  //What the graph reads: the text indexed finds no #include.
	AssertTrue(cFile.Write("Output" _FS_ "HouseCallsReaches" _FS_ "Housed.cpp"));
	cFile.Kill();

	AssertString("\
Output/HouseCallsReaches/Housed.cpp:4:2: warning: [HouseCalls] IsHoused uses strcmp where the house calls StringCompare (BaseLib/StringHelper.h), which also takes NULL.  Call it.\n\
Analysed 3 files: 1 warnings, 0 for review, 0 suppressed.\n\
  HouseCalls (warning): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
	cIndex.Kill();
	cWorkspace.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestHouseCalls(void)
{
	BeginTests();

	TestHouseCallsFound();
	TestHouseCallsReaches();

	TestStatistics();
}

