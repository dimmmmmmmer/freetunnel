#!/usr/bin/env bash
# Called only by the post-publish job on a clean main checkout.
set -euo pipefail
tag="${1:?pass android-X.Y.Z}"
catalog="$RUNNER_TEMP/releases.json"
gh api --paginate --slurp "repos/$GITHUB_REPOSITORY/releases?per_page=100" > "$catalog"
python3 scripts/update-android-download.py --published "$tag" --catalog "$catalog"
if git diff --quiet -- README.md; then
    echo "README already links to $tag"
    exit 0
fi
# Do not point users to a file until GitHub serves it anonymously.
version="${tag#android-}"
curl --fail --silent --show-error --head --location --retry 4 --retry-all-errors --max-time 30 \
    --output /dev/null "https://github.com/$GITHUB_REPOSITORY/releases/download/$tag/freetunnel-android-$version.apk"

branch="codex/download-$tag"
title="Link to the published Android $version APK"
git add -- README.md
if git ls-remote --exit-code origin "refs/heads/$branch" >/dev/null; then
    # A retry must never adopt unrelated changes or overwrite another branch.
    git fetch --no-tags origin "refs/heads/$branch"
    git diff --cached --exit-code FETCH_HEAD --
    head=$(git rev-parse FETCH_HEAD)
else
    git -c user.name='github-actions[bot]' \
        -c user.email='41898282+github-actions[bot]@users.noreply.github.com' commit -m "$title" -- README.md
    head=$(git rev-parse HEAD)
    git push origin "HEAD:refs/heads/$branch"
fi

pr=$(gh pr list --repo "$GITHUB_REPOSITORY" --state open --base main --head "$branch" \
    --json url --jq '.[0].url // empty')
if [[ -z "$pr" ]]; then
    pr=$(gh pr create --repo "$GITHUB_REPOSITORY" --base main --head "$branch" --title "$title" \
        --body "Updates only the Android download in README.md after publication of $tag.")
fi
# Like core-update.yml, dispatch the required checks for a GITHUB_TOKEN PR.
# Branch protection still applies to this exact commit.
for workflow in build.yml tests.yml security.yml android.yml; do
    gh workflow run "$workflow" --repo "$GITHUB_REPOSITORY" --ref "$branch"
done
gh pr merge "$pr" --auto --squash --match-head-commit "$head"
