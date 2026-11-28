/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela HCP65IDE

Codaphela HCP65IDE is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela HCP65IDE is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela HCP65IDE.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "IDEText.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsIDENameChar(char c)
{
	return ((c >= 'a') && (c <= 'z')) || ((c >= 'A') && (c <= 'Z')) || ((c >= '0') && (c <= '9')) || (c == '_');
}


//////////////////////////////////////////////////////////////////////////
//
// A C++ identifier: a letter or underscore then letters, digits and
// underscores.
//
//////////////////////////////////////////////////////////////////////////
bool IsIDEIdentifier(const char* szName)
{
	size	i;
	char	c;

	if ((szName == NULL) || (szName[0] == '\0'))
	{
		return false;
	}
	for (i = 0; szName[i] != '\0'; i++)
	{
		c = szName[i];
		if (!(((c >= 'a') && (c <= 'z')) || ((c >= 'A') && (c <= 'Z')) || (c == '_') || ((i > 0) && (c >= '0') && (c <= '9'))))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The start of the line after the one uiAt is on (the text's end if it
// is the last).
//
//////////////////////////////////////////////////////////////////////////
size FindIDENextLine(const char* szText, size uiAt)
{
	uiAt = FindIDELineEnd(szText, uiAt);
	return (szText[uiAt] == '\n') ? uiAt + 1 : uiAt;
}


//////////////////////////////////////////////////////////////////////////
//
// The start of the line uiAt is on.
//
//////////////////////////////////////////////////////////////////////////
size FindIDELineStart(const char* szText, size uiAt)
{
	while ((uiAt > 0) && (szText[uiAt - 1] != '\n'))
	{
		uiAt--;
	}
	return uiAt;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a line and column (from 0) are in szText; its length if the text
// ends first.
//
//////////////////////////////////////////////////////////////////////////
size FindIDETextOffset(const char* szText, int32 iLine, int32 iColumn)
{
	size	i;
	int32	iAtLine;

	iAtLine = 0;
	for (i = 0; (szText[i] != '\0') && (iAtLine < iLine); i++)
	{
		if (szText[i] == '\n')
		{
			iAtLine++;
		}
	}
	for (; (szText[i] != '\0') && (szText[i] != '\n') && (iColumn > 0); i++, iColumn--)
	{
	}
	return i;
}


//////////////////////////////////////////////////////////////////////////
//
// The position in szText of a line and column (both from 0); the end of
// the line if it is shorter than the column, the end of the text if it
// has fewer lines.
//
//////////////////////////////////////////////////////////////////////////
size FindIDETextPosition(const char* szText, size uiLength, int32 iLine, int32 iColumn)
{
	const char*	szNewLine;
	size		uiPosition;
	size		uiLineEnd;

	uiPosition = 0;
	for (; iLine > 0; iLine--)
	{
		szNewLine = (const char*)memchr(&szText[uiPosition], '\n', uiLength - uiPosition);
		if (szNewLine == NULL)
		{
			return uiLength;
		}
		uiPosition = (size)(szNewLine - szText) + 1;
	}
	szNewLine = (const char*)memchr(&szText[uiPosition], '\n', uiLength - uiPosition);
	uiLineEnd = szNewLine ? (size)(szNewLine - szText) : uiLength;
	uiPosition += (iColumn > 0) ? (size)iColumn : 0;
	return (uiPosition < uiLineEnd) ? uiPosition : uiLineEnd;
}


//////////////////////////////////////////////////////////////////////////
//
// The line and column (from 0) of a place in a text.
//
//////////////////////////////////////////////////////////////////////////
void FindIDELineColumn(const char* szText, size uiAt, int32* piLine, int32* piColumn)
{
	size	i;

	*piLine = 0;
	*piColumn = 0;
	for (i = 0; (i < uiAt) && (szText[i] != '\0'); i++)
	{
		if (szText[i] == '\n')
		{
			(*piLine)++;
			*piColumn = 0;
		}
		else
		{
			(*piColumn)++;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The word (letters, digits and underscores) uiPosition is in or at an
// end of.  False if it is at none.
//
//////////////////////////////////////////////////////////////////////////
bool FindIDEWordAt(const char* szText, size uiPosition, size* puiStart, size* puiEnd)
{
	size	uiStart;
	size	uiEnd;
	char	c;

	uiStart = uiPosition;
	while (uiStart > 0)
	{
		c = szText[uiStart - 1];
		if (!(((c >= 'a') && (c <= 'z')) || ((c >= 'A') && (c <= 'Z')) || ((c >= '0') && (c <= '9')) || (c == '_')))
		{
			break;
		}
		uiStart--;
	}
	uiEnd = uiPosition;
	for (;;)
	{
		c = szText[uiEnd];
		if (!(((c >= 'a') && (c <= 'z')) || ((c >= 'A') && (c <= 'Z')) || ((c >= '0') && (c <= '9')) || (c == '_')))
		{
			break;
		}
		uiEnd++;
	}
	*puiStart = uiStart;
	*puiEnd = uiEnd;
	return uiEnd > uiStart;
}


//////////////////////////////////////////////////////////////////////////
//
// Where the comment over what is at uiAt starts: the start of the first
// of the // lines directly above the line it is on; that line's start if
// there are none.
//
//////////////////////////////////////////////////////////////////////////
size FindIDECommentStart(const char* szText, size uiAt)
{
	size	uiStart;
	size	uiPrevious;
	size	i;

	uiStart = FindIDELineStart(szText, uiAt);
	while (uiStart > 0)
	{
		uiPrevious = FindIDELineStart(szText, uiStart - 1);
		i = SkipIDEBlanks(szText, uiPrevious);
		if ((szText[i] != '/') || (szText[i + 1] != '/'))
		{
			break;
		}
		uiStart = uiPrevious;
	}
	return uiStart;
}


size SkipIDEWhiteSpaceBack(const char* szText, size ui)
{
	while ((ui > 0) && ((szText[ui - 1] == ' ') || (szText[ui - 1] == '\t') || (szText[ui - 1] == '\r') || (szText[ui - 1] == '\n')))
	{
		ui--;
	}
	return ui;
}


//////////////////////////////////////////////////////////////////////////
//
// The first place from uiAt that isn't a space or a tab.
//
//////////////////////////////////////////////////////////////////////////
size SkipIDEBlanks(const char* szText, size uiAt)
{
	while ((szText[uiAt] == ' ') || (szText[uiAt] == '\t'))
	{
		uiAt++;
	}
	return uiAt;
}


//////////////////////////////////////////////////////////////////////////
//
// The first place from uiAt that isn't a space, a tab or a return.
//
//////////////////////////////////////////////////////////////////////////
size SkipIDEBlanksAndReturns(const char* szText, size uiAt)
{
	while ((szText[uiAt] == ' ') || (szText[uiAt] == '\t') || (szText[uiAt] == '\r'))
	{
		uiAt++;
	}
	return uiAt;
}


//////////////////////////////////////////////////////////////////////////
//
// The first place from uiAt that isn't a space, a tab, a return or a new
// line.
//
//////////////////////////////////////////////////////////////////////////
size SkipIDEWhiteSpace(const char* szText, size uiAt)
{
	while ((szText[uiAt] == ' ') || (szText[uiAt] == '\t') || (szText[uiAt] == '\r') || (szText[uiAt] == '\n'))
	{
		uiAt++;
	}
	return uiAt;
}


//////////////////////////////////////////////////////////////////////////
//
// The end of the line uiAt is on: its new line, or the text's end.
//
//////////////////////////////////////////////////////////////////////////
size FindIDELineEnd(const char* szText, size uiAt)
{
	while ((szText[uiAt] != '\0') && (szText[uiAt] != '\n'))
	{
		uiAt++;
	}
	return uiAt;
}


//////////////////////////////////////////////////////////////////////////
//
// The end of the name (letters, digits and underscores) from uiAt; uiAt
// if there is none there.
//
//////////////////////////////////////////////////////////////////////////
size FindIDENameEnd(const char* szText, size uiAt)
{
	while (IsIDENameChar(szText[uiAt]))
	{
		uiAt++;
	}
	return uiAt;
}


//////////////////////////////////////////////////////////////////////////
//
// The start of the spaces and tabs before uiAt; uiAt if there are none.
//
//////////////////////////////////////////////////////////////////////////
size SkipIDEBlanksBack(const char* szText, size uiAt)
{
	while ((uiAt > 0) && ((szText[uiAt - 1] == ' ') || (szText[uiAt - 1] == '\t')))
	{
		uiAt--;
	}
	return uiAt;
}


//////////////////////////////////////////////////////////////////////////
//
// The start of the name (letters, digits and underscores) that ends at
// uiAt; uiAt if there is none.
//
//////////////////////////////////////////////////////////////////////////
size FindIDENameStart(const char* szText, size uiAt)
{
	while ((uiAt > 0) && IsIDENameChar(szText[uiAt - 1]))
	{
		uiAt--;
	}
	return uiAt;
}

