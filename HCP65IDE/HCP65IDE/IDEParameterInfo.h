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
#ifndef __IDE_PARAMETER_INFO_H__
#define __IDE_PARAMETER_INFO_H__
#include "BaseLib/ArrayInt.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/InfoPopup.h"
#include "IDEFeature.h"
#include "IDESymbolInfo.h"


class CIDEContent;
class CIDEEditorTab;


//What the popup over the caret's line is showing.
enum EIDEQuickInfo
{
	IQI_None,
	IQI_Parameters,
	IQI_Type,
};


//The popup over the caret's line, as IntelliJ IDEA's:
//
//  - Parameter Info (Control+P): the parameters of the call the caret is in, a row for each function of that name
//    its class declares, the parameter the caret's argument is given to brighter; it follows the caret, and goes when
//    the caret leaves the call, on Escape or a press.
//  - Type Info (Control+Shift+P): the type of the selected expression (found as Introduce Variable finds it), or of
//    the symbol at the caret as it is declared; it goes when the caret moves.
//
//Poll, called each window tick, follows the caret.
//Design page: Docs/ide/design/navigation.md
class CIDEParameterInfo : public CIDEFeature
{
CONSTRUCTABLE(CIDEParameterInfo);
DESTRUCTABLE(CIDEParameterInfo);
protected:
	Ptr<CInfoPopup>			mpInfoPopup;
	EIDEQuickInfo			meInfo;
	Ptr<CIDEEditorTab>		mpInfoTab;
	SIDEEditorPlace			msInfo;  //The caret and the change count it was shown for.
	size					muiInfoOpen;  //Parameter Info: the call's bracket, its name, the caret's argument,
	CChars					mszInfoName;
	size					muiInfoArgument;
	CArrayIDESymbolInfos	masOverloads;  //and the functions of that name.
	CArrayInt				maiBold;  //The caret's parameter in each of the popup's rows: a start and a length each.

public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;

	void	AddCommands(Ptr<CCommandSet> pCommands);
	void	Poll(void);
	void	TabClosed(Ptr<CIDEEditorTab> pTab);
	bool	ShowParameterInfo(void);
	bool	ShowParameterInfoOf(const char* szKey);
	bool	ShowTypeInfo(void);
	bool	HideInfo(void);
	bool	IsInfoShown(void);
	bool	HasEditor(void);
	void	Print(CChars* pszDest);

protected:
	bool	UpdateParameterInfo(bool bSay, const char* szKey = NULL);
	void	FindOverloads(const char* szKey);
	void	AddOverload(const char* szKey);
	void	ShowParameters(void);
	void	ShowOverCaret(void);
	void	KillOverloads(void);
};


#endif // __IDE_PARAMETER_INFO_H__

