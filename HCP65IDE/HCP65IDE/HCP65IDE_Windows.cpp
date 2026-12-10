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
#ifdef _WIN32
#include <windows.h>
#include "BaseLib/LeakDetector.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/Objects.h"
#include "WinGdiLib/WinGDIWindowFactory.h"
#include "WinInputLib/WinInput.h"
#include "VulkanWindowLib/VulkanWinGDIWindowFactory.h"
#include "IDEMain.h"


//////////////////////////////////////////////////////////////////////////
//
// The command line's files: separated by spaces, a path with spaces in it
// in quotes.
//
//////////////////////////////////////////////////////////////////////////
void SplitIDECommandLine(const char* szCommandLine, CArrayChars* paszDest)
{
	const char*	sz;
	CChars		szFile;
	bool		bQuoted;

	sz = szCommandLine;
	for (;;)
	{
		while ((*sz == ' ') || (*sz == '\t'))
		{
			sz++;
		}
		if (*sz == '\0')
		{
			return;
		}
		szFile.Init();
		bQuoted = false;
		while ((*sz != '\0') && (bQuoted || ((*sz != ' ') && (*sz != '\t'))))
		{
			if (*sz == '"')
			{
				bQuoted = !bQuoted;
			}
			else
			{
				szFile.Append(*sz);
			}
			sz++;
		}
		paszDest->Add(szFile.Text());
		szFile.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Takes szSwitch out of the command line's files: true if it was there.
//
//////////////////////////////////////////////////////////////////////////
bool RemoveIDESwitch(CArrayChars* paszArguments, const char* szSwitch)
{
	size	uiIndex;
	bool	bFound;

	bFound = false;
	for (;;)
	{
		uiIndex = paszArguments->GetIndex(szSwitch);
		if (uiIndex == ARRAY_ELEMENT_NOT_FOUND)
		{
			return bFound;
		}
		paszArguments->Remove(uiIndex);
		bFound = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The IDE's window on Windows, showing the .sln, .vcxproj or
// .hcp65workspace on the command line (or nothing).  More than
// one solution are opened together, the first the startup solution.
// The windows are drawn with Vulkan and presented through a swapchain
// (CommonLibraries' WindowLib/Vulkan.txt), if there's a device that can;
// otherwise, and with -gdi, GDI.  -vulkan, the default, is taken off the
// solutions too.
//
//////////////////////////////////////////////////////////////////////////
int PASCAL WinMain(HINSTANCE hInstance,	HINSTANCE hPrevInstance, LPTSTR lpCmdLine, int nCmdShow)
{
	bool		bResult;
	CArrayChars	aszSolutions;
	int			iResult;
	bool		bVulkan;

	BreakOnAllocation(0);
	StartIDE();

	aszSolutions.Init();
	SplitIDECommandLine((lpCmdLine != NULL) ? lpCmdLine : "", &aszSolutions);
	RemoveIDESwitch(&aszSolutions, "-vulkan");
	bVulkan = !RemoveIDESwitch(&aszSolutions, "-gdi");

	{
		Ptr<CWinGDIWindowFactory>	pNativeFactory;
		CWinInput					cWinInput;

		//Rooted while the IDE runs.  Its windows hold it too, so it's freed after the last of them.
		pNativeFactory = CreateVulkanOrGDIWindowFactory(bVulkan, &gcMemoryAllocator, hInstance, hPrevInstance, nCmdShow, "HCP65IDE");
		ORoot()->Add(pNativeFactory);

		//The app's input reads the devices from the XML, then adds these.
		cWinInput.Init(NULL, false);
		pNativeFactory->SetRawInput(WinRawInputCallback, cWinInput.GetRaw());

		bResult = RunIDE(&pNativeFactory, &cWinInput, &aszSolutions);

		pNativeFactory->SetRawInput(NULL, NULL);
		cWinInput.Kill();
		ORoot()->Remove(pNativeFactory);
		pNativeFactory = NULL;
	}

	aszSolutions.Kill();
	iResult = StopIDE(bResult);
	LeakDetection();
	return iResult;
}


#endif // _WIN32

