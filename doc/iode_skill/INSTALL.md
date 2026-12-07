# Claude `iode` skill: installation

This package lets Claude write, explain, fix or translate IODE code in your projects:
IODE reports (`.rep` files) and Python scripts using the `iode` package. It was made for
**IODE @IODE_VERSION@**.

You do not need Python to install or use it: the skill also works for projects that only use
IODE reports.

Contents:

| File | Role |
|------|------|
| `iode\` | the skill folder |
| `CLAUDE.md` | instructions for Claude, to put at the root of your project |
| `install_iode_skill.bat` | installs the skill (Windows) |
| `iode_skill.zip` | the skill folder zipped, to upload in claude.ai / Claude Desktop |
| `INSTALL.md` | this file |

## Claude Code (terminal, VS Code, Claude Desktop *Code* tab)

Unzip the package, then either:

- **double-click `install_iode_skill.bat`** and type the folder of your project, or run in a
  terminal:
  ```bat
  install_iode_skill.bat C:\path\to\my_project
  ```
  The skill is copied to `C:\path\to\my_project\.claude\skills\iode\` (a previous version is
  replaced) and `CLAUDE.md` to `C:\path\to\my_project\` (only if the project has no `CLAUDE.md`
  yet; otherwise, copy its content into your `CLAUDE.md` yourself);
- or install the skill for all your projects:
  ```bat
  install_iode_skill.bat --user
  ```
  The skill is copied to `%USERPROFILE%\.claude\skills\iode\`. Copy `CLAUDE.md` to your projects
  yourself if you want to;
- or copy the `iode` folder and `CLAUDE.md` by hand to the places above.

Restart Claude Code (or open a new session) after installing.

## claude.ai / Claude Desktop (chat)

1. Upload `iode_skill.zip` in *Settings > Capabilities > Skills*.
2. In your Project, paste the content of `CLAUDE.md` in the Project instructions.

In the chat, Claude cannot run IODE: it tells you which parts of the code it could not check.

## Tell Claude what you use

Edit the section *My IODE setup* at the top of `CLAUDE.md` in your project: say whether you
write reports only, Python scripts or both, and how you run reports (IODE graphical interface,
`iodecmd`, ...). Claude then writes the right kind of code and knows whether it can run it.

## Update

Install the new package the same way: the `iode` skill folder is replaced, your `CLAUDE.md` is
kept.
