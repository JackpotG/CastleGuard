"""Check exactly the staged game and editor, even with partly staged files."""
import os
import subprocess
import sys
from tempfile import TemporaryDirectory

GAME = "code/axmol/CastleGuard"
INPUTS = ["tools/config-editor", f"{GAME}/Source", f"{GAME}/Content/config",
          f"{GAME}/Content/atlas", f"{GAME}/Tests/fixtures"]


def main():
    paths = subprocess.check_output(["git", "ls-files", "-z", "--", *INPUTS])
    with TemporaryDirectory(prefix="castleguard-planner-") as tmp:
        subprocess.run(["git", "checkout-index", "-z", "--stdin", "--prefix=" + tmp + os.sep],
                       input=paths, check=True)
        return subprocess.call([sys.executable, "tools/config-editor/check_workbench.py", "--require-node"],
                               cwd=tmp)


if __name__ == "__main__":
    sys.exit(main())
