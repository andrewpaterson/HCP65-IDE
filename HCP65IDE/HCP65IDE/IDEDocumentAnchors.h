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
#ifndef __IDE_DOCUMENT_ANCHORS_H__
#define __IDE_DOCUMENT_ANCHORS_H__
#include "BaseLib/ArrayTemplatePtr.h"
#include "StandardLib/Object.h"
#include "BaseLib/TextDocument.h"
#include "IDEFeature.h"
#include "IDEEditorTab.h"


class CIDEDocumentAnchors;
struct SIDEPlaceChange;


//Told an open file's edits, so the places kept in it (the navigation history's, Find Usages') stay on the same text.
class CIDEDocumentAnchor : public CTextDocumentListener
{
public:
	CIDEDocumentAnchors*	mpcAnchors;
	CIDEEditorTab*	mpcTab;		//Its tab, not its name: a file renamed while it is open is still its tab's (CleanupPlan3 H3).

	void	Init(CIDEDocumentAnchors* pcAnchors, CIDEEditorTab* pcTab);
	void	Kill(void);
	void	DocumentChanged(STextDocumentChange* psChange) override;
};


typedef CArrayTemplatePtr<CIDEDocumentAnchor>	CArrayIDEDocumentAnchors;


//The places kept in the open files that follow their edits (CleanupPlan3 G4: CIDEDocuments did this beside its tabs):
//an anchor for each open file's tab (Add, Remove) tells DocumentChanged its edits, which moves everything that keeps
//places in it (AdjustPlaces: the navigation history and its edit locations, the results windows).  RestorePlaces puts
//them back as the file was saved when its edits are thrown away, and ReloadTab keeps their lines while a tab's whole
//text is read again.
class CIDEDocumentAnchors : public CIDEFeature
{
CONSTRUCTABLE(CIDEDocumentAnchors);
DESTRUCTABLE(CIDEDocumentAnchors);
protected:
	CArrayIDEDocumentAnchors	mapcAnchors;	//One for each open file.
	bool						mbReloading;	//A tab's text is being read again: the places in it keep their lines.

public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;

	void	Add(Ptr<CIDEEditorTab> pTab);
	void	Remove(Ptr<CIDEEditorTab> pTab);
	void	DocumentChanged(const char* szFileName, STextDocumentChange* psChange);
	void	AdjustPlaces(const char* szFileName, SIDEPlaceChange* psChange);
	void	RestorePlaces(Ptr<CIDEEditorTab> pTab);
	void	ReloadTab(Ptr<CIDEEditorTab> pTab, const char* szText);
};


#endif // __IDE_DOCUMENT_ANCHORS_H__
