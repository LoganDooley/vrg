# vrg handoff

This is a briefing for a new Claude session that will mentor the vrg rebuild. It was written on 2026-12-04, from the Qbie session where this work started. The memory from that session is stored under the Qbie project, so a session started in this folder won't see it. Everything it needs is here.

## What vrg is, and where it's going

vrg is the user's Vulkan render graph library, used by Qbie (`C:\Users\Logan\GraphicsProjects\Qbie`, a micro-voxel engine) as the git submodule `external/vrg`.

Long-term goals:
- A Vulkan render graph that will eventually support **multiple queues** (async compute and transfer, timeline semaphores, queue-family ownership transfers).
- Possibly an **ImGui visualizer** that shows which resources each pass and stage uses.
- A **blog post** explaining how it works. The user should keep short "why" notes for each layer as blog material.

On 2026-12-01 the user replaced the GitHub repo with a fresh one, `github.com/LoganDooley/vrg`, and is now **rebuilding vrg from scratch to learn it properly**.

## How to work with this user (important)

- **The user writes all the code and runs git themselves.** Don't edit project files or run git commands that change anything unless they ask for that specific change. You can read files, build into `out/`, run tests, and write scratch tests in your scratchpad.
- **No code handed over.** Their words: "I don't want to be handed the code. If anything, i should be quizzed on the code so I guarantee I am learning." Give goals, constraints, pitfalls and design questions. Name signatures only where an interface must match. Don't paste code blocks.
- **Reviews:** point at the file and line, say what's wrong and why, or ask a leading question. Let them find the fix.
- **Quiz them:** before a layer (predict the design), during review (why is this line here? what breaks if...?), and at sign-off before they commit. Wait for their answers and give honest feedback.
- **Check a fix before you suggest it.** Try it in a scratch patched copy, then *describe* the fix and say it was tested. (Earlier, a fix went back and forth three times, and the user asked for this.)
- **Go layer by layer, in the order someone new to render graphs would discover things**, not function by function and not commit by commit from the old repo. The user designs each layer first (answering the design questions), and only then compares with the old code in `vrg-temp`. Their version may be better.
- Each layer ends in a configure + build + `ctest` pass, then a quiz, then the user commits.
- Use they/them for the user.

## Repo state (as of 2026-12-04)

- `C:\Users\Logan\GraphicsProjects\vrg`, branch `main`. Commits: `821d6d1 Initial commit` (LICENSE, README) and `e6a2ddd project setup` (.gitignore, CMakeLists.txt, CMakePresets.json, tests/).
- `include/` and `src/` exist but are **empty**. The user removed their first attempt at `usage.h`/`usage.cpp`, which typed in every function at once, so they can restart layer by layer.
- **Known problem:** the committed `CMakeLists.txt` declares `add_library(vrg::vrg ALIAS vrg)` but never creates the real `vrg` target, so configure fails until a real `add_library(vrg ...)` with sources comes before the alias. The user hit this once already. Let them fix it when Layer 1 adds the first source file.
- `tests/main.cpp` is just `int main() { return 0; }`. `tests/CMakeLists.txt` builds `vrg_tests` and registers it with ctest.
- `.vscode/settings.json` uses CMake Tools as the IntelliSense configuration provider. A header shows include errors in VS Code until some `.cpp` in a target includes it. (This was already explained to the user.)
- Git `user.name` isn't set on this machine: the commits show the author as "unknown". Mention this once if it comes up.
- Toolchain: GCC 15 MinGW (ucrt64), MinGW Makefiles, CMake 4.2, Vulkan SDK 1.4.328.1 at `C:/VulkanSDK/1.4.328.1`. Presets build into `out/build/<preset>`.

## The old code: `C:\Users\Logan\GraphicsProjects\vrg-temp` (read-only reference)

This is a clone of the old repo. `main` is at `fcbc8d4`, and there's a `rewrite` branch. Commits from the old rewrite:

| Commit | What it did |
|---|---|
| d58706c | Starting fresh (only deleted old July code) |
| 22dc3b8 | usage layer: enums, `AccessTraits` table, `Resolve`, `CommonLayout`, `IsWriteAccess`, `ToString` |
| bb80e4a | ignore .vscode |
| c4808bb | handles |
| de04139 | graph (declaration + validation) |
| 02454c5 | compiler |
| aebe798 | executor |
| b2157c2 | reformat |
| fcbc8d4 | merge |

Design of the old version:
- Typed, versioned handles: `Write` returns a new version, so declaration order is a valid execution order.
- `Access` + `ShaderStage` usage enums resolve to sync2 flags through a table.
- `Compile` is a pure function that produces a plan. `Execute(graph, plan, cmd, DeviceFns)` records it.
- `PassContext` has `Image`/`View`/`Buffer`/`Address` lookups.
- `FinalState(plan, index)` is carried into the next frame's import.
- Present is a pass with `Access::Present`.
- Single queue only.

Things to raise in quizzes when the user reaches them:
- 22dc3b8 has empty placeholder files. Don't port them.
- The helpers `ConvertToPipelineStages` and `InferShaderStages` have external linkage. They should be file-local: anonymous namespace or `static`.
- The old tests have junk `using L` / `(void)sizeof(L)` lines.
- `AccelStructRead` is listed under "fixed-function accesses" in the enum comment, but its traits row sets `bIsShaderAccess = true`. Ask which is right: a ray-tracing shader reads the TLAS.
- The old `ToString(ShaderStage)` repeats the same separator logic six times. Ask how to make it shorter.

Housekeeping the user hasn't confirmed yet:
- `vrg-temp`'s `origin` remote still points at the **new** repo URL. Advise `git remote remove origin` there, so nothing from the old history gets pushed by accident.
- Suggested backup: a git bundle of vrg-temp, e.g. `C:/Users/Logan/vrg-old.bundle`.
- Qbie's `external/vrg` submodule pins `fcbc8d4`, which the new repo doesn't have. Qbie builds from its local copy until the submodule is repointed, once the rebuild catches up.

## The layer plan

| Layer | Build | Question it answers |
|---|---|---|
| 0. The problem | No code. Write out by hand every barrier a 3-pass frame needs. | What does a barrier actually need? |
| 1. Vocabulary | `Access`, `ShaderStage` (+ bit operators), `PassType`, `Usage`, `ToString` + the first real CMake target + tests | How does a pass *say* what it does, without Vulkan flags? |
| 2. Facts | `AccessTraits` + `GetAccessTraits`, with **only the accesses from the Layer 0 frame** | Which barrier fields follow from the access name alone? |
| 3. Context | `Resolve(Usage, PassType)` → `AccessInfo` | What's left, and where does it come from? |
| 4. Resources | Handles for images and buffers (debug names from here on) | How does a pass refer to a resource it doesn't own? |
| 5. Declaration | Graph: passes declare usages; validate early (e.g. `appliesTo` buffer/image) | What can be rejected before anything runs? |
| 6. Analysis | Compiler: track per-resource state, find hazards, emit barriers. Introduce `IsWriteAccess` and `CommonLayout` here, where they're needed. | When is a barrier needed, and when not? |
| 7. Execution | Executor: record barriers, call pass callbacks | How does the plan become commands? |
| 8. Widen | Fill in the rest of the access table | What else should it support? |
| 9. Multi-queue | Queue assignment, timeline semaphores, ownership transfers | — |
| 10. Visualizer | ImGui view of the compiled plan | — |

Design rules to keep from the start, because of the long-term goals:
1. **The compiler outputs data and records nothing.** The plan is an inspectable structure, used by the executor and later by the visualizer.
2. **Record dependencies before choosing how to sync them.** Store "B depends on A because of resource X" as an edge, then lower it: to a barrier on one queue, or to a semaphore + ownership transfer across queues.
3. **`PassType` will later also mean "which queues can run this."**
4. **Debug names on passes and resources** from Layers 4–5.

Distinctions the user already learned (good things to check during quizzes):
- `Access` is a name.
- `AccessTraits` is what's always true about that name, fixed per access kind. Its `fixedStages` is only meaningful when `bIsShaderAccess` is false.
- `AccessInfo` is the final barrier data for one specific use, produced by `Resolve` from the traits + `Usage` + `PassType`.
- The user's first comment on `AccessTraits` was too vague. It took a few rounds before the comment explained why `AccessTraits` and `AccessInfo` are separate structs.

## Current step: Layer 0 (assigned, not yet handed in)

The user was given this assignment. Review it when they send their notes (probably a notes file in this repo). **Don't add the answers to this file.** Work them out yourself when you review.

Taught so far: a sync2 barrier has three jobs:
- the execution dependency (stage masks);
- the memory dependency (access masks: make writes available, then visible);
- the layout transition, which counts as a write.

Also the hazard rules:
- RAW and WAW need execution + memory;
- WAR needs execution only;
- RAR needs nothing unless the layout changes.

Worked example given: clear an image (`CLEAR` / `TRANSFER_WRITE` / `TRANSFER_DST_OPTIMAL`), then use it as a color attachment.

The frame:
- **A**: an offscreen color image, new each frame.
- **S**: a swapchain image.
- Pass 1: a graphics pass renders into A as a color attachment.
- Pass 2: a compute pass *samples* A and writes S as a storage image. This assumes the swapchain supports `STORAGE` usage.
- Pass 3: present S.

For each barrier the user fills in a six-row table (src stage/access, dst stage/access, old/new layout) with a "why" for every row:
1. A, before pass 1 (old layout for content you don't care about; is there anything to wait on?).
2. A, between passes 1 and 2 (which hazard; which exact compute stage).
3. S, before pass 2 (how the acquire semaphore's `pWaitDstStageMask` relates to this barrier's `srcStageMask`). This is the hardest one.
4. S, after pass 2, before present (present isn't a stage; what makes present wait?).

Reflection questions:
- Which values come only from the access?
- Which depend on the pass? (Would sampling A in a fragment shader change anything?)
- What did each barrier need to know about the *previous* access? That's the state the Layer 6 compiler must track.
- Bonus: if A were kept across frames and frames overlapped, would barrier 1 change? Which hazard is that?

The user was also asked to write down a guess, to revisit in Layer 9: what extra sync beyond a barrier would be needed if the compute pass ran on an async compute queue?

After Layer 0 is reviewed, start Layer 1 with a short guide: the goal, the files involved, the design questions, the pitfalls and how it will be tested. Quiz them before they start typing.
