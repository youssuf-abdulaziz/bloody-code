# Product

<!-- impeccable:product-schema 1 -->

## Platform

web

## Stack

Static HTML, CSS and JavaScript without a build step, on GitHub Pages. Delegated: a page of one screenful of files needs nothing more.

## Users

Developers who know VS Code and want something small and native, whatever they write: JavaScript, TypeScript, React, Vue, PHP, Python and so on (Youssef, 2027-01-01: "all the languages that VS Code support"). They decide in a minute whether to try it.

## Product Purpose

Bloody Code is a small native code editor that works the way people know from VS Code. The page succeeds when a visitor downloads the right file for their system and is not surprised afterwards.

## Positioning

A small, fast, native code editor, with the shortcuts, command names and settings of VS Code. The goal is every language VS Code supports. It is written in Blood, and the top of the page says so, but it is not presented as an editor for Blood.

## Capabilities and Constraints

- Windows 10 and 11, and Linux with glibc 2.35 or newer, x64 only. No macOS package.
- Version 0.1: no extensions, search across files, debugger, Git view or changeable shortcuts. Syntax colors for the languages `pkg/syntax` of Blood knows (JavaScript, TypeScript, JSX, Python, Rust, C, C++, Objective-C, Swift, Kotlin, SQL, shell, JSON, YAML, TOML, diffs, Blood), not for PHP, Vue, HTML or CSS. Errors, help and definitions for Blood only. The table on the page follows what is built.
- The Windows programs are not signed.
- No telemetry and no updates by itself.
- It is not called a drop-in replacement before 1.0 (the product principles in `docs/roadmap.md`).

## Brand Commitments

- The name is Bloody Code. The logo is `assets/logo-mark.svg`.
- The line from Youssef: "Stupidly fast code editor that you already know. Written in Blood". Keep "stupidly fast" and "written in Blood" at the top, and no "for all your languages" (Youssef, 2027-01-01). Languages have their own section further down, as on the site of VS Code.
- The page matches the look of blood-lang.org (Youssef, 2027-01-01).

## Evidence on Hand

- `docs/phase-1/measurements.md`: every number on the page, and what it leaves out.
- `docs/benchmarks/vs-code.md`: the comparison with VS Code, and how to repeat it.
- `public/img/editor.png`: version 0.1.1 with a small React project.
- There are no customers, testimonials, download counts or other comparisons. Don't make any up.

## Product Principles

1. Say what is missing as plainly as what is there.
2. A number comes with the computer it was measured on.
3. Show the thing at work instead of praising it.

## Accessibility & Inclusion

WCAG 2.2 AA, usable with the keyboard alone, and calm when the system asks for less motion.
