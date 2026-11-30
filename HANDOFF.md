# HANDOFF — DarkGarlic vision (image input) for Qwen3.5-9B

**Standing rule for every agent:** After each work session, add detailed updates (what changed, what works, what's next, honest limits) to `promotion.md` for the promotion team. Then re-add this exact note to the top of this handoff file whenever you rewrite it.


Branch: `darkgarlic`. Target model: `huihui-ai/Huihui-Qwen3.5-9B-abliterated` (same architecture as `Qwen/Qwen3.5-9B`).
Goal: let the PS4 app and the OpenAI-compatible API accept an image and have the 9B answer about it, fully offline.

## Status

- **Vision does not work today.** No encoder code in `chat/`, `shaders/` or `pc/`.
- Converters (`pc/local_qwen35_9b.py`, `pc/modal_qwen35_9b.py`, `pc/convert_9b_q4s.py`) read only `model.language_model.*`; `model.visual.*` is dropped.
- `chat/api_proto.c` (message content parser, ~line 389) keeps only `text` parts. `image_url` parts are **silently ignored**: the model answers without the image and the client gets no error.

## Model facts (from the checkpoint's `config.json`)

| Item | Value |
|---|---|
| Architecture | `Qwen3_5ForConditionalGeneration`; vision tower ships in the 9B checkpoint |
| Vision tower | 27 blocks, hidden 1152, 16 heads, MLP 4304, `gelu_pytorch_tanh` |
| Patches | `patch_size` 16, `temporal_patch_size` 2 (Conv3d; a still image is repeated in time), `spatial_merge_size` 2 |
| Position embed | learned, `num_position_embeddings` 2304 (48×48 grid, interpolate to the image grid) |
| Deepstack | `deepstack_visual_indexes` empty → merger output only, no mid-layer injection |
| Merger output | 4096 = text hidden size → rows drop straight into the LLM embedding stream |
| Tokens | vision_start `248053`, vision_end `248054`, image_pad `248056`, video_pad `248057` |
| Text RoPE | `mrope_interleaved: true`, `mrope_section [11, 11, 10]`, `partial_rotary_factor 0.25`, head_dim 256 → 64 rope dims = 32 pairs = 11+11+10. Matches `ROPE_DIM 64` in `shaders/qwen35.cl`. `rope_theta` 1e7 |

Estimates (arithmetic, not measured): vision tower ≈ 0.45B params → ≈ 250 MiB at Q4, ≈ 900 MiB fp16. A 448×448 image = 28×28 = 784 patches → **196 image tokens**; encoder ≈ 0.65 TFLOP.

## Design

1. **Streamed encoder.** Weights stored one block per record; the GPU loads one block at a time from disk (like the embedding rows today). Resident: ~10 MiB weights + a few MiB activations. Does not compete with MTP / voice memory. Cost: ~250 MiB disk read per image.
2. **Embedding injection.** Image positions take float rows from the encoder instead of the `embed` lookup.
3. **M-RoPE.** `rope` in `shaders/attn.h` is a `[MAX_SEQ][ROPE_DIM]` table indexed by 1D pos. Add a per-token rope row path: text tokens use the table (t=h=w=pos), image tokens get rows built from (t, h, w), interleaved over the 32 pairs per `mrope_section`. Positions after an image continue from `max(t,h,w)+1` (HF `get_rope_index` rule — verify in M1).
4. **API.** `image_url` with `data:image/*;base64,` → decode (stb_image) → resize to multiple of 32, cap 448×448 by default → prompt gets `<vision_start> + N×<image_pad> + <vision_end>`. Remote `http(s)://` URLs → 400 error (offline device). Later: Ollama `images: [...]`.

## Milestones and checks

Each milestone ends with a **check**; do not start the next milestone until it passes.

### M0 — Weights available
- [x] Confirm the local HF snapshot has the shards holding `model.visual.*` (`grep '"model.visual' model.safetensors.index.json`, then check those shard files exist).
  Done: snapshot at `D:\garlic-build\hf` (HF revision `05b9e7c9b978…`, not under `models/`; `models/Qwen3.5-9B/` holds only the index). All 333 `model.visual.*` tensors are BF16 in `model.safetensors-00004-of-00004.safetensors` (SHA-256 `f95d920c…` matches the download metadata). 0.456B params.
- **Check:** `python -c` load of `model.visual.blocks.0.attn.qkv.weight` succeeds; shape printed.
  Passed: `(3456, 1152)` BF16, finite, abs mean 0.01152 (read with `pc/local_qwen35_9b.py::ShardStore`).

### M1 — PC reference (`pc/vision_ref.py`, NumPy, like `pc/qwen3_ref.py`)
- [ ] Preprocess (resize, normalize, patchify incl. temporal dup), patch embed, pos-embed interpolation, 27 blocks with 2D RoPE, merger.
- [ ] `get_rope_index` port: 3D positions for a text+image prompt.
- **Check A:** encoder output vs HF `transformers` `model.visual(...)` on 3 test images: max abs err < 1e-3 (fp32), cosine > 0.9999.
- **Check B:** 3D position ids match HF `get_rope_index` exactly.
- **Check C:** full HF model, greedy 32 tokens on "Describe this image." matches between HF and ref-encoder-embeds fed into HF LLM.

### M2 — Converter (`pc/convert_vision.py`)
- [ ] Write `qwen3.5-9b-vis.bin` + `vis.idx` (PMQ5-style index). Q4 (`pc/q4.py`) for qkv/proj/fc1/fc2/merger; fp16 for norms, biases, patch embed, pos embed. One contiguous record per block.
- **Check:** ref encoder running on the **dequantized Q4** weights: cosine vs fp32 output > 0.995 per token; HF greedy caption with Q4 embeds still sensible on 3 images (eyeball + save to `tests/vision/`).

### M3 — API parsing (no encoder yet)
- [ ] `chat/api_proto.c`: accept `image_url` parts, decode base64, keep image bytes on the request. Unsupported image → HTTP 400 with a clear message, not silent drop.
- [ ] Until the encoder exists: return 400 "vision not built" instead of ignoring the image.
- **Check:** `curl` with a data-URL image gets 400 (pre-encoder) / correct prompt token layout logged (post-encoder). Text-only requests unchanged (existing tests pass).

### M4 — Engine: injection + M-RoPE
- [ ] `engine_run_embeds()` (or mask + row buffer on `engine_run`) in `chat/engine.c` / `engine.h`.
- [ ] Per-token rope rows in `qk_rope_cache` (`shaders/attn.h`) and the prefill path (`shaders/prefill.h`).
- [ ] Speculative decoding (`engine_spec.inc`): MTP draft after an image must use the shifted positions.
- **Check A:** text-only output bit-identical to before (same seed, greedy) — no regression.
- **Check B:** feed M1 reference embeds (precomputed on PC, uploaded with `pc/upload_model.py`) → console caption matches HF greedy for first 16 tokens.

### M5 — Encoder on the GPU (`shaders/vision.cl`)
- [ ] Kernels: patch embed, LayerNorm, Q4 matmul (reuse), 2D RoPE, non-causal attention over ≤1024 patches, GELU-tanh MLP, 2×2 merge + merger MLP.
- [ ] Block-streaming loader: read block i+1 from disk while block i runs.
- **Check A:** per-block dump vs M1 ref (Q4 weights): cosine > 0.995 at every block.
- **Check B:** end-to-end caption matches M4 Check B output.
- **Check C:** timing logged: encoder ms, disk ms, prefill ms for 448×448. Target < 10 s total on base PS4.

### M6 — UI + package
- [ ] Image picker (USB / `/data`), thumbnail in chat, `--vision` build flag, `vis.bin` in `--full` package.
- [ ] Docs: README feature row, DARKGARLIC.md build steps, `openapi.json` schema for `image_url`.
- **Check:** clean install from package; text chat, voice mode and API all still work; image chat works after voice mode was used (memory lend/return cycle).

## Loops

- **Accuracy loop (M1, M2, M5):** run compare script → if a tolerance fails, bisect by layer (dump every block) → fix the first diverging op → rerun. Stop when all checks pass on all 3 test images.
- **Regression loop (every console build from M3 on):** text greedy golden (`tests/`) + API smoke `curl` + one voice turn. Any diff → stop and fix before new work.
- **Perf loop (M5):** measure → change one thing (tile size, prefetch, image cap) → re-measure. Keep a table in `tests/vision/perf.md`.
- **Upstream loop:** before each milestone merge, pull `leonardo-alegria/garlic-llm` and rerun the regression loop.

## Blockers / open questions

- Snapshot path: `D:\garlic-build\hf`. `default_snapshot()` in `pc/local_qwen35_9b.py` does not find it; pass `--snapshot`.
- Memory headroom on base PS4 for activations + 196 extra KV entries not measured; streaming design assumes it fits.
- HF `get_rope_index` behaviour for Qwen3.5 (text position after an image) must be confirmed in M1 Check B, not assumed.

## Next steps (exact)

1. Create `pc/vision_ref.py` modelled on `pc/qwen3_ref.py`; first target: patch embed + pos embed output vs HF (M1 Check A, layer 0).
2. Create `tests/vision/` with 3 small PNGs and an HF dump script for reference outputs.

## Key files

| File | Role |
|---|---|
| `chat/api_proto.c` (~389) | message content parser; image parts dropped here |
| `chat/engine.c`, `chat/engine.h` | `engine_run`, `engine_kv_lend`, `asr_lent` (memory lending pattern) |
| `chat/engine_spec.inc` | MTP speculative decoding |
| `shaders/attn.h` | `qk_rope_cache`, rope table layout |
| `shaders/qwen35.cl`, `shaders/prefill.h` | Qwen3.5 decoder, `ROPE_DIM 64` |
| `pc/convert_9b_q4s.py`, `pc/local_qwen35_9b.py` | 9B converters (text only) |
| `pc/q4.py`, `pc/qwen3_ref.py` | Q4 format, NumPy reference style |
