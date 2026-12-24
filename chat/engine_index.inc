// model.idx into the Engine (engine.c includes this; tests/load_index_test.c too, with its own read_file and calloc).
// The file is checked before it is read: its header, then that every record lies inside it and that the records are
// enough for the layers; an allocation that fails ends the load with e->error, as any other failure here.
// DarkGarlic cluster: a model dropped into /data/darkgarlic (model.idx + the weights file it names) is used instead of
// the package's, a cluster shard (pc/shard_model.py) or any other converted model, without rebuilding the package. It
// wins over the models folder: main.c offers the folder's chooser only when /data/darkgarlic has no model.idx.
#define MODEL_OVERRIDE_DIR "/data/darkgarlic"

// 32-bit FNV-1a, the same as cluster_proto.c's (kept here so tests that include this file need nothing else)
static uint32_t fp_mix(uint32_t h, const void* p, size_t n) {
    const uint8_t* b = (const uint8_t*)p;
    for (size_t i = 0; i < n; i++) h = (h ^ b[i]) * 16777619u;
    return h;
}

// Same value on every shard of one conversion: shapes and formats, not offsets or file sizes (those differ per node).
// 0 is reserved for "not set", so a hash of 0 is stored as 1. (Not e->idx_hash, which hashes the whole file.)
static uint32_t shard_fingerprint(const Engine* e) {
    uint32_t h = 2166136261u;
    uint32_t shape[3] = {e->n_layers, e->hidden, e->vocab};
    h = fp_mix(h, shape, sizeof(shape));
    for (uint32_t i = 0; i < e->n_tensors; i++) {
        uint32_t rec[3] = {e->t[i].rows, e->t[i].cols, e->t[i].fmt};
        h = fp_mix(h, rec, sizeof(rec));
    }
    return h ? h : 1u;
}

// Off-node tensors are stored with size 0. The ones this console runs must be present, or a matvec reads offset 0.
static int shard_weights_present(Engine* e) {
    if (e->nodes > 1 && e->has_lm && !e->has_head) {
        fail(e, "model.idx: the last node needs an untied lm_head (embedding rows stay on node 0)");
        return -1;
    }
    for (uint32_t i = e->l0; i < e->l1; i++) {
        uint32_t n = layer_full(e, i) ? 8u : e->gdn_n, b = e->layer_base[i];
        if (b + n > e->n_tensors) {
            fail(e, "model.idx: layer %u is past the tensor list", i);
            return -1;
        }
        for (uint32_t k = 0; k < n; k++)
            if (!e->t[b + k].size) {
                fail(e, "model.idx: layer %u is missing a weight", i);
                return -1;
            }
    }
    if (e->has_embed && (!e->n_tensors || !e->t[0].size)) {
        fail(e, "model.idx: this node should hold the embedding rows");
        return -1;
    }
    if (e->has_lm) {
        if (e->n_tensors < 2 || !e->t[1].size) {
            fail(e, "model.idx: this node should hold the final norm");
            return -1;
        }
        if (e->has_head && (e->head_idx >= e->n_tensors || !e->t[e->head_idx].size)) {
            fail(e, "model.idx: this node should hold lm_head");
            return -1;
        }
        if (e->head_idx && e->head_idx != e->n_tensors - 1 && !e->t[e->n_tensors - 1].size) {
            fail(e, "model.idx: this node should hold the ids record");
            return -1;
        }
    }
    return 0;
}

static int load_index(Engine* e, const char* dir) {
    char path[256];
    size_t size;
    snprintf(path, sizeof(path), "%s/model.idx", MODEL_OVERRIDE_DIR);
    uint8_t* d = read_file(path, &size);
    e->model_dir[0] = 0;
    if (d) {
        snprintf(e->model_dir, sizeof(e->model_dir), "%s", MODEL_OVERRIDE_DIR);
    } else {
        snprintf(path, sizeof(path), "%s/model.idx", dir);
        d = read_file(path, &size);
    }
    if (!d || size < 192 || (memcmp(d, "PMDL", 4) && memcmp(d, "PMQ5", 4) && memcmp(d, "PMT5", 4))) {
        free(d);
        fail(e, "cannot read %s", path);
        return -1;
    }
    e->idx_bytes = (uint32_t)size, e->idx_hash = 0xcbf29ce484222325ull;   // (FNV-1a of the file: engine_conv.inc)
    for (size_t i = 0; i < size; i++) e->idx_hash = (e->idx_hash ^ d[i]) * 0x100000001b3ull;
    e->t27 = !memcmp(d, "PMT5", 4);   // (Ternary Bonsai 2.5 27B: a Qwen3.5 shape, engine_t27.inc)
    e->qwen35 = !memcmp(d, "PMQ5", 4) || e->t27;
    if (size < (e->t27 ? 256u : e->qwen35 ? 224u : 192u)) {   // (the header's part after the first 192 bytes)
        free(d);
        fail(e, "model.idx: cut short (%u bytes)", (unsigned)size);
        return -1;
    }
    e->gdn_n = 10;
    uint32_t v[10];
    memcpy(v, d + 4, 40);
    e->n_layers = v[0], e->hidden = v[1], e->inter = v[2], e->n_heads = v[3], e->n_kv = v[4];
    e->head_dim = v[5], e->vocab = v[6], e->max_seq = v[7], e->eos = v[8], e->eos2 = v[9];
    memcpy(&e->eps, d + 44, 4);
    memcpy(&e->rope_theta, d + 48, 4);
    memcpy(e->weights_path, d + 52, 128);
    e->weights_path[128] = 0;
    // An override index names its own weights: no /app0/models/<basename> swap, which could be the packaged model's
    // file, read with the override's offsets
    if (e->model_dir[0]) say("weights: %s", e->weights_path);
    else if (eng_model_dir) weights_in(e->weights_path, eng_model_dir);
    else weights_locate(e->weights_path);
    memcpy(&e->weights_size, d + 180, 8);
    memcpy(&e->n_tensors, d + 188, 4);
    uint32_t rec0 = 192, vocab_map = 0, has_ext = 0, n_ext = 0, has_mtp = 0, n_mtp = 0;
    if (e->t27) {   // "<16I" after the header (pc/convert_27b.py): n_kh, n_vh, dk, dv, rope_dim, full_mask (low, high),
        // im_start, flags (1 untied lm_head, 2 embedding rows on the disk, 4 ids record, 8 DeltaNet state in fp16),
        // rotation block, lm_head's rows in GPU memory, probe rows, tensors per Gated DeltaNet layer, 3 x 0
        uint32_t x[16];
        memcpy(x, d + 192, 64);
        e->n_kh = x[0], e->n_vh = x[1], e->dk = x[2], e->dv = x[3], e->rope_dim = x[4];
        e->full_mask = x[5] | (uint64_t)x[6] << 32;
        e->im_start = x[7];
        e->has_head = x[8] & 1;
        e->cpu_embed = (x[8] >> 1) & 1;
        vocab_map = (x[8] >> 2) & 1;
        e->state16 = (x[8] >> 3) & 1;
        e->state8 = (x[8] >> 4) & 1;
        e->packs = (x[8] >> 5) & 1;   // (lm_head's slot: 3 more records before the ids, pc/convert_27b.py --slots)
        e->had_block = x[9], e->head_res = x[10], e->n_groups = x[11], e->gdn_n = x[12];
        e->kv_kbits = x[13] & 255, e->kv_vbits = (x[13] >> 8) & 255;   // (0: 4 bits)
        e->win = e->win_idx = x[14], e->win_fa = x[15];
        e->win_layers = x[14] ? t27_window_layers(e->full_mask, e->n_layers, x[15]) : 0;
        has_ext = (x[8] >> 6) & 1;   // (the file's extension: engine_view.inc)
        has_mtp = (x[8] >> 7) & 1;   // (the MTP head's section, after it)
        if (e->win && (e->win % 64 || !e->win_layers)) {
            free(d);
            fail(e, "model.idx: sliding window of %u positions on no layer, or not a multiple of 64", e->win);
            return -1;
        }
        e->win_ring = e->win ? e->win + 64 : 0;   // (the prompt's batches are at most 64 rows: shaders/attn_long.h)
        rec0 = 256;
        size_t fs;   // /data/garlic_state16.txt = 0 / 1 / 8: the DeltaNet state in fp32 / fp16 / int8 whatever the model says
        char* sw = (char*)read_file("/data/garlic_state16.txt", &fs);
        int sm = t27_state_mode(sw, sw ? fs : 0, e->state8 ? 8 : e->state16 ? 16 : 32);
        e->state16 = sm == 16, e->state8 = sm == 8;
        free(sw);
        sw = (char*)read_file("/data/garlic_act.txt", &fs);   // 8 | qkv | qkv+in | all: float activations where named
        e->act_f32 = sw ? t27_act_mode(sw, fs) : 0;
        free(sw);
        sw = (char*)read_file("/data/garlic_lotes.txt", &fs);   // 0: the prompt's products 3 tokens a dispatch, as before
        e->tl4m_off = sw && fs && sw[0] == '0';
        free(sw);
        sw = (char*)read_file("/data/garlic_msad.txt", &fs);   // "1", "124", ...: those splits only; else no TERN_MSAD
        e->tl4ms_splits = t27_msad_splits(sw, sw ? fs : 0, e->neo_hw);   // (no file: all it takes; on a Pro, none)
        t27_msad_said(e->tl4ms_said, sizeof(e->tl4ms_said), sw, sw ? fs : 0);
        free(sw);
        sw = (char*)read_file("/data/garlic_kv.txt", &fs);   // 4,4 | 3,3 | 2,3: the cache's bits instead of model.idx's
        uint32_t kb, vb;
        if (sw && t27_kv_bits(sw, fs, &kb, &vb)) {
            e->kv_kbits = kb, e->kv_vbits = vb;
            say("27B: cache %u-bit k / %u-bit v (/data/garlic_kv.txt)", kb, vb);
        }
        free(sw);
    } else if (e->qwen35) {   // "<8I" after the header: n_kh, n_vh, dk, dv, rope_dim, full_mask, im_start, 0
        uint32_t x[8];
        memcpy(x, d + 192, 32);
        e->n_kh = x[0], e->n_vh = x[1], e->dk = x[2], e->dv = x[3], e->rope_dim = x[4], e->full_mask = x[5];
        e->im_start = x[6];
        e->has_head = x[7] & 1;
        e->cpu_embed = (x[7] >> 1) & 1;
        vocab_map = (x[7] >> 2) & 1;   // lm_head trimmed, an "ids" record (row -> token id) after it
        rec0 = 224;
    } else {
        e->rope_dim = e->head_dim;
        e->full_mask = 0xFFFFFFFFu;
        e->im_start = 151644;
    }
    e->im_end = e->eos;
    // Before anything is read from them: the records are all inside the file, and they are enough for the layers and
    // what follows them (an index cut short, or of another model, must not be read past its end)
    if (!e->n_layers || e->n_layers > 64 || (uint64_t)rec0 + (uint64_t)e->n_tensors * 36 > size) {
        free(d);
        fail(e, "model.idx: cut short (%u layers, %u records, %u bytes)", e->n_layers, e->n_tensors, (unsigned)size);
        return -1;
    }
    e->layer_base = calloc(e->n_layers, sizeof(uint32_t));
    if (!e->layer_base) {
        free(d);
        fail(e, "out of memory (model.idx: the layers)");
        return -1;
    }
    uint32_t b = 2;
    for (uint32_t i = 0; i < e->n_layers; i++) {   // full attention 8 tensors per layer, DeltaNet 10
        e->layer_base[i] = b;
        b += layer_full(e, i) ? 8 : e->gdn_n;
    }
    // (after the layers: lm_head and the ids; in a 27B index lm_head, then 5 records, 8 with lm_head's slot)
    if ((uint64_t)b + (e->t27 ? (e->packs ? 9u : 6u) : e->has_head + vocab_map) > e->n_tensors) {
        free(d);
        fail(e, "model.idx: %u records are not enough for %u layers", e->n_tensors, e->n_layers);
        return -1;
    }
    if (has_ext) n_ext = t27_ext_count(d, size, rec0 + (size_t)e->n_tensors * 36);
    if (has_mtp && n_ext) n_mtp = t27_mtp_count(d, size, rec0 + (size_t)e->n_tensors * 36 + 48 + (size_t)n_ext * 36);
    e->t = calloc(e->n_tensors + n_ext + n_mtp, sizeof(Tensor));   // (the extension's and the head's records past the core's)
    if (!e->t) {
        free(d);
        fail(e, "out of memory (model.idx: %u records)", e->n_tensors + n_ext + n_mtp);
        return -1;
    }
    for (uint32_t i = 0; i < e->n_tensors; i++) {
        const uint8_t* r = d + rec0 + i * 36;   // "<QQIIQI" records (pc/export_chat.py)
        memcpy(&e->t[i].off, r, 8);
        memcpy(&e->t[i].size, r + 8, 8);
        memcpy(&e->t[i].rows, r + 16, 4);
        memcpy(&e->t[i].cols, r + 20, 4);
        memcpy(&e->t[i].scales, r + 24, 8);
        memcpy(&e->t[i].fmt, r + 32, 4);
        if (e->t[i].fmt == 6 || e->t[i].fmt == 8) e->swar = 1;   // q4s / q3s matrices: SWAR products (spec.h)
    }
    // the cluster shard trailer (pc/shard_model.py), right after the records: "PSHD", version, node, nodes, layer_first,
    // layer_end, flags, name. Not for the 27B package's index (its extension follows the records).
    e->l0 = 0, e->l1 = e->n_layers, e->node = 0, e->nodes = 1, e->has_lm = 1, e->has_embed = 1, e->shard = 0;
    e->shard_name[0] = 0;
    uint64_t tr = rec0 + (uint64_t)e->n_tensors * 36;
    if (!e->t27 && size >= tr + 60 && !memcmp(d + tr, "PSHD", 4)) {
        uint32_t sv[6];
        memcpy(sv, d + tr + 4, 24);
        if (sv[0] != 1 || sv[2] < 1 || sv[1] >= sv[2] || sv[3] >= sv[4] || sv[4] > e->n_layers) {
            free(d);
            fail(e, "model.idx: bad cluster shard (node %u of %u, layers %u..%u)", sv[1], sv[2], sv[3], sv[4]);
            return -1;
        }
        e->shard = 1;
        e->node = sv[1], e->nodes = sv[2], e->l0 = sv[3], e->l1 = sv[4];
        e->has_embed = sv[5] & 1, e->has_lm = (sv[5] >> 1) & 1;
        memcpy(e->shard_name, d + tr + 28, 32);
        e->shard_name[31] = 0;
        say("cluster shard: node %u of %u, layers %u..%u%s%s (%s)", e->node, e->nodes, e->l0, e->l1 - 1,
            e->has_embed ? ", embedding rows" : "", e->has_lm ? ", lm_head" : "", e->shard_name);
    }
    e->head_idx = e->has_head ? e->n_tensors - 1 - vocab_map : 0;
    if (e->t27) {   // after lm_head: signs, probe margins, the rare rows, their groups, ids (engine_t27.inc)
        e->t27_extra = e->n_tensors - (e->packs ? 8 : 5);
        e->head_idx = e->t27_extra - 1;
        if (!e->has_head || !e->cpu_embed || !vocab_map || e->t[0].fmt != 10 ||
            (e->t[e->head_idx].fmt != 9 && (e->t[e->head_idx].fmt < 16 || e->t[e->head_idx].fmt > 20)) ||
            e->t[e->head_idx].rows != e->head_res + e->n_groups || !e->had_block) {
            free(d);
            fail(e, "model.idx: not a 27B index this engine reads");
            return -1;
        }
        e->core.n_layers = e->n_layers, e->core.full_mask = e->full_mask, e->core.layer_base = e->layer_base;
        e->core.head_idx = e->head_idx, e->core.head_res = e->head_res, e->core.n_groups = e->n_groups;
        e->core.packs = e->packs;
        if (has_ext && t27_ext_read(e, d, size, rec0 + (size_t)e->n_tensors * 36)) {
            free(d);
            return -1;
        }
        if (e->ext_recs) e->whole_base = calloc(e->n_layers + e->ext_n_layers, sizeof(uint32_t));
        if (e->ext_recs && !e->whole_base) {
            free(d);
            fail(e, "out of memory (model.idx: the whole model's layers)");
            return -1;
        }
        if (has_mtp && e->ext_recs &&
            t27_mtp_read(e, d, size, rec0 + (size_t)e->n_tensors * 36 + 48 + (size_t)e->ext_recs * 36)) {
            free(d);
            return -1;
        }
    }
    free(d);
    e->shard_fp = shard_fingerprint(e);
    if (e->shard && shard_weights_present(e)) return -1;
    if (vocab_map && (e->t[e->n_tensors - 1].fmt != 7 || e->t[e->n_tensors - 1].rows != e->vocab)) {
        fail(e, "model.idx: the ids record does not match the vocabulary");
        return -1;
    }
    return 0;
}
