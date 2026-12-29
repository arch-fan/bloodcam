/// Shows a virtual camera of the kernel to the programs that take their cameras from PipeWire, as Firefox does on
/// Fedora, and as all those of Flatpak.
///
/// WirePlumber does it for every camera, but it looks at each one only when it is plugged in. A virtual camera
/// that nobody writes to yet is no camera then, and WirePlumber never looks again. So this makes the same node that it
/// would make, while there is none.
#include <pipewire/pipewire.h>

#define TEXT 256
#define NAME "bloodcam-camera"

typedef struct {
    struct pw_thread_loop *loop;
    struct pw_context *context;
    struct pw_core *core;
    struct pw_registry *registry;
    struct spa_hook core_hook, registry_hook;
    /// Ours, and the number of that of another one, or 0.
    struct pw_proxy *node;
    uint32_t other;
    /// Of the camera, as WirePlumber writes it in its nodes.
    char path[TEXT], name[TEXT];
} Camera;

static const char *device(Camera *c) { return c->path + strlen("v4l2:"); }

/// Makes ours or takes it away.
static void settle(Camera *c) {
    if (c->node && c->other) {
        pw_core_destroy(c->core, c->node);
        c->node = NULL;
    } else if (!c->node && !c->other) {
        struct pw_properties *p = pw_properties_new("factory.name", "api.v4l2.source", "api.v4l2.path", device(c), PW_KEY_OBJECT_PATH, c->path, PW_KEY_NODE_NAME, NAME, PW_KEY_NODE_DESCRIPTION, c->name,
            PW_KEY_MEDIA_CLASS, "Video/Source", PW_KEY_MEDIA_ROLE, "Camera", NULL);
        c->node = pw_core_create_object(c->core, "spa-node-factory", PW_TYPE_INTERFACE_Node, PW_VERSION_NODE, &p->dict, 0);
        pw_properties_free(p);
    }
}

static void on_global(void *data, uint32_t id, uint32_t permissions, const char *type, uint32_t version, const struct spa_dict *props) {
    Camera *c = data;
    if (!props || !spa_streq(type, PW_TYPE_INTERFACE_Node) || !spa_streq(spa_dict_lookup(props, PW_KEY_MEDIA_CLASS), "Video/Source")) return;
    if (!spa_streq(spa_dict_lookup(props, PW_KEY_OBJECT_PATH), c->path) || spa_streq(spa_dict_lookup(props, PW_KEY_NODE_NAME), NAME)) return;
    c->other = id;
    // Before the first answer nothing is settled yet.
    if (c->node) settle(c);
}

static void on_gone(void *data, uint32_t id) {
    Camera *c = data;
    if (id != c->other) return;
    c->other = 0;
    settle(c);
}

/// All that there was is known now.
static void on_answer(void *data, uint32_t id, int seq) {
    if (id == PW_ID_CORE) settle(data);
}

static const struct pw_registry_events registry_events = { PW_VERSION_REGISTRY_EVENTS, .global = on_global, .global_remove = on_gone };
static const struct pw_core_events core_events = { PW_VERSION_CORE_EVENTS, .done = on_answer };

void bloodcam_pipewire_hide(uint64_t handle) {
    Camera *c = (Camera *)handle;
    if (!c) return;
    if (c->loop) pw_thread_loop_stop(c->loop);
    // With the connection goes the node.
    if (c->context) pw_context_destroy(c->context);
    if (c->loop) pw_thread_loop_destroy(c->loop);
    free(c);
}

/// Answers 0 if PipeWire is not there. If it goes away later, nothing has to be done: WirePlumber goes with it, and
/// when it comes back it sees that this is a camera.
uint64_t bloodcam_pipewire_show(const char *path, uint64_t path_length, const char *name, uint64_t name_length) {
    pw_init(NULL, NULL);
    Camera *c = calloc(1, sizeof(Camera));
    snprintf(c->path, TEXT, "v4l2:%.*s", (int)path_length, path);
    snprintf(c->name, TEXT, "%.*s", (int)name_length, name);
    c->loop = pw_thread_loop_new(NAME, NULL);
    c->context = c->loop ? pw_context_new(pw_thread_loop_get_loop(c->loop), NULL, 0) : NULL;
    c->core = c->context ? pw_context_connect(c->context, NULL, 0) : NULL;
    if (!c->core) {
        bloodcam_pipewire_hide((uint64_t)c);
        return 0;
    }
    pw_core_add_listener(c->core, &c->core_hook, &core_events, c);
    c->registry = pw_core_get_registry(c->core, PW_VERSION_REGISTRY, 0);
    pw_registry_add_listener(c->registry, &c->registry_hook, &registry_events, c);
    pw_core_sync(c->core, PW_ID_CORE, 0);
    pw_thread_loop_start(c->loop);
    return (uint64_t)c;
}
