/// Who gives sound in this computer, and the sound of one of them, through PipeWire.
///
/// It is C because most of the interface of libpipewire is macros, which Blood does not see, and because
/// what takes and gives sound runs on its realtime thread, where an error of Blood would end the program in
/// the middle of a call. Nothing can wait there: no lock, no memory asked for, no system call but the one of
/// the bell.
#define _GNU_SOURCE
#include <dbus/dbus.h>
#include <pipewire/extensions/metadata.h>
#include <pipewire/pipewire.h>
#include <sched.h>
#include <signal.h>
#include <spa/param/audio/format-utils.h>
#include <spa/utils/json.h>
#include <stdatomic.h>
#include <sys/eventfd.h>
#include <sys/resource.h>
#include <unistd.h>

#define TEXT 256
#define MOST 64
#define NAME "bloodcam"
/// What people read.
#define TITLE "Bloodcam"
/// The source that gives silence.
#define SILENCE NAME "-silence"

/// `Found` of Blood.
typedef struct {
    uint32_t id;
    int32_t priority;
    /// Whether it is of a device, and not of a program, and whether it is the default one of the system.
    uint32_t device, chosen;
    char name[TEXT], description[TEXT];
} Source;

/// The connection. All that PipeWire says on it is heard inside of `pw_loop_iterate`, by the thread that
/// opened it, so only `process` needs atomics.
typedef struct {
    struct pw_loop *loop;
    struct pw_context *context;
    struct pw_core *core;
    struct pw_registry *registry;
    /// Where the session manager says which source is the default one, and hears which one we want. It is
    /// another one each time that it restarts, and `boards` counts them.
    struct pw_proxy *board;
    uint32_t board_id, boards;
    struct spa_hook core_hook, registry_hook, board_hook;
    uint32_t answers;
    /// `rung` is that the bell of the program rang and nobody has looked yet.
    bool lost, changed, rung;
    uint32_t count;
    Source sources[MOST];
    char chosen[TEXT];
} Watch;

static void choose(Watch *w, const char *value) {
    char name[TEXT] = "";
    if (value) spa_json_str_object_find(value, strlen(value), "name", name, TEXT);
    // The user can choose ours by hand too, and then we go on with the one that was before.
    if (spa_streq(name, NAME)) return;
    if (!spa_streq(name, w->chosen)) w->changed = true;
    memcpy(w->chosen, name, TEXT);
}

/// The subject 0 is the whole system, and any other one is a node. Without a key, all that was said of it goes away.
static int on_property(void *data, uint32_t subject, const char *key, const char *type, const char *value) {
    if (subject == 0 && (!key || spa_streq(key, "default.audio.source"))) choose(data, key ? value : NULL);
    return 0;
}

static const struct pw_metadata_events board_events = { PW_VERSION_METADATA_EVENTS, .property = on_property };

static void on_global(void *data, uint32_t id, uint32_t permissions, const char *type, uint32_t version, const struct spa_dict *props) {
    Watch *w = data;
    if (!props) return;
    const char *class = spa_dict_lookup(props, PW_KEY_MEDIA_CLASS), *name = spa_dict_lookup(props, PW_KEY_NODE_NAME);
    if (spa_streq(type, PW_TYPE_INTERFACE_Metadata) && spa_streq(spa_dict_lookup(props, PW_KEY_METADATA_NAME), "default") && !w->board) {
        w->board = pw_registry_bind(w->registry, id, type, PW_VERSION_METADATA, 0);
        w->board_id = id;
        w->boards++;
        pw_metadata_add_listener((struct pw_metadata *)w->board, &w->board_hook, &board_events, w);
    }
    // The monitor of a loudspeaker is not here: it is a port of its node, which is an Audio/Sink. Those of
    // the class Internal are parts of others, and no program shows them.
    if (!spa_streq(type, PW_TYPE_INTERFACE_Node) || !spa_strstartswith(class, "Audio/Source") || spa_streq(class, "Audio/Source/Internal")) return;
    if (!name || spa_streq(name, NAME) || w->count == MOST) return;
    const char *description = spa_dict_lookup(props, PW_KEY_NODE_DESCRIPTION), *priority = spa_dict_lookup(props, PW_KEY_PRIORITY_SESSION);
    Source *s = &w->sources[w->count++];
    *s = (Source){ .id = id, .priority = priority ? atoi(priority) : 0, .device = spa_dict_lookup(props, PW_KEY_DEVICE_ID) != NULL };
    snprintf(s->name, TEXT, "%s", name);
    snprintf(s->description, TEXT, "%s", description ? description : name);
    w->changed = true;
}

static void on_gone(void *data, uint32_t id) {
    Watch *w = data;
    if (w->board && id == w->board_id) {
        spa_hook_remove(&w->board_hook);
        pw_proxy_destroy(w->board);
        w->board = NULL;
        choose(w, NULL);
    }
    for (uint32_t i = 0; i < w->count; i++) {
        if (w->sources[i].id != id) continue;
        memmove(&w->sources[i], &w->sources[i + 1], (--w->count - i) * sizeof(Source));
        w->changed = true;
        return;
    }
}

static const struct pw_registry_events registry_events = { PW_VERSION_REGISTRY_EVENTS, .global = on_global, .global_remove = on_gone };

static void on_answer(void *data, uint32_t id, int seq) {
    if (id == PW_ID_CORE) ((Watch *)data)->answers++;
}

static void on_error(void *data, uint32_t id, int seq, int res, const char *message) {
    if (id == PW_ID_CORE && res == -EPIPE) ((Watch *)data)->lost = true;
}

static const struct pw_core_events core_events = { PW_VERSION_CORE_EVENTS, .done = on_answer, .error = on_error };

void bloodcam_pipewire_unwatch(uint64_t handle) {
    Watch *w = (Watch *)handle;
    if (w->board) pw_proxy_destroy(w->board);
    if (w->registry) pw_proxy_destroy((struct pw_proxy *)w->registry);
    if (w->context) pw_context_destroy(w->context);
    if (w->loop) {
        pw_loop_leave(w->loop);
        pw_loop_destroy(w->loop);
    }
    free(w);
}

static void on_ring(void *data, int fd, uint32_t mask) {
    eventfd_read(fd, &(eventfd_t){ 0 });
    ((Watch *)data)->rung = true;
}

/// Waits until it knows all that there is. Answers 0 if PipeWire is not there.
uint64_t bloodcam_pipewire_watch(int32_t bell) {
    pw_init(NULL, NULL);
    Watch *w = calloc(1, sizeof(Watch));
    w->loop = pw_loop_new(NULL);
    if (w->loop) {
        pw_loop_enter(w->loop);
        w->context = pw_context_new(w->loop, NULL, 0);
        w->core = w->context ? pw_context_connect(w->context, NULL, 0) : NULL;
    }
    if (!w->core) {
        bloodcam_pipewire_unwatch((uint64_t)w);
        return 0;
    }
    pw_core_add_listener(w->core, &w->core_hook, &core_events, w);
    if (bell >= 0) pw_loop_add_io(w->loop, bell, SPA_IO_IN, false, on_ring, w);
    w->registry = pw_core_get_registry(w->core, PW_VERSION_REGISTRY, 0);
    pw_registry_add_listener(w->registry, &w->registry_hook, &registry_events, w);
    // The sources and the board come before the first answer, and what the board says before the second.
    for (uint32_t i = 0; i < 2; i++) {
        pw_core_sync(w->core, PW_ID_CORE, 0);
        while (w->answers == i && !w->lost && pw_loop_iterate(w->loop, 1000) > 0) {}
    }
    return (uint64_t)w;
}

/// Hears the news. Answers whether something changed since the list was read, or -1 if PipeWire is not
/// there any more.
int32_t bloodcam_pipewire_changed(uint64_t handle) {
    Watch *w = (Watch *)handle;
    while (!w->lost && pw_loop_iterate(w->loop, 0) > 0) {}
    return w->lost ? -1 : w->changed;
}

/// Copies what is known of the source `i`. Answers whether there is one: if not, the list was read.
bool bloodcam_pipewire_source(uint64_t handle, uint32_t i, Source *to) {
    Watch *w = (Watch *)handle;
    if (i >= w->count) return w->changed = false;
    *to = w->sources[i];
    to->chosen = spa_streq(to->name, w->chosen);
    return true;
}

#define RATE 48000
/// The frames of the ring, a power of two: more than half a second, for the thread that
/// computes to be late and still find what it missed.
#define ROOM 32768u
/// The frames that sound takes to appear and to go when some is missing, so that it is not a click.
#define FADE 64
/// The time without sound when the source changes, in nanoseconds. The session manager takes the old one away
/// and puts the new one in some milliseconds, and often between two turns, which without this is a click.
#define CHANGE 100000000
/// The frames of a turn when all that is given is silence, which is not worth more work than that.
#define IDLE 8192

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

typedef struct {
    Watch *watch;
    /// `speaker` is what the user hears, and is there only while they want to hear themselves.
    struct pw_stream *capture, *source, *silence, *speaker;
    struct spa_hook capture_hook, source_hook, silence_hook, speaker_hook;
    struct spa_source *bell;
    /// That of the system, or nothing if there is none.
    DBusConnection *bus;
    uint32_t block;
    /// The source to listen to, and the board that knows it.
    char from[TEXT];
    uint32_t told;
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
    while ((b = pw_stream_dequeue_buffer(m->capture))) {
        if (atomic_load_explicit(&m->left, memory_order_acquire)) {
            pw_stream_queue_buffer(m->capture, b);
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
            if ((heard + n) / m->block > heard / m->block) pw_loop_signal_event(m->watch->loop, m->bell);
        }
        pw_stream_queue_buffer(m->capture, b);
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
    give_to(m, m->source, &m->others, m->ring);
}

static void tell_user(void *data) {
    Microphone *m = data;
    give_to(m, m->speaker, &m->user, m->own);
}

/// One turn of the source that gives silence.
static void be_silent(void *data) {
    struct pw_stream *s = ((Microphone *)data)->silence;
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
    pw_stream_trigger_process(m->source);
}

/// Leaves to this thread only the cores that reach 60 % of the frequency of the fastest one. The kernel
/// does not know that the others are slow, and leaves a realtime thread for ever on the one where it began.
static void avoid_slow_cores(void) {
    cpu_set_t cores;
    long speed[CPU_SETSIZE] = { 0 }, best = 0;
    if (sched_getaffinity(0, sizeof(cores), &cores)) return;
    for (int i = 0; i < CPU_SETSIZE; i++) {
        char path[80];
        snprintf(path, sizeof(path), "/sys/devices/system/cpu/cpu%d/cpufreq/cpuinfo_max_freq", i);
        FILE *f = CPU_ISSET(i, &cores) ? fopen(path, "r") : NULL;
        if (!f) continue;
        if (fscanf(f, "%ld", &speed[i]) == 1) best = SPA_MAX(best, speed[i]);
        fclose(f);
    }
    for (int i = 0; i < CPU_SETSIZE; i++)
        if (speed[i] * 10 < best * 6) CPU_CLR(i, &cores);
    sched_setaffinity(0, sizeof(cores), &cores);
}

/// The thread that computes, while it goes before the others.
static pid_t hurried;

/// Without `SCHED_RESET_ON_FORK` the kernel refuses, because it was there.
static void calm(int reason) { sched_setscheduler(hurried, SCHED_OTHER | SCHED_RESET_ON_FORK, &(struct sched_param){ 0 }); }

/// Puts this thread before those of other programs, but after those of PipeWire. Without it, when others
/// use the whole processor a part of the voice is lost.
///
/// PipeWire asks for this only for the threads that it makes, so here rtkit is asked for it directly, and
/// without waiting for its answer, that takes longer than two blocks. The kernel ends a program with a
/// thread like this that works for 200 ms without a rest, as when a model is loaded, and at 100 ms says
/// so: then the thread is again as any other.
static void hurry(DBusConnection *bus) {
    hurried = gettid();
    signal(SIGXCPU, calm);
    setrlimit(RLIMIT_RTTIME, &(struct rlimit){ 100000, 200000 });
    if (!sched_setscheduler(0, SCHED_RR | SCHED_RESET_ON_FORK, &(struct sched_param){ 10 }) || !bus) return;
    DBusMessage *ask = dbus_message_new_method_call("org.freedesktop.RealtimeKit1", "/org/freedesktop/RealtimeKit1", "org.freedesktop.RealtimeKit1", "MakeThreadRealtime");
    dbus_message_append_args(ask, DBUS_TYPE_UINT64, &(uint64_t){ hurried }, DBUS_TYPE_UINT32, &(uint32_t){ 10 }, DBUS_TYPE_INVALID);
    dbus_message_set_no_reply(ask, true);
    dbus_connection_send(bus, ask, NULL);
    dbus_connection_flush(bus);
    dbus_message_unref(ask);
}

/// Does it for a thread without a microphone.
void bloodcam_pipewire_hurry(void) {
    avoid_slow_cores();
    hurry(dbus_bus_get(DBUS_BUS_SYSTEM, NULL));
}

/// Because PipeWire ended, or somebody took the stream away from it.
static void on_capture_state(void *data, enum pw_stream_state old, enum pw_stream_state state, const char *error) {
    if (state == PW_STREAM_STATE_UNCONNECTED) ((Microphone *)data)->watch->lost = true;
}

static void on_source_state(void *data, enum pw_stream_state old, enum pw_stream_state state, const char *error) {
    Microphone *m = data;
    on_capture_state(data, old, state, error);
    if (state == PW_STREAM_STATE_PAUSED) atomic_store_explicit(&m->others.stale, true, memory_order_relaxed);
    // Already when nobody listens, for the first block to find it done, and again when somebody does,
    // because what was loaded meanwhile can have undone it.
    if (state >= PW_STREAM_STATE_PAUSED) hurry(m->bus);
}

/// When there is nothing to hear it on, it waits for it: the others go on.
static void on_speaker_state(void *data, enum pw_stream_state old, enum pw_stream_state state, const char *error) {
    Microphone *m = data;
    if (state == PW_STREAM_STATE_PAUSED) atomic_store_explicit(&m->user.stale, true, memory_order_relaxed);
    if (state == PW_STREAM_STATE_STREAMING) hurry(m->bus);
}

static void on_bell(void *data, uint64_t count) {}

static const struct pw_stream_events capture_events = { PW_VERSION_STREAM_EVENTS, .process = on_capture, .state_changed = on_capture_state };
static const struct pw_stream_events source_events = { PW_VERSION_STREAM_EVENTS, .process = tell_others, .state_changed = on_source_state };
static const struct pw_stream_events speaker_events = { PW_VERSION_STREAM_EVENTS, .process = tell_user, .state_changed = on_speaker_state };
static const struct pw_stream_events silence_events = { PW_VERSION_STREAM_EVENTS, .process = be_silent };

void bloodcam_pipewire_close(uint64_t handle) {
    Microphone *m = (Microphone *)handle;
    // Without these, to take the streams away would seem that PipeWire did it.
    spa_hook_remove(&m->capture_hook);
    spa_hook_remove(&m->source_hook);
    pw_stream_destroy(m->capture);
    pw_stream_destroy(m->source);
    if (m->silence) pw_stream_destroy(m->silence);
    if (m->speaker) pw_stream_destroy(m->speaker);
    pw_loop_destroy_source(m->watch->loop, m->bell);
    calm(0);
    if (m->bus) {
        dbus_connection_close(m->bus);
        dbus_connection_unref(m->bus);
    }
    free(m);
}

static void connect_stream(struct pw_stream *s, enum pw_direction direction, enum pw_stream_flags flags) {
    uint8_t space[1024];
    struct spa_pod_builder b = SPA_POD_BUILDER_INIT(space, sizeof(space));
    const struct spa_pod *format = spa_format_audio_raw_build(&b, SPA_PARAM_EnumFormat,
        &SPA_AUDIO_INFO_RAW_INIT(.format = SPA_AUDIO_FORMAT_F32, .rate = RATE, .channels = 1, .position = { SPA_AUDIO_CHANNEL_MONO }));
    pw_stream_connect(s, direction, PW_ID_ANY, flags | PW_STREAM_FLAG_MAP_BUFFERS | PW_STREAM_FLAG_RT_PROCESS, &format, 1);
}

/// Asks for turns of `frames` at most. The graph takes the shortest that somebody asks for, as a power of two.
static void set_turn(Microphone *m, uint32_t frames) {
    char text[32];
    snprintf(text, sizeof(text), "%u/%u", frames, RATE);
    const struct spa_dict turn = SPA_DICT_INIT_ARRAY(((struct spa_dict_item[]){ SPA_DICT_ITEM_INIT(PW_KEY_NODE_LATENCY, text) }));
    pw_stream_update_properties(m->capture, &turn);
    pw_stream_update_properties(m->source, &turn);
}

/// Gives a source with our name. Who listens to it gets nothing until `listen_to` or `leave`.
uint64_t bloodcam_pipewire_open(uint64_t watch, uint32_t block) {
    Microphone *m = calloc(1, sizeof(Microphone));
    m->watch = (Watch *)watch;
    m->block = block;
    m->bell = pw_loop_add_event(m->watch->loop, on_bell, m);
    avoid_slow_cores();
    m->bus = dbus_bus_get_private(DBUS_BUS_SYSTEM, NULL);
    if (m->bus) dbus_connection_set_exit_on_disconnect(m->bus, false);
    // The two are one group: the same clock moves them, so they cannot drift apart, and the session
    // manager never takes one as the input of the other.
    struct pw_properties *both = pw_properties_new(PW_KEY_MEDIA_TYPE, "Audio", NULL);
    pw_properties_setf(both, PW_KEY_NODE_GROUP, NAME "-%d", getpid());
    pw_properties_setf(both, PW_KEY_NODE_LINK_GROUP, NAME "-%d", getpid());
    struct pw_properties *in = pw_properties_copy(both), *out = both;
    pw_properties_set(in, PW_KEY_NODE_NAME, NAME "-input");
    // It does not wake the microphone: only who listens to the source does.
    pw_properties_set(in, PW_KEY_NODE_PASSIVE, "true");
    // It is of no source until the board says one, and when that one goes away it waits for it. The default
    // one would come in its place, and that can be a filter, or what the user does not want.
    pw_properties_set(in, PW_KEY_TARGET_OBJECT, "-1");
    pw_properties_set(in, "node.dont-fallback", "true");
    pw_properties_set(in, "node.linger", "true");
    pw_properties_set(out, PW_KEY_NODE_NAME, NAME);
    pw_properties_set(out, PW_KEY_NODE_DESCRIPTION, TITLE);
    pw_properties_set(out, PW_KEY_MEDIA_CLASS, "Audio/Source");
    // Programs hear it without choosing it: the default source goes on being the microphone of the user, and
    // WirePlumber gives ours to those that want that one. Before its version 0.5 it does not know this, and
    // ours is one more to choose. The priority is below that of those without one, which is 0, because ours
    // is not to be the default one unless the user says so.
    pw_properties_set(out, "filter.smart", "true");
    pw_properties_set(out, PW_KEY_PRIORITY_SESSION, "-1");
    m->capture = pw_stream_new(m->watch->core, "capture", in);
    m->source = pw_stream_new(m->watch->core, "source", out);
    pw_stream_add_listener(m->capture, &m->capture_hook, &capture_events, m);
    pw_stream_add_listener(m->source, &m->source_hook, &source_events, m);
    set_turn(m, IDLE);
    connect_stream(m->capture, PW_DIRECTION_INPUT, PW_STREAM_FLAG_AUTOCONNECT | PW_STREAM_FLAG_ASYNC);
    connect_stream(m->source, PW_DIRECTION_OUTPUT, PW_STREAM_FLAG_AUTOCONNECT | PW_STREAM_FLAG_TRIGGER);
    return (uint64_t)m;
}

/// Listens from now on to the source with that name.
void bloodcam_pipewire_listen_to(uint64_t handle, const char *name, uint64_t length) {
    Microphone *m = (Microphone *)handle;
    if (strlen(m->from) == length && !memcmp(m->from, name, length)) return;
    snprintf(m->from, TEXT, "%.*s", (int)length, name);
    m->told = 0;
    if (m->silence) pw_stream_destroy(m->silence);
    m->silence = NULL;
    // This gives 256 frames. Without it, with who listens in no hurry, there are 1024 or 2048, and all are delay.
    set_turn(m, m->block);
    // What is in the ring is of before.
    atomic_store_explicit(&m->others.stale, true, memory_order_relaxed);
    atomic_store_explicit(&m->user.stale, true, memory_order_relaxed);
    atomic_store_explicit(&m->left, false, memory_order_release);
}

/// Listens to nothing from now on. The session manager does not take a source away from who has one, it only
/// gives another in its place, so there is one with silence. With the class Internal no program shows it.
void bloodcam_pipewire_leave(uint64_t handle) {
    Microphone *m = (Microphone *)handle;
    if (atomic_exchange_explicit(&m->left, true, memory_order_release)) return;
    snprintf(m->from, TEXT, "%s", SILENCE);
    m->told = 0;
    set_turn(m, IDLE);
    m->silence = pw_stream_new(m->watch->core, "silence",
        pw_properties_new(PW_KEY_MEDIA_TYPE, "Audio", PW_KEY_MEDIA_CLASS, "Audio/Source/Internal", PW_KEY_NODE_NAME, SILENCE, PW_KEY_NODE_DESCRIPTION, SILENCE, NULL));
    pw_stream_add_listener(m->silence, &m->silence_hook, &silence_events, m);
    connect_stream(m->silence, PW_DIRECTION_OUTPUT, 0);
}

/// Whether the user hears what `play` gives, where the desktop plays its sound. It is of the group of the other two, so
/// it wakes the microphone when nobody else does and has their clock. But it is not of their link group: the session
/// manager looks there for the two ends of a filter.
void bloodcam_pipewire_speak(uint64_t handle, bool on) {
    Microphone *m = (Microphone *)handle;
    if (on == (m->speaker != NULL)) return;
    if (!on) {
        pw_stream_destroy(m->speaker);
        m->speaker = NULL;
        return;
    }
    struct pw_properties *p = pw_properties_new(PW_KEY_MEDIA_TYPE, "Audio", PW_KEY_MEDIA_CATEGORY, "Playback", PW_KEY_MEDIA_NAME, "Hear yourself", PW_KEY_NODE_NAME, NAME "-speaker", PW_KEY_NODE_DESCRIPTION, TITLE, NULL);
    pw_properties_setf(p, PW_KEY_NODE_GROUP, NAME "-%d", getpid());
    pw_properties_setf(p, PW_KEY_NODE_LATENCY, "%u/%u", m->block, RATE);
    atomic_store_explicit(&m->user.stale, true, memory_order_relaxed);
    m->speaker = pw_stream_new(m->watch->core, "speaker", p);
    pw_stream_add_listener(m->speaker, &m->speaker_hook, &speaker_events, m);
    connect_stream(m->speaker, PW_DIRECTION_OUTPUT, PW_STREAM_FLAG_AUTOCONNECT);
}

/// The capture has a number in the graph only a moment after it is made, and the board can be a new one.
static void tell(Microphone *m) {
    Watch *w = m->watch;
    uint32_t id = pw_stream_get_node_id(m->capture);
    if (!*m->from || !w->board || m->told == w->boards || id == SPA_ID_INVALID) return;
    atomic_store_explicit(&m->quiet, now() + CHANGE, memory_order_relaxed);
    pw_metadata_set_property((struct pw_metadata *)w->board, id, PW_KEY_TARGET_OBJECT, "Spa:String", m->from);
    m->told = w->boards;
}

static bool is_whole(Microphone *m) {
    return atomic_load_explicit(&m->heard, memory_order_acquire) - atomic_load_explicit(&m->done, memory_order_relaxed) >= m->block;
}

/// Copies the next block to `to`, and waits up to `millis` for it or until something else happens. Answers
/// whether there was one, or -1 if PipeWire is not there any more.
int32_t bloodcam_pipewire_next(uint64_t handle, float *to, int32_t millis) {
    Microphone *m = (Microphone *)handle;
    tell(m);
    // Also when there is one, because all that PipeWire says is heard here.
    pw_loop_iterate(m->watch->loop, is_whole(m) || m->watch->rung ? 0 : millis);
    m->watch->rung = false;
    if (m->watch->lost) return -1;
    if (!is_whole(m)) return 0;
    uint64_t done = atomic_load_explicit(&m->done, memory_order_relaxed);
    for (uint32_t i = 0; i < m->block; i++) to[i] = m->ring[(done + i) % ROOM];
    return 1;
}

/// What the user hears of the last block that `next` copied. It goes before `give`, which is what lets it out.
void bloodcam_pipewire_play(uint64_t handle, const float *from) {
    Microphone *m = (Microphone *)handle;
    uint64_t done = atomic_load_explicit(&m->done, memory_order_relaxed);
    for (uint32_t i = 0; i < m->block; i++) m->own[(done + i) % ROOM] = from[i];
}

/// Gives the result of the last block that `next` copied.
void bloodcam_pipewire_give(uint64_t handle, const float *from) {
    Microphone *m = (Microphone *)handle;
    uint64_t done = atomic_load_explicit(&m->done, memory_order_relaxed);
    for (uint32_t i = 0; i < m->block; i++) m->ring[(done + i) % ROOM] = from[i];
    atomic_store_explicit(&m->done, done + m->block, memory_order_release);
}

uint64_t bloodcam_pipewire_late(uint64_t handle) { return atomic_load_explicit(&((Microphone *)handle)->others.late, memory_order_relaxed); }

uint32_t bloodcam_pipewire_delay(uint64_t handle) { return atomic_load_explicit(&((Microphone *)handle)->others.delay, memory_order_relaxed); }
