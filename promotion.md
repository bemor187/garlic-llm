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
- **Vision / image input does not work today.** As of the evening of 2026-11-29 on `wip/vision`: M1–M4 host work is done; M1 Check C is 2 of 3 (shapes and tall pass; sign fails at a bf16 tie). Next: decide the sign gate, optional M2 `--q8` caption, then M4 console checks, then the M5 GPU encoder. The API still silently ignores `image_url` parts.
- Cluster / Stage 2 (bigger models split across several consoles), Ollama-compatible API, tool-calling, embeddings, USB RAG, and web chat have not run on a console. Treat them as plans / unrun branch work.
- Upstream Garlic LLM withdrew its own 1.21 (failed start on some consoles) and went back to 1.20. Do not mix that with Brian's in-progress DarkGarlic 1.21. A 2026-11-29 merge recorded an upstream sync on `darkgarlic` and changed no files there.

## Real milestones

- Stage 1 shipping package: DarkGarlic 1.20 on Hugging Face, voice in and out, LAN API.
- 1.21 quality-of-life files on the `darkgarlic` branch (unreleased).
- Vision host checks in progress on `wip/vision` (not working on a console yet).

## Next up

Image input (finish remaining host/sign questions, then console checks, then the GPU encoder). After that, 1.21 only if a console test of a real package passes. Stage 2 waits on hardware.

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

## Promo status

Public. Priority daily-build project. Always name Leonardo Alegría in the first or second sentence of a DarkGarlic post, and link the fork and the Hugging Face package. A legacy `PROMOTE.md` on the `darkgarlic` / `wip/vision` branches has additional paste-ready launch-reply text and SHA-256 values; prefer this `promotion.md` for current status and never-claims, and do not copy local Windows paths out of `PROMOTE.md`.
