#ifndef PARAKEET_VAD_H
#define PARAKEET_VAD_H

// Silero voice activity detection. PARAKEET_API, PARAKEET_SAMPLE_RATE and
// parakeet_model_loader (also used to load a VAD model from memory) come from
// parakeet.h; logging, version and system info are parakeet_log_set(),
// parakeet_version() and parakeet_print_system_info() there.
#include "parakeet.h"

#ifdef __cplusplus
extern "C" {
#endif

    //
    // C interface
    //

    typedef struct parakeet_vad_params {
        float threshold;               // Probability threshold to consider as speech.
        int   min_speech_duration_ms;  // Min duration for a valid speech segment.
        int   min_silence_duration_ms; // Min silence duration to consider speech as ended.
        float max_speech_duration_s;   // Max duration of a speech segment before forcing a new segment.
        int   speech_pad_ms;           // Padding added before and after speech segments.
        float samples_overlap;         // Overlap in seconds when copying audio samples from speech segment.
    } parakeet_vad_params;

    //
    // Voice Activity Detection (VAD)
    //

    struct parakeet_vad_context;

    PARAKEET_API struct parakeet_vad_params parakeet_vad_default_params(void);

    struct parakeet_vad_context_params {
        int   n_threads;  // The number of threads to use for processing.
        bool  use_gpu;
        int   gpu_device; // CUDA device
    };

    PARAKEET_API struct parakeet_vad_context_params parakeet_vad_default_context_params(void);

    PARAKEET_API struct parakeet_vad_context * parakeet_vad_init_from_file_with_params(const char * path_model,              struct parakeet_vad_context_params params);
    PARAKEET_API struct parakeet_vad_context * parakeet_vad_init_with_params          (struct parakeet_model_loader * loader, struct parakeet_vad_context_params params);

    PARAKEET_API bool parakeet_vad_detect_speech(
            struct parakeet_vad_context * vctx,
                           const float * samples,
                                   int   n_samples);

    // Like parakeet_vad_detect_speech, but does not reset LSTM state.
    // Use for streaming: call parakeet_vad_reset_state() between utterances.
    PARAKEET_API bool parakeet_vad_detect_speech_no_reset(
            struct parakeet_vad_context * vctx,
                           const float * samples,
                                   int   n_samples);

    // Reset LSTM hidden/cell states to zero.
    PARAKEET_API void parakeet_vad_reset_state(struct parakeet_vad_context * vctx);

    PARAKEET_API int     parakeet_vad_n_probs(struct parakeet_vad_context * vctx);
    PARAKEET_API float * parakeet_vad_probs  (struct parakeet_vad_context * vctx);

    struct parakeet_vad_segments;

    PARAKEET_API struct parakeet_vad_segments * parakeet_vad_segments_from_probs(
            struct parakeet_vad_context * vctx,
            struct parakeet_vad_params    params);

    PARAKEET_API struct parakeet_vad_segments * parakeet_vad_segments_from_samples(
            struct parakeet_vad_context * vctx,
            struct parakeet_vad_params    params,
                           const float * samples,
                                   int   n_samples);

    PARAKEET_API int parakeet_vad_segments_n_segments(struct parakeet_vad_segments * segments);

    PARAKEET_API float parakeet_vad_segments_get_segment_t0(struct parakeet_vad_segments * segments, int i_segment);
    PARAKEET_API float parakeet_vad_segments_get_segment_t1(struct parakeet_vad_segments * segments, int i_segment);

    PARAKEET_API void parakeet_vad_free_segments(struct parakeet_vad_segments * segments);
    PARAKEET_API void parakeet_vad_free         (struct parakeet_vad_context  * ctx);
#ifdef __cplusplus
}
#endif

#endif
