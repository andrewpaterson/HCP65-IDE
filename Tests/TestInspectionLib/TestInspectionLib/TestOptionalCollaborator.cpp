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
// A field tested for NULL in three branches, each calling its member or
// the same member of another object (an if, an if (!p) and a ternary),
// is reported once, at the first.  Not a ternary whose other branch calls
// nothing, nor a class tested in two.
//
//////////////////////////////////////////////////////////////////////////
void TestOptionalCollaboratorFound(void)
{
	CIndexedText	cText;
	CChars			sz;

	cText.Init(NULL, "OptionalCollaborator");
	cText.AddWritten("Output/OptionalCollaborator/A.cpp", "\
class CMachine\n\
{\n\
public:\n\
	void	Reset(void);\n\
	int		Run(int i);\n\
	bool	IsStopped(void);\n\
};\n\
class CCore\n\
{\n\
public:\n\
	void	Reset(void);\n\
	int		Run(int i);\n\
	bool	IsStopped(void);\n\
};\n\
class CRunner\n\
{\n\
public:\n\
	CMachine*	mpcMachine;\n\
	CCore*		mpcCore;\n\
	void	Reset(void);\n\
	int		Run(int i);\n\
	bool	IsStopped(void);\n\
	int		Count(void);\n\
};\n\
void CRunner::Reset(void)\n\
{\n\
	if (mpcMachine)\n\
	{\n\
		mpcMachine->Reset();\n\
	}\n\
	else\n\
	{\n\
		mpcCore->Reset();\n\
	}\n\
}\n\
int CRunner::Run(int i)\n\
{\n\
	if (!mpcMachine)\n\
	{\n\
		return mpcCore->Run(i);\n\
	}\n\
	else\n\
	{\n\
		return mpcMachine->Run(i);\n\
	}\n\
}\n\
bool CRunner::IsStopped(void)\n\
{\n\
	return mpcMachine ? mpcMachine->IsStopped() : mpcCore->IsStopped();\n\
}\n\
int CRunner::Count(void)\n\
{\n\
	return mpcCore ? mpcCore->Run(1) : 0;\n\
}\n");

	AssertString("\
Output/OptionalCollaborator/A.cpp:27:2: note: [OptionalCollaborator] CMachine is optional in 3 branches: each tests a pointer to it (mpcMachine) for NULL and calls its member or the same member of another object (Reset, Run, IsStopped).  Choose the object once, and call the one chosen: an interface both implement, or a stand-in for the missing one.\n\
Analysed 1 files: 0 warnings, 1 for review, 0 suppressed.\n\
  OptionalCollaborator (review): 1\n", cText.Run(&sz));
	sz.Kill();
	cText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestOptionalCollaborator(void)
{
	BeginTests();

	TestOptionalCollaboratorFound();

	TestStatistics();
}
