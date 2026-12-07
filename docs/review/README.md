[Start here](start-here.md) · [1 Licence and AI](../CONTRIBUTING.md) · **2 Reviewer's guide** · [3 Fork](https://github.com/fernandozuher/morfo/fork) · [4 Your port](#the-ports) · Reference: [Decisions](../decisions.md) · [Open questions](../open-questions.md)

# Reviewer's guide

This guide explains how the review of a port works: the stages, the answers you can
give, how to send them and who approves. The details of each field are in the
walkthroughs themselves.

This is the text that holds; [README.pt-BR.md](README.pt-BR.md) is its translation
into Portuguese.

## Where you work

The morfo repository holds the ten ports, and you work in a fork of it. You edit the
walkthroughs of your port and, when you fix something, the port's code.

Before you fork, accept the author's invitation to the repository: it arrives by
e-mail and shows on GitHub. morfo is public to read, but only those who were invited
open issues and pull requests.

The functions of a port are grouped in **modules**, such as `nullish`, `strings` and
`math`. What each function must do is in `docs/modules/`, one document per module,
in English, like the code.

## The path

```
port
├─ port entry
└─ for each module, one at a time
    ├─ module opening
    ├─ functions, one at a time
    └─ module closing
```

Each stage is a file you answer, called a **review walkthrough**, and it ends with
the author's approval. The functions of a module start only after its opening is
approved, so that nobody reviews the body of a function whose name or signature may
still change.

| Stage | What you read of the code | What you do |
|---|---|---|
| Port entry | The section of the port's README that says how to run the tests. | Run the tests. |
| Module opening | Only the declaration of each function. Not the body. | Check the name, the parameters and the return of each function. |
| Function | The function's file and the tests the walkthrough cites. | Check the behaviour, the cost, the errors and the tests. |
| Module closing | No code; only the walkthroughs already answered. | Answer one question, and the module is closed. |

Wait for a stage to be approved before you start the next one. The port is reviewed
when every module is closed. There is no final review of the whole port.

## The ports

Each port under review has its page, with the order of the modules and the state of
each stage:

- [C++](cplusplus/README.md)
- [Go](go/README.md)
- [JavaScript](javascript/README.md)
- [TypeScript](typescript/README.md), reviewed after JavaScript, only where it
  differs

The other ports get their page when their review is prepared.

The pages of the ports and the walkthroughs are in Portuguese for this first review,
because the first reviewers speak it. The terms in them map to this guide as
follows: *roteiro* is a walkthrough, *entrada do port* the port entry, *abertura*
and *fechamento* the module opening and closing.

## The review walkthrough

The walkthrough comes filled in. For a function, for example, it says what the
function guarantees, what it costs and why, how it fails and which test checks each
thing, pointing at the lines of the code. You do not search: you check.

The walkthroughs of your port are in `docs/review/<language>/`, one folder per
module. The author publishes the walkthrough of a module's opening first and, once
it is approved, those of the functions. The blank templates are in
[templates/](templates/); you do not need to read them.

## The answers

Each part of a walkthrough brings the possible answers. The most common is one of
three:

- **agree** (*concordo*);
- **disagree** (*discordo*);
- **don't know** (*não sei*). It is a valid answer, better than an "agree" out of
  politeness.

A "disagree" counts only with the justification the walkthrough asks for. The page
of your port has a complete example. Without the justification, it comes back to
you to complete.

The parts marked "(opcional)" may stay blank, and that is a complete answer. We do
not ask you to look for something to put in them.

## How to send

- **One pull request per walkthrough**, from your fork to morfo's `main`, each on a
  branch of its own. You answer by editing the file itself: tick the boxes, fill
  the "Sua resposta" column of the tables and put your name and the date at the end.
- **Commit messages and the pull request title are in English.** For example:
  `docs(review): go, port entry answered`. The answers in the walkthrough are in
  Portuguese. In the description, say whether you used AI.
- **Every commit carries your own e-mail address.** Check it with
  `git config user.email`. CI refuses a commit whose author address ends in
  `noreply.github.com`. The address stays public in morfo's history.
- **Fixes and changes go in the same pull request** as the walkthrough where they
  came up: the fix of an error, with a test that fails without it; the rewrite of a
  function, with its behaviour unchanged; and the rename the author accepted in the
  opening. The walkthrough says how to do each.
- **After the merge, update your fork**, and only then start the next walkthrough.

## What the author does

The author reads the pull request and comments on the code, on GitHub. Questions and
answers follow until the approval. For each answer of yours that does not confirm
the walkthrough, he writes the decision in the walkthrough itself:

- **accepted** (*aceito*): something changes, in the code or in the module's
  document;
- **kept** (*mantido*): it stays as it is, with the reason in one line.

Each observation of yours he sorts as an error (it holds the function until fixed),
a question (decided later, for the ten ports) or a suggestion.

The merge of the pull request is the approval, and only the author approves: GitHub
does not let a pull request into `main` without his approval. Each walkthrough goes
through three states:

| State | What it means |
|---|---|
| **Not reviewed** (*não revisado*) | The walkthrough has no answers. |
| **Reviewed** (*revisado*) | You opened the pull request, with the answers, your name and the date. |
| **Approved** (*aprovado*) | The author merged it. That is the end. |

A port with no outside reviewer is reviewed by the author himself. Since who writes
is not who approves, the walkthroughs of that port stop at **reviewed by the
author** (*revisado pelo autor*).

CI runs on each pull request, and the author approves only when it is green. Your
commits enter morfo as you made them, with your name and your e-mail address.

## What stays out

- **Formatting.** CI checks it in the ports that have a formatter; in C and C++ it
  is done by hand, by the author's decision.
- **What is already decided.** The page of your port and the opening of each module
  cite the decisions the author has already made that hold there. They are not
  reopened. The whole list is in [decisions.md](../decisions.md).
- **What a function should do.** If the module's document says nothing about a
  case, or you disagree with it, write it in the observations of the function's
  walkthrough. The author decides later, for the ten ports at once, and it does not
  hold the function. The opening of each module cites the questions already known
  that hold for it; there is no need to report them again. The whole list is in
  [open-questions.md](../open-questions.md).
- **The rest of the port.** The README and the build are used once, in the port
  entry. Examples, configuration and general comments are not part of this review.
