// DarkGarlic: Ollama's API on the same port as the OpenAI one (8080). An Ollama request is turned into an OpenAI
// chat.completions body before it is queued, so the model runs one path (api_run.inc); the OpenAI reply it writes is
// turned back into Ollama's JSON on the way out (one object, or NDJSON lines when streamed).
//   POST /api/chat, /api/generate; GET /api/tags, /api/version; POST /api/show
// Ollama clients: OLLAMA_HOST=http://<console>:8080
#ifndef CHAT_API_OLLAMA_H
#define CHAT_API_OLLAMA_H

#include <stddef.h>

#include "api_proto.h"

enum { OLLAMA_NONE = 0, OLLAMA_CHAT = 1, OLLAMA_GENERATE = 2 };

// An Ollama /api/chat (OLLAMA_CHAT) or /api/generate (OLLAMA_GENERATE) body as an OpenAI chat.completions body.
// Messages (tool calls and tool results included) and tools pass through as they are; options.temperature,
// options.num_predict (-1: 4096) and options.seed (or the same at the top level) become temperature, max_tokens and
// seed; stream defaults to true and asks for the usage chunk. 0, or -1 with a fixed message in *err.
int ollama_request(const char* body, size_t n, int wire, Sb* out, const char** err);

// The reply being turned into Ollama's: what the OpenAI chunks said so far.
typedef struct {
    int wire;               // OLLAMA_CHAT or OLLAMA_GENERATE
    char model[96];         // from the first chunk
    char created_at[32];    // RFC 3339, from the first chunk's "created"
    char reason[16];        // done_reason: "stop" or "length"
    int prompt_n, eval_n;   // from the usage chunk
    int done;               // the last line was written
} OllamaOut;

void ollama_out_init(OllamaOut* o, int wire);
// One OpenAI chat.completion.chunk (or an error object) into out as NDJSON lines (0 or more, each ending in '\n').
// 0, or -1 when json is not a chunk or memory ran out.
int ollama_event(OllamaOut* o, const char* json, Sb* out);
// The stream's last line (done: true, done_reason and the counts).
void ollama_end(OllamaOut* o, Sb* out);
// A whole chat.completion as Ollama's one object. 0, or -1.
int ollama_whole(OllamaOut* o, const char* json, size_t n, Sb* out);
// An error object: {"error":"..."}
void ollama_error(Sb* out, const char* message);
// An OpenAI error object ({"error":{"message":...}}) as Ollama's; 0, or -1 when it is not one.
int ollama_error_from(const char* json, size_t n, Sb* out);
void ollama_tags(Sb* out, const char* model);
void ollama_show(Sb* out, const char* model);
void ollama_version(Sb* out);
// RFC 3339 (UTC) of a Unix time, into buf (at least 21 bytes)
void ollama_time(long long t, char* buf, size_t cap);

#endif
