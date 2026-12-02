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
#ifndef __IDE_QUICK_DEFINITION_H__
#define __IDE_QUICK_DEFINITION_H__
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "WindowLib/CommandSet.h"
#include "IDEFeature.h"
#include "IDEChooser.h"


class CIDEContent;


//Quick Definition (Control+Shift+I), as IntelliJ IDEA's: the definition of the symbol at the caret, its code
//previewed in a chooser with its implementations if it has them; Enter goes to the one selected, Escape closes it.
//Design page: Docs/ide/design/navigation.md
class CIDEQuickDefinition : public CIDEFeature
{
CONSTRUCTABLE(CIDEQuickDefinition);
DESTRUCTABLE(CIDEQuickDefinition);
protected:
	Ptr<CIDEChooser>	mpDefinitions;

public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;

	void	AddCommands(Ptr<CCommandSet> pCommands);
	bool	ShowQuickDefinition(void);
	bool	HasEditor(void);
	void	Detach(void);
};


#endif // __IDE_QUICK_DEFINITION_H__

