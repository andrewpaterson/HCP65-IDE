#The IDE checks, a module for each area (CleanupPlan2 K4).  CHECKS is them all, area by area, the order they run in.
from . import moving, renaming, introducing, refactoring, navigation, usages, editor, building, inspections, debugger, git, claude_index, other

CHECKS = (moving.CHECKS + renaming.CHECKS + introducing.CHECKS + refactoring.CHECKS + navigation.CHECKS + usages.CHECKS
		  + editor.CHECKS + building.CHECKS + inspections.CHECKS + debugger.CHECKS + git.CHECKS + claude_index.CHECKS + other.CHECKS)
