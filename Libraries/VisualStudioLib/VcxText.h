/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela VisualStudioLib

Codaphela VisualStudioLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela VisualStudioLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela VisualStudioLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __VCX_TEXT_H__
#define __VCX_TEXT_H__
#include "BaseLib/Chars.h"


//A project's, a property sheet's or a solution's text, edited in place: read whole, its entities, its lines and their
//indents, and the line ending it writes (before, VcxSetting.cpp and VcxPropertySetting.cpp each had these under
//their own names, and the file was read into a string seven times).
bool		ReadVcxText(const char* szFileName, CChars* pszDest);
bool		WriteVcxText(const char* szFileName, CChars* pszText);
const char*	FindVcxNewLine(const char* szText);
void		EscapeVcxValue(const char* szValue, CChars* pszDest);
bool		ReplaceVcxValue(CChars* pszText, size uiValue, size uiValueEnd, const char* szValue);
void		UnescapeVcxValue(CChars* pszValue);
size		StartOfVcxLine(const char* szText, size uiAt);
size		AfterVcxLine(const char* szText, size uiAt);
void		GetVcxIndent(const char* szText, size uiAt, CChars* pszDest);


//A build configuration's name, "Configuration|Platform": its platform, after its first bar (NULL if it has none), and
//its configuration, before it (all of it if it has none).  Before, the name was split at its bar by hand 25 times.
//A name with two bars is refused where configurations are named.
const char*	FindVcxPlatform(const char* szName);
void		AppendVcxConfiguration(const char* szName, CChars* pszDest);


#endif // __VCX_TEXT_H__

