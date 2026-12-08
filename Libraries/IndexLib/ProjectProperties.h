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
#ifndef __PROJECT_PROPERTIES_H__
#define __PROJECT_PROPERTIES_H__
#include "BaseLib/Chars.h"


//A project's licence, as its properties have it: what the IDE's File Header template writes.
#define PROJECT_LICENCE_LGPL		"LGPL 3"
#define PROJECT_LICENCE_AGPL		"AGPL 3"
#define PROJECT_LICENCE_NONE		"None"
#define PROJECT_LICENCE_DEFAULT		PROJECT_LICENCE_LGPL


//A project's properties, from its .hcp65project beside its .vcxproj, as Properties... in the IDE's Solution Explorer
//shows them (moved from the IDE so hcp65index's Analyse reads the test data too).
struct SProjectProperties
{
	CChars	szLicence;
	CChars	szDocsSite;
	CChars	szTestData;		//The files Optimise #includes and IncludeHygiene leave as they are, relative to the project's folder, ; between.

	void	Init(void);
	void	Kill(void);
	bool	Read(const char* szProjectFile);
	bool	Write(const char* szProjectFile);
	bool	IsTestData(const char* szProjectFile, const char* szFileName);
};


char*	AppendProjectPropertiesFile(const char* szProjectFile, CChars* pszDest);


#endif // __PROJECT_PROPERTIES_H__
