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


#define TEST_TRANSIENT_MARK_FOLDER		"Input" _FS_ "TransientMark"
#define TEST_TRANSIENT_MARK_SOLUTION	"Input" _FS_ "TransientMark" _FS_ "TransientMark.sln"


char* AnalyseIncludesSolution(const char* szOnly, CChars* pszDest, const char* szSolution, const char* szFolder);


//////////////////////////////////////////////////////////////////////////
//
// WindowLib, a UI project by name: CPanel's Class() and CPicture's reach
// CObject's with no Transient(), and are reported; CPanelChild's reaches
// CPanel's, reported instead, and CDrawing's is kept out with
// //noinspection.  CComponent's calls Transient(), so CButton is
// transient through it: its Save and Load returning false are reported,
//noinspection StaleCommentName: the Input solution's class, which the analysed solutions don't build.
// but not CSaver's Save, which does something, nor CNamed's, an
//noinspection StaleCommentName: the Input solution's class, which the analysed solutions don't build.
// overloaded name.  DataLib isn't a UI project: CRecord isn't reported,
// nor its Save returning false, as it isn't transient.
//
//////////////////////////////////////////////////////////////////////////
void TestTransientMarkFound(void)
{
	CChars	sz;

	AssertString("\
WindowLib/Widgets.cpp:17:1: warning: [TransientMark] CButton is transient, so its Save is never called (CBaseObject::SaveManaged refuses a transient object): remove it, its declaration and its definition.\n\
WindowLib/Widgets.cpp:23:1: warning: [TransientMark] CButton is transient, so its Load is never called (CBaseObject::LoadManaged refuses a transient object): remove it, its declaration and its definition.\n\
WindowLib/Widgets.cpp:47:1: warning: [TransientMark] CPanel::Class() is in a UI project, but neither it nor a Class() it calls, up to CObject's, calls Transient(): its objects would be saved, where the UI is built by code each run.  Call Transient() first in it, or keep a database object's class out with //noinspection TransientMark and the reason.\n\
WindowLib/Widgets.cpp:71:1: warning: [TransientMark] CPicture::Class() is in a UI project, but neither it nor a Class() it calls, up to CObject's, calls Transient(): its objects would be saved, where the UI is built by code each run.  Call Transient() first in it, or keep a database object's class out with //noinspection TransientMark and the reason.\n\
Analysed 4 files: 4 warnings, 0 for review, 1 suppressed.\n\
  TransientMark (warning): 4, 1 suppressed\n", AnalyseIncludesSolution("TransientMark", &sz, TEST_TRANSIENT_MARK_SOLUTION, TEST_TRANSIENT_MARK_FOLDER));
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestTransientMark(void)
{
	BeginTests();

	TestTransientMarkFound();

	TestStatistics();
}
