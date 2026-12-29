/* A flat layer over sherpa-onnx, whose own structs nest too deeply to declare by hand.
 * Audio is 16 kHz mono float. Every function returns a count, or a negative number on failure. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "sherpa-onnx/c-api/c-api.h"

static const SherpaOnnxOfflineRecognizer *asr;

/* Blood passes text as pointer and length, without a closing zero. */
static const char *path(char *buf, size_t cap, const uint8_t *p, size_t n) {
    if (n >= cap) n = 0;
    memcpy(buf, p, n);
    buf[n] = 0;
    return buf;
}

static const char *at(char *buf, size_t cap, const char *dir, const char *name) {
    snprintf(buf, cap, "%s/%s", dir, name);
    return buf;
}

/* kind: 0 = Parakeet (NeMo transducer), 1 = Whisper turbo. words is a file with words to listen for, or
 * empty. Only Parakeet uses it. */
int32_t trauma_asr_open(int32_t kind, const uint8_t *dir_p, size_t dir_n, const uint8_t *words_p, size_t words_n, int32_t threads) {
    char dir[4096], words[4096], bpe[4200];
    path(words, sizeof words, words_p, words_n);
    path(dir, sizeof dir, dir_p, dir_n);
    char enc[4200], dec[4200], join[4200], tok[4200];
    SherpaOnnxOfflineRecognizerConfig c;
    memset(&c, 0, sizeof c);
    c.feat_config.sample_rate = 16000;
    c.feat_config.feature_dim = 80;
    c.decoding_method = "greedy_search";
    c.model_config.num_threads = threads;
    c.model_config.provider = "cpu";
    if (kind == 0) {
        c.model_config.transducer.encoder = at(enc, sizeof enc, dir, "encoder.int8.onnx");
        c.model_config.transducer.decoder = at(dec, sizeof dec, dir, "decoder.int8.onnx");
        c.model_config.transducer.joiner = at(join, sizeof join, dir, "joiner.int8.onnx");
        c.model_config.tokens = at(tok, sizeof tok, dir, "tokens.txt");
        c.model_config.model_type = "nemo_transducer";
        if (words[0]) {
            c.decoding_method = "modified_beam_search";
            c.max_active_paths = 4;
            c.hotwords_file = words;
            c.hotwords_score = 1.5f;
            c.model_config.modeling_unit = "bpe";
            c.model_config.bpe_vocab = at(bpe, sizeof bpe, dir, "bpe.vocab");
        }
    } else {
        c.model_config.whisper.encoder = at(enc, sizeof enc, dir, "turbo-encoder.int8.onnx");
        c.model_config.whisper.decoder = at(dec, sizeof dec, dir, "turbo-decoder.int8.onnx");
        c.model_config.whisper.language = "";
        c.model_config.whisper.task = "transcribe";
        c.model_config.whisper.tail_paddings = -1;
        c.model_config.tokens = at(tok, sizeof tok, dir, "turbo-tokens.txt");
    }
    asr = SherpaOnnxCreateOfflineRecognizer(&c);
    return asr ? 0 : -1;
}

void trauma_asr_close(void) {
    if (asr) SherpaOnnxDestroyOfflineRecognizer(asr);
    asr = NULL;
}

/* Writes UTF-8 into out and returns its length. Text that does not fit is a failure, not cut. */
int64_t trauma_asr_text(const float *pcm, size_t n, uint8_t *out, size_t cap) {
    if (!asr || n > INT32_MAX) return -1;
    const SherpaOnnxOfflineStream *s = SherpaOnnxCreateOfflineStream(asr);
    if (!s) return -1;
    SherpaOnnxAcceptWaveformOffline(s, 16000, pcm, (int32_t)n);
    SherpaOnnxDecodeOfflineStream(asr, s);
    const SherpaOnnxOfflineRecognizerResult *r = SherpaOnnxGetOfflineStreamResult(s);
    int64_t len = -1;
    if (r && r->text) {
        size_t want = strlen(r->text);
        if (want <= cap) { memcpy(out, r->text, want); len = (int64_t)want; }
    }
    if (r) SherpaOnnxDestroyOfflineRecognizerResult(r);
    SherpaOnnxDestroyOfflineStream(s);
    return len;
}

/* Who speaks when: triples of start and end in seconds and a voice number.
 * voices > 0 fixes the number of voices. Returns the number of triples. */
int64_t trauma_diarize(const uint8_t *seg_p, size_t seg_n, const uint8_t *emb_p, size_t emb_n, int32_t threads, int32_t voices, float threshold,
                    const float *pcm, size_t n, float *out, size_t cap) {
    char seg[4096], emb[4096];
    path(seg, sizeof seg, seg_p, seg_n);
    path(emb, sizeof emb, emb_p, emb_n);
    if (n > INT32_MAX) return -1;
    SherpaOnnxOfflineSpeakerDiarizationConfig c;
    memset(&c, 0, sizeof c);
    c.segmentation.pyannote.model = seg;
    c.segmentation.num_threads = threads;
    c.segmentation.provider = "cpu";
    c.embedding.model = emb;
    c.embedding.num_threads = threads;
    c.embedding.provider = "cpu";
    c.clustering.num_clusters = voices > 0 ? voices : -1;
    c.clustering.threshold = threshold;
    c.min_duration_on = 0.3f;
    c.min_duration_off = 0.5f;
    const SherpaOnnxOfflineSpeakerDiarization *d = SherpaOnnxCreateOfflineSpeakerDiarization(&c);
    if (!d) return -1;
    int64_t got = -2;
    const SherpaOnnxOfflineSpeakerDiarizationResult *r = SherpaOnnxOfflineSpeakerDiarizationProcess(d, pcm, (int32_t)n);
    if (r) {
        int32_t k = SherpaOnnxOfflineSpeakerDiarizationResultGetNumSegments(r);
        const SherpaOnnxOfflineSpeakerDiarizationSegment *s = SherpaOnnxOfflineSpeakerDiarizationResultSortByStartTime(r);
        got = 0;
        for (int32_t i = 0; s && i < k; i++) {
            if ((size_t)(got + 1) * 3 > cap) break;
            out[got * 3] = s[i].start;
            out[got * 3 + 1] = s[i].end;
            out[got * 3 + 2] = (float)s[i].speaker;
            got++;
        }
        if (s) SherpaOnnxOfflineSpeakerDiarizationDestroySegment(s);
        SherpaOnnxOfflineSpeakerDiarizationDestroyResult(r);
    } else {
        got = 0; /* silence */
    }
    SherpaOnnxDestroyOfflineSpeakerDiarization(d);
    return got;
}

/* Where there is speech: pairs of first and last sample. */
int64_t trauma_speech(const uint8_t *model_p, size_t model_n, const float *pcm, size_t n, uint32_t *out, size_t cap) {
    char model[4096];
    path(model, sizeof model, model_p, model_n);
    if (n > INT32_MAX) return -1;
    SherpaOnnxVadModelConfig c;
    memset(&c, 0, sizeof c);
    c.silero_vad.model = model;
    c.silero_vad.threshold = 0.5f;
    c.silero_vad.min_silence_duration = 0.4f;
    c.silero_vad.min_speech_duration = 0.25f;
    c.silero_vad.max_speech_duration = 20.0f;
    c.silero_vad.window_size = 512;
    c.sample_rate = 16000;
    c.num_threads = 1;
    c.provider = "cpu";
    const SherpaOnnxVoiceActivityDetector *v = SherpaOnnxCreateVoiceActivityDetector(&c, 60.0f);
    if (!v) return -1;
    int64_t got = 0;
    for (size_t i = 0; i < n || i == 0; i += 512) {
        int last = i + 512 >= n;
        if (i + 512 <= n) SherpaOnnxVoiceActivityDetectorAcceptWaveform(v, pcm + i, 512);
        if (last) SherpaOnnxVoiceActivityDetectorFlush(v);
        while (!SherpaOnnxVoiceActivityDetectorEmpty(v)) {
            const SherpaOnnxSpeechSegment *s = SherpaOnnxVoiceActivityDetectorFront(v);
            if ((size_t)(got + 1) * 2 <= cap) {
                out[got * 2] = (uint32_t)s->start;
                out[got * 2 + 1] = (uint32_t)(s->start + s->n);
                got++;
            }
            SherpaOnnxDestroySpeechSegment(s);
            SherpaOnnxVoiceActivityDetectorPop(v);
        }
        if (last) break;
    }
    SherpaOnnxDestroyVoiceActivityDetector(v);
    return got;
}

/* The numbers that describe a voice. Returns how many. */
int64_t trauma_voice(const uint8_t *model_p, size_t model_n, int32_t threads, const float *pcm, size_t n, float *out, size_t cap) {
    char model[4096];
    path(model, sizeof model, model_p, model_n);
    if (n > INT32_MAX) return -1;
    SherpaOnnxSpeakerEmbeddingExtractorConfig c;
    memset(&c, 0, sizeof c);
    c.model = model;
    c.num_threads = threads;
    c.provider = "cpu";
    const SherpaOnnxSpeakerEmbeddingExtractor *e = SherpaOnnxCreateSpeakerEmbeddingExtractor(&c);
    if (!e) return -1;
    int64_t got = -2;
    int32_t dim = SherpaOnnxSpeakerEmbeddingExtractorDim(e);
    const SherpaOnnxOnlineStream *s = SherpaOnnxSpeakerEmbeddingExtractorCreateStream(e);
    SherpaOnnxOnlineStreamAcceptWaveform(s, 16000, pcm, (int32_t)n);
    SherpaOnnxOnlineStreamInputFinished(s);
    if (dim > 0 && (size_t)dim <= cap && SherpaOnnxSpeakerEmbeddingExtractorIsReady(e, s)) {
        const float *v = SherpaOnnxSpeakerEmbeddingExtractorComputeEmbedding(e, s);
        if (v) {
            memcpy(out, v, sizeof(float) * (size_t)dim);
            SherpaOnnxSpeakerEmbeddingExtractorDestroyEmbedding(v);
            got = dim;
        }
    }
    SherpaOnnxDestroyOnlineStream(s);
    SherpaOnnxDestroySpeakerEmbeddingExtractor(e);
    return got;
}
