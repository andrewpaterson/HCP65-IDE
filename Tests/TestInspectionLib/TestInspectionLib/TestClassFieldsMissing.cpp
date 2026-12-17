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
#include "InspectionLib/ClassFieldsMissing.h"
#include "IndexText.h"


//////////////////////////////////////////////////////////////////////////
//
// A Ptr and a Weak its class's Class() doesn't name, and one named only
// in another function, are reported; one M_Pointer names in Class() is
// not, nor an int, nor a Ptr of a class with no Class().
//
//////////////////////////////////////////////////////////////////////////
void TestClassFieldsMissingFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "ClassFieldsMissing");
	cText.AddWritten("Output/ClassFieldsMissing/A.cpp", "\
template<class M> class Ptr { public: void* This(void); };\n\
template<class M> class Weak { public: void* This(void); };\n\
#define M_Pointer(name) Pointer(name.This(), #name)\n\
#define W_Pointer(name) WeakPointer(name.This(), #name)\n\
class CA {};\n\
class CThing\n\
{\n\
public:\n\
	Ptr<CA>		mpA;\n\
	Ptr<CA>		mpB;\n\
	Weak<CA>	mwC;\n\
	Ptr<CA>		mpD;\n\
	int			miE;\n\
	void	Class(void);\n\
	void	Free(void);\n\
	void	Pointer(void* pv, const char* sz);\n\
	void	WeakPointer(void* pv, const char* sz);\n\
};\n\
class CPlain\n\
{\n\
public:\n\
	Ptr<CA>	mpA;\n\
};\n\
void CThing::Class(void)\n\
{\n\
	M_Pointer(mpA);\n\
}\n\
void CThing::Free(void)\n\
{\n\
	mpD.This();\n\
}\n");

	AssertString("\
Output/ClassFieldsMissing/A.cpp:10:11: note: [ClassFieldsMissing] CThing::mpB, a Ptr, isn't named in CThing::Class(): the object system doesn't know it is a pointer, so records no heap from on what it points at, doesn't walk it and doesn't save it.  Declare it there with M_Pointer(mpB).\n\
Output/ClassFieldsMissing/A.cpp:11:11: note: [ClassFieldsMissing] CThing::mwC, a Weak, isn't named in CThing::Class(): the object system doesn't know where it is, so records no weak from on what it points at.  Declare it there with W_Pointer(mwC).\n\
Output/ClassFieldsMissing/A.cpp:12:11: note: [ClassFieldsMissing] CThing::mpD, a Ptr, isn't named in CThing::Class(): the object system doesn't know it is a pointer, so records no heap from on what it points at, doesn't walk it and doesn't save it.  Declare it there with M_Pointer(mpD).\n\
Analysed 1 files: 0 warnings, 3 for review, 0 suppressed.\n\
  ClassFieldsMissing (review): 3\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The declarations ReadManagedType takes for a Ptr's or a Weak's.
//
//////////////////////////////////////////////////////////////////////////
void TestClassFieldsMissingReadManagedType(void)
{
	bool	bWeak;

	AssertTrue(CClassFieldsMissing::ReadManagedType("\tPtr<CFoo>\tmpFoo;", 11, &bWeak));
	AssertFalse(bWeak);
	AssertTrue(CClassFieldsMissing::ReadManagedType("  Weak<CFoo> mwFoo;", 12, &bWeak));
	AssertTrue(bWeak);
	AssertFalse(CClassFieldsMissing::ReadManagedType("\tCPtr<CFoo>\tmpFoo;", 12, &bWeak));
	AssertFalse(CClassFieldsMissing::ReadManagedType("\tCFoo*\tmpcFoo;", 7, &bWeak));
	AssertFalse(CClassFieldsMissing::ReadManagedType("\tPtr", 4, &bWeak));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestClassFieldsMissing(void)
{
	BeginTests();

	TestClassFieldsMissingFound();
	TestClassFieldsMissingReadManagedType();

	TestStatistics();
}
