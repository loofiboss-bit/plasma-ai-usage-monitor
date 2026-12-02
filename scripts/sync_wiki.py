#!/usr/bin/env python3
"""Sync generated docs/wiki pages and verified screenshots to the GitHub Wiki."""

from __future__ import annotations

import argparse
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from generate_wiki_docs import (
    ROOT,
    WIKI_DIR,
    current_version,
    expected_files,
    wiki_image_sources,
)
from generate_wiki_docs import (
    check as check_wiki_docs,
)

DEFAULT_WIKI_URL = (
    "https://github.com/loofiboss-bit/plasma-ai-usage-monitor.wiki.git"
)


def run_git(repo: Path, *args: str, check: bool = True) -> subprocess.CompletedProcess[str]:
    return subprocess.run(
        ["git", "-C", str(repo), *args],
        text=True,
        capture_output=True,
        check=check,
    )


def sync_tree(target: Path) -> None:
    expected_md = set(expected_files())
    for existing in target.glob("*.md"):
        if existing.name not in expected_md:
            existing.unlink()
    for name in sorted(expected_md):
        shutil.copy2(WIKI_DIR / name, target / name)

    images_dir = target / "images"
    images_dir.mkdir(parents=True, exist_ok=True)
    expected_images = wiki_image_sources()
    for existing in images_dir.iterdir():
        if existing.is_file() and existing.name not in expected_images:
            existing.unlink()
    for name, src in sorted(expected_images.items()):
        shutil.copy2(src, images_dir / name)


def sync_repo(
    target: Path,
    push: bool,
    commit_message: str | None,
    author_name: str | None,
    author_email: str | None,
) -> int:
    sync_tree(target)
    status = run_git(target, "status", "--short").stdout.strip()
    if not status:
        print("GitHub Wiki is already byte-identical to docs/wiki and image sources.")
        return 0

    print("Pending GitHub Wiki changes:")
    print(status)
    if not push:
        print("Dry run only; pass --push to commit and publish to origin.")
        return 0

    if author_name:
        run_git(target, "config", "user.name", author_name)
    if author_email:
        run_git(target, "config", "user.email", author_email)

    run_git(target, "add", "-A")
    version = current_version(ROOT)
    message = (
        commit_message
        or f"docs(v{version}): sync wiki documentation and screenshots from main"
    )
    run_git(target, "commit", "-m", message)
    run_git(target, "push", "origin", "HEAD:master")
    head = run_git(target, "rev-parse", "--short", "HEAD").stdout.strip()
    print(f"Published GitHub Wiki commit {head}.")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--target",
        type=Path,
        default=None,
        help="Existing local checkout of the .wiki.git repository",
    )
    parser.add_argument(
        "--repo-url",
        default=DEFAULT_WIKI_URL,
        help="Wiki Git URL to clone when --target is omitted",
    )
    parser.add_argument(
        "--push",
        action="store_true",
        help="Commit and push synced changes to origin master",
    )
    parser.add_argument(
        "--commit-message",
        default=None,
        help="Custom commit message when --push is set",
    )
    parser.add_argument("--author-name", default=None)
    parser.add_argument("--author-email", default=None)
    args = parser.parse_args()

    if check_wiki_docs() != 0:
        print("Refusing to sync stale or invalid docs/wiki.", file=sys.stderr)
        return 1

    if args.target is not None:
        if not (args.target / ".git").exists():
            print(f"Not a git checkout: {args.target}", file=sys.stderr)
            return 2
        return sync_repo(
            args.target,
            push=args.push,
            commit_message=args.commit_message,
            author_name=args.author_name,
            author_email=args.author_email,
        )

    with tempfile.TemporaryDirectory(prefix="plasma-ai-wiki-sync-") as tmp:
        clone_dir = Path(tmp) / "wiki"
        clone = subprocess.run(
            ["git", "clone", "--depth", "1", args.repo_url, str(clone_dir)],
            text=True,
            capture_output=True,
            check=False,
        )
        if clone.returncode != 0:
            print(clone.stderr or clone.stdout, file=sys.stderr)
            return clone.returncode
        return sync_repo(
            clone_dir,
            push=args.push,
            commit_message=args.commit_message,
            author_name=args.author_name,
            author_email=args.author_email,
        )


if __name__ == "__main__":
    raise SystemExit(main())
