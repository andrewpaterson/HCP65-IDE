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
// A class not named C, a struct named C and an enum not named E are
// reported, as Warnings; not those that follow it, nor a value class:
// one named S whose bases and derived classes are all named S (a template
// too).  An S-named class with a base or a derived class named C isn't a
// value class.  A type is reported where it is defined, not declared, and
// not if nothing defines it (pollfd) or it is of namespace std.
//
//////////////////////////////////////////////////////////////////////////
void TestNamingConventionFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "NamingConvention");
	cText.AddWritten("Output/NamingConvention/A.cpp", "\
class CGood {};\n\
class Bad {};\n\
struct SGood {};\n\
struct S65Good {};\n\
struct CWrong {};\n\
enum EGood { EG_One };\n\
enum Colour { C_Red };\n\
class SValue { public: float x; };\n\
class SDerived : public CGood {};\n\
class Late;\n\
template<class T> class SVec { public: T x; };\n\
class SVecF : public SVec<float> {};\n\
class SBase {};\n\
class CFromS : public SBase {};\n\
class Late {};\n\
namespace std { class exception {}; }\n\
void Poll(void) { struct pollfd* ps; ps = 0; }\n");

	AssertString("\
Output/NamingConvention/A.cpp:2:7: warning: [NamingConvention] Bad is a class, so its name starts C and a capital or a digit.  Rename it CBad.\n\
Output/NamingConvention/A.cpp:5:8: warning: [NamingConvention] CWrong is a struct, so its name starts S and a capital or a digit.  Rename it SWrong.\n\
Output/NamingConvention/A.cpp:7:6: warning: [NamingConvention] Colour is an enum, so its name starts E and a capital or a digit.  Rename it EColour.\n\
Output/NamingConvention/A.cpp:9:7: warning: [NamingConvention] SDerived is a class, so its name starts C and a capital or a digit.  Rename it CDerived.\n\
Output/NamingConvention/A.cpp:13:7: warning: [NamingConvention] SBase is a class, so its name starts C and a capital or a digit.  Rename it CBase.\n\
Output/NamingConvention/A.cpp:15:7: warning: [NamingConvention] Late is a class, so its name starts C and a capital or a digit.  Rename it CLate.\n\
Analysed 1 files: 6 warnings, 0 for review, 0 suppressed.\n\
  NamingConvention (warning): 6\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestNamingConvention(void)
{
	BeginTests();

	TestNamingConventionFound();

	TestStatistics();
}

