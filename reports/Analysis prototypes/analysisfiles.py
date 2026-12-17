"""What the Analyse command's prototypes share (HCP65IDE/HCP65IDE/AnalysisPlan.txt, Step 0b): the files they read
and the text they read them as.

The files are the tracked .cpp and .h of CommonLibraries/Libraries and HCP65-IDE, leaving out HCP65-IDE's Tests
and Checks (their inputs are test data).  The prototypes are run from the folder holding the checkouts.
"""
import re
import subprocess

#Each repository read, and the folders of it.
REPOSITORIES = (("CommonLibraries", ["Libraries"]), ("HCP65-IDE", ["."]))
LEFT_OUT = re.compile(r"(Tests|HCP65IDE/Checks)/")


#Step 0c's prototypes read HCP65 too: its programs and libraries, not its tests.
REPOSITORIES_0C = REPOSITORIES + (("HCP65", ["."]),)
LEFT_OUT_0C = re.compile(r"(Tests|HCP65IDE/Checks|HCP65-Emulator/TestHCP65Lib)/")


def analysed_files(extensions=(".cpp", ".h"), repositories=REPOSITORIES, left_out=LEFT_OUT):
	files = []
	for repository, folders in repositories:
		out = subprocess.run(["git", "-C", repository, "ls-files"] + folders, capture_output=True, text=True, check=True).stdout
		for path in out.splitlines():
			if path.endswith(extensions) and not left_out.match(path):
				files.append(repository + "/" + path)
	return sorted(files)


def read_text(file_name):
	with open(file_name, encoding="latin-1") as source:
		return source.read()


def strip_comments(text):
	"""Line comments go; a block comment becomes as many newlines, so line numbers hold."""
	text = re.sub(r"//[^\n]*", "", text)
	return re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"), text, flags=re.S)


def line_of(text, offset):
	return text.count("\n", 0, offset) + 1
