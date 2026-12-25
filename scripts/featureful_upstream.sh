#!/usr/bin/env bash
# Shows what changed in halflife-featureful since the commit the submodule points to.
# That commit is the base: everything up to it is ported, planned or rejected.
# The submodule is only a reference, it is never built.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
MODULE="external/halflife-featureful"
BRANCH="featureful"
DIR="$ROOT/$MODULE"

usage()
{
	cat <<USAGE
usage: scripts/featureful_upstream.sh <command>
  fetch            get the submodule if it is missing, then new commits
  log [path...]    commits since the base, oldest first
  diff [path...]   changes since the base
  show <commit>    one commit
  mark <commit>    make <commit> the new base and stage it, after everything up to it is ported or rejected
USAGE
}

need_clone()
{
	if [ ! -e "$DIR/.git" ]; then
		echo "error: $MODULE is empty; run 'scripts/featureful_upstream.sh fetch'" >&2
		exit 1
	fi
}

base()
{
	git -C "$ROOT" rev-parse ":$MODULE"
}

command="${1:-}"
[ $# -gt 0 ] && shift
case "$command" in
	fetch)
		if [ ! -e "$DIR/.git" ]; then
			git -C "$ROOT" submodule update --init "$MODULE"
		fi
		git -C "$DIR" fetch -q origin "+refs/heads/$BRANCH:refs/remotes/origin/$BRANCH"
		echo "base $(base)"
		echo "new commits: $(git -C "$DIR" rev-list --count "$(base)..origin/$BRANCH")"
		;;
	log)
		need_clone
		git -C "$DIR" --no-pager log --reverse --date=short --format='%h %cd %s' "$(base)..origin/$BRANCH" -- "$@"
		;;
	diff)
		need_clone
		git -C "$DIR" --no-pager diff "$(base)..origin/$BRANCH" -- "$@"
		;;
	show)
		need_clone
		git -C "$DIR" --no-pager show "${1:?commit missing}"
		;;
	mark)
		need_clone
		commit="$(git -C "$DIR" rev-parse --verify "${1:?commit missing}^{commit}")"
		if ! git -C "$DIR" merge-base --is-ancestor "$(base)" "$commit"; then
			echo "error: $commit does not follow the base $(base)" >&2
			exit 1
		fi
		git -C "$DIR" checkout -q --detach "$commit"
		git -C "$ROOT" add "$MODULE"
		echo "base $commit"
		;;
	*)
		usage
		exit 1
		;;
esac
