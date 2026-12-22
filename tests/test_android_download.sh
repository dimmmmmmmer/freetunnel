#!/usr/bin/env bash
# Exercise publication, retries and the protected-branch handoff offline.
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
export RUNNER_TEMP="$tmp" GITHUB_REPOSITORY=dimmmmmmmer/freetunnel
export PATH="$tmp/bin:$PATH"
mkdir -p "$tmp/bin" "$tmp/repo/scripts"
cp scripts/{propose-android-download.sh,update-android-download.py,stable_releases.py} "$tmp/repo/scripts/"
cat > "$tmp/bin/gh" <<'STUB'
#!/usr/bin/env bash
set -eu
echo "$*" >> "$RUNNER_TEMP/calls"
case "$1 $2" in
    "api --paginate")
        echo '[[{"tag_name":"android-1.3.6","published_at":"2026-01-02","draft":false,"prerelease":false,
          "assets":[{"name":"freetunnel-android-1.3.6.apk","size":1000,"state":"uploaded"}]}]]' ;;
    "pr list") if [[ -f "$RUNNER_TEMP/created" ]]; then echo 10; fi ;;
    "pr create") touch "$RUNNER_TEMP/created"; echo 10 ;;
    "workflow run"|"pr merge") ;;
    *) exit 2 ;;
esac
STUB
cat > "$tmp/bin/curl" <<'STUB'
#!/usr/bin/env bash
[[ "$*" == *"/android-1.3.6/freetunnel-android-1.3.6.apk" && -e "$RUNNER_TEMP/live" ]]
STUB
chmod +x "$tmp/bin/"*
git init -q --bare "$tmp/origin"
cd "$tmp/repo"
git init -q -b main
git config user.name Fixture
git config user.email fixture@example.org
git remote add origin "$tmp/origin"
echo '[Download APK](old)' > README.md
git add README.md
git commit -qm base
git push -q origin main
old=$(git rev-parse HEAD)
branch=codex/download-android-1.3.6

propose() {
    bash scripts/propose-android-download.sh android-1.3.6
}
if propose; then echo 'Accepted an unavailable download' >&2; exit 1; fi
test "$(git rev-parse HEAD)" = "$old"
git restore README.md
touch "$tmp/live"
propose
commit=$(git rev-parse HEAD)
test "$(git rev-parse origin/main)" = "$old"
test "$(git rev-parse "origin/$branch")" = "$commit"
test "$(git diff --name-only "$old" "$commit")" = README.md
grep -Fq "pr merge 10 --auto --squash --match-head-commit $commit" "$tmp/calls"
test "$(grep -c '^workflow run ' "$tmp/calls")" = 4
# A rerun after publication is a no-op on the updated tree.
propose
test "$(grep -c '^pr merge ' "$tmp/calls")" = 1
# A rerun from the unchanged main reuses the already open PR and commit.
git switch -q --detach "$old"
propose
test "$(grep -c '^pr create ' "$tmp/calls")" = 1
test "$(grep -c '^pr merge ' "$tmp/calls")" = 2
echo 'Android download promotion and retry checks passed'
