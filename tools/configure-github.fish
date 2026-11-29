#!/usr/bin/env fish
# SPDX-FileCopyrightText: 2026 JCL's Contributors
# SPDX-License-Identifier: GPL-2.0-only WITH Classpath-exception-2.0

argparse enable-coverage -- $argv; or exit 2
if test (count $argv) -ne 1
    echo "Usage: fish tools/configure-github.fish [--enable-coverage] OWNER/REPO" >&2
    exit 2
end

set -l repo $argv[1]
set -l rulesets (path resolve (status dirname)/../.github/rulesets)
test -d "$rulesets"; or exit 1

gh api --method PATCH "repos/$repo" \
    -F allow_merge_commit=false -F allow_squash_merge=false -F allow_rebase_merge=true \
    -F web_commit_signoff_required=true --silent; or exit 1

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

if set -q _flag_enable_coverage
    if not set -q GITHUB_CODACY_API_TOKEN; or test -z "$GITHUB_CODACY_API_TOKEN"
        echo "GITHUB_CODACY_API_TOKEN is missing from Fish" >&2
        exit 1
    end
    printf '%s' "$GITHUB_CODACY_API_TOKEN" \
        | gh secret set CODACY_API_TOKEN --repo "$repo"; or exit 1
    gh variable set JCL_COVERAGE_UPLOAD --body true --repo "$repo"; or exit 1
end
