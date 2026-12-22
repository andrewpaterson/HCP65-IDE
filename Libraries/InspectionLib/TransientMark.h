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
#ifndef __TRANSIENT_MARK_H__
#define __TRANSIENT_MARK_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/HashMapString.h"
#include "BodyPattern.h"


//A class with a Class() defined, as TransientMark reads it.
struct STransientMarkClass
{
	SCPPIndexBody*	psClass;		//Its Class()'s body.
	CArrayChars		aszBases;		//The classes whose Class() its Class() calls.
	bool			bMarks;			//Its Class() calls Transient().
	bool			bUIProject;		//Its Class() is in a UI project (gaszTransientMarkProjects).
	int32			iTransient;		//Whether its chain calls Transient(): -1 not yet known, else 0 or 1.
};


typedef CArrayTemplate<STransientMarkClass>	CArrayTransientMarkClasses;


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//A house rule (StandardLib's objects): the UI is built by code each run and never saved, so its classes are
//transient, each top class's Class() calling Transient() and the classes deriving from it calling their base's
//Class().  A class whose Class() is in a UI project (WindowLib and the other window libraries, and each program's own
//application project: gaszTransientMarkProjects) and whose chain of Class() calls, up to CObject's, has no
//Transient() is reported at its Class(), unless a class of a UI project is above it in the chain (that one is
//reported).  A database object's class in a UI project is kept out with //noinspection and its reason.  And a Save
//or a Load of a transient class whose body only returns false: a transient object is never saved or loaded
//(CBaseObject::SaveManaged refuses one), so its class needs neither; an overloaded Save or Load (one taking a file
//name beside it) isn't looked at, as its body can't be told from the other's by name.  A Warning.
class CTransientMark : public CBodyPattern
{
protected:
	CArrayTransientMarkClasses	masClasses;
	CHashMapString<int32>		mcClasses;		//Each class's index in masClasses, by its name.
	CHashMapString<int32>		mcFunctions;	//Each function by its name (FindBodyFunctions).
	CArrayInt					maiOverrides;	//The bodies of the Saves and Loads returning only false, by index.

public:
	const char*		GetName(void) override;
	const char*		GetFinds(void) override;
	const char*		GetDo(void) override;
	EInspectionTier	GetTier(void) override;

protected:
	void			Inspect(CAnalysis* pcAnalysis) override;
	void			ReadBody(size uiBody);
	void			ReadClass(const char* szClass, size uiLength);
	bool			IsOverride(void);
	bool			IsAnalysed(SCPPIndexBody* psBody);
	bool			IsUIProject(void);
	bool			IsTransient(int32 iClass, int32 iDepth);
	bool			HasUIAbove(int32 iClass, int32 iDepth);
	int32			FindClass(const char* szClass);
	void			ReportClass(int32 iClass);
	void			ReportOverride(void);
	void			KillClasses(void);
};


#endif // __TRANSIENT_MARK_H__
