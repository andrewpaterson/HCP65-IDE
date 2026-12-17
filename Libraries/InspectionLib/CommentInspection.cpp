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
#include "BaseLib/ArrayChars.h"
#include "SourceLines.h"
#include "CommentInspection.h"


//////////////////////////////////////////////////////////////////////////
//
// Each comment of szFileName given to InspectComment: its line and the
// column its text starts at (from 0), and the text, without its // or
// its /* and */.  A string or character literal whose line ends in \
// goes on on the next line (C++ translation phase 2), as a test's text does.
// False if the file can't be read.
//
//////////////////////////////////////////////////////////////////////////
bool CCommentInspection::InspectFileComments(const char* szFileName)
{
	CArrayChars		aszLines;
	const char*		sz;
	const char*		szEnd;
	size			uiLine;
	size			i;
	size			uiStart;
	bool			bBlock;
	char			cQuote;
	char			cOpen;

	aszLines.Init();
	if (!CSourceLines::Read(szFileName, &aszLines))
	{
		aszLines.Kill();
		return false;
	}
	bBlock = false;
	cOpen = '\0';
	for (uiLine = 0; uiLine < aszLines.NumElements(); uiLine++)
	{
		sz = aszLines.GetText(uiLine);
		i = 0;
		while (sz[i] != '\0')
		{
			if (bBlock)
			{
				szEnd = strstr(&sz[i], "*/");
				uiStart = i;
				if (szEnd == NULL)
				{
					i = strlen(sz);
				}
				else
				{
					i = (size)(szEnd - sz);
					bBlock = false;
				}
				InspectComment(szFileName, (int32)uiLine, (int32)uiStart, &sz[uiStart], i - uiStart);
				if (!bBlock)
				{
					i += 2;
				}
				continue;
			}
			if ((cOpen != '\0') || (sz[i] == '"') || (sz[i] == '\''))
			{
				//The literal the last line left open, or one starting here.
				cQuote = cOpen;
				cOpen = '\0';
				if (cQuote == '\0')
				{
					cQuote = sz[i];
					i++;
				}
				while ((sz[i] != '\0') && (sz[i] != cQuote))
				{
					if ((sz[i] == '\\') && (sz[i + 1] != '\0'))
					{
						i++;
					}
					i++;
				}
				if (sz[i] != '\0')
				{
					i++;
				}
				else if ((i > 0) && (sz[i - 1] == '\\'))
				{
					cOpen = cQuote;
				}
				continue;
			}
			if ((sz[i] == '/') && (sz[i + 1] == '/'))
			{
				InspectComment(szFileName, (int32)uiLine, (int32)(i + 2), &sz[i + 2], strlen(&sz[i + 2]));
				break;
			}
			if ((sz[i] == '/') && (sz[i + 1] == '*'))
			{
				bBlock = true;
				i += 2;
				continue;
			}
			i++;
		}
	}
	aszLines.Kill();
	return true;
}
