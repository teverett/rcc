# Agent instructions
## Source Control

* Never commit code in this repository. Do not run `git commit`, `git push`, or any other command that creates or publishes a commit, regardless of what else you're asked to do. Leave changes staged/unstaged in the working
tree and let the user review and commit them themselves.

## Bug Fixes

* Every bug that is discovered should be logged in docs/known-bugs.md
* When a bug is fixed, the corresponding entry in docs/known-bugs.md should be removed
* For every bug fix we make in this project, add a minimum of two tests to verify it
* For every new feature we write in this project, add a minimum of two tests to verify it

## Documentation

* **Conciseness & High Signal:** Write brief, scannable documentation. Eliminate conversational filler, obvious descriptions, and redundant phrasing.
* **Document "Why," Not "What":** Never restate what the code already makes clear. Focus on architecture, intent, edge cases, non-obvious behavior, and setup requirements.
* **Formatting:** Prefer short bullet points, tables, and minimal working code snippets over dense walls of prose.
* **Scope:** Only create or update documentation files when explicitly requested or when changes alter public APIs, setup steps, or system architecture. Do not generate unsolicited READMEs or summaries.
  Do not write historical documentation explaining changes or bug fixes. Only write documentation that explains how code works.
* **Repair:** rewrite any documentation that does not meet these standards, even if it was written by a human.

## CI

* Every github project should have a dependabot configuration
* Every github project should have a CI configuration that runs tests on every push and pull request
* The CI configuration should run on Windows, Linux, and MacOS

## Lumpy

* Sync to lumpy at the end of every turn

## C and C++

* Always fix all warnings in C and C++ code. Do not ignore warnings.

## Project Specific

* Treat rcc as a general purpose multitarget compiler and linker
* rcc may produce boot loaders and bootable disk images as a linker output format/target where it makes sense for a platform

