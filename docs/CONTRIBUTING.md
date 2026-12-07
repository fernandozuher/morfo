[Start here](review/start-here.md) · **1 Licence and AI** · [2 Reviewer's guide](review/README.md) · [3 Fork](https://github.com/fernandozuher/morfo/fork) · [4 Your port](review/README.md#the-ports) · Reference: [Decisions](decisions.md) · [Open questions](open-questions.md)

# Contributing to morfo

morfo is public, and no version of it has been released yet. Anyone may read the
code. For now, issues and pull requests are open only to the reviewers the author
has invited, each to review one port. This document says under which licence your
writing stays, what may be done with AI, and what is open to contribution now.

This is the text that holds; [CONTRIBUTING.pt-BR.md](CONTRIBUTING.pt-BR.md) is its
translation into Portuguese.

## Licence of contributions

By sending a change, you agree that it is distributed with morfo under the MIT
License, the one in [LICENSE](../LICENSE). You remain the author of your
contribution, and your name is on the commit.

There is nothing to sign. Sending a pull request is the agreement.

Every commit carries its author's own e-mail address. An address ending in
`noreply.github.com` is not accepted, and CI checks this on each pull request. The
address stays public in morfo's history.

## Use of AI

What is asked of a reviewer:

1. **The answers to a review walkthrough are yours.** The walkthrough is the file
   you answer at each stage of the review. "Agree", "disagree" and "don't know" are
   your reading, not an AI's. morfo has already been through a review done
   by AI; what this review adds is a person's judgement.
2. **To write a correction, AI is allowed**, provided you have read and understood
   every line and can answer the author's questions about it.
3. **Say in the pull request when you used it.**

What morfo states about itself:

1. The code was written by the author with the help of AI.
2. A review by AI was done and closed. The decisions the author took from it are in
   [decisions.md](decisions.md), and are not reopened.
3. The review walkthroughs are prepared with AI and read by the author before they
   are sent. What comes filled in is a claim to check, not a fact: that is what the
   "disagree" answer is for.

## What is open now: the first review

No person has yet approved the code that exists. The first review does that, one
port at a time, one module at a time, one function at a time. Each stage is small,
has a fixed list of things to check, and ends with an approval by the author.

How it works is in the [reviewer's guide](review/README.md). A newcomer starts at
[review/start-here.md](review/start-here.md).

The review walkthroughs, the page of each port and the answers to them are in
Portuguese for this first review, because the first reviewers speak it. Code,
tests, commit messages and the module docs are in English and stay so. This
document, the first page, the reviewer's guide and the two reference lists,
[decisions.md](decisions.md) and
[open-questions.md](open-questions.md), are in both languages.

## Changes after the first review

The policy for later changes (a fix to an approved function, a change to what a
function does, a new function) will be written when the first review ends. Until
then, a suggestion for a new function or a question about what a function should do
is recorded in the answered walkthrough and decided by the author afterwards. It
does not hold up the review. The questions already known are in
[open-questions.md](open-questions.md).

## Where this comes from

The policy is modelled on three projects the author contributes to.

- **Go**: what a function should do is not argued inside a code review. It is a
  proposal, decided apart.
- **Rust**: an API is unstable until someone signs it off against a fixed list. Here
  a function is done only when its walkthrough has been answered and approved.
- **LLVM and libc++**: who writes a change is not who approves it; a bug fix comes
  with a test that fails without it; a person answers for what an AI helped write.
