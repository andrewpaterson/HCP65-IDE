@rem The checks' stand-in for the system's program on Windows (HCP65_IDE_SYSTEM_OPEN), as Open.sh is on Linux: it
@rem writes the file it was given beside itself, in Opened.txt.
@echo %~1>"%~dp0Opened.txt"
