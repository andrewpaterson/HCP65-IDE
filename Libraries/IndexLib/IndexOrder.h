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
#ifndef __INDEX_ORDER_H__
#define __INDEX_ORDER_H__
#include "BaseLib/Chars.h"
#include "CppCompilerLib/CPPIndex.h"


//An index (CCPPIndex) as text in its own order: its files, then each symbol by its number with its places as the index
//holds them, then its suppressions, thread marks and findings.  Two indexes that print the same were merged the same
//way, place for place: what the sorted symbol table (CSymbolTable) can't show, since a table made from the same names
//merged in another order is the same table.  `hcp65index -order` writes it, to compare an index made on one thread
//with one made on many, and one run with the next.
//	file TAB <number> TAB <full path>
//	symbol TAB <number> TAB <kind> TAB <key> [TAB virtual]
//	at TAB <file>:<line>:<column>:<length> TAB <role> TAB <usage> TAB <flags, hex> TAB <container's symbol>
//	bases TAB <symbol>...  and  derived TAB <symbol>...
//	suppression, mark and finding lines, each with its file's number and its place
//Lines and columns are from 1.
class CIndexOrder
{
public:
	static void	Print(CCPPIndex* pcIndex, CChars* pszDest);
	static bool	Write(CCPPIndex* pcIndex, const char* szFileName);

protected:
	static void	PrintSymbol(CCPPIndex* pcIndex, size uiSymbol, CChars* pszDest);
	static void	PrintSymbols(const char* szName, CArrayInt* paiSymbols, CChars* pszDest);
	static void	PrintPlace(uint32 uiFile, int32 iLine, int32 iColumn, CChars* pszDest);
	static void	PrintRest(CCPPIndex* pcIndex, CChars* pszDest);
};


#endif // __INDEX_ORDER_H__
