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
#include <string.h>
#include <stdlib.h>
#include "BaseLib/StringHelper.h"
#include "BaseLib/ArrayChars.h"
#include "CppCompilerLib/CPPSemanticPass.h"
#include "WorkspaceIndex.h"
#include "MarkdownSpans.h"
#include "PageExamples.h"


//The function a block of statements is compiled in.
#define PAGE_EXAMPLE_FUNCTION	"void PageExample(void)\n{\n"


//Words a block that declares starts with.
static const char*	gaszPageExampleDeclarers[] = { "class", "struct", "union", "enum", "namespace", "template", "typedef", "extern", "using", "#" };


//////////////////////////////////////////////////////////////////////////
//
// Whether the line (iLength bytes) has nothing in it from iStart.
//
//////////////////////////////////////////////////////////////////////////
static bool IsPageExampleBlank(const char* szLine, int iStart, int iLength)
{
	int		i;

	for (i = iStart; i < iLength; i++)
	{
		if ((szLine[i] != ' ') && (szLine[i] != '\t') && (szLine[i] != '\r'))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The line (iLength bytes) without the white space around it is szText.
//
//////////////////////////////////////////////////////////////////////////
static bool IsPageExampleLine(const char* szLine, int iLength, const char* szText)
{
	int		iStart;
	int		iEnd;
	int		iText;

	for (iStart = 0; (iStart < iLength) && ((szLine[iStart] == ' ') || (szLine[iStart] == '\t')); iStart++)
	{
	}
	for (iEnd = iLength; (iEnd > iStart) && ((szLine[iEnd - 1] == ' ') || (szLine[iEnd - 1] == '\t') || (szLine[iEnd - 1] == '\r')); iEnd--)
	{
	}
	iText = (int)strlen(szText);
	return (iEnd - iStart == iText) && (strncmp(&szLine[iStart], szText, iText) == 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPageExamples::Init(void)
{
	mszHidden.Init();
	miHidden = -1;
	miHiddenLines = 0;
	masExamples.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPageExamples::Kill(void)
{
	size	i;

	for (i = 0; i < masExamples.NumElements(); i++)
	{
		masExamples.Get(i)->szCode.Kill();
	}
	masExamples.Kill();
	mszHidden.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The page's hidden comment and its ```cpp blocks.  A fence is ``` or ~~~
// (three or more), closed by a run of as many or more of the same; the
// hidden comment is outside fences.
//
//////////////////////////////////////////////////////////////////////////
void CPageExamples::Scan(const char* szPage)
{
	const char*		szLine;
	const char*		szEnd;
	int				iLength;
	int				iLine;
	SMarkdownFence		sFence;
	EMarkdownFenceLine	eFenceLine;
	int				iAfter;
	bool			bHidden;
	SPageExample*	psExample;

	sFence.Init();
	bHidden = false;
	psExample = NULL;
	szLine = szPage;
	for (iLine = 0;; iLine++)
	{
		szEnd = strchr(szLine, '\n');
		iLength = szEnd ? (int)(szEnd - szLine) : (int)strlen(szLine);

		if (bHidden)
		{
			if (IsPageExampleLine(szLine, iLength, "-->"))
			{
				bHidden = false;
			}
			else
			{
				mszHidden.AppendSubString(szLine, iLength);
				mszHidden.Append('\n');
				miHiddenLines++;
			}
		}
		else
		{
			eFenceLine = CMarkdownSpans::StepFence(&sFence, szLine, iLength, &iAfter);
			if (eFenceLine == MFL_Closes)
			{
				psExample = NULL;
			}
			else if (eFenceLine == MFL_Inside)
			{
				if (psExample != NULL)
				{
					psExample->szCode.AppendSubString(szLine, iLength);
					psExample->szCode.Append('\n');
					psExample->iLines++;
				}
			}
			else if (eFenceLine == MFL_Opens)
			{
				if (IsCheckedFence(&szLine[iAfter], iLength - iAfter))
				{
					psExample = masExamples.Add();
					psExample->iFence = iLine;
					psExample->iLines = 0;
					psExample->bDeclares = false;
					psExample->szCode.Init();
				}
			}
			else if (IsPageExampleLine(szLine, iLength, "<!-- cpp"))
			{
				bHidden = true;
				if (miHidden < 0)
				{
					miHidden = iLine + 1;
				}
			}
		}

		if (!szEnd)
		{
			break;
		}
		szLine = szEnd + 1;
	}

	for (iLine = (int)masExamples.NumElements() - 1; iLine >= 0; iLine--)
	{
		psExample = masExamples.Get(iLine);
		if (IsIncluded(psExample->szCode.Text()))
		{
			psExample->szCode.Kill();
			masExamples.RemoveAt(iLine);
		}
		else
		{
			psExample->bDeclares = IsDeclaring(psExample->szCode.Text());
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a block is only snippets (--8<-- "Test.cpp:section" lines,
// pymdownx.snippets): its code is compiled where it comes from, a test.
//
//////////////////////////////////////////////////////////////////////////
bool CPageExamples::IsIncluded(const char* szCode)
{
	CArrayChars		aszLines;
	const char*		szLine;
	size			i;
	bool			bIncluded;

	aszLines.Init();
	aszLines.Split(szCode, '\n');
	bIncluded = false;
	for (i = 0; i < aszLines.NumElements(); i++)
	{
		szLine = aszLines.GetText(i);
		if (IsPageExampleBlank(szLine, 0, (int)strlen(szLine)))
		{
			continue;
		}
		if (strncmp(szLine, "--8<--", 6) != 0)
		{
			bIncluded = false;
			break;
		}
		bIncluded = true;
	}
	aszLines.Kill();
	return bIncluded;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a fence's info string (after its backticks) makes it a block
// that is checked: cpp, or {.cpp ...} without .no-check.
//
//////////////////////////////////////////////////////////////////////////
bool CPageExamples::IsCheckedFence(const char* szInfo, int iLength)
{
	int		i;
	int		iWord;
	bool	bCpp;

	for (i = 0; (i < iLength) && ((szInfo[i] == ' ') || (szInfo[i] == '\t')); i++)
	{
	}
	if ((i + 3 <= iLength) && (strncmp(&szInfo[i], "cpp", 3) == 0))
	{
		return (i + 3 == iLength) || (szInfo[i + 3] == ' ') || (szInfo[i + 3] == '\t') || (szInfo[i + 3] == '\r');
	}
	if ((i >= iLength) || (szInfo[i] != '{'))
	{
		return false;
	}

	bCpp = false;
	for (i++; (i < iLength) && (szInfo[i] != '}');)
	{
		for (; (i < iLength) && ((szInfo[i] == ' ') || (szInfo[i] == '\t')); i++)
		{
		}
		for (iWord = i; (i < iLength) && (szInfo[i] != ' ') && (szInfo[i] != '\t') && (szInfo[i] != '}'); i++)
		{
		}
		if ((i - iWord == 4) && (strncmp(&szInfo[iWord], ".cpp", 4) == 0))
		{
			bCpp = true;
		}
		else if ((i - iWord == 9) && (strncmp(&szInfo[iWord], ".no-check", 9) == 0))
		{
			return false;
		}
	}
	return bCpp;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a block declares, so is compiled at file scope: its first line
// of code (not blank, not a // comment) starts at column 0 with a word
// that declares (class, namespace, #include...), or is followed by "{"
// at column 0 (a function written out).
//
//////////////////////////////////////////////////////////////////////////
bool CPageExamples::IsDeclaring(const char* szCode)
{
	CArrayChars		aszLines;
	const char*		szLine;
	const char*		szFirst;
	size			i;
	size			j;
	size			uiLength;
	bool			bDeclares;

	aszLines.Init();
	aszLines.Split(szCode, '\n');
	bDeclares = false;
	for (i = 0; i < aszLines.NumElements(); i++)
	{
		szLine = aszLines.GetText(i);
		for (szFirst = szLine; (*szFirst == ' ') || (*szFirst == '\t'); szFirst++)
		{
		}
		if (IsPageExampleBlank(szLine, 0, (int)strlen(szLine)) || (strncmp(szFirst, "//", 2) == 0))
		{
			continue;
		}
		if ((szLine[0] == ' ') || (szLine[0] == '\t'))
		{
			break;
		}
		for (j = 0; j < sizeof(gaszPageExampleDeclarers) / sizeof(char*); j++)
		{
			uiLength = strlen(gaszPageExampleDeclarers[j]);
			if ((strncmp(szLine, gaszPageExampleDeclarers[j], uiLength) == 0) && ((szLine[0] == '#') || (szLine[uiLength] == ' ') || (szLine[uiLength] == '\t') || (szLine[uiLength] == '<') || (szLine[uiLength] == '\0')))
			{
				bDeclares = true;
			}
		}
		for (j = i + 1; !bDeclares && (j < aszLines.NumElements()); j++)
		{
			szLine = aszLines.GetText(j);
			if (!IsPageExampleBlank(szLine, 0, (int)strlen(szLine)))
			{
				bDeclares = (szLine[0] == '{');
				break;
			}
		}
		break;
	}
	aszLines.Kill();
	return bDeclares;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CPageExamples::NumExamples(void) { return masExamples.NumElements(); }
SPageExample* CPageExamples::Get(size uiIndex) { return masExamples.Get(uiIndex); }
bool CPageExamples::HasHidden(void) { return miHidden >= 0; }
const char* CPageExamples::GetHidden(void) { return mszHidden.Text(); }


//////////////////////////////////////////////////////////////////////////
//
// The text compiled for an example: the hidden lines, then the block, in
// a function if it doesn't declare.
//
//////////////////////////////////////////////////////////////////////////
void CPageExamples::MakeUnit(size uiIndex, CChars* pszDest)
{
	SPageExample*	psExample;

	psExample = masExamples.Get(uiIndex);
	pszDest->Append(&mszHidden);
	if (psExample->bDeclares)
	{
		pszDest->Append(&psExample->szCode);
	}
	else
	{
		pszDest->Append(PAGE_EXAMPLE_FUNCTION);
		pszDest->Append(&psExample->szCode);
		pszDest->Append("}\n");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The page line (0 based) of a line of an example's unit: a hidden line's
// own, a line of the block its own, and the function around a block its
// opening fence's.
//
//////////////////////////////////////////////////////////////////////////
int CPageExamples::GetPageLine(size uiIndex, int iUnitLine)
{
	SPageExample*	psExample;
	int				iStart;

	psExample = masExamples.Get(uiIndex);
	if ((iUnitLine >= 0) && (iUnitLine < miHiddenLines))
	{
		return miHidden + iUnitLine;
	}
	iStart = miHiddenLines + (psExample->bDeclares ? 0 : 2);
	if ((iUnitLine >= iStart) && (iUnitLine < iStart + psExample->iLines))
	{
		return psExample->iFence + 1 + (iUnitLine - iStart);
	}
	return psExample->iFence;
}


//////////////////////////////////////////////////////////////////////////
//
// The file an example is compiled as: beside its page, so that what it
// includes is found as from the page's folder.
//
//////////////////////////////////////////////////////////////////////////
void CPageExamples::GetUnitFile(const char* szPageFile, size uiIndex, CChars* pszDest)
{
	pszDest->Append(szPageFile);
	pszDest->Append('.');
	pszDest->Append((int)(uiIndex + 1));
	pszDest->Append(".cpp");
}


//////////////////////////////////////////////////////////////////////////
//
// Each example compiled as a unit of the workspace's project uiProject
// (the page's) and checked: the preprocessor's, the parser's and the
// check's errors in the example's own text, at their page lines.  The
// page must have been scanned.  False if an example couldn't be compiled
// at all.
//
//////////////////////////////////////////////////////////////////////////
bool CPageExamples::Check(CWorkspaceIndex* pcIndex, size uiProject, const char* szPageFile, CArrayPageExampleProblems* pasDest)
{
	CParsedUnit			cUnit;
	CArrayUnitProblems	asProblems;
	SUnitProblem*		psProblem;
	CChars				szText;
	CChars				szUnitFile;
	CChars				szErrors;
	size				i;
	size				j;
	bool				bResult;

	bResult = true;
	for (i = 0; i < masExamples.NumElements(); i++)
	{
		szText.Init();
		szUnitFile.Init();
		szErrors.Init();
		MakeUnit(i, &szText);
		GetUnitFile(szPageFile, i, &szUnitFile);
		cUnit.Init();
		if (!pcIndex->ParseUnit(uiProject, szUnitFile.Text(), szText.Text(), &cUnit, &szErrors))
		{
			AddProblem(pasDest, masExamples.Get(i)->iFence, 0, "The page's project can't compile its examples.");
			bResult = false;
		}
		else
		{
			//Checked for the page's project's target, as the index checks its other units (CleanupPlan3 W9: the host's, so an
			//HCP65 page's int was 4 bytes).
			asProblems.Init();
			cUnit.FindProblems(szErrors.Text(), szUnitFile.Text(), false, &asProblems);
			for (j = 0; j < asProblems.NumElements(); j++)
			{
				psProblem = asProblems.Get(j);
				AddProblem(pasDest, GetPageLine(i, psProblem->iLine), psProblem->iColumn, psProblem->szMessage.Text());
			}
			KillUnitProblems(&asProblems);
		}
		cUnit.Kill();
		szErrors.Kill();
		szUnitFile.Kill();
		szText.Kill();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPageExamples::AddProblem(CArrayPageExampleProblems* pasDest, int iLine, int iColumn, const char* szMessage)
{
	SPageExampleProblem*	psProblem;

	psProblem = pasDest->Add();
	psProblem->iLine = iLine;
	psProblem->iColumn = iColumn;
	psProblem->szMessage.Init(szMessage);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPageExamples::KillProblems(CArrayPageExampleProblems* pasProblems)
{
	size	i;

	for (i = 0; i < pasProblems->NumElements(); i++)
	{
		pasProblems->Get(i)->szMessage.Kill();
	}
	pasProblems->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A line each, as the website's build and the IDE's Build tab read them:
// "<page>:<line>:<column>: error: <message>", from 1.
//
//////////////////////////////////////////////////////////////////////////
void CPageExamples::PrintProblems(const char* szPageFile, CArrayPageExampleProblems* pasProblems, CChars* pszDest)
{
	SPageExampleProblem*	psProblem;
	size					i;

	for (i = 0; i < pasProblems->NumElements(); i++)
	{
		psProblem = pasProblems->Get(i);
		pszDest->Append(szPageFile);
		pszDest->Append(':');
		pszDest->Append(psProblem->iLine + 1);
		pszDest->Append(':');
		pszDest->Append(psProblem->iColumn + 1);
		pszDest->Append(": error: ");
		pszDest->Append(&psProblem->szMessage);
		pszDest->Append('\n');
	}
}

