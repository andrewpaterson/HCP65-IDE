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
#include "InspectionLib/LookupDowncast.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A lookup's result cast to three classes derived from what it returns,
// through an object, a pointer and a call's result, by a C cast and a
// static_cast, is reported at the lookup.  Not one cast to only one
// derived class (a list's own node), nor a dynamic_cast, nor a cast to a
// class that isn't derived from it, nor a container's object at a
// position or a pointer's object, nor what a collection of its own kind
// holds.
//
//////////////////////////////////////////////////////////////////////////
void TestLookupDowncastFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "LookupDowncast");
	cText.AddWritten("Output/LookupDowncast/A.cpp", "\
class CDevice\n\
{\n\
};\n\
class CAudio : public CDevice\n\
{\n\
};\n\
class CVideo : public CDevice\n\
{\n\
};\n\
class CDisk : public CVideo\n\
{\n\
};\n\
class COther\n\
{\n\
};\n\
class CNode\n\
{\n\
};\n\
class CFileNode : public CNode\n\
{\n\
};\n\
class CRegistry : public CDevice\n\
{\n\
public:\n\
	CDevice*	Find(const char* sz);\n\
};\n\
class CBoard\n\
{\n\
public:\n\
	CDevice*	FindBoard(const char* sz);\n\
	CNode*		GetNode(int i);\n\
	CBoard*		Next(void);\n\
	CDevice*	Get(int i);\n\
	CDevice*	Object(void);\n\
};\n\
CDevice* CBoard::FindBoard(const char* sz) { return 0; }\n\
CNode* CBoard::GetNode(int i) { return 0; }\n\
CBoard* CBoard::Next(void) { return 0; }\n\
void Use(CBoard* pcBoard, CBoard cBoard, CRegistry* pcRegistry)\n\
{\n\
	CAudio*		pcAudio;\n\
	CVideo*		pcVideo;\n\
	CDisk*		pcDisk;\n\
	COther*		pcOther;\n\
	CFileNode*	pcNode;\n\
\n\
	pcAudio = (CAudio*)pcBoard->FindBoard(\"Audio\");\n\
	pcVideo = (CVideo*)cBoard.FindBoard(\"Video\");\n\
	pcDisk = static_cast<CDisk*>(pcBoard->Next()->FindBoard(\"Disk\"));\n\
	pcVideo = dynamic_cast<CVideo*>(pcBoard->FindBoard(\"Video\"));\n\
	pcOther = (COther*)pcBoard->FindBoard(\"Other\");\n\
	pcNode = (CFileNode*)pcBoard->GetNode(1);\n\
	pcNode = (CFileNode*)pcBoard->GetNode(2);\n\
	pcNode = (CFileNode*)pcBoard->GetNode(3);\n\
	pcAudio = (CAudio*)pcBoard->Get(1);\n\
	pcVideo = (CVideo*)pcBoard->Get(2);\n\
	pcDisk = (CDisk*)pcBoard->Get(3);\n\
	pcAudio = (CAudio*)pcBoard->Object();\n\
	pcVideo = (CVideo*)pcBoard->Object();\n\
	pcDisk = (CDisk*)pcBoard->Object();\n\
	pcAudio = (CAudio*)pcRegistry->Find(\"Audio\");\n\
	pcVideo = (CVideo*)pcRegistry->Find(\"Video\");\n\
	pcDisk = (CDisk*)pcRegistry->Find(\"Disk\");\n\
}\n");

	AssertString("\
Output/LookupDowncast/A.cpp:30:11: note: [LookupDowncast] CBoard::FindBoard(char const*)'s result, a CDevice*, is cast to a class derived from it 3 times, to 3 classes (CAudio, CVideo, CDisk), as at the first (A.cpp:47): no cast checks the object is one.  Give it a lookup that returns the class it finds, checking the type once (a function for each class, or a template), and call that.\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  LookupDowncast (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The text before a call that MatchCast takes for a cast, and gives the
// class of, and what it doesn't.
//
//////////////////////////////////////////////////////////////////////////
void TestLookupDowncastMatchCast(void)
{
	CChars	sz;

	AssertTrue(CLookupDowncast::MatchCast("x = (CAudio*)Find(1);", 13, &sz));
	AssertString("CAudio", sz.Text());
	sz.Kill();
	AssertTrue(CLookupDowncast::MatchCast("x = ( ns::CAudio * ) a[i].b()->c->Find(1);", 34, &sz));
	AssertString("CAudio", sz.Text());
	sz.Kill();
	AssertTrue(CLookupDowncast::MatchCast("x = reinterpret_cast<CAudio*>(CMain::Find(1));", 37, &sz));
	AssertString("CAudio", sz.Text());
	sz.Kill();
	AssertFalse(CLookupDowncast::MatchCast("x = dynamic_cast<CAudio*>(Find(1));", 26, &sz));
	AssertFalse(CLookupDowncast::MatchCast("x = Use(CAudio*)Find(1);", 16, &sz));
	AssertFalse(CLookupDowncast::MatchCast("x = (CAudio)Find(1);", 12, &sz));
	AssertFalse(CLookupDowncast::MatchCast("x = Find(1);", 4, &sz));
	AssertFalse(CLookupDowncast::MatchCast("x = (CAudio*)a + b->Find(1);", 20, &sz));
}


//////////////////////////////////////////////////////////////////////////
//
// A function taking a key, not nothing or one position.
//
//////////////////////////////////////////////////////////////////////////
void TestLookupDowncastKeyedLookup(void)
{
	AssertTrue(CLookupDowncast::IsKeyedLookup("CMainboard::FindBoard(char const*)"));
	AssertTrue(CLookupDowncast::IsKeyedLookup("CMainboard::GetBoard(int, int)"));
	AssertTrue(CLookupDowncast::IsKeyedLookup("CMap::Get(CUnknown*)"));
	AssertTrue(CLookupDowncast::IsKeyedLookup("TestKernalBoard(CTestMainboard*, int, char const*)"));
	AssertFalse(CLookupDowncast::IsKeyedLookup("CArray::Get(size)"));
	AssertFalse(CLookupDowncast::IsKeyedLookup("CArray::Get(int) const"));
	AssertFalse(CLookupDowncast::IsKeyedLookup("CPointer::Object() const"));
	AssertFalse(CLookupDowncast::IsKeyedLookup("CList<T>::Get(size)"));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestLookupDowncast(void)
{
	BeginTests();

	TestLookupDowncastFound();
	TestLookupDowncastMatchCast();
	TestLookupDowncastKeyedLookup();

	TestStatistics();
}
