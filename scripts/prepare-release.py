#!/usr/bin/env python3
"""Update app/CMakeLists.txt and CHANGELOG.md for a new release.

Usage: prepare-release.py <VERSION>

Run in the release pull request; see CONTRIBUTING.md, "Releasing".
"""
import re
import subprocess
import sys
from datetime import date

CMAKE = "app/CMakeLists.txt"


def get_repo() -> str:
    """Derive 'owner/repo' from the git remote URL."""
    url = subprocess.check_output(
        ["git", "remote", "get-url", "origin"], text=True
    ).strip()
    m = re.search(r"github\.com[:/](.+?)(?:\.git)?$", url)
    if m:
        return m.group(1)
    raise ValueError(f"Cannot parse GitHub repo from remote URL: {url}")


def update_cmake(version: str) -> None:
    """Replace the version inside the project() call in app/CMakeLists.txt."""
    with open(CMAKE, encoding="utf-8", newline="") as f:
        content = f.read()

    updated, n = re.subn(
        r"(project\([^)]*?VERSION\s+)\d+\.\d+\.\d+",
        rf"\g<1>{version}",
        content,
        count=1,
    )
    if n == 0:
        sys.exit(f"error: no project(... VERSION x.y.z) in {CMAKE}")

    with open(CMAKE, "w", encoding="utf-8", newline="") as f:
        f.write(updated)


def update_changelog(version: str, release_date: str, repo: str) -> None:
    """Move the [Unreleased] entries into a [version] section and update links."""
    with open("CHANGELOG.md", encoding="utf-8") as f:
        content = f.read()

    if f"## [{version}]" in content:
        sys.exit(f"error: CHANGELOG.md already has a [{version}] section")
    if "## [Unreleased]" not in content:
        sys.exit("error: CHANGELOG.md has no [Unreleased] section")

    content = content.replace(
        "## [Unreleased]",
        f"## [Unreleased]\n\n## [{version}] - {release_date}",
        1,
    )

    # The previous version is where the [Unreleased] compare link starts.
    prev = re.search(
        r"^\[Unreleased\]: https://github\.com/.+/compare/v(.+?)\.\.\.HEAD$",
        content,
        re.MULTILINE,
    )
    link = f"[Unreleased]: https://github.com/{repo}/compare/v{version}...HEAD"
    if prev:
        new = (
            f"{link}\n[{version}]: https://github.com/{repo}/compare/"
            f"v{prev.group(1)}...v{version}"
        )
        content = content[: prev.start()] + new + content[prev.end():]
    else:
        content = (
            content.rstrip()
            + f"\n\n{link}\n"
            + f"[{version}]: https://github.com/{repo}/releases/tag/v{version}\n"
        )

    with open("CHANGELOG.md", "w", encoding="utf-8") as f:
        f.write(content)


def main() -> None:
    if len(sys.argv) != 2 or not re.fullmatch(r"\d+\.\d+\.\d+", sys.argv[1]):
        sys.exit("Usage: prepare-release.py <MAJOR.MINOR.PATCH>")

    version = sys.argv[1]
    update_cmake(version)
    update_changelog(version, date.today().isoformat(), get_repo())
    print(f"Prepared release {version}")


if __name__ == "__main__":
    main()
