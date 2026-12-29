/// Runs a model on an NPU of Intel, through Level Zero and the compiler that its driver has inside.
///
/// It is C so that the compiler checks each struct and each call against the header of Level Zero: in Blood
/// they would be written by hand. The loader is opened by name, so that the program also runs on computers
/// without it.
#define _GNU_SOURCE
#include <dlfcn.h>
#include <level_zero/ze_api.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ZE(f) ((__typeof__(&f))dlsym(npu->loader, #f))

/// What this file uses of `ze_graph_ext.h`, which only comes with the source of the driver.
typedef struct {
    uint32_t kind;
    void *next;
    uint32_t version;
    uint32_t compiler;
    uint32_t formats, opset;
} DeviceInfo;
typedef struct {
    uint32_t kind;
    void *next;
    uint32_t format;
    size_t size;
    const uint8_t *model;
    const char *flags;
} ModelDesc;
typedef struct {
    ze_result_t (*create)(ze_context_handle_t, ze_device_handle_t, const ModelDesc *, void **);
    ze_result_t (*destroy)(void *);
    void *properties[2];
    ze_result_t (*set)(void *, uint32_t, const void *);
    ze_result_t (*prepare)(ze_command_list_handle_t, void *, ze_event_handle_t, uint32_t, ze_event_handle_t *);
    ze_result_t (*execute)(ze_command_list_handle_t, void *, void *, ze_event_handle_t, uint32_t, ze_event_handle_t *);
    void *binary;
    ze_result_t (*device)(ze_device_handle_t, DeviceInfo *);
} Models;

#define MOST 16

typedef struct {
    void *loader;
    ze_context_handle_t context;
    ze_command_queue_handle_t queue;
    /// To prepare the model, and to run it with the states in one place and in the other.
    ze_command_list_handle_t lists[3];
    Models *models;
    void *model;
    /// The memory of each argument: what goes in, and then what comes out.
    void *memory[MOST];
    uint32_t turn;
} Npu;

void bloodcam_npu_close(uint64_t handle) {
    Npu *npu = (Npu *)handle;
    if (!npu) return;
    for (int i = 0; i < 3; i++)
        if (npu->lists[i]) ZE(zeCommandListDestroy)(npu->lists[i]);
    if (npu->model) npu->models->destroy(npu->model);
    for (int i = 0; i < MOST; i++)
        if (npu->memory[i]) ZE(zeMemFree)(npu->context, npu->memory[i]);
    if (npu->queue) ZE(zeCommandQueueDestroy)(npu->queue);
    if (npu->context) ZE(zeContextDestroy)(npu->context);
    if (npu->loader) dlclose(npu->loader);
    free(npu);
}

/// Opens the first NPU that there is. Answers 0 when it did.
static ze_result_t find(Npu *npu, ze_driver_handle_t *driver, ze_device_handle_t *device) {
    npu->loader = dlopen("libze_loader.so.1", RTLD_NOW);
    if (!npu->loader || !ZE(zeInitDrivers)) return ZE_RESULT_ERROR_UNINITIALIZED;
    ze_init_driver_type_desc_t only = { ZE_STRUCTURE_TYPE_INIT_DRIVER_TYPE_DESC, NULL, ZE_INIT_DRIVER_TYPE_FLAG_NPU };
    uint32_t one = 1;
    ze_result_t r = ZE(zeInitDrivers)(&one, driver, &only);
    if (r || !one) return ZE_RESULT_ERROR_UNINITIALIZED;
    return ZE(zeDeviceGet)(*driver, &one, device);
}

/// Leaves in `name` how the NPU is called, and in `file` the file of its driver. Answers 0 if there is none.
///
/// The name of that file has the version. What the driver says is the day on which somebody built it,
/// and Nix makes that one always the same.
uint32_t bloodcam_npu_name(char *name, char *file) {
    Npu here = { 0 }, *npu = &here;
    ze_driver_handle_t driver;
    ze_device_handle_t device;
    ze_device_properties_t about = { ZE_STRUCTURE_TYPE_DEVICE_PROPERTIES };
    Dl_info where;
    if (find(npu, &driver, &device) || ZE(zeDeviceGetProperties)(device, &about)) return 0;
    if (ZE(zeDriverGetExtensionFunctionAddress)(driver, "ZE_extension_graph", (void **)&npu->models)) return 0;
    memcpy(name, about.name, ZE_MAX_DEVICE_NAME);
    char *path = dladdr((void *)npu->models->create, &where) ? realpath(where.dli_fname, NULL) : NULL;
    if (path) snprintf(file, 256, "%s", strrchr(path, '/') + 1);
    free(path);
    return 1;
}

#define TRY(call, what) do { ze_result_t r = (call); if (r) { snprintf(why, 256, "%s: error 0x%x", what, r); bloodcam_npu_close((uint64_t)npu); return 0; } } while (0)

/// Compiles the model of OpenVINO that `xml` and `weights` are. `sizes` are the bytes of the `ins`
/// arguments that go in and of those that come out. The last `states` of each are the same ones: what
/// comes out of a run goes in the next one, without a copy. Leaves in `why` what went wrong.
uint64_t bloodcam_npu_open(const char *xml, uint64_t xml_size, const uint8_t *weights, uint64_t weights_size, const uint64_t *sizes, uint32_t count, uint32_t ins, uint32_t states, char *why) {
    Npu *npu = calloc(1, sizeof(Npu));
    ze_driver_handle_t driver;
    ze_device_handle_t device;
    TRY(find(npu, &driver, &device), "there is no NPU with a driver of Level Zero");
    TRY(ZE(zeDriverGetExtensionFunctionAddress)(driver, "ZE_extension_graph", (void **)&npu->models), "the driver cannot run models");
    TRY(ZE(zeContextCreate)(driver, &(ze_context_desc_t){ ZE_STRUCTURE_TYPE_CONTEXT_DESC }, &npu->context), "opening the NPU");

    DeviceInfo info = { 1 };
    TRY(npu->models->device(device, &info), "opening the NPU");
    // The version of the compiler, the number of parts, and each part after its size.
    uint32_t parts = 2;
    size_t size = 24 + xml_size + weights_size;
    uint8_t *whole = malloc(size);
    memcpy(whole, &info.compiler, 4);
    memcpy(whole + 4, &parts, 4);
    memcpy(whole + 8, &xml_size, 8);
    memcpy(whole + 16, xml, xml_size);
    memcpy(whole + 16 + xml_size, &weights_size, 8);
    memcpy(whole + 24 + xml_size, weights, weights_size);
    ze_result_t made = npu->models->create(npu->context, device, &(ModelDesc){ 2, NULL, 2, size, whole, "--config PERFORMANCE_HINT=\"LATENCY\"" }, &npu->model);
    free(whole);
    TRY(made, "compiling the model for the NPU");

    for (uint32_t i = 0; i < count; i++) {
        TRY(ZE(zeMemAllocHost)(npu->context, &(ze_host_mem_alloc_desc_t){ ZE_STRUCTURE_TYPE_HOST_MEM_ALLOC_DESC }, sizes[i], 4096, &npu->memory[i]), "asking for memory of the NPU");
        memset(npu->memory[i], 0, sizes[i]);
    }
    TRY(ZE(zeCommandQueueCreate)(npu->context, device, &(ze_command_queue_desc_t){ ZE_STRUCTURE_TYPE_COMMAND_QUEUE_DESC }, &npu->queue), "opening the NPU");
    for (int l = 0; l < 3; l++) {
        TRY(ZE(zeCommandListCreate)(npu->context, device, &(ze_command_list_desc_t){ ZE_STRUCTURE_TYPE_COMMAND_LIST_DESC }, &npu->lists[l]), "opening the NPU");
        for (uint32_t i = 0; l && i < count; i++) {
            uint32_t from = i;
            if (l == 2 && i < ins && i + states >= ins) from = i - ins + count;
            if (l == 2 && i + states >= count) from = i - count + ins;
            TRY(npu->models->set(npu->model, i, npu->memory[from]), "giving memory to the model");
        }
        TRY(l ? npu->models->execute(npu->lists[l], npu->model, NULL, NULL, 0, NULL) : npu->models->prepare(npu->lists[l], npu->model, NULL, 0, NULL), "preparing the model");
        TRY(ZE(zeCommandListClose)(npu->lists[l]), "preparing the model");
    }
    TRY(ZE(zeCommandQueueExecuteCommandLists)(npu->queue, 1, &npu->lists[0], NULL), "preparing the model");
    TRY(ZE(zeCommandQueueSynchronize)(npu->queue, UINT64_MAX), "preparing the model");
    return (uint64_t)npu;
}

uint64_t bloodcam_npu_memory(uint64_t handle, uint32_t argument) { return (uint64_t)((Npu *)handle)->memory[argument]; }

/// Runs the model and waits for it.
int32_t bloodcam_npu_run(uint64_t handle) {
    Npu *npu = (Npu *)handle;
    ze_result_t r = ZE(zeCommandQueueExecuteCommandLists)(npu->queue, 1, &npu->lists[1 + npu->turn], NULL);
    npu->turn ^= 1;
    return r ? r : ZE(zeCommandQueueSynchronize)(npu->queue, UINT64_MAX);
}
