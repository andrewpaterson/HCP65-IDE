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
#ifndef __KILL_RECORDS_H__
#define __KILL_RECORDS_H__
#include "BaseLib/ArrayTemplate.h"


//An array of records, each with its own Kill, killed with them: IndexLib's and the IDE's arrays of records are killed
//by it.
template<class M>
void KillRecords(CArrayTemplate<M>* pasRecords)
{
	size	i;

	for (i = 0; i < pasRecords->NumElements(); i++)
	{
		pasRecords->Get(i)->Kill();
	}
	pasRecords->Kill();
}


#endif // __KILL_RECORDS_H__

