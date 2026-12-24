# promotion.md — garlic-llm / DarkGarlic LLM

Last reviewed: 2026-11-29 (America/New_York).

## What it is

A public fork of Leonardo Alegría's Garlic LLM, an open-source GoldHEN homebrew app that runs a 9-billion-parameter language model on a PlayStation 4, PS4 Slim, or PS4 Pro GPU, fully offline. The engine, GPU kernels, and package format are his. Upstream: https://github.com/leonardo-alegria/garlic-llm — site: https://garlicllm.dev.

DarkGarlic LLM keeps that engine and swaps in Huihui's abliterated (refusal-reduced) Qwen3.5-9B (`huihui-ai/Huihui-Qwen3.5-9B-abliterated`, Apache-2.0, based on `Qwen/Qwen3.5-9B`). The fork restyles the app red, black, and white. The on-screen line is: "Abliterated Qwen3.5-9B on your PS4's GPU."

Source of the fork: https://github.com/bemor187/garlic-llm/tree/darkgarlic
Public download (full package with weights): https://huggingface.co/bemor187/darkgarlic-llm-ps4

The default branch `main` tracks upstream. Brian's work lives on `darkgarlic`, cluster branches, and `wip/vision`. A longer older brief, `PROMOTE.md`, also exists on those working branches.

## Current status

- **Shipped:** DarkGarlic LLM **1.20**, one 5,662,638,080-byte pkg (about 5.66 GB), SHA-256 `c387e47009a2a2aeb1a36bf1952ec044a44af7c55751e33e02e6c4000a67bdd3`. Title id `PSAI00001` (installs over Garlic LLM). GoldHEN is required. The app contains no jailbreak.
- Inside the 1.20 package: the 9B q4s weights and MTP head, plus Parakeet TDT 0.6B v3 dictation and Chatterbox spoken replies (hold square to talk). OpenAI-compatible API on the LAN (L3 / port 8080): `/v1/chat/completions` (streaming), `/v1/models`, `/health`.
- **1.21 is not shipped.** On the `darkgarlic` branch: custom system prompt file (`/data/garlic_system.txt`), L2/R2 temperature saved to `/data/garlic_temp.txt`, on-screen chat written to `/data/garlic_transcript.txt`. A local 1.21 package has been built; it is **not** on Hugging Face and has **not** been tested on a PS4. Do not announce 1.21 as out.
- **Vision / image input does not work today.** As of late 2026-11-29 on `wip/vision`, all PC-side checks for M1 and M2 pass: the reference image encoder, fed into the full model on a PC, captions the 3 test images token-for-token like Hugging Face's own encoder in fp32, and the compressed (8-bit) vision weights give the same captions too. Nothing has run on a PS4 yet. Test packages for the console checks (with and without the vision engine code) are built and the checks are scripted, but not run. Next: M4 console checks (planned 2026-11-30), then the M5 GPU encoder (the part that would make it work on a console). The API still silently ignores `image_url` parts.
- Cluster / Stage 2 (bigger models split across several consoles), Ollama-compatible API, tool-calling, embeddings, USB RAG, and web chat have not run on a console. Treat them as plans / unrun branch work.
- Upstream Garlic LLM withdrew its own 1.21 (failed start on some consoles) and went back to 1.20. Do not mix that with Brian's in-progress DarkGarlic 1.21. A 2026-11-29 merge recorded an upstream sync on `darkgarlic` and changed no files there.

## Real milestones

- Stage 1 shipping package: DarkGarlic 1.20 on Hugging Face, voice in and out, LAN API.
- 1.21 quality-of-life files on the `darkgarlic` branch (unreleased).
- Vision: PC reference and 8-bit vision weights verified on `wip/vision` (2026-11-29); not working on a console yet.

## Next up

Image input (console checks next, planned for 2026-11-30; then the GPU encoder). After that, 1.21 only if a console test of a real package passes. Stage 2 waits on hardware.

## Brag points

- Same PS4 package format as Leonardo's Garlic LLM, with Huihui's abliterated Qwen3.5-9B packed in, plus voice, one download.
- Fully offline on a GoldHEN PS4 GPU.
- Hold square to dictate; Chatterbox speaks the reply.
- OpenAI-compatible API on the LAN.
- The hook press coverage of Garlic LLM does not have: the screen line "Abliterated Qwen3.5-9B on your PS4's GPU."

Upstream speed figures (Leonardo Alegría, original Qwen weights, base or Slim PS4): about 31–39 tokens/s in chat, up to 43 tokens/s on code. Do not present those as a new DarkGarlic benchmark. This brief has no new tokens-per-second measurement for the abliterated weights.

## Never claim

- That 1.21 is shipped, packaged for the public, or on Hugging Face.
- That vision works, or that the model "sees pictures" on a console (or at all, today).
- That cluster / Stage 2 / Ollama / tool-calling has run on a PS4.
- That this fork wrote the PS4 GPU path, invented running a language model on a PS4, or trained the model.
- A tokens-per-second number for this build.
- That the GitHub release is the download. https://github.com/bemor187/garlic-llm/releases/tag/darkgarlic-1.20 is a small package with no weights. Installing it leaves the console without the model. Link Hugging Face for the full pkg.
- How to jailbreak a console. DarkGarlic does not contain an exploit. GoldHEN is required and is the user's existing setup.
- Do not demonstrate the abliteration with a criminal, exploit, or self-harm request.
- Do not include local disk paths, console IPs, or Tailscale hostnames in posts.
- Do not mix upstream's withdrawn 1.21 with DarkGarlic 1.21.

## Session updates

### 2026-11-29 — vision PC checks (wip/vision)

- **What changed:** ran the full-model caption test (M1 Check C) and the 8-bit weights caption test (M2) on a PC; added a diagnostic option to the test script; restated Check C to compare against Hugging Face's encoder in fp32 instead of bf16.
- **What works (PC only):** on 3 synthetic test images (shapes, a road sign, a tall triangle), the fork's reference encoder makes the 9B give the same 32-token caption as Hugging Face's own encoder in fp32, e.g. "This image displays a simple, geometric design on a solid blue background…". The 8-bit vision weights (about 470 MB) give the same captions. Against Hugging Face's bf16 encoder, one image (the sign) parts at token 15, where bf16 rounding leaves two words exactly tied; both captions describe the image correctly.
- **Honest limits:** no image has been processed on a PS4. The GPU encoder (M5) is not written. The test images are simple drawings, not photos. On the PC the test runs at about 1 minute per token because the model streams from disk; that says nothing about console speed. Image size is capped at 448×448 by default, which limits fine detail.
- **Console prep (same evening):** the vision start-up test is hooked into the app (vision builds only), a `--vision` build option was added, and two test packages were built (with and without the vision engine code; both compile cleanly). A script now runs the console checks over the network; only installing and starting the app is manual. These are internal test builds, not a release.
- **Next:** M4 console checks (text output unchanged with the vision build, reference image rows fed on the console, API returns a clear error for images), then the GPU encoder.
- **Do not claim from this:** that vision works, that the PS4 "sees" images, or any speed for image input.

## Promo status

Public. Priority daily-build project. Always name Leonardo Alegría in the first or second sentence of a DarkGarlic post, and link the fork and the Hugging Face package. A legacy `PROMOTE.md` on the `darkgarlic` / `wip/vision` branches has additional paste-ready launch-reply text and SHA-256 values; prefer this `promotion.md` for current status and never-claims, and do not copy local Windows paths out of `PROMOTE.md`.
