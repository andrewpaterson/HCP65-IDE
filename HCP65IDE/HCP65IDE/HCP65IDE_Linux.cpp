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
#include "BaseLib/GlobalMemoryAllocator.h"
#ifdef LINUX_GNU
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "X11Lib/X11WindowFactory.h"
#include "X11Lib/X11Input.h"
#include "VulkanWindowLib/VulkanX11WindowFactory.h"
#include "IDEMain.h"


//////////////////////////////////////////////////////////////////////////
//
// The IDE's window on Linux, on the X display, showing the solutions or
// workspace given (or nothing).
//
// HCP65_IDE_SNAPSHOT=file.png (and HCP65_IDE_SNAPSHOT_TICKS) saves the
// window and closes it.  HCP65_IDE_EXPAND opens every folder in Solution
// Explorer and HCP65_IDE_OPEN=name opens the file of that name, as a
// double click on it does.  The windows are drawn with Vulkan and
// presented through a swapchain (CommonLibraries' WindowLib/Vulkan.txt), if
// there's a device that can; otherwise, and with -gdi, X11Lib's.  -vulkan,
// the default, is taken off the solutions too.
//
//////////////////////////////////////////////////////////////////////////
int main(int argc, char* argv[])
{
	bool		bResult;
	CArrayChars	aszSolutions;
	int			i;
	bool		bVulkan;

	StartIDE();

	aszSolutions.Init();
	bVulkan = true;
	for (i = 1; i < argc; i++)
	{
		if (StringCompare(argv[i], "-gdi") == 0)
		{
			bVulkan = false;
		}
		else if (StringCompare(argv[i], "-vulkan") == 0)
		{
		}
		else
		{
			aszSolutions.Add(argv[i]);
		}
	}

	{
		Ptr<CX11WindowFactory>	pNativeFactory;
		CX11Input				cX11Input;

		//Rooted while the IDE runs.  Its windows hold it too, so it's freed after the last of them.
		pNativeFactory = CreateVulkanOrX11WindowFactory(bVulkan, &gcMemoryAllocator, (const char*)NULL);
		ORoot()->Add(pNativeFactory);
		bResult = pNativeFactory->IsOpen();
		if (bResult)
		{
			//The app's input reads the devices from the XML, then adds these.
			cX11Input.Init();
			pNativeFactory->SetInput(&cX11Input);

			bResult = RunIDE(&pNativeFactory, &cX11Input, &aszSolutions);

			pNativeFactory->SetInput(NULL);
			cX11Input.Kill();
		}
		ORoot()->Remove(pNativeFactory);
		pNativeFactory = NULL;
	}

	aszSolutions.Kill();
	return StopIDE(bResult);
}


#endif // LINUX_GNU

