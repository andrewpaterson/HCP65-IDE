/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela InspectionLib

Codaphela InspectionLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela InspectionLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela InspectionLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "BaseLib/Chars.h"
#include "BaseLib/StringHelper.h"
#include "CppCompilerLib/CPPIndex.h"
#include "IndexLib/WorkspaceIndex.h"
#include "Analysis.h"
#include "TransientMark.h"


//The UI projects: the window libraries, and each program's own application project.  A program's new application
//project is added here.
const char* gaszTransientMarkProjects[] =
{
	"WindowLib",
	"VulkanWindowLib",
	"WinGdiLib",
	"WinRefLib",
	"X11Lib",
	"HCP65IDE",
	"LogiCim",
	"HCP65Sculpt",
	"HCP65Emulator",
	"HCP65Tester",
	"HCP65DRGView",
	"HCP65ModPlay",
	NULL
};


#define TRANSIENT_MARK_MAX_DEPTH	40	//Of a chain of Class() calls followed, past which it is taken to be a loop.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CTransientMark::GetName(void)
{
	return "TransientMark";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CTransientMark::GetFinds(void)
{
	return "A class whose `#!text Class()` is in a UI project (WindowLib and the other window libraries, and each "
		"program's application project), where neither it nor a `#!text Class()` it calls, up to [`CObject`]'s, "
		"calls `#!text Transient()`: the UI is built by code each run and never saved, so its classes are "
		"transient.  Once a chain, at the highest such class of a UI project.  Also a `#!text Save` or `#!text "
		"Load` of a transient class whose body is only `#!text return false;`: a transient object is never saved "
		"or loaded, [`CBaseObject::SaveManaged`] refusing one.  Not an overloaded `#!text Save` or `#!text Load`.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CTransientMark::GetDo(void)
{
	return "Call `#!text Transient()` first in the top class's `#!text Class()`; keep a database object's class out "
		"with `#!text //noinspection TransientMark` and the reason.  Remove the `#!text Save` or `#!text Load`, "
		"its declaration and its definition.";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EInspectionTier CTransientMark::GetTier(void)
{
	return IT_Warning;
}


//////////////////////////////////////////////////////////////////////////
//
// Every body is read, analysed or not, as a chain of Class() calls goes
// into the libraries: each Class(), and the analysed Saves and Loads that
// only return false.  Then the analysed Class()es of UI projects whose
// chains have no Transient() are reported, and the Saves and Loads of
// transient classes.
//
//////////////////////////////////////////////////////////////////////////
void CTransientMark::Inspect(CAnalysis* pcAnalysis)
{
	size					i;
	STransientMarkClass*	psClass;

	mpcAnalysis = pcAnalysis;
	mpcBodies = pcAnalysis->GetIndex()->GetBodies();
	masClasses.Init();
	mcClasses.Init();
	mcFunctions.Init();
	maiOverrides.Init();
	CAnalysis::FindBodyFunctions(pcAnalysis->GetIndex(), &mcFunctions);

	for (i = 0; i < mpcBodies->NumBodies(); i++)
	{
		ReadBody(i);
	}

	for (i = 0; i < masClasses.NumElements(); i++)
	{
		psClass = masClasses.Get(i);
		if (psClass->bUIProject && IsAnalysed(psClass->psClass) && !IsTransient((int32)i, 0) && !HasUIAbove((int32)i, 0))
		{
			ReportClass((int32)i);
		}
	}
	for (i = 0; i < maiOverrides.NumElements(); i++)
	{
		mpsBody = mpcBodies->GetBody((size)maiOverrides.GetValue(i));
		miTokens = (int32)mpsBody->maiTokens.NumElements();
		ReportOverride();
	}

	KillClasses();
	maiOverrides.Kill();
	mcFunctions.Kill();
	mcClasses.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The body uiBody: a Class() is kept, with its calls, and so is an
// analysed Save or Load returning only false.
//
//////////////////////////////////////////////////////////////////////////
void CTransientMark::ReadBody(size uiBody)
{
	const char*	szName;
	const char*	szFunction;

	mpsBody = mpcBodies->GetBody(uiBody);
	miTokens = (int32)mpsBody->maiTokens.NumElements();
	szName = mpsBody->szName.Text();
	if (strchr(szName, '<') != NULL)
	{
		return;
	}
	szFunction = GetFunctionName();
	if ((szFunction - szName) < 3)
	{
		return;
	}
	if (StringCompare(szFunction, "Class") == 0)
	{
		ReadClass(szName, (size)(szFunction - szName) - 2);
	}
	else if (((StringCompare(szFunction, "Save") == 0) || (StringCompare(szFunction, "Load") == 0)) && IsOverride())
	{
		maiOverrides.Add((int32)uiBody);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The class named by the uiLength characters of szClass, from its
// Class()'s body: whether it calls Transient(), and the classes whose
// Class() it calls (Base::Class()).
//
//////////////////////////////////////////////////////////////////////////
void CTransientMark::ReadClass(const char* szClass, size uiLength)
{
	STransientMarkClass*	psClass;
	CChars					szName;
	int32					iIndex;
	int32					i;

	szName.Init(szClass, 0, uiLength);
	if (mcClasses.Get(szName.Text()) != NULL)
	{
		szName.Kill();
		return;
	}
	iIndex = (int32)masClasses.NumElements();
	mcClasses.Put(szName.Text(), &iIndex);
	szName.Kill();

	psClass = masClasses.Add();
	psClass->psClass = mpsBody;
	psClass->aszBases.Init();
	psClass->bMarks = false;
	psClass->bUIProject = IsUIProject();
	psClass->iTransient = -1;
	for (i = 0; i + 3 < miTokens; i++)
	{
		if ((StringCompare(Text(i), "Transient") == 0) && Is(i + 1, "("))
		{
			psClass->bMarks = true;
		}
		else if ((i > 0) && Is(i, "::") && (StringCompare(Text(i + 1), "Class") == 0) && Is(i + 2, "(") && Is(i + 3, ")"))
		{
			psClass->aszBases.Add(Text(i - 1));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the body is an analysed { return false; }, and its function an
// object's Save or Load, taking an object writer or reader.
//
//////////////////////////////////////////////////////////////////////////
bool CTransientMark::IsOverride(void)
{
	CCPPIndexSymbol*	pcSymbol;
	const char*			szKey;

	if ((miTokens != 5) || !Is(0, "{") || !Is(1, "return") || (StringCompare(Text(2), "false") != 0) || !Is(3, ";") || !IsAnalysed(mpsBody))
	{
		return false;
	}
	pcSymbol = GetBodySymbol(&mcFunctions);
	if (pcSymbol == NULL)
	{
		return false;
	}
	szKey = pcSymbol->mszKey.Text();
	return (strstr(szKey, "(CObjectWriter*)") != NULL) || (strstr(szKey, "(CObjectReader*)") != NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether psBody's file is under the analysis's root.  A test's file is
// too, as a test is never an item of a UI project.
//
//////////////////////////////////////////////////////////////////////////
bool CTransientMark::IsAnalysed(SCPPIndexBody* psBody)
{
	return mpcAnalysis->IsAnalysed(mpcAnalysis->GetIndex()->GetFileName(psBody->uiFile));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the body is in a project gaszTransientMarkProjects names.
// False with no workspace.
//
//////////////////////////////////////////////////////////////////////////
bool CTransientMark::IsUIProject(void)
{
	CWorkspaceIndex*	pcWorkspace;
	size				uiProject;

	pcWorkspace = mpcAnalysis->GetWorkspace();
	if (pcWorkspace == NULL)
	{
		return false;
	}
	uiProject = pcWorkspace->FindProjectOfFile(mpcAnalysis->GetIndex()->GetFileName(mpsBody->uiFile));
	if (uiProject == WORKSPACE_NO_PROJECT)
	{
		return false;
	}
	return IsStringInList(pcWorkspace->GetProjectName(uiProject), gaszTransientMarkProjects);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether iClass's Class(), or one its chain calls, calls Transient().
// A class with no Class() defined (-1) has none, and a loop is taken to
// have none.
//
//////////////////////////////////////////////////////////////////////////
bool CTransientMark::IsTransient(int32 iClass, int32 iDepth)
{
	STransientMarkClass*	psClass;
	bool					bTransient;
	size					i;

	if (iClass < 0)
	{
		return false;
	}
	psClass = masClasses.Get((size)iClass);
	if (psClass->iTransient >= 0)
	{
		return psClass->iTransient == 1;
	}
	psClass->iTransient = 0;
	bTransient = psClass->bMarks;
	for (i = 0; !bTransient && (i < psClass->aszBases.NumElements()) && (iDepth < TRANSIENT_MARK_MAX_DEPTH); i++)
	{
		bTransient = IsTransient(FindClass(psClass->aszBases.GetText(i)), iDepth + 1);
	}
	psClass->iTransient = bTransient ? 1 : 0;
	return bTransient;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a class iClass's chain of Class() calls reaches is of a UI
// project: that one is reported, not this.
//
//////////////////////////////////////////////////////////////////////////
bool CTransientMark::HasUIAbove(int32 iClass, int32 iDepth)
{
	STransientMarkClass*	psClass;
	int32					iBase;
	size					i;

	if (iDepth >= TRANSIENT_MARK_MAX_DEPTH)
	{
		return false;
	}
	psClass = masClasses.Get((size)iClass);
	for (i = 0; i < psClass->aszBases.NumElements(); i++)
	{
		iBase = FindClass(psClass->aszBases.GetText(i));
		if ((iBase >= 0) && (masClasses.Get((size)iBase)->bUIProject || HasUIAbove(iBase, iDepth + 1)))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The index in masClasses of the class named szClass; -1 if it has no
// Class() defined.
//
//////////////////////////////////////////////////////////////////////////
int32 CTransientMark::FindClass(const char* szClass)
{
	return CAnalysis::GetInt(&mcClasses, szClass, -1);
}


//////////////////////////////////////////////////////////////////////////
//
// iClass is reported at its Class().
//
//////////////////////////////////////////////////////////////////////////
void CTransientMark::ReportClass(int32 iClass)
{
	CChars	szMessage;

	mpsBody = masClasses.Get((size)iClass)->psClass;
	szMessage.Init(mpsBody->szName.Text());
	szMessage.Append("() is in a UI project, but neither it nor a Class() it calls, up to CObject's, calls Transient(): its objects would be saved, where the UI is built by code each run.  Call Transient() first in it, or keep a database object's class out with //noinspection TransientMark and the reason.");
	ReportBody(szMessage.Text());
	szMessage.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The Save or Load whose body is mpsBody, if its class is transient.
//
//////////////////////////////////////////////////////////////////////////
void CTransientMark::ReportOverride(void)
{
	CChars		szClass;
	CChars		szMessage;
	const char*	szName;
	const char*	szFunction;

	szName = mpsBody->szName.Text();
	szFunction = GetFunctionName();
	szClass.Init(szName, 0, (size)(szFunction - szName) - 2);
	if (IsTransient(FindClass(szClass.Text()), 0))
	{
		szMessage.Init(szClass);
		szMessage.Append(" is transient, so its ");
		szMessage.Append(szFunction);
		szMessage.Append(" is never called (CBaseObject::");
		szMessage.Append(szFunction);
		szMessage.Append("Managed refuses a transient object): remove it, its declaration and its definition.");
		ReportBody(szMessage.Text());
		szMessage.Kill();
	}
	szClass.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTransientMark::KillClasses(void)
{
	size	i;

	for (i = 0; i < masClasses.NumElements(); i++)
	{
		masClasses.Get(i)->aszBases.Kill();
	}
	masClasses.Kill();
}
