#!/usr/bin/env python3
"""Generate the Arch recipe from the packaged release source."""

import argparse
import hashlib
from pathlib import Path
import re


ROOT = Path(__file__).resolve().parents[1]


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dist", type=Path, help="directory containing the release source tarball")
    args = parser.parse_args()

    version = (ROOT / "VERSION").read_text().strip()
    template = (ROOT / "packaging/aur/PKGBUILD.in").read_text()
    marker = "@SOURCE_SHA256@"
    if not re.search(rf"^pkgver={re.escape(version)}$", template, re.MULTILINE):
        parser.error("PKGBUILD.in version does not match VERSION")
    if template.count(marker) != 1:
        parser.error("PKGBUILD.in must contain exactly one source checksum marker")

    archive_path = args.dist / f"plasma-ai-usage-monitor-{version}.tar.gz"
    with archive_path.open("rb") as archive:
        checksum = hashlib.file_digest(archive, "sha256").hexdigest()

    recipe = args.dist / "PKGBUILD"
    recipe.write_text(template.replace(marker, checksum))
    print(f"Created {recipe}")


if __name__ == "__main__":
    main()
