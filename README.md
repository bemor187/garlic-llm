<p align="center"><img src="docs/logo.svg" width="112" alt="DarkGarlic LLM logo: a fanged garlic in a Dracula cape"></p>

# DarkGarlic LLM

This tree is a fork of [leonardo-alegria/garlic-llm](https://github.com/leonardo-alegria/garlic-llm). The engine, the kernels and the package format are his. This branch restyles the app and points the 9B converters at [`huihui-ai/Huihui-Qwen3.5-9B-abliterated`](https://huggingface.co/huihui-ai/Huihui-Qwen3.5-9B-abliterated), which has the same architecture as `Qwen/Qwen3.5-9B`. How to build the weights and what does not ship in git is in [DARKGARLIC.md](DARKGARLIC.md).

**Language models of 9 and 27 billion parameters running on a PS4. Offline.**

DarkGarlic LLM is a homebrew app for the PlayStation 4. It runs an abliterated [Qwen3.5-9B](https://huggingface.co/huihui-ai/Huihui-Qwen3.5-9B-abliterated) on the console's own GPU, with no PC and no internet while it runs. It also listens, talks, and runs the Python it writes.

[Website](https://garlicllm.dev) · [Download](#install) · [Demo video](https://garlicllm.dev/#demo) · [Support the project](#support)

> 🙏 **DarkGarlic needs hardware to reach Stage 2** (bigger models across several PS4s): PS4 Pros, Dell PowerEdge servers, compute, or any amount through Cash App [$bemor187](https://cash.app/$bemor187) or PayPal [kultivatedkustoms@gmail.com](https://www.paypal.com/donate/?business=kultivatedkustoms%40gmail.com&currency_code=USD). [How to help](#help-darkgarlic-grow-).

> **Upstream 1.23 is merged into this code.** From 1.22: a second, larger model (Ternary Bonsai 2.5 27B, not abliterated), 65K tokens of context for the 9B, and a PS4 Pro mode switch in Settings. From 1.23: chained tool calls through the API read only each new step, `logprobs` and `cached_tokens` in the API, and *Quit DarkGarlic* and *Extra memory* in Settings for standard PS4s that freeze after the app closes. DarkGarlic packages built from it are not out yet; the download below is still DarkGarlic 1.20.

![DarkGarlic LLM: a fanged garlic in a cape on a black and red field](docs/chat.png)

## What it does

| Feature | Details |
|---|---|
| **Text chat** | Abliterated Qwen3.5-9B. The original weights, measured by Leonardo Alegría, do up to 41 tokens/s in chat and up to 49 tokens/s on code. 65K-token context since 1.22 (32K on a console without the [second block of memory](#how-it-works)). |
| **Bigger model** | New in upstream 1.22 (no DarkGarlic package yet): Ternary Bonsai 2.5 27B, not abliterated, with ternary weights, at up to 17 tokens/s and with a 32K-token context. When it thinks, it solves more math and code problems than the 9B. Since 1.23 it reads long prompts about a quarter faster on a standard PS4. It listens (dictation), but it does not talk or run Python. |
| **Voice conversation** | Speak and it answers aloud (Chatterbox) in English, Spanish, Portuguese, Russian, Italian, French and German. Version 1.21 adds Arabic and Japanese. The 9B only. |
| **Dictation** | Hold a button and talk instead of typing. It understands 25 European languages (Parakeet TDT 0.6B v3). Version 1.21 adds Arabic, Japanese, Korean, Chinese, Turkish and Vietnamese (Nemotron 3.5 ASR), when the console or Settings is set to one of them. |
| **Interface** | It follows the console's language: English, Spanish, Portuguese or Russian. Version 1.21 adds French, German, Arabic, Japanese, Simplified Chinese, Traditional Chinese and Korean, and lets you choose another one in Settings. |
| **Settings** | New in 1.21 (OPTIONS): the interface's language and the dictation's, 16 colour themes, the instructions the model reads first, how long it thinks, the API and its key, and the log as a QR code. In 1.22 also the model (in the package with both) and the PS4 Pro mode, and in 1.23 *Quit DarkGarlic* and, on a standard PS4, *Extra memory*. |
| **Web chat** | New in 1.21: open the console's address in your phone's browser and chat with DarkGarlic there. Settings shows a QR code that opens it. |
| **Python mode** | Ask for a program. It writes MicroPython and the console runs it. The 9B only. |
| **Think mode** | The model reasons before it answers. Off by default; a thought takes about half a minute. |

Everything runs on the console. Nothing is sent anywhere.

Speeds were measured on a base/Slim PS4. On a PS4 Pro, chat runs at up to 45 tokens/s. Version 1.21 runs in the Pro's native mode, which uses its full GPU, and reaches up to 60 tokens/s. In voice mode the chat model runs at about 22 tokens/s, because the voice model takes the memory that speculative decoding uses. On a PS4 Pro the 27B runs whole too, with its MTP head and a 32K context, at about 20 tokens/s.

## Requirements

- A PS4, PS4 Slim or PS4 Pro running [GoldHEN](https://github.com/GoldHEN/GoldHEN). It works on firmware 9.00, 9.04, 11.00, 11.52, 12.02, 12.50, 13.50, 13.52, 14.00 and 14.02.
- About 6 GB of free space for the 9B, 7 GB for the 27B or 12 GB for the package with both, or twice as much if you copy the package to the console's own disk before installing it.
- To use your voice: any ordinary microphone the console recognises.
- To type on a real keyboard: any USB keyboard. Press OPTIONS in the on-screen keyboard (✕) to open the console's keyboard.

Other firmware versions are not tested yet. If you try one, please [open an issue](https://github.com/leonardo-alegria/garlic-llm/issues) with the result.

## Install

1. Download [`DarkGarlic-LLM-1.20-full.pkg`](https://huggingface.co/bemor187/darkgarlic-llm-ps4/resolve/main/DarkGarlic-LLM-1.20-full.pkg) (5,662,638,080 bytes). SHA-256 `c387e47009a2a2aeb1a36bf1952ec044a44af7c55751e33e02e6c4000a67bdd3`. The page is [bemor187/darkgarlic-llm-ps4](https://huggingface.co/bemor187/darkgarlic-llm-ps4).
2. Copy the PKG to an exFAT USB drive and install it (*Settings → Debug Settings → Game → Package Installer*).
3. Open **DarkGarlic LLM** from the home screen. The model, dictation, and speech are inside the package. The empty screen says **Abliterated Qwen3.5-9B on your PS4's GPU.**

**Updating.** Download the new package and install it over the old one. The models are inside, so there is nothing else to copy. To go back to an earlier version, install its package again.

## Controls

**Chat**

| Button | Action |
|---|---|
| ✕ | Type a message |
| OPTIONS | [Settings](#settings) (1.19 and 1.20: the console's keyboard) |
| □ (hold) | Dictate a message; release to finish |
| ○ | Stop the answer |
| △ | New chat |
| ↑ ↓ or left stick | Scroll |
| L1 | Voice mode (the 9B) |
| R1 | Run the Python program in the last answer (the 9B) |
| R3 or touchpad | Think mode on / off |
| L3 | [API](#api) on / off |
| L2 / R2 | Temperature down / up |

After dictating, choose what to do with the text: ✕ send, △ edit, □ record again, ○ discard.

**Keyboard**

| Button | Action |
|---|---|
| ✕ | Type the selected key |
| □ | Delete (hold to repeat) |
| △ | Space |
| L1 | Shift |
| R1 | Emoji |
| L2 (hold) | Dictate and add the text |
| R2 | Send |
| ○ | Close |
| OPTIONS | The console's own keyboard (a USB keyboard; in 1.21 also Chinese, Japanese and Korean input); its text is added |

**Voice mode:** hold □ to talk (this also interrupts the answer), △ starts a new chat, ○ leaves voice mode.

The interface follows the console's language. In 1.21, Arabic and Persian text reads right to left, and the on-screen keyboard has a layout for each interface language except Chinese; for Chinese, press OPTIONS on the keyboard to use the console's own keyboard.

## Settings

> New in version 1.21.

Press **OPTIONS** on the chat screen. ✕ opens or changes, ○ goes back, OPTIONS closes Settings.

- **Model** (1.22, in the package with both models). The 9B or the 27B. The app restarts with the one you choose and opens it from then on.
- **App.** The interface's language and the dictation's, apart: each starts on *Automatic*, which follows the console (dictation follows the interface). A new dictation language takes effect the next time you open the app. The colour theme: the same 16 as Garlic Imagine's, or *Custom* with a colour of your own. On a PS4 Pro, *PS4 Pro mode* (1.22, on by default): on, the app uses the Pro's whole GPU; off, as much of it as a standard PS4 has. It takes effect the next time you open the app. On a standard PS4, *Extra memory* (1.23, on by default): on, the app asks the console for the [second block of memory](#how-it-works); off, it never takes it, so the 9B reads up to 32K tokens and the 27B runs reduced, and no way of closing the app can leave that memory out. It takes effect the next time you open the app too.
- **Conversation.** The instructions the model reads before each conversation: Garlic's, your own (edit them with the keyboard) or none. *Reset to Garlic's* brings them back. Changes apply from the next new conversation. How long think mode may reason: 512, 1024 or 4096 tokens; the API uses the same limit.
- **API and web chat.** Whether the API is on when Garlic opens (L3 turns it on and off at any time), its key, and a QR code that opens the web chat on a phone.
- **Report and log.** The log as a QR code: a phone photo of the TV is enough to send it. [`pc/read_report.py`](pc/read_report.py) turns the photo back into the log.
- **Controls.** What each button does.
- **Quit DarkGarlic** (1.23). Gives the second block of memory back to the console, then closes the app. On some firmwares a standard PS4 does not get that memory back when the app is closed with the PS button, and the next app, package install or shutdown freezes; *Quit DarkGarlic* avoids it.

The choices are kept in `/data/garlic_settings.txt` and your own instructions in `/data/garlic_prompt.txt`.

## How it works

A PS4 gives homebrew no compute API and no machine-learning library, so DarkGarlic LLM talks to the GPU directly.

- **Compute kernels.** The model's operations (matrix products over 4-bit weights, attention, normalisation) are OpenCL C kernels compiled by LLVM for the console's GCN architecture. They are in [`shaders/`](shaders/).
- **Hand-written command buffers.** The app dispatches those kernels by writing PM4 packets itself, the low-level commands a graphics driver would normally generate.
- **Speculative decoding.** Qwen3.5's own MTP head drafts up to two tokens ahead, and the full model verifies them in one pass.
- **Custom Q4 and Q3 weights.** The 9B is stored in two formats made for these kernels. Q4 holds 4-bit weights and is used for most matrices and the output head. Q3 holds 3-bit weights (about 3.5 bits each with their scales) and is used for the two largest matrices of each layer, the MLP's gate and up projections. Storing everything in Q4 would take about 384 MiB more, which the console does not have free. Since 1.22 these weights are tuned against the original model, which wins back about two thirds of what rounding them had cost on a knowledge test in 16 languages ([`CREDITS.md`](CREDITS.md#techniques) says how).
- **Ternary weights.** Each of the 27B's weights is −1, 0 or +1, times a scale shared by its group, as its authors trained it. The app keeps those values as they are and runs them with kernels written for them.
- **4-bit attention cache.** The attention cache is quantized to 4 bits too, which is how a 65K context fits.
- **A second block of memory** (1.22). The packages also ask the console for a second block of 512 MiB of memory the GPU can use. With it the 9B reads up to 65K tokens, and the 27B runs whole, with its MTP head and a 32K context. On a console that does not give it, the 9B reads up to 32K tokens and the 27B runs reduced: one of its 64 layers left out, a 16K context, no dictation and no MTP head.
- **All of the console's memory.** The app declares its memory to the system, which gives it the 128 MiB that apps built the way this one is otherwise lose.
- **GPU-visible memory.** The weights live in "Garlic" memory, the PS4's name for the memory the GPU reads directly. That is where the project's name comes from.
- **The rest is plain C.** The tokenizer, the user interface, the text renderer and the audio path run on the CPU. Python programs run on an embedded [MicroPython](https://micropython.org).

The app is built with the open-source [OpenOrbis](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) toolchain. The techniques, the measurements and the dead ends are written up in a 165-page guide, [*27 Billion Parameters on a PS4*](https://ko-fi.com/s/5d8050b149).

## API

DarkGarlic LLM can serve an OpenAI-compatible API on your network, so that your own programs and apps use the model on the console. It is off until you turn it on.

> The API came with the test version 1.20. Version 1.21 added tools, reasoning, `context_length`, the usage in streams, `/health`'s busy state and requests of up to 1 MiB, 1.22 the 27B, the 9B's 64K context and the switch between models, and 1.23 the state kept at each tool call, the reused prompt tokens in the usage (`cached_tokens`) and `logprobs` with `top_logprobs`.

**Turn it on.** On the chat screen, press **L3** (click the left stick). The top of the screen then shows where the API listens, for example `API · 192.168.1.5:8080`. L3 again turns it off. To have it on every time Garlic opens, turn on *Settings → API and web chat → Turn on when Garlic opens* (until 1.20, L3 itself was remembered).

**Web chat** (1.21). Open the same address in a browser on your network, for example `http://192.168.1.5:8080`, and a chat page opens. *Settings → API and web chat → Open on your phone* shows a QR code with that link (and the key, if there is one).

**Use it.** Point any OpenAI client at that address, with `http://192.168.1.5:8080/v1` as its base URL:

```bash
curl http://192.168.1.5:8080/v1/chat/completions \
  -H "Content-Type: application/json" \
  -d '{"messages":[{"role":"user","content":"Hello"}],"max_tokens":128}'
```

- `GET /v1/models`, `POST /v1/chat/completions` (`stream: true` for server-sent events), `GET /health`. `GET /` is the web chat and `GET /garlic/ui` its colours and language.
- The context window is 65536 tokens with the 9B and 32768 with the 27B (32768 and 16384 on a console without the second block of memory). `GET /v1/models` reports it as `context_length`, so clients can size what they send. The messages, the tools' definitions and the reply share it, and `usage.prompt_tokens` counts the tools too. Without `max_tokens` the reply may use the rest of the window, so a long answer or a long tool call is not cut short. A request that does not fit gets `400` with the code `context_length_exceeded` and the numbers. A long prompt takes a while to read: on a base PS4 the 9B reads 30K tokens in about 8 minutes and 60K in about 23.
- `GET /health` also says whether a request sent now would wait, for clients that can send it elsewhere: `{"status":"ok","busy":false,"waiting":0}`. `busy` is `true` while a request is being answered or the console itself uses the model (a chat reply, the keyboard, voice mode, dictation, a Python program); `waiting` counts the requests in line. It needs no API key.
- The OpenAPI 3.1 description is at `GET /openapi.json` (also in [`chat/assets/openapi.json`](chat/assets/openapi.json)). It needs no API key.
- Replies are generated the way the chat generates its own, speculative decoding included.
- One request runs at a time, and the chat screen is busy while it does: it says that a request is being answered, and ○ stops the reply (the client gets what was written so far, with `finish_reason: "length"`). Requests wait while the keyboard, voice mode or a Python program is open. Chat requests sent meanwhile wait their turn, up to 8 in all (more get `503` with the code `busy` and `Retry-After: 5`); `/v1/models` and `/health` answer at once.
- A client may stop a reply at any time, for example with a stop button, by closing the connection or by being killed (a reset connection): the console ends that reply and keeps running.
- A request is a conversation of its own, so the one on the console's screen is cleared.
- In the package with both models, `GET /v1/models` lists both, and `loaded` says which one is running. A request that names the other one (its name, or any name with `9b` or `27b` in it) gets `503` with the code `model_loading` and a `Retry-After`: the app restarts with that model and turns the API back on by itself, after about a minute for the 27B and a minute and a half for the 9B.
- A conversation is read once. Clients send the whole conversation with every message; the console keeps what it already read of the last one, so a new message only reads what is new. Using the chat, dictation, voice mode or a Python program on the console in between makes the next request read it all again. Since 1.23 the console also keeps the state at the last tool call's turn, so an agent that chains tool calls reads only each new step; for that it writes a file of 50 to 60 MiB in `/data` at each step, which the next start deletes.
- Reasoning follows the console's think mode (R3 or the touch pad). A request can choose for itself: end the last message with `/think` or `/no_think`, or send `"chat_template_kwargs": {"enable_thinking": true}` (or `false`). The reasoning comes back apart from the answer, as `reasoning_content`, so chat apps that show reasoning put it in their thinking box. It takes up to 1024 tokens, the same as on the console (*Settings → Conversation* sets 512, 1024 or 4096), and `max_tokens` counts the answer only.
- Tools (function calling) work as with OpenAI: send `tools`, and the model answers with `tool_calls` and `finish_reason: "tool_calls"`; send the results back as `role: "tool"` messages. `tool_choice` takes `auto`, `none`, `required` or one of the functions in `tools`, and `parallel_tool_calls: false` keeps one call per reply. A streamed reply sends its text as usual and each call whole at the end.
- Agent apps work as they do with other servers: the whole conversation with every request, many tools with their JSON schemas, `developer` messages (read as `system`), assistant turns of calls without content. A request may be up to 1 MiB, with up to 65536 JSON values.
- With `"stream_options": {"include_usage": true}` a stream ends with one more chunk before `data: [DONE]`: no choices, the usage of the whole reply.
- In a whole reply or that last usage chunk, `usage.prompt_tokens_details.cached_tokens` (1.23) counts prompt tokens reused from a saved prefix (zero when none were reused). They still count toward `usage.prompt_tokens`. When there are reasoning tokens, `usage.completion_tokens_details.reasoning_tokens` counts them separately; they still count toward `usage.completion_tokens`.
- A request the console cannot take says why: the body is not valid JSON, has no body, is not an object or has too many values (`400`, code `invalid_body`); it does not fit the context window (`400`, code `context_length_exceeded`); it is over 1 MiB (`413`). The console's log has each refusal too.
- Web pages can call the API from a browser: every answer allows any origin (CORS).
- `"logprobs": true` (1.23) gives each token of the answer with its log probability, and `top_logprobs` (up to 20) the most likely tokens at each place, in whole replies and in streams. The number is the model's own (temperature 1, its whole vocabulary, no sampling filter), so it does not change with `temperature` or `seed`, and the reply's tokens are the same with or without it. Reasoning and tool-call tokens are not listed. The 27B without the second block of memory has no exact number and answers `"logprobs": null` (in a stream, the chunks have none). A whole reply whose list would pass 4 MiB (about 3,200 tokens with `top_logprobs` 20) answers `"logprobs": null` too; a stream has no such limit.
- Only `n = 1` is supported; `logit_bias` and similar parameters are ignored.
- For an API key, turn on *Require a key* in *Settings → API and web chat*, which makes one and shows it (or put your own in `/data/garlic_api_key.txt`). Requests then need `Authorization: Bearer <key>`. Without a key, anyone on your network can use the API while it is on, and clients that insist on a key accept any text.
- The API passes your messages to the model as they are: it does not add Garlic's instructions.
- If the screen shows `API · :8080`, the app could not read the console's address: it is in *Settings → Network → View Connection Status*.
- The model id is `Abliterated Qwen3.5-9B`.
- To try a client without a console, [`tests/api_host/`](tests/api_host/) builds a server for Windows with this same API and a stand-in model that greets, calls tools and reads their results back. The first lines of its `server.c` say how to build and run it.

## Files on the console

These are optional. The app creates the last two itself.

| File | What it does |
|---|---|
| `/data/garlic_system.txt` | Replaces the built-in system prompt while *Settings → Conversation* uses DarkGarlic's instructions (the default). One plain-text file, up to about 1,500 bytes. Delete it to go back to the built-in prompt. A new chat picks it up. Instructions of your own typed in Settings (kept in `/data/garlic_prompt.txt`) take precedence over it. |
| `/data/garlic_temp.txt` | The last temperature from L2 / R2. The app writes it and reads it on the next start. |
| `/data/garlic_transcript.txt` | The chat on screen, rewritten when a reply finishes and when △ starts a new chat. `You` and `DarkGarlic` mark the turns. |
| `/data/garlic_api.txt` | `1` keeps the API on at the next start. |
| `/data/garlic_api_key.txt` | One line. Requests then need `Authorization: Bearer <that line>`. |
| `/data/garlic_think.txt` | A number from 64 to 4096: how many tokens a thought may use. |

## Use another model

> New in version 1.21. The 27B's, in 1.22.

DarkGarlic LLM can start another model instead of the built-in one: a fine-tune that keeps the built-in model's shapes and tokenizer, such as a coding model or another abliterated one. The 9B app (built-in: Abliterated Qwen3.5-9B) takes another Qwen3.5-9B, and the 27B app another Ternary Bonsai 2.5 27B. Other architectures and bigger models do not run.

**Convert a 9B.** On a PC with this repository, for a model on Hugging Face (`<model>` is the part of its name after the slash):

```bash
python pc/checkpoint.py <owner>/<model>
python -m modal run pc/modal_qwen35_9b.py::convert --src <owner>/<model>
modal volume get garlic-hf-cache out/<model>-mix.bin models/
modal volume get garlic-hf-cache out/<model>-mix.json models/
python pc/convert_9b_q4s.py --mix=models/<model>-mix.bin --out=models/<model>
```

- The first command checks the model against Qwen3.5-9B: its configuration and the name and shape of every tensor. A model that does not match stops there, with a list of what differs.
- The second runs on Modal, like the first conversion of the built-in model (see [Build from source](#build-from-source)).
- The last writes `models/<model>/`, the folder for the console.

**Convert a 27B.** The model must be a GGUF in the built-in model's ternary format (PTQ1_0), with the same tensors and shapes. On a PC with this repository:

```bash
python pc/variant_27b.py --gguf=<GGUF path or URL> --check
python pc/variant_27b.py --gguf=<GGUF path or URL> --base=<bonsai-2.5-27b-t1.bin> --out=models/<model>
```

- The first command reads only the GGUF's header and says whether the model fits.
- The second writes `models/<model>/`. It takes every weight from the GGUF and lays it out as the built-in file does. `--base` is the built-in weights file, as a path or a URL: about 90 MiB of it is read (the token order, the scale tables and the MTP head). A URL for `--gguf` is read in parts while it converts, so the GGUF never has to be on the disk. `--cache=DIR` keeps what was read.
- The new model uses the built-in MTP head. The head only drafts tokens and the model checks each one, so the answers are the new model's own. The further its weights are from the built-in ones, the fewer drafts it accepts and the slower chat runs.

**Copy it to the console.** Start GoldHEN's FTP server, set `PS4_IP` to the console's address and run:

```bash
python pc/upload_model.py --model models/<model>
```

It checks the folder and copies it to `/data/garlic/models/<model>/`. A folder copied by hand works the same. Its name has at most 32 bytes.

- A 9B's folder holds `qwen3.5-9b-q4s.bin`, and can also hold `model.idx`, `qwen3.5-9b-mtp.bin` and `mtp.idx`. It takes 4.32 GiB on the console, or 4.52 GiB with its own MTP head.
- A 27B's folder holds `bonsai-2.5-27b-t1.bin` and `model.idx`. It takes 5.64 GiB on the console.

**Choose it.** When the models folder holds a model, the app shows a list before it loads: the built-in model first, then the folders. ↑ ↓ choose and ✕ starts. The app remembers the choice and opens the list on it the next time. With no model in the folder, the app starts as before. The 9B app lists the 9B folders, and the 27B app the 27B folders.

- It works with the all-in-one package and with a plain build.
- The header and the API show the folder's name as the model's name.
- A 9B folder without its own `qwen3.5-9b-mtp.bin` uses the built-in MTP head. That head was trained on Qwen3.5-9B's own weights: the further a model's weights are from them, the fewer drafted tokens it accepts and the slower chat runs. `convert_9b_q4s.py` converts the model's own MTP head when its checkpoint has one.
- Before it loads a folder, the app checks its files against the built-in model. If they do not match (another conversion, or a file copied halfway), it names the file and starts the built-in model.

## Build from source

You only need this to change the app. The build scripts are written for Windows.

**Tools**

- Python 3 with `numpy` and `Pillow`.
- The [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) in `toolchain/OpenOrbis/PS4Toolchain/`.
- [Zig](https://ziglang.org) in `toolchain/zig/`. Its bundled clang compiles both the C code and the GCN kernels.
- The .NET runtime in `toolchain/dotnet/`, for OpenOrbis' package tool.

To keep the tools somewhere else, set the `GARLIC_TOOLCHAIN` environment variable to that folder.

**Build the app**

```bash
python build_chat.py
```

This writes the PKG to `build/chat/`. Add `--27b` for the 27B app, or `--dual` for the package with both models. Add `--upload` to also copy the package to the console over FTP. For `--upload`, set the `PS4_IP` environment variable to your console's address and start GoldHEN's FTP server.

A build from source is the same as the packages: [`chat/ext_mem_ps4.c`](chat/ext_mem_ps4.c) asks the console for the [second block of memory](#how-it-works), through the two functions described in [`chat/ext_mem.h`](chat/ext_mem.h).

The app's data files (fonts, tokenizer tables, compiled kernels) are already in `chat/assets*`, so a build does not need the scripts in `pc/`.

**Model files**

A plain build keeps the weights outside the package. The app looks for each of these files first inside its package (`/app0/models`) and then in `/data` on the console:

| File | Size | Contents |
|---|---|---|
| `qwen3.5-9b-q4s.bin` | 4.32 GiB | Qwen3.5-9B |
| `qwen3.5-9b-mtp.bin` | 0.20 GiB | The MTP head for speculative decoding |
| `parakeet-v3-q4i.bin` | 0.33 GiB | Speech to text in the European languages |
| `nemotron-3.5-asr-q4i.bin` | 0.33 GiB | Speech to text in Arabic, Japanese, Korean, Chinese, Turkish and Vietnamese |
| `chatterbox-t3.bin` | 0.29 GiB | Text to speech, first stage |
| `chatterbox-s3gen-mf.bin` | 0.09 GiB | Text to speech, second stage |
| `bonsai-2.5-27b-t1.bin` | 5.64 GiB | Ternary Bonsai 2.5 27B and its MTP head (the 27B app, which also uses the two speech-to-text files) |

The code can also build a smaller app with Qwen3.5-4B (`--4b`, weights in `qwen3.5-4b-q4i.bin`). It has no speculative decoding and is not released as a package.

Download them from [Hugging Face](https://huggingface.co/garlic-llm/garlic-llm-ps4). `python pc/upload_model.py <file>` copies a file to `/data` on the console. To build the all-in-one package instead, put the files in `models/` and add `--full` to the build command.

The scripts that made them from the original checkpoints are in `pc/`, and each one's header describes its inputs and the file format it writes. On a PC, `pc/local_qwen35_9b.py` writes the 9B mix file from a local safetensors checkout (it quantizes in row chunks). `pc/modal_qwen35_9b.py` is the same conversion on [Modal](https://modal.com), which asks for 64 GB of memory. Both are pointed at the abliterated checkpoint. `pc/convert_9b_q4s.py` then writes `qwen3.5-9b-q4s.bin` and, with `--mtp`, `qwen3.5-9b-mtp.bin`.

**Repository layout**

| Path | Contents |
|---|---|
| `chat/` | The app: engine, user interface, tokenizer, voice, Python runner |
| `chat/py/` | MicroPython and its port to the console |
| `shaders/` | The GPU kernels |
| `pc/` | Converters for the models, reference implementations in NumPy, and the scripts that build the app's data files |
| `build_chat.py` | Builds the PKG |

## Troubleshooting

- **"Couldn't start".** A model file is missing or incomplete. Install the package again. With a build from source, check the files in `/data` against the table above.
- **"This model can't be used"** (1.21). The chosen folder in `/data/garlic/models` does not match the built-in model, and the app started the built-in one. Convert the model again and copy it with `python pc/upload_model.py --model`, which checks the folder first.
- **The 27B shows a 16K context and does not take dictation** (1.22). The console did not give the [second block of memory](#how-it-works) when the app started, so the 27B runs reduced; the 9B reads up to 32K tokens in that case. Each start asks for the block again: close the app and open it again.
- **Error CE-34878-0 when you close the 27B** (1.22). It showed on a PS4 Pro with firmware 9.00, after the app had closed, and nothing was lost. Fixed in 1.23.
- **The console freezes after DarkGarlic closes** (1.22, a standard PS4 on some firmwares, such as 9.00, 13.50 and 14.02). The next app, a package install or a shutdown hangs. Close DarkGarlic with *Settings → Quit DarkGarlic* (1.23) instead of the PS button, or turn off *Settings → App settings → Extra memory*.
- **Dictation hears nothing.** Check that the console sees your microphone, and keep □ held while you speak.
- **Dictation writes the wrong language.** It follows the console's language. To dictate in Arabic, Japanese, Korean, Chinese, Turkish or Vietnamese, set the console to that language (*Settings → Language*) and open the app again.
- **Anything else.** The app writes a log to `/data/ps4ai_log.txt`. Attach it when you [open an issue](https://github.com/leonardo-alegria/garlic-llm/issues).

## Questions

**Does it need internet?** No. The model, the voices and the speech recognition run on the console.

**Which model should I choose?** The 9B is faster, talks and runs Python. The 27B is slower and reasons better, above all on math and code. The package with both lets you switch in Settings.

**Does it run on a PS4 Pro?** Yes. Version 1.19 runs at up to 45 tokens/s, as if the Pro were a base PS4. Version 1.21 runs in the Pro's native mode, which uses its full GPU, and reaches up to 60 tokens/s; in 1.22, *PS4 Pro mode* in Settings can leave half of the GPU unused, as on a standard PS4. The 27B runs on a Pro too, at about 20 tokens/s; on firmware 9.00, closing it showed an error until 1.23.

**And on a PS5?** No. DarkGarlic LLM is written for the PS4's GPU and system software.

**Can it harm my console?** It is an ordinary homebrew app and contains no exploit. It needs GoldHEN, which you install at your own risk.

**Is this the first AI on a PS4's GPU?** As far as I know, yes. I found no earlier public project that runs a language model on the PS4's GPU. If you know of one, please [open an issue](https://github.com/leonardo-alegria/garlic-llm/issues).

## Support

### Help DarkGarlic grow 🙏

I build DarkGarlic on my own, with spare time and old hardware. Stage 2 is planned and partly written: bigger models such as Qwen3.5-27B, run across several PS4s ([future plans](docs/FUTURE_PLANS.md)). It is stuck until I have the hardware to test it on. If DarkGarlic has been useful or fun for you, anything helps, and I am truly grateful.

**Hardware I am hoping for (used is perfect):**

- **PS4 Pros**, or any PS4 that runs GoldHEN. The cluster needs 2–3 consoles.
- **Dell PowerEdge servers**, or similar rack servers, for converting big models, testing and builds.
- **Compute:** GPU time or cloud credits. Converting the 27B takes far more RAM and GPU than I have.
- **A gigabit network switch** to connect the consoles.

**Money, any amount:**

- Cash App: [$bemor187](https://cash.app/$bemor187)
- PayPal: [kultivatedkustoms@gmail.com](https://www.paypal.com/donate/?business=kultivatedkustoms%40gmail.com&currency_code=USD)

To donate hardware or compute, [open an issue](https://github.com/bemor187/garlic-llm/issues/new) and we will work out the details. A ⭐, a share, or a test report from your console helps too. Thank you.

### Support the original Garlic LLM

DarkGarlic is a fork. The engine, the GPU kernels and the original app are Leonardo Alegría's work, and you can support him too:

- [PayPal](https://www.paypal.com/donate/?business=leonardoalegria2002%40gmail.com&currency_code=USD)
- [Ko-fi](https://ko-fi.com/leonardoalegria)
- Buy the guide, [*27 Billion Parameters on a PS4*](https://ko-fi.com/s/5d8050b149) (PDF, pay what you want from 19 USD)

Bug reports and test results from other consoles help just as much.

## Licence and credits

The app's code is licensed under the [GNU General Public License v3.0](LICENSE). The models and third-party components keep their own licences:

| Component | Author | Licence |
|---|---|---|
| Qwen3.5-9B and Qwen3.5-4B | Alibaba Qwen | Apache-2.0 |
| Ternary Bonsai 2.5 27B | Prism ML (built from Qwen3.8-27B, Alibaba Cloud) | Apache-2.0 |
| Chatterbox (text to speech) | Resemble AI | MIT |
| Voices for Russian, Arabic and Japanese | Mozilla Common Voice contributors | CC0-1.0 |
| Japanese kanji readings (pykakasi's dictionary, from KAKASI and UniDic) | Hiroshi Miura and contributors, the KAKASI authors | GPL-3.0-or-later |
| Parakeet TDT 0.6B v3 (speech to text) | NVIDIA | CC-BY-4.0 |
| Nemotron 3.5 ASR (speech to text) | NVIDIA | OpenMDW-1.1 |
| MicroPython | The MicroPython project | MIT |
| Twemoji | Twitter, Inc. and other contributors | CC-BY-4.0 |
| Fonts: Selawik, Noto (including Noto Sans Arabic, SC, TC, JP and KR), Arimo, Inconsolata, Cascadia Mono | Their authors | SIL OFL 1.1 |
| DejaVu Sans | Its authors | Bitstream Vera licence and public domain |

The complete notices are in [`CREDITS.md`](CREDITS.md) and ship inside the app.

DarkGarlic LLM is built with the [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) and runs on consoles with [GoldHEN](https://github.com/GoldHEN/GoldHEN). Both are third-party projects by their own authors, and DarkGarlic LLM would not exist without them.

## Contact

The Garlic LLM engine and app are built by [Leonardo Alegría](https://www.linkedin.com/in/leonardoalegria/) (questions about Garlic LLM: [leo@garlicllm.dev](mailto:leo@garlicllm.dev), [upstream issues](https://github.com/leonardo-alegria/garlic-llm/issues)). The DarkGarlic fork is maintained by bemor187: DarkGarlic bugs, test results and hardware offers go to [this fork's issues](https://github.com/bemor187/garlic-llm/issues).

---

Not affiliated with or endorsed by Sony Interactive Entertainment. PlayStation and PS4 are trademarks of their owners.
