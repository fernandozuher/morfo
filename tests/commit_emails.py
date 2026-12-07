#!/usr/bin/env python3
"""Every commit of a pull request carries its author's own e-mail address.

docs/CONTRIBUTING.md asks for it: an address ending in `noreply.github.com` hides
who wrote the commit, and `main` takes each commit as its author made it. CI runs
this on the commits a pull request adds.

    python3 tests/commit_emails.py <base> <head>      # from the repository root
"""

import subprocess
import sys

HIDDEN = ("noreply.github.com",)


def commits(base, head):
    log = subprocess.run(
        ["git", "log", "--format=%h%x09%ae%x09%s", f"{base}..{head}"],
        capture_output=True, text=True, check=True,
    ).stdout
    return [line.split("\t", 2) for line in log.splitlines()]


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    found = commits(sys.argv[1], sys.argv[2])
    hidden = [c for c in found if c[1].lower().endswith(HIDDEN)]
    for sha, email, subject in hidden:
        print(f"{sha}  {email}  {subject}")
    if hidden:
        print(
            "\nThese commits hide their author's e-mail. Set your own with "
            "`git config user.email`, then rewrite them "
            "(`git rebase <base> --exec 'git commit --amend --no-edit --reset-author'`)."
        )
        sys.exit(1)
    print(f"{len(found)} commits, each with its author's own e-mail")


if __name__ == "__main__":
    main()
