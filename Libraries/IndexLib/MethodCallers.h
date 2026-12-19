/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela IndexLib

Codaphela IndexLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela IndexLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela IndexLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __METHOD_CALLERS_H__
#define __METHOD_CALLERS_H__
#include "BaseLib/ArrayInt.h"
#include "CppCompilerLib/CPPIndex.h"


//How important a member function is to the classes round it, for the website's class pages and the Analyse
//command's UndescribedMethod (Docs/ide/design/analysis.md): how many other classes call it.  An override is called through what it overrides, so the calls of every ancestor's virtual function of its
//name and parameters count as its own.  A call from a class is one in the body of one of its member functions (or
//in the class's own body); a free function's calls count for no class.  The house's methods every class has (Init,
//Kill, Free, Class, Save, Load, its constructors and destructor) say nothing about it and are left out by callers.
//Design page: Docs/ide/design/code-model.md
int32	FindScopeClass(CCPPIndex* pcIndex, const char* szKey, size uiName);
int32	FindMethodClass(CCPPIndex* pcIndex, int32 iFunction);
void	GatherOverridden(CCPPIndex* pcIndex, int32 iFunction, CArrayInt* paiDest);
int32	FindCallerClass(CCPPIndex* pcIndex, SCPPIndexLocation* psLocation);
size	CountOtherCallerClasses(CCPPIndex* pcIndex, int32 iFunction);
bool	IsHouseMethod(const char* szKey);

const char*	FindMemberAccess(const char* szText, int32 iClassLine, int32 iLine);
size		FindMemberLineText(const char* szText, int32 iLine);


#endif // __METHOD_CALLERS_H__

