#Runs IDEChecks.py on Windows: the IDE's output lines end in CR LF, so the CRs are taken off each line before the checks
#match them.  Usage: runchecks.py <IDEChecks.py> <HCP65IDE.exe> [check names].
#An IDE that doesn't exit in time is killed and what it had printed is the check's output, with "TIMED OUT" after it,
#so one hung check fails by itself and says how far it got.
import sys, os, importlib.util, subprocess

szChecks = sys.argv[1]
spec = importlib.util.spec_from_file_location("IDEChecks", szChecks)
mod = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mod)

fRun = mod.Run
def Run(szExecutable, szName, asVariables):
	try:
		iCode, aszLines = fRun(szExecutable, szName, asVariables)
	except subprocess.TimeoutExpired as e:
		szOut = (e.stdout or b'').decode('utf-8', 'replace')
		return 1, [s.rstrip('\r') for s in szOut.split('\n')] + ['TIMED OUT']
	return iCode, [s.rstrip('\r') for s in aszLines]
mod.Run = Run

sys.argv = [szChecks] + sys.argv[2:]
sys.exit(mod.main())
