# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this folder is

This is **not a software project** — it is a personal study folder for the University of Birmingham module *Operating Systems and Systems Programming* (lecturer: Eike Ritter). Contents are course materials the user is revising from for an exam:

- `lectures/` — Week 1-5 lecture PDFs (C programming intro) plus `os_03`-`os_10` lecture PDFs (OS topics: kernel programming, device drivers, memory, synchronisation, processes, scheduling, file systems, Android)
- `problem sheets/` — Practice question PDFs with solutions, and weekly tutorial notes (`week7.txt.txt`, `week8.txt.txt`, `week9.txt.txt`)
- `code/` — C source files and `.tgz`/`.zip` archives demonstrating each week's concepts (sockets, threading, mutexes, race conditions, device drivers, processes, memory management)
- `past papers/` — Three past exam PDFs (2022-23, 2023-24, 2024-25)

The user is preparing for an exam (80% of module grade) and typical requests will be: build a cheat sheet/revision summary, explain a concept from a specific lecture, walk through a code example, work through past paper questions, or extract content from PDFs.

## Module scope (so you can locate material quickly)

Roughly the first half is C programming, the second half is OS concepts:

- **Weeks 1-5**: Computer architecture, C basics, pointers, memory layout (text/data/stack/heap), dynamic memory (`malloc`/`free`, valgrind), strings, structs, linked lists, function pointers, pass-by-reference, threads (`pthread`), mutexes, race conditions, sockets
- **OS lectures (03-10)**: Kernel programming, device drivers, memory management, synchronisation, processes, scheduling, file systems, Android
- Code targets Linux/qemu VM; examples use `gcc`, `pthread`, POSIX sockets, and kernel module conventions

## Working in this folder

- The user's machine is Windows (PowerShell), but the course code is Linux-targeted. Do not try to compile/run the C examples locally unless asked — the user runs them in a qemu VM per the module setup.
- This is **not a git repository**. Don't suggest git workflows unless the user initialises one.
- PDFs are the primary source of truth. Read them with the Read tool (they render as document content). Some are large — prefer reading specific page ranges when extracting targeted content.
- The `.tgz`/`.zip` archives in `code/` are bundled lab exercises. Extract to a temp location if you need to inspect contents; don't extract in place unless asked.
- File names with parenthesised duplicates (e.g. `solutionsPracticeQuestions (3).pdf`, `week4_server_threaded (1).zip`) are likely re-downloads — check both if content seems to differ.

## When the user asks for a cheat sheet or revision summary

The user has previously asked for a consolidated README/cheat sheet covering every lecture, problem sheet, and code example. That is a large task:

- Lectures alone span ~14 PDFs, several of which are 100+ slides
- Build the summary incrementally and save to a markdown file as you go, rather than holding everything in context
- Organise by topic (C programming → threading → OS concepts), not by week, since topics span multiple lectures
- The user wants to convert the markdown into a printed/visual cheat sheet themselves, so favour dense, well-structured markdown over prose
