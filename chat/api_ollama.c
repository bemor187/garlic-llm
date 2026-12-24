// DarkGarlic: Ollama's API on top of the OpenAI one (api_ollama.h).
#include "api_ollama.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---- the request ----------------------------------------------------------------------------------------------------

static void emit_msg(Sb* out, int* first, const char* role, const char* content, size_t n) {
    if (!*first) sb_str(out, ",");
    *first = 0;
    sb_str(out, "{\"role\":");
    sb_json_str(out, role, strlen(role));
    sb_str(out, ",\"content\":");
    sb_json_str(out, content ? content : "", content ? n : 0);
    sb_str(out, "}");
}

// 1 if obj has key as a number (in *v), 0 if it is missing or null, -1 if it is something else
static int num_of(const JNode* pool, int obj, const char* key, double* v) {
    int n = json_get(pool, obj, key);
    if (n < 0 || pool[n].type == J_NULL) return 0;
    if (pool[n].type != J_NUM) return -1;
    *v = pool[n].num;
    return 1;
}

static JNode* parse(const char* s, size_t n, int* root) {
    int max = (int)(n / 2 + 64);
    if (max > API_MAX_NODES * 8) max = API_MAX_NODES * 8;
    JNode* pool = malloc(sizeof(JNode) * (size_t)max);
    if (!pool) return NULL;
    *root = json_parse(s, n, pool, max);
    if (*root < 0) {
        free(pool);
        return NULL;
    }
    return pool;
}

int ollama_request(const char* body, size_t n, int wire, Sb* out, const char** err) {
    int root;
    JNode* pool = parse(body, n, &root);
    if (!pool || pool[root].type != J_OBJ) {
        free(pool);
        *err = "The body must be a JSON object.";
        return -1;
    }
    int opt = json_get(pool, root, "options");
    if (opt >= 0 && pool[opt].type != J_OBJ && pool[opt].type != J_NULL) {
        free(pool);
        *err = "'options' must be an object.";
        return -1;
    }
    if (opt >= 0 && pool[opt].type != J_OBJ) opt = -1;
    int stream = 1, st = json_get(pool, root, "stream");
    if (st >= 0 && pool[st].type != J_NULL) {
        if (pool[st].type != J_BOOL) {
            free(pool);
            *err = "'stream' must be true or false.";
            return -1;
        }
        stream = pool[st].b;
    }
    // temperature, num_predict and seed: in options (Ollama's place) or at the top level; options win
    int has[3] = {0, 0, 0};
    double val[3] = {0, 0, 0};
    static const char* keys[3] = {"temperature", "num_predict", "seed"};
    for (int pass = 0; pass < 2; pass++) {
        int obj = pass == 0 ? root : opt;
        for (int k = 0; obj >= 0 && k < 3; k++) {
            double v = 0;
            int r = num_of(pool, obj, keys[k], &v);
            if (r < 0) {
                free(pool);
                *err = "'temperature', 'num_predict' and 'seed' must be numbers.";
                return -1;
            }
            if (r) val[k] = v, has[k] = 1;
        }
    }
    if (has[0] && (val[0] < 0 || val[0] > 2)) {
        free(pool);
        *err = "'temperature' must be a number from 0 to 2.";
        return -1;
    }
    if (has[2] && val[2] < 0) {
        free(pool);
        *err = "'seed' must be a non-negative number.";
        return -1;
    }
    sb_str(out, "{\"messages\":[");
    int first = 1, nmsg = 0;
    if (wire == OLLAMA_GENERATE) {
        int sys = json_get(pool, root, "system"), pr = json_get(pool, root, "prompt");
        if (sys >= 0 && pool[sys].type != J_NULL && pool[sys].type != J_STR) {
            free(pool);
            *err = "'system' must be a string.";
            return -1;
        }
        if (pr < 0 || pool[pr].type != J_STR) {
            free(pool);
            *err = "'prompt' must be a string.";
            return -1;
        }
        Sb s;
        sb_init(&s);
        if (sys >= 0 && pool[sys].type == J_STR) {
            json_str_sb(pool, sys, &s);
            emit_msg(out, &first, "system", s.p, s.n);
            nmsg++;
            s.n = 0;
        }
        json_str_sb(pool, pr, &s);
        emit_msg(out, &first, "user", s.p, s.n);
        nmsg++;
        if (s.oom) out->oom = 1;
        sb_free(&s);
    } else {
        int m = json_get(pool, root, "messages");
        if (m < 0 || pool[m].type != J_ARR || pool[m].count < 1) {
            free(pool);
            *err = "'messages' must be a non-empty array.";
            return -1;
        }
        for (int c = pool[m].first; c >= 0; c = pool[c].next) {   // (as they are: the chat parser reads them)
            if (pool[c].type != J_OBJ) {
                free(pool);
                *err = "Each message must be an object with 'role' and 'content'.";
                return -1;
            }
            if (!first) sb_str(out, ",");
            first = 0;
            json_write(pool, c, out);
            nmsg++;
        }
        int tl = json_get(pool, root, "tools");
        if (tl >= 0 && pool[tl].type != J_NULL && pool[tl].type != J_ARR) {
            free(pool);
            *err = "'tools' must be an array.";
            return -1;
        }
        sb_str(out, "]");
        if (tl >= 0 && pool[tl].type == J_ARR && pool[tl].count > 0) {
            sb_str(out, ",\"tools\":");
            json_write(pool, tl, out);
        }
    }
    if (wire == OLLAMA_GENERATE) sb_str(out, "]");
    free(pool);
    if (!nmsg) {
        *err = "The request has no messages.";
        return -1;
    }
    char b[96];
    if (has[0]) {
        snprintf(b, sizeof(b), ",\"temperature\":%.6g", val[0]);
        sb_str(out, b);
    }
    // num_predict: -1 (Ollama: no limit) is 4096 here; under 1, the default; at most 16384
    int max_tokens = !has[1] ? 0 : val[1] < 0 ? 4096 : val[1] < 1 ? 0 : val[1] > 16384 ? 16384 : (int)val[1];
    if (max_tokens) {
        snprintf(b, sizeof(b), ",\"max_tokens\":%d", max_tokens);
        sb_str(out, b);
    }
    if (has[2]) {
        snprintf(b, sizeof(b), ",\"seed\":%u", val[2] > 4294967295.0 ? 4294967295u : (unsigned)val[2]);
        sb_str(out, b);
    }
    sb_str(out, stream ? ",\"stream\":true,\"stream_options\":{\"include_usage\":true}}" : ",\"stream\":false}");
    if (out->oom) {
        *err = "Out of memory.";
        return -1;
    }
    return 0;
}

// ---- the reply ------------------------------------------------------------------------------------------------------

void ollama_time(long long t, char* buf, size_t cap) {
    long long days = t >= 0 ? t / 86400 : (t - 86399) / 86400, secs = t - days * 86400;
    // civil from days (Howard Hinnant's algorithm)
    long long z = days + 719468, era = (z >= 0 ? z : z - 146096) / 146097;
    long long doe = z - era * 146097, yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    long long y = yoe + era * 400, doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
    long long d = doy - (153 * mp + 2) / 5 + 1, mo = mp < 10 ? mp + 3 : mp - 9;
    if (mo <= 2) y++;
    snprintf(buf, cap, "%04lld-%02lld-%02lldT%02lld:%02lld:%02lldZ", y, mo, d, secs / 3600, secs / 60 % 60, secs % 60);
}

void ollama_out_init(OllamaOut* o, int wire) {
    memset(o, 0, sizeof(*o));
    o->wire = wire;
    snprintf(o->model, sizeof(o->model), "darkgarlic");
    ollama_time(0, o->created_at, sizeof(o->created_at));
    snprintf(o->reason, sizeof(o->reason), "stop");
}

static void str_into(const JNode* pool, int node, char* dst, size_t cap) {
    if (node < 0 || pool[node].type != J_STR || !cap) return;
    Sb s;
    sb_init(&s);
    json_str_sb(pool, node, &s);
    size_t k = s.p ? (s.n < cap - 1 ? s.n : cap - 1) : 0;
    if (k) memcpy(dst, s.p, k);
    dst[k] = 0;
    sb_free(&s);
}

// model and created_at from a chunk or a completion
static void head_from(OllamaOut* o, const JNode* pool, int root) {
    str_into(pool, json_get(pool, root, "model"), o->model, sizeof(o->model));
    int c = json_get(pool, root, "created");
    if (c >= 0 && pool[c].type == J_NUM) ollama_time((long long)pool[c].num, o->created_at, sizeof(o->created_at));
}

static void reason_from(OllamaOut* o, const JNode* pool, int fin) {
    if (fin < 0 || pool[fin].type != J_STR) return;
    char f[16] = "";
    str_into(pool, fin, f, sizeof(f));
    snprintf(o->reason, sizeof(o->reason), "%s", !strcmp(f, "length") ? "length" : "stop");   // (tool_calls: stop)
}

static void usage_from(OllamaOut* o, const JNode* pool, int root) {
    int u = json_get(pool, root, "usage");
    if (u < 0 || pool[u].type != J_OBJ) return;
    int p = json_get(pool, u, "prompt_tokens"), c = json_get(pool, u, "completion_tokens");
    if (p >= 0 && pool[p].type == J_NUM) o->prompt_n = (int)pool[p].num;
    if (c >= 0 && pool[c].type == J_NUM) o->eval_n = (int)pool[c].num;
}

static void line_head(const OllamaOut* o, Sb* out) {
    sb_str(out, "{\"model\":");
    sb_json_str(out, o->model, strlen(o->model));
    sb_str(out, ",\"created_at\":");
    sb_json_str(out, o->created_at, strlen(o->created_at));
}

// Ollama's tool_calls: [{"function":{"name":..,"arguments":{..}}}] (arguments an object, as Ollama sends them)
static void tool_calls_out(const JNode* pool, int calls, Sb* out) {
    sb_str(out, ",\"tool_calls\":[");
    int k = 0;
    for (int c = pool[calls].first; c >= 0; c = pool[c].next) {
        int fn = pool[c].type == J_OBJ ? json_get(pool, c, "function") : -1;
        if (fn < 0 || pool[fn].type != J_OBJ) continue;
        if (k++) sb_str(out, ",");
        sb_str(out, "{\"function\":{\"name\":");
        int nm = json_get(pool, fn, "name");
        if (nm >= 0 && pool[nm].type == J_STR) json_write(pool, nm, out);
        else sb_str(out, "\"\"");
        sb_str(out, ",\"arguments\":");
        int a = json_get(pool, fn, "arguments");
        int done = 0;
        if (a >= 0 && pool[a].type == J_STR) {   // (OpenAI's: a JSON object in a string)
            Sb s;
            sb_init(&s);
            json_str_sb(pool, a, &s);
            int r2;
            JNode* p2 = s.p ? parse(s.p, s.n, &r2) : NULL;
            if (p2 && p2[r2].type == J_OBJ) json_write(p2, r2, out), done = 1;
            free(p2);
            sb_free(&s);
        } else if (a >= 0 && pool[a].type == J_OBJ) {
            json_write(pool, a, out);
            done = 1;
        }
        if (!done) sb_str(out, "{}");
        sb_str(out, "}}");
    }
    sb_str(out, "]");
}

// one line with text (content and / or thinking) and / or tool calls; done false
static void piece(const OllamaOut* o, const JNode* pool, int content, int thinking, int calls, Sb* out) {
    line_head(o, out);
    if (o->wire == OLLAMA_GENERATE) {
        sb_str(out, ",\"response\":");
        if (content >= 0 && pool[content].type == J_STR) json_write(pool, content, out);
        else sb_str(out, "\"\"");
        if (thinking >= 0 && pool[thinking].type == J_STR) {
            sb_str(out, ",\"thinking\":");
            json_write(pool, thinking, out);
        }
    } else {
        sb_str(out, ",\"message\":{\"role\":\"assistant\",\"content\":");
        if (content >= 0 && pool[content].type == J_STR) json_write(pool, content, out);
        else sb_str(out, "\"\"");
        if (thinking >= 0 && pool[thinking].type == J_STR) {
            sb_str(out, ",\"thinking\":");
            json_write(pool, thinking, out);
        }
        if (calls >= 0 && pool[calls].type == J_ARR && pool[calls].count > 0) tool_calls_out(pool, calls, out);
        sb_str(out, "}");
    }
}

static void counts_out(const OllamaOut* o, Sb* out) {
    sb_str(out, ",\"done\":true,\"done_reason\":");
    sb_json_str(out, o->reason, strlen(o->reason));
    sb_str(out, ",\"prompt_eval_count\":");
    sb_int(out, o->prompt_n);
    sb_str(out, ",\"eval_count\":");
    sb_int(out, o->eval_n);
    sb_str(out, "}");
}

static int nonempty_str(const JNode* pool, int n) { return n >= 0 && pool[n].type == J_STR && pool[n].slen > 0; }

int ollama_event(OllamaOut* o, const char* json, Sb* out) {
    int root;
    JNode* pool = parse(json, strlen(json), &root);
    if (!pool || pool[root].type != J_OBJ) {
        free(pool);
        return -1;
    }
    int er = json_get(pool, root, "error");
    if (er >= 0) {   // (an error in the middle of a stream: Ollama's error line)
        free(pool);
        Sb e;
        sb_init(&e);
        int r = ollama_error_from(json, strlen(json), &e);
        if (!r) {
            sb_add(out, e.p, e.n);
            sb_str(out, "\n");
        }
        sb_free(&e);
        o->done = 1;
        return r;
    }
    head_from(o, pool, root);
    usage_from(o, pool, root);
    int ch = json_get(pool, root, "choices");
    int c0 = ch >= 0 && pool[ch].type == J_ARR ? pool[ch].first : -1;
    if (c0 >= 0 && pool[c0].type == J_OBJ) {
        reason_from(o, pool, json_get(pool, c0, "finish_reason"));
        int d = json_get(pool, c0, "delta");
        if (d >= 0 && pool[d].type == J_OBJ) {
            int content = json_get(pool, d, "content"), thinking = json_get(pool, d, "reasoning_content");
            int calls = json_get(pool, d, "tool_calls");
            int has_calls = calls >= 0 && pool[calls].type == J_ARR && pool[calls].count > 0;
            if (nonempty_str(pool, content) || nonempty_str(pool, thinking) || (has_calls && o->wire == OLLAMA_CHAT)) {
                piece(o, pool, content, thinking, has_calls ? calls : -1, out);
                sb_str(out, ",\"done\":false}\n");
            }
        }
    }
    free(pool);
    return out->oom ? -1 : 0;
}

void ollama_end(OllamaOut* o, Sb* out) {
    if (o->done) return;
    o->done = 1;
    line_head(o, out);
    if (o->wire == OLLAMA_GENERATE) sb_str(out, ",\"response\":\"\"");
    else sb_str(out, ",\"message\":{\"role\":\"assistant\",\"content\":\"\"}");
    counts_out(o, out);
    sb_str(out, "\n");
}

int ollama_whole(OllamaOut* o, const char* json, size_t n, Sb* out) {
    int root;
    JNode* pool = parse(json, n, &root);
    if (!pool || pool[root].type != J_OBJ) {
        free(pool);
        return -1;
    }
    head_from(o, pool, root);
    usage_from(o, pool, root);
    int ch = json_get(pool, root, "choices");
    int c0 = ch >= 0 && pool[ch].type == J_ARR ? pool[ch].first : -1;
    int msg = c0 >= 0 && pool[c0].type == J_OBJ ? json_get(pool, c0, "message") : -1;
    if (msg < 0 || pool[msg].type != J_OBJ) {
        free(pool);
        return -1;
    }
    reason_from(o, pool, json_get(pool, c0, "finish_reason"));
    int calls = json_get(pool, msg, "tool_calls");
    piece(o, pool, json_get(pool, msg, "content"), json_get(pool, msg, "reasoning_content"),
          calls >= 0 && pool[calls].type == J_ARR ? calls : -1, out);
    counts_out(o, out);
    o->done = 1;
    free(pool);
    return out->oom ? -1 : 0;
}

void ollama_error(Sb* out, const char* message) {
    sb_str(out, "{\"error\":");
    sb_json_str(out, message ? message : "", message ? strlen(message) : 0);
    sb_str(out, "}");
}

int ollama_error_from(const char* json, size_t n, Sb* out) {
    int root;
    JNode* pool = parse(json, n, &root);
    int r = -1;
    if (pool && pool[root].type == J_OBJ) {
        int e = json_get(pool, root, "error");
        int m = e >= 0 && pool[e].type == J_OBJ ? json_get(pool, e, "message") : e;
        if (m >= 0 && pool[m].type == J_STR) {
            sb_str(out, "{\"error\":");
            json_write(pool, m, out);
            sb_str(out, "}");
            r = 0;
        }
    }
    free(pool);
    return r;
}

static void details(Sb* out) {
    sb_str(out, "\"details\":{\"parent_model\":\"\",\"format\":\"darkgarlic\",\"family\":\"qwen35\","
                "\"families\":[\"qwen35\"],\"parameter_size\":\"\",\"quantization_level\":\"Q4\"}");
}

void ollama_tags(Sb* out, const char* model) {
    sb_str(out, "{\"models\":[{\"name\":");
    sb_json_str(out, model, strlen(model));
    sb_str(out, ",\"model\":");
    sb_json_str(out, model, strlen(model));
    sb_str(out, ",\"modified_at\":\"1970-01-01T00:00:00Z\",\"size\":0,\"digest\":\"\",");
    details(out);
    sb_str(out, "}]}");
}

void ollama_show(Sb* out, const char* model) {
    sb_str(out, "{\"modelfile\":\"# DarkGarlic\\n\",\"parameters\":\"\",\"template\":\"\",");
    details(out);
    sb_str(out, ",\"model_info\":{\"general.architecture\":\"qwen35\"},\"capabilities\":[\"completion\",\"tools\"],"
                "\"model\":");
    sb_json_str(out, model, strlen(model));
    sb_str(out, "}");
}

void ollama_version(Sb* out) { sb_str(out, "{\"version\":\"1.23-darkgarlic\"}"); }
