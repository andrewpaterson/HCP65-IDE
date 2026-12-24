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
#ifndef __IDE_INCLUDES_H__
#define __IDE_INCLUDES_H__
#include "StandardLib/Object.h"
#include "IDEFeature.h"
#include "StandardLib/Pointer.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ArrayInt.h"
#include "WindowLib/CommandSet.h"
#include "WindowLib/MenuContainer.h"
#include "IDECodeModel.h"
#include "IDERefactorUnit.h"


class CIDEContent;
class CMarkupTag;
class CXMLWriter;
struct SIDECaretContext;


//How many of the units that #include a header Optimise #includes checks the header's change in, nearest first, unless
//Settings' Refactoring page says (0 for all of them).
#define IDE_INCLUDES_UNITS_CHECKED	20


//What becomes of one of the file's #includes.
#define IDE_INCLUDE_KEPT		0	//Something the file names comes from it.
#define IDE_INCLUDE_LEFT		1	//Not looked at: a <> one, one inside an #if, code included as text, one whose file isn't found, one a comment keeps, the project's test data.
#define IDE_INCLUDE_REMOVED		2	//Nothing the file names comes from it.
#define IDE_INCLUDE_FORWARD		3	//Only classes named as pointers or references come from it: it becomes their forward declarations.
#define IDE_INCLUDE_NEEDED		4	//It was to go, but the file doesn't compile without it.


struct SIDEIncludeUse
{
	int			iWhat;			//IDE_INCLUDE_.
	CChars		szWritten;		//As the file writes it: "Gauge.h" with its quotes.
	CChars		szWhy;			//"CGauge comes from it".
	CArrayChars	aszClasses;		//IDE_INCLUDE_FORWARD: the declarations written, "class CGauge;".

	void	Init(void);
	void	Kill(void);
};


typedef CArrayTemplate<SIDEIncludeUse>	CArrayIDEIncludeUses;


//A header a file is given an #include of, or isn't, and why.
struct SIDEIncludeHeader
{
	CChars	szHeader;		//Its file.
	CChars	szWhy;			//What comes from it ("CGauge comes from it"), or why it isn't added.

	void	Init(const char* szHeaderFile, const char* szReason);
	void	Kill(void);
};


typedef CArrayTemplate<SIDEIncludeHeader>	CArrayIDEIncludeHeaders;


//A file that got a name through an #include that goes, and the header it is given an #include of for it.
struct SIDEIncludeDependant
{
	CChars	szFile;
	CChars	szHeader;
	size	uiOrder;		//Where the solution lists the file (SortDependants).

	void	Init(const char* szDependant, const char* szHeaderFile);
	void	Kill(void);
};


typedef CArrayTemplate<SIDEIncludeDependant>	CArrayIDEIncludeDependants;


//A unit that #includes a header, that the header's change is checked in too.
struct SIDEIncludeUnit
{
	CChars	szFile;
	CChars	szErrors;		//The errors it has as it is (FindErrorKeys's, a line each), once bFound.
	bool	bFound;

	void	Init(const char* szUnit);
	void	Kill(void);
};


typedef CArrayTemplate<SIDEIncludeUnit>	CArrayIDEIncludeUnits;


//What Optimise #includes found for a file.
struct SIDEIncludePlan
{
	CChars						szFileName;
	CArrayWorkspaceIncludes		asIncludes;		//Its #includes, as it writes them,
	CArrayIDEIncludeUses		asUses;			//and what becomes of each.
	CArrayIDEIncludeHeaders		asAdded;			//The headers it is given an #include of, and what comes from each.
	CArrayIDEIncludeHeaders		asNotAdded;		//The headers it would have been given an #include of that its check has an error with (H5), or its build doesn't find (H6), and why each isn't.
	CArrayChars					aszDeclared;		//The forward declarations it is given besides: "class CPipe;".
	CArrayIDEIncludeDependants	asDependants;		//The files that got a name through an #include that goes, each with its header.
	CArrayIDEIncludeUnits		asUnits;			//A header's: the units that #include it its change is checked in too, their errors found when needed,
	CChars						szBroken;			//and the last of them that had an error more with the plan done (empty for none).
	size						uiUnitsWalked;		//The units found from the header that are checked (the limit's), of
	size						uiUnitsReaching;	//all the units that #include it (H8).
	CArrayChars					aszErrors;			//The errors the file's check has as it is (CIDERefactorUnit::FindErrorKeys).
	bool						bOrder;			//Its #includes are put in order too, and those added go where they belong.
	bool						bReordered;		//Made with its edits: those it had change their order.
	bool						bTestData;			//Its solution's test data (its .hcp65solution says): left as it is.
	bool						bExported;			//An exported header (its .hcp65solution says, B4): its #includes are left as they are.

	void	Init(void);
	void	Kill(void);
};


//A file's #includes put right (Refactorings.txt, 15; Refactor's Optimise #includes, Ctrl+Alt+O, IntelliJ IDEA's
//Optimize Imports), for the file in the editor:
//  - an #include nothing the file names comes from is removed.  What the file names, and which file declares each
//    thing, is the index's answer (CWorkspaceIndex::FindNeeds); a thing declared in a header an #include only reaches
//    (through the #includes of what it finds) counts for that #include if the file has none of the header itself.
//    One whose macros the file uses is kept (the #defines are read from the texts: a macro isn't a need);
//  - an #include only classes come from, each named only as a pointer or a reference, becomes their forward
//    declarations ("class CGauge;"), after the #includes;
//  - a header that declares something the file names, and that none of its #includes reaches (it compiles where
//    whoever #includes it has the header first), is given an #include; one of the solution's only;
//  - a name the file's check doesn't know, that one header of the solution declares, gets that header's #include:
//    type the name, then Ctrl+Alt+O.
//A header's #include that goes may be what brings a name to the files that #include the header: each that names
//something it brought, and no longer reaches its header, is given its own #include of that header.
//
//Then the file is checked as it would be (CIDERefactorUnit, its text and its unit's as they will be): if it has an
//error it hadn't (errors compared, not counted), the #includes that went are tried one at a time and those it needs are
//kept (a header that needs another before it).  <> #includes, those inside an #if, code included as text (an #include
//inside braces, or of a file that isn't a header of declarations: .inl, .inc), a file's #include of its own header, and
//one with a "//noinspection IncludeHygiene" comment above it (CIncludeHygiene::IsKept: the check reports none that this
//leaves, and this removes none the comment keeps out of it) are left as they are.
//
//
//And they are put in order (there is no command to sort them alone): the <> ones first, as they are; then each
//library's ("BaseLib/Chars.h": the directory a name is written with is its library), the libraries from the lowest
//up, one that another's headers reach before it (COrderer has them so), a library's own in the order they are
//with one added after its last; then the headers of the file's own directory, as they are, one added last.  The
//file's own header, and one a comment keeps, stay where they are.  The lines that are sorted are those of the run the
//file's last #include is in, with nothing between them.  If the file has an error it hadn't with them in order (a
//header needs another before it) they are left in the order they are, and one added goes after the last.
//
//The files that got a name through an #include that goes are other files than the one asked about: what each is
//given is shown first (as IntelliJ's Problems Detected), and Cancel changes nothing.  Each is given its #include
//after the last of the library it is of, its own #includes left in their order.
class CIDEIncludes : public CIDEFeature
{
CONSTRUCTABLE(CIDEIncludes);
DESTRUCTABLE(CIDEIncludes);
protected:
	uint32	muiUnitsChecked;	//IDE_INCLUDES_UNITS_CHECKED, as Settings' Refactoring page has it.

public:
	void	Init(CIDEContent* pcContent);
	void	Class(void) override;
	void	Free(void) override;

	void	AddCommands(Ptr<CCommandSet> pCommands);
	void	AddEditorItems(Ptr<CMenuContainer> pRefactor);
	void	AddContextActions(SIDECaretContext* psContext);
	bool	CanOptimise(void);
	bool	FindPlan(SIDEIncludePlan* psDest);
	bool	FindPlanOrSay(SIDEIncludePlan* psDest);
	bool	FindFilePlan(const char* szFileName, SIDEIncludePlan* psDest);
	bool	IsReadWithoutCode(const char* szFileName);
	bool	AddSystemIncludes(const char* szFileName, const char* szText, CArrayChars* paszNames, CIDETextEdits* pcEdits);
	bool	AddIncludes(const char* szFileName, const char* szText, CArrayChars* paszHeaders, CIDETextEdits* pcEdits);
	size	OptimiseExplorerSelection(void);
	bool	Optimise(SIDEIncludePlan* psPlan, CChars* pszStatus = NULL);
	char*	PrintPlan(SIDEIncludePlan* psPlan, CChars* pszDest);
	uint32	GetUnitsChecked(void) const;
	void	SetUnitsChecked(uint32 uiUnits);
	void	ReadSettings(CMarkupTag* pcSettings);
	void	WriteSettings(CXMLWriter* pcWriter);

protected:
	void	OptimiseQueued(void);
	void	ExplorerOptimiseQueued(void);
	bool	CanOptimiseExplorerSelection(void);
	void	FindExplorerFiles(int32 iNode, CArrayChars* paszFiles);
	bool	IsOnlyPointedTo(CIDERefactorUnit* pcUnit, const char* szFileName, const char* szKey);
	bool	AppendForwardDeclaration(const char* szKey, const char* szDeclared, CChars* pszDest);
	void	FindUnknownNames(SIDEIncludePlan* psPlan, CIDERefactorUnit* pcUnit, CIncludeGraph* pcGraph, const char* szText);
	void	SortDependants(SIDEIncludePlan* psPlan);
	void	FindDependants(SIDEIncludePlan* psPlan);
	void	FindWholeClasses(SIDEIncludePlan* psPlan, const char* szText);
	void	MakeEdits(SIDEIncludePlan* psPlan, const char* szText, CIDETextEdits* pcEdits);
	bool	MakeOrderedEdits(const char* szFileName, const char* szText, CArrayWorkspaceIncludes* pasIncludes, CArrayInt* paiGone, CArrayChars* paszAdded, bool bSort, CIDETextEdits* pcEdits, size* puiFirst, size* puiLast, bool* pbReordered);
	void	OrderLibraries(CArrayChars* paszLibraries, CArrayChars* paszLibraryFiles, CArrayChars* paszFileLibraries, CArrayChars* paszDest);
	bool	MakeDependantEdits(SIDEIncludePlan* psPlan, const char* szFileName, const char* szText, CIDETextEdits* pcEdits);
	void	FindErrors(const char* szFileName, char* szText, const char* szUnit, char* szUnitText, CArrayChars* paszDest, CArrayChars* paszHeaderFiles = NULL, CArrayChars* paszHeaderTexts = NULL);
	void	MakeDependantTexts(SIDEIncludePlan* psPlan, CArrayChars* paszFiles, CArrayChars* paszTexts);
	void	FindPlanErrors(SIDEIncludePlan* psPlan, const char* szText, CArrayChars* paszDest);
	bool	IsFileWorse(SIDEIncludePlan* psPlan, const char* szText);
	bool	TakeBackAdditions(SIDEIncludePlan* psPlan, const char* szText);
	bool	KeepBringing(SIDEIncludePlan* psPlan, CIncludeGraph* pcGraph, int iHeader, const char* szUser);
	void	AddMacroHeaders(SIDEIncludePlan* psPlan, CIncludeGraph* pcGraph, int iFile, CArrayInt* paiNodes);
	void	AddPlannedWhy(SIDEIncludePlan* psPlan, const char* szHeader, const char* szWhy);
	bool	IsPlanWorse(SIDEIncludePlan* psPlan, const char* szText);
	void	FindUnitsChecked(SIDEIncludePlan* psPlan);
	void	AddPlanned(SIDEIncludePlan* psPlan, const char* szHeader, const char* szKey);
};


#endif // __IDE_INCLUDES_H__
