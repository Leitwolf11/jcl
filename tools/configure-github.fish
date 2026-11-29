#!/usr/bin/env fish
# SPDX-FileCopyrightText: 2026 JCL's Contributors
# SPDX-License-Identifier: GPL-2.0-only WITH Classpath-exception-2.0

argparse enable-codacy enable-codecov -- $argv; or exit 2
if test (count $argv) -ne 1
    echo "Usage: fish tools/configure-github.fish [--enable-codacy] [--enable-codecov] OWNER/REPO" >&2
    exit 2
end

set -l repo $argv[1]
string match -qr '^[A-Za-z0-9-]+/[A-Za-z0-9_.-]+$' -- "$repo"; or exit 2
set -l rulesets (path resolve (status dirname)/../.github/rulesets)
test -d "$rulesets"; or exit 1

gh api --method PATCH "repos/$repo" \
    -F allow_merge_commit=false -F allow_squash_merge=false -F allow_rebase_merge=true \
    -F allow_auto_merge=true -F web_commit_signoff_required=true --silent; or exit 1

for ruleset in "$rulesets"/*.json
    set -l name (jq -er '.name' "$ruleset"); or exit 1
    set -l id (gh api --paginate "repos/$repo/rulesets?per_page=100" \
        | jq -r --arg name "$name" '.[] | select(.name == $name) | .id'); or exit 1
    switch (count $id)
        case 0
            gh api --method POST "repos/$repo/rulesets" --input "$ruleset" --silent; or exit 1
        case 1
            gh api --method PUT "repos/$repo/rulesets/$id" --input "$ruleset" --silent; or exit 1
        case '*'
            echo "Multiple GitHub rulesets named $name" >&2
            exit 1
    end
    echo "Applied: $name"
end

if set -q _flag_enable_codacy
    set -l secrets (gh secret list --repo "$repo" --json name --jq '.[].name'); or exit 1
    if not contains CODACY_PROJECT_TOKEN $secrets
        if not set -q GITHUB_CODACY_API_TOKEN; or test -z "$GITHUB_CODACY_API_TOKEN"
            echo "GITHUB_CODACY_API_TOKEN is missing from Fish" >&2
            exit 1
        end
        set -l parts (string split / -- "$repo")
        set -l endpoint "https://app.codacy.com/api/v3/organizations/gh/$parts[1]/repositories/$parts[2]/tokens"
        set -l token (printf 'api-token: %s\n' "$GITHUB_CODACY_API_TOKEN" \
            | curl --fail --silent --show-error --request POST --header @- "$endpoint" \
            | jq -er '.data.token | strings | select(length > 0)'); or exit 1
        test -n "$token"; or exit 1
        printf '%s' "$token" | gh secret set CODACY_PROJECT_TOKEN --repo "$repo"; or exit 1
    end
    gh variable set JCL_CODACY_UPLOAD --body true --repo "$repo"; or exit 1
end

if set -q _flag_enable_codecov
    gh variable set JCL_CODECOV_UPLOAD --body true --repo "$repo"; or exit 1
end
