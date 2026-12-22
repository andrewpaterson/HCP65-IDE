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
#ifndef __VARIABLE_TYPES_H__
#define __VARIABLE_TYPES_H__
#include "BaseLib/ArrayChars.h"
#include "BaseLib/ArrayInt.h"
#include "CppCompilerLib/CPPIndex.h"
#include "Inspection.h"
#include "SourceLines.h"


enum EVariableReport
{
	VR_Report,		//Nothing its writes do is lost with it.
	VR_LeftOut,
	VR_NoFix,		//Reported, for a person to take out.
};


//Design page: HCP65IDE/HCP65IDE/Docs/ide/design/analysis.md
//The variables whose writes do something though nothing reads the variable, which the unused checks (UnusedLocal,
//UnusedField, UnusedPrivateMember) leave out: one of a class with a destructor, its own or a base's (a guard or a holder does its work as
//it is made, assigned and destroyed), a reference that is written (its writes are to what it is bound to), a volatile
//one (its writes are a device's) and a union's field (another of its fields reads what is written).
//
//A member that is a Ptr is reported all the same, but with no fix (VR_NoFix): it is dead unless it is there to keep its
//object alive, which a person has to say.  Its entry in its class's Class() (M_Pointer), which nearly every one has,
//tells the object system where it is, so it isn't a use.  Another field's entry is, as it has it saved.
//
//The index says which class a variable is of; what it doesn't keep is read from the declaration's line.  Where the
//file can't be read, a variable of a class with a destructor is taken for an object, and nothing else is left out.
class CVariableTypes
{
public:
	static void	FindReports(CCPPIndex* pcIndex, CSourceLines* pcLines, CArrayInt* paiVariables, CArrayInt* paiUses, CArrayInt* paiDest);
	static int	GetUses(CCPPIndex* pcIndex, CCPPIndexSymbol* pcVariable);
	static EInspectionFix	AppendRemedy(int iUses, bool bFix, CChars* pszDest);
	static bool	HasDestructor(CCPPIndex* pcIndex, CCPPIndexSymbol* pcClass);
	static void	ReadDeclarator(const char* szLine, size uiName, bool* pbIndirect, bool* pbReference, bool* pbVolatile);
	static bool	IsInUnion(CArrayChars* paszLines, int32 iLine, int32 iColumn);

protected:
	static void	FindClasses(CCPPIndex* pcIndex, CArrayInt* paiVariables, CArrayInt* paiDest);
	static void	AppendLine(SCPPIndexLocation* psLocation, CChars* pszDest);
};


#endif // __VARIABLE_TYPES_H__

