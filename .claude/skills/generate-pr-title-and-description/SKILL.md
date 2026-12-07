---
name: generate-pr-title-and-description
description: Generate the title and the description of a GitHub pull request in a Markdown file, to merge the current branch into origin/master, mentioning Claude as co-author. Use when the user asks for a PR title, a PR description, a pull request text or a PR summary for the current branch. It does not create, push or open the pull request.
---

# Generating the title and the description of a pull request

Goal: a Markdown file with the **title** and the **description** of a GitHub pull request that
merges the **current branch** into **`origin/master`**, written for the maintainers who review it.
The description mentions Claude (you) as co-author.

**This skill only writes a file.** Do not push the branch, and do not create or edit the pull
request: the rules of the main `CLAUDE.md` forbid `gh pr ...`. The user opens the pull request on
GitHub and pastes the text.

## Step 1: collect what the branch changes

```bash
git branch --show-current
git fetch -q origin master
git log --format='%h %an | %s%n%b' origin/master..HEAD     # the commits of the branch only
git diff --stat origin/master...HEAD                       # the files changed by the branch
git status --short                                         # uncommitted changes
```

- Describe **only the commits in `origin/master..HEAD`**: commits already in `origin/master` are
  not part of the pull request.
- If there are uncommitted changes, say so to the user: they are not part of the pull request.
- If the branch has no commit ahead of `origin/master`, stop and tell the user.
- Read the diff of the main files (`git diff origin/master...HEAD -- <file>`) when the commit
  messages are not enough to explain *what* changes and *why*.
- Look for the issues closed or referenced (`#1234`, `closes :issue:`, branch name such as
  `..._1347`) in the commit messages and in `doc/source/changes/v<version>.rst.inc`.
- Note what was tested in this conversation (builds, tests, manual checks) and what was not.

## Step 2: write the file

Write the file **outside the tracked files**: `out/pr/<branch_name>.md` (the `out/` folder is
ignored by git). Overwrite it if it exists. Write in English, in plain words.

Structure:

```markdown
# Title

<AREA PREFIX>: <short summary of the change>

# Description

## Summary
<2-5 sentences: what the PR does, why, for whom. Closes #<issue> if any.>

## Changes
<grouped by area (C++ API, Python, GUI, CMake, DOC, tests...). Tables for lists of files.>

## How to test
<commands to build and test (from the main CLAUDE.md), and what was already checked and how.
Say clearly what was NOT tested.>

## Notes for the reviewers
<breaking changes, points needing a decision, known limitations, follow-up work.
Omit the section if there is nothing to say.>

---

This PR was written with **Claude Code** (model <your model name>, Anthropic): <what you did:
code, tests, documentation, this description>. Every commit carries a
`Co-Authored-By: Claude <model>` trailer. It was reviewed and directed by the branch author.

🤖 Generated with [Claude Code](https://claude.com/claude-code)
```

Rules:
- **Title**: one line, under about 80 characters, starting with the area prefix of the commit
  conventions of the main `CLAUDE.md` (`C++ API:`, `PYTHON:`, `GUI:`, `DOC:`, `CMAKE:`,
  `TESTS ...:`); use the main area when several are touched. Never `RELEASE:`.
- **Mention yourself**: the closing paragraph above is mandatory. Use your real model name (the
  one of the commit trailers), and only claim the work you actually did.
- Do not write a bare `@name`: GitHub notifies that user. Put code and roles in backticks.
- Do not include private information: no e-mail address, no local paths of the user's machine
  (write paths relative to the repository).
- Only state facts you checked: the test results you saw in this conversation, the commits you read.

## Step 3: report to the user

Give the full path of the file, the title, and a short list of the sections. Remind the user
that the branch must be pushed and the pull request opened on GitHub by them, and list any
uncommitted changes or unpushed commits you noticed.
