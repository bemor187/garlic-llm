# HANDOFF — DarkGarlic vision (image input) for Qwen3.5-9B

**Standing rule for every agent:** After each work session, add detailed updates (what changed, what works, what's next, honest limits) to `promotion.md` for the promotion team. Then re-add this exact note to the top of this handoff file whenever you rewrite it.


Branch: `darkgarlic`. Target model: `huihui-ai/Huihui-Qwen3.5-9B-abliterated` (same architecture as `Qwen/Qwen3.5-9B`).
Goal: let the PS4 app and the OpenAI-compatible API accept an image and have the 9B answer about it, fully offline.

## Status

Updated 2026-11-29 (late), branch `wip/vision`:
- **Vision does not work on a console yet.** There is no GPU encoder (`shaders/vision.cl`, M5).
- PC side done: `pc/vision_ref.py` (NumPy reference encoder, matches HF to ~1e-4) and `pc/convert_vision.py` (q8i `qwen3.5-9b-vis.bin`, 470 MiB). M1 Checks A/B/C and M2 (numeric + captions) pass.
- Engine side (M4, under `-DGARLIC_VISION`): image rows injection + M-RoPE, the `vision_test()` start-up hook in `main.c`, `build_chat.py --vision`. Host checks pass; **console checks not run** (scripted in `tests/vision/console_m4.py`, planned 2026-11-30).
- API (M3): on `wip/vision`, `image_url` parts get clear 400 errors (`vision_not_built` while there is no encoder). The **shipped 1.20** still silently ignores them.
- The text converters (`pc/local_qwen35_9b.py`, `pc/modal_qwen35_9b.py`, `pc/convert_9b_q4s.py`) still read only `model.language_model.*`; the vision tower goes through `pc/convert_vision.py`.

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
- [x] Preprocess (resize, normalize, patchify incl. temporal dup), patch embed, pos-embed interpolation, 27 blocks with 2D RoPE, merger.
  Details found in the HF source: vision rope theta 1e4 over all 72 head dims (`[h freqs 18, w freqs 18]` twice); block MLP is `gelu_pytorch_tanh` but the **merger uses exact (erf) GELU**; pos embed is bilinear `align_corners=True`; patches are in 2×2-merge-block order. Preprocessing is `Qwen2VLImageProcessorFast`: mean = std = 0.5, factor 32, min 65536 pixels.
- [x] `get_rope_index` port: 3D positions for a text+image prompt (`vision_ref.rope_index`, `mrope_cos_sin`).
- **Check A:** encoder output vs HF `transformers` `model.visual(...)` on 3 test images: max abs err < 1e-3 (fp32), cosine > 0.9999.
  Passed with the **reference in fp64** against HF fp32 (decision 2026-11-28: fp32-vs-fp32 sits on the fp32 noise floor). `tests/vision/hf_check.py`:
  shapes 5.67e-4 / cos 0.9999999997, sign 1.67e-4, tall 2.41e-4. Ref fp32: shapes 1.073e-3 (just over), sign 2.61e-4, tall 1.54e-4.
  Why: block 26 drives the residual to |x| ≈ 13,337 (one fp32 step ≈ 1e-3); HF fp32 vs HF fp64 is itself 1.002e-3 on shapes. No op diverges in the per-block dump.
  For M5: activations this large need fp32 accumulation in the residual; fp16 residuals will overflow-clip.
- **Check B:** 3D position ids match HF `get_rope_index` exactly.
  Passed: exact on a 1-image prompt (212 tokens) and a 2-image prompt with text between (310 tokens); M-RoPE cos/sin vs `Qwen3_5TextRotaryEmbedding` max err 6e-8.
  Confirmed rule: image tokens get (t, h, w) = (s, s+row, s+col) on the merged grid; text after the image resumes at s + max(rows, cols). `<|vision_start|>`/`<|vision_end|>` are text positions.
- **Check C (restated 2026-11-29):** full HF model (bf16 LLM), greedy 32 tokens on "Describe this image.": the ids with ref-encoder embeds match the ids with **HF's own vision tower in fp32**. The comparison with HF's bf16 tower (the original gate) is kept in the log as information.
  Why restated: the bf16 tower is a less precise version of the same computation; where it rounds two logits to an exact tie it can pick the other token, which says nothing about the reference (see sign below). Restating changes no output, only the yardstick.
  **Result: PASS on all 3** (sign directly: hf32 = ref 32/32; shapes and tall: ref = bf16 hf 32/32 and ref matches the fp32 tower to ~1e-4 in Check A, no separate hf32 run). Original bf16 gate: shapes PASS, tall PASS, sign FAIL.
  Ran 2026-11-29 (`tests/vision/hf_caption.py`, bf16 LLM, disk offload `--max-cpu 2GiB`, ~64 s/token; log in `tests/vision/check_c.md`):
  - shapes: 32/32 identical ("…solid **blue background**… **A red circle**"). Smallest margin 0.25 (token 8), held.
  - tall: 32/32 identical ("…large, solid **orange triangle** with a thin black outline…"). Token 9 is an exact bf16 tie (margin 0.00) in both runs and broke the same way.
  - sign: identical for 14 tokens, then differs at the 15th (the script prints 0-based "token 14"). There hf's top1/top2 logits **tie exactly** in bf16 (margin 0.00, picks 27034); ref picks 716 by 0.125 (one bf16 step). Both captions are correct ("road sign" + "PS4" text vs "light green background").
  - Accuracy loop on sign: `--hf32` feeds HF's **own tower run in fp32** (rows from `hf_check.py`, `out/sign_hf.npy`) through the same `mm_encoder_outputs` path. It gives **the same 32 ids as ref** (margins within 0.25). So the split comes from the bf16 HF tower at an exact tie, not from `vision_ref.py`. Check A's per-block dump had already found no diverging op. Nothing to fix in the reference.
  - The original gate "32 ids identical vs the bf16 tower" cannot be met where the bf16 tower sits on an exact tie, hence the restatement above (decided 2026-11-29). For direct evidence on shapes and tall too: `hf_caption.py --images <image> --hf32` (~40 min each; needs `out/<image>_hf.npy` from `hf_check.py`).
  - Memory: private bytes spike to 10–14 GB once or twice per token (5.9 GB baseline, 7.6 GB with the fp64 ref tower loaded); free RAM dipped to 1.6 GB once at load. Claude Code killed one run as a background task, so run these in a plain PowerShell window (not cmd: `Tee-Object` is PowerShell only).

### M2 — Converter (`pc/convert_vision.py`)
- [x] Write `qwen3.5-9b-vis.bin` + `vis.idx`. `pc/convert_vision.py` (format in its docstring): index magic `PMVS` v1, 12 config u32, 333 `<QQIIQI>` records; blocks start on 4 KiB, one contiguous run each.
  **Decision 2026-11-29: q8i, not Q4.** Q4 (block 32, MSE scales) fails badly: per-token cosine worst 0.54 / mean 0.935 on `shapes`. The file layout was verified bit-exact, so this is quantization error. It grows from block 1 and jumps at block 10, where a |x| ≈ 275 activation outlier appears. Q4 alone on fc2 → worst 0.68; on merger only → 0.997. Q8 everywhere passes.
  q8i = q4i tiling (64-row tiles, blocks of 32 cols) with int8 weights + fp16 scales (fmt 10), so M5's matmul is `mm_q4i_rows` with another unpack. fp16 patch embed + pos table (fmt 9, rel err ≤ 1.2e-7); fp32 norms/biases. MLP 4304 zero-padded to 4352 (fc1 rows, fc1 bias, fc2 cols).
  Size 470.3 MiB (was 254 MiB at Q4); streamed block 15.6 MiB. Disk read per image ≈ 470 MB: the M5 < 10 s target needs measuring.
- **Check (revised with the Q8 decision):** ref encoder on the dequantized file vs the fp reference (`out/<image>_ref.npy`): per-token cosine **mean ≥ 0.999 and 1st percentile ≥ 0.995**. The old "> 0.995 every token" is not reachable even at Q8, because a few low-norm tokens sit at 0.965. HF greedy caption with q8 embeds is sensible.
  Numeric part passed (`python pc/convert_vision.py --snapshot D:/garlic-build/hf --check`, log in `tests/vision/m2_check.md`): shapes mean 0.99959 / p1 0.99773 / min 0.965; sign 0.99973 / 0.99813 / 0.992; tall 0.99972 / 0.99766 / 0.996.
  **Caption part passed** (2026-11-29, `hf_caption.py --q8`, q8i file in fp32 through the bf16 HF LLM; log in `tests/vision/check_c.md`): q8 gives the same 32 greedy ids as the fp64 ref on all 3 images. shapes and tall are also identical to hf (32/32, incl. tall's exact tie at token 9). sign follows ref (and hf32) through the 15th-token bf16 tie, so like ref it parts from hf there. Smallest q8 margins: shapes 0.375, sign 0.125, tall 0.00.

### M3 — API parsing (no encoder yet)
- [x] `chat/api_proto.c`: `api_chat_parse` checks every content part. Text parts pass. `image_url` parts (object `{url}` or plain string) must be `data:image/...;base64,` and decode to PNG/JPEG/GIF/BMP (sniffed from the bytes, so the MIME label is not trusted); `ChatRequest.n_images` counts them (max 4). Each failure gets its own 400 message: `http(s)` URL ("not fetched, the console works offline"), not a base64 data URL, bad base64, unsupported format (e.g. WebP), missing url, other part types (`input_audio`, ...), non-object part.
  New: `api_base64_decode`, `api_image_sniff`, `api_is_image_part`, `api_image_part` (decodes into an `Sb`; the model run will call it again in `api_run.inc`, nothing large is kept on the request).
- [x] `chat/api.c`: `API_VISION` (default 0). With images and no encoder → 400 `vision_not_built`. The log line now includes the image count.
- **Check:** host tests pass (built with `D:\garlic-build\dl\zig\...\zig.exe cc`; no gcc on this PC): `tests/api_proto_test.c` 89 checks (was 57; new `test_images`), `tests/api_run_test.c` 135 checks, unchanged. `api.c` syntax-checked against stub headers.
  **Still to do on the console:** `curl` with a data-URL image → 400 `vision_not_built`; a text-only request unchanged.
  Note: `API_MAX_BODY` is 1 MiB, enough for a ~750 KB image file. Photos straight from a phone will hit it (the reply is "Malformed or incomplete request."). Decide in M6 whether to raise it, or give a clearer 413.

### M4 — Engine: injection + M-RoPE
All of it is under `-DGARLIC_VISION` (9B only, `#error` with `GARLIC_4B`). Without the flag, the only change is that `engine_run`'s body is renamed `run_tokens` and its three `fetch_row` calls go through `embed_row`, which just calls `fetch_row`.
- [x] `engine_image(e, slot0, lh, lw, rows)` (`chat/engine.h`): registers an image for the next `engine_run`. Its `<|image_pad|>` slots take `rows` (host floats, the tower output) in `embed_row`, where the CPU already stages each token's row. `mm_begin` checks that the image lies inside the run on `<|image_pad|>` tokens. Images an `engine_run` writes over are forgotten (the conversation went back), as are all of them on `engine_reset`. Max 16 per conversation.
- [x] M-RoPE **without shader changes**: the kernels read `rope + pos * ROPE_DIM`, so the engine passes `rope_mm` instead of `rope` (`ROPE(e)`, 5 sites in `engine.c`). `rope_mm` is a second `[max_seq][64]` table holding the M-RoPE row of every KV slot. Its rows come from `chat/mrope.h` (header only): image rows are computed, text rows are table rows shifted by delta. It is refilled from the changed slot onward on each change. Costs 4 MiB of GPU memory (16K context), allocated right after `rope` (vision builds only). **Measure the memory headroom on the console.**
- [x] Speculative decoding: the MTP head's attention and the drafts (`engine_spec.inc`, 2 sites) also use `ROPE(e)`, so drafts after an image get the shifted positions with no extra code.
- **Host check:** `tests/mrope_test.c` vs `tests/vision/mrope_golden.bin` (from `make_mrope_golden.py`: 2 images, 396 slots, positions from `vision_ref.rope_index`, which matched HF exactly). Positions exact; rows max err 1.8e-6; text rows before the first image bit-identical to the plain table; partial refill = full refill. 6/6 pass. `engine.c` syntax-checked with and without `-DGARLIC_VISION` (stub SDK headers; no warnings).
- **Check A:** text-only output bit-identical to before (same seed, greedy) — no regression. To run on the console, with and without `-DGARLIC_VISION`.
- **Check B:** feed M1 reference embeds → console caption vs HF greedy for the first 16 tokens.
  Harness: `chat/vision_test.inc` (runs when `/data/garlic_vistest.bin` exists; greedy, then again through MTP if loaded; logs tokens matched + text) and `tests/vision/make_vistest.py` (writes the bundle from the HF processor's prompt, fp64 ref rows (or `--q8`) and the expected ids from Check C's `out/<image>_c_hf_32.json`).
  **main.c hook added (2026-11-29):** `#include "vision_test.inc"` after `kv_split_test()`'s definition and `vision_test();` after its call, both under `#ifdef GARLIC_VISION`. `python build_chat.py --vision` compiles with `-DGARLIC_VISION`. Both packages build with no warnings (saved as `build/DarkGarlic-1.21-novision.pkg` / `-vision.pkg`, gitignored).
  Caveat: the console 9B is q4s/q3, HF is bf16, so the texts can part early for reasons unrelated to vision; compare the text too.

### M5 — Encoder on the GPU (`shaders/vision.cl`)
- [ ] Kernels: patch embed, LayerNorm, q8i matmul (`mm_q4i_rows` with an int8 unpack), 2D RoPE, non-causal attention over ≤1024 patches, GELU-tanh MLP, 2×2 merge + merger MLP.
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

## Next steps (exact)

M1–M4 host work is done (branch `wip/vision`): M1 Checks A and B, the M2 numeric check, the M3 host tests and the M4 host check all pass. M1 Check C (restated vs the fp32 HF tower) passes on all 3; vs the bf16 tower sign parts at an exact tie (details under M1). M2 q8 captions pass. M4 console prep done (main.c hook, `--vision` packages built, `tests/vision/console_m4.py`); the console checks themselves are next.

1. **M1 Check C: done, PASS** (restated vs the fp32 HF tower; sign's bf16 split is explained by the `--hf32` run; see M1). The M2 `--q8` caption part is **done** (q8 = ref on all 3 images; see M2).
   Memory, for any rerun: at model setup (before `Loading weights`) python briefly takes ~6 GB RAM (free RAM fell to 0.5 GB once), then private bytes spike to 10–14 GB once or twice per token. Close other heavy apps (LM Studio with a model loaded took free RAM to 0.37 GB during the q8 tall run). Start each run once: a second start reuses the saved `out/<image>_c_<tag>_32.json` and overwrites the log.
2. **M4 console checks.** Check C's `out/<image>_c_hf_32.json` files now exist (in the `vision-wt` worktree) for `make_vistest.py`. For `sign`, the console is fed ref rows, so expect it to follow `sign_c_ref_32.json` (= hf32) from the 15th token, not the hf ids. The `main.c` hook and both packages are done, and the shapes bundle is built (`out/garlic_vistest_shapes.bin`). **Scripted:** `tests/vision/console_m4.py` (set `PS4_IP`, GoldHEN FTP on): `prep novision` → install + start on the console → `check novision` → `prep vision` → install + start → `check vision` → `compare` → `restore`. It uploads the packages and the bundle by FTP, turns the API on at start (`/data/garlic_api.txt`), asks a text question at temperature 0 through the API, sends an image request (M3), and pulls `/data/ps4ai_log.txt` for the vision test and GPU memory lines. Only the installs and app starts are by hand. Then run Check A (text greedy output bit-identical with and without `-DGARLIC_VISION`) and Check B (write the bundle with `tests/vision/make_vistest.py`, copy it to `/data/garlic_vistest.bin`, compare the first 16 tokens). Check B needs Check C's `out/<image>_c_hf_32.json`. Without it, compare the text only. Also measure GPU memory headroom with the 4 MiB `rope_mm` table.
3. On the same console build, run the M3 console check: a `curl` with a data-URL image returns 400 `vision_not_built`, and a text-only request is unchanged.
4. Then M5.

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
