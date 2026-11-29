#!/usr/bin/env bash
# Apply protect-main + protect-development GitHub branch rulesets (requires gh auth, repo admin).
set -euo pipefail

if ! gh auth status >/dev/null 2>&1; then
  echo "ERROR: gh not authenticated. Run: gh auth login   (needs 'repo' / 'admin:repo_hook' scope, repo admin)." >&2
  echo "See exact manual commands below / README in .github/rulesets." >&2
  exit 1
fi

REPO="$(gh repo view --json nameWithOwner -q .nameWithOwner)"
echo "Repository: $REPO"

apply() {
  local name="$1" file="$2"
  echo "Applying ruleset '$name' from $file ..."
  # Create (POST); if it already exists, update it (PUT by id).
  if EXISTING_ID="$(gh api "repos/$REPO/rulesets" --jq ".[] | select(.name==\"$name\") | .id" 2>/dev/null | head -n1)"; [ -n "${EXISTING_ID:-}" ]; then
    gh api -X PUT "repos/$REPO/rulesets/$EXISTING_ID" --input "$file" >/dev/null
    echo "  updated id=$EXISTING_ID"
  else
    local id
    id="$(gh api -X POST "repos/$REPO/rulesets" --input "$file" --jq '.id')"
    echo "  created id=$id"
  fi
}

apply "protect-main" ".github/rulesets/protect-main.json"
apply "protect-development" ".github/rulesets/protect-development.json"

echo "=== Verification summary ==="
gh api "repos/$REPO/rulesets" --jq '.[] | {id, name, target, enforcement, ref_name: .conditions.ref_name, bypass_actors, rules: [.rules[].type]}'
