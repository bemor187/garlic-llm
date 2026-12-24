// Host tests for chat/api_ollama.c (DarkGarlic: Ollama's API on top of the OpenAI one). The job runner's side, a
// whole request through api_run.inc, is in tests/api_run_test.c (test_ollama).
// Build and run: gcc -std=gnu99 -Wall -Wextra -g -fsanitize=address,undefined -I chat tests/api_ollama_test.c
//   chat/api_ollama.c chat/api_proto.c -o build/api_ollama_test && build/api_ollama_test
#include <stdio.h>
#include <string.h>

#include "api_ollama.h"

static int fails, checks;
#define CHECK(c)                                                                \
    do {                                                                        \
        checks++;                                                               \
        if (!(c)) fails++, printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); \
    } while (0)

static Sb out;
static const char* req(const char* body, int wire, int want_ok) {
    sb_free(&out);
    sb_init(&out);
    const char* err = NULL;
    int r = ollama_request(body, strlen(body), wire, &out, &err);
    CHECK(want_ok ? r == 0 : r == -1 && err != NULL);
    return want_ok ? (out.p ? out.p : "") : err;
}

static void test_request(void) {
    // chat: messages and tools as they are; options -> OpenAI fields; streamed by default, with the usage chunk
    const char* o = req("{\"model\":\"x\",\"messages\":[{\"role\":\"user\",\"content\":\"hi\"}],"
                        "\"options\":{\"temperature\":0.5,\"num_predict\":64,\"seed\":7}}", OLLAMA_CHAT, 1);
    CHECK(!strcmp(o, "{\"messages\":[{\"role\":\"user\",\"content\":\"hi\"}],\"temperature\":0.5,\"max_tokens\":64,"
                     "\"seed\":7,\"stream\":true,\"stream_options\":{\"include_usage\":true}}"));
    o = req("{\"messages\":[{\"role\":\"user\",\"content\":\"hi\"}],\"stream\":false,\"tools\":[{\"type\":\"function\"}],"
            "\"options\":{\"num_predict\":-1}}", OLLAMA_CHAT, 1);
    CHECK(strstr(o, "],\"tools\":[{\"type\":\"function\"}],\"max_tokens\":4096,\"stream\":false}") != NULL);
    // the top level counts too; options win
    o = req("{\"messages\":[{\"role\":\"user\",\"content\":\"hi\"}],\"temperature\":1,\"options\":{\"temperature\":0.2}}",
            OLLAMA_CHAT, 1);
    CHECK(strstr(o, "\"temperature\":0.2,") != NULL);
    // generate: system and prompt as two messages; num_predict 0 leaves the default
    o = req("{\"system\":\"Be \\\"brief\\\".\",\"prompt\":\"hi\",\"options\":{\"num_predict\":0}}", OLLAMA_GENERATE, 1);
    CHECK(!strcmp(o, "{\"messages\":[{\"role\":\"system\",\"content\":\"Be \\\"brief\\\".\"},{\"role\":\"user\","
                     "\"content\":\"hi\"}],\"stream\":true,\"stream_options\":{\"include_usage\":true}}"));
    // refusals
    CHECK(strstr(req("[1]", OLLAMA_CHAT, 0), "JSON object"));
    CHECK(strstr(req("{\"messages\":[]}", OLLAMA_CHAT, 0), "non-empty"));
    CHECK(strstr(req("{\"messages\":[1]}", OLLAMA_CHAT, 0), "object"));
    CHECK(strstr(req("{\"prompt\":3}", OLLAMA_GENERATE, 0), "'prompt'"));
    CHECK(strstr(req("{\"prompt\":\"x\",\"system\":1}", OLLAMA_GENERATE, 0), "'system'"));
    CHECK(strstr(req("{\"prompt\":\"x\",\"stream\":1}", OLLAMA_GENERATE, 0), "'stream'"));
    CHECK(strstr(req("{\"prompt\":\"x\",\"options\":3}", OLLAMA_GENERATE, 0), "'options'"));
    CHECK(strstr(req("{\"prompt\":\"x\",\"options\":{\"seed\":\"a\"}}", OLLAMA_GENERATE, 0), "numbers"));
    CHECK(strstr(req("{\"prompt\":\"x\",\"temperature\":3}", OLLAMA_GENERATE, 0), "'temperature'"));
    CHECK(strstr(req("{\"prompt\":\"x\",\"seed\":-1}", OLLAMA_GENERATE, 0), "'seed'"));
    CHECK(strstr(req("{\"messages\":[{\"role\":\"user\",\"content\":\"x\"}],\"tools\":{}}", OLLAMA_CHAT, 0), "'tools'"));
    sb_free(&out);
    sb_init(&out);
}

static void test_time(void) {
    char b[32];
    ollama_time(0, b, sizeof(b));
    CHECK(!strcmp(b, "1970-01-01T00:00:00Z"));
    ollama_time(1798150000, b, sizeof(b));   // 2026-12-24 22:06:40 UTC
    CHECK(!strcmp(b, "2026-12-24T22:06:40Z"));
    ollama_time(951782400, b, sizeof(b));   // a leap day
    CHECK(!strcmp(b, "2000-02-29T00:00:00Z"));
}

static void test_stream(void) {
    OllamaOut o;
    ollama_out_init(&o, OLLAMA_CHAT);
    Sb s;
    sb_init(&s);
    // the role chunk writes nothing; text writes a line; the finish and usage chunks are kept for the end
    CHECK(ollama_event(&o, "{\"id\":\"c\",\"object\":\"chat.completion.chunk\",\"created\":1798150000,\"model\":\"DG\","
                           "\"choices\":[{\"index\":0,\"delta\":{\"role\":\"assistant\",\"content\":\"\"},"
                           "\"finish_reason\":null}]}", &s) == 0);
    CHECK(s.n == 0);
    CHECK(ollama_event(&o, "{\"created\":1798150000,\"model\":\"DG\",\"choices\":[{\"delta\":{\"content\":\"A\\n\"}}]}",
                       &s) == 0);
    CHECK(s.p && !strcmp(s.p, "{\"model\":\"DG\",\"created_at\":\"2026-12-24T22:06:40Z\",\"message\":{\"role\":"
                              "\"assistant\",\"content\":\"A\\n\"},\"done\":false}\n"));
    s.n = 0;
    CHECK(ollama_event(&o, "{\"model\":\"DG\",\"choices\":[{\"delta\":{\"reasoning_content\":\"hm\"}}]}", &s) == 0);
    CHECK(s.p && strstr(s.p, "\"content\":\"\",\"thinking\":\"hm\"},\"done\":false}\n"));
    s.n = 0;
    CHECK(ollama_event(&o, "{\"model\":\"DG\",\"choices\":[{\"delta\":{\"tool_calls\":[{\"index\":0,\"id\":\"k\",\"type\":"
                           "\"function\",\"function\":{\"name\":\"f\",\"arguments\":\"{\\\"a\\\":1}\"}}]}}]}", &s) == 0);
    CHECK(s.p && strstr(s.p, "\"tool_calls\":[{\"function\":{\"name\":\"f\",\"arguments\":{\"a\":1}}}]},\"done\":false}"));
    s.n = 0;
    CHECK(ollama_event(&o, "{\"model\":\"DG\",\"choices\":[{\"delta\":{},\"finish_reason\":\"tool_calls\"}]}", &s) == 0);
    CHECK(ollama_event(&o, "{\"model\":\"DG\",\"choices\":[],\"usage\":{\"prompt_tokens\":12,\"completion_tokens\":5}}",
                       &s) == 0);
    CHECK(s.n == 0);
    ollama_end(&o, &s);
    CHECK(s.p && strstr(s.p, "\"message\":{\"role\":\"assistant\",\"content\":\"\"},\"done\":true,\"done_reason\":\"stop\","
                             "\"prompt_eval_count\":12,\"eval_count\":5}\n"));
    s.n = 0;
    ollama_end(&o, &s);   // (once)
    CHECK(s.n == 0);
    // generate: response; a cut reply ends with length
    ollama_out_init(&o, OLLAMA_GENERATE);
    CHECK(ollama_event(&o, "{\"model\":\"DG\",\"choices\":[{\"delta\":{\"content\":\"B\"},\"finish_reason\":\"length\"}]}",
                       &s) == 0);
    CHECK(s.p && strstr(s.p, "\"response\":\"B\",\"done\":false}\n"));
    ollama_end(&o, &s);
    CHECK(strstr(s.p, "\"response\":\"\",\"done\":true,\"done_reason\":\"length\""));
    // an error in the stream: Ollama's error line, and no end line after it
    s.n = 0;
    ollama_out_init(&o, OLLAMA_CHAT);
    CHECK(ollama_event(&o, "{\"error\":{\"message\":\"GPU \\\"x\\\"\",\"type\":\"server_error\",\"code\":null}}", &s) == 0);
    CHECK(s.p && !strcmp(s.p, "{\"error\":\"GPU \\\"x\\\"\"}\n"));
    s.n = 0;
    ollama_end(&o, &s);
    CHECK(s.n == 0);
    CHECK(ollama_event(&o, "not json", &s) == -1);
    sb_free(&s);
}

static void test_whole(void) {
    OllamaOut o;
    ollama_out_init(&o, OLLAMA_CHAT);
    Sb s;
    sb_init(&s);
    const char* c = "{\"id\":\"c\",\"object\":\"chat.completion\",\"created\":0,\"model\":\"DG\",\"choices\":[{\"index\":0,"
                    "\"message\":{\"role\":\"assistant\",\"content\":null,\"tool_calls\":[{\"id\":\"k\",\"type\":\"function\","
                    "\"function\":{\"name\":\"f\",\"arguments\":\"{}\"}}]},\"finish_reason\":\"tool_calls\"}],"
                    "\"usage\":{\"prompt_tokens\":3,\"completion_tokens\":4,\"total_tokens\":7}}";
    CHECK(ollama_whole(&o, c, strlen(c), &s) == 0);
    CHECK(s.p && !strcmp(s.p, "{\"model\":\"DG\",\"created_at\":\"1970-01-01T00:00:00Z\",\"message\":{\"role\":\"assistant\","
                              "\"content\":\"\",\"tool_calls\":[{\"function\":{\"name\":\"f\",\"arguments\":{}}}]},"
                              "\"done\":true,\"done_reason\":\"stop\",\"prompt_eval_count\":3,\"eval_count\":4}"));
    sb_free(&s);
    sb_init(&s);
    ollama_out_init(&o, OLLAMA_GENERATE);
    c = "{\"model\":\"DG\",\"choices\":[{\"message\":{\"content\":\"Hi\",\"reasoning_content\":\"r\"},"
        "\"finish_reason\":\"stop\"}]}";
    CHECK(ollama_whole(&o, c, strlen(c), &s) == 0);
    CHECK(s.p && strstr(s.p, "\"response\":\"Hi\",\"thinking\":\"r\",\"done\":true"));
    CHECK(ollama_whole(&o, "{}", 2, &s) == -1);
    sb_free(&s);
}

static void test_fixed(void) {
    Sb s;
    sb_init(&s);
    CHECK(ollama_error_from("{\"error\":{\"message\":\"no\"}}", 26, &s) == 0 && !strcmp(s.p, "{\"error\":\"no\"}"));
    CHECK(ollama_error_from("{\"x\":1}", 7, &s) == -1);
    sb_free(&s);
    sb_init(&s);
    ollama_tags(&s, "Abliterated Qwen3.5-9B");
    CHECK(s.p && strstr(s.p, "{\"models\":[{\"name\":\"Abliterated Qwen3.5-9B\",\"model\":\"Abliterated Qwen3.5-9B\""));
    sb_free(&s);
    sb_init(&s);
    ollama_show(&s, "DG");
    CHECK(s.p && strstr(s.p, "\"capabilities\":[\"completion\",\"tools\"],\"model\":\"DG\"}"));
    sb_free(&s);
    sb_init(&s);
    ollama_version(&s);
    CHECK(s.p && !strcmp(s.p, "{\"version\":\"1.23-darkgarlic\"}"));
    sb_free(&s);
}

int main(void) {
    test_request();
    test_time();
    test_stream();
    test_whole();
    test_fixed();
    sb_free(&out);
    printf("%d checks, %d failed\n", checks, fails);
    return fails != 0;
}
