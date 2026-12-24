# DarkGarlic changes

Fork of [leonardo-alegria/garlic-llm](https://github.com/leonardo-alegria/garlic-llm). The engine is his.

## 1.21

- A file at `/data/garlic_system.txt` replaces the built-in system prompt. Delete the file to use the built-in one again. A new chat reads it.
- L2 / R2 temperature is written to `/data/garlic_temp.txt` and restored on the next start.
- The on-screen chat is written to `/data/garlic_transcript.txt` when a reply finishes, and when △ starts a new chat (only if there is something on screen).

## 1.20 voice package

- The all-in-one package includes Parakeet dictation and Chatterbox speech, taken from the upstream 1.20 package. The index files match.

## 1.20

- The chat model is Huihui's abliterated Qwen3.5-9B. The empty screen says "Abliterated Qwen3.5-9B on your PS4's GPU." The API model id is the same.
- Red, black, and white interface. The mark is a white garlic in a black cape with a red lining and two fangs.
- Home-screen title: DarkGarlic LLM. Title id stays `PSAI00001`.
- Public package: https://huggingface.co/bemor187/darkgarlic-llm-ps4
