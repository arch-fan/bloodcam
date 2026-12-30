/// The sound of the microphone on its way through the realtime thread of PipeWire.
///
/// It is C because nothing can wait or fail there: no lock, no memory asked for, no system call but the one of
/// the bell, and no error that ends the program in the middle of a call. A function of Blood 0.0.27 cannot
/// promise it: it has no atomics on memory that C also sees, and what it keeps from one call to the next is
/// behind checks that end the program. What the handler of a signal has to know is here too, because Blood has
/// no global variables.
#define _GNU_SOURCE
#include <pipewire/pipewire.h>
#include <sched.h>
#include <signal.h>
#include <stdatomic.h>
#include <time.h>
#include <unistd.h>

#define RATE 48000
/// The frames of the ring, a power of two: more than half a second, for the thread that
/// computes to be late and still find what it missed.
#define ROOM 32768u
/// The frames that sound takes to appear and to go when some is missing, so that it is not a click.
#define FADE 64
/// The time without sound when the source changes, in nanoseconds. The session manager takes the old one away
/// and puts the new one in some milliseconds, and often between two turns, which without this is a click.
#define CHANGE 100000000

/// How loud sound is while it appears or goes, and its last sample, which is what fades when it stops.
typedef struct { float gain, last; } Fade;

static float fade(Fade *f, bool sound, float sample) {
    if (sound) f->last = sample;
    f->gain = sound ? SPA_MIN(f->gain + 1.0f / FADE, 1.0f) : SPA_MAX(f->gain - 1.0f / FADE, 0.0f);
    return f->last * f->gain;
}

/// One of the two that take sound out of a ring: the other programs, and the user.
typedef struct {
    /// Set when it takes nothing any more: what is in the ring will be old when it does again.
    atomic_bool stale;
    /// The frames that were silence because their result was not there, and those from when one comes
    /// until it leaves.
    _Atomic uint64_t late;
    _Atomic uint32_t delay;
    /// Only of the realtime thread: the place of the next frame that leaves, and the edges of what leaves.
    uint64_t at;
    Fade edge;
} Reader;

/// The streams, by their numbers in Blood. `SPEAKER` is what the user hears.
enum {
    CAPTURE,
    SOURCE,
    SILENCE,
    SPEAKER,
    STREAMS,
};

typedef struct {
    struct pw_loop *loop;
    /// Rings in `loop` when there is a whole block.
    struct spa_source *bell;
    struct pw_stream *streams[STREAMS];
    struct spa_hook hooks[STREAMS];
    uint32_t block;
    /// Whether it listens to nothing. What still comes is not kept.
    atomic_bool left;
    /// Until when there is no sound because the source changes.
    _Atomic uint64_t quiet;

    /// Sound by its place since the start, modulo `ROOM`: until `done` it is the result, and from there
    /// until `heard` it is what the microphone gave. So the result takes the place of its input, and
    /// both sides always agree on when each frame was. Only `hear` writes `heard`, and only the
    /// thread that computes writes `done`.
    float ring[ROOM];
    _Atomic uint64_t heard, done;
    /// What the user hears, which is not always the result, by the same places and until the same `done`.
    float own[ROOM];
    Reader others, user;
    /// Only of `hear`: the edges of what comes.
    Fade in;
} Microphone;

static uint64_t now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return SPA_TIMESPEC_TO_NSEC(&t);
}

/// Without room for what comes, `r` is lost by half a second, or is of nobody: it begins again when it takes some.
static void leave_behind(Reader *r, uint64_t end) {
    if (end - r->at > ROOM) atomic_store_explicit(&r->stale, true, memory_order_relaxed);
}

/// Puts in the ring what the microphone gave.
static void hear(Microphone *m) {
    struct pw_buffer *b;
    while ((b = pw_stream_dequeue_buffer(m->streams[CAPTURE]))) {
        if (atomic_load_explicit(&m->left, memory_order_acquire)) {
            pw_stream_queue_buffer(m->streams[CAPTURE], b);
            continue;
        }
        struct spa_data *d = &b->buffer->datas[0];
        const float *from = SPA_PTROFF(d->data, d->chunk->offset, float);
        uint32_t n = d->chunk->size / sizeof(float);
        // PipeWire marks so the silence that it gives while there is no source.
        bool sound = !SPA_FLAG_IS_SET(d->chunk->flags, SPA_CHUNK_FLAG_EMPTY) && now() >= atomic_load_explicit(&m->quiet, memory_order_relaxed);
        uint64_t heard = atomic_load_explicit(&m->heard, memory_order_relaxed);
        uint64_t done = atomic_load_explicit(&m->done, memory_order_acquire);
        // Without room, the thread that computes is lost by half a second, and this is lost too.
        if (heard + n - done <= ROOM) {
            leave_behind(&m->others, heard + n);
            leave_behind(&m->user, heard + n);
            for (uint32_t i = 0; i < n; i++) m->ring[(heard + i) % ROOM] = fade(&m->in, sound, from[i]);
            atomic_store_explicit(&m->heard, heard + n, memory_order_release);
            if ((heard + n) / m->block > heard / m->block) pw_loop_signal_event(m->loop, m->bell);
        }
        pw_stream_queue_buffer(m->streams[CAPTURE], b);
    }
}

static void send(struct pw_stream *s, struct pw_buffer *b, uint32_t frames) {
    struct spa_chunk *c = b->buffer->datas[0].chunk;
    c->offset = 0;
    c->stride = sizeof(float);
    c->size = frames * sizeof(float);
    pw_stream_queue_buffer(s, b);
}

static uint32_t common(uint32_t a, uint32_t b) { return b ? common(b, a % b) : a; }

/// Gives to `s` what is ready in `ring`, in one turn of the graph and on the realtime thread.
static void give_to(Microphone *m, struct pw_stream *s, Reader *r, const float *ring) {
    uint64_t heard = atomic_load_explicit(&m->heard, memory_order_relaxed);
    uint64_t done = atomic_load_explicit(&m->done, memory_order_acquire);
    if (atomic_exchange_explicit(&r->stale, false, memory_order_relaxed)) {
        r->at = heard;
        r->edge = (Fade){ 0 };
    }
    struct pw_buffer *b = pw_stream_dequeue_buffer(s);
    if (!b) {
        // Nobody takes it, and it runs because the other one does. Who comes later does not want what is old.
        if (heard - r->at > RATE / 10) atomic_store_explicit(&r->stale, true, memory_order_relaxed);
        return;
    }
    struct spa_data *d = &b->buffer->datas[0];
    float *to = d->data;
    uint32_t n = SPA_MIN(b->requested, d->maxsize / sizeof(float));

    if (atomic_load_explicit(&m->left, memory_order_acquire)) {
        for (uint32_t i = 0; i < n; i++) to[i] = fade(&r->edge, false, 0);
        send(s, b, n);
        return;
    }

    // A block is whole at the end of a turn and has to be ready at the start of the next one, so what
    // leaves is that far behind: this turn, the one before, and the longest that a frame can wait for
    // the rest of its block. While it is nearer, at the start or because the turns grew, there is silence.
    uint32_t behind = 2 * n + m->block - common(n, m->block);
    uint32_t hush = heard - r->at < behind ? SPA_MIN(behind - (uint32_t)(heard - r->at), n) : 0;
    uint32_t missing = 0;
    for (uint32_t i = 0; i < n; i++) {
        bool sound = i >= hush && r->at < done;
        to[i] = fade(&r->edge, sound, ring[r->at % ROOM]);
        if (sound) r->at++;
        else if (i >= hush) missing++;
    }
    // What is late leaves later, and then all that follows has more time. But not more than a block:
    // who needs longer than that does not get better by waiting, and the voice would be old.
    if (heard - r->at > behind + m->block) r->at += missing;
    if (missing) atomic_fetch_add_explicit(&r->late, missing, memory_order_relaxed);
    atomic_store_explicit(&r->delay, (uint32_t)(heard - r->at), memory_order_relaxed);
    send(s, b, n);
}

static void tell_others(void *data) {
    Microphone *m = data;
    give_to(m, m->streams[SOURCE], &m->others, m->ring);
}

static void tell_user(void *data) {
    Microphone *m = data;
    give_to(m, m->streams[SPEAKER], &m->user, m->own);
}

/// One turn of the source that gives silence.
static void be_silent(void *data) {
    struct pw_stream *s = ((Microphone *)data)->streams[SILENCE];
    struct pw_buffer *b = pw_stream_dequeue_buffer(s);
    if (!b) return;
    struct spa_data *d = &b->buffer->datas[0];
    uint32_t n = SPA_MIN(b->requested, d->maxsize / sizeof(float));
    memset(d->data, 0, n * sizeof(float));
    send(s, b, n);
}

/// The capture is always the first one of a turn, and sets the source off, also when only the user hears.
static void on_capture(void *data) {
    Microphone *m = data;
    hear(m);
    pw_stream_trigger_process(m->streams[SOURCE]);
}

// What follows is for the thread that computes.

static void on_bell(void *data, uint64_t count) {}

Microphone *bloodcam_pipewire_open(struct pw_loop *loop, uint32_t block) {
    Microphone *m = calloc(1, sizeof(Microphone));
    m->loop = loop;
    m->block = block;
    m->bell = pw_loop_add_event(loop, on_bell, m);
    return m;
}

/// Its streams have to be gone.
void bloodcam_pipewire_close(Microphone *m) {
    pw_loop_destroy_source(m->loop, m->bell);
    free(m);
}

/// The sound of `stream` goes through here from now on, as that of the stream with the number `i`.
void bloodcam_pipewire_carry(Microphone *m, uint32_t i, struct pw_stream *stream) {
    static const struct pw_stream_events events[STREAMS] = {
        [CAPTURE] = { PW_VERSION_STREAM_EVENTS, .process = on_capture },
        [SOURCE] = { PW_VERSION_STREAM_EVENTS, .process = tell_others },
        [SILENCE] = { PW_VERSION_STREAM_EVENTS, .process = be_silent },
        [SPEAKER] = { PW_VERSION_STREAM_EVENTS, .process = tell_user },
    };
    m->streams[i] = stream;
    pw_stream_add_listener(stream, &m->hooks[i], &events[i], m);
}

/// What is in the ring is old for who hears the stream `i`: `SOURCE` or `SPEAKER`.
void bloodcam_pipewire_stale(Microphone *m, uint32_t i) {
    atomic_store_explicit(i == SOURCE ? &m->others.stale : &m->user.stale, true, memory_order_relaxed);
}

/// Says whether it listens to nothing. Answers what was said before.
bool bloodcam_pipewire_left(Microphone *m, bool left) { return atomic_exchange_explicit(&m->left, left, memory_order_release); }

/// Says that the source changes now.
void bloodcam_pipewire_quiet(Microphone *m) { atomic_store_explicit(&m->quiet, now() + CHANGE, memory_order_relaxed); }

bool bloodcam_pipewire_is_whole(Microphone *m) {
    return atomic_load_explicit(&m->heard, memory_order_acquire) - atomic_load_explicit(&m->done, memory_order_relaxed) >= m->block;
}

/// Copies the next block, which has to be whole.
void bloodcam_pipewire_take(Microphone *m, float *to) {
    uint64_t done = atomic_load_explicit(&m->done, memory_order_relaxed);
    for (uint32_t i = 0; i < m->block; i++) to[i] = m->ring[(done + i) % ROOM];
}

/// What the user hears of the last block that `take` copied. It goes before `give`, which is what lets it out.
void bloodcam_pipewire_play(Microphone *m, const float *from) {
    uint64_t done = atomic_load_explicit(&m->done, memory_order_relaxed);
    for (uint32_t i = 0; i < m->block; i++) m->own[(done + i) % ROOM] = from[i];
}

/// Gives the result of the last block that `take` copied.
void bloodcam_pipewire_give(Microphone *m, const float *from) {
    uint64_t done = atomic_load_explicit(&m->done, memory_order_relaxed);
    for (uint32_t i = 0; i < m->block; i++) m->ring[(done + i) % ROOM] = from[i];
    atomic_store_explicit(&m->done, done + m->block, memory_order_release);
}

uint64_t bloodcam_pipewire_late(Microphone *m) { return atomic_load_explicit(&m->others.late, memory_order_relaxed); }

uint32_t bloodcam_pipewire_delay(Microphone *m) { return atomic_load_explicit(&m->others.delay, memory_order_relaxed); }

/// The thread that computes, while it goes before the others.
static pid_t hurried;

/// Without `SCHED_RESET_ON_FORK` the kernel refuses, because it was there.
void bloodcam_pipewire_calm(int reason) { sched_setscheduler(hurried, SCHED_OTHER | SCHED_RESET_ON_FORK, &(struct sched_param){ 0 }); }

/// Says that it is this one, which the kernel makes calm when it works for too long. Answers its number.
int32_t bloodcam_pipewire_hurried(void) {
    hurried = gettid();
    signal(SIGXCPU, bloodcam_pipewire_calm);
    return hurried;
}
