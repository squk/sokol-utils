#if defined(SOKOL_IMPL) && !defined(SOKOL_GFX_UTILS_IMPL)
#define SOKOL_GFX_UTILS_IMPL
#endif
#ifndef SOKOL_GFX_UTILS_INCLUDED
#define SOKOL_GFX_UTILS_INCLUDED

/*
    sokol_gfx_utils.h -- readback support for sokol_gfx.h

    Project URL: https://github.com/floooh/sokol

    Include this header *after* the sokol_gfx.h implementation to access
    internal state.

    Do this:
        #define SOKOL_IMPL or
        #define SOKOL_GFX_UTILS_IMPL
    before you include this file in *one* C or C++ file to create the
    implementation.
*/

#if !defined(SOKOL_GFX_INCLUDED)
#error "Please include sokol_gfx.h before sokol_gfx_utils.h"
#endif

#if defined(SOKOL_API_DECL) && !defined(SOKOL_GFX_UTILS_API_DECL)
#define SOKOL_GFX_UTILS_API_DECL SOKOL_API_DECL
#endif
#ifndef SOKOL_GFX_UTILS_API_DECL
#define SOKOL_GFX_UTILS_API_DECL extern
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* Indirect draw and dispatch come from upstream sokol_gfx (usage.indirect_buffer,
   sg_draw_indirect, sg_dispatch_indirect), which tracks its own barriers.
   This is a full memory barrier for work upstream does not track. Call it
   outside a render pass; inside a compute pass it orders dispatches. */
SOKOL_GFX_UTILS_API_DECL void sg_indirect_barrier(void);

/* Returns true when the active backend runs GPU-count indirect draws natively. */
SOKOL_GFX_UTILS_API_DECL bool sg_multi_draw_indirect_count_supported(void);

/* Submits up to max_draws indirect draws starting at args_offset, reading the
   draw count from count_buf at count_offset. Zero stride selects the packed
   command struct size. Callers must zero unused trailing slots. */
SOKOL_GFX_UTILS_API_DECL void sg_draw_indirect_count(sg_buffer args_buf, int args_offset, sg_buffer count_buf, int count_offset, int max_draws, int stride);

/*
    sg_readback_request
    Create a request to read back the pixels of an image.
    The image must be a regular image (not a swapchain image).
    Returns a handle to the request, or NULL if it failed.
*/
SOKOL_GFX_UTILS_API_DECL void* sg_readback_request(sg_image img);

/*
    sg_readback_is_ready
    Returns true if the readback request has completed and data is ready to be copied.
*/
SOKOL_GFX_UTILS_API_DECL bool sg_readback_is_ready(void* request);

/*
    sg_readback_wait
    Synchronously wait until the readback request has completed.
*/
SOKOL_GFX_UTILS_API_DECL void sg_readback_wait(void* request);

/*
    sg_readback_copy_data
    Copies the readback data into the provided buffer.
    The buffer must be large enough to hold width * height * 4 bytes (for RGBA8).
    This function should only be called if sg_readback_is_ready returns true.
*/
SOKOL_GFX_UTILS_API_DECL void sg_readback_copy_data(void* request, void* out_pixels);

/*
    sg_readback_destroy
    Frees the resources associated with a readback request.
*/
SOKOL_GFX_UTILS_API_DECL void sg_readback_destroy(void* request);

/* Queues an async copy of [offset, offset + size) from a buffer outside passes. */
SOKOL_GFX_UTILS_API_DECL void* sg_buffer_readback_request(sg_buffer buf, int offset, int size);

/* Returns true once the queued buffer copy finishes on the GPU. */
SOKOL_GFX_UTILS_API_DECL bool sg_buffer_readback_is_ready(void* request);

/* Waits until the queued buffer copy finishes on the GPU. */
SOKOL_GFX_UTILS_API_DECL void sg_buffer_readback_wait(void* request);

/* Copies readback bytes into out_data after the request is ready. */
SOKOL_GFX_UTILS_API_DECL void sg_buffer_readback_copy_data(void* request, void* out_data);

/* Frees the buffer readback request and its staging resources. */
SOKOL_GFX_UTILS_API_DECL void sg_buffer_readback_destroy(void* request);

/*
    Asynchronous GPU durations for labeled sg_pass bodies, plus a "Frame"
    result for the frame. Vulkan measures the render command buffer (staging
    uploads use a separate command buffer); D3D11 measures from the first pass
    through commit. Metal measures the command buffer. Metal stage-boundary
    counters are optional; unsupported devices report only "Frame". Render timings measure
    the union of vertex/fragment stage intervals, excluding the scheduling gap
    between stages. Different passes may overlap: their sum is not frame time.
    Results are reported only after the command buffer has completed.
*/
#define SG_GPU_PASS_TIMING_MAX_PASSES (256)
#define SG_GPU_PASS_TIMING_LABEL_SIZE (96)

typedef struct sg_gpu_pass_timing {
    char label[SG_GPU_PASS_TIMING_LABEL_SIZE];
    uint64_t frame_index;
    double milliseconds;
    /* Pass start and end in nanoseconds on the clock that
       sg_gpu_pass_timings_clock_ns() reads. Zero when the backend cannot place
       the pass on that clock, and always zero for the "Frame" entry.
       end_ns - begin_ns equals milliseconds, so a pass whose vertex and
       fragment stages run apart still reports only its own work. */
    uint64_t begin_ns;
    uint64_t end_ns;
} sg_gpu_pass_timing;

/* Requires a valid sg context and SOKOL_TRACE_HOOKS in the implementation.
   Install timing before other sg_trace_hooks users are initialized. */
SOKOL_GFX_UTILS_API_DECL bool sg_gpu_pass_timings_setup(void);

/* Release timing resources after sg_shutdown has drained in-flight work. */
SOKOL_GFX_UTILS_API_DECL void sg_gpu_pass_timings_shutdown(void);

/* Enable or disable recording. Unsupported backends remain disabled. */
SOKOL_GFX_UTILS_API_DECL void sg_gpu_pass_timings_set_enabled(bool enabled);

/* Returns true when the active backend supports asynchronous GPU timestamps. */
SOKOL_GFX_UTILS_API_DECL bool sg_gpu_pass_timings_supported(void);

/*
    Copies and consumes the oldest completed GPU frame. This function never
    waits for the GPU. Returns the number of copied timings, starting with
    "Frame" when available. Allow MAX_PASSES + 1 entries to receive all results.
*/
SOKOL_GFX_UTILS_API_DECL int sg_gpu_pass_timings_poll(sg_gpu_pass_timing* timings, int max_timings);

/* Reads the clock behind sg_gpu_pass_timing.begin_ns and end_ns, in
   nanoseconds. Returns 0 when the backend does not support it. Callers pair
   one reading with their own profiler clock to place pass timings on it. */
SOKOL_GFX_UTILS_API_DECL uint64_t sg_gpu_pass_timings_clock_ns(void);

#if defined(SOKOL_METAL)
/* Metal pipeline compiles; see the comment in the implementation. Call on the
   thread that calls sg_make_pipeline. */

/* Lets render pipeline creates on this thread compile in the background. */
SOKOL_GFX_UTILS_API_DECL void sgu_mtl_set_pipeline_async(bool allowed);
/* True when the last render pipeline create on this thread started a background compile. */
SOKOL_GFX_UTILS_API_DECL bool sgu_mtl_pipeline_create_pending(void);
/* Hands over archive bytes saved by an earlier run. Call right after sg_setup, before the
   first pipeline; once the archive exists the bytes are ignored. Copies the bytes. */
SOKOL_GFX_UTILS_API_DECL void sgu_mtl_set_pipeline_cache_data(const void* data, size_t size);
/* Returns the archive's size in bytes; copies up to capacity bytes when out is not null.
   Pass null first to size, then call again to copy; the bytes are serialized once per pair. 0 on failure. */
SOKOL_GFX_UTILS_API_DECL size_t sgu_mtl_get_pipeline_cache_data(void* out, size_t capacity);
/* Writes device name, OS version and registry id, joined with '|', as a C string.
   Returns its length, or 0 without a device. Pass null to size. */
SOKOL_GFX_UTILS_API_DECL int sgu_mtl_pipeline_cache_identity(char* out, size_t capacity);
/* Waits for queued archive adds, then releases the archive and its queue. Call after the last
   sgu_mtl_get_pipeline_cache_data and before sg_shutdown. */
SOKOL_GFX_UTILS_API_DECL void sgu_mtl_shutdown_pipeline_cache(void);
#endif

/* Native receipts for sg_commit_tracked. These APIs run on the graphics
   context's owning thread, outside passes. A receipt covers preceding work
   submitted by this tracked commit on Sokol's queue/context; it does not prove
   rendered output validity or completion on other queues.

   A null receipt, expired device generation or unavailable tracking reports
   UNKNOWN. Destroying a pending receipt never waits: internal ownership lasts
   until its marker finishes or explicit shutdown. Do not query a destroyed
   receipt. Call sg_shutdown_submission_receipts before sg_shutdown or switching
   graphics backends; surviving public receipts then report UNKNOWN and may be
   destroyed through a later backend dispatcher. */
typedef struct sg_submission_receipt_t* sg_submission_receipt;
typedef enum sg_submission_status {
    SG_SUBMISSION_UNKNOWN,
    SG_SUBMISSION_PENDING,
    SG_SUBMISSION_COMPLETE,
    SG_SUBMISSION_FAILED
} sg_submission_status;
SOKOL_GFX_UTILS_API_DECL bool sg_submission_completion_supported(void);
/* Commits even when optional receipt allocation/marker creation is unavailable.
   Polls issue no waits. Explicit shutdown may wait on Vulkan. */
SOKOL_GFX_UTILS_API_DECL sg_submission_receipt sg_commit_tracked(void);
SOKOL_GFX_UTILS_API_DECL sg_submission_status sg_query_submission_receipt(sg_submission_receipt receipt);
SOKOL_GFX_UTILS_API_DECL void sg_destroy_submission_receipt(sg_submission_receipt receipt);
/* False leaves Vulkan receipts intact: retry before graphics teardown. */
SOKOL_GFX_UTILS_API_DECL bool sg_shutdown_submission_receipts(void);

/* Submits the commands recorded so far this frame and lets the next pass start
   a new command buffer, as Unreal flushes the command list between path tracing
   dispatches (r.PathTracing.FlushDispatch, PathTracing.cpp:291-299). On Metal
   the GPU watchdog limits each command buffer, so heavy work split across
   buffers no longer times out the whole frame. Call outside passes. A split
   takes no frame slot and never waits for the GPU: the frame keeps its uniform
   ring slot and frame index, and sg_commit still ends it. Its receipt completes
   after every buffer before it, since one queue runs them in order. Metal and
   Vulkan submit the command buffer, WebGPU the command encoder; D3D11 and GL
   flush the driver queue. A failed split buffer on Metal is logged when a later
   flush or tracked commit polls it. Returns false on a backend that cannot
   split. */
SOKOL_GFX_UTILS_API_DECL bool sg_flush_commands(void);

/*
    Acceleration structures and ray queries for compute shaders.

    A bottom-level structure (BLAS) holds one triangle mesh. A top-level
    structure (TLAS) holds instances of BLASes, each with a transform, an id
    and a mask. A compute shader traces rays against a TLAS with ray queries.
    Vulkan uses VK_KHR_acceleration_structure and VK_KHR_ray_query. Metal uses
    MTLAccelerationStructure. D3D11, WebGPU and GL report no support. Sokol has
    no D3D12 backend: on Windows, ray queries go through Vulkan.

    Contract:
    - Call from the thread that owns the sokol_gfx context. Calls that record
      GPU work (build, refit) run outside passes, in the frame's command order.
      A build must be recorded before the compute pass that reads it. Vulkan
      builds end with a barrier for later passes. Metal orders encoders.
    - Vertex and index data come from sg_buffer objects made with
      sg_make_accel_input_buffer. A TLAS takes its instances from a CPU array
      at each build. A BLAS stores the sg_buffer ids and reads the buffers
      again at every build or refit. Do not destroy those buffers while a build
      that reads them can still be recorded.
    - Input buffers may be streamed: make them with usage.write_unsealed,
      fill them with sg_write_buffer_unsealed (or copies) and call
      sg_seal_buffer. sg_make_blas, sg_build_blas and sg_refit_blas refuse a
      buffer that is not sealed yet.
    - sg_make_blas reads the buffers to size the structure, so both must be
      valid (sealed) when it runs. Index values are not range checked:
      an index at or above vertex_count reads past the vertex data on the GPU.
    - The caller owns each sg_accel and frees it with sg_destroy_accel. A TLAS
      holds a reference to each BLAS in its desc. A BLAS destroyed earlier
      lives until its last TLAS is destroyed. Destruction is deferred until the
      GPU finished the frames that can use the structure. Destroy every
      sg_accel before sg_accel_shutdown: afterwards sg_destroy_accel does
      nothing.
    - sg_make_blas and sg_make_tlas allocate memory but record no commands.
      The structure is empty until built. Both return NULL when the structure
      exceeds a device limit (Vulkan: maxPrimitiveCount, maxInstanceCount).
    - A TLAS takes one build or refit per frame.
    - Refit keeps topology and updates positions or transforms in place. It
      needs allow_update. After a BLAS changes, refit or rebuild each TLAS
      that uses it.
    - Builds share one scratch buffer per frame in flight. It only grows.
    - Compaction is not supported.
    - Call sg_accel_shutdown after sg_shutdown, while the native device exists.

    Vulkan device setup. sokol_gfx does not create the VkDevice, the
    application does. It must enable, in addition to what sokol_gfx needs:
      extensions: VK_KHR_acceleration_structure, VK_KHR_ray_query,
                  VK_KHR_deferred_host_operations
      features:   VkPhysicalDeviceAccelerationStructureFeaturesKHR::accelerationStructure
                  VkPhysicalDeviceRayQueryFeaturesKHR::rayQuery
                  bufferDeviceAddress (sokol_gfx already requires it)
    sg_ray_query_supported checks that the GPU lists the three extensions,
    offers the two features, and that the entry points load. It cannot see what
    the application enabled: an application that enables only what the GPU
    offers makes "offered" and "enabled" the same. A device created without
    them while the GPU offers them is a caller error.

    Binding. sokol_gfx has no acceleration structure bind slot type. sokol-slang
    reflects acceleration structures of compute shaders as a separate slot
    namespace 0..SG_ACCEL_MAX_SLOTS-1 (ShaderReflection acceleration_structure_slot)
    and writes the native index of each slot per shader (msl_buffer_n and
    spirv_set1_binding_n of its reflection data). The runtime assumes no index:
    pass those numbers in an sg_accel_layout_desc to sg_make_shader_accel, which
    records them per shader until the shader is destroyed. sg_accel_bind uses
    the recorded numbers.
    sg_make_shader_accel logs and returns an invalid shader when:
    - a slot is repeated or not below SG_ACCEL_MAX_SLOTS, or num_slots is out of
      range;
    - Metal: an msl_buffer_n is below SG_MAX_UNIFORMBLOCK_BINDSLOTS (sokol_gfx
      keeps the uniform buffer bound there for the whole pass), above 30,
      repeated, or equal to the msl_buffer_n of a uniform block or storage
      buffer of the shader;
    - Vulkan: a vk_binding_n is negative, repeated, or equal to the binding of a
      view or sampler of the shader. It must also be at least
      SG_MAX_VIEW_BINDSLOTS + SG_MAX_SAMPLER_BINDSLOTS of the sokol_gfx.h that
      this header is built with. A smaller number means the shader compiler
      and the runtime were built against different sokol_gfx.h versions; the
      error names both numbers.
    This header targets current sokol_gfx.h internals, not older sokol versions.
    - Metal: sg_accel_bind(tlas, slot) sets the structure at the recorded
      [[buffer(n)]] on the compute encoder and marks the TLAS and its BLASes
      resident. Metal keeps no binding across encoders: call it in every
      compute pass that traces.
    - Vulkan: sokol_gfx builds the set 1 layout without that binding, so the
      shader must come from sg_make_shader_accel. It adds the recorded
      bindings to the layout.
      sg_accel_bind writes the TLAS descriptor into a descriptor buffer chunk:
      * For a shader without views and samplers it allocates and binds its own
        chunk, so no sg_apply_bindings is needed.
      * Otherwise it writes into the chunk that the last sg_apply_bindings
        recorded, which it finds as the last allocation in sokol's descriptor
        buffer. No sg_dispatch or sg_apply_uniforms may sit between
        sg_apply_bindings and sg_accel_bind, and a failed sg_apply_bindings
        makes sg_accel_bind return false.
    Call sg_accel_bind in a compute pass after sg_apply_pipeline and
    sg_apply_bindings, and on Vulkan again after every later sg_apply_bindings:
    that call starts a new descriptor chunk without the TLAS.
*/
typedef struct sg_accel_t* sg_accel;

typedef enum sg_accel_index_format {
    SG_ACCEL_INDEXFORMAT_NONE,      /* triangle list from vertices, vertex_count % 3 == 0 */
    SG_ACCEL_INDEXFORMAT_UINT16,
    SG_ACCEL_INDEXFORMAT_UINT32
} sg_accel_index_format;

/* Vertices are float3 positions. Offsets and strides are in bytes. Vertex
   offset and stride are multiples of four. The index offset is a multiple of
   the index size (2 or 4). The buffers must come from
   sg_make_accel_input_buffer and be valid when sg_make_blas runs. */
typedef struct sg_blas_geometry {
    sg_buffer vertex_buffer;
    int vertex_offset;
    int vertex_stride;      /* at least 12 */
    int vertex_count;
    sg_buffer index_buffer; /* unused when index_format is NONE */
    int index_offset;
    sg_accel_index_format index_format;
    int index_count;        /* multiple of 3 */
    bool opaque;            /* skip any-hit tests for this geometry */
} sg_blas_geometry;

typedef struct sg_blas_desc {
    sg_buffer vertex_buffer;
    int vertex_offset;
    int vertex_stride;      /* at least 12 */
    int vertex_count;
    sg_buffer index_buffer; /* unused when index_format is NONE */
    int index_offset;
    sg_accel_index_format index_format;
    int index_count;        /* multiple of 3 */
    bool opaque;            /* skip any-hit tests for every triangle */
    const sg_blas_geometry* geometries; /* optional: geometry_count > 0 overrides the single-geometry fields above */
    int geometry_count;
    bool allow_update;      /* permit sg_refit_blas */
    const char* label;
} sg_blas_desc;

/* The TLAS holds up to max_instances instances of the listed BLASes. */
typedef struct sg_tlas_desc {
    const sg_accel* blas;
    int blas_count;
    int max_instances;
    bool allow_update;      /* permit sg_refit_tlas */
    const char* label;
} sg_tlas_desc;

#define SG_ACCEL_INSTANCE_OPAQUE (1)    /* treat all geometry of the instance as opaque */
#define SG_ACCEL_INSTANCE_NO_CULL (2)   /* disable triangle facing culling */

typedef struct sg_accel_instance {
    float transform[12];    /* row-major 3x4 object-to-world matrix */
    uint32_t id;            /* low 24 bits only */
    uint8_t mask;           /* ray mask, 8 bits. Zero never matches a ray: set 0xFF to hit always */
    uint8_t flags;          /* SG_ACCEL_INSTANCE_* */
    int blas_index;         /* index into sg_tlas_desc.blas */
} sg_accel_instance;

/* 64-byte GPU-friendly instance record for sg_build_tlas_from_buffer and
   sg_refit_tlas_from_buffer (matches std430 / Slang StructuredBuffer layout).
   Setting mask == 0 or blas_index >= blas_count emits an inactive instance so
   GPU culling shaders can disable culled slots in place. */
typedef struct sg_gpu_accel_instance {
    float transform[12];    /* row-major 3x4 object-to-world matrix */
    uint32_t id;            /* low 24 bits: InstanceID() */
    uint32_t mask;          /* low 8 bits: ray mask (0 disables the instance) */
    uint32_t flags;         /* SG_ACCEL_INSTANCE_* */
    uint32_t blas_index;    /* index into sg_tlas_desc.blas */
} sg_gpu_accel_instance;

/* Vulkan: true when the GPU lists and offers what the contract above names.
   The application must have enabled it. */
SOKOL_GFX_UTILS_API_DECL bool sg_ray_query_supported(void);
/* Needs usage.storage_buffer, returns an invalid
   buffer when ray queries are unsupported. On Vulkan the buffer also gets
   build-input usage. usage.write_unsealed is accepted without initial data:
   the buffer then starts UNSEALED, as from sg_make_buffer, and is ready for a
   BLAS after sg_seal_buffer. The caller destroys it with sg_destroy_buffer. */
SOKOL_GFX_UTILS_API_DECL sg_buffer sg_make_accel_input_buffer(const sg_buffer_desc* desc);
/* Return NULL on failure. */
SOKOL_GFX_UTILS_API_DECL sg_accel sg_make_blas(const sg_blas_desc* desc);
SOKOL_GFX_UTILS_API_DECL sg_accel sg_make_tlas(const sg_tlas_desc* desc);
SOKOL_GFX_UTILS_API_DECL void sg_destroy_accel(sg_accel accel);
/* Record a build or refit. Return false when nothing was recorded. A TLAS
   build needs every referenced BLAS built. Refit of a TLAS keeps the instance
   count of its last build. */
SOKOL_GFX_UTILS_API_DECL bool sg_build_blas(sg_accel blas);
SOKOL_GFX_UTILS_API_DECL bool sg_refit_blas(sg_accel blas);
/* Points a BLAS geometry at another vertex buffer for its next build or refit.
   Stride, vertex count and topology stay, so a refit may follow: Unreal patches
   each skinned segment's vertex buffer to the skin cache's current output, then
   refits (SkeletalRenderGPUSkin.cpp:1372-1387). The buffer must come from
   sg_make_accel_input_buffer, be sealed and hold every vertex from
   vertex_offset. Returns false and keeps the old buffer otherwise. */
SOKOL_GFX_UTILS_API_DECL bool sg_blas_set_geometry_vertex_buffer(sg_accel blas, int geometry_index, sg_buffer vertex_buffer, int vertex_offset);
SOKOL_GFX_UTILS_API_DECL bool sg_blas_set_vertex_buffer(sg_accel blas, sg_buffer vertex_buffer, int vertex_offset);
SOKOL_GFX_UTILS_API_DECL bool sg_build_tlas(sg_accel tlas, const sg_accel_instance* instances, int count);
SOKOL_GFX_UTILS_API_DECL bool sg_refit_tlas(sg_accel tlas, const sg_accel_instance* instances, int count);
/* Converts count sg_gpu_accel_instance records on the GPU from instance_buffer
   (16-byte aligned instance_offset, created with usage.storage_buffer) into
   backend-native instance descriptors and builds or refits tlas. Every BLAS in
   tlas must be built. Outside passes only. */
SOKOL_GFX_UTILS_API_DECL bool sg_build_tlas_from_buffer(sg_accel tlas, sg_buffer instance_buffer, int instance_offset, int count);
SOKOL_GFX_UTILS_API_DECL bool sg_refit_tlas_from_buffer(sg_accel tlas, sg_buffer instance_buffer, int instance_offset, int count);
SOKOL_GFX_UTILS_API_DECL bool sg_accel_built(sg_accel accel);
#define SG_ACCEL_MAX_SLOTS (4)

/* Where one acceleration structure slot sits in a shader. The shader compiler
   decides these numbers and writes them into its reflection data. Pass them
   unchanged. Set the field of a backend the shader does not target to -1. */
typedef struct sg_accel_slot_layout {
    uint8_t slot;       /* acceleration structure slot index, < SG_ACCEL_MAX_SLOTS */
    int msl_buffer_n;   /* Metal: [[buffer(n)]] index the shader reads the structure from; -1 when unused */
    int vk_binding_n;   /* Vulkan: binding number in descriptor set 1; -1 when unused */
} sg_accel_slot_layout;

typedef struct sg_accel_layout_desc {
    int num_slots;      /* 0..SG_ACCEL_MAX_SLOTS */
    sg_accel_slot_layout slots[SG_ACCEL_MAX_SLOTS];
} sg_accel_layout_desc;

/* Like sg_make_shader. layout lists the acceleration structure slots the
   compute shader uses (NULL means none). On failure it logs the cause through
   the sokol logger and returns an invalid shader. See the Binding contract
   above for the checks. The layout is copied. */
SOKOL_GFX_UTILS_API_DECL sg_shader sg_make_shader_accel(const sg_shader_desc* desc, const sg_accel_layout_desc* layout);
/* slot is 0..SG_ACCEL_MAX_SLOTS-1. Returns false outside a compute pass, when
   the TLAS is not built, when the shader was not made for this slot with
   sg_make_shader_accel, or (Vulkan) when the last sg_apply_bindings failed. */
SOKOL_GFX_UTILS_API_DECL bool sg_accel_bind(sg_accel tlas, int slot);
SOKOL_GFX_UTILS_API_DECL void sg_accel_shutdown(void);

/*
    Storage images written by fragment shaders.

    sokol_gfx allows storage images only in compute shaders and compute passes.
    Per-pixel order-independent transparency writes a sample list from the
    translucent pixel shader through raster-ordered images (Unreal:
    Engine/Shaders/Private/OITCommon.ush, AddOITSample_MLAB). This section adds
    fragment-stage storage images to render passes. Metal, Vulkan and D3D11
    support it. WebGPU and GL report no support. Read-write storage buffers need
    none of this: sokol_gfx already binds them on the fragment stage.

    Raster order. The shader decides it, not the runtime: Slang lowers
    RasterizerOrderedTexture2D to a fragment shader interlock (SPIR-V
    FragmentShaderPixelInterlockEXT), and SPIRV-Cross turns that into
    [[raster_order_group(0)]] for Metal. sokol-slang reports such a program
    with layout "raster_ordered": true. Before using one, check
    sg_fragment_storage_raster_order_supported:
    - Metal: MTLDevice.rasterOrderGroupsSupported.
    - Vulkan: VK_EXT_fragment_shader_interlock with
      fragmentShaderPixelInterlock. The application must enable both when it
      creates the VkDevice.
    - D3D11: never. Rasterizer-ordered views need shader model 5.1 and
      ID3D11Device3; sokol-slang rejects raster-ordered programs for hlsl5.
    Without raster order, fragments of overlapping draws write in no fixed
    order; only atomics keep such writes well defined.

    Vulkan device setup. The application creates the VkDevice and must enable
    VkPhysicalDeviceFeatures::fragmentStoresAndAtomics, plus the interlock
    extension and feature above for raster-ordered shaders. As with ray
    queries, the queries see what the GPU offers, not what the application
    enabled.

    Binding. sokol-slang reflects fragment storage images as a separate slot
    namespace 0..SG_FRAGMENT_STORAGE_MAX_SLOTS-1 (layout
    "fragment_storage_images") with the native index of each slot:
    msl_texture_n, spirv_set1_binding_n and hlsl_register_u_n. They are not in
    the sg_shader_desc,
    so sokol_gfx does not reject them. Pass the numbers unchanged in an
    sg_fragment_storage_layout_desc to sg_make_shader_fragment_storage, which
    records them per shader until the shader is destroyed.
    sg_make_shader_fragment_storage logs and returns an invalid shader when:
    - the shader is a compute shader, the backend has no support, a slot is
      repeated or not below SG_FRAGMENT_STORAGE_MAX_SLOTS, or num_slots is out
      of range;
    - Metal: an msl_texture_n is negative, above 127, repeated, or equal to the
      msl_texture_n of a fragment texture or storage image of the shader. Apple
      GPUs bind 128 textures per stage; sokol-slang places these slots at 32
      and up, past every sokol_gfx view index;
    - Vulkan: a vk_binding_n breaks the rules of sg_make_shader_accel above
      (negative, repeated, below SG_MAX_VIEW_BINDSLOTS +
      SG_MAX_SAMPLER_BINDSLOTS, or equal to a view or sampler binding);
    - D3D11: a hlsl_register_u_n is negative, repeated, not below
      sg_limits.d3d11_max_unordered_access_views (8 on feature level 11_0, 64
      on 11_1), or equal to the hlsl_register_u_n of a fragment storage buffer
      or storage image of the shader. Pixel shader UAVs share the output merger
      slots with the render targets; sokol-slang places these slots at u4..u7,
      the top of the eight that every D3D11 device has.

    Image state. Storage image views come from sg_make_view with .storage_image
    and an image made with usage.storage_image. Formats follow the backend's
    storage image rules (Metal: MTLReadWriteTextureTier for read_write access).
    - Vulkan cannot change image layouts inside a render pass. Call
      sg_fragment_storage_begin(view) outside passes before every render pass
      that writes the image: it moves the image to GENERAL and makes earlier
      writes visible to fragment shaders, including writes of the previous
      render pass. Call sg_fragment_storage_end(view) outside passes after the
      last such pass: it makes fragment writes visible and returns the image to
      sokol_gfx's texture state, so later texture or compute use works. Between
      begin and end, do not bind the image through sokol_gfx in render passes.
    - Metal tracks hazards between encoders itself; begin and end only check
      the view. Inside one render pass, writes reach later draws in order only
      with raster order groups.
    - D3D11 orders UAV writes between draws itself. begin only checks the view;
      end unbinds the output merger's UAVs, so the image can be read as a
      texture without the runtime forcing the UAV off.

    Draw. Call sg_fragment_storage_bind in a render pass after sg_apply_pipeline
    and sg_apply_bindings, with a view for every slot the shader's layout
    lists, before sg_apply_uniforms and the draw. Call it again after every
    later sg_apply_bindings.
    - Metal: setFragmentTexture at the recorded index. sokol_gfx caches
      fragment textures by index, so the matching cache entry is cleared.
    - Vulkan: writes the storage image descriptors into the descriptor buffer
      chunk of the last sg_apply_bindings, found as in sg_accel_bind. A shader
      without sokol_gfx views and samplers gets a chunk of its own, bound at
      the graphics bind point.
    - D3D11: OMSetRenderTargetsAndUnorderedAccessViews keeps the render
      targets and sets the UAVs from the pipeline's color count up, as
      sg_apply_bindings does for fragment storage buffers: its UAVs stay, and
      each slot's view goes to its register. A register below the pipeline's
      color count fails the bind, since the render targets hold those slots.
    Call sg_fragment_storage_shutdown after sg_shutdown.
*/
#define SG_FRAGMENT_STORAGE_MAX_SLOTS (4)

/* Where one fragment storage image slot sits in a shader. The shader compiler
   decides these numbers and writes them into its reflection data. Set the
   field of a backend the shader does not target to -1. */
typedef struct sg_fragment_storage_slot_layout {
    uint8_t slot;       /* fragment storage slot index, < SG_FRAGMENT_STORAGE_MAX_SLOTS */
    int msl_texture_n;  /* Metal: [[texture(n)]] index of the fragment function; -1 when unused */
    int vk_binding_n;   /* Vulkan: binding number in descriptor set 1; -1 when unused */
    int hlsl_register_u_n; /* D3D11: pixel shader register(un); -1 when unused */
} sg_fragment_storage_slot_layout;

typedef struct sg_fragment_storage_layout_desc {
    int num_slots;      /* 0..SG_FRAGMENT_STORAGE_MAX_SLOTS */
    sg_fragment_storage_slot_layout slots[SG_FRAGMENT_STORAGE_MAX_SLOTS];
} sg_fragment_storage_layout_desc;

/* Storage image views by fragment storage slot. Slots the shader does not use
   stay SG_INVALID_ID. */
typedef struct sg_fragment_storage_bindings {
    sg_view images[SG_FRAGMENT_STORAGE_MAX_SLOTS];
} sg_fragment_storage_bindings;

/* Metal and D3D11: always. Vulkan: the GPU offers fragmentStoresAndAtomics. */
SOKOL_GFX_UTILS_API_DECL bool sg_fragment_storage_supported(void);
/* See Raster order above. False when sg_fragment_storage_supported is false. */
SOKOL_GFX_UTILS_API_DECL bool sg_fragment_storage_raster_order_supported(void);
/* Like sg_make_shader for a render shader. layout lists the fragment storage
   slots (NULL means none). The layout is copied. */
SOKOL_GFX_UTILS_API_DECL sg_shader sg_make_shader_fragment_storage(const sg_shader_desc* desc, const sg_fragment_storage_layout_desc* layout);
/* Outside passes. Return false when the view is not a valid storage image view
   or the backend has no support. */
SOKOL_GFX_UTILS_API_DECL bool sg_fragment_storage_begin(sg_view image);
SOKOL_GFX_UTILS_API_DECL bool sg_fragment_storage_end(sg_view image);
/* Returns false outside a render pass, when the current shader was not made
   with sg_make_shader_fragment_storage, when a slot of its layout has no valid
   storage image view, (Vulkan) when a view's image is not between
   sg_fragment_storage_begin and sg_fragment_storage_end, or when the last
   sg_apply_bindings failed. Binds nothing on failure. */
SOKOL_GFX_UTILS_API_DECL bool sg_fragment_storage_bind(const sg_fragment_storage_bindings* bindings);
SOKOL_GFX_UTILS_API_DECL void sg_fragment_storage_shutdown(void);

/*
    Bindless texture and sampler tables.

    sokol_gfx caps each shader stage at SG_MAX_VIEW_BINDSLOTS (32) views and
    SG_MAX_SAMPLER_BINDSLOTS (16) samplers. Ray-query shading and GPU-driven
    material passes index scene-wide texture and sampler heaps dynamically
    (Texture2D heap[], SamplerState samplers[]). sokol-slang reflects those
    runtime-sized arrays in a program-wide 0..SG_BINDLESS_MAX_SLOTS-1 slot
    namespace (layout "bindless_textures" and "bindless_samplers"):
    - Metal: Tier 2 argument buffers (MTLArgumentEncoder, spvDescriptor<T>)
      bound at msl_buffer_n (19..22 in vertex stages, 23..26 in fragment and
      compute stages) with batch useResources residency tracking.
    - Vulkan: descriptor sets 2 + slot, binding 0, with PARTIALLY_BOUND_BIT in
      sokol_gfx's descriptor buffer (VK_EXT_descriptor_buffer + Vulkan 1.2
      descriptorIndexing: runtimeDescriptorArray, descriptorBindingPartiallyBound,
      shaderSampledImageArrayNonUniformIndexing).

    Use sg_make_shader_bindless for shaders with bindless tables alone, or
    sg_make_shader_ext to combine compute acceleration structures, fragment
    storage images, and bindless tables on one shader. Call
    sg_bindless_prepare_table outside passes before binding a texture table in
    Vulkan render passes if any image in the table was rendered or written since
    upload. Call sg_bindless_bind inside a render or compute pass after
    sg_apply_pipeline. Call sg_bindless_shutdown before sg_shutdown on Vulkan
    (safe before or after sg_shutdown on other backends).
*/
#define SG_BINDLESS_MAX_SLOTS (4)
#define SG_BINDLESS_DEFAULT_VK_TEXTURE_DESCRIPTORS (4096)
#define SG_BINDLESS_DEFAULT_VK_SAMPLER_DESCRIPTORS (256)

typedef enum sg_bindless_kind {
    SG_BINDLESS_KIND_TEXTURES = 0,
    SG_BINDLESS_KIND_SAMPLERS = 1
} sg_bindless_kind;

typedef struct sg_bindless_table_desc {
    sg_bindless_kind kind;
    int capacity;           /* 1..sg_bindless_max_capacity(kind) */
    const char* label;
} sg_bindless_table_desc;

typedef struct sg_bindless_table_t* sg_bindless_table;

typedef struct sg_bindless_slot_layout {
    uint8_t slot;               /* 0..SG_BINDLESS_MAX_SLOTS-1 */
    sg_bindless_kind kind;
    sg_shader_stage stage;      /* VERTEX, FRAGMENT, or COMPUTE */
    int msl_buffer_n;           /* Metal [[buffer(n)]]; -1 when unused */
    int vk_set_n;               /* Vulkan descriptor set (2 + slot); -1 when unused */
    int vk_binding_n;           /* Vulkan binding (0); -1 when unused */
    int vk_descriptor_count;    /* Vulkan array bound (0 uses default 4096/256) */
} sg_bindless_slot_layout;

typedef struct sg_bindless_layout_desc {
    int num_slots;              /* 0..SG_BINDLESS_MAX_SLOTS */
    sg_bindless_slot_layout slots[SG_BINDLESS_MAX_SLOTS];
} sg_bindless_layout_desc;

typedef struct sg_shader_ext_desc {
    const sg_accel_layout_desc* accel;
    const sg_fragment_storage_layout_desc* fragment_storage;
    const sg_bindless_layout_desc* bindless;
} sg_shader_ext_desc;

SOKOL_GFX_UTILS_API_DECL bool sg_bindless_supported(void);
SOKOL_GFX_UTILS_API_DECL int sg_bindless_max_capacity(sg_bindless_kind kind);
SOKOL_GFX_UTILS_API_DECL sg_bindless_table sg_make_bindless_table(const sg_bindless_table_desc* desc);
SOKOL_GFX_UTILS_API_DECL void sg_destroy_bindless_table(sg_bindless_table table);
SOKOL_GFX_UTILS_API_DECL bool sg_bindless_set_texture(sg_bindless_table table, int index, sg_view tex_view);
SOKOL_GFX_UTILS_API_DECL bool sg_bindless_set_sampler(sg_bindless_table table, int index, sg_sampler smp);
SOKOL_GFX_UTILS_API_DECL bool sg_bindless_clear_entry(sg_bindless_table table, int index);
SOKOL_GFX_UTILS_API_DECL bool sg_bindless_prepare_table(sg_bindless_table table);
SOKOL_GFX_UTILS_API_DECL sg_shader sg_make_shader_bindless(const sg_shader_desc* desc, const sg_bindless_layout_desc* layout);
SOKOL_GFX_UTILS_API_DECL sg_shader sg_make_shader_ext(const sg_shader_desc* desc, const sg_shader_ext_desc* ext);
SOKOL_GFX_UTILS_API_DECL bool sg_bindless_bind(sg_bindless_table table, int slot);
SOKOL_GFX_UTILS_API_DECL void sg_bindless_shutdown(void);

/* Async compute queue and cross-queue timeline synchronization
   (Metal MTLEvent, Vulkan timeline semaphore, D3D11 deferred context).
   Each queue signals only its own timeline: sg_graphics_signal_async_compute
   returns a graphics token for sg_async_compute_wait_graphics, and
   sg_async_compute_commit returns an async token for
   sg_graphics_wait_async_compute. On a timeline shared by both queues, one
   queue's higher token satisfies a wait for the other queue's lower token
   before that work finishes, and Vulkan forbids signaling a timeline
   semaphore with a value at or below its current one.
   sg_graphics_signal_async_compute submits the graphics work recorded so far
   (sg_flush_commands on Metal), so an async wait never outlasts a slow frame. */
SOKOL_GFX_UTILS_API_DECL bool sg_async_compute_setup(void);
SOKOL_GFX_UTILS_API_DECL void sg_async_compute_shutdown(void);
SOKOL_GFX_UTILS_API_DECL bool sg_async_compute_supported(void);
SOKOL_GFX_UTILS_API_DECL bool sg_begin_async_compute_pass(const char* label);
SOKOL_GFX_UTILS_API_DECL bool sg_begin_async_compute_pass_ex(const char* label, bool barrier);
SOKOL_GFX_UTILS_API_DECL bool sg_is_async_compute_pass_open(void);
SOKOL_GFX_UTILS_API_DECL void sg_end_async_compute_pass(void);
SOKOL_GFX_UTILS_API_DECL uint64_t sg_async_compute_commit(void);
/* Records that graphics-queue commands were recorded outside sokol passes (copies,
   uploads), so the next sg_graphics_signal_async_compute signals anew. */
SOKOL_GFX_UTILS_API_DECL void sg_async_compute_note_graphics(void);
SOKOL_GFX_UTILS_API_DECL uint64_t sg_graphics_signal_async_compute(void);
SOKOL_GFX_UTILS_API_DECL void sg_async_compute_wait_graphics(uint64_t token);
SOKOL_GFX_UTILS_API_DECL void sg_graphics_wait_async_compute(uint64_t token);

/* Aliasing heaps: placed images that share one block of GPU memory.
   Metal only: an MTLHeap of type placement with untracked hazards, and
   MTLTextures created at caller-chosen offsets. Sokol has no Vulkan or D3D11
   image injection, so those backends report unsupported.

   The caller owns aliasing order: two images whose byte ranges overlap must
   never be live at once, and the first use of an image after its range was
   used by another image treats the contents as undefined.

   Untracked resources get no automatic synchronization from Metal. Callers can
   either bracket each heap pass with sg_aliasing_heap_set_pass_uses_heap(true)
   to serialize flagged encoders on fence slot 0, or call
   sg_aliasing_heap_set_pass_sync(wait_mask, signal_slot, wait_fragment_only)
   to wait only on producer/aliasing fence slots in [0, 63] and signal one slot
   when the encoder ends. When a render or compute pass joins an already open
   encoder, call sg_aliasing_heap_sync_open_pass() so the open encoder merges
   the joining pass's external waits and signal slot.
   Do not touch a heap image from an async compute encoder.

   Vulkan: one VkDeviceMemory block; each image is a VkImage bound at its
   offset, in a sokol image slot made the way sg_make_accel_input_buffer makes
   buffers. The caller calls sg_aliasing_heap_acquire_image each time it
   starts using an image, outside any pass: it records a full memory barrier
   (earlier aliases of those bytes finish first) and marks the image's tracked
   layout as discarded, so sokol's next barrier transitions it from
   VK_IMAGE_LAYOUT_UNDEFINED. Sokol's own barriers order passes after that;
   the flag above has no effect on Vulkan. The heap memory is freed through
   sokol's deferred delete queue.
   D3D11 has no placed resources and reports unsupported.

   An image keeps its heap alive. sg_destroy_aliasing_heap drops only the
   caller's reference. Images are made and destroyed with sg_make_image and
   sg_destroy_image like any other. */
SOKOL_GFX_UTILS_API_DECL void sg_aliasing_heap_set_pass_uses_heap(bool uses_heap);
SOKOL_GFX_UTILS_API_DECL void sg_aliasing_heap_set_pass_sync(uint64_t wait_mask, int signal_slot, bool wait_fragment_only);
SOKOL_GFX_UTILS_API_DECL void sg_aliasing_heap_sync_open_pass(void);
SOKOL_GFX_UTILS_API_DECL bool sg_aliasing_heap_end_pass_sync(void);
/* Call when a graph starts using an aliased image, outside any native pass.
   Its contents are undefined from here. Only Vulkan acts; other backends
   ignore it. */
SOKOL_GFX_UTILS_API_DECL void sg_aliasing_heap_acquire_image(sg_image image);
SOKOL_GFX_UTILS_API_DECL bool sg_aliasing_heap_supported(void);
/* Size and offset alignment, in bytes, of an image placed in a heap. */
SOKOL_GFX_UTILS_API_DECL bool sg_aliasing_heap_footprint(const sg_image_desc* desc, uint64_t* size, uint64_t* align);
SOKOL_GFX_UTILS_API_DECL void* sg_make_aliasing_heap(uint64_t bytes, const char* label);
SOKOL_GFX_UTILS_API_DECL void sg_destroy_aliasing_heap(void* heap);
/* Returns an invalid image when the heap cannot hold desc at offset. */
SOKOL_GFX_UTILS_API_DECL sg_image sg_make_aliased_image(void* heap, uint64_t offset, const sg_image_desc* desc);
/* Buffers share a heap with images under the same aliasing rules. A placed
   buffer lives in GPU-only memory: it takes no initial data, and the caller
   writes it only from passes (storage, copy, indirect), never with
   sg_update_buffer or write_transient/write_unsealed usage. Passes that touch
   a placed buffer are bracketed with sg_aliasing_heap_set_pass_uses_heap like
   passes that touch placed images. */
SOKOL_GFX_UTILS_API_DECL bool sg_aliasing_heap_buffer_footprint(const sg_buffer_desc* desc, uint64_t* size, uint64_t* align);
/* Returns an invalid buffer when the heap cannot hold desc at offset. */
SOKOL_GFX_UTILS_API_DECL sg_buffer sg_make_aliased_buffer(void* heap, uint64_t offset, const sg_buffer_desc* desc);
/* Call when a graph starts using an aliased buffer, outside any native pass.
   Its contents are undefined from here. Only Vulkan acts. */
SOKOL_GFX_UTILS_API_DECL void sg_aliasing_heap_acquire_buffer(sg_buffer buffer);

/* Memoryless render attachments. The image has no backing memory outside a
   render pass: its contents live in tile memory and vanish at the pass end.
   Use it for an attachment that one render pass (or one run of continued
   passes) clears or discards on load, never samples, copies or reads from
   compute, and stores as SG_STOREACTION_DONTCARE. A pass that loads it reads
   undefined data. Metal: MTLStorageModeMemoryless on Apple GPUs. Vulkan: a
   VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT image on lazily allocated memory,
   when the device has such a memory type. D3D11 and other backends report
   unsupported. The desc must set usage.color_attachment or
   usage.depth_stencil_attachment, and no storage, resolve or initial data.
   Returns an invalid image when unsupported or on failure. Destroy it with
   sg_destroy_image. */
SOKOL_GFX_UTILS_API_DECL bool sg_memoryless_supported(void);
SOKOL_GFX_UTILS_API_DECL sg_image sg_make_memoryless_image(const sg_image_desc* desc);

/* Vulkan pipeline cache and background pipeline compiles. Needs a C++
   implementation; in C, and on other backends, these do nothing.
   Sokol creates pipelines with no VkPipelineCache and waits for the driver.
   To use these, redirect the Vulkan calls before including sokol_gfx.h:
   forward declare _sgu_vk_create_graphics_pipelines and
   _sgu_vk_create_compute_pipelines (the vkCreate*Pipelines signatures, static),
   then #define vkCreateGraphicsPipelines and vkCreateComputePipelines to them.
   Call all of these on the thread that calls sg_make_pipeline. */

/* While set, sg_make_pipeline may start a compile on a worker thread and
   return a FAILED pipeline at once. The first request for a pipeline starts the
   compile; a later request with the same state returns the finished pipeline.
   Setting it also clears the pending result. Clear it after the call. */
SOKOL_GFX_UTILS_API_DECL void sgu_vk_set_pipeline_async(bool allowed);
/* Call before sg_shutdown, after the last cache save. Waits for running
   compiles, joins the workers, destroys finished pipelines no caller took and
   the VkPipelineCache, and resets state so a later sg_setup starts fresh. */
SOKOL_GFX_UTILS_API_DECL void sgu_vk_shutdown_pipeline_cache(void);
/* True when the last sg_make_pipeline failed only because its background
   compile has not finished. Destroy that handle and try again later. */
SOKOL_GFX_UTILS_API_DECL bool sgu_vk_pipeline_create_pending(void);
/* Gives the cache bytes saved by an earlier run. Copies them. Call after
   sg_setup and before the first pipeline. Bytes made for another device or
   driver are dropped. */
SOKOL_GFX_UTILS_API_DECL void sgu_vk_set_pipeline_cache_data(const void* data, size_t size);
/* Copies the cache contents to out, up to capacity bytes, and returns the size
   needed. With out null, only returns the size. Returns 0 when there is no cache. */
SOKOL_GFX_UTILS_API_DECL size_t sgu_vk_get_pipeline_cache_data(void* out, size_t capacity);
/* Writes a text identity of vendor, device, driver version and cache UUID to
   out (null-terminated, cut to capacity). Returns the length it needs, not
   counting the terminator; 0 when there is no device. Saved cache bytes match
   only while it stays the same. */
SOKOL_GFX_UTILS_API_DECL int sgu_vk_pipeline_cache_identity(char* out, size_t capacity);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* SOKOL_GFX_UTILS_INCLUDED */

/*-- IMPLEMENTATION ----------------------------------------------------------*/
#ifdef SOKOL_GFX_UTILS_IMPL
#define SOKOL_GFX_UTILS_IMPL_INCLUDED (1)

/* True from a graphics-queue signal for async compute until graphics records more
   commands. While it holds, the last signal token still orders every graphics
   command, so sg_graphics_signal_async_compute reuses it instead of signaling (and
   on Vulkan submitting) again. Consecutive async scopes with no graphics work
   between them, such as Viagara ticks, then share one signal. */
static bool _sgu_gfx_clean_since_signal;

SOKOL_API_IMPL void sg_async_compute_note_graphics(void) {
    _sgu_gfx_clean_since_signal = false;
}

#include <stdlib.h> // malloc, free
#include <string.h> // memcpy
#include <stdarg.h> // va_list, for the accel layout error messages
#include <stdio.h>  // vsnprintf

#ifndef GFX_READBACK_TIMEOUT_MS
#define GFX_READBACK_TIMEOUT_MS (2000)
#endif

#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable:4505)   // unreferenced local function has been removed
#endif

#ifndef _SOKOL_PRIVATE
    #if defined(__GNUC__) || defined(__clang__)
        #define _SOKOL_PRIVATE __attribute__((unused)) static
    #else
        #define _SOKOL_PRIVATE static
    #endif
#endif

#if defined(_SOKOL_GL_HAS_COMPUTE) && !defined(GL_COMMAND_BARRIER_BIT)
#define GL_COMMAND_BARRIER_BIT 0x00000040
#endif

#if defined(SOKOL_VULKAN)
/* Pipeline creation wrappers. The user redirects vkCreateGraphicsPipelines and
   vkCreateComputePipelines to these (see the public declarations), so they see
   sokol's own calls and this file's. They
    - pass one process-wide VkPipelineCache in place of the null cache sokol
      uses; the caller saves and reloads its bytes between runs;
    - compile on worker threads while sgu_vk_set_pipeline_async(true) holds: the
      first request starts the compile and fails with the pending flag set; a
      later request with the same state returns the finished VkPipeline. Each
      VkPipeline is handed out once, because sokol destroys what it receives.
   A create that cannot be copied (an unknown pNext) runs synchronously.
   The real calls need the names unredirected, so the macros are pushed and
   removed here, then restored after the definitions. */
#pragma push_macro("vkCreateGraphicsPipelines")
#pragma push_macro("vkCreateComputePipelines")
#undef vkCreateGraphicsPipelines
#undef vkCreateComputePipelines

#if defined(__cplusplus)
#include <algorithm>
#include <condition_variable>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

static thread_local bool _sgu_vk_pipeline_async = false;
static thread_local bool _sgu_vk_pipeline_pending = false;

static std::mutex _sgu_vk_pipeline_mutex;
static std::condition_variable _sgu_vk_pipeline_done;
static VkPipelineCache _sgu_vk_pipeline_cache = VK_NULL_HANDLE;
static VkDevice _sgu_vk_pipeline_cache_device = VK_NULL_HANDLE;
static std::vector<uint8_t> _sgu_vk_pipeline_cache_initial;

struct _sgu_vk_pipeline_entry_t {
    VkPipeline pipeline = VK_NULL_HANDLE;
    VkResult result = VK_SUCCESS;
    bool finished = false;
};
static std::map<std::string, _sgu_vk_pipeline_entry_t> _sgu_vk_pipeline_entries;

/* Fixed worker pool, started on first use. Joined at static destruction. */
class _sgu_vk_pipeline_workers_t {
public:
    ~_sgu_vk_pipeline_workers_t() {
        shutdown();
    }
    /* Runs queued tasks to the end, joins the threads, and allows a restart. */
    void shutdown() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            stop_ = true;
        }
        wake_.notify_all();
        for (auto& thread : threads_) {
            thread.join();
        }
        std::lock_guard<std::mutex> lock(mutex_);
        threads_.clear();
        stop_ = false;
    }
    void submit(std::function<void()> task) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (threads_.empty()) {
            const unsigned count = std::max(1u, std::thread::hardware_concurrency() / 2);
            for (unsigned i = 0; i < count; ++i) {
                threads_.emplace_back([this] { run(); });
            }
        }
        tasks_.push_back(std::move(task));
        wake_.notify_one();
    }
private:
    void run() {
        for (;;) {
            std::function<void()> task;
            {
                std::unique_lock<std::mutex> lock(mutex_);
                wake_.wait(lock, [this] { return stop_ || !tasks_.empty(); });
                if (tasks_.empty()) {
                    return;
                }
                task = std::move(tasks_.front());
                tasks_.pop_front();
            }
            task();
        }
    }
    std::mutex mutex_;
    std::condition_variable wake_;
    std::deque<std::function<void()>> tasks_;
    std::vector<std::thread> threads_;
    bool stop_ = false;
};
static _sgu_vk_pipeline_workers_t& _sgu_vk_pipeline_workers(void) {
    static _sgu_vk_pipeline_workers_t workers;
    return workers;
}

static bool _sgu_vk_cache_header_matches(const std::vector<uint8_t>& data) {
    if (data.size() < sizeof(VkPipelineCacheHeaderVersionOne)) {
        return false;
    }
    VkPipelineCacheHeaderVersionOne header;
    memcpy(&header, data.data(), sizeof(header));
    VkPhysicalDeviceProperties props;
    vkGetPhysicalDeviceProperties(_sg.vk.phys_dev, &props);
    return header.headerSize >= sizeof(header) &&
           header.headerVersion == VK_PIPELINE_CACHE_HEADER_VERSION_ONE &&
           header.vendorID == props.vendorID && header.deviceID == props.deviceID &&
           memcmp(header.pipelineCacheUUID, props.pipelineCacheUUID, VK_UUID_SIZE) == 0;
}

/* Caller holds _sgu_vk_pipeline_mutex. */
static VkPipelineCache _sgu_vk_get_pipeline_cache(VkDevice device) {
    if (_sgu_vk_pipeline_cache && _sgu_vk_pipeline_cache_device == device) {
        return _sgu_vk_pipeline_cache;
    }
    VkPipelineCacheCreateInfo info = {};
    info.sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO;
    VkPipelineCache cache = VK_NULL_HANDLE;
    if (!_sgu_vk_pipeline_cache_initial.empty() && _sgu_vk_cache_header_matches(_sgu_vk_pipeline_cache_initial)) {
        info.initialDataSize = _sgu_vk_pipeline_cache_initial.size();
        info.pInitialData = _sgu_vk_pipeline_cache_initial.data();
        if (vkCreatePipelineCache(device, &info, nullptr, &cache) != VK_SUCCESS) {
            cache = VK_NULL_HANDLE;
        }
    }
    if (!cache) {
        info.initialDataSize = 0;
        info.pInitialData = nullptr;
        if (vkCreatePipelineCache(device, &info, nullptr, &cache) != VK_SUCCESS) {
            cache = VK_NULL_HANDLE;
        }
    }
    _sgu_vk_pipeline_cache_initial.clear();
    _sgu_vk_pipeline_cache_initial.shrink_to_fit();
    _sgu_vk_pipeline_cache = cache;
    _sgu_vk_pipeline_cache_device = device;
    return cache;
}

static VkPipelineCache _sgu_vk_cache_for(VkDevice device, VkPipelineCache requested) {
    if (requested != VK_NULL_HANDLE) {
        return requested;
    }
    std::lock_guard<std::mutex> lock(_sgu_vk_pipeline_mutex);
    return _sgu_vk_get_pipeline_cache(device);
}

template <class T>
static void _sgu_vk_key_put(std::string& key, const T& value) {
    key.append(reinterpret_cast<const char*>(&value), sizeof(T));
}
template <class T>
static void _sgu_vk_key_put_array(std::string& key, const std::vector<T>& values) {
    _sgu_vk_key_put(key, uint64_t(values.size()));
    if (!values.empty()) {
        key.append(reinterpret_cast<const char*>(values.data()), values.size() * sizeof(T));
    }
}

/* Copies a state struct that has no pNext. Returns false on an unknown chain. */
template <class T>
static bool _sgu_vk_take_state(const T* src, T& dst, const T*& out) {
    out = nullptr;
    if (!src) {
        return true;
    }
    if (src->pNext) {
        return false;
    }
    memcpy(&dst, src, sizeof(T));
    out = &dst;
    return true;
}

/* Owns everything a VkGraphicsPipelineCreateInfo points to. Held by
   shared_ptr and never moved, since the internal pointers refer into it. */
struct _sgu_vk_owned_graphics_t {
    VkGraphicsPipelineCreateInfo info = {};
    VkPipelineRenderingCreateInfo rendering = {};
    std::vector<VkFormat> formats;
    std::vector<VkPipelineShaderStageCreateInfo> stages;
    std::vector<std::string> names;
    VkPipelineVertexInputStateCreateInfo vertex_input = {};
    std::vector<VkVertexInputBindingDescription> bindings;
    std::vector<VkVertexInputAttributeDescription> attributes;
    VkPipelineInputAssemblyStateCreateInfo input_assembly = {};
    VkPipelineViewportStateCreateInfo viewport = {};
    VkPipelineRasterizationStateCreateInfo rasterization = {};
    VkPipelineMultisampleStateCreateInfo multisample = {};
    std::vector<VkSampleMask> sample_mask;
    VkPipelineDepthStencilStateCreateInfo depth_stencil = {};
    VkPipelineColorBlendStateCreateInfo color_blend = {};
    std::vector<VkPipelineColorBlendAttachmentState> blend_attachments;
    VkPipelineDynamicStateCreateInfo dynamic = {};
    std::vector<VkDynamicState> dynamic_states;
};

/* Deep-copies src and builds the key from values. Handles the one pNext sokol
   chains, VkPipelineRenderingCreateInfo. Returns false when src uses anything
   else, so the caller creates synchronously. */
static bool _sgu_vk_copy_graphics(const VkGraphicsPipelineCreateInfo& src, _sgu_vk_owned_graphics_t& o, std::string& key) {
    if (src.pTessellationState || src.pNext == nullptr || src.stageCount > 8) {
        return false;
    }
    const VkPipelineRenderingCreateInfo* rendering = (const VkPipelineRenderingCreateInfo*)src.pNext;
    if (rendering->sType != VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO || rendering->pNext) {
        return false;
    }
    memcpy(&o.info, &src, sizeof(src));
    memcpy(&o.rendering, rendering, sizeof(*rendering));
    o.formats.assign(rendering->pColorAttachmentFormats, rendering->pColorAttachmentFormats + rendering->colorAttachmentCount);

    o.names.reserve(src.stageCount);
    for (uint32_t i = 0; i < src.stageCount; ++i) {
        const VkPipelineShaderStageCreateInfo& stage = src.pStages[i];
        if (stage.pNext || stage.pSpecializationInfo) {
            return false;
        }
        o.stages.push_back(stage);
        o.names.emplace_back(stage.pName ? stage.pName : "");
    }

    const VkPipelineVertexInputStateCreateInfo* vi = nullptr;
    const VkPipelineInputAssemblyStateCreateInfo* ia = nullptr;
    const VkPipelineViewportStateCreateInfo* vp = nullptr;
    const VkPipelineRasterizationStateCreateInfo* rs = nullptr;
    const VkPipelineMultisampleStateCreateInfo* ms = nullptr;
    const VkPipelineDepthStencilStateCreateInfo* ds = nullptr;
    const VkPipelineColorBlendStateCreateInfo* cb = nullptr;
    const VkPipelineDynamicStateCreateInfo* dyn = nullptr;
    if (!_sgu_vk_take_state(src.pVertexInputState, o.vertex_input, vi) ||
        !_sgu_vk_take_state(src.pInputAssemblyState, o.input_assembly, ia) ||
        !_sgu_vk_take_state(src.pViewportState, o.viewport, vp) ||
        !_sgu_vk_take_state(src.pRasterizationState, o.rasterization, rs) ||
        !_sgu_vk_take_state(src.pMultisampleState, o.multisample, ms) ||
        !_sgu_vk_take_state(src.pDepthStencilState, o.depth_stencil, ds) ||
        !_sgu_vk_take_state(src.pColorBlendState, o.color_blend, cb) ||
        !_sgu_vk_take_state(src.pDynamicState, o.dynamic, dyn)) {
        return false;
    }
    /* Sokol sets only the viewport and scissor counts; both are dynamic. */
    if (vp && (vp->pViewports || vp->pScissors)) {
        return false;
    }
    if (vi) {
        o.bindings.assign(vi->pVertexBindingDescriptions, vi->pVertexBindingDescriptions + vi->vertexBindingDescriptionCount);
        o.attributes.assign(vi->pVertexAttributeDescriptions, vi->pVertexAttributeDescriptions + vi->vertexAttributeDescriptionCount);
    }
    if (ms && ms->pSampleMask) {
        const uint32_t words = ((uint32_t)ms->rasterizationSamples + 31) / 32;
        o.sample_mask.assign(ms->pSampleMask, ms->pSampleMask + words);
    }
    if (cb) {
        o.blend_attachments.assign(cb->pAttachments, cb->pAttachments + cb->attachmentCount);
    }
    if (dyn) {
        o.dynamic_states.assign(dyn->pDynamicStates, dyn->pDynamicStates + dyn->dynamicStateCount);
    }

    /* Fix up pointers in the copy. */
    o.rendering.pColorAttachmentFormats = o.formats.empty() ? nullptr : o.formats.data();
    o.info.pNext = &o.rendering;
    for (size_t i = 0; i < o.stages.size(); ++i) {
        o.stages[i].pName = o.names[i].c_str();
    }
    o.info.pStages = o.stages.empty() ? nullptr : o.stages.data();
    if (vi) {
        o.vertex_input.pVertexBindingDescriptions = o.bindings.empty() ? nullptr : o.bindings.data();
        o.vertex_input.pVertexAttributeDescriptions = o.attributes.empty() ? nullptr : o.attributes.data();
    }
    if (ms && ms->pSampleMask) {
        o.multisample.pSampleMask = o.sample_mask.data();
    }
    if (cb) {
        o.color_blend.pAttachments = o.blend_attachments.empty() ? nullptr : o.blend_attachments.data();
    }
    if (dyn) {
        o.dynamic.pDynamicStates = o.dynamic_states.empty() ? nullptr : o.dynamic_states.data();
    }
    o.info.pVertexInputState = vi ? &o.vertex_input : nullptr;
    o.info.pInputAssemblyState = ia;
    o.info.pViewportState = vp;
    o.info.pRasterizationState = rs;
    o.info.pMultisampleState = ms;
    o.info.pDepthStencilState = ds;
    o.info.pColorBlendState = cb;
    o.info.pDynamicState = dyn;

    /* Key from values. Each struct is copied and its pointers zeroed first. */
    key.clear();
    key.push_back('G');
    {
        VkGraphicsPipelineCreateInfo c = o.info;
        c.pNext = nullptr; c.pStages = nullptr; c.pVertexInputState = nullptr; c.pInputAssemblyState = nullptr;
        c.pViewportState = nullptr; c.pRasterizationState = nullptr; c.pMultisampleState = nullptr;
        c.pDepthStencilState = nullptr; c.pColorBlendState = nullptr; c.pDynamicState = nullptr;
        _sgu_vk_key_put(key, c);
    }
    {
        VkPipelineRenderingCreateInfo c = o.rendering;
        c.pColorAttachmentFormats = nullptr;
        _sgu_vk_key_put(key, c);
        _sgu_vk_key_put_array(key, o.formats);
    }
    for (size_t i = 0; i < o.stages.size(); ++i) {
        VkPipelineShaderStageCreateInfo c = o.stages[i];
        c.pName = nullptr;
        _sgu_vk_key_put(key, c);
        key.append(o.names[i]);
        key.push_back('\0');
    }
    _sgu_vk_key_put(key, (uint8_t)((vi != nullptr) | (ia != nullptr) << 1 | (vp != nullptr) << 2 | (rs != nullptr) << 3 |
                                   (ms != nullptr) << 4 | (ds != nullptr) << 5 | (cb != nullptr) << 6 | (dyn != nullptr) << 7));
    if (vi) {
        VkPipelineVertexInputStateCreateInfo c = o.vertex_input;
        c.pVertexBindingDescriptions = nullptr;
        c.pVertexAttributeDescriptions = nullptr;
        _sgu_vk_key_put(key, c);
        _sgu_vk_key_put_array(key, o.bindings);
        _sgu_vk_key_put_array(key, o.attributes);
    }
    if (ia) { _sgu_vk_key_put(key, o.input_assembly); }
    if (vp) { _sgu_vk_key_put(key, o.viewport); }
    if (rs) { _sgu_vk_key_put(key, o.rasterization); }
    if (ms) {
        VkPipelineMultisampleStateCreateInfo c = o.multisample;
        c.pSampleMask = nullptr;
        _sgu_vk_key_put(key, c);
        _sgu_vk_key_put_array(key, o.sample_mask);
    }
    if (ds) { _sgu_vk_key_put(key, o.depth_stencil); }
    if (cb) {
        VkPipelineColorBlendStateCreateInfo c = o.color_blend;
        c.pAttachments = nullptr;
        _sgu_vk_key_put(key, c);
        _sgu_vk_key_put_array(key, o.blend_attachments);
    }
    if (dyn) {
        VkPipelineDynamicStateCreateInfo c = o.dynamic;
        c.pDynamicStates = nullptr;
        _sgu_vk_key_put(key, c);
        _sgu_vk_key_put_array(key, o.dynamic_states);
    }
    return true;
}

/* Single-stage compute create info; the entry name is copied into the owner. */
struct _sgu_vk_owned_compute_t {
    VkComputePipelineCreateInfo info = {};
    std::string name;
};

static bool _sgu_vk_copy_compute(const VkComputePipelineCreateInfo& src, _sgu_vk_owned_compute_t& o, std::string& key) {
    if (src.pNext || src.stage.pNext || src.stage.pSpecializationInfo) {
        return false;
    }
    memcpy(&o.info, &src, sizeof(src));
    o.name = src.stage.pName ? src.stage.pName : "";
    o.info.stage.pName = o.name.c_str();
    key.clear();
    key.push_back('C');
    VkComputePipelineCreateInfo c = o.info;
    c.stage.pName = nullptr;
    _sgu_vk_key_put(key, c);
    key.append(o.name);
    key.push_back('\0');
    return true;
}

/* Applies the async rules to key. Returns true when it decided the result
   (stored in *result and *pipeline); false when the caller must create
   synchronously. start runs outside the lock and queues the worker task. */
template <class Start>
static bool _sgu_vk_async_lookup(const std::string& key, bool async, VkResult* result, VkPipeline* pipeline, Start start) {
    std::unique_lock<std::mutex> lock(_sgu_vk_pipeline_mutex);
    auto found = _sgu_vk_pipeline_entries.find(key);
    if (found == _sgu_vk_pipeline_entries.end()) {
        if (!async) {
            return false;
        }
        _sgu_vk_pipeline_entries[key];
        lock.unlock();
        start();
        _sgu_vk_pipeline_pending = true;
        *result = VK_ERROR_UNKNOWN;
        return true;
    }
    if (!found->second.finished) {
        if (async) {
            _sgu_vk_pipeline_pending = true;
            *result = VK_ERROR_UNKNOWN;
            return true;
        }
        _sgu_vk_pipeline_done.wait(lock, [&] { return _sgu_vk_pipeline_entries.find(key)->second.finished; });
        found = _sgu_vk_pipeline_entries.find(key);
    }
    *result = found->second.result;
    *pipeline = found->second.pipeline;
    _sgu_vk_pipeline_entries.erase(found);
    return true;
}

static void _sgu_vk_finish_entry(const std::string& key, VkResult result, VkPipeline pipeline) {
    {
        std::lock_guard<std::mutex> lock(_sgu_vk_pipeline_mutex);
        _sgu_vk_pipeline_entry_t& entry = _sgu_vk_pipeline_entries[key];
        entry.result = result;
        entry.pipeline = pipeline;
        entry.finished = true;
    }
    _sgu_vk_pipeline_done.notify_all();
}

static VkResult _sgu_vk_create_graphics_pipelines(VkDevice device, VkPipelineCache cache, uint32_t count,
    const VkGraphicsPipelineCreateInfo* infos, const VkAllocationCallbacks* allocator, VkPipeline* pipelines)
{
    _sgu_vk_pipeline_pending = false;
    cache = _sgu_vk_cache_for(device, cache);
    if (count == 1) {
        auto owned = std::make_shared<_sgu_vk_owned_graphics_t>();
        std::string key;
        if (_sgu_vk_copy_graphics(infos[0], *owned, key)) {
            VkResult result = VK_SUCCESS;
            const bool handled = _sgu_vk_async_lookup(key, _sgu_vk_pipeline_async, &result, &pipelines[0], [&] {
                _sgu_vk_pipeline_workers().submit([device, cache, owned, key] {
                    VkPipeline pipeline = VK_NULL_HANDLE;
                    const VkResult res = vkCreateGraphicsPipelines(device, cache, 1, &owned->info, nullptr, &pipeline);
                    _sgu_vk_finish_entry(key, res, res == VK_SUCCESS ? pipeline : VK_NULL_HANDLE);
                });
            });
            if (handled) {
                return result;
            }
        }
    }
    return vkCreateGraphicsPipelines(device, cache, count, infos, allocator, pipelines);
}

static VkResult _sgu_vk_create_compute_pipelines(VkDevice device, VkPipelineCache cache, uint32_t count,
    const VkComputePipelineCreateInfo* infos, const VkAllocationCallbacks* allocator, VkPipeline* pipelines)
{
    _sgu_vk_pipeline_pending = false;
    cache = _sgu_vk_cache_for(device, cache);
    if (count == 1) {
        auto owned = std::make_shared<_sgu_vk_owned_compute_t>();
        std::string key;
        if (_sgu_vk_copy_compute(infos[0], *owned, key)) {
            VkResult result = VK_SUCCESS;
            const bool handled = _sgu_vk_async_lookup(key, _sgu_vk_pipeline_async, &result, &pipelines[0], [&] {
                _sgu_vk_pipeline_workers().submit([device, cache, owned, key] {
                    VkPipeline pipeline = VK_NULL_HANDLE;
                    const VkResult res = vkCreateComputePipelines(device, cache, 1, &owned->info, nullptr, &pipeline);
                    _sgu_vk_finish_entry(key, res, res == VK_SUCCESS ? pipeline : VK_NULL_HANDLE);
                });
            });
            if (handled) {
                return result;
            }
        }
    }
    return vkCreateComputePipelines(device, cache, count, infos, allocator, pipelines);
}

SOKOL_API_IMPL void sgu_vk_shutdown_pipeline_cache(void) {
    _sgu_vk_pipeline_workers().shutdown();
    std::lock_guard<std::mutex> lock(_sgu_vk_pipeline_mutex);
    const VkDevice device = _sgu_vk_pipeline_cache_device ? _sgu_vk_pipeline_cache_device : _sg.vk.dev;
    for (auto& item : _sgu_vk_pipeline_entries) {
        if (item.second.pipeline && device) {
            vkDestroyPipeline(device, item.second.pipeline, nullptr);
        }
    }
    _sgu_vk_pipeline_entries.clear();
    if (_sgu_vk_pipeline_cache) {
        vkDestroyPipelineCache(_sgu_vk_pipeline_cache_device, _sgu_vk_pipeline_cache, nullptr);
    }
    _sgu_vk_pipeline_cache = VK_NULL_HANDLE;
    _sgu_vk_pipeline_cache_device = VK_NULL_HANDLE;
    _sgu_vk_pipeline_cache_initial.clear();
    _sgu_vk_pipeline_async = false;
    _sgu_vk_pipeline_pending = false;
}

SOKOL_API_IMPL void sgu_vk_set_pipeline_async(bool allowed) {
    _sgu_vk_pipeline_async = allowed;
    if (allowed) {
        _sgu_vk_pipeline_pending = false;
    }
}

SOKOL_API_IMPL bool sgu_vk_pipeline_create_pending(void) {
    return _sgu_vk_pipeline_pending;
}

SOKOL_API_IMPL void sgu_vk_set_pipeline_cache_data(const void* data, size_t size) {
    std::lock_guard<std::mutex> lock(_sgu_vk_pipeline_mutex);
    const uint8_t* bytes = (const uint8_t*)data;
    _sgu_vk_pipeline_cache_initial.assign(bytes, bytes + (data ? size : 0));
}

SOKOL_API_IMPL size_t sgu_vk_get_pipeline_cache_data(void* out, size_t capacity) {
    std::lock_guard<std::mutex> lock(_sgu_vk_pipeline_mutex);
    if (!_sg.valid || !_sgu_vk_pipeline_cache) {
        return 0;
    }
    size_t size = 0;
    if (vkGetPipelineCacheData(_sgu_vk_pipeline_cache_device, _sgu_vk_pipeline_cache, &size, nullptr) != VK_SUCCESS) {
        return 0;
    }
    if (!out) {
        return size;
    }
    std::vector<uint8_t> data(size);
    const VkResult res = vkGetPipelineCacheData(_sgu_vk_pipeline_cache_device, _sgu_vk_pipeline_cache, &size, data.data());
    if (res != VK_SUCCESS && res != VK_INCOMPLETE) {
        return 0;
    }
    memcpy(out, data.data(), size < capacity ? size : capacity);
    return size;
}

SOKOL_API_IMPL int sgu_vk_pipeline_cache_identity(char* out, size_t capacity) {
    if (!_sg.valid || !_sg.vk.phys_dev) {
        return 0;
    }
    VkPhysicalDeviceProperties props;
    vkGetPhysicalDeviceProperties(_sg.vk.phys_dev, &props);
    char text[160];
    int length = snprintf(text, sizeof(text), "vk-%x-%x-%x-", props.vendorID, props.deviceID, props.driverVersion);
    for (int i = 0; i < VK_UUID_SIZE; ++i) {
        length += snprintf(text + length, sizeof(text) - (size_t)length, "%02x", props.pipelineCacheUUID[i]);
    }
    if (out && capacity > 0) {
        const size_t n = (size_t)length < capacity - 1 ? (size_t)length : capacity - 1;
        memcpy(out, text, n);
        out[n] = 0;
    }
    return length;
}

#else /* !__cplusplus */

/* C builds have no worker threads or map: the wrappers pass the call through. */
static VkResult _sgu_vk_create_graphics_pipelines(VkDevice device, VkPipelineCache cache, uint32_t count,
    const VkGraphicsPipelineCreateInfo* infos, const VkAllocationCallbacks* allocator, VkPipeline* pipelines)
{
    return vkCreateGraphicsPipelines(device, cache, count, infos, allocator, pipelines);
}
static VkResult _sgu_vk_create_compute_pipelines(VkDevice device, VkPipelineCache cache, uint32_t count,
    const VkComputePipelineCreateInfo* infos, const VkAllocationCallbacks* allocator, VkPipeline* pipelines)
{
    return vkCreateComputePipelines(device, cache, count, infos, allocator, pipelines);
}
SOKOL_API_IMPL void sgu_vk_shutdown_pipeline_cache(void) {}
SOKOL_API_IMPL void sgu_vk_set_pipeline_async(bool allowed) { (void)allowed; }
SOKOL_API_IMPL bool sgu_vk_pipeline_create_pending(void) { return false; }
SOKOL_API_IMPL void sgu_vk_set_pipeline_cache_data(const void* data, size_t size) { (void)data; (void)size; }
SOKOL_API_IMPL size_t sgu_vk_get_pipeline_cache_data(void* out, size_t capacity) { (void)out; (void)capacity; return 0; }
SOKOL_API_IMPL int sgu_vk_pipeline_cache_identity(char* out, size_t capacity) {
    if (out && capacity > 0) { out[0] = 0; }
    return 0;
}
#endif /* __cplusplus */

#pragma pop_macro("vkCreateGraphicsPipelines")
#pragma pop_macro("vkCreateComputePipelines")

/* Creates a storage buffer with extra Vulkan usage bits. Used for
   acceleration structure build inputs. */
_SOKOL_PRIVATE sg_resource_state _sgu_vk_create_buffer_with_usage(_sg_buffer_t* buf, const sg_buffer_desc* desc, VkBufferUsageFlags extra_usage) {
    SOKOL_ASSERT(_sg.vk.dev);
    SOKOL_ASSERT(buf && desc);
    SOKOL_ASSERT(buf->cmn.size > 0);
    SOKOL_ASSERT(0 == buf->vk.buf);
    SOKOL_ASSERT(0 == buf->vk.mem);
    SOKOL_ASSERT(0 == buf->vk.dev_addr);
    VkResult res;
    // FIXME: inject external buffer

    // NOTE: unlike images, the initial access mask for buffers is their
    // default access, this is because buffers are immediately ready for
    // any read type (unless images, which have an UNDEFINED initial image layout)
    buf->vk.cur_access = _sg_vk_default_buffer_access_mask(buf);

    _SG_STRUCT(VkBufferCreateInfo, create_info);
    create_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    create_info.size = (VkDeviceSize)buf->cmn.size;
    create_info.usage = _sg_vk_buffer_usage(&buf->cmn.usage) | extra_usage;
    create_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    res = vkCreateBuffer(_sg.vk.dev, &create_info, 0, &buf->vk.buf);
    if (res != VK_SUCCESS) {
        _SG_ERROR(VULKAN_CREATE_BUFFER_FAILED);
        return SG_RESOURCESTATE_FAILED;
    }
    SOKOL_ASSERT(buf->vk.buf);
    _sg_vk_set_object_label(VK_OBJECT_TYPE_BUFFER, (uint64_t)buf->vk.buf, desc->label);

    if (!_sg_vk_mem_alloc_buffer_device_memory(buf)) {
        return SG_RESOURCESTATE_FAILED;
    }
    SOKOL_ASSERT(buf->vk.mem);
    res = vkBindBufferMemory(_sg.vk.dev, buf->vk.buf, buf->vk.mem, 0);
    if (res != VK_SUCCESS) {
        _SG_ERROR(VULKAN_BIND_BUFFER_MEMORY_FAILED);
        return SG_RESOURCESTATE_FAILED;
    }
    if (buf->cmn.usage.storage_buffer) {
        _SG_STRUCT(VkBufferDeviceAddressInfo, addr_info);
        addr_info.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO;
        addr_info.buffer = buf->vk.buf;
        buf->vk.dev_addr = vkGetBufferDeviceAddress(_sg.vk.dev, &addr_info);
        SOKOL_ASSERT(buf->vk.dev_addr);
    }
    if (desc->data.ptr) {
        _sg_vk_staging_copy_buffer_data(buf, &desc->data, 0, 0, desc->data.size, false);
    }
    return SG_RESOURCESTATE_VALID;
}

#endif

SOKOL_API_IMPL void sg_indirect_barrier(void) {
    if (!sg_isvalid() || !sg_query_features().compute) return;
    if (_sg.cur_pass.in_pass && !_sg.cur_pass.is_compute) return;
    #if defined(SOKOL_METAL)
    if (_sg.cur_pass.in_pass && _sg.cur_pass.is_compute && _sg.mtl.compute_cmd_encoder) {
        [_sg.mtl.compute_cmd_encoder memoryBarrierWithScope:(MTLBarrierScopeBuffers | MTLBarrierScopeTextures)];
    }
    #elif defined(SOKOL_VULKAN)
    _sg_vk_acquire_frame_command_buffers();
    if (!_sg.vk.frame.cmd_buf) return;
    _SG_STRUCT(VkMemoryBarrier2, barrier);
    barrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
    barrier.srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    barrier.srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT | VK_ACCESS_2_MEMORY_READ_BIT;
    barrier.dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    barrier.dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT;
    _SG_STRUCT(VkDependencyInfo, dependency);
    dependency.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    dependency.memoryBarrierCount = 1;
    dependency.pMemoryBarriers = &barrier;
    vkCmdPipelineBarrier2(_sg.vk.frame.cmd_buf, &dependency);
    #elif defined(_SOKOL_GL_HAS_COMPUTE)
    glMemoryBarrier(GL_COMMAND_BARRIER_BIT);
    #endif
}

#if defined(SOKOL_VULKAN)
static struct {
    bool init;
    VkPhysicalDevice phys_dev;
    VkDevice device;
    bool supported;
    PFN_vkCmdDrawIndirectCount cmd_draw;
    PFN_vkCmdDrawIndexedIndirectCount cmd_draw_indexed;
} _sgu_vk_draw_indirect_count_state;

_SOKOL_PRIVATE void _sgu_vk_draw_indirect_count_query(void) {
    if (!_sg.vk.valid || !_sg.vk.dev || !_sg.vk.phys_dev) {
        return;
    }
    if (_sgu_vk_draw_indirect_count_state.init &&
        _sgu_vk_draw_indirect_count_state.phys_dev == _sg.vk.phys_dev &&
        _sgu_vk_draw_indirect_count_state.device == _sg.vk.dev) {
        return;
    }
    memset(&_sgu_vk_draw_indirect_count_state, 0, sizeof(_sgu_vk_draw_indirect_count_state));
    _sgu_vk_draw_indirect_count_state.init = true;
    _sgu_vk_draw_indirect_count_state.phys_dev = _sg.vk.phys_dev;
    _sgu_vk_draw_indirect_count_state.device = _sg.vk.dev;

    _SG_STRUCT(VkPhysicalDeviceVulkan12Features, v12_feat);
    v12_feat.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
    _SG_STRUCT(VkPhysicalDeviceFeatures2, feat);
    feat.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    feat.pNext = &v12_feat;
    vkGetPhysicalDeviceFeatures2(_sg.vk.phys_dev, &feat);
    if (!feat.features.multiDrawIndirect || !v12_feat.drawIndirectCount) {
        return;
    }
    _sgu_vk_draw_indirect_count_state.cmd_draw =
        (PFN_vkCmdDrawIndirectCount)vkGetDeviceProcAddr(_sg.vk.dev, "vkCmdDrawIndirectCount");
    _sgu_vk_draw_indirect_count_state.cmd_draw_indexed =
        (PFN_vkCmdDrawIndexedIndirectCount)vkGetDeviceProcAddr(_sg.vk.dev, "vkCmdDrawIndexedIndirectCount");
    _sgu_vk_draw_indirect_count_state.supported =
        _sgu_vk_draw_indirect_count_state.cmd_draw != NULL &&
        _sgu_vk_draw_indirect_count_state.cmd_draw_indexed != NULL;
}
#endif

SOKOL_API_IMPL bool sg_multi_draw_indirect_count_supported(void) {
#if defined(SOKOL_VULKAN)
    if (!sg_isvalid() || _sg.vk.dev == 0) {
        return false;
    }
    _sgu_vk_draw_indirect_count_query();
    return _sgu_vk_draw_indirect_count_state.supported;
#else
    return false;
#endif
}

SOKOL_API_IMPL void sg_draw_indirect_count(sg_buffer args_buf, int args_offset, sg_buffer count_buf, int count_offset, int max_draws, int stride) {
    if (!sg_isvalid() || !_sg.cur_pass.in_pass || _sg.cur_pass.is_compute || !_sg.cur_pass.valid ||
        _sg_skipdraw_any() || max_draws <= 0) {
        return;
    }
    _sg_buffer_t* args_ptr = _sg_lookup_buffer(args_buf.id);
    _sg_buffer_t* count_ptr = _sg_lookup_buffer(count_buf.id);
    if (!args_ptr || args_ptr->slot.state != SG_RESOURCESTATE_VALID || !args_ptr->cmn.usage.indirect_buffer ||
        !count_ptr || count_ptr->slot.state != SG_RESOURCESTATE_VALID || !count_ptr->cmn.usage.indirect_buffer) {
        return;
    }
    if (args_offset < 0 || (args_offset & 3) != 0 || count_offset < 0 || (count_offset & 3) != 0) {
        return;
    }
    if ((size_t)count_offset + 4 > (size_t)count_ptr->cmn.size) {
        return;
    }
    const int min_stride = _sg.use_indexed_draw
        ? (int)sizeof(sg_draw_indirect_indexed_args)
        : (int)sizeof(sg_draw_indirect_args);
    if (stride <= 0) {
        stride = min_stride;
    }
    if (stride < min_stride || (stride & 3) != 0) {
        return;
    }
    if ((size_t)args_offset + (size_t)min_stride > (size_t)args_ptr->cmn.size ||
        (size_t)(max_draws - 1) > ((size_t)args_ptr->cmn.size - (size_t)args_offset - (size_t)min_stride) / (size_t)stride) {
        return;
    }

#if defined(SOKOL_VULKAN)
    if (sg_multi_draw_indirect_count_supported()) {
        VkCommandBuffer cmd_buf = _sg.vk.frame.cmd_buf;
        if (!cmd_buf) {
            return;
        }
        if (_sg.vk.uniforms.dirty && !_sg_vk_bind_uniform_descriptor_set(cmd_buf)) {
            return;
        }
        if (_sg.use_indexed_draw) {
            _sgu_vk_draw_indirect_count_state.cmd_draw_indexed(
                cmd_buf,
                args_ptr->vk.buf,
                (VkDeviceSize)(size_t)args_offset,
                count_ptr->vk.buf,
                (VkDeviceSize)(size_t)count_offset,
                (uint32_t)max_draws,
                (uint32_t)stride);
        } else {
            _sgu_vk_draw_indirect_count_state.cmd_draw(
                cmd_buf,
                args_ptr->vk.buf,
                (VkDeviceSize)(size_t)args_offset,
                count_ptr->vk.buf,
                (VkDeviceSize)(size_t)count_offset,
                (uint32_t)max_draws,
                (uint32_t)stride);
        }
        _sg_stats_inc(num_draw_indirect);
        return;
    }
#endif

    for (int i = 0; i < max_draws; ++i) {
        sg_draw_indirect(args_buf, args_offset + i * stride);
    }
}

_SOKOL_PRIVATE bool _sgu_skip_draw(void) {
    return !_sg.cur_pass.valid || (_sg.skipdraw_flags != 0);
}

typedef struct {
    bool setup;
    bool enabled;
    bool supported;
    sg_trace_hooks previous_hooks;
} _sgu_gpu_pass_timing_state_t;

static _sgu_gpu_pass_timing_state_t _sgu_gpu_pass_timing_state;

/*--- GPU Pass Timings: Metal -----------------------------------------------*/
#if defined(SOKOL_METAL)

#if !defined(__OBJC__)
#error "Metal implementation requires Objective-C"
#endif
#import <Metal/Metal.h>

#define _SGU_GPU_TIMING_PENDING_FRAMES (4)

typedef struct {
    char label[SG_GPU_PASS_TIMING_LABEL_SIZE];
    uint32_t start_sample;
    bool render;
    bool attached;
} _sgu_mtl_gpu_pass_t;

typedef struct {
    id<MTLCounterSampleBuffer> sample_buffer;
    /* The frame's last command buffer, which finishes last; poll waits for it. */
    id<MTLCommandBuffer> command_buffer;
    /* The frame's first command buffer when sg_flush_commands split the frame;
       its GPUStartTime starts the frame total. */
    id<MTLCommandBuffer> first_command_buffer;
    uint64_t frame_index;
    uint32_t pass_count;
    int active_pass;
    MTLTimestamp cpu_begin;
    MTLTimestamp gpu_begin;
    _sgu_mtl_gpu_pass_t passes[SG_GPU_PASS_TIMING_MAX_PASSES];
} _sgu_mtl_gpu_timing_frame_t;

typedef struct {
    id<MTLCounterSet> timestamp_counter_set;
    _sgu_mtl_gpu_timing_frame_t current;
    _sgu_mtl_gpu_timing_frame_t pending[_SGU_GPU_TIMING_PENDING_FRAMES];
} _sgu_mtl_gpu_timing_state_t;

static _sgu_mtl_gpu_timing_state_t _sgu_mtl_gpu_timing_state;

_SOKOL_PRIVATE void _sgu_mtl_gpu_timing_release_frame(_sgu_mtl_gpu_timing_frame_t* frame) {
    if (frame->sample_buffer) {
#if !__has_feature(objc_arc)
        [frame->sample_buffer release];
#endif
    }
    if (frame->command_buffer) {
#if !__has_feature(objc_arc)
        [frame->command_buffer release];
#endif
    }
    if (frame->first_command_buffer) {
#if !__has_feature(objc_arc)
        [frame->first_command_buffer release];
#endif
    }
    memset(frame, 0, sizeof(*frame));
    frame->active_pass = -1;
}

_SOKOL_PRIVATE bool _sgu_mtl_gpu_timing_initialize(void) {
    if (@available(macOS 10.15, iOS 14.0, *)) {
        id<MTLDevice> device = _sg.mtl.device;
        if (!device) {
            return false;
        }
        bool stage_sampling = false;
        if (@available(macOS 11.0, iOS 14.0, *)) {
            stage_sampling = [device supportsCounterSampling:MTLCounterSamplingPointAtStageBoundary];
        }
        if (stage_sampling) {
            for (id<MTLCounterSet> counter_set in device.counterSets) {
                if ([counter_set.name isEqualToString:MTLCommonCounterSetTimestamp]) {
                    _sgu_mtl_gpu_timing_state.timestamp_counter_set = counter_set;
#if !__has_feature(objc_arc)
                    [counter_set retain];
#endif
                    break;
                }
            }
        }
        _sgu_mtl_gpu_timing_state.current.active_pass = -1;
        for (int index = 0; index < _SGU_GPU_TIMING_PENDING_FRAMES; ++index) {
            _sgu_mtl_gpu_timing_state.pending[index].active_pass = -1;
        }
        /* Command-buffer duration also works without stage-boundary counters. */
        return true;
    }
    return false;
}

_SOKOL_PRIVATE id<MTLCounterSampleBuffer> _sgu_mtl_gpu_timing_make_sample_buffer(void) {
    if (@available(macOS 10.15, iOS 14.0, *)) {
        if (!_sgu_mtl_gpu_timing_state.timestamp_counter_set) {
            return nil;
        }
        MTLCounterSampleBufferDescriptor* descriptor = [[MTLCounterSampleBufferDescriptor alloc] init];
        descriptor.counterSet = _sgu_mtl_gpu_timing_state.timestamp_counter_set;
        descriptor.sampleCount = SG_GPU_PASS_TIMING_MAX_PASSES * 4;
        descriptor.storageMode = MTLStorageModeShared;
        descriptor.label = @"Gobot GPU pass timestamps";
        NSError* error = nil;
        id<MTLCounterSampleBuffer> sample_buffer =
            [_sg.mtl.device newCounterSampleBufferWithDescriptor:descriptor error:&error];
#if !__has_feature(objc_arc)
        [descriptor release];
#endif
        if (error != nil) {
#if !__has_feature(objc_arc)
            [sample_buffer release];
#endif
            return nil;
        }
        return sample_buffer;
    }
    return nil;
}

_SOKOL_PRIVATE void _sgu_mtl_gpu_timing_begin_pass(const sg_pass* pass) {
    _sgu_mtl_gpu_timing_frame_t* frame = &_sgu_mtl_gpu_timing_state.current;
    frame->active_pass = -1;
    if (!_sgu_gpu_pass_timing_state.enabled) {
        return;
    }
    if (frame->pass_count >= SG_GPU_PASS_TIMING_MAX_PASSES) {
        return;
    }
    if (!_sgu_mtl_gpu_timing_state.timestamp_counter_set) {
        return;
    }
    if (!frame->sample_buffer) {
        frame->sample_buffer = _sgu_mtl_gpu_timing_make_sample_buffer();
        if (!frame->sample_buffer) {
            return;
        }
        frame->frame_index = _sg.frame_index;
    }
    const uint32_t pass_index = frame->pass_count++;
    _sgu_mtl_gpu_pass_t* timing = &frame->passes[pass_index];
    const char* label = pass && pass->label ? pass->label : (pass && pass->compute ? "compute" : "render");
    strncpy(timing->label, label, SG_GPU_PASS_TIMING_LABEL_SIZE - 1);
    timing->label[SG_GPU_PASS_TIMING_LABEL_SIZE - 1] = 0;
    timing->start_sample = pass_index * 4;
    timing->render = !pass->compute;
    frame->active_pass = (int)pass_index;
}

_SOKOL_PRIVATE _sgu_mtl_gpu_pass_t* _sgu_mtl_gpu_timing_attach(void) {
    _sgu_mtl_gpu_timing_frame_t* frame = &_sgu_mtl_gpu_timing_state.current;
    if (frame->active_pass < 0 || !frame->sample_buffer) {
        return NULL;
    }
    if (!frame->command_buffer) {
        frame->command_buffer = _sg.mtl.cmd_buffer;
#if !__has_feature(objc_arc)
        [frame->command_buffer retain];
#endif
    }
    if (frame->cpu_begin == 0) {
        [_sg.mtl.device sampleTimestamps:&frame->cpu_begin gpuTimestamp:&frame->gpu_begin];
        // Sokol may use unretained references. The copied completion block
        // retains the counter buffer even if overflow/shutdown drops the frame.
        id<MTLCounterSampleBuffer> samples = frame->sample_buffer;
        [frame->command_buffer addCompletedHandler:^(id<MTLCommandBuffer> command_buffer) {
            (void)command_buffer;
            (void)samples;
        }];
    }
    _sgu_mtl_gpu_pass_t* timing = &frame->passes[frame->active_pass];
    timing->attached = true;
    return timing;
}

_SOKOL_PRIVATE void _sgu_mtl_gpu_timing_render_descriptor(const sg_pass* pass, MTLRenderPassDescriptor* descriptor) {
    if (!_sgu_gpu_pass_timing_state.enabled || !pass || pass->compute || !descriptor) return;
    if (@available(macOS 11.0, iOS 14.0, *)) {
        _sgu_mtl_gpu_timing_begin_pass(pass);
        const _sgu_mtl_gpu_pass_t* timing = _sgu_mtl_gpu_timing_attach();
        if (!timing) return;
        MTLRenderPassSampleBufferAttachmentDescriptor* attachment = descriptor.sampleBufferAttachments[0];
        attachment.sampleBuffer = _sgu_mtl_gpu_timing_state.current.sample_buffer;
        attachment.startOfVertexSampleIndex = timing->start_sample;
        attachment.endOfVertexSampleIndex = timing->start_sample + 1;
        attachment.startOfFragmentSampleIndex = timing->start_sample + 2;
        attachment.endOfFragmentSampleIndex = timing->start_sample + 3;
    }
}

_SOKOL_PRIVATE void _sgu_mtl_gpu_timing_compute_descriptor(const sg_pass* pass, MTLComputePassDescriptor* descriptor) {
    if (!_sgu_gpu_pass_timing_state.enabled || !pass || !pass->compute || !descriptor) return;
    if (@available(macOS 11.0, iOS 14.0, *)) {
        _sgu_mtl_gpu_timing_begin_pass(pass);
        const _sgu_mtl_gpu_pass_t* timing = _sgu_mtl_gpu_timing_attach();
        if (!timing) return;
        MTLComputePassSampleBufferAttachmentDescriptor* attachment = descriptor.sampleBufferAttachments[0];
        attachment.sampleBuffer = _sgu_mtl_gpu_timing_state.current.sample_buffer;
        attachment.startOfEncoderSampleIndex = timing->start_sample;
        attachment.endOfEncoderSampleIndex = timing->start_sample + 1;
    }
}

_SOKOL_PRIVATE void _sgu_mtl_gpu_timing_end_pass(void) {
    _sgu_mtl_gpu_timing_frame_t* frame = &_sgu_mtl_gpu_timing_state.current;
    if (_sgu_gpu_pass_timing_state.enabled && !frame->command_buffer && _sg.mtl.cmd_buffer) {
        frame->command_buffer = _sg.mtl.cmd_buffer;
        frame->frame_index = _sg.frame_index;
#if !__has_feature(objc_arc)
        [frame->command_buffer retain];
#endif
    }
    frame->active_pass = -1;
}

_SOKOL_PRIVATE void _sgu_mtl_gpu_timing_commit(void) {
    _sgu_mtl_gpu_timing_frame_t* current = &_sgu_mtl_gpu_timing_state.current;
    if (!current->command_buffer) {
        _sgu_mtl_gpu_timing_release_frame(current);
        return;
    }
    for (int index = 0; index < _SGU_GPU_TIMING_PENDING_FRAMES; ++index) {
        _sgu_mtl_gpu_timing_frame_t* pending = &_sgu_mtl_gpu_timing_state.pending[index];
        if (!pending->command_buffer) {
            *pending = *current;
            memset(current, 0, sizeof(*current));
            current->active_pass = -1;
            return;
        }
    }
    /* Never wait for profiling. Drop this timing frame if readback is behind. */
    _sgu_mtl_gpu_timing_release_frame(current);
}

_SOKOL_PRIVATE int _sgu_mtl_gpu_timing_poll(sg_gpu_pass_timing* timings, int max_timings) {
    _sgu_mtl_gpu_timing_frame_t* oldest = NULL;
    for (int index = 0; index < _SGU_GPU_TIMING_PENDING_FRAMES; ++index) {
        _sgu_mtl_gpu_timing_frame_t* pending = &_sgu_mtl_gpu_timing_state.pending[index];
        if (pending->command_buffer && (!oldest || pending->frame_index < oldest->frame_index)) {
            oldest = pending;
        }
    }
    if (!oldest || !oldest->command_buffer || [oldest->command_buffer status] < MTLCommandBufferStatusCompleted) {
        return 0;
    }
    if ([oldest->command_buffer status] != MTLCommandBufferStatusCompleted) {
        _sgu_mtl_gpu_timing_release_frame(oldest);
        return 0;
    }
    int result_count = 0;
    const CFTimeInterval start = oldest->first_command_buffer ? oldest->first_command_buffer.GPUStartTime
                                                              : oldest->command_buffer.GPUStartTime;
    const CFTimeInterval end = oldest->command_buffer.GPUEndTime;
    if (start > 0.0 && end >= start) {
        strncpy(timings[0].label, "Frame", SG_GPU_PASS_TIMING_LABEL_SIZE);
        timings[0].label[SG_GPU_PASS_TIMING_LABEL_SIZE - 1] = 0;
        timings[0].frame_index = oldest->frame_index;
        timings[0].milliseconds = (double)(end - start) * 1000.0;
        result_count = 1;
    }
    if (!oldest->sample_buffer || oldest->pass_count == 0 || oldest->cpu_begin == 0) {
        _sgu_mtl_gpu_timing_release_frame(oldest);
        return result_count;
    }
    const uint32_t sample_count = oldest->pass_count * 4;
    NSData* data = nil;
    double milliseconds_per_tick = 0.0;
    if (@available(macOS 10.15, iOS 14.0, *)) {
        // Metal GPU timestamps need not be nanoseconds. sampleTimestamps
        // returns CPU time in nanoseconds (not raw mach_absolute_time ticks).
        MTLTimestamp cpu_end = 0, gpu_end = 0;
        [_sg.mtl.device sampleTimestamps:&cpu_end gpuTimestamp:&gpu_end];
        if (cpu_end > oldest->cpu_begin && gpu_end > oldest->gpu_begin) {
            milliseconds_per_tick = (double)(cpu_end - oldest->cpu_begin) /
                (double)(gpu_end - oldest->gpu_begin) / 1000000.0;
        }
        data = [oldest->sample_buffer resolveCounterRange:NSMakeRange(0, sample_count)];
    }
    if (!data || data.length < sample_count * sizeof(MTLCounterResultTimestamp) || milliseconds_per_tick <= 0.0) {
        _sgu_mtl_gpu_timing_release_frame(oldest);
        return result_count;
    }
    const double nanoseconds_per_tick = milliseconds_per_tick * 1000000.0;
    const MTLCounterResultTimestamp* samples = (const MTLCounterResultTimestamp*)data.bytes;
    for (uint32_t index = 0; index < oldest->pass_count && result_count < max_timings; ++index) {
        const _sgu_mtl_gpu_pass_t* pass = &oldest->passes[index];
        if (!pass->attached) continue;
        uint64_t starts[2] = {0, 0}, ends[2] = {0, 0};
        uint64_t duration = 0;
        const uint32_t stages = pass->render ? 2 : 1;
        bool invalid = false;
        for (uint32_t stage = 0; stage < stages; ++stage) {
            const uint64_t stage_start = samples[pass->start_sample + stage * 2].timestamp;
            const uint64_t stage_end = samples[pass->start_sample + stage * 2 + 1].timestamp;
            // An optimized-away stage has no interval; never invent timing.
            if (stage_start == 0 && stage_end == 0) continue;
            if (stage_start == 0 || stage_end < stage_start ||
                stage_start == MTLCounterErrorValue || stage_end == MTLCounterErrorValue ||
                stage_start == MTLCounterDontSample || stage_end == MTLCounterDontSample) {
                invalid = true;
                break;
            }
            starts[stage] = stage_start;
            ends[stage] = stage_end;
            duration += stage_end - stage_start;
        }
        if (invalid || (starts[0] == 0 && starts[1] == 0)) continue;
        // Vertex and fragment stages can be scheduled far apart. The enclosing
        // span charges this pass for unrelated GPU work between its stages.
        // Measure their union instead, also avoiding double-counted overlap.
        if (starts[0] != 0 && starts[1] != 0) {
            const uint64_t overlap_start = starts[0] > starts[1] ? starts[0] : starts[1];
            const uint64_t overlap_end = ends[0] < ends[1] ? ends[0] : ends[1];
            if (overlap_end > overlap_start) duration -= overlap_end - overlap_start;
        }
        sg_gpu_pass_timing* timing = &timings[result_count++];
        strncpy(timing->label, pass->label, SG_GPU_PASS_TIMING_LABEL_SIZE);
        timing->label[SG_GPU_PASS_TIMING_LABEL_SIZE - 1] = 0;
        timing->frame_index = oldest->frame_index;
        timing->milliseconds = (double)duration * milliseconds_per_tick;
        // Start at the earliest stage start, on the CPU clock of sampleTimestamps.
        // End after the summed stage time, not at the last stage end.
        uint64_t first_start = starts[0];
        if (first_start == 0 || (starts[1] != 0 && starts[1] < first_start)) first_start = starts[1];
        const double offset_ns = ((double)first_start - (double)oldest->gpu_begin) * nanoseconds_per_tick;
        const double begin_ns = (double)oldest->cpu_begin + offset_ns;
        if (begin_ns > 0.0) {
            timing->begin_ns = (uint64_t)begin_ns;
            timing->end_ns = (uint64_t)(begin_ns + (double)duration * nanoseconds_per_tick);
        }
    }
    _sgu_mtl_gpu_timing_release_frame(oldest);
    return result_count;
}

_SOKOL_PRIVATE uint64_t _sgu_mtl_gpu_timing_clock_ns(void) {
    if (!_sg.mtl.device) return 0;
    MTLTimestamp cpu = 0, gpu = 0;
    [_sg.mtl.device sampleTimestamps:&cpu gpuTimestamp:&gpu];
    return (uint64_t)cpu;
}

_SOKOL_PRIVATE void _sgu_mtl_gpu_timing_shutdown(void) {
    _sgu_mtl_gpu_timing_release_frame(&_sgu_mtl_gpu_timing_state.current);
    for (int index = 0; index < _SGU_GPU_TIMING_PENDING_FRAMES; ++index) {
        _sgu_mtl_gpu_timing_release_frame(&_sgu_mtl_gpu_timing_state.pending[index]);
    }
    if (_sgu_mtl_gpu_timing_state.timestamp_counter_set) {
#if !__has_feature(objc_arc)
        [_sgu_mtl_gpu_timing_state.timestamp_counter_set release];
#endif
    }
    memset(&_sgu_mtl_gpu_timing_state, 0, sizeof(_sgu_mtl_gpu_timing_state));
}

#endif /* SOKOL_METAL */

/*--- GPU Pass Timings: Vulkan ---------------------------------------------*/
#if defined(SOKOL_VULKAN)

typedef struct {
    VkQueryPool pool;
    VkFence fence;
    uint64_t frame_index;
    uint32_t pass_count;
    int active_pass;
    bool pending;
    bool recording;
    char labels[SG_GPU_PASS_TIMING_MAX_PASSES][SG_GPU_PASS_TIMING_LABEL_SIZE];
} _sgu_vk_gpu_timing_frame_t;

static struct {
    VkDevice device;
    double milliseconds_per_tick;
    uint64_t timestamp_mask;
    int current_slot;
    _sgu_vk_gpu_timing_frame_t frames[SG_NUM_INFLIGHT_FRAMES];
} _sgu_vk_gpu_timing;

_SOKOL_PRIVATE void _sgu_vk_gpu_timing_shutdown(void) {
    for (int i = 0; i < SG_NUM_INFLIGHT_FRAMES; ++i) {
        if (_sgu_vk_gpu_timing.frames[i].pool) {
            vkDestroyQueryPool(_sgu_vk_gpu_timing.device, _sgu_vk_gpu_timing.frames[i].pool, NULL);
        }
    }
    memset(&_sgu_vk_gpu_timing, 0, sizeof(_sgu_vk_gpu_timing));
    _sgu_vk_gpu_timing.current_slot = -1;
}

_SOKOL_PRIVATE bool _sgu_vk_gpu_timing_initialize(void) {
    uint32_t count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(_sg.vk.phys_dev, &count, NULL);
    if (_sg.vk.queue_family_index >= count) return false;
    VkQueueFamilyProperties* queues = (VkQueueFamilyProperties*)malloc(sizeof(*queues) * count);
    if (!queues) return false;
    vkGetPhysicalDeviceQueueFamilyProperties(_sg.vk.phys_dev, &count, queues);
    const uint32_t bits = queues[_sg.vk.queue_family_index].timestampValidBits;
    free(queues);
    if (!bits) return false;
    VkPhysicalDeviceProperties properties;
    vkGetPhysicalDeviceProperties(_sg.vk.phys_dev, &properties);
    if (!(properties.limits.timestampPeriod > 0)) return false;
    _sgu_vk_gpu_timing.device = _sg.vk.dev;
    _sgu_vk_gpu_timing.milliseconds_per_tick = properties.limits.timestampPeriod * 0.000001;
    _sgu_vk_gpu_timing.timestamp_mask = bits >= 64 ? UINT64_MAX : (UINT64_C(1) << bits) - 1;
    _sgu_vk_gpu_timing.current_slot = -1;
    for (int i = 0; i < SG_NUM_INFLIGHT_FRAMES; ++i) {
        VkQueryPoolCreateInfo desc;
        memset(&desc, 0, sizeof(desc));
        desc.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO;
        desc.queryType = VK_QUERY_TYPE_TIMESTAMP;
        desc.queryCount = 2 + SG_GPU_PASS_TIMING_MAX_PASSES * 2;
        if (vkCreateQueryPool(_sg.vk.dev, &desc, NULL, &_sgu_vk_gpu_timing.frames[i].pool) != VK_SUCCESS) {
            _sgu_vk_gpu_timing_shutdown();
            return false;
        }
        _sgu_vk_gpu_timing.frames[i].active_pass = -1;
    }
    return true;
}

_SOKOL_PRIVATE void _sgu_vk_gpu_timing_begin_commands(VkCommandBuffer commands) {
    if (!_sgu_gpu_pass_timing_state.enabled || commands != _sg.vk.frame.cmd_buf) return;
    const int slot = (int)_sg.vk.frame_slot;
    _sgu_vk_gpu_timing_frame_t* frame = &_sgu_vk_gpu_timing.frames[slot];
    // Sokol has already waited for this frame slot before beginning its command
    // buffer. Drop unconsumed readings; the pool is now safe to reset and reuse.
    frame->pending = false;
    frame->fence = _sg.vk.frame.slot[slot].fence;
    frame->recording = true;
    frame->frame_index = _sg.frame_index;
    frame->pass_count = 0;
    frame->active_pass = -1;
    _sgu_vk_gpu_timing.current_slot = slot;
    vkCmdResetQueryPool(commands, frame->pool, 0, 2 + SG_GPU_PASS_TIMING_MAX_PASSES * 2);
    vkCmdWriteTimestamp(commands, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, frame->pool, 0);
}

_SOKOL_PRIVATE void _sgu_vk_gpu_timing_end_commands(VkCommandBuffer commands) {
    const int slot = _sgu_vk_gpu_timing.current_slot;
    if (slot < 0 || commands != _sg.vk.frame.cmd_buf) return;
    _sgu_vk_gpu_timing_frame_t* frame = &_sgu_vk_gpu_timing.frames[slot];
    if (!frame->recording) return;
    vkCmdWriteTimestamp(commands, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, frame->pool, 1);
    frame->recording = false;
    frame->pending = true;
    _sgu_vk_gpu_timing.current_slot = -1;
}

_SOKOL_PRIVATE void _sgu_vk_gpu_timing_begin_pass(const sg_pass* pass) {
    if (!_sgu_gpu_pass_timing_state.enabled) return;
    // This is the same acquisition the backend makes before rendering. The
    // adapter starts frame timing after vkBeginCommandBuffer succeeds.
    _sg_vk_acquire_frame_command_buffers();
    const int slot = _sgu_vk_gpu_timing.current_slot;
    if (slot < 0 || !_sg.vk.frame.cmd_buf) return;
    _sgu_vk_gpu_timing_frame_t* frame = &_sgu_vk_gpu_timing.frames[slot];
    frame->active_pass = -1;
    if (frame->pass_count >= SG_GPU_PASS_TIMING_MAX_PASSES) return;
    const uint32_t index = frame->pass_count++;
    const char* label = pass->label ? pass->label : (pass->compute ? "compute" : "render");
    strncpy(frame->labels[index], label, SG_GPU_PASS_TIMING_LABEL_SIZE - 1);
    frame->labels[index][SG_GPU_PASS_TIMING_LABEL_SIZE - 1] = 0;
    frame->active_pass = (int)index;
    vkCmdWriteTimestamp(_sg.vk.frame.cmd_buf, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, frame->pool, 2 + index * 2);
}

_SOKOL_PRIVATE void _sgu_vk_gpu_timing_end_pass(void) {
    const int slot = _sgu_vk_gpu_timing.current_slot;
    if (slot < 0) return;
    _sgu_vk_gpu_timing_frame_t* frame = &_sgu_vk_gpu_timing.frames[slot];
    if (frame->active_pass < 0) return;
    vkCmdWriteTimestamp(_sg.vk.frame.cmd_buf, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
        frame->pool, 3 + (uint32_t)frame->active_pass * 2);
    frame->active_pass = -1;
}

_SOKOL_PRIVATE int _sgu_vk_gpu_timing_poll(sg_gpu_pass_timing* timings, int max_timings) {
    _sgu_vk_gpu_timing_frame_t* oldest = NULL;
    for (int i = 0; i < SG_NUM_INFLIGHT_FRAMES; ++i) {
        _sgu_vk_gpu_timing_frame_t* frame = &_sgu_vk_gpu_timing.frames[i];
        if (frame->pending && (!oldest || frame->frame_index < oldest->frame_index)) oldest = frame;
    }
    if (!oldest) return 0;
    // A GPU-side reset may not have executed yet, leaving the previous use's
    // availability bits set. Check this submission's fence before reading them.
    VkResult completion = vkGetFenceStatus(_sgu_vk_gpu_timing.device, oldest->fence);
    if (completion == VK_NOT_READY) return 0;
    if (completion != VK_SUCCESS) { oldest->pending = false; return 0; }
    // WITH_AVAILABILITY never waits. No query pool is freed while work is in
    // flight; pools live until shutdown and follow Sokol's frame-slot fences.
    uint64_t results[2 + SG_GPU_PASS_TIMING_MAX_PASSES * 2][2];
    const uint32_t queries = 2 + oldest->pass_count * 2;
    VkResult status = vkGetQueryPoolResults(_sgu_vk_gpu_timing.device, oldest->pool, 0, queries,
        queries * sizeof(results[0]), results, sizeof(results[0]), VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);
    if (status == VK_NOT_READY) return 0;
    if (status != VK_SUCCESS) { oldest->pending = false; return 0; }
    for (uint32_t i = 0; i < queries; ++i) if (!results[i][1]) return 0;
    int count = 0;
    for (uint32_t i = 0; i <= oldest->pass_count && count < max_timings; ++i) {
        const uint32_t start = i * 2;
        sg_gpu_pass_timing* timing = &timings[count++];
        const char* label = i == 0 ? "Frame" : oldest->labels[i - 1];
        strncpy(timing->label, label, SG_GPU_PASS_TIMING_LABEL_SIZE - 1);
        timing->label[SG_GPU_PASS_TIMING_LABEL_SIZE - 1] = 0;
        timing->frame_index = oldest->frame_index;
        const uint64_t ticks = (results[start + 1][0] - results[start][0]) & _sgu_vk_gpu_timing.timestamp_mask;
        timing->milliseconds = (double)ticks * _sgu_vk_gpu_timing.milliseconds_per_tick;
    }
    oldest->pending = false;
    return count;
}
#endif /* SOKOL_VULKAN */

/*--- GPU Pass Timings: D3D11 ----------------------------------------------*/
#if defined(SOKOL_D3D11)
#if defined(__cplusplus)
#define _sgu_d3d11_CreateQuery(self, desc, q) (self)->CreateQuery(desc, q)
#define _sgu_d3d11_Begin(self, async) (self)->Begin(async)
#define _sgu_d3d11_End(self, async) (self)->End(async)
#define _sgu_d3d11_GetData(self, async, data, size, flags) (self)->GetData(async, data, size, flags)
#define _sgu_d3d11_GetDesc2D(self, desc) (self)->GetDesc(desc)
#define _sgu_d3d11_CopyResource(self, dst, src) (self)->CopyResource(dst, src)
#else
#define _sgu_d3d11_CreateQuery(self, desc, q) (self)->lpVtbl->CreateQuery(self, desc, q)
#define _sgu_d3d11_Begin(self, async) (self)->lpVtbl->Begin(self, (ID3D11Asynchronous*)(async))
#define _sgu_d3d11_End(self, async) (self)->lpVtbl->End(self, (ID3D11Asynchronous*)(async))
#define _sgu_d3d11_GetData(self, async, data, size, flags) (self)->lpVtbl->GetData(self, (ID3D11Asynchronous*)(async), data, size, flags)
#define _sgu_d3d11_GetDesc2D(self, desc) (self)->lpVtbl->GetDesc(self, desc)
#define _sgu_d3d11_CopyResource(self, dst, src) (self)->lpVtbl->CopyResource(self, (ID3D11Resource*)(dst), (ID3D11Resource*)(src))
#endif

#define _SGU_D3D11_GPU_TIMING_FRAMES (4)
typedef struct {
    ID3D11Query* disjoint;
    ID3D11Query* queries[2 + SG_GPU_PASS_TIMING_MAX_PASSES * 2];
    uint64_t frame_index;
    uint32_t pass_count;
    int active_pass;
    bool pending;
    char labels[SG_GPU_PASS_TIMING_MAX_PASSES][SG_GPU_PASS_TIMING_LABEL_SIZE];
} _sgu_d3d11_gpu_timing_frame_t;
static struct {
    ID3D11Device* device;
    ID3D11DeviceContext* context;
    int current_slot;
    _sgu_d3d11_gpu_timing_frame_t frames[_SGU_D3D11_GPU_TIMING_FRAMES];
} _sgu_d3d11_gpu_timing;

_SOKOL_PRIVATE bool _sgu_d3d11_gpu_timing_make_query(ID3D11Query** query, D3D11_QUERY type) {
    if (*query) return true;
    D3D11_QUERY_DESC desc;
    memset(&desc, 0, sizeof(desc));
    desc.Query = type;
    return SUCCEEDED(_sgu_d3d11_CreateQuery(_sgu_d3d11_gpu_timing.device, &desc, query));
}

_SOKOL_PRIVATE void _sgu_d3d11_gpu_timing_shutdown(void) {
    for (int i = 0; i < _SGU_D3D11_GPU_TIMING_FRAMES; ++i) {
        _sgu_d3d11_gpu_timing_frame_t* frame = &_sgu_d3d11_gpu_timing.frames[i];
        if (frame->disjoint) _sg_d3d11_Release(frame->disjoint);
        for (int j = 0; j < 2 + SG_GPU_PASS_TIMING_MAX_PASSES * 2; ++j) {
            if (frame->queries[j]) _sg_d3d11_Release(frame->queries[j]);
        }
    }
    if (_sgu_d3d11_gpu_timing.context) _sg_d3d11_Release(_sgu_d3d11_gpu_timing.context);
    if (_sgu_d3d11_gpu_timing.device) _sg_d3d11_Release(_sgu_d3d11_gpu_timing.device);
    memset(&_sgu_d3d11_gpu_timing, 0, sizeof(_sgu_d3d11_gpu_timing));
    _sgu_d3d11_gpu_timing.current_slot = -1;
}

_SOKOL_PRIVATE bool _sgu_d3d11_gpu_timing_initialize(void) {
    _sgu_d3d11_gpu_timing.device = _sg.d3d11.dev;
    _sgu_d3d11_gpu_timing.context = _sg.d3d11.ctx;
    if (!_sgu_d3d11_gpu_timing.device || !_sgu_d3d11_gpu_timing.context) {
        _sgu_d3d11_gpu_timing.device = NULL;
        _sgu_d3d11_gpu_timing.context = NULL;
        return false;
    }
    _sg_d3d11_AddRef(_sgu_d3d11_gpu_timing.device);
    _sg_d3d11_AddRef(_sgu_d3d11_gpu_timing.context);
    _sgu_d3d11_gpu_timing.current_slot = -1;
    for (int i = 0; i < _SGU_D3D11_GPU_TIMING_FRAMES; ++i) {
        _sgu_d3d11_gpu_timing_frame_t* frame = &_sgu_d3d11_gpu_timing.frames[i];
        frame->active_pass = -1;
        if (!_sgu_d3d11_gpu_timing_make_query(&frame->disjoint, D3D11_QUERY_TIMESTAMP_DISJOINT) ||
            !_sgu_d3d11_gpu_timing_make_query(&frame->queries[0], D3D11_QUERY_TIMESTAMP) ||
            !_sgu_d3d11_gpu_timing_make_query(&frame->queries[1], D3D11_QUERY_TIMESTAMP)) {
            _sgu_d3d11_gpu_timing_shutdown();
            return false;
        }
    }
    return true;
}

_SOKOL_PRIVATE void _sgu_d3d11_gpu_timing_begin_pass(const sg_pass* pass) {
    if (!_sgu_gpu_pass_timing_state.enabled) return;
    int slot = _sgu_d3d11_gpu_timing.current_slot;
    ID3D11DeviceContext* context = _sgu_d3d11_gpu_timing.context;
    if (slot < 0) {
        for (int i = 0; i < _SGU_D3D11_GPU_TIMING_FRAMES; ++i) {
            if (!_sgu_d3d11_gpu_timing.frames[i].pending) { slot = i; break; }
        }
        // Keep unfinished queries intact; skip recording if the GPU is behind.
        if (slot < 0) return;
        _sgu_d3d11_gpu_timing.current_slot = slot;
        _sgu_d3d11_gpu_timing_frame_t* frame = &_sgu_d3d11_gpu_timing.frames[slot];
        frame->frame_index = _sg.frame_index;
        frame->pass_count = 0;
        _sgu_d3d11_Begin(context, frame->disjoint);
        _sgu_d3d11_End(context, frame->queries[0]);
    }
    _sgu_d3d11_gpu_timing_frame_t* frame = &_sgu_d3d11_gpu_timing.frames[slot];
    frame->active_pass = -1;
    if (frame->pass_count >= SG_GPU_PASS_TIMING_MAX_PASSES) return;
    const uint32_t index = frame->pass_count;
    if (!_sgu_d3d11_gpu_timing_make_query(&frame->queries[2 + index * 2], D3D11_QUERY_TIMESTAMP) ||
        !_sgu_d3d11_gpu_timing_make_query(&frame->queries[3 + index * 2], D3D11_QUERY_TIMESTAMP)) return;
    const char* label = pass->label ? pass->label : (pass->compute ? "compute" : "render");
    strncpy(frame->labels[index], label, SG_GPU_PASS_TIMING_LABEL_SIZE - 1);
    frame->labels[index][SG_GPU_PASS_TIMING_LABEL_SIZE - 1] = 0;
    frame->active_pass = (int)index;
    ++frame->pass_count;
    _sgu_d3d11_End(context, frame->queries[2 + index * 2]);
}

_SOKOL_PRIVATE void _sgu_d3d11_gpu_timing_end_pass(void) {
    const int slot = _sgu_d3d11_gpu_timing.current_slot;
    if (slot < 0) return;
    _sgu_d3d11_gpu_timing_frame_t* frame = &_sgu_d3d11_gpu_timing.frames[slot];
    if (frame->active_pass < 0) return;
    _sgu_d3d11_End(_sgu_d3d11_gpu_timing.context, frame->queries[3 + (uint32_t)frame->active_pass * 2]);
    frame->active_pass = -1;
}

_SOKOL_PRIVATE void _sgu_d3d11_gpu_timing_commit(void) {
    const int slot = _sgu_d3d11_gpu_timing.current_slot;
    if (slot < 0) return;
    _sgu_d3d11_gpu_timing_frame_t* frame = &_sgu_d3d11_gpu_timing.frames[slot];
    _sgu_d3d11_End(_sgu_d3d11_gpu_timing.context, frame->queries[1]);
    _sgu_d3d11_End(_sgu_d3d11_gpu_timing.context, frame->disjoint);
    frame->pending = true;
    _sgu_d3d11_gpu_timing.current_slot = -1;
}

_SOKOL_PRIVATE int _sgu_d3d11_gpu_timing_poll(sg_gpu_pass_timing* timings, int max_timings) {
    _sgu_d3d11_gpu_timing_frame_t* oldest = NULL;
    for (int i = 0; i < _SGU_D3D11_GPU_TIMING_FRAMES; ++i) {
        _sgu_d3d11_gpu_timing_frame_t* frame = &_sgu_d3d11_gpu_timing.frames[i];
        if (frame->pending && (!oldest || frame->frame_index < oldest->frame_index)) oldest = frame;
    }
    if (!oldest) return 0;
    ID3D11DeviceContext* context = _sgu_d3d11_gpu_timing.context;
    D3D11_QUERY_DATA_TIMESTAMP_DISJOINT disjoint;
    HRESULT status = _sgu_d3d11_GetData(context, oldest->disjoint, &disjoint, sizeof(disjoint), D3D11_ASYNC_GETDATA_DONOTFLUSH);
    if (status == S_FALSE) return 0;
    if (FAILED(status) || disjoint.Disjoint || !disjoint.Frequency) { oldest->pending = false; return 0; }
    uint64_t results[2 + SG_GPU_PASS_TIMING_MAX_PASSES * 2];
    const uint32_t queries = 2 + oldest->pass_count * 2;
    for (uint32_t i = 0; i < queries; ++i) {
        status = _sgu_d3d11_GetData(context, oldest->queries[i], &results[i], sizeof(results[i]), D3D11_ASYNC_GETDATA_DONOTFLUSH);
        if (status == S_FALSE) return 0;
        if (FAILED(status)) { oldest->pending = false; return 0; }
    }
    int count = 0;
    for (uint32_t i = 0; i <= oldest->pass_count && count < max_timings; ++i) {
        sg_gpu_pass_timing* timing = &timings[count++];
        const char* label = i == 0 ? "Frame" : oldest->labels[i - 1];
        strncpy(timing->label, label, SG_GPU_PASS_TIMING_LABEL_SIZE - 1);
        timing->label[SG_GPU_PASS_TIMING_LABEL_SIZE - 1] = 0;
        timing->frame_index = oldest->frame_index;
        timing->milliseconds = (double)(results[i * 2 + 1] - results[i * 2]) * 1000.0 / (double)disjoint.Frequency;
    }
    oldest->pending = false;
    return count;
}
#endif /* SOKOL_D3D11 */

/*--- GPU Pass Timings: Trace Hooks -----------------------------------------*/
_SOKOL_PRIVATE void _sgu_gpu_timing_trace_begin_pass(const sg_pass* pass, void* user_data) {
    _sgu_gpu_pass_timing_state_t* state = (_sgu_gpu_pass_timing_state_t*)user_data;
#if defined(SOKOL_VULKAN)
    _sgu_vk_gpu_timing_begin_pass(pass);
#elif defined(SOKOL_D3D11)
    _sgu_d3d11_gpu_timing_begin_pass(pass);
#endif
    if (state->previous_hooks.begin_pass) {
        state->previous_hooks.begin_pass(pass, state->previous_hooks.user_data);
    }
}

_SOKOL_PRIVATE void _sgu_gpu_timing_trace_end_pass(void* user_data) {
    _sgu_gpu_pass_timing_state_t* state = (_sgu_gpu_pass_timing_state_t*)user_data;
#if defined(SOKOL_METAL)
    _sgu_mtl_gpu_timing_end_pass();
#elif defined(SOKOL_VULKAN)
    _sgu_vk_gpu_timing_end_pass();
#elif defined(SOKOL_D3D11)
    _sgu_d3d11_gpu_timing_end_pass();
#endif
    if (state->previous_hooks.end_pass) {
        state->previous_hooks.end_pass(state->previous_hooks.user_data);
    }
}

_SOKOL_PRIVATE void _sgu_gpu_timing_trace_commit(void* user_data) {
    _sgu_gpu_pass_timing_state_t* state = (_sgu_gpu_pass_timing_state_t*)user_data;
#if defined(SOKOL_METAL)
    _sgu_mtl_gpu_timing_commit();
#elif defined(SOKOL_D3D11)
    _sgu_d3d11_gpu_timing_commit();
#endif
    if (state->previous_hooks.commit) {
        state->previous_hooks.commit(state->previous_hooks.user_data);
    }
}

/*--- Metal Backend ----------------------------------------------------------*/
#if defined(SOKOL_METAL)

#if !defined(__OBJC__)
#error "Metal implementation requires Objective-C"
#endif
#import <Metal/Metal.h>

typedef struct {
    id<MTLBuffer> buffer;
    id<MTLCommandBuffer> cmd_buffer;
    int width;
    int height;
    int padded_bytes_per_row;
    int bytes_per_row;
} _sgu_mtl_readback_request_t;

_SOKOL_PRIVATE void* _sgu_mtl_readback_request(sg_image img) {
    _sg_image_t* img_ptr = _sg_lookup_image(img.id);
    if (!img_ptr || img_ptr->slot.state != SG_RESOURCESTATE_VALID) {
        return NULL;
    }

    int slot = img_ptr->cmn.active_slot;
    int mtl_id = img_ptr->mtl.tex[slot];
    id<MTLTexture> tex = (id<MTLTexture>)_sg.mtl.idpool.pool[(NSUInteger)mtl_id];
    if (!tex) {
        return NULL;
    }

    id<MTLDevice> device = _sg.mtl.device;
    int width = img_ptr->cmn.width;
    int height = img_ptr->cmn.height;
    int bytes_per_pixel = 4; // Assuming RGBA8
    int bytes_per_row = width * bytes_per_pixel;
    int padded_bytes_per_row = (bytes_per_row + 255) & ~255;
    int buffer_size = padded_bytes_per_row * height;

    id<MTLBuffer> read_buffer = [device newBufferWithLength:(NSUInteger)buffer_size options:MTLResourceStorageModeShared];
    id<MTLCommandQueue> queue = _sg.mtl.cmd_queue;
    id<MTLCommandBuffer> cmd_buffer = [queue commandBuffer];
    id<MTLBlitCommandEncoder> blit_encoder = [cmd_buffer blitCommandEncoder];

    [blit_encoder copyFromTexture:tex
                   sourceSlice:0
                   sourceLevel:0
                  sourceOrigin:MTLOriginMake(0, 0, 0)
                    sourceSize:MTLSizeMake((NSUInteger)width, (NSUInteger)height, 1)
                      toBuffer:read_buffer
             destinationOffset:0
        destinationBytesPerRow:(NSUInteger)padded_bytes_per_row
      destinationBytesPerImage:(NSUInteger)buffer_size];

    [blit_encoder endEncoding];
    [cmd_buffer commit];

    _sgu_mtl_readback_request_t* req = (_sgu_mtl_readback_request_t*) malloc(sizeof(_sgu_mtl_readback_request_t));
    req->buffer = read_buffer;
    req->cmd_buffer = cmd_buffer;
#if !__has_feature(objc_arc)
    [req->cmd_buffer retain];
#endif
    req->width = width;
    req->height = height;
    req->padded_bytes_per_row = padded_bytes_per_row;
    req->bytes_per_row = bytes_per_row;

    return (void*)req;
}

_SOKOL_PRIVATE bool _sgu_mtl_readback_is_ready(void* request) {
    _sgu_mtl_readback_request_t* req = (_sgu_mtl_readback_request_t*)request;
    return [req->cmd_buffer status] == MTLCommandBufferStatusCompleted;
}

_SOKOL_PRIVATE void _sgu_mtl_readback_wait(void* request) {
    _sgu_mtl_readback_request_t* req = (_sgu_mtl_readback_request_t*)request;
    if (req->cmd_buffer) {
        int timeout_ms = GFX_READBACK_TIMEOUT_MS;
        while (timeout_ms > 0) {
            MTLCommandBufferStatus status = [req->cmd_buffer status];
            if (status >= MTLCommandBufferStatusCompleted) {
                break;
            }
            [NSThread sleepForTimeInterval:0.001];
            timeout_ms--;
        }
    }
}

_SOKOL_PRIVATE void _sgu_mtl_readback_copy_data(void* request, void* out_pixels) {
    _sgu_mtl_readback_request_t* req = (_sgu_mtl_readback_request_t*)request;
    uint8_t* src = (uint8_t*)[req->buffer contents];
    uint8_t* dst = (uint8_t*)out_pixels;

    if (req->padded_bytes_per_row == req->bytes_per_row) {
        memcpy(dst, src, (size_t)req->width * (size_t)req->height * 4);
    } else {
        for (int i = 0; i < req->height; ++i) {
            memcpy(dst + (size_t)i * (size_t)req->bytes_per_row, src + (size_t)i * (size_t)req->padded_bytes_per_row, (size_t)req->bytes_per_row);
        }
    }
}

_SOKOL_PRIVATE void _sgu_mtl_readback_destroy(void* request) {
    _sgu_mtl_readback_request_t* req = (_sgu_mtl_readback_request_t*)request;
#if !__has_feature(objc_arc)
    [req->buffer release];
    [req->cmd_buffer release];
#endif
    free(req);
}

/*
    Metal pipeline compiles: background render pipelines and the binary archive.

    Callers redirect sokol_gfx.h's two pipeline creates to the category methods
    below with
        #define newRenderPipelineStateWithDescriptor newSguRenderPipelineStateWithDescriptor
        #define newComputePipelineStateWithDescriptor newSguComputePipelineStateWithDescriptor
    around the sokol_gfx.h include only. Both defines must be gone (#undef)
    before this header is included. The methods below call Metal's real
    selectors, and with the defines still active they would call themselves.
    The caller also declares the two methods in an @interface of the
    NSObject category SguMetalPipelineCompilation before sokol_gfx.h so the
    selectors are known there.

    Render pipelines: with sgu_mtl_set_pipeline_async(true) on the calling
    thread, a create that misses the process-wide cache starts a background
    compile and fails with a "pending" error; sgu_mtl_pipeline_create_pending()
    then returns true until the next render create on that thread. A later create
    of the same pipeline returns the finished state at once. Entries, and the
    shader functions they hold, live for the whole process.

    Binary archive: one MTLBinaryArchive holds the compiled code of every
    pipeline built this run. The host saves its bytes between runs
    (sgu_mtl_get_pipeline_cache_data) and hands them back at the next start
    (sgu_mtl_set_pipeline_cache_data), so a pipeline built in an earlier run
    loads without compiling. Each create lists the archive in its descriptor.
    Adding a pipeline to the archive recompiles it, so adds run on a private
    serial queue and never block the calling thread. The archive lives for the
    whole process.
*/
#include <pthread.h>

#if __has_feature(objc_arc)
#define _SGU_MTL_ASSIGN(var, obj) var = (obj)
#define _SGU_MTL_PSO_DROP(obj) ((void)0)
#define _SGU_MTL_NEW_RESULT(obj) (obj)
#else
// The (id) casts let callers pass nil, which is nullptr in Objective-C++.
#define _SGU_MTL_ASSIGN(var, obj) do { id _sgu_new = [(id)(obj) retain]; [(id)(var) release]; var = _sgu_new; } while (0)
#define _SGU_MTL_NEW_RESULT(obj) [(id)(obj) retain]
#define _SGU_MTL_PSO_DROP(obj) [(id)(obj) release]
#endif

/* Entry for one render pipeline; the functions stay retained so Metal cannot
   reuse their addresses for other functions while the key lives. */
@interface _SguMtlPipelineEntry : NSObject
@property (nonatomic, retain) id<MTLFunction> vertex;
@property (nonatomic, retain) id<MTLFunction> fragment;
@property (nonatomic, retain) id<MTLRenderPipelineState> state; /* nil while in flight or after failure */
@property (nonatomic) BOOL finished;
@end
@implementation _SguMtlPipelineEntry
@end

/* Guards the pipeline map and the archive state; Metal completion handlers run on Metal threads. */
static pthread_mutex_t _sgu_mtl_pso_mutex = PTHREAD_MUTEX_INITIALIZER;
static NSMutableDictionary* _sgu_mtl_pso_map;      /* NSData key -> _SguMtlPipelineEntry */
static __thread bool _sgu_mtl_pso_async;
static __thread bool _sgu_mtl_pso_pending;

static NSData* _sgu_mtl_archive_saved;             /* bytes from the host, until the archive exists */
static NSData* _sgu_mtl_archive_serialized;        /* bytes from the sizing call of get_pipeline_cache_data */
static id _sgu_mtl_archive;                        /* id<MTLBinaryArchive>, process lifetime */
static id _sgu_mtl_archive_device;                 /* id<MTLDevice>, for the identity string */
static bool _sgu_mtl_archive_tried;
static bool _sgu_mtl_archive_dirty;
static dispatch_queue_t _sgu_mtl_archive_queue;
static NSMutableSet* _sgu_mtl_archive_added;       /* NSData keys already added */

static void _sgu_mtl_key_add(NSMutableData* key, uint64_t value) {
    [key appendBytes:&value length:sizeof(value)];
}

/* Fields of MTLRenderPipelineDescriptor that change the compiled state. The
   label is left out. MTLFunction pointers stand for the shader code. */
static NSData* _sgu_mtl_pso_key(MTLRenderPipelineDescriptor* desc) {
    NSMutableData* key = [NSMutableData dataWithCapacity:200 * sizeof(uint64_t)];
    _sgu_mtl_key_add(key, (uint64_t)(uintptr_t)(__bridge void*)desc.vertexFunction);
    _sgu_mtl_key_add(key, (uint64_t)(uintptr_t)(__bridge void*)desc.fragmentFunction);
    _sgu_mtl_key_add(key, desc.rasterSampleCount);
    _sgu_mtl_key_add(key, desc.alphaToCoverageEnabled);
    _sgu_mtl_key_add(key, desc.alphaToOneEnabled);
    _sgu_mtl_key_add(key, desc.rasterizationEnabled);
    _sgu_mtl_key_add(key, desc.inputPrimitiveTopology);
    _sgu_mtl_key_add(key, desc.depthAttachmentPixelFormat);
    _sgu_mtl_key_add(key, desc.stencilAttachmentPixelFormat);
    /* Metal allows 8 color attachments and 31 buffer slots per stage. */
    for (NSUInteger i = 0; i < 8; ++i) {
        MTLRenderPipelineColorAttachmentDescriptor* color = desc.colorAttachments[i];
        _sgu_mtl_key_add(key, color.pixelFormat);
        _sgu_mtl_key_add(key, color.writeMask);
        _sgu_mtl_key_add(key, color.blendingEnabled);
        _sgu_mtl_key_add(key, color.rgbBlendOperation);
        _sgu_mtl_key_add(key, color.alphaBlendOperation);
        _sgu_mtl_key_add(key, color.sourceRGBBlendFactor);
        _sgu_mtl_key_add(key, color.destinationRGBBlendFactor);
        _sgu_mtl_key_add(key, color.sourceAlphaBlendFactor);
        _sgu_mtl_key_add(key, color.destinationAlphaBlendFactor);
    }
    MTLVertexDescriptor* vertex = desc.vertexDescriptor;
    for (NSUInteger i = 0; i < 31; ++i) {
        MTLVertexAttributeDescriptor* attribute = vertex.attributes[i];
        _sgu_mtl_key_add(key, attribute.format);
        _sgu_mtl_key_add(key, attribute.offset);
        _sgu_mtl_key_add(key, attribute.bufferIndex);
        MTLVertexBufferLayoutDescriptor* layout = vertex.layouts[i];
        _sgu_mtl_key_add(key, layout.stride);
        _sgu_mtl_key_add(key, layout.stepFunction);
        _sgu_mtl_key_add(key, layout.stepRate);
        _sgu_mtl_key_add(key, desc.vertexBuffers[i].mutability);
        _sgu_mtl_key_add(key, desc.fragmentBuffers[i].mutability);
    }
    return key;
}

static NSData* _sgu_mtl_compute_key(MTLComputePipelineDescriptor* desc) {
    NSMutableData* key = [NSMutableData dataWithCapacity:3 * sizeof(uint64_t)];
    _sgu_mtl_key_add(key, (uint64_t)(uintptr_t)(__bridge void*)desc.computeFunction);
    _sgu_mtl_key_add(key, desc.threadGroupSizeIsMultipleOfThreadExecutionWidth);
    _sgu_mtl_key_add(key, desc.maxTotalThreadsPerThreadgroup);
    return key;
}

/* Returns the archive, or nil when the OS has none or creation failed. The
   result is borrowed; the archive is never released. */
static id _sgu_mtl_archive_get(id<MTLDevice> device) {
    pthread_mutex_lock(&_sgu_mtl_pso_mutex);
    if (!_sgu_mtl_archive_tried) {
        _sgu_mtl_archive_tried = true;
        if (@available(macOS 11.0, iOS 14.0, *)) {
            _SGU_MTL_ASSIGN(_sgu_mtl_archive_device, device);
            MTLBinaryArchiveDescriptor* descriptor = [[MTLBinaryArchiveDescriptor alloc] init];
            NSString* path = nil;
            if (_sgu_mtl_archive_saved.length > 0) {
                path = [NSTemporaryDirectory() stringByAppendingPathComponent:
                    [NSString stringWithFormat:@"sgu-load-%@.metalarchive", [[NSUUID UUID] UUIDString]]];
                if ([_sgu_mtl_archive_saved writeToFile:path atomically:NO]) {
                    descriptor.url = [NSURL fileURLWithPath:path];
                }
            }
            NSError* error = nil;
            id<MTLBinaryArchive> archive = [device newBinaryArchiveWithDescriptor:descriptor error:&error];
            if (nil == archive && descriptor.url) {
                /* Bytes from another device or OS build: start empty. */
                descriptor.url = nil;
                archive = [device newBinaryArchiveWithDescriptor:descriptor error:&error];
            }
            _SGU_MTL_PSO_DROP(descriptor);
            if (path) {
                [[NSFileManager defaultManager] removeItemAtPath:path error:nil];
            }
            _SGU_MTL_ASSIGN(_sgu_mtl_archive_saved, nil);
            if (archive) {
                _sgu_mtl_archive = archive; /* the +1 from newBinaryArchive stays owned here */
                _sgu_mtl_archive_queue = dispatch_queue_create("sokol.metal.pipeline_archive", DISPATCH_QUEUE_SERIAL);
                _sgu_mtl_archive_added = [[NSMutableSet alloc] init];
            }
        }
    }
    id archive = _sgu_mtl_archive;
    pthread_mutex_unlock(&_sgu_mtl_pso_mutex);
    return archive;
}

/* Records the key; returns the queue to add on, or nil when already added. */
static dispatch_queue_t _sgu_mtl_archive_claim(NSData* key) {
    dispatch_queue_t queue = nil;
    pthread_mutex_lock(&_sgu_mtl_pso_mutex);
    if (![_sgu_mtl_archive_added containsObject:key]) {
        [_sgu_mtl_archive_added addObject:key];
        queue = _sgu_mtl_archive_queue;
    }
    pthread_mutex_unlock(&_sgu_mtl_pso_mutex);
    return queue;
}

static void _sgu_mtl_archive_attach_render(id archive, MTLRenderPipelineDescriptor* descriptor) {
    if (archive) {
        if (@available(macOS 11.0, iOS 14.0, *)) {
            descriptor.binaryArchives = @[ (id<MTLBinaryArchive>)archive ];
        }
    }
}

static void _sgu_mtl_archive_attach_compute(id archive, MTLComputePipelineDescriptor* descriptor) {
    if (archive) {
        if (@available(macOS 11.0, iOS 14.0, *)) {
            descriptor.binaryArchives = @[ (id<MTLBinaryArchive>)archive ];
        }
    }
}

/* The block holds its own copy of the descriptor until it runs; the caller keeps its descriptor. */
static void _sgu_mtl_archive_add_render(id archive, MTLRenderPipelineDescriptor* descriptor, NSData* key) {
    if (nil == archive) {
        return;
    }
    if (@available(macOS 11.0, iOS 14.0, *)) {
        dispatch_queue_t queue = _sgu_mtl_archive_claim(key);
        if (nil == queue) {
            return;
        }
        MTLRenderPipelineDescriptor* copy = [descriptor copy];
        dispatch_async(queue, ^{
            NSError* error = nil;
            if ([(id<MTLBinaryArchive>)archive addRenderPipelineFunctionsWithDescriptor:copy error:&error]) {
                pthread_mutex_lock(&_sgu_mtl_pso_mutex);
                _sgu_mtl_archive_dirty = true;
                pthread_mutex_unlock(&_sgu_mtl_pso_mutex);
            }
            _SGU_MTL_PSO_DROP(copy);
        });
    }
}

static void _sgu_mtl_archive_add_compute(id archive, MTLComputePipelineDescriptor* descriptor) {
    if (nil == archive) {
        return;
    }
    if (@available(macOS 11.0, iOS 14.0, *)) {
        dispatch_queue_t queue = _sgu_mtl_archive_claim(_sgu_mtl_compute_key(descriptor));
        if (nil == queue) {
            return;
        }
        MTLComputePipelineDescriptor* copy = [descriptor copy];
        dispatch_async(queue, ^{
            NSError* error = nil;
            if ([(id<MTLBinaryArchive>)archive addComputePipelineFunctionsWithDescriptor:copy error:&error]) {
                pthread_mutex_lock(&_sgu_mtl_pso_mutex);
                _sgu_mtl_archive_dirty = true;
                pthread_mutex_unlock(&_sgu_mtl_pso_mutex);
            }
            _SGU_MTL_PSO_DROP(copy);
        });
    }
}

@implementation NSObject (SguMetalPipelineCompilation)
/* Returns +1, like the Metal method it replaces. */
- (id<MTLRenderPipelineState>)newSguRenderPipelineStateWithDescriptor:(MTLRenderPipelineDescriptor*)descriptor error:(NSError**)error {
    id<MTLDevice> device = (id<MTLDevice>)self;
    _sgu_mtl_pso_pending = false;
    const bool async = _sgu_mtl_pso_async;
    NSData* key = _sgu_mtl_pso_key(descriptor);
    bool start = false;
    bool pending = false;
    id<MTLRenderPipelineState> found_state = nil;
    pthread_mutex_lock(&_sgu_mtl_pso_mutex);
    if (nil == _sgu_mtl_pso_map) {
        _sgu_mtl_pso_map = [[NSMutableDictionary alloc] init];
    }
    _SguMtlPipelineEntry* entry = _sgu_mtl_pso_map[key];
    if (entry) {
        if (entry.state) {
            found_state = entry.state;
        } else if (!entry.finished && async) {
            /* In flight: wait for it only when the caller wants a result now. */
            pending = true;
        }
        /* A failed background compile falls through so Sokol logs Metal's error. */
    } else if (async) {
        _SguMtlPipelineEntry* fresh = [[_SguMtlPipelineEntry alloc] init];
        fresh.vertex = descriptor.vertexFunction;
        fresh.fragment = descriptor.fragmentFunction;
        _sgu_mtl_pso_map[key] = fresh;
        _SGU_MTL_PSO_DROP(fresh);
        start = true;
    }
    pthread_mutex_unlock(&_sgu_mtl_pso_mutex);
    if (found_state) {
        return _SGU_MTL_NEW_RESULT(found_state);
    }
    if (pending) {
        _sgu_mtl_pso_pending = true;
        if (error) {
            *error = [NSError errorWithDomain:@"SguMetalPipelinePending" code:0 userInfo:nil];
        }
        return nil;
    }
    id archive = _sgu_mtl_archive_get(device);
    _sgu_mtl_archive_attach_render(archive, descriptor);
    if (!start) {
        id<MTLRenderPipelineState> state = [device newRenderPipelineStateWithDescriptor:descriptor error:error];
        if (state) {
            _sgu_mtl_archive_add_render(archive, descriptor, key);
        }
        return state;
    }
    /* The caller releases its descriptor after this call. The copy lives until
       the completion handler runs, which Metal calls on one of its own threads. */
    MTLRenderPipelineDescriptor* copy = [descriptor copy];
    [device newRenderPipelineStateWithDescriptor:copy
                               completionHandler:^(id<MTLRenderPipelineState> state, NSError* err) {
        (void)err;
        pthread_mutex_lock(&_sgu_mtl_pso_mutex);
        _SguMtlPipelineEntry* done = _sgu_mtl_pso_map[key];
        done.state = state;
        done.finished = YES;
        pthread_mutex_unlock(&_sgu_mtl_pso_mutex);
        if (state) {
            _sgu_mtl_archive_add_render(archive, copy, key);
        }
        _SGU_MTL_PSO_DROP(copy);
    }];
    _sgu_mtl_pso_pending = true;
    if (error) {
        *error = [NSError errorWithDomain:@"SguMetalPipelinePending" code:0 userInfo:nil];
    }
    return nil;
}

/* Compute pipelines stay synchronous; only the archive hookup is added. */
- (id<MTLComputePipelineState>)newSguComputePipelineStateWithDescriptor:(MTLComputePipelineDescriptor*)descriptor
                                                                options:(MTLPipelineOption)options
                                                             reflection:(MTLAutoreleasedComputePipelineReflection*)reflection
                                                                  error:(NSError**)error {
    id<MTLDevice> device = (id<MTLDevice>)self;
    id archive = _sgu_mtl_archive_get(device);
    _sgu_mtl_archive_attach_compute(archive, descriptor);
    id<MTLComputePipelineState> state = [device newComputePipelineStateWithDescriptor:descriptor
                                                                              options:options
                                                                           reflection:reflection
                                                                                error:error];
    if (state) {
        _sgu_mtl_archive_add_compute(archive, descriptor);
    }
    return state;
}
@end

SOKOL_API_IMPL void sgu_mtl_set_pipeline_async(bool allowed) {
    _sgu_mtl_pso_async = allowed;
    /* Also clears the pending flag, so a compute create, which never reaches
       the render hook, cannot read a stale one. */
    if (allowed) {
        _sgu_mtl_pso_pending = false;
    }
}

SOKOL_API_IMPL bool sgu_mtl_pipeline_create_pending(void) {
    return _sgu_mtl_pso_pending;
}

SOKOL_API_IMPL void sgu_mtl_set_pipeline_cache_data(const void* data, size_t size) {
    pthread_mutex_lock(&_sgu_mtl_pso_mutex);
    if (!_sgu_mtl_archive_tried) {
        _SGU_MTL_ASSIGN(_sgu_mtl_archive_saved, (data && size > 0) ? [NSData dataWithBytes:data length:size] : nil);
    }
    pthread_mutex_unlock(&_sgu_mtl_pso_mutex);
}

/* Serializes the archive after queued adds finish. Returns nil on failure. */
static NSData* _sgu_mtl_archive_serialize(void) {
    pthread_mutex_lock(&_sgu_mtl_pso_mutex);
    id archive = _sgu_mtl_archive;
    dispatch_queue_t queue = _sgu_mtl_archive_queue;
    pthread_mutex_unlock(&_sgu_mtl_pso_mutex);
    if (nil == archive || nil == queue) {
        return nil;
    }
    NSData* bytes = nil;
    if (@available(macOS 11.0, iOS 14.0, *)) {
        /* Let queued adds finish so the saved bytes include them. */
        dispatch_sync(queue, ^{});
        NSURL* url = [NSURL fileURLWithPath:[NSTemporaryDirectory() stringByAppendingPathComponent:
            [NSString stringWithFormat:@"sgu-save-%@.metalarchive", [[NSUUID UUID] UUIDString]]]];
        NSError* error = nil;
        if ([(id<MTLBinaryArchive>)archive serializeToURL:url error:&error]) {
            bytes = [NSData dataWithContentsOfURL:url];
        }
        [[NSFileManager defaultManager] removeItemAtURL:url error:nil];
    }
    return (bytes.length > 0) ? bytes : nil;
}

SOKOL_API_IMPL size_t sgu_mtl_get_pipeline_cache_data(void* out, size_t capacity) {
    NSData* bytes = nil;
    pthread_mutex_lock(&_sgu_mtl_pso_mutex);
    bytes = _sgu_mtl_archive_serialized;
    pthread_mutex_unlock(&_sgu_mtl_pso_mutex);
    if (nil == bytes) {
        bytes = _sgu_mtl_archive_serialize();
    }
    if (nil == bytes) {
        return 0;
    }
    pthread_mutex_lock(&_sgu_mtl_pso_mutex);
    if (out) {
        /* The sizing call's bytes serve the copy call, then go. */
        memcpy(out, bytes.bytes, (capacity < bytes.length) ? capacity : bytes.length);
        _SGU_MTL_ASSIGN(_sgu_mtl_archive_serialized, nil);
    } else {
        _SGU_MTL_ASSIGN(_sgu_mtl_archive_serialized, bytes);
    }
    pthread_mutex_unlock(&_sgu_mtl_pso_mutex);
    return bytes.length;
}

SOKOL_API_IMPL void sgu_mtl_shutdown_pipeline_cache(void) {
    pthread_mutex_lock(&_sgu_mtl_pso_mutex);
    dispatch_queue_t queue = _sgu_mtl_archive_queue;
    pthread_mutex_unlock(&_sgu_mtl_pso_mutex);
    if (queue) {
        dispatch_sync(queue, ^{});
    }
    pthread_mutex_lock(&_sgu_mtl_pso_mutex);
    _SGU_MTL_ASSIGN(_sgu_mtl_archive, nil);
    _SGU_MTL_ASSIGN(_sgu_mtl_archive_device, nil);
    _SGU_MTL_ASSIGN(_sgu_mtl_archive_serialized, nil);
    _SGU_MTL_ASSIGN(_sgu_mtl_archive_added, nil);
    _SGU_MTL_ASSIGN(_sgu_mtl_archive_saved, nil);
    _sgu_mtl_archive_queue = nil; /* dispatch queues are Objective-C objects here; release it under manual counting */
#if !__has_feature(objc_arc)
    [queue release];
#endif
    _sgu_mtl_archive_tried = false;
    _sgu_mtl_archive_dirty = false;
    pthread_mutex_unlock(&_sgu_mtl_pso_mutex);
}

SOKOL_API_IMPL int sgu_mtl_pipeline_cache_identity(char* out, size_t capacity) {
    id<MTLDevice> device = nil;
    pthread_mutex_lock(&_sgu_mtl_pso_mutex);
    device = _sgu_mtl_archive_device;
    pthread_mutex_unlock(&_sgu_mtl_pso_mutex);
    if (nil == device && _sg.mtl.valid) {
        device = _sg.mtl.device;
    }
    if (nil == device) {
        return 0;
    }
    NSString* identity = [NSString stringWithFormat:@"%@|%@|%llu", device.name,
        NSProcessInfo.processInfo.operatingSystemVersionString, (unsigned long long)device.registryID];
    const char* text = identity.UTF8String;
    if (nil == text) {
        return 0;
    }
    const size_t length = strlen(text);
    if (out && capacity > 0) {
        const size_t n = (length < capacity - 1) ? length : capacity - 1;
        memcpy(out, text, n);
        out[n] = 0;
    }
    return (int)length;
}

#endif /* SOKOL_METAL */

/*--- GL Backend -------------------------------------------------------------*/
#if defined(_SOKOL_ANY_GL)

typedef struct {
    GLuint pbo;
    GLsync sync;
    int width;
    int height;
    int bytes_per_row;
} _sgu_gl_readback_request_t;

_SOKOL_PRIVATE void* _sgu_gl_readback_request(sg_image img) {
    _sg_image_t* img_ptr = _sg_lookup_image(img.id);
    if (!img_ptr || img_ptr->slot.state != SG_RESOURCESTATE_VALID) {
        return NULL;
    }

    int slot = img_ptr->cmn.active_slot;
    GLuint tex_id = img_ptr->gl.tex[slot];
    int width = img_ptr->cmn.width;
    int height = img_ptr->cmn.height;
    int bytes_per_row = width * 4;
    int buffer_size = bytes_per_row * height;

    GLuint pbo;
    glGenBuffers(1, &pbo);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, pbo);
    glBufferData(GL_PIXEL_PACK_BUFFER, buffer_size, NULL, GL_STREAM_READ);

    GLuint prev_fbo = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, (GLint*)&prev_fbo);

    GLuint fbo = 0;
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex_id, 0);

    glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, 0);

    GLsync sync = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);

    glBindFramebuffer(GL_FRAMEBUFFER, prev_fbo);
    glDeleteFramebuffers(1, &fbo);
    glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);

    _sgu_gl_readback_request_t* req = (_sgu_gl_readback_request_t*) malloc(sizeof(_sgu_gl_readback_request_t));
    req->pbo = pbo;
    req->sync = sync;
    req->width = width;
    req->height = height;
    req->bytes_per_row = bytes_per_row;
    return (void*)req;
}

_SOKOL_PRIVATE bool _sgu_gl_readback_is_ready(void* request) {
    _sgu_gl_readback_request_t* req = (_sgu_gl_readback_request_t*)request;
    GLenum res = glClientWaitSync(req->sync, 0, 0);
    return (res == GL_ALREADY_SIGNALED || res == GL_CONDITION_SATISFIED);
}

_SOKOL_PRIVATE void _sgu_gl_readback_wait(void* request) {
    _sgu_gl_readback_request_t* req = (_sgu_gl_readback_request_t*)request;
    glClientWaitSync(req->sync, GL_SYNC_FLUSH_COMMANDS_BIT, (GLuint64)GFX_READBACK_TIMEOUT_MS * 1000000);
}

_SOKOL_PRIVATE void _sgu_gl_readback_copy_data(void* request, void* out_pixels) {
    _sgu_gl_readback_request_t* req = (_sgu_gl_readback_request_t*)request;
    glBindBuffer(GL_PIXEL_PACK_BUFFER, req->pbo);
    void* ptr = glMapBufferRange(GL_PIXEL_PACK_BUFFER, 0, (GLsizeiptr)req->width * (GLsizeiptr)req->height * 4, GL_MAP_READ_BIT);
    if (ptr) {
        memcpy(out_pixels, ptr, (size_t)req->width * (size_t)req->height * 4);
        glUnmapBuffer(GL_PIXEL_PACK_BUFFER);
    }
    glBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
}

_SOKOL_PRIVATE void _sgu_gl_readback_destroy(void* request) {
    _sgu_gl_readback_request_t* req = (_sgu_gl_readback_request_t*)request;
    glDeleteBuffers(1, &req->pbo);
    glDeleteSync(req->sync);
    free(req);
}

#endif /* _SOKOL_ANY_GL */

/*--- D3D11 Backend ----------------------------------------------------------*/
#if defined(SOKOL_D3D11)

typedef struct {
    ID3D11Texture2D* staging_tex;
    int width;
    int height;
    int bytes_per_row;
} _sgu_d3d11_readback_request_t;

_SOKOL_PRIVATE void* _sgu_d3d11_readback_request(sg_image img) {
    _sg_image_t* img_ptr = _sg_lookup_image(img.id);
    if (!img_ptr || img_ptr->slot.state != SG_RESOURCESTATE_VALID) {
        return NULL;
    }

    int width = img_ptr->cmn.width;
    int height = img_ptr->cmn.height;
    int bytes_per_row = width * 4;

    ID3D11Device* dev = _sg.d3d11.dev;
    ID3D11DeviceContext* ctx = _sg.d3d11.ctx;
    ID3D11Texture2D* src_tex = img_ptr->d3d11.tex2d;

    D3D11_TEXTURE2D_DESC desc;
    _sgu_d3d11_GetDesc2D(src_tex, &desc);
    desc.Usage = D3D11_USAGE_STAGING;
    desc.BindFlags = 0;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    desc.MiscFlags = 0;

    ID3D11Texture2D* staging_tex = NULL;
    HRESULT hr = _sg_d3d11_CreateTexture2D(dev, &desc, NULL, &staging_tex);
    if (FAILED(hr)) {
        return NULL;
    }

    _sgu_d3d11_CopyResource(ctx, staging_tex, src_tex);

    _sgu_d3d11_readback_request_t* req = (_sgu_d3d11_readback_request_t*) malloc(sizeof(_sgu_d3d11_readback_request_t));
    req->staging_tex = staging_tex;
    req->width = width;
    req->height = height;
    req->bytes_per_row = bytes_per_row;
    return (void*)req;
}

_SOKOL_PRIVATE bool _sgu_d3d11_readback_is_ready(void* request) {
    _sgu_d3d11_readback_request_t* req = (_sgu_d3d11_readback_request_t*)request;
    ID3D11DeviceContext* ctx = _sg.d3d11.ctx;
    D3D11_MAPPED_SUBRESOURCE mapped;
    HRESULT hr = _sg_d3d11_Map(ctx, (ID3D11Resource*)req->staging_tex, 0, D3D11_MAP_READ, D3D11_MAP_FLAG_DO_NOT_WAIT, &mapped);
    if (hr == S_OK) {
        _sg_d3d11_Unmap(ctx, (ID3D11Resource*)req->staging_tex, 0);
        return true;
    }
    return false;
}

_SOKOL_PRIVATE void _sgu_d3d11_readback_wait(void* request) {
    _sgu_d3d11_readback_request_t* req = (_sgu_d3d11_readback_request_t*)request;
    ID3D11DeviceContext* ctx = _sg.d3d11.ctx;
    int timeout_ms = GFX_READBACK_TIMEOUT_MS;
    while (timeout_ms > 0) {
        D3D11_MAPPED_SUBRESOURCE mapped;
        HRESULT hr = _sg_d3d11_Map(ctx, (ID3D11Resource*)req->staging_tex, 0, D3D11_MAP_READ, D3D11_MAP_FLAG_DO_NOT_WAIT, &mapped);
        if (hr == S_OK) {
            _sg_d3d11_Unmap(ctx, (ID3D11Resource*)req->staging_tex, 0);
            break;
        }
        timeout_ms--;
    }
}

_SOKOL_PRIVATE void _sgu_d3d11_readback_copy_data(void* request, void* out_pixels) {
    _sgu_d3d11_readback_request_t* req = (_sgu_d3d11_readback_request_t*)request;
    ID3D11DeviceContext* ctx = _sg.d3d11.ctx;
    D3D11_MAPPED_SUBRESOURCE mapped;
    if (SUCCEEDED(_sg_d3d11_Map(ctx, (ID3D11Resource*)req->staging_tex, 0, D3D11_MAP_READ, 0, &mapped))) {
        if (mapped.RowPitch == (UINT)req->bytes_per_row) {
            memcpy(out_pixels, mapped.pData, (size_t)req->height * (size_t)req->bytes_per_row);
        } else {
            for (int i = 0; i < req->height; ++i) {
                memcpy((uint8_t*)out_pixels + (size_t)i * (size_t)req->bytes_per_row, (uint8_t*)mapped.pData + (size_t)i * (size_t)mapped.RowPitch, (size_t)req->bytes_per_row);
            }
        }
        _sg_d3d11_Unmap(ctx, (ID3D11Resource*)req->staging_tex, 0);
    }
}

_SOKOL_PRIVATE void _sgu_d3d11_readback_destroy(void* request) {
    _sgu_d3d11_readback_request_t* req = (_sgu_d3d11_readback_request_t*)request;
    _sg_d3d11_Release(req->staging_tex);
    free(req);
}

#endif /* SOKOL_D3D11 */

/*--- Public API Implementation ----------------------------------------------*/
#if defined(SOKOL_VULKAN)
_SOKOL_PRIVATE void* _sgu_vk_readback_request(sg_image img);
_SOKOL_PRIVATE bool _sgu_vk_readback_is_ready(void* request);
_SOKOL_PRIVATE void _sgu_vk_readback_wait(void* request);
_SOKOL_PRIVATE void _sgu_vk_readback_copy_data(void* request, void* out_pixels);
_SOKOL_PRIVATE void _sgu_vk_readback_destroy(void* request);
#endif

SOKOL_API_IMPL void* sg_readback_request(sg_image img) {
#if defined(SOKOL_METAL)
    return _sgu_mtl_readback_request(img);
#elif defined(SOKOL_VULKAN)
    return _sgu_vk_readback_request(img);
#elif defined(_SOKOL_ANY_GL)
    return _sgu_gl_readback_request(img);
#elif defined(SOKOL_D3D11)
    return _sgu_d3d11_readback_request(img);
#else
    (void)img;
    return NULL;
#endif
}

SOKOL_API_IMPL bool sg_readback_is_ready(void* request) {
    if (!request) return false;
#if defined(SOKOL_METAL)
    return _sgu_mtl_readback_is_ready(request);
#elif defined(SOKOL_VULKAN)
    return _sgu_vk_readback_is_ready(request);
#elif defined(_SOKOL_ANY_GL)
    return _sgu_gl_readback_is_ready(request);
#elif defined(SOKOL_D3D11)
    return _sgu_d3d11_readback_is_ready(request);
#else
    return false;
#endif
}

SOKOL_API_IMPL void sg_readback_wait(void* request) {
    if (!request) return;
#if defined(SOKOL_METAL)
    _sgu_mtl_readback_wait(request);
#elif defined(SOKOL_VULKAN)
    _sgu_vk_readback_wait(request);
#elif defined(_SOKOL_ANY_GL)
    _sgu_gl_readback_wait(request);
#elif defined(SOKOL_D3D11)
    _sgu_d3d11_readback_wait(request);
#endif
}

SOKOL_API_IMPL void sg_readback_copy_data(void* request, void* out_pixels) {
    if (!request || !out_pixels) return;
#if defined(SOKOL_METAL)
    _sgu_mtl_readback_copy_data(request, out_pixels);
#elif defined(SOKOL_VULKAN)
    _sgu_vk_readback_copy_data(request, out_pixels);
#elif defined(_SOKOL_ANY_GL)
    _sgu_gl_readback_copy_data(request, out_pixels);
#elif defined(SOKOL_D3D11)
    _sgu_d3d11_readback_copy_data(request, out_pixels);
#endif
}

SOKOL_API_IMPL void sg_readback_destroy(void* request) {
    if (!request) return;
#if defined(SOKOL_METAL)
    _sgu_mtl_readback_destroy(request);
#elif defined(SOKOL_VULKAN)
    _sgu_vk_readback_destroy(request);
#elif defined(_SOKOL_ANY_GL)
    _sgu_gl_readback_destroy(request);
#elif defined(SOKOL_D3D11)
    _sgu_d3d11_readback_destroy(request);
#endif
}

SOKOL_API_IMPL bool sg_gpu_pass_timings_setup(void) {
    if (!sg_isvalid()) return false;
#if !defined(SOKOL_TRACE_HOOKS)
    return false;
#else
    if (_sgu_gpu_pass_timing_state.setup) {
        return _sgu_gpu_pass_timing_state.supported;
    }
    _sgu_gpu_pass_timing_state.setup = true;
#if defined(SOKOL_METAL)
    _sgu_gpu_pass_timing_state.supported = _sgu_mtl_gpu_timing_initialize();
#elif defined(SOKOL_VULKAN)
    _sgu_gpu_pass_timing_state.supported = _sgu_vk_gpu_timing_initialize();
#elif defined(SOKOL_D3D11)
    _sgu_gpu_pass_timing_state.supported = _sgu_d3d11_gpu_timing_initialize();
#else
    _sgu_gpu_pass_timing_state.supported = false;
#endif
    if (!_sgu_gpu_pass_timing_state.supported) {
        return false;
    }
    sg_trace_hooks hooks;
    memset(&hooks, 0, sizeof(hooks));
    hooks.user_data = &_sgu_gpu_pass_timing_state;
    hooks.begin_pass = _sgu_gpu_timing_trace_begin_pass;
    hooks.end_pass = _sgu_gpu_timing_trace_end_pass;
    hooks.commit = _sgu_gpu_timing_trace_commit;
    _sgu_gpu_pass_timing_state.previous_hooks = sg_install_trace_hooks(&hooks);
    return true;
#endif
}

SOKOL_API_IMPL void sg_gpu_pass_timings_shutdown(void) {
#if defined(SOKOL_METAL)
    _sgu_mtl_gpu_timing_shutdown();
#elif defined(SOKOL_VULKAN)
    _sgu_vk_gpu_timing_shutdown();
#elif defined(SOKOL_D3D11)
    _sgu_d3d11_gpu_timing_shutdown();
#endif
    memset(&_sgu_gpu_pass_timing_state, 0, sizeof(_sgu_gpu_pass_timing_state));
}

SOKOL_API_IMPL void sg_gpu_pass_timings_set_enabled(bool enabled) {
    _sgu_gpu_pass_timing_state.enabled =
        _sgu_gpu_pass_timing_state.setup && _sgu_gpu_pass_timing_state.supported && enabled;
}

SOKOL_API_IMPL bool sg_gpu_pass_timings_supported(void) {
    return _sgu_gpu_pass_timing_state.setup && _sgu_gpu_pass_timing_state.supported;
}

SOKOL_API_IMPL int sg_gpu_pass_timings_poll(sg_gpu_pass_timing* timings, int max_timings) {
    if (!_sgu_gpu_pass_timing_state.supported || !timings || max_timings <= 0) {
        return 0;
    }
    memset(timings, 0, sizeof(sg_gpu_pass_timing) * (size_t)max_timings);
#if defined(SOKOL_METAL)
    return _sgu_mtl_gpu_timing_poll(timings, max_timings);
#elif defined(SOKOL_VULKAN)
    return _sgu_vk_gpu_timing_poll(timings, max_timings);
#elif defined(SOKOL_D3D11)
    return _sgu_d3d11_gpu_timing_poll(timings, max_timings);
#else
    return 0;
#endif
}

SOKOL_API_IMPL uint64_t sg_gpu_pass_timings_clock_ns(void) {
    if (!_sgu_gpu_pass_timing_state.supported) {
        return 0;
    }
#if defined(SOKOL_METAL)
    return _sgu_mtl_gpu_timing_clock_ns();
#else
    return 0;
#endif
}

#if defined(SOKOL_METAL)
typedef struct {
    // The receipt owns one retain; calloc stores no ARC-managed fields.
    void* command_buffer;
} _sgu_mtl_completion_t;

_SOKOL_PRIVATE bool _sgu_mtl_completion_make(_sgu_mtl_completion_t* marker) {
    memset(marker, 0, sizeof(*marker));
    if (!_sg.mtl.cmd_buffer) return false;
#if __has_feature(objc_arc)
    marker->command_buffer = (__bridge_retained void*)_sg.mtl.cmd_buffer;
#else
    marker->command_buffer = (void*)[_sg.mtl.cmd_buffer retain];
#endif
    return true;
}
_SOKOL_PRIVATE sg_submission_status _sgu_mtl_completion_poll(const _sgu_mtl_completion_t* marker) {
    if (!marker || !marker->command_buffer) return SG_SUBMISSION_UNKNOWN;
#if __has_feature(objc_arc)
    id<MTLCommandBuffer> command_buffer = (__bridge id<MTLCommandBuffer>)marker->command_buffer;
#else
    id<MTLCommandBuffer> command_buffer = (id<MTLCommandBuffer>)marker->command_buffer;
#endif
    if (command_buffer.status == MTLCommandBufferStatusCompleted) return SG_SUBMISSION_COMPLETE;
    if (command_buffer.status == MTLCommandBufferStatusError) {
        /* Poll on the caller's thread. Collection releases this marker after
           failure, so the native error is logged once for each failed buffer. */
        if (_sg.desc.logger.func) {
            /* Encoder info is present only when the buffer was made with
               MTLCommandBufferErrorOptionEncoderExecutionStatus. List the encoders
               that faulted or were affected, so a GPU timeout names its pass. */
            NSMutableString* encoders = [NSMutableString string];
            NSArray<id<MTLCommandBufferEncoderInfo>>* infos =
                command_buffer.error.userInfo[MTLCommandBufferEncoderInfoErrorKey];
            for (id<MTLCommandBufferEncoderInfo> info in infos) {
                const char* state = NULL;
                switch (info.errorState) {
                    case MTLCommandEncoderErrorStateFaulted: state = "FAULTED"; break;
                    case MTLCommandEncoderErrorStateAffected: state = "affected"; break;
                    case MTLCommandEncoderErrorStatePending: state = "pending"; break;
                    default: break;
                }
                if (!state) continue;
                [encoders appendFormat:@"\n    encoder %s: '%@'", state,
                    info.label.length ? info.label : @"<unlabeled>"];
                if (info.debugSignposts.count) {
                    [encoders appendFormat:@" signposts=%@",
                        [info.debugSignposts componentsJoinedByString:@" > "]];
                }
            }
            if (infos.count && encoders.length == 0) {
                [encoders appendFormat:@"\n    %lu encoders, none faulted or affected", (unsigned long)infos.count];
            }
            NSString* message = [NSString stringWithFormat:@"Metal command buffer '%@' failed: %@%@",
                command_buffer.label ? command_buffer.label : @"<unlabeled>",
                command_buffer.error ? command_buffer.error.description : @"no native error supplied",
                encoders];
            _sg.desc.logger.func("sg_gfx_utils", 1, 0, message.UTF8String,
                __LINE__, __FILE__, _sg.desc.logger.user_data);
        }
        return SG_SUBMISSION_FAILED;
    }
    return SG_SUBMISSION_PENDING;
}
_SOKOL_PRIVATE void _sgu_mtl_completion_destroy(_sgu_mtl_completion_t* marker) {
    if (!marker || !marker->command_buffer) return;
#if __has_feature(objc_arc)
    CFRelease((CFTypeRef)marker->command_buffer);
#else
    [(id<MTLCommandBuffer>)marker->command_buffer release];
#endif
    marker->command_buffer = NULL;
}
#endif

#if defined(SOKOL_VULKAN)
typedef struct {
    VkDevice device;
    VkFence fence;
    sg_submission_status status;
} _sgu_vk_completion_t;

_SOKOL_PRIVATE bool _sgu_vk_completion_make(_sgu_vk_completion_t* marker) {
    VkFenceCreateInfo info;
    VkSubmitInfo submit;
    VkResult result;
    memset(marker, 0, sizeof(*marker));
    if (!_sg.vk.valid || !_sg.vk.dev || !_sg.vk.queue) return false;
    marker->device = _sg.vk.dev;
    memset(&info, 0, sizeof(info));
    info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    result = vkCreateFence(marker->device, &info, NULL, &marker->fence);
    if (result != VK_SUCCESS) {
        marker->status = result == VK_ERROR_DEVICE_LOST ? SG_SUBMISSION_FAILED : SG_SUBMISSION_UNKNOWN;
        return marker->status == SG_SUBMISSION_FAILED;
    }
    memset(&submit, 0, sizeof(submit));
    submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    /* A separate fence after sg_commit covers preceding queue submissions and
       cannot be confused with Sokol's reusable frame fence slots. */
    result = vkQueueSubmit(_sg.vk.queue, 1, &submit, marker->fence);
    if (result != VK_SUCCESS) {
        vkDestroyFence(marker->device, marker->fence, NULL);
        marker->fence = VK_NULL_HANDLE;
        marker->status = result == VK_ERROR_DEVICE_LOST ? SG_SUBMISSION_FAILED : SG_SUBMISSION_UNKNOWN;
        return marker->status == SG_SUBMISSION_FAILED;
    }
    marker->status = SG_SUBMISSION_PENDING;
    return true;
}
_SOKOL_PRIVATE sg_submission_status _sgu_vk_completion_poll(const _sgu_vk_completion_t* marker) {
    VkResult result;
    if (!marker) return SG_SUBMISSION_UNKNOWN;
    if (!marker->fence) return marker->status;
    result = vkGetFenceStatus(marker->device, marker->fence);
    if (result == VK_SUCCESS) return SG_SUBMISSION_COMPLETE;
    if (result == VK_ERROR_DEVICE_LOST) return SG_SUBMISSION_FAILED;
    /* Query failures other than device loss do not prove the fence is idle.
       Keep native ownership and retry; shutdown is the only blocking path. */
    return SG_SUBMISSION_PENDING;
}
_SOKOL_PRIVATE void _sgu_vk_completion_destroy(_sgu_vk_completion_t* marker) {
    if (!marker) return;
    if (marker->fence) vkDestroyFence(marker->device, marker->fence, NULL);
    memset(marker, 0, sizeof(*marker));
}

typedef struct {
    VkDevice device;
    VkBuffer staging_buf;
    VkDeviceMemory staging_mem;
    VkDeviceSize size;
    uint64_t submit_frame;
    bool fence_submitted;
    _sgu_vk_completion_t completion;
} _sgu_vk_readback_state_t;

_SOKOL_PRIVATE bool _sgu_vk_readback_alloc(_sgu_vk_readback_state_t* req, VkDeviceSize size) {
    memset(req, 0, sizeof(*req));
    req->device = _sg.vk.dev;
    req->size = size;
    req->submit_frame = _sg.frame_index;

    _SG_STRUCT(VkBufferCreateInfo, buf_info);
    buf_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    buf_info.size = size;
    buf_info.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    buf_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    if (vkCreateBuffer(req->device, &buf_info, NULL, &req->staging_buf) != VK_SUCCESS || !req->staging_buf) {
        return false;
    }

    VkMemoryRequirements mem_reqs;
    vkGetBufferMemoryRequirements(req->device, req->staging_buf, &mem_reqs);
    const int mem_type = _sg_vk_mem_find_memory_type_index(
        mem_reqs.memoryTypeBits,
        VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    if (mem_type < 0) {
        vkDestroyBuffer(req->device, req->staging_buf, NULL);
        req->staging_buf = VK_NULL_HANDLE;
        return false;
    }

    _SG_STRUCT(VkMemoryAllocateInfo, alloc_info);
    alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    alloc_info.allocationSize = mem_reqs.size;
    alloc_info.memoryTypeIndex = (uint32_t)mem_type;
    if (vkAllocateMemory(req->device, &alloc_info, NULL, &req->staging_mem) != VK_SUCCESS || !req->staging_mem) {
        vkDestroyBuffer(req->device, req->staging_buf, NULL);
        req->staging_buf = VK_NULL_HANDLE;
        return false;
    }
    if (vkBindBufferMemory(req->device, req->staging_buf, req->staging_mem, 0) != VK_SUCCESS) {
        vkFreeMemory(req->device, req->staging_mem, NULL);
        vkDestroyBuffer(req->device, req->staging_buf, NULL);
        req->staging_mem = VK_NULL_HANDLE;
        req->staging_buf = VK_NULL_HANDLE;
        return false;
    }
    return true;
}

_SOKOL_PRIVATE void _sgu_vk_readback_host_barrier(VkCommandBuffer cmd_buf, VkBuffer staging_buf, VkDeviceSize size) {
    _SG_STRUCT(VkBufferMemoryBarrier2, barrier);
    barrier.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2;
    barrier.srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
    barrier.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
    barrier.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT;
    barrier.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.buffer = staging_buf;
    barrier.offset = 0;
    barrier.size = size;
    _SG_STRUCT(VkDependencyInfo, dep_info);
    dep_info.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    dep_info.bufferMemoryBarrierCount = 1;
    dep_info.pBufferMemoryBarriers = &barrier;
    vkCmdPipelineBarrier2(cmd_buf, &dep_info);
}

_SOKOL_PRIVATE void* _sgu_vk_readback_request(sg_image img) {
    if (!sg_isvalid() || !_sg.vk.valid || !_sg.vk.dev || _sg.cur_pass.in_pass) {
        return NULL;
    }
    _sg_image_t* img_ptr = _sg_lookup_image(img.id);
    if (!img_ptr || img_ptr->slot.state != SG_RESOURCESTATE_VALID || !img_ptr->vk.img) {
        return NULL;
    }
    const int width = img_ptr->cmn.width;
    const int height = img_ptr->cmn.height;
    if (width <= 0 || height <= 0 || _sg_is_depth_or_depth_stencil_format(img_ptr->cmn.pixel_format)) {
        return NULL;
    }
    _sg_vk_acquire_frame_command_buffers();
    VkCommandBuffer cmd_buf = _sg.vk.frame.cmd_buf;
    if (!cmd_buf) {
        return NULL;
    }
    const VkDeviceSize buffer_size = (VkDeviceSize)(size_t)width * (size_t)height * 4;
    _sgu_vk_readback_state_t* req = (_sgu_vk_readback_state_t*)malloc(sizeof(_sgu_vk_readback_state_t));
    if (!req) {
        return NULL;
    }
    if (!_sgu_vk_readback_alloc(req, buffer_size)) {
        free(req);
        return NULL;
    }
    _sg_vk_image_barrier(cmd_buf, img_ptr, _SG_VK_ACCESS_COPY_SRC);
    VkBufferImageCopy region;
    memset(&region, 0, sizeof(region));
    region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    region.imageSubresource.layerCount = 1;
    region.imageExtent.width = (uint32_t)width;
    region.imageExtent.height = (uint32_t)height;
    region.imageExtent.depth = 1;
    vkCmdCopyImageToBuffer(cmd_buf, img_ptr->vk.img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, req->staging_buf, 1, &region);
    _sgu_vk_readback_host_barrier(cmd_buf, req->staging_buf, buffer_size);
    _sg_vk_image_barrier(cmd_buf, img_ptr, _sg_vk_default_image_access_mask(img_ptr));
    return (void*)req;
}

_SOKOL_PRIVATE void* _sgu_vk_buffer_readback_request(_sg_buffer_t* buf_ptr, int offset, int size) {
    if (!_sg.vk.valid || !_sg.vk.dev || !buf_ptr->vk.buf) {
        return NULL;
    }
    _sg_vk_acquire_frame_command_buffers();
    VkCommandBuffer cmd_buf = _sg.vk.frame.cmd_buf;
    if (!cmd_buf) {
        return NULL;
    }
    const VkDeviceSize copy_size = (VkDeviceSize)(size_t)size;
    _sgu_vk_readback_state_t* req = (_sgu_vk_readback_state_t*)malloc(sizeof(_sgu_vk_readback_state_t));
    if (!req) {
        return NULL;
    }
    if (!_sgu_vk_readback_alloc(req, copy_size)) {
        free(req);
        return NULL;
    }
    _sg_vk_buffer_barrier(cmd_buf, buf_ptr, _SG_VK_ACCESS_COPY_SRC);
    VkBufferCopy region;
    region.srcOffset = (VkDeviceSize)(size_t)offset;
    region.dstOffset = 0;
    region.size = copy_size;
    vkCmdCopyBuffer(cmd_buf, buf_ptr->vk.buf, req->staging_buf, 1, &region);
    _sgu_vk_readback_host_barrier(cmd_buf, req->staging_buf, copy_size);
    _sg_vk_buffer_barrier(cmd_buf, buf_ptr, _sg_vk_default_buffer_access_mask(buf_ptr));
    return (void*)req;
}

_SOKOL_PRIVATE bool _sgu_vk_readback_is_ready(void* request) {
    _sgu_vk_readback_state_t* req = (_sgu_vk_readback_state_t*)request;
    if (!req->fence_submitted) {
        if (_sg.frame_index == req->submit_frame) {
            return false;
        }
        _sgu_vk_completion_make(&req->completion);
        req->fence_submitted = true;
    }
    return _sgu_vk_completion_poll(&req->completion) == SG_SUBMISSION_COMPLETE;
}

_SOKOL_PRIVATE void _sgu_vk_readback_wait(void* request) {
    _sgu_vk_readback_state_t* req = (_sgu_vk_readback_state_t*)request;
    if (_sg.frame_index == req->submit_frame && !req->fence_submitted) {
        sg_flush_commands();
    }
    if (!req->fence_submitted) {
        _sgu_vk_completion_make(&req->completion);
        req->fence_submitted = true;
    }
    if (req->completion.fence) {
        vkWaitForFences(req->completion.device, 1, &req->completion.fence, VK_TRUE,
            (uint64_t)GFX_READBACK_TIMEOUT_MS * 1000000ULL);
    }
}

_SOKOL_PRIVATE void _sgu_vk_readback_copy_data(void* request, void* out_pixels) {
    _sgu_vk_readback_state_t* req = (_sgu_vk_readback_state_t*)request;
    void* mapped = NULL;
    if (vkMapMemory(req->device, req->staging_mem, 0, req->size, 0, &mapped) == VK_SUCCESS && mapped) {
        memcpy(out_pixels, mapped, (size_t)req->size);
        vkUnmapMemory(req->device, req->staging_mem);
    }
}

_SOKOL_PRIVATE void _sgu_vk_readback_destroy(void* request) {
    _sgu_vk_readback_state_t* req = (_sgu_vk_readback_state_t*)request;
    const bool completed = req->fence_submitted &&
        _sgu_vk_completion_poll(&req->completion) == SG_SUBMISSION_COMPLETE;
    if (req->fence_submitted) {
        _sgu_vk_completion_destroy(&req->completion);
    }
    if (completed) {
        if (req->staging_buf) vkDestroyBuffer(req->device, req->staging_buf, NULL);
        if (req->staging_mem) vkFreeMemory(req->device, req->staging_mem, NULL);
    } else if (_sg.vk.valid && _sg.vk.dev) {
        if (req->staging_buf) _sg_vk_delete_queue_add(_sg_vk_buffer_destructor, (void*)req->staging_buf);
        if (req->staging_mem) _sg_vk_delete_queue_add(_sg_vk_memory_destructor, (void*)req->staging_mem);
    }
    free(req);
}
#endif

/* One marker covers commands already issued on Sokol's immediate context.
   Call make/poll/destroy on that context's owning thread, outside Sokol passes.
   Destroy before sg_shutdown; cancellation never proves completion. */
#if defined(SOKOL_D3D11)
typedef struct {
    ID3D11Query* query;
    ID3D11DeviceContext* context;
} _sgu_d3d11_completion_t;

_SOKOL_PRIVATE bool _sgu_d3d11_completion_make(_sgu_d3d11_completion_t* marker) {
    D3D11_QUERY_DESC desc;
    HRESULT result;
    memset(marker, 0, sizeof(*marker));
    if (!sg_isvalid() || _sg.cur_pass.in_pass || !_sg.d3d11.dev || !_sg.d3d11.ctx) return false;
    memset(&desc, 0, sizeof(desc));
    desc.Query = D3D11_QUERY_EVENT;
#if defined(__cplusplus)
    result = _sg.d3d11.dev->CreateQuery(&desc, &marker->query);
#else
    result = _sg.d3d11.dev->lpVtbl->CreateQuery(_sg.d3d11.dev, &desc, &marker->query);
#endif
    if (FAILED(result) || !marker->query) {
        if (marker->query) _sg_d3d11_Release(marker->query);
        marker->query = NULL;
        return false;
    }
    marker->context = _sg.d3d11.ctx;
    _sg_d3d11_AddRef(marker->context);
#if defined(__cplusplus)
    marker->context->End(marker->query);
    marker->context->Flush();
#else
    marker->context->lpVtbl->End(marker->context, (ID3D11Asynchronous*)marker->query);
    marker->context->lpVtbl->Flush(marker->context);
#endif
    /* Submit once at insertion so DONOTFLUSH polling makes progress even if
       the app stops rendering. Flush submits work; it does not wait for it. */
    return true;
}

_SOKOL_PRIVATE sg_submission_status _sgu_d3d11_completion_poll(const _sgu_d3d11_completion_t* marker) {
    BOOL completed = FALSE;
    HRESULT result;
    if (!marker || !marker->query || !marker->context) return SG_SUBMISSION_FAILED;
#if defined(__cplusplus)
    result = marker->context->GetData(marker->query, &completed, sizeof(completed), D3D11_ASYNC_GETDATA_DONOTFLUSH);
#else
    result = marker->context->lpVtbl->GetData(marker->context, (ID3D11Asynchronous*)marker->query,
        &completed, sizeof(completed), D3D11_ASYNC_GETDATA_DONOTFLUSH);
#endif
    if (result == S_FALSE) return SG_SUBMISSION_PENDING;
    if (FAILED(result)) return SG_SUBMISSION_FAILED;
    return completed ? SG_SUBMISSION_COMPLETE : SG_SUBMISSION_PENDING;
}

_SOKOL_PRIVATE void _sgu_d3d11_completion_destroy(_sgu_d3d11_completion_t* marker) {
    if (!marker) return;
    if (marker->query) _sg_d3d11_Release(marker->query);
    if (marker->context) _sg_d3d11_Release(marker->context);
    memset(marker, 0, sizeof(*marker));
}
#endif

/* Use the same current GL context and owning thread for make/poll/destroy.
   Destroy before context teardown and sg_shutdown. Cancellation never proves
   completion. The marker covers commands before insertion in this context. */
#if defined(_SOKOL_ANY_GL)
#if defined(_SOKOL_USE_WIN32_GL_LOADER)
/* Sokol's Win32 loader does not declare GL sync objects or these calls. */
typedef struct __GLsync* _sgu_gl_sync;
typedef _sgu_gl_sync (GL_APIENTRY* _sgu_gl_fence_fn)(GLenum, unsigned int);
typedef GLenum (GL_APIENTRY* _sgu_gl_wait_fn)(_sgu_gl_sync, unsigned int, GLuint64);
typedef void (GL_APIENTRY* _sgu_gl_delete_fn)(_sgu_gl_sync);
typedef void (GL_APIENTRY* _sgu_gl_flush_fn)(void);
static _sgu_gl_fence_fn _sgu_gl_fence;
static _sgu_gl_wait_fn _sgu_gl_wait;
static _sgu_gl_delete_fn _sgu_gl_delete;
static _sgu_gl_flush_fn _sgu_gl_flush;
_SOKOL_PRIVATE void* _sgu_gl_completion_proc(const char* name, _sg_wglGetProcAddress get_proc) {
    PROC result = get_proc(name);
    if (!result || result == (PROC)1 || result == (PROC)2 || result == (PROC)3 || result == (PROC)-1)
        result = GetProcAddress(_sg.gl.opengl32_dll, name);
    return (void*)result;
}
_SOKOL_PRIVATE bool _sgu_gl_completion_supported(void) {
    _sg_wglGetProcAddress get_proc;
    if (!sg_isvalid() || !_sg.gl.opengl32_dll) return false;
    get_proc = (_sg_wglGetProcAddress)GetProcAddress(_sg.gl.opengl32_dll, "wglGetProcAddress");
    if (!get_proc) return false;
    _sgu_gl_fence = (_sgu_gl_fence_fn)_sgu_gl_completion_proc("glFenceSync", get_proc);
    _sgu_gl_wait = (_sgu_gl_wait_fn)_sgu_gl_completion_proc("glClientWaitSync", get_proc);
    _sgu_gl_delete = (_sgu_gl_delete_fn)_sgu_gl_completion_proc("glDeleteSync", get_proc);
    _sgu_gl_flush = (_sgu_gl_flush_fn)_sgu_gl_completion_proc("glFlush", get_proc);
    return _sgu_gl_fence && _sgu_gl_wait && _sgu_gl_delete && _sgu_gl_flush;
}
#else
typedef GLsync _sgu_gl_sync;
#define _sgu_gl_fence glFenceSync
#define _sgu_gl_wait glClientWaitSync
#define _sgu_gl_delete glDeleteSync
#define _sgu_gl_flush glFlush
_SOKOL_PRIVATE bool _sgu_gl_completion_supported(void) { return sg_isvalid(); }
#endif
#ifndef GL_SYNC_GPU_COMMANDS_COMPLETE
#define GL_SYNC_GPU_COMMANDS_COMPLETE 0x9117
#define GL_ALREADY_SIGNALED 0x911A
#define GL_TIMEOUT_EXPIRED 0x911B
#define GL_CONDITION_SATISFIED 0x911C
#endif
typedef struct {
    _sgu_gl_sync sync;
} _sgu_gl_completion_t;

_SOKOL_PRIVATE bool _sgu_gl_completion_make(_sgu_gl_completion_t* marker) {
    marker->sync = 0;
    if (_sg.cur_pass.in_pass || !_sgu_gl_completion_supported()) return false;
    marker->sync = _sgu_gl_fence(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
    if (!marker->sync) return false;
    /* Submit the marker once; later polls neither flush nor wait. */
    _sgu_gl_flush();
    return true;
}

_SOKOL_PRIVATE sg_submission_status _sgu_gl_completion_poll(const _sgu_gl_completion_t* marker) {
    GLenum result;
    if (!marker || !marker->sync) return SG_SUBMISSION_FAILED;
    result = _sgu_gl_wait(marker->sync, 0, 0);
    if (result == GL_ALREADY_SIGNALED || result == GL_CONDITION_SATISFIED) return SG_SUBMISSION_COMPLETE;
    if (result == GL_TIMEOUT_EXPIRED) return SG_SUBMISSION_PENDING;
    return SG_SUBMISSION_FAILED;
}

_SOKOL_PRIVATE void _sgu_gl_completion_destroy(_sgu_gl_completion_t* marker) {
    if (!marker) return;
    if (marker->sync) _sgu_gl_delete(marker->sync);
    marker->sync = 0;
}
#endif

/*--- Buffer Readback --------------------------------------------------------*/
#if defined(SOKOL_METAL)
typedef struct {
    void* buffer;
    void* cmd_buffer;
    int size;
} _sgu_mtl_buffer_readback_request_t;

_SOKOL_PRIVATE void* _sgu_mtl_buffer_readback_request(_sg_buffer_t* buf_ptr, int offset, int size) {
    int slot = buf_ptr->cmn.active_slot;
    int mtl_id = buf_ptr->mtl.buf[slot];
    if (mtl_id == _SG_MTL_INVALID_SLOT_INDEX) {
        return NULL;
    }
    id<MTLBuffer> src_buf = (id<MTLBuffer>)_sg.mtl.idpool.pool[(NSUInteger)mtl_id];
    if (!src_buf) {
        return NULL;
    }
    id<MTLBuffer> staging = [_sg.mtl.device newBufferWithLength:(NSUInteger)size options:MTLResourceStorageModeShared];
    if (!staging) {
        return NULL;
    }
    _sg_mtl_acquire_cmd_buffer();
    if (nil == _sg.mtl.cmd_buffer) {
#if !__has_feature(objc_arc)
        [staging release];
#endif
        return NULL;
    }
    _sg_mtl_acquire_blit_cmd_encoder();
    if (nil == _sg.mtl.blit_cmd_encoder) {
#if !__has_feature(objc_arc)
        [staging release];
#endif
        return NULL;
    }
    _sg_mtl_commit_buffer_write_range(buf_ptr);
    [_sg.mtl.blit_cmd_encoder copyFromBuffer:src_buf
                                sourceOffset:(NSUInteger)offset
                                    toBuffer:staging
                           destinationOffset:0
                                        size:(NSUInteger)size];

    _sgu_mtl_buffer_readback_request_t* req =
        (_sgu_mtl_buffer_readback_request_t*)malloc(sizeof(_sgu_mtl_buffer_readback_request_t));
    if (!req) {
#if !__has_feature(objc_arc)
        [staging release];
#endif
        return NULL;
    }
#if __has_feature(objc_arc)
    req->buffer = (__bridge_retained void*)staging;
    req->cmd_buffer = (__bridge_retained void*)_sg.mtl.cmd_buffer;
#else
    req->buffer = (void*)staging;
    req->cmd_buffer = (void*)[_sg.mtl.cmd_buffer retain];
#endif
    req->size = size;
    return (void*)req;
}

_SOKOL_PRIVATE bool _sgu_mtl_buffer_readback_is_ready(void* request) {
    _sgu_mtl_buffer_readback_request_t* req = (_sgu_mtl_buffer_readback_request_t*)request;
#if __has_feature(objc_arc)
    id<MTLCommandBuffer> cmd_buffer = (__bridge id<MTLCommandBuffer>)req->cmd_buffer;
#else
    id<MTLCommandBuffer> cmd_buffer = (id<MTLCommandBuffer>)req->cmd_buffer;
#endif
    return [cmd_buffer status] == MTLCommandBufferStatusCompleted;
}

_SOKOL_PRIVATE void _sgu_mtl_buffer_readback_wait(void* request) {
    _sgu_mtl_buffer_readback_request_t* req = (_sgu_mtl_buffer_readback_request_t*)request;
#if __has_feature(objc_arc)
    id<MTLCommandBuffer> cmd_buffer = (__bridge id<MTLCommandBuffer>)req->cmd_buffer;
#else
    id<MTLCommandBuffer> cmd_buffer = (id<MTLCommandBuffer>)req->cmd_buffer;
#endif
    if (cmd_buffer) {
        if ([cmd_buffer status] < MTLCommandBufferStatusCommitted) {
            sg_flush_commands();
        }
        [cmd_buffer waitUntilCompleted];
    }
}

_SOKOL_PRIVATE void _sgu_mtl_buffer_readback_copy_data(void* request, void* out_data) {
    _sgu_mtl_buffer_readback_request_t* req = (_sgu_mtl_buffer_readback_request_t*)request;
#if __has_feature(objc_arc)
    id<MTLBuffer> staging = (__bridge id<MTLBuffer>)req->buffer;
#else
    id<MTLBuffer> staging = (id<MTLBuffer>)req->buffer;
#endif
    memcpy(out_data, [staging contents], (size_t)req->size);
}

_SOKOL_PRIVATE void _sgu_mtl_buffer_readback_destroy(void* request) {
    _sgu_mtl_buffer_readback_request_t* req = (_sgu_mtl_buffer_readback_request_t*)request;
#if __has_feature(objc_arc)
    if (req->buffer) CFRelease((CFTypeRef)req->buffer);
    if (req->cmd_buffer) CFRelease((CFTypeRef)req->cmd_buffer);
#else
    [(id<MTLBuffer>)req->buffer release];
    [(id<MTLCommandBuffer>)req->cmd_buffer release];
#endif
    free(req);
}
#elif defined(SOKOL_D3D11)
typedef struct {
    ID3D11Buffer* staging_buf;
    int size;
} _sgu_d3d11_buffer_readback_request_t;

_SOKOL_PRIVATE void* _sgu_d3d11_buffer_readback_request(_sg_buffer_t* buf_ptr, int offset, int size) {
    ID3D11Device* dev = _sg.d3d11.dev;
    ID3D11DeviceContext* ctx = _sg.d3d11.ctx;
    ID3D11Buffer* src_buf = buf_ptr->d3d11.buf;
    if (!dev || !ctx || !src_buf) {
        return NULL;
    }

    D3D11_BUFFER_DESC desc;
    memset(&desc, 0, sizeof(desc));
    desc.ByteWidth = (UINT)size;
    desc.Usage = D3D11_USAGE_STAGING;
    desc.BindFlags = 0;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    desc.MiscFlags = 0;

    ID3D11Buffer* staging_buf = NULL;
    HRESULT hr = _sg_d3d11_CreateBuffer(dev, &desc, NULL, &staging_buf);
    if (FAILED(hr) || !staging_buf) {
        return NULL;
    }

    D3D11_BOX src_box;
    memset(&src_box, 0, sizeof(src_box));
    src_box.left = (UINT)offset;
    src_box.right = (UINT)(offset + size);
    src_box.top = 0;
    src_box.bottom = 1;
    src_box.front = 0;
    src_box.back = 1;
    _sg_d3d11_CopySubresourceRegion(ctx, (ID3D11Resource*)staging_buf, 0, 0, 0, 0,
        (ID3D11Resource*)src_buf, 0, &src_box);

    _sgu_d3d11_buffer_readback_request_t* req =
        (_sgu_d3d11_buffer_readback_request_t*)malloc(sizeof(_sgu_d3d11_buffer_readback_request_t));
    if (!req) {
        _sg_d3d11_Release(staging_buf);
        return NULL;
    }
    req->staging_buf = staging_buf;
    req->size = size;
    return (void*)req;
}

_SOKOL_PRIVATE bool _sgu_d3d11_buffer_readback_is_ready(void* request) {
    _sgu_d3d11_buffer_readback_request_t* req = (_sgu_d3d11_buffer_readback_request_t*)request;
    D3D11_MAPPED_SUBRESOURCE mapped;
    HRESULT hr = _sg_d3d11_Map(_sg.d3d11.ctx, (ID3D11Resource*)req->staging_buf, 0, D3D11_MAP_READ,
        D3D11_MAP_FLAG_DO_NOT_WAIT, &mapped);
    if (hr == S_OK) {
        _sg_d3d11_Unmap(_sg.d3d11.ctx, (ID3D11Resource*)req->staging_buf, 0);
        return true;
    }
    return false;
}

_SOKOL_PRIVATE void _sgu_d3d11_buffer_readback_wait(void* request) {
    _sgu_d3d11_buffer_readback_request_t* req = (_sgu_d3d11_buffer_readback_request_t*)request;
    int timeout_ms = GFX_READBACK_TIMEOUT_MS;
    while (timeout_ms > 0) {
        D3D11_MAPPED_SUBRESOURCE mapped;
        HRESULT hr = _sg_d3d11_Map(_sg.d3d11.ctx, (ID3D11Resource*)req->staging_buf, 0, D3D11_MAP_READ,
            D3D11_MAP_FLAG_DO_NOT_WAIT, &mapped);
        if (hr == S_OK) {
            _sg_d3d11_Unmap(_sg.d3d11.ctx, (ID3D11Resource*)req->staging_buf, 0);
            break;
        }
        timeout_ms--;
    }
}

_SOKOL_PRIVATE void _sgu_d3d11_buffer_readback_copy_data(void* request, void* out_data) {
    _sgu_d3d11_buffer_readback_request_t* req = (_sgu_d3d11_buffer_readback_request_t*)request;
    D3D11_MAPPED_SUBRESOURCE mapped;
    if (SUCCEEDED(_sg_d3d11_Map(_sg.d3d11.ctx, (ID3D11Resource*)req->staging_buf, 0, D3D11_MAP_READ, 0, &mapped))) {
        memcpy(out_data, mapped.pData, (size_t)req->size);
        _sg_d3d11_Unmap(_sg.d3d11.ctx, (ID3D11Resource*)req->staging_buf, 0);
    }
}

_SOKOL_PRIVATE void _sgu_d3d11_buffer_readback_destroy(void* request) {
    _sgu_d3d11_buffer_readback_request_t* req = (_sgu_d3d11_buffer_readback_request_t*)request;
    _sg_d3d11_Release(req->staging_buf);
    free(req);
}
#elif defined(_SOKOL_ANY_GL)
typedef struct {
    GLuint buf;
    _sgu_gl_sync sync;
    int size;
} _sgu_gl_buffer_readback_request_t;

_SOKOL_PRIVATE void* _sgu_gl_buffer_readback_request(_sg_buffer_t* buf_ptr, int offset, int size) {
    if (!_sgu_gl_completion_supported()) {
        return NULL;
    }
    GLuint src_buf = buf_ptr->gl.buf[buf_ptr->cmn.active_slot];
    if (!src_buf) {
        return NULL;
    }
#if defined(_SOKOL_GL_HAS_COMPUTE)
    if (buf_ptr->cmn.usage.storage_buffer) {
        glMemoryBarrier(GL_BUFFER_UPDATE_BARRIER_BIT);
    }
#endif
    GLuint staging_buf = 0;
    glGenBuffers(1, &staging_buf);
    if (!staging_buf) {
        return NULL;
    }
    glBindBuffer(GL_COPY_READ_BUFFER, src_buf);
    glBindBuffer(GL_COPY_WRITE_BUFFER, staging_buf);
    glBufferData(GL_COPY_WRITE_BUFFER, (GLsizeiptr)size, NULL, GL_STREAM_READ);
    glCopyBufferSubData(GL_COPY_READ_BUFFER, GL_COPY_WRITE_BUFFER, (GLintptr)offset, 0, (GLsizeiptr)size);
    glBindBuffer(GL_COPY_READ_BUFFER, 0);
    glBindBuffer(GL_COPY_WRITE_BUFFER, 0);

    _sgu_gl_sync sync = _sgu_gl_fence(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
    if (!sync) {
        glDeleteBuffers(1, &staging_buf);
        return NULL;
    }

    _sgu_gl_buffer_readback_request_t* req =
        (_sgu_gl_buffer_readback_request_t*)malloc(sizeof(_sgu_gl_buffer_readback_request_t));
    if (!req) {
        _sgu_gl_delete(sync);
        glDeleteBuffers(1, &staging_buf);
        return NULL;
    }
    req->buf = staging_buf;
    req->sync = sync;
    req->size = size;
    return (void*)req;
}

_SOKOL_PRIVATE bool _sgu_gl_buffer_readback_is_ready(void* request) {
    _sgu_gl_buffer_readback_request_t* req = (_sgu_gl_buffer_readback_request_t*)request;
    GLenum res = _sgu_gl_wait(req->sync, 0, 0);
    return res == GL_ALREADY_SIGNALED || res == GL_CONDITION_SATISFIED;
}

_SOKOL_PRIVATE void _sgu_gl_buffer_readback_wait(void* request) {
    _sgu_gl_buffer_readback_request_t* req = (_sgu_gl_buffer_readback_request_t*)request;
    _sgu_gl_wait(req->sync, GL_SYNC_FLUSH_COMMANDS_BIT, (GLuint64)GFX_READBACK_TIMEOUT_MS * 1000000ULL);
}

_SOKOL_PRIVATE void _sgu_gl_buffer_readback_copy_data(void* request, void* out_data) {
    _sgu_gl_buffer_readback_request_t* req = (_sgu_gl_buffer_readback_request_t*)request;
    glBindBuffer(GL_COPY_WRITE_BUFFER, req->buf);
    void* ptr = glMapBufferRange(GL_COPY_WRITE_BUFFER, 0, (GLsizeiptr)req->size, GL_MAP_READ_BIT);
    if (ptr) {
        memcpy(out_data, ptr, (size_t)req->size);
        glUnmapBuffer(GL_COPY_WRITE_BUFFER);
    }
    glBindBuffer(GL_COPY_WRITE_BUFFER, 0);
}

_SOKOL_PRIVATE void _sgu_gl_buffer_readback_destroy(void* request) {
    _sgu_gl_buffer_readback_request_t* req = (_sgu_gl_buffer_readback_request_t*)request;
    glDeleteBuffers(1, &req->buf);
    _sgu_gl_delete(req->sync);
    free(req);
}
#endif

SOKOL_API_IMPL void* sg_buffer_readback_request(sg_buffer buf, int offset, int size) {
    if (!sg_isvalid() || _sg.cur_pass.in_pass || offset < 0 || size <= 0) {
        return NULL;
    }
    _sg_buffer_t* buf_ptr = _sg_lookup_buffer(buf.id);
    if (!buf_ptr || buf_ptr->slot.state != SG_RESOURCESTATE_VALID) {
        return NULL;
    }
    if ((size_t)offset > (size_t)buf_ptr->cmn.size || (size_t)size > (size_t)buf_ptr->cmn.size - (size_t)offset) {
        return NULL;
    }
#if defined(SOKOL_METAL)
    return _sgu_mtl_buffer_readback_request(buf_ptr, offset, size);
#elif defined(SOKOL_VULKAN)
    return _sgu_vk_buffer_readback_request(buf_ptr, offset, size);
#elif defined(SOKOL_D3D11)
    return _sgu_d3d11_buffer_readback_request(buf_ptr, offset, size);
#elif defined(_SOKOL_ANY_GL)
    return _sgu_gl_buffer_readback_request(buf_ptr, offset, size);
#else
    return NULL;
#endif
}

SOKOL_API_IMPL bool sg_buffer_readback_is_ready(void* request) {
    if (!request) return false;
#if defined(SOKOL_METAL)
    return _sgu_mtl_buffer_readback_is_ready(request);
#elif defined(SOKOL_VULKAN)
    return _sgu_vk_readback_is_ready(request);
#elif defined(SOKOL_D3D11)
    return _sgu_d3d11_buffer_readback_is_ready(request);
#elif defined(_SOKOL_ANY_GL)
    return _sgu_gl_buffer_readback_is_ready(request);
#else
    return false;
#endif
}

SOKOL_API_IMPL void sg_buffer_readback_wait(void* request) {
    if (!request) return;
#if defined(SOKOL_METAL)
    _sgu_mtl_buffer_readback_wait(request);
#elif defined(SOKOL_VULKAN)
    _sgu_vk_readback_wait(request);
#elif defined(SOKOL_D3D11)
    _sgu_d3d11_buffer_readback_wait(request);
#elif defined(_SOKOL_ANY_GL)
    _sgu_gl_buffer_readback_wait(request);
#endif
}

SOKOL_API_IMPL void sg_buffer_readback_copy_data(void* request, void* out_data) {
    if (!request || !out_data) return;
#if defined(SOKOL_METAL)
    _sgu_mtl_buffer_readback_copy_data(request, out_data);
#elif defined(SOKOL_VULKAN)
    _sgu_vk_readback_copy_data(request, out_data);
#elif defined(SOKOL_D3D11)
    _sgu_d3d11_buffer_readback_copy_data(request, out_data);
#elif defined(_SOKOL_ANY_GL)
    _sgu_gl_buffer_readback_copy_data(request, out_data);
#endif
}

SOKOL_API_IMPL void sg_buffer_readback_destroy(void* request) {
    if (!request) return;
#if defined(SOKOL_METAL)
    _sgu_mtl_buffer_readback_destroy(request);
#elif defined(SOKOL_VULKAN)
    _sgu_vk_readback_destroy(request);
#elif defined(SOKOL_D3D11)
    _sgu_d3d11_buffer_readback_destroy(request);
#elif defined(_SOKOL_ANY_GL)
    _sgu_gl_buffer_readback_destroy(request);
#endif
}

/* A receipt marks work already submitted to _sg.wgpu.queue, not the current
   unfinished encoder. Call make only after sg_commit has returned. */
#if defined(SOKOL_WGPU)

#if defined(WGPU_QUEUE_WORK_DONE_CALLBACK_INFO_INIT) && defined(__cplusplus) && (__cplusplus >= 201103L)
#include <atomic>
#include <new>
#define _SGU_WGPU_CPP_ATOMICS (1)
#define _SGU_WGPU_COMPLETION_AVAILABLE (1)
#elif defined(WGPU_QUEUE_WORK_DONE_CALLBACK_INFO_INIT) && defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 201112L) && !defined(__STDC_NO_ATOMICS__)
#include <stdatomic.h>
#define _SGU_WGPU_C11_ATOMICS (1)
#define _SGU_WGPU_COMPLETION_AVAILABLE (1)
#elif defined(WGPU_QUEUE_WORK_DONE_CALLBACK_INFO_INIT) && defined(_MSC_VER)
#include <intrin.h>
#define _SGU_WGPU_MSVC_ATOMICS (1)
#define _SGU_WGPU_COMPLETION_AVAILABLE (1)
#elif defined(WGPU_QUEUE_WORK_DONE_CALLBACK_INFO_INIT) && (defined(__GNUC__) || defined(__clang__))
#define _SGU_WGPU_GNU_ATOMICS (1)
#define _SGU_WGPU_COMPLETION_AVAILABLE (1)
#else
#define _SGU_WGPU_COMPLETION_AVAILABLE (0)
#endif

typedef struct _sgu_wgpu_completion_state_t _sgu_wgpu_completion_state_t;
typedef struct _sgu_wgpu_completion_t {
    _sgu_wgpu_completion_state_t* state;
} _sgu_wgpu_completion_t;

#if _SGU_WGPU_COMPLETION_AVAILABLE
struct _sgu_wgpu_completion_state_t {
#if defined(_SGU_WGPU_CPP_ATOMICS)
    std::atomic<int> references;
    std::atomic<int> status;
#elif defined(_SGU_WGPU_C11_ATOMICS)
    atomic_int references;
    atomic_int status;
#elif defined(_SGU_WGPU_MSVC_ATOMICS)
    volatile long references;
    volatile long status;
#else
    int references;
    int status;
#endif
};

_SOKOL_PRIVATE void _sgu_wgpu_completion_release(_sgu_wgpu_completion_state_t* state) {
#if defined(_SGU_WGPU_CPP_ATOMICS)
    if (state->references.fetch_sub(1, std::memory_order_acq_rel) == 1) delete state;
#elif defined(_SGU_WGPU_C11_ATOMICS)
    if (atomic_fetch_sub_explicit(&state->references, 1, memory_order_acq_rel) == 1) free(state);
#elif defined(_SGU_WGPU_MSVC_ATOMICS)
    if (_InterlockedDecrement(&state->references) == 0) free(state);
#else
    if (__atomic_fetch_sub(&state->references, 1, __ATOMIC_ACQ_REL) == 1) free(state);
#endif
}

_SOKOL_PRIVATE void _sgu_wgpu_completion_callback(WGPUQueueWorkDoneStatus status,
    WGPUStringView message, void* userdata1, void* userdata2) {
    (void)message;
    (void)userdata2;
    _sgu_wgpu_completion_state_t* state = (_sgu_wgpu_completion_state_t*)userdata1;
    const int result = status == WGPUQueueWorkDoneStatus_Success
        ? SG_SUBMISSION_COMPLETE : SG_SUBMISSION_FAILED;
    /* May run on another thread or after shutdown. Touch only this callback's
       heap state, never Sokol, WebGPU, or the common receipt manager. */
#if defined(_SGU_WGPU_CPP_ATOMICS)
    state->status.store(result, std::memory_order_release);
#elif defined(_SGU_WGPU_C11_ATOMICS)
    atomic_store_explicit(&state->status, result, memory_order_release);
#elif defined(_SGU_WGPU_MSVC_ATOMICS)
    _InterlockedExchange(&state->status, result);
#else
    __atomic_store_n(&state->status, result, __ATOMIC_RELEASE);
#endif
    _sgu_wgpu_completion_release(state);
}
#endif

_SOKOL_PRIVATE bool _sgu_wgpu_completion_supported(void) {
#if _SGU_WGPU_COMPLETION_AVAILABLE
    return sg_isvalid() && _sg.wgpu.queue != 0;
#else
    return false;
#endif
}

_SOKOL_PRIVATE bool _sgu_wgpu_completion_make(_sgu_wgpu_completion_t* out) {
    out->state = 0;
#if _SGU_WGPU_COMPLETION_AVAILABLE
    if (!_sgu_wgpu_completion_supported()) return false;
#if defined(_SGU_WGPU_CPP_ATOMICS)
    _sgu_wgpu_completion_state_t* state = new (std::nothrow) _sgu_wgpu_completion_state_t;
#else
    _sgu_wgpu_completion_state_t* state = (_sgu_wgpu_completion_state_t*)malloc(sizeof(*state));
#endif
    if (!state) return false;
    /* The manager and callback each own one reference. The callback may fire
       before registration returns or long after the manager drops its ref. */
#if defined(_SGU_WGPU_CPP_ATOMICS)
    state->references.store(2, std::memory_order_relaxed);
    state->status.store(SG_SUBMISSION_PENDING, std::memory_order_relaxed);
#elif defined(_SGU_WGPU_C11_ATOMICS)
    atomic_init(&state->references, 2);
    atomic_init(&state->status, SG_SUBMISSION_PENDING);
#elif defined(_SGU_WGPU_MSVC_ATOMICS)
    state->references = 2;
    state->status = SG_SUBMISSION_PENDING;
#else
    __atomic_store_n(&state->references, 2, __ATOMIC_RELAXED);
    __atomic_store_n(&state->status, SG_SUBMISSION_PENDING, __ATOMIC_RELAXED);
#endif
    out->state = state;
    WGPUQueueWorkDoneCallbackInfo info = WGPU_QUEUE_WORK_DONE_CALLBACK_INFO_INIT;
    info.mode = WGPUCallbackMode_AllowSpontaneous;
    info.callback = _sgu_wgpu_completion_callback;
    info.userdata1 = state;
    /* No wait, map, extra submit, or event pump. Runtime owns the future; the
       callback releases its reference after success, error, or cancellation. */
    (void)wgpuQueueOnSubmittedWorkDone(_sg.wgpu.queue, info);
    return true;
#else
    return false;
#endif
}

_SOKOL_PRIVATE sg_submission_status _sgu_wgpu_completion_poll(const _sgu_wgpu_completion_t* completion) {
#if _SGU_WGPU_COMPLETION_AVAILABLE
    if (!completion->state) return SG_SUBMISSION_UNKNOWN;
#if defined(_SGU_WGPU_CPP_ATOMICS)
    return (sg_submission_status)completion->state->status.load(std::memory_order_acquire);
#elif defined(_SGU_WGPU_C11_ATOMICS)
    return (sg_submission_status)atomic_load_explicit(&completion->state->status, memory_order_acquire);
#elif defined(_SGU_WGPU_MSVC_ATOMICS)
    return (sg_submission_status)_InterlockedCompareExchange(&completion->state->status, 0, 0);
#else
    return (sg_submission_status)__atomic_load_n(&completion->state->status, __ATOMIC_ACQUIRE);
#endif
#else
    (void)completion;
    return SG_SUBMISSION_UNKNOWN;
#endif
}

_SOKOL_PRIVATE void _sgu_wgpu_completion_destroy(_sgu_wgpu_completion_t* completion) {
#if _SGU_WGPU_COMPLETION_AVAILABLE
    if (completion->state) _sgu_wgpu_completion_release(completion->state);
#endif
    completion->state = 0;
}

#endif /* SOKOL_WGPU */

#ifndef SG_SUBMISSION_RECEIPT_CAPACITY
#define SG_SUBMISSION_RECEIPT_CAPACITY (64)
#endif
#if SG_SUBMISSION_RECEIPT_CAPACITY < 1
#error "SG_SUBMISSION_RECEIPT_CAPACITY must be positive"
#endif

#if defined(SOKOL_METAL)
typedef _sgu_mtl_completion_t _sgu_submission_native_t;
#define _sgu_submission_native_make _sgu_mtl_completion_make
#define _sgu_submission_native_poll _sgu_mtl_completion_poll
#define _sgu_submission_native_destroy _sgu_mtl_completion_destroy
#elif defined(SOKOL_VULKAN)
typedef _sgu_vk_completion_t _sgu_submission_native_t;
#define _sgu_submission_native_make _sgu_vk_completion_make
#define _sgu_submission_native_poll _sgu_vk_completion_poll
#define _sgu_submission_native_destroy _sgu_vk_completion_destroy
#elif defined(SOKOL_D3D11)
typedef _sgu_d3d11_completion_t _sgu_submission_native_t;
#define _sgu_submission_native_make _sgu_d3d11_completion_make
#define _sgu_submission_native_poll _sgu_d3d11_completion_poll
#define _sgu_submission_native_destroy _sgu_d3d11_completion_destroy
#elif defined(_SOKOL_ANY_GL)
typedef _sgu_gl_completion_t _sgu_submission_native_t;
#define _sgu_submission_native_make _sgu_gl_completion_make
#define _sgu_submission_native_poll _sgu_gl_completion_poll
#define _sgu_submission_native_destroy _sgu_gl_completion_destroy
#elif defined(SOKOL_WGPU)
typedef _sgu_wgpu_completion_t _sgu_submission_native_t;
#define _sgu_submission_native_make _sgu_wgpu_completion_make
#define _sgu_submission_native_poll _sgu_wgpu_completion_poll
#define _sgu_submission_native_destroy _sgu_wgpu_completion_destroy
#else
typedef struct { int unused; } _sgu_submission_native_t;
_SOKOL_PRIVATE bool _sgu_submission_native_make(_sgu_submission_native_t* marker) { (void)marker; return false; }
_SOKOL_PRIVATE sg_submission_status _sgu_submission_native_poll(const _sgu_submission_native_t* marker) { (void)marker; return SG_SUBMISSION_UNKNOWN; }
_SOKOL_PRIVATE void _sgu_submission_native_destroy(_sgu_submission_native_t* marker) { (void)marker; }
#endif

typedef struct _sgu_submission_owner_t _sgu_submission_owner_t;
/* This prefix and payload pointer have the same layout in every backend TU.
   A dispatcher may destroy an expired public receipt from a previous backend;
   it must never interpret another backend's native payload. */
struct sg_submission_receipt_t {
    _sgu_submission_owner_t* owner;
    uint64_t generation;
    struct sg_submission_receipt_t* next;
    void* native;
    sg_submission_status status;
    bool listed;
    bool released;
};
struct _sgu_submission_owner_t {
    sg_submission_receipt head;
    uint64_t generation;
    uint32_t count;
};
static _sgu_submission_owner_t _sgu_submission_owner;

_SOKOL_PRIVATE void _sgu_submission_release_native(sg_submission_receipt receipt) {
    if (!receipt->native) return;
    _sgu_submission_native_destroy((_sgu_submission_native_t*)receipt->native);
    free(receipt->native);
    receipt->native = NULL;
}
#if defined(SOKOL_METAL)
/* Command buffers outside the frame's tracked commit (sg_flush_commands splits
   and async compute submissions), kept until they finish so a failure is
   logged (_sgu_mtl_completion_poll logs it). */
#define _SGU_MTL_FLUSHED_CAPACITY 64
static struct {
    _sgu_mtl_completion_t items[_SGU_MTL_FLUSHED_CAPACITY];
    int count;
} _sgu_mtl_flushed;

_SOKOL_PRIVATE void _sgu_mtl_flushed_collect(bool all) {
    int keep = 0;
    for (int i = 0; i < _sgu_mtl_flushed.count; i++) {
        _sgu_mtl_completion_t item = _sgu_mtl_flushed.items[i];
        if (all || _sgu_mtl_completion_poll(&item) != SG_SUBMISSION_PENDING) {
            _sgu_mtl_completion_destroy(&item);
        } else {
            _sgu_mtl_flushed.items[keep++] = item;
        }
    }
    _sgu_mtl_flushed.count = keep;
}

/* Watches `buffer` until it finishes; call before committing it. */
_SOKOL_PRIVATE void _sgu_mtl_watch(id<MTLCommandBuffer> buffer) {
    if (nil == buffer) return;
    _sgu_mtl_flushed_collect(false);
    if (_sgu_mtl_flushed.count == _SGU_MTL_FLUSHED_CAPACITY) {
        /* Full of unfinished buffers: stop watching the oldest. */
        _sgu_mtl_completion_destroy(&_sgu_mtl_flushed.items[0]);
        memmove(&_sgu_mtl_flushed.items[0], &_sgu_mtl_flushed.items[1],
                sizeof(_sgu_mtl_flushed.items[0]) * (size_t)(_SGU_MTL_FLUSHED_CAPACITY - 1));
        --_sgu_mtl_flushed.count;
    }
    _sgu_mtl_completion_t* marker = &_sgu_mtl_flushed.items[_sgu_mtl_flushed.count++];
    memset(marker, 0, sizeof(*marker));
#if __has_feature(objc_arc)
    marker->command_buffer = (__bridge_retained void*)buffer;
#else
    marker->command_buffer = (void*)[buffer retain];
#endif
}
#endif

_SOKOL_PRIVATE void _sgu_submission_collect(void) {
#if defined(SOKOL_METAL)
    _sgu_mtl_flushed_collect(false);
#endif
    sg_submission_receipt* link = &_sgu_submission_owner.head;
    while (*link) {
        sg_submission_receipt receipt = *link;
        if (receipt->native) {
            receipt->status = _sgu_submission_native_poll((const _sgu_submission_native_t*)receipt->native);
            /* Unknown does not prove an in-flight native marker is safe to destroy. */
            if (receipt->status == SG_SUBMISSION_COMPLETE || receipt->status == SG_SUBMISSION_FAILED)
                _sgu_submission_release_native(receipt);
        }
        if (receipt->released && !receipt->native) {
            *link = receipt->next;
            --_sgu_submission_owner.count;
            free(receipt);
        } else link = &receipt->next;
    }
}
SOKOL_API_IMPL bool sg_submission_completion_supported(void) {
    if (!sg_isvalid()) return false;
#if defined(SOKOL_METAL)
    return _sg.mtl.valid && _sg.mtl.cmd_queue;
#elif defined(SOKOL_VULKAN)
    return _sg.vk.valid && _sg.vk.dev && _sg.vk.queue;
#elif defined(SOKOL_D3D11)
    return _sg.d3d11.dev && _sg.d3d11.ctx;
#elif defined(_SOKOL_ANY_GL)
    return _sgu_gl_completion_supported();
#elif defined(SOKOL_WGPU)
    return _sgu_wgpu_completion_supported();
#else
    return false;
#endif
}
SOKOL_API_IMPL sg_submission_receipt sg_commit_tracked(void) {
    sg_submission_receipt receipt = NULL;
    bool made = false;
    if (!sg_isvalid() || _sg.cur_pass.in_pass) return NULL;
    _sgu_submission_collect();
    if (sg_submission_completion_supported() && _sgu_submission_owner.count < SG_SUBMISSION_RECEIPT_CAPACITY) {
        receipt = (sg_submission_receipt)calloc(1, sizeof(*receipt));
        if (receipt) {
            receipt->native = calloc(1, sizeof(_sgu_submission_native_t));
            if (!receipt->native) { free(receipt); receipt = NULL; }
        }
    }
#if defined(SOKOL_METAL)
    /* Capture the exact frame command buffer before sg_commit resets it. */
    if (receipt) made = _sgu_submission_native_make((_sgu_submission_native_t*)receipt->native);
#endif
    sg_commit();
#if !defined(SOKOL_METAL)
    if (receipt) made = _sgu_submission_native_make((_sgu_submission_native_t*)receipt->native);
#endif
    if (receipt) {
        if (!made) {
            _sgu_submission_release_native(receipt);
            free(receipt);
            return NULL;
        }
        receipt->owner = &_sgu_submission_owner;
        receipt->generation = _sgu_submission_owner.generation;
        receipt->status = SG_SUBMISSION_PENDING;
        receipt->listed = true;
        receipt->next = _sgu_submission_owner.head;
        _sgu_submission_owner.head = receipt;
        ++_sgu_submission_owner.count;
    }
    return receipt;
}
SOKOL_API_IMPL sg_submission_status sg_query_submission_receipt(sg_submission_receipt receipt) {
    if (!receipt || !receipt->listed || receipt->released || receipt->owner != &_sgu_submission_owner ||
        receipt->generation != _sgu_submission_owner.generation || !sg_isvalid()) return SG_SUBMISSION_UNKNOWN;
    _sgu_submission_collect();
    return receipt->status;
}
SOKOL_API_IMPL void sg_destroy_submission_receipt(sg_submission_receipt receipt) {
    if (!receipt || receipt->released) return;
    if (!receipt->listed) { free(receipt); return; }
    receipt->released = true;
    /* A foreign live record stays with its original owner. Explicit shutdown
       before a backend switch prevents that case in a correct caller. */
    if (receipt->owner == &_sgu_submission_owner && sg_isvalid()) _sgu_submission_collect();
}
SOKOL_API_IMPL bool sg_shutdown_submission_receipts(void) {
    sg_submission_receipt receipt = _sgu_submission_owner.head;
#if defined(SOKOL_VULKAN)
    /* Vulkan fences cannot be destroyed while their queue operations run.
       This wait belongs only to explicit device shutdown, never polling. */
    if (receipt && sg_isvalid()) {
        VkResult result = vkDeviceWaitIdle(_sg.vk.dev);
        if (result != VK_SUCCESS && result != VK_ERROR_DEVICE_LOST) return false;
    }
#endif
    while (receipt) {
        sg_submission_receipt next = receipt->next;
        if (sg_isvalid()) _sgu_submission_release_native(receipt);
        else { free(receipt->native); receipt->native = NULL; }
        receipt->listed = false;
        receipt->next = NULL;
        receipt->status = SG_SUBMISSION_UNKNOWN;
        if (receipt->released) free(receipt);
        receipt = next;
    }
    _sgu_submission_owner.head = NULL;
    _sgu_submission_owner.count = 0;
    ++_sgu_submission_owner.generation;
#if defined(SOKOL_METAL)
    if (sg_isvalid()) _sgu_mtl_flushed_collect(true);
#endif
    return true;
}

/* Split submissions must not cost a frame slot: sokol_gfx waits for the oldest
   frame in flight whenever it starts a command buffer, so a split that started
   its next buffer the same way would make the CPU wait for the GPU mid-frame.

   Metal: a split buffer is made here without waiting on _sg.mtl.sem and adds no
   signal, so the frame still makes one wait and one signal. That signal comes
   from the frame's first buffer, which can finish before the rest of the frame.
   The frame's last split buffer is kept per uniform ring slot, and the commit
   listener waits for it before the next frame that reuses the slot records, the
   point at which sokol_gfx's own wait would have covered an unsplit frame.

   Vulkan: a split submits the frame slot's command buffers without a fence and
   continues in spare buffers of the same slot. The uniform, descriptor and
   staging rings keep their offsets. The slot's fence, signalled by the frame's
   last submission, covers every earlier one in queue order, so the spare
   buffers are reused only after sokol_gfx waits on it. */
#if defined(SOKOL_METAL)
static struct {
    void* tail;                                 /* retained: last split buffer of the frame being recorded */
    void* slot_tail[SG_NUM_INFLIGHT_FRAMES];    /* retained: last split buffer of the frame that used the slot */
} _sgu_mtl_split;

_SOKOL_PRIVATE void* _sgu_mtl_split_retain(id<MTLCommandBuffer> buffer) {
#if __has_feature(objc_arc)
    return (__bridge_retained void*)buffer;
#else
    return (void*)[buffer retain];
#endif
}

_SOKOL_PRIVATE void _sgu_mtl_split_release(void** slot) {
    if (!*slot) return;
#if __has_feature(objc_arc)
    CFRelease((CFTypeRef)*slot);
#else
    [(id<MTLCommandBuffer>)*slot release];
#endif
    *slot = NULL;
}

/* Runs in sg_commit after the frame's last buffer was committed and the uniform
   ring slot rotated. */
_SOKOL_PRIVATE void _sgu_mtl_split_on_commit(void* user_data) {
    _SOKOL_UNUSED(user_data);
    const uint32_t next = (uint32_t)_sg.mtl.cur_frame_rotate_index;
    const uint32_t done = (next + SG_NUM_INFLIGHT_FRAMES - 1) % SG_NUM_INFLIGHT_FRAMES;
    _sgu_mtl_split_release(&_sgu_mtl_split.slot_tail[done]);
    _sgu_mtl_split.slot_tail[done] = _sgu_mtl_split.tail;
    _sgu_mtl_split.tail = NULL;
    if (_sgu_mtl_split.slot_tail[next]) {
#if __has_feature(objc_arc)
        id<MTLCommandBuffer> last = (__bridge id<MTLCommandBuffer>)_sgu_mtl_split.slot_tail[next];
#else
        id<MTLCommandBuffer> last = (id<MTLCommandBuffer>)_sgu_mtl_split.slot_tail[next];
#endif
        [last waitUntilCompleted];
        _sgu_mtl_split_release(&_sgu_mtl_split.slot_tail[next]);
    }
}
#endif

#if defined(SOKOL_VULKAN)
typedef struct {
    VkCommandBuffer cmd;
    VkCommandBuffer stream;
} _sgu_vk_split_pair_t;

static struct {
    /* The context the pairs came from. sg_shutdown destroys the pool and its
       buffers, so pairs of an earlier context are dropped, never reused. */
    VkDevice device;
    VkCommandPool pool;
    _sgu_vk_split_pair_t* pairs[SG_NUM_INFLIGHT_FRAMES];
    int capacity[SG_NUM_INFLIGHT_FRAMES];
    int used[SG_NUM_INFLIGHT_FRAMES];
    uint32_t frame[SG_NUM_INFLIGHT_FRAMES];     /* _sg.frame_index + 1 of the last split in the slot */
} _sgu_vk_split;

/* A spare pair of the current frame slot, allocated from sokol_gfx's frame
   command pool, which frees it at shutdown. */
_SOKOL_PRIVATE bool _sgu_vk_split_next_pair(_sgu_vk_split_pair_t* out) {
    if (_sgu_vk_split.device != _sg.vk.dev || _sgu_vk_split.pool != _sg.vk.frame.cmd_pool) {
        for (int i = 0; i < SG_NUM_INFLIGHT_FRAMES; i++) free(_sgu_vk_split.pairs[i]);
        memset(&_sgu_vk_split, 0, sizeof(_sgu_vk_split));
        _sgu_vk_split.device = _sg.vk.dev;
        _sgu_vk_split.pool = _sg.vk.frame.cmd_pool;
    }
    const uint32_t slot = _sg.vk.frame_slot;
    if (_sgu_vk_split.frame[slot] != (uint32_t)_sg.frame_index + 1u) {
        _sgu_vk_split.frame[slot] = (uint32_t)_sg.frame_index + 1u;
        _sgu_vk_split.used[slot] = 0;
    }
    if (_sgu_vk_split.used[slot] == _sgu_vk_split.capacity[slot]) {
        const int capacity = _sgu_vk_split.capacity[slot] ? _sgu_vk_split.capacity[slot] * 2 : 4;
        _sgu_vk_split_pair_t* pairs = (_sgu_vk_split_pair_t*)realloc(_sgu_vk_split.pairs[slot],
            sizeof(_sgu_vk_split_pair_t) * (size_t)capacity);
        if (!pairs) return false;
        _sgu_vk_split.pairs[slot] = pairs;
        for (int i = _sgu_vk_split.capacity[slot]; i < capacity; i++) {
            VkCommandBufferAllocateInfo info;
            memset(&info, 0, sizeof(info));
            info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
            info.commandPool = _sg.vk.frame.cmd_pool;
            info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
            info.commandBufferCount = 2;
            VkCommandBuffer buffers[2] = { 0, 0 };
            if (vkAllocateCommandBuffers(_sg.vk.dev, &info, buffers) != VK_SUCCESS) return false;
            pairs[i].cmd = buffers[0];
            pairs[i].stream = buffers[1];
            _sgu_vk_split.capacity[slot] = i + 1;
        }
    }
    *out = _sgu_vk_split.pairs[slot][_sgu_vk_split.used[slot]++];
    return true;
}
#endif

#if defined(SOKOL_METAL)
/* Defined with the async compute state below. */
_SOKOL_PRIVATE void _sgu_mtl_async_on_commit(void* user_data);
#endif

SOKOL_API_IMPL bool sg_flush_commands(void) {
    if (!sg_isvalid() || _sg.cur_pass.in_pass) return false;
#if defined(SOKOL_METAL)
    /* No autorelease pool here: like sokol_gfx's own, the next command buffer
       is autoreleased into the caller's frame pool. */
    {
        /* Nothing recorded since the last flush or commit. */
        if (nil == _sg.mtl.cmd_buffer) return true;
        /* Registered with the current context; sg_shutdown drops it. Without the
           listener a split frame's ring slot could be reused too early. */
        bool listening = false;
        for (int i = 0; i < _sg.commit_listeners.upper && !listening; i++)
            listening = _sg.commit_listeners.items[i].func == _sgu_mtl_split_on_commit;
        if (!listening) {
            sg_commit_listener listener;
            memset(&listener, 0, sizeof(listener));
            listener.func = _sgu_mtl_split_on_commit;
            if (!sg_add_commit_listener(listener)) return false;
        }
        /* A copy leaves sokol_gfx's blit encoder open; the buffer cannot commit with it. */
        _sg_mtl_finish_blit_cmd_encoder();
        _sgu_mtl_watch(_sg.mtl.cmd_buffer);
        /* GPU pass timings wait for the frame's last buffer, which finishes last;
           the first buffer stays for the frame's start time. */
        _sgu_mtl_gpu_timing_frame_t* timing = &_sgu_mtl_gpu_timing_state.current;
        if (timing->command_buffer == _sg.mtl.cmd_buffer) {
            if (!timing->first_command_buffer) {
                timing->first_command_buffer = timing->command_buffer;
            } else {
#if !__has_feature(objc_arc)
                [timing->command_buffer release];
#endif
            }
            timing->command_buffer = nil;
        }
        [_sg.mtl.cmd_buffer commit];
        /* Async buffers that waited on this buffer's signals can run now. */
        _sgu_mtl_async_on_commit(NULL);
        /* The next buffer of the frame, made as sokol_gfx makes one but without
           the frame semaphore (see _sgu_mtl_split). Setting it now keeps the
           next pass from acquiring a buffer of its own. */
        MTLCommandBufferDescriptor* cmd_desc = [MTLCommandBufferDescriptor new];
        cmd_desc.retainedReferences = _sg.desc.metal.use_command_buffer_with_retained_references;
        cmd_desc.errorOptions = MTLCommandBufferErrorOptionEncoderExecutionStatus;
        _sg.mtl.cmd_buffer = [_sg.mtl.cmd_queue commandBufferWithDescriptor:cmd_desc];
#if !__has_feature(objc_arc)
        [cmd_desc release];
#endif
        [_sg.mtl.cmd_buffer enqueue];
        _sgu_mtl_split_release(&_sgu_mtl_split.tail);
        _sgu_mtl_split.tail = _sgu_mtl_split_retain(_sg.mtl.cmd_buffer);
    }
    return true;
#elif defined(SOKOL_VULKAN)
    /* Nothing recorded since the last flush or commit. */
    if (0 == _sg.vk.frame.cmd_buf) return true;
    _sgu_vk_split_pair_t next;
    if (!_sgu_vk_split_next_pair(&next)) return false;
    VkResult res = vkEndCommandBuffer(_sg.vk.frame.stream_cmd_buf);
    if (res == VK_SUCCESS) res = vkEndCommandBuffer(_sg.vk.frame.cmd_buf);
    if (res != VK_SUCCESS) return false;
    /* Stream copies first, as _sg_vk_submit_frame_command_buffers orders them.
       No fence and no swapchain semaphores: those belong to the frame's last
       submission. */
    VkSubmitInfo submits[2];
    memset(submits, 0, sizeof(submits));
    submits[0].sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submits[0].commandBufferCount = 1;
    submits[0].pCommandBuffers = &_sg.vk.frame.stream_cmd_buf;
    submits[1].sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submits[1].commandBufferCount = 1;
    submits[1].pCommandBuffers = &_sg.vk.frame.cmd_buf;
    res = vkQueueSubmit(_sg.vk.queue, 2, submits, VK_NULL_HANDLE);
    if (res != VK_SUCCESS) return false;
    VkCommandBufferBeginInfo begin;
    memset(&begin, 0, sizeof(begin));
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkResetCommandBuffer(next.cmd, 0);
    vkResetCommandBuffer(next.stream, 0);
    vkBeginCommandBuffer(next.cmd, &begin);
    vkBeginCommandBuffer(next.stream, &begin);
    _sg.vk.frame.cmd_buf = next.cmd;
    _sg.vk.frame.stream_cmd_buf = next.stream;
    /* A new command buffer has no bound state: bind the frame's descriptor
       buffer again (_sg_vk_bind_after_acquire) and drop the cached uniform
       addresses (_sg_vk_uniform_after_acquire), without rewinding either ring. */
    if (_sg.vk.bind.cur_dev_addr) {
        VkDescriptorBufferBindingInfoEXT bind_info;
        memset(&bind_info, 0, sizeof(bind_info));
        bind_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_BUFFER_BINDING_INFO_EXT;
        bind_info.address = _sg.vk.bind.cur_dev_addr;
        bind_info.usage = VK_BUFFER_USAGE_RESOURCE_DESCRIPTOR_BUFFER_BIT_EXT |
                          VK_BUFFER_USAGE_SAMPLER_DESCRIPTOR_BUFFER_BIT_EXT;
        _sg.vk.ext.cmd_bind_descriptor_buffers(_sg.vk.frame.cmd_buf, 1, &bind_info);
    }
    for (size_t i = 0; i < SG_MAX_UNIFORMBLOCK_BINDSLOTS; i++) {
        _sg.vk.uniforms.addr_info[i].address = 0;
        _sg.vk.uniforms.addr_info[i].range = 0;
    }
    return true;
#elif defined(SOKOL_WGPU)
    /* Writes the uniforms recorded so far and submits the encoder. Queue order
       keeps this submission's uniforms apart from later writes to the same
       buffer. The next pass makes a new encoder. */
    _sg_wgpu_commit();
    return true;
#elif defined(SOKOL_D3D11)
    /* The driver splits its command buffer at a flush. */
#if defined(__cplusplus)
    _sg.d3d11.ctx->Flush();
#else
    _sg.d3d11.ctx->lpVtbl->Flush(_sg.d3d11.ctx);
#endif
    return true;
#elif defined(_SOKOL_ANY_GL)
    if (!_sgu_gl_completion_supported()) return false;
    _sgu_gl_flush();
    return true;
#else
    return false;
#endif
}

/*--- Acceleration Structures ------------------------------------------------*/

/* Native state per backend. Vulkan keeps the structure in its own buffer. The
   instance buffers form a ring with one slot per sokol frame in flight, so the
   CPU never rewrites a slot the GPU still reads. */
#if defined(SOKOL_VULKAN)
typedef struct {
    VkBuffer buf;
    VkDeviceMemory mem;
    VkDeviceAddress addr;
    void* map;
} _sgu_vk_mem_t;

typedef struct {
    VkAccelerationStructureKHR as;
    _sgu_vk_mem_t store;
    VkDeviceAddress addr;
    VkDeviceSize build_scratch;
    VkDeviceSize update_scratch;
    _sgu_vk_mem_t instances[SG_NUM_INFLIGHT_FRAMES];
    _sgu_vk_mem_t blas_addrs;
} _sgu_accel_native_t;
#elif defined(SOKOL_METAL)
/* Objective-C objects are held as retained void* so the structs stay plain C
   under both ARC and manual reference counting. */
typedef struct {
    void* as;
    void* blas_array;   /* NSArray of the BLAS objects of a TLAS */
    void* instances[SG_NUM_INFLIGHT_FRAMES];
    uint64_t build_scratch;
    uint64_t refit_scratch;
} _sgu_accel_native_t;
#else
typedef struct { int unused; } _sgu_accel_native_t;
#endif

/* Backend-neutral part. A TLAS keeps a reference on each BLAS it lists. The
   desc label is not stored. */
struct sg_accel_t {
    bool is_tlas;
    bool built;
    bool allow_update;
    bool destroy_requested;     /* BLAS destroyed while a TLAS still uses it */
    bool recorded;              /* a TLAS build or refit ran in last_frame */
    uint32_t last_frame;
    int refs;
    sg_blas_geometry inline_geo;
    sg_blas_geometry* geometries;
    int geometry_count;
    sg_accel* blas_list;
    int blas_count;
    int max_instances;
    int built_count;
    _sgu_accel_native_t native;
};

/* sg_gpu_accel_instance must keep the 64-byte layout the conversion kernels read. */
typedef char _sgu_gpu_accel_instance_size_check[(sizeof(sg_gpu_accel_instance) == 64) ? 1 : -1];

_SOKOL_PRIVATE _sg_buffer_t* _sgu_accel_input_buffer(sg_buffer id, int offset, int64_t bytes) {
    _sg_buffer_t* buf = _sg_lookup_buffer(id.id);
    if (!buf || buf->slot.state != SG_RESOURCESTATE_VALID || !buf->cmn.usage.storage_buffer) return 0;
    if (offset < 0 || bytes < 0 || (int64_t)offset + bytes > (int64_t)buf->cmn.size) return 0;
    #if defined(SOKOL_VULKAN)
    if (!buf->vk.dev_addr) return 0;
    #endif
    return buf;
}

_SOKOL_PRIVATE int _sgu_accel_index_size(sg_accel_index_format format) {
    return format == SG_ACCEL_INDEXFORMAT_UINT16 ? 2 : (format == SG_ACCEL_INDEXFORMAT_UINT32 ? 4 : 0);
}

_SOKOL_PRIVATE bool _sgu_accel_validate_geometry(const sg_blas_geometry* g) {
    if (!g) return false;
    if ((int)g->index_format < (int)SG_ACCEL_INDEXFORMAT_NONE ||
        (int)g->index_format > (int)SG_ACCEL_INDEXFORMAT_UINT32) return false;
    if (g->vertex_count < 3 || g->vertex_stride < 12 || (g->vertex_stride & 3) ||
        g->vertex_offset < 0 || (g->vertex_offset & 3)) return false;
    if (g->index_format == SG_ACCEL_INDEXFORMAT_NONE) {
        if (g->vertex_count % 3) return false;
    } else if (g->index_count < 3 || (g->index_count % 3) || g->index_offset < 0 ||
               (g->index_offset % _sgu_accel_index_size(g->index_format))) {
        return false;
    }
    return true;
}

/* Returns the buffers one BLAS geometry reads, or false when one is gone or too small. */
_SOKOL_PRIVATE bool _sgu_accel_geo_buffers(const sg_blas_geometry* g, _sg_buffer_t** vb, _sg_buffer_t** ib) {
    const int64_t vbytes = (int64_t)g->vertex_stride * (int64_t)(g->vertex_count - 1) + 12;
    *vb = _sgu_accel_input_buffer(g->vertex_buffer, g->vertex_offset, vbytes);
    *ib = 0;
    if (!*vb) return false;
    if (g->index_format != SG_ACCEL_INDEXFORMAT_NONE) {
        *ib = _sgu_accel_input_buffer(g->index_buffer, g->index_offset,
            (int64_t)g->index_count * _sgu_accel_index_size(g->index_format));
        if (!*ib) return false;
    }
    return true;
}

_SOKOL_PRIVATE int _sgu_accel_geo_triangle_count(const sg_blas_geometry* g) {
    return (g->index_format == SG_ACCEL_INDEXFORMAT_NONE ? g->vertex_count : g->index_count) / 3;
}

_SOKOL_PRIVATE uint64_t _sgu_accel_total_triangles(const sg_accel blas) {
    uint64_t total = 0;
    for (int i = 0; i < blas->geometry_count; i++) {
        total += (uint64_t)_sgu_accel_geo_triangle_count(&blas->geometries[i]);
    }
    return total;
}

/* Sends text at the caller's level. sokol_gfx has no log item for these
   messages, so item 0 carries the text. */
_SOKOL_PRIVATE void _sgu_accel_logv(uint32_t level, const char* fmt, va_list args) {
    if (!_sg.desc.logger.func) return;
    char msg[512];  /* the accel report lines carry a full instance transform */
    vsnprintf(msg, sizeof(msg), fmt, args);
    _sg.desc.logger.func("sg_gfx_utils", level, 0, msg, 0, 0, _sg.desc.logger.user_data);
}

_SOKOL_PRIVATE void _sgu_accel_log_level(uint32_t level, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    _sgu_accel_logv(level, fmt, args);
    va_end(args);
}

/* Validation failures keep the error level. Reports choose their level. */
_SOKOL_PRIVATE void _sgu_accel_log(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    _sgu_accel_logv(1, fmt, args);
    va_end(args);
}

/* The layouts that sg_make_shader_accel recorded, one entry per shader. Vulkan
   and Metal read them in sg_accel_bind. Entries of destroyed shaders are
   dropped on the next add. */
#define _SGU_ACCEL_MAX_SHADERS (64)
static struct {
    uint32_t id[_SGU_ACCEL_MAX_SHADERS];
    sg_accel_layout_desc layout[_SGU_ACCEL_MAX_SHADERS];
    int count;
} _sgu_accel_shaders;

_SOKOL_PRIVATE void _sgu_accel_prune_shaders(void) {
    int keep = 0;
    for (int i = 0; i < _sgu_accel_shaders.count; i++) {
        if (!_sg_lookup_shader(_sgu_accel_shaders.id[i])) continue;
        _sgu_accel_shaders.id[keep] = _sgu_accel_shaders.id[i];
        _sgu_accel_shaders.layout[keep] = _sgu_accel_shaders.layout[i];
        keep++;
    }
    _sgu_accel_shaders.count = keep;
}

/* Returns the recorded layout of a slot of a shader, or 0 if there is none. */
_SOKOL_PRIVATE const sg_accel_slot_layout* _sgu_accel_find_slot(uint32_t shader_id, int slot) {
    for (int i = 0; i < _sgu_accel_shaders.count; i++) {
        if (_sgu_accel_shaders.id[i] != shader_id) continue;
        const sg_accel_layout_desc* layout = &_sgu_accel_shaders.layout[i];
        for (int j = 0; j < layout->num_slots; j++) {
            if (layout->slots[j].slot == slot) return &layout->slots[j];
        }
    }
    return 0;
}

/* Checks what does not depend on the backend. */
_SOKOL_PRIVATE bool _sgu_accel_validate_slots(const sg_accel_layout_desc* layout) {
    if (layout->num_slots < 0 || layout->num_slots > SG_ACCEL_MAX_SLOTS) {
        _sgu_accel_log("sg_make_shader_accel: num_slots %d is not in 0..%d", layout->num_slots, SG_ACCEL_MAX_SLOTS);
        return false;
    }
    for (int i = 0; i < layout->num_slots; i++) {
        const int slot = layout->slots[i].slot;
        if (slot >= SG_ACCEL_MAX_SLOTS) {
            _sgu_accel_log("sg_make_shader_accel: slot %d is not below %d", slot, SG_ACCEL_MAX_SLOTS);
            return false;
        }
        for (int j = 0; j < i; j++) {
            if (layout->slots[j].slot == slot) {
                _sgu_accel_log("sg_make_shader_accel: slot %d is listed twice", slot);
                return false;
            }
        }
    }
    return true;
}

/*--- Acceleration Structures: Vulkan ----------------------------------------*/
#if defined(SOKOL_VULKAN)

static struct {
    bool init;
    bool supported;
    VkDevice device;
    VkDeviceSize scratch_align;
    uint64_t max_primitives;
    uint64_t max_instances;
    uint64_t max_geometries;
    VkShaderModule conv_mod;
    VkPipelineLayout conv_layout;
    VkPipeline conv_pip;
    PFN_vkCreateAccelerationStructureKHR create;
    PFN_vkDestroyAccelerationStructureKHR destroy;
    PFN_vkGetAccelerationStructureBuildSizesKHR get_build_sizes;
    PFN_vkGetAccelerationStructureDeviceAddressKHR get_address;
    PFN_vkCmdBuildAccelerationStructuresKHR cmd_build;
} _sgu_vk_accel_state;

#define _SGU_VK_ACCEL_LOAD(field, name) \
    _sgu_vk_accel_state.field = (PFN_##name)vkGetDeviceProcAddr(_sgu_vk_accel_state.device, #name)

/* True when the GPU lists every extension name in names. */
_SOKOL_PRIVATE bool _sgu_vk_accel_has_extensions(const char* const* names, int name_count) {
    uint32_t count = 0;
    if (vkEnumerateDeviceExtensionProperties(_sg.vk.phys_dev, 0, &count, 0) != VK_SUCCESS || count == 0) return false;
    VkExtensionProperties* props = (VkExtensionProperties*)malloc(sizeof(VkExtensionProperties) * count);
    if (!props) return false;
    bool all = false;
    if (vkEnumerateDeviceExtensionProperties(_sg.vk.phys_dev, 0, &count, props) == VK_SUCCESS) {
        all = true;
        for (int n = 0; n < name_count && all; n++) {
            bool found = false;
            for (uint32_t i = 0; i < count && !found; i++) {
                found = 0 == strcmp(props[i].extensionName, names[n]);
            }
            all = found;
        }
    }
    free(props);
    return all;
}

/* Loads entry points once per device. The GPU must list the extensions and
   offer the features; the application must have enabled them (see the
   contract above). */
_SOKOL_PRIVATE bool _sgu_vk_accel_supported(void) {
    if (!_sg.vk.valid || !_sg.vk.dev) return false;
    if (_sgu_vk_accel_state.init && _sgu_vk_accel_state.device == _sg.vk.dev) {
        return _sgu_vk_accel_state.supported;
    }
    memset(&_sgu_vk_accel_state, 0, sizeof(_sgu_vk_accel_state));
    _sgu_vk_accel_state.init = true;
    _sgu_vk_accel_state.device = _sg.vk.dev;

    static const char* const extensions[3] = {
        VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME,
        VK_KHR_RAY_QUERY_EXTENSION_NAME,
        VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME
    };
    if (!_sgu_vk_accel_has_extensions(extensions, 3)) return false;

    _SG_STRUCT(VkPhysicalDeviceRayQueryFeaturesKHR, rq_features);
    rq_features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR;
    _SG_STRUCT(VkPhysicalDeviceAccelerationStructureFeaturesKHR, as_features);
    as_features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR;
    as_features.pNext = &rq_features;
    _SG_STRUCT(VkPhysicalDeviceFeatures2, features);
    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    features.pNext = &as_features;
    vkGetPhysicalDeviceFeatures2(_sg.vk.phys_dev, &features);
    if (!as_features.accelerationStructure || !rq_features.rayQuery) return false;

    _SG_STRUCT(VkPhysicalDeviceAccelerationStructurePropertiesKHR, as_props);
    as_props.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR;
    _SG_STRUCT(VkPhysicalDeviceProperties2, props);
    props.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    props.pNext = &as_props;
    vkGetPhysicalDeviceProperties2(_sg.vk.phys_dev, &props);
    _sgu_vk_accel_state.scratch_align = as_props.minAccelerationStructureScratchOffsetAlignment
        ? as_props.minAccelerationStructureScratchOffsetAlignment : 1;
    _sgu_vk_accel_state.max_primitives = as_props.maxPrimitiveCount;
    _sgu_vk_accel_state.max_instances = as_props.maxInstanceCount;
    _sgu_vk_accel_state.max_geometries = as_props.maxGeometryCount;

    _SGU_VK_ACCEL_LOAD(create, vkCreateAccelerationStructureKHR);
    _SGU_VK_ACCEL_LOAD(destroy, vkDestroyAccelerationStructureKHR);
    _SGU_VK_ACCEL_LOAD(get_build_sizes, vkGetAccelerationStructureBuildSizesKHR);
    _SGU_VK_ACCEL_LOAD(get_address, vkGetAccelerationStructureDeviceAddressKHR);
    _SGU_VK_ACCEL_LOAD(cmd_build, vkCmdBuildAccelerationStructuresKHR);
    _sgu_vk_accel_state.supported = _sgu_vk_accel_state.create && _sgu_vk_accel_state.destroy &&
        _sgu_vk_accel_state.get_build_sizes && _sgu_vk_accel_state.get_address && _sgu_vk_accel_state.cmd_build;
    return _sgu_vk_accel_state.supported;
}

/* Memory comes from sokol's allocator. STORAGE_BUFFER memory is device local
   with a device address; UNIFORMS memory is host visible, coherent and also
   has a device address, which suits instance data written by the CPU. */
_SOKOL_PRIVATE bool _sgu_vk_accel_alloc(_sgu_vk_mem_t* out, VkDeviceSize size, VkBufferUsageFlags usage, _sg_vk_memtype_t type) {
    memset(out, 0, sizeof(*out));
    VkDevice dev = _sgu_vk_accel_state.device;
    _SG_STRUCT(VkBufferCreateInfo, create_info);
    create_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    create_info.size = size ? size : 16;
    create_info.usage = usage | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    create_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    if (vkCreateBuffer(dev, &create_info, 0, &out->buf) != VK_SUCCESS) {
        _SG_ERROR(VULKAN_CREATE_BUFFER_FAILED);
        memset(out, 0, sizeof(*out));
        return false;
    }
    _SG_STRUCT(VkMemoryRequirements, reqs);
    vkGetBufferMemoryRequirements(dev, out->buf, &reqs);
    out->mem = _sg_vk_mem_alloc_device_memory(type, &reqs);
    if (!out->mem) {
        _SG_ERROR(VULKAN_ALLOC_BUFFER_DEVICE_MEMORY_FAILED);
        vkDestroyBuffer(dev, out->buf, 0);
        memset(out, 0, sizeof(*out));
        return false;
    }
    if (vkBindBufferMemory(dev, out->buf, out->mem, 0) != VK_SUCCESS) {
        _SG_ERROR(VULKAN_BIND_BUFFER_MEMORY_FAILED);
        vkDestroyBuffer(dev, out->buf, 0);
        vkFreeMemory(dev, out->mem, 0);
        memset(out, 0, sizeof(*out));
        return false;
    }
    _SG_STRUCT(VkBufferDeviceAddressInfo, addr_info);
    addr_info.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO;
    addr_info.buffer = out->buf;
    out->addr = vkGetBufferDeviceAddress(dev, &addr_info);
    if (type == _SG_VK_MEMTYPE_UNIFORMS) {
        if (vkMapMemory(dev, out->mem, 0, VK_WHOLE_SIZE, 0, &out->map) != VK_SUCCESS) {
            vkDestroyBuffer(dev, out->buf, 0);
            vkFreeMemory(dev, out->mem, 0);
            memset(out, 0, sizeof(*out));
            return false;
        }
    }
    return true;
}

/* Deferred free goes through sokol's delete queue: it runs after the GPU
   finished the frame slot. After sg_shutdown the device is idle. */
_SOKOL_PRIVATE void _sgu_vk_accel_free(_sgu_vk_mem_t* mem) {
    if (!mem->buf && !mem->mem) return;
    if (sg_isvalid()) {
        if (mem->buf) _sg_vk_delete_queue_add(_sg_vk_buffer_destructor, (void*)mem->buf);
        if (mem->mem) _sg_vk_delete_queue_add(_sg_vk_memory_destructor, (void*)mem->mem);
    } else {
        if (mem->buf) vkDestroyBuffer(_sgu_vk_accel_state.device, mem->buf, 0);
        if (mem->mem) vkFreeMemory(_sgu_vk_accel_state.device, mem->mem, 0);
    }
    memset(mem, 0, sizeof(*mem));
}

_SOKOL_PRIVATE void _sgu_vk_accel_destructor(void* obj) {
    if (!_sgu_vk_accel_state.destroy) return;
    _sgu_vk_accel_state.destroy(_sgu_vk_accel_state.device, (VkAccelerationStructureKHR)obj, 0);
}

_SOKOL_PRIVATE void _sgu_vk_accel_barrier(VkCommandBuffer cmd, VkPipelineStageFlags2 src_stage, VkAccessFlags2 src_access,
    VkPipelineStageFlags2 dst_stage, VkAccessFlags2 dst_access) {
    _SG_STRUCT(VkMemoryBarrier2, barrier);
    barrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
    barrier.srcStageMask = src_stage;
    barrier.srcAccessMask = src_access;
    barrier.dstStageMask = dst_stage;
    barrier.dstAccessMask = dst_access;
    _SG_STRUCT(VkDependencyInfo, dependency);
    dependency.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    dependency.memoryBarrierCount = 1;
    dependency.pMemoryBarriers = &barrier;
    vkCmdPipelineBarrier2(cmd, &dependency);
}

/* Fills the geometries, build info and ranges for one structure. Mode, source,
   destination and scratch are left to the caller. For a TLAS, instance_count
   and instance_addr describe the instance buffer; geos and ranges hold 1 item.
   For a BLAS, geos, ranges and opt_prim_counts hold a->geometry_count items. */
_SOKOL_PRIVATE bool _sgu_vk_accel_fill(const sg_accel a, VkAccelerationStructureGeometryKHR* geos,
    VkAccelerationStructureBuildGeometryInfoKHR* info, VkAccelerationStructureBuildRangeInfoKHR* ranges,
    uint32_t* opt_prim_counts, uint32_t instance_count, VkDeviceAddress instance_addr) {
    info->sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR;
    info->flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;
    if (a->allow_update) info->flags |= VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR;
    info->pGeometries = geos;
    if (a->is_tlas) {
        memset(&geos[0], 0, sizeof(geos[0]));
        memset(&ranges[0], 0, sizeof(ranges[0]));
        geos[0].sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR;
        geos[0].geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
        geos[0].geometry.instances.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
        geos[0].geometry.instances.arrayOfPointers = VK_FALSE;
        geos[0].geometry.instances.data.deviceAddress = instance_addr;
        info->type = VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR;
        info->geometryCount = 1;
        ranges[0].primitiveCount = instance_count;
        if (opt_prim_counts) opt_prim_counts[0] = instance_count;
        return true;
    }
    info->type = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR;
    info->geometryCount = (uint32_t)a->geometry_count;
    for (int i = 0; i < a->geometry_count; i++) {
        _sg_buffer_t* vb = 0;
        _sg_buffer_t* ib = 0;
        const sg_blas_geometry* g = &a->geometries[i];
        if (!_sgu_accel_geo_buffers(g, &vb, &ib)) return false;
        VkAccelerationStructureGeometryKHR* geo = &geos[i];
        memset(geo, 0, sizeof(*geo));
        geo->sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR;
        geo->geometryType = VK_GEOMETRY_TYPE_TRIANGLES_KHR;
        geo->flags = g->opaque ? VK_GEOMETRY_OPAQUE_BIT_KHR : 0;
        VkAccelerationStructureGeometryTrianglesDataKHR* tri = &geo->geometry.triangles;
        tri->sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR;
        tri->vertexFormat = VK_FORMAT_R32G32B32_SFLOAT;
        tri->vertexData.deviceAddress = vb->vk.dev_addr + (VkDeviceAddress)g->vertex_offset;
        tri->vertexStride = (VkDeviceSize)g->vertex_stride;
        tri->maxVertex = (uint32_t)(g->vertex_count - 1);
        tri->indexType = VK_INDEX_TYPE_NONE_KHR;
        if (ib) {
            tri->indexType = (g->index_format == SG_ACCEL_INDEXFORMAT_UINT16) ? VK_INDEX_TYPE_UINT16 : VK_INDEX_TYPE_UINT32;
            tri->indexData.deviceAddress = ib->vk.dev_addr + (VkDeviceAddress)g->index_offset;
        }
        memset(&ranges[i], 0, sizeof(ranges[i]));
        ranges[i].primitiveCount = (uint32_t)_sgu_accel_geo_triangle_count(g);
        if (opt_prim_counts) opt_prim_counts[i] = ranges[i].primitiveCount;
    }
    return true;
}

#define _SGU_VK_ACCEL_STACK_GEOS (8)

_SOKOL_PRIVATE bool _sgu_vk_accel_make(sg_accel a, const char* label) {
    if (!_sgu_vk_accel_supported()) return false;
    VkDevice dev = _sgu_vk_accel_state.device;
    VkDeviceAddress instance_addr = 0;
    const uint32_t geo_count = a->is_tlas ? 1u : (uint32_t)a->geometry_count;
    if ((uint64_t)geo_count > _sgu_vk_accel_state.max_geometries) return false;
    if (a->is_tlas ? ((uint64_t)a->max_instances > _sgu_vk_accel_state.max_instances)
                   : (_sgu_accel_total_triangles(a) > _sgu_vk_accel_state.max_primitives)) {
        return false;
    }
    if (a->is_tlas) {
        const VkDeviceSize bytes = (VkDeviceSize)a->max_instances * sizeof(VkAccelerationStructureInstanceKHR);
        for (int i = 0; i < SG_NUM_INFLIGHT_FRAMES; i++) {
            if (!_sgu_vk_accel_alloc(&a->native.instances[i], bytes,
                VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                _SG_VK_MEMTYPE_UNIFORMS)) {
                return false;
            }
        }
        const VkDeviceSize addr_bytes = (VkDeviceSize)a->blas_count * sizeof(uint64_t);
        if (!_sgu_vk_accel_alloc(&a->native.blas_addrs, addr_bytes, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, _SG_VK_MEMTYPE_UNIFORMS)) {
            return false;
        }
        uint64_t* dst_addrs = (uint64_t*)a->native.blas_addrs.map;
        for (int i = 0; i < a->blas_count; i++) {
            dst_addrs[i] = (uint64_t)a->blas_list[i]->native.addr;
        }
        instance_addr = a->native.instances[0].addr;
    }
    VkAccelerationStructureGeometryKHR stack_geos[_SGU_VK_ACCEL_STACK_GEOS];
    VkAccelerationStructureBuildRangeInfoKHR stack_ranges[_SGU_VK_ACCEL_STACK_GEOS];
    uint32_t stack_prims[_SGU_VK_ACCEL_STACK_GEOS];
    VkAccelerationStructureGeometryKHR* geos = stack_geos;
    VkAccelerationStructureBuildRangeInfoKHR* ranges = stack_ranges;
    uint32_t* prims = stack_prims;
    void* heap_mem = 0;
    if (geo_count > _SGU_VK_ACCEL_STACK_GEOS) {
        const size_t total = (sizeof(*geos) + sizeof(*ranges) + sizeof(*prims)) * (size_t)geo_count;
        heap_mem = calloc(1, total);
        if (!heap_mem) return false;
        geos = (VkAccelerationStructureGeometryKHR*)heap_mem;
        ranges = (VkAccelerationStructureBuildRangeInfoKHR*)(geos + geo_count);
        prims = (uint32_t*)(ranges + geo_count);
    }
    _SG_STRUCT(VkAccelerationStructureBuildGeometryInfoKHR, info);
    if (!_sgu_vk_accel_fill(a, geos, &info, ranges, prims, (uint32_t)a->max_instances, instance_addr)) {
        free(heap_mem);
        return false;
    }
    _SG_STRUCT(VkAccelerationStructureBuildSizesInfoKHR, sizes);
    sizes.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR;
    _sgu_vk_accel_state.get_build_sizes(dev, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &info, prims, &sizes);
    free(heap_mem);
    a->native.build_scratch = sizes.buildScratchSize;
    a->native.update_scratch = sizes.updateScratchSize;
    if (!_sgu_vk_accel_alloc(&a->native.store, sizes.accelerationStructureSize,
        VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR, _SG_VK_MEMTYPE_STORAGE_BUFFER)) {
        return false;
    }
    _SG_STRUCT(VkAccelerationStructureCreateInfoKHR, create_info);
    create_info.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR;
    create_info.buffer = a->native.store.buf;
    create_info.size = sizes.accelerationStructureSize;
    create_info.type = info.type;
    if (_sgu_vk_accel_state.create(dev, &create_info, 0, &a->native.as) != VK_SUCCESS || !a->native.as) {
        a->native.as = 0;
        return false;
    }
    _SG_STRUCT(VkAccelerationStructureDeviceAddressInfoKHR, addr_info);
    addr_info.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR;
    addr_info.accelerationStructure = a->native.as;
    a->native.addr = _sgu_vk_accel_state.get_address(dev, &addr_info);
    _sg_vk_set_object_label(VK_OBJECT_TYPE_ACCELERATION_STRUCTURE_KHR, (uint64_t)a->native.as, label);
    return true;
}

_SOKOL_PRIVATE void _sgu_vk_accel_destroy(sg_accel a) {
    if (a->native.as) {
        if (sg_isvalid()) _sg_vk_delete_queue_add(_sgu_vk_accel_destructor, (void*)a->native.as);
        else _sgu_vk_accel_destructor((void*)a->native.as);
        a->native.as = 0;
    }
    _sgu_vk_accel_free(&a->native.store);
    _sgu_vk_accel_free(&a->native.blas_addrs);
    for (int i = 0; i < SG_NUM_INFLIGHT_FRAMES; i++) _sgu_vk_accel_free(&a->native.instances[i]);
}

/* One scratch buffer per frame slot. It only grows. Builds of one frame take
   consecutive ranges at scratch_align offsets, and the barriers around each
   build order them. Growing replaces the buffer for later builds of the frame;
   builds already recorded keep using the old one, which is freed through the
   delete queue after the GPU finished the slot. */
static struct {
    _sgu_vk_mem_t mem[SG_NUM_INFLIGHT_FRAMES];
    VkDeviceSize capacity[SG_NUM_INFLIGHT_FRAMES];  /* usable bytes after the alignment pad */
    VkDeviceSize pad[SG_NUM_INFLIGHT_FRAMES];       /* bytes from the buffer start to the first aligned address */
    VkDeviceSize used[SG_NUM_INFLIGHT_FRAMES];
    uint32_t frame[SG_NUM_INFLIGHT_FRAMES];
} _sgu_vk_accel_scratch;

/* Returns the aligned device address of size scratch bytes, or 0 on failure. */
_SOKOL_PRIVATE VkDeviceAddress _sgu_vk_accel_scratch_alloc(VkDeviceSize size) {
    const uint32_t slot = _sg.vk.frame_slot;
    const VkDeviceSize align = _sgu_vk_accel_state.scratch_align;
    if (size < 1) size = 1;
    if (_sgu_vk_accel_scratch.frame[slot] != _sg.frame_index) {
        _sgu_vk_accel_scratch.frame[slot] = _sg.frame_index;
        _sgu_vk_accel_scratch.used[slot] = 0;
    }
    VkDeviceSize used = (_sgu_vk_accel_scratch.used[slot] + align - 1) & ~(align - 1);
    if (!_sgu_vk_accel_scratch.mem[slot].buf || used + size > _sgu_vk_accel_scratch.capacity[slot]) {
        VkDeviceSize capacity = _sgu_vk_accel_scratch.capacity[slot] * 2;
        if (capacity < size) capacity = size;
        _sgu_vk_mem_t mem;
        if (!_sgu_vk_accel_alloc(&mem, capacity + align, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, _SG_VK_MEMTYPE_STORAGE_BUFFER)) {
            return 0;
        }
        _sgu_vk_accel_free(&_sgu_vk_accel_scratch.mem[slot]);
        _sgu_vk_accel_scratch.mem[slot] = mem;
        _sgu_vk_accel_scratch.capacity[slot] = capacity;
        _sgu_vk_accel_scratch.pad[slot] = ((mem.addr + align - 1) & ~(align - 1)) - mem.addr;
        used = 0;
    }
    _sgu_vk_accel_scratch.used[slot] = used + size;
    return _sgu_vk_accel_scratch.mem[slot].addr + _sgu_vk_accel_scratch.pad[slot] + used;
}

/* Precompiled Vulkan 1.2 SPIR-V compute kernel (local_size_x = 64, BDA +
   32-byte push constants, zero descriptor sets, no shaderInt64 requirement)
   converting sg_gpu_accel_instance records into VkAccelerationStructureInstanceKHR. */
static const uint32_t _sgu_vk_tlas_conv_spv[727] = {
    0x07230203u, 0x00010500u, 0x0008000bu, 0x000000b9u, 0x00000000u, 0x00020011u, 0x00000001u, 0x00020011u,
    0x000014e3u, 0x0006000bu, 0x00000001u, 0x4c534c47u, 0x6474732eu, 0x3035342eu, 0x00000000u, 0x0003000eu,
    0x000014e4u, 0x00000001u, 0x0007000fu, 0x00000005u, 0x00000004u, 0x6e69616du, 0x00000000u, 0x0000000bu,
    0x00000014u, 0x00060010u, 0x00000004u, 0x00000011u, 0x00000040u, 0x00000001u, 0x00000001u, 0x00040047u,
    0x0000000bu, 0x0000000bu, 0x0000001cu, 0x00030047u, 0x00000012u, 0x00000002u, 0x00050048u, 0x00000012u,
    0x00000000u, 0x00000023u, 0x00000000u, 0x00050048u, 0x00000012u, 0x00000001u, 0x00000023u, 0x00000008u,
    0x00050048u, 0x00000012u, 0x00000002u, 0x00000023u, 0x00000010u, 0x00050048u, 0x00000012u, 0x00000003u,
    0x00000023u, 0x00000018u, 0x00050048u, 0x00000012u, 0x00000004u, 0x00000023u, 0x0000001cu, 0x00050048u,
    0x00000028u, 0x00000000u, 0x00000023u, 0x00000000u, 0x00050048u, 0x00000028u, 0x00000001u, 0x00000023u,
    0x00000010u, 0x00050048u, 0x00000028u, 0x00000002u, 0x00000023u, 0x00000020u, 0x00050048u, 0x00000028u,
    0x00000003u, 0x00000023u, 0x00000030u, 0x00050048u, 0x00000028u, 0x00000004u, 0x00000023u, 0x00000034u,
    0x00050048u, 0x00000028u, 0x00000005u, 0x00000023u, 0x00000038u, 0x00050048u, 0x00000028u, 0x00000006u,
    0x00000023u, 0x0000003cu, 0x00040047u, 0x00000029u, 0x00000006u, 0x00000040u, 0x00030047u, 0x0000002au,
    0x00000002u, 0x00040048u, 0x0000002au, 0x00000000u, 0x00000018u, 0x00050048u, 0x0000002au, 0x00000000u,
    0x00000023u, 0x00000000u, 0x00040047u, 0x0000007du, 0x00000006u, 0x00000008u, 0x00030047u, 0x0000007eu,
    0x00000002u, 0x00040048u, 0x0000007eu, 0x00000000u, 0x00000018u, 0x00050048u, 0x0000007eu, 0x00000000u,
    0x00000023u, 0x00000000u, 0x00050048u, 0x0000008cu, 0x00000000u, 0x00000023u, 0x00000000u, 0x00050048u,
    0x0000008cu, 0x00000001u, 0x00000023u, 0x00000010u, 0x00050048u, 0x0000008cu, 0x00000002u, 0x00000023u,
    0x00000020u, 0x00050048u, 0x0000008cu, 0x00000003u, 0x00000023u, 0x00000030u, 0x00050048u, 0x0000008cu,
    0x00000004u, 0x00000023u, 0x00000034u, 0x00050048u, 0x0000008cu, 0x00000005u, 0x00000023u, 0x00000038u,
    0x00040047u, 0x0000008du, 0x00000006u, 0x00000040u, 0x00030047u, 0x0000008eu, 0x00000002u, 0x00040048u,
    0x0000008eu, 0x00000000u, 0x00000019u, 0x00050048u, 0x0000008eu, 0x00000000u, 0x00000023u, 0x00000000u,
    0x00040047u, 0x00000096u, 0x0000000bu, 0x00000019u, 0x00020013u, 0x00000002u, 0x00030021u, 0x00000003u,
    0x00000002u, 0x00040015u, 0x00000006u, 0x00000020u, 0x00000000u, 0x00040017u, 0x00000009u, 0x00000006u,
    0x00000003u, 0x00040020u, 0x0000000au, 0x00000001u, 0x00000009u, 0x0004003bu, 0x0000000au, 0x0000000bu,
    0x00000001u, 0x0004002bu, 0x00000006u, 0x0000000cu, 0x00000000u, 0x00040020u, 0x0000000du, 0x00000001u,
    0x00000006u, 0x00040017u, 0x00000011u, 0x00000006u, 0x00000002u, 0x0007001eu, 0x00000012u, 0x00000011u,
    0x00000011u, 0x00000011u, 0x00000006u, 0x00000006u, 0x00040020u, 0x00000013u, 0x00000009u, 0x00000012u,
    0x0004003bu, 0x00000013u, 0x00000014u, 0x00000009u, 0x00040015u, 0x00000015u, 0x00000020u, 0x00000001u,
    0x0004002bu, 0x00000015u, 0x00000016u, 0x00000003u, 0x00040020u, 0x00000017u, 0x00000009u, 0x00000006u,
    0x00020014u, 0x0000001au, 0x00040017u, 0x0000001fu, 0x00000006u, 0x00000004u, 0x0009001eu, 0x00000020u,
    0x0000001fu, 0x0000001fu, 0x0000001fu, 0x00000006u, 0x00000006u, 0x00000006u, 0x00000006u, 0x0004002bu,
    0x00000015u, 0x00000023u, 0x00000000u, 0x00040020u, 0x00000024u, 0x00000009u, 0x00000011u, 0x00030027u,
    0x00000027u, 0x000014e5u, 0x0009001eu, 0x00000028u, 0x0000001fu, 0x0000001fu, 0x0000001fu, 0x00000006u,
    0x00000006u, 0x00000006u, 0x00000006u, 0x0003001du, 0x00000029u, 0x00000028u, 0x0003001eu, 0x0000002au,
    0x00000029u, 0x00040020u, 0x00000027u, 0x000014e5u, 0x0000002au, 0x00040020u, 0x0000002du, 0x000014e5u,
    0x00000028u, 0x0004002bu, 0x00000006u, 0x00000035u, 0x00000001u, 0x0004002bu, 0x00000006u, 0x00000038u,
    0x00000004u, 0x0004002bu, 0x00000006u, 0x0000003cu, 0x00000002u, 0x0004002bu, 0x00000015u, 0x00000043u,
    0x00000004u, 0x0008001eu, 0x00000050u, 0x0000001fu, 0x0000001fu, 0x0000001fu, 0x00000006u, 0x00000006u,
    0x00000011u, 0x0004002bu, 0x00000015u, 0x00000057u, 0x00000001u, 0x0004002bu, 0x00000015u, 0x0000005bu,
    0x00000002u, 0x0004002bu, 0x00000006u, 0x00000061u, 0x00ffffffu, 0x0004002bu, 0x00000006u, 0x00000069u,
    0x000000ffu, 0x0004002bu, 0x00000006u, 0x0000006du, 0x00000018u, 0x00030027u, 0x0000007cu, 0x000014e5u,
    0x0003001du, 0x0000007du, 0x00000011u, 0x0003001eu, 0x0000007eu, 0x0000007du, 0x00040020u, 0x0000007cu,
    0x000014e5u, 0x0000007eu, 0x00040020u, 0x00000082u, 0x000014e5u, 0x00000011u, 0x0005002cu, 0x00000011u,
    0x00000086u, 0x0000000cu, 0x0000000cu, 0x00030027u, 0x0000008bu, 0x000014e5u, 0x0008001eu, 0x0000008cu,
    0x0000001fu, 0x0000001fu, 0x0000001fu, 0x00000006u, 0x00000006u, 0x00000011u, 0x0003001du, 0x0000008du,
    0x0000008cu, 0x0003001eu, 0x0000008eu, 0x0000008du, 0x00040020u, 0x0000008bu, 0x000014e5u, 0x0000008eu,
    0x00040020u, 0x00000092u, 0x000014e5u, 0x0000008cu, 0x0004002bu, 0x00000006u, 0x00000095u, 0x00000040u,
    0x0006002cu, 0x00000009u, 0x00000096u, 0x00000095u, 0x00000035u, 0x00000035u, 0x00050036u, 0x00000002u,
    0x00000004u, 0x00000000u, 0x00000003u, 0x000200f8u, 0x00000005u, 0x000300f7u, 0x00000097u, 0x00000000u,
    0x000300fbu, 0x0000000cu, 0x00000098u, 0x000200f8u, 0x00000098u, 0x00050041u, 0x0000000du, 0x0000000eu,
    0x0000000bu, 0x0000000cu, 0x0004003du, 0x00000006u, 0x0000000fu, 0x0000000eu, 0x00050041u, 0x00000017u,
    0x00000018u, 0x00000014u, 0x00000016u, 0x0004003du, 0x00000006u, 0x00000019u, 0x00000018u, 0x000500aeu,
    0x0000001au, 0x0000001bu, 0x0000000fu, 0x00000019u, 0x000300f7u, 0x0000001du, 0x00000000u, 0x000400fau,
    0x0000001bu, 0x0000001cu, 0x0000001du, 0x000200f8u, 0x0000001cu, 0x000200f9u, 0x00000097u, 0x000200f8u,
    0x0000001du, 0x00050041u, 0x00000024u, 0x00000025u, 0x00000014u, 0x00000023u, 0x0004003du, 0x00000011u,
    0x00000026u, 0x00000025u, 0x0004007cu, 0x00000027u, 0x0000002bu, 0x00000026u, 0x00060041u, 0x0000002du,
    0x0000002eu, 0x0000002bu, 0x00000023u, 0x0000000fu, 0x0006003du, 0x00000028u, 0x0000002fu, 0x0000002eu,
    0x00000002u, 0x00000010u, 0x00040190u, 0x00000020u, 0x00000030u, 0x0000002fu, 0x00050051u, 0x0000001fu,
    0x000000a3u, 0x00000030u, 0x00000000u, 0x00050051u, 0x0000001fu, 0x000000a4u, 0x00000030u, 0x00000001u,
    0x00050051u, 0x0000001fu, 0x000000a5u, 0x00000030u, 0x00000002u, 0x00050051u, 0x00000006u, 0x000000a6u,
    0x00000030u, 0x00000003u, 0x00050051u, 0x00000006u, 0x000000a7u, 0x00000030u, 0x00000004u, 0x00050051u,
    0x00000006u, 0x000000a8u, 0x00000030u, 0x00000005u, 0x00050051u, 0x00000006u, 0x000000a9u, 0x00000030u,
    0x00000006u, 0x000500c7u, 0x00000006u, 0x00000036u, 0x000000a8u, 0x00000035u, 0x000500abu, 0x0000001au,
    0x00000037u, 0x00000036u, 0x0000000cu, 0x000600a9u, 0x00000006u, 0x00000039u, 0x00000037u, 0x00000038u,
    0x0000000cu, 0x000500c7u, 0x00000006u, 0x0000003du, 0x000000a8u, 0x0000003cu, 0x000500abu, 0x0000001au,
    0x0000003eu, 0x0000003du, 0x0000000cu, 0x000600a9u, 0x00000006u, 0x0000003fu, 0x0000003eu, 0x00000035u,
    0x0000000cu, 0x000500c5u, 0x00000006u, 0x00000040u, 0x00000039u, 0x0000003fu, 0x000500abu, 0x0000001au,
    0x00000046u, 0x000000a7u, 0x0000000cu, 0x000300f7u, 0x00000048u, 0x00000000u, 0x000400fau, 0x00000046u,
    0x00000047u, 0x00000048u, 0x000200f8u, 0x00000047u, 0x00050041u, 0x00000017u, 0x0000004cu, 0x00000014u,
    0x00000043u, 0x0004003du, 0x00000006u, 0x0000004du, 0x0000004cu, 0x000500b0u, 0x0000001au, 0x0000004eu,
    0x000000a9u, 0x0000004du, 0x000200f9u, 0x00000048u, 0x000200f8u, 0x00000048u, 0x000700f5u, 0x0000001au,
    0x0000004fu, 0x00000046u, 0x0000001du, 0x0000004eu, 0x00000047u, 0x000500c7u, 0x00000006u, 0x00000062u,
    0x000000a6u, 0x00000061u, 0x000300f7u, 0x00000066u, 0x00000000u, 0x000400fau, 0x0000004fu, 0x00000065u,
    0x0000006bu, 0x000200f8u, 0x00000065u, 0x000500c7u, 0x00000006u, 0x0000006au, 0x000000a7u, 0x00000069u,
    0x000200f9u, 0x00000066u, 0x000200f8u, 0x0000006bu, 0x000200f9u, 0x00000066u, 0x000200f8u, 0x00000066u,
    0x000700f5u, 0x00000006u, 0x000000b7u, 0x0000006au, 0x00000065u, 0x0000000cu, 0x0000006bu, 0x000500c4u,
    0x00000006u, 0x0000006eu, 0x000000b7u, 0x0000006du, 0x000500c5u, 0x00000006u, 0x0000006fu, 0x00000062u,
    0x0000006eu, 0x000500c7u, 0x00000006u, 0x00000072u, 0x00000040u, 0x00000069u, 0x000500c4u, 0x00000006u,
    0x00000073u, 0x00000072u, 0x0000006du, 0x000300f7u, 0x00000079u, 0x00000000u, 0x000400fau, 0x0000004fu,
    0x00000078u, 0x00000085u, 0x000200f8u, 0x00000078u, 0x00050041u, 0x00000024u, 0x0000007au, 0x00000014u,
    0x0000005bu, 0x0004003du, 0x00000011u, 0x0000007bu, 0x0000007au, 0x0004007cu, 0x0000007cu, 0x0000007fu,
    0x0000007bu, 0x00060041u, 0x00000082u, 0x00000083u, 0x0000007fu, 0x00000023u, 0x000000a9u, 0x0006003du,
    0x00000011u, 0x00000084u, 0x00000083u, 0x00000002u, 0x00000008u, 0x000200f9u, 0x00000079u, 0x000200f8u,
    0x00000085u, 0x000200f9u, 0x00000079u, 0x000200f8u, 0x00000079u, 0x000700f5u, 0x00000011u, 0x000000b8u,
    0x00000084u, 0x00000078u, 0x00000086u, 0x00000085u, 0x00050041u, 0x00000024u, 0x00000089u, 0x00000014u,
    0x00000057u, 0x0004003du, 0x00000011u, 0x0000008au, 0x00000089u, 0x0004007cu, 0x0000008bu, 0x0000008fu,
    0x0000008au, 0x00090050u, 0x00000050u, 0x000000b6u, 0x000000a3u, 0x000000a4u, 0x000000a5u, 0x0000006fu,
    0x00000073u, 0x000000b8u, 0x00060041u, 0x00000092u, 0x00000093u, 0x0000008fu, 0x00000023u, 0x0000000fu,
    0x00040190u, 0x0000008cu, 0x00000094u, 0x000000b6u, 0x0005003eu, 0x00000093u, 0x00000094u, 0x00000002u,
    0x00000010u, 0x000200f9u, 0x00000097u, 0x000200f8u, 0x00000097u, 0x000100fdu, 0x00010038u,
};

_SOKOL_PRIVATE bool _sgu_vk_accel_ensure_conv_pipeline(void) {
    if (_sgu_vk_accel_state.conv_pip) return true;
    VkDevice dev = _sgu_vk_accel_state.device;
    _SG_STRUCT(VkShaderModuleCreateInfo, sm_info);
    sm_info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    sm_info.codeSize = sizeof(_sgu_vk_tlas_conv_spv);
    sm_info.pCode = _sgu_vk_tlas_conv_spv;
    if (vkCreateShaderModule(dev, &sm_info, 0, &_sgu_vk_accel_state.conv_mod) != VK_SUCCESS) return false;
    _SG_STRUCT(VkPushConstantRange, pc_range);
    pc_range.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
    pc_range.offset = 0;
    pc_range.size = 32;
    _SG_STRUCT(VkPipelineLayoutCreateInfo, pl_info);
    pl_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pl_info.pushConstantRangeCount = 1;
    pl_info.pPushConstantRanges = &pc_range;
    if (vkCreatePipelineLayout(dev, &pl_info, 0, &_sgu_vk_accel_state.conv_layout) != VK_SUCCESS) {
        vkDestroyShaderModule(dev, _sgu_vk_accel_state.conv_mod, 0);
        _sgu_vk_accel_state.conv_mod = 0;
        return false;
    }
    _SG_STRUCT(VkComputePipelineCreateInfo, pip_info);
    pip_info.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
    pip_info.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    pip_info.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
    pip_info.stage.module = _sgu_vk_accel_state.conv_mod;
    pip_info.stage.pName = "main";
    pip_info.layout = _sgu_vk_accel_state.conv_layout;
    if (vkCreateComputePipelines(dev, 0, 1, &pip_info, 0, &_sgu_vk_accel_state.conv_pip) != VK_SUCCESS) {
        vkDestroyPipelineLayout(dev, _sgu_vk_accel_state.conv_layout, 0);
        vkDestroyShaderModule(dev, _sgu_vk_accel_state.conv_mod, 0);
        _sgu_vk_accel_state.conv_layout = 0;
        _sgu_vk_accel_state.conv_mod = 0;
        return false;
    }
    return true;
}

_SOKOL_PRIVATE bool _sgu_vk_accel_encode_build(VkCommandBuffer cmd, sg_accel a, uint32_t instance_count,
    VkDeviceAddress instance_addr, bool refit) {
    const uint32_t geo_count = a->is_tlas ? 1u : (uint32_t)a->geometry_count;
    VkAccelerationStructureGeometryKHR stack_geos[_SGU_VK_ACCEL_STACK_GEOS];
    VkAccelerationStructureBuildRangeInfoKHR stack_ranges[_SGU_VK_ACCEL_STACK_GEOS];
    VkAccelerationStructureGeometryKHR* geos = stack_geos;
    VkAccelerationStructureBuildRangeInfoKHR* ranges = stack_ranges;
    void* heap_mem = 0;
    if (geo_count > _SGU_VK_ACCEL_STACK_GEOS) {
        heap_mem = calloc(1, (sizeof(*geos) + sizeof(*ranges)) * (size_t)geo_count);
        if (!heap_mem) return false;
        geos = (VkAccelerationStructureGeometryKHR*)heap_mem;
        ranges = (VkAccelerationStructureBuildRangeInfoKHR*)(geos + geo_count);
    }
    _SG_STRUCT(VkAccelerationStructureBuildGeometryInfoKHR, info);
    if (!_sgu_vk_accel_fill(a, geos, &info, ranges, 0, instance_count, instance_addr)) {
        free(heap_mem);
        return false;
    }
    const VkDeviceSize scratch_size = refit ? a->native.update_scratch : a->native.build_scratch;
    const VkDeviceAddress scratch_addr = _sgu_vk_accel_scratch_alloc(scratch_size);
    if (!scratch_addr) {
        free(heap_mem);
        return false;
    }
    info.mode = refit ? VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR : VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
    info.srcAccelerationStructure = refit ? a->native.as : VK_NULL_HANDLE;
    info.dstAccelerationStructure = a->native.as;
    info.scratchData.deviceAddress = scratch_addr;
    const VkAccelerationStructureBuildRangeInfoKHR* range_ptr = ranges;

    /* Build inputs are read at the build stage with SHADER_READ. */
    _sgu_vk_accel_barrier(cmd,
        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT |
            VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
        VK_ACCESS_2_SHADER_WRITE_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT |
            VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR | VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR,
        VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
        VK_ACCESS_2_SHADER_READ_BIT |
            VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR | VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR);
    _sgu_vk_accel_state.cmd_build(cmd, 1, &info, &range_ptr);
    _sgu_vk_accel_barrier(cmd, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
        VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR,
        VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT |
            VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
        VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR | VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR);
    free(heap_mem);
    return true;
}

/* Records a build or refit into the frame's command buffer. Barriers on both
   sides order the build against earlier GPU writes (for example compute
   writes to vertex data) and against later ray queries. The first barrier
   covers compute, transfer and earlier build writes only: render pass writes
   to build inputs are not ordered. */
_SOKOL_PRIVATE bool _sgu_vk_accel_record(sg_accel a, const sg_accel_instance* inst, int count, bool refit) {
    _sgu_gfx_clean_since_signal = false;
    _sg_vk_acquire_frame_command_buffers();
    VkCommandBuffer cmd = _sg.vk.frame.cmd_buf;
    if (!cmd) return false;
    VkDeviceAddress instance_addr = 0;
    if (a->is_tlas) {
        _sgu_vk_mem_t* mem = &a->native.instances[_sg.vk.frame_slot];
        VkAccelerationStructureInstanceKHR* dst = (VkAccelerationStructureInstanceKHR*)mem->map;
        for (int i = 0; i < count; i++) {
            const sg_accel_instance* s = &inst[i];
            VkAccelerationStructureInstanceKHR* d = &dst[i];
            memset(d, 0, sizeof(*d));
            memcpy(d->transform.matrix, s->transform, sizeof(d->transform.matrix));
            d->instanceCustomIndex = s->id & 0xFFFFFFu;
            d->mask = s->mask;
            d->flags = ((s->flags & SG_ACCEL_INSTANCE_OPAQUE) ? VK_GEOMETRY_INSTANCE_FORCE_OPAQUE_BIT_KHR : 0) |
                       ((s->flags & SG_ACCEL_INSTANCE_NO_CULL) ? VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR : 0);
            d->accelerationStructureReference = (uint64_t)a->blas_list[s->blas_index]->native.addr;
        }
        instance_addr = mem->addr;
    }
    return _sgu_vk_accel_encode_build(cmd, a, (uint32_t)count, instance_addr, refit);
}

_SOKOL_PRIVATE bool _sgu_vk_accel_record_from_buffer(sg_accel a, _sg_buffer_t* src_buf, int offset, int count, bool refit) {
    _sgu_gfx_clean_since_signal = false;
    if (!_sgu_vk_accel_ensure_conv_pipeline()) return false;
    _sg_vk_acquire_frame_command_buffers();
    VkCommandBuffer cmd = _sg.vk.frame.cmd_buf;
    if (!cmd) return false;
    /* Refresh BLAS device addresses in case a BLAS was recreated. */
    uint64_t* blas_addrs = (uint64_t*)a->native.blas_addrs.map;
    for (int i = 0; i < a->blas_count; i++) {
        blas_addrs[i] = (uint64_t)a->blas_list[i]->native.addr;
    }
    _sgu_vk_mem_t* dst_mem = &a->native.instances[_sg.vk.frame_slot];
    const uint64_t src_addr = (uint64_t)src_buf->vk.dev_addr + (uint64_t)offset;
    const uint64_t dst_addr = (uint64_t)dst_mem->addr;
    const uint64_t addr_table = (uint64_t)a->native.blas_addrs.addr;
    const uint32_t push[8] = {
        (uint32_t)(src_addr & 0xFFFFFFFFu), (uint32_t)(src_addr >> 32),
        (uint32_t)(dst_addr & 0xFFFFFFFFu), (uint32_t)(dst_addr >> 32),
        (uint32_t)(addr_table & 0xFFFFFFFFu), (uint32_t)(addr_table >> 32),
        (uint32_t)count, (uint32_t)a->blas_count
    };
    _sgu_vk_accel_barrier(cmd,
        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT,
        VK_ACCESS_2_SHADER_WRITE_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT,
        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
        VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_SHADER_WRITE_BIT);
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, _sgu_vk_accel_state.conv_pip);
    vkCmdPushConstants(cmd, _sgu_vk_accel_state.conv_layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(push), push);
    vkCmdDispatch(cmd, ((uint32_t)count + 63u) / 64u, 1u, 1u);
    return _sgu_vk_accel_encode_build(cmd, a, (uint32_t)count, dst_mem->addr, refit);
}

/* Checks the Vulkan binding numbers of a layout against the shader desc. fn
   names the public function in log messages. */
_SOKOL_PRIVATE bool _sgu_vk_accel_validate(const char* fn, const sg_shader_desc* desc, const sg_accel_layout_desc* layout) {
    const int floor_n = SG_MAX_VIEW_BINDSLOTS + SG_MAX_SAMPLER_BINDSLOTS;
    for (int i = 0; i < layout->num_slots; i++) {
        const int n = layout->slots[i].vk_binding_n;
        if (n < 0) {
            _sgu_accel_log("%s: slot %d has no Vulkan binding (vk_binding_n %d)", fn, layout->slots[i].slot, n);
            return false;
        }
        if (n < floor_n) {
            _sgu_accel_log("%s: slot %d vk_binding_n %d is below %d (SG_MAX_VIEW_BINDSLOTS + "
                "SG_MAX_SAMPLER_BINDSLOTS of this runtime). The shader compiler and the runtime use different "
                "sokol_gfx.h versions", fn, layout->slots[i].slot, n, floor_n);
            return false;
        }
        for (int j = 0; j < i; j++) {
            if (layout->slots[j].vk_binding_n == n) {
                _sgu_accel_log("%s: slots %d and %d share vk_binding_n %d", fn,
                    layout->slots[j].slot, layout->slots[i].slot, n);
                return false;
            }
        }
        for (int j = 0; j < SG_MAX_VIEW_BINDSLOTS; j++) {
            const sg_shader_view* v = &desc->views[j];
            const bool hit =
                (v->texture.stage != SG_SHADERSTAGE_NONE && v->texture.spirv_set1_binding_n == n) ||
                (v->storage_buffer.stage != SG_SHADERSTAGE_NONE && v->storage_buffer.spirv_set1_binding_n == n) ||
                (v->storage_image.stage != SG_SHADERSTAGE_NONE && v->storage_image.spirv_set1_binding_n == n);
            if (hit) {
                _sgu_accel_log("%s: slot %d vk_binding_n %d collides with view %d", fn,
                    layout->slots[i].slot, n, j);
                return false;
            }
        }
        for (int j = 0; j < SG_MAX_SAMPLER_BINDSLOTS; j++) {
            if (desc->samplers[j].stage != SG_SHADERSTAGE_NONE && desc->samplers[j].spirv_set1_binding_n == n) {
                _sgu_accel_log("%s: slot %d vk_binding_n %d collides with sampler %d", fn,
                    layout->slots[i].slot, n, j);
                return false;
            }
        }
    }
    return true;
}

/* Most bindings that sokol_gfx does not know and that _sgu_vk_patch_set1 adds
   to one shader: acceleration structures or fragment storage images. */
#define _SGU_VK_MAX_EXTRA_BINDINGS (8)

/* Rebuilds the set 1 layout and pipeline layout of a new shader with extra
   bindings that sokol_gfx does not know (acceleration structures for
   sg_make_shader_accel, fragment storage images for
   sg_make_shader_fragment_storage). The caller checked that they meet no view
   or sampler binding. The offsets of the existing bindings are read again from
   the new layout. No pipeline uses the layouts yet, so the old ones can be
   destroyed at once. Returns false and keeps the shader unchanged on failure. */
_SOKOL_PRIVATE bool _sgu_vk_patch_set1(sg_shader id, const VkDescriptorSetLayoutBinding* extra, int extra_count) {
    _sg_shader_t* shd = _sg_lookup_shader(id.id);
    if (!shd || shd->slot.state != SG_RESOURCESTATE_VALID) return false;
    if (extra_count < 0 || extra_count > _SGU_VK_MAX_EXTRA_BINDINGS) return false;
    VkDevice dev = _sg.vk.dev;
    VkDescriptorSetLayoutBinding entries[SG_MAX_VIEW_BINDSLOTS + SG_MAX_SAMPLER_BINDSLOTS + _SGU_VK_MAX_EXTRA_BINDINGS];
    memset(entries, 0, sizeof(entries));
    uint32_t n = 0;
    for (int i = 0; i < SG_MAX_VIEW_BINDSLOTS; i++) {
        if (shd->cmn.views[i].stage == SG_SHADERSTAGE_NONE) continue;
        VkDescriptorSetLayoutBinding* e = &entries[n++];
        e->binding = shd->vk.view_set1_bnd_n[i];
        e->descriptorCount = 1;
        e->stageFlags = _sg_vk_shader_stage(shd->cmn.views[i].stage);
        e->descriptorType = shd->cmn.views[i].view_type == SG_VIEWTYPE_TEXTURE ? VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE
            : (shd->cmn.views[i].view_type == SG_VIEWTYPE_STORAGEBUFFER ? VK_DESCRIPTOR_TYPE_STORAGE_BUFFER
            : VK_DESCRIPTOR_TYPE_STORAGE_IMAGE);
    }
    for (int i = 0; i < SG_MAX_SAMPLER_BINDSLOTS; i++) {
        if (shd->cmn.samplers[i].stage == SG_SHADERSTAGE_NONE) continue;
        VkDescriptorSetLayoutBinding* e = &entries[n++];
        e->binding = shd->vk.smp_set1_bnd_n[i];
        e->descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER;
        e->descriptorCount = 1;
        e->stageFlags = _sg_vk_shader_stage(shd->cmn.samplers[i].stage);
    }
    for (int i = 0; i < extra_count; i++) entries[n++] = extra[i];
    _SG_STRUCT(VkDescriptorSetLayoutCreateInfo, dsl_info);
    dsl_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    dsl_info.flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_DESCRIPTOR_BUFFER_BIT_EXT;
    dsl_info.bindingCount = n;
    dsl_info.pBindings = entries;
    VkDescriptorSetLayout dsl = 0;
    if (vkCreateDescriptorSetLayout(dev, &dsl_info, 0, &dsl) != VK_SUCCESS) {
        _SG_ERROR(VULKAN_CREATE_DESCRIPTOR_SET_LAYOUT_FAILED);
        return false;
    }
    VkDescriptorSetLayout set_layouts[2] = { shd->vk.ub_dsl, dsl };
    _SG_STRUCT(VkPipelineLayoutCreateInfo, pl_info);
    pl_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pl_info.setLayoutCount = 2;
    pl_info.pSetLayouts = set_layouts;
    VkPipelineLayout pipeline_layout = 0;
    if (vkCreatePipelineLayout(dev, &pl_info, 0, &pipeline_layout) != VK_SUCCESS) {
        _SG_ERROR(VULKAN_CREATE_PIPELINE_LAYOUT_FAILED);
        vkDestroyDescriptorSetLayout(dev, dsl, 0);
        return false;
    }
    vkDestroyPipelineLayout(dev, shd->vk.pip_layout, 0);
    vkDestroyDescriptorSetLayout(dev, shd->vk.view_smp_dsl, 0);
    shd->vk.pip_layout = pipeline_layout;
    shd->vk.view_smp_dsl = dsl;
    _sg.vk.ext.get_descriptor_set_layout_size(dev, dsl, &shd->vk.view_smp_dset_size);
    for (int i = 0; i < SG_MAX_VIEW_BINDSLOTS; i++) {
        if (shd->cmn.views[i].stage == SG_SHADERSTAGE_NONE) continue;
        VkDeviceSize offset = 0;
        _sg.vk.ext.get_descriptor_set_layout_binding_offset(dev, dsl, shd->vk.view_set1_bnd_n[i], &offset);
        shd->vk.view_dset_offsets[i] = (uint16_t)offset;
    }
    for (int i = 0; i < SG_MAX_SAMPLER_BINDSLOTS; i++) {
        if (shd->cmn.samplers[i].stage == SG_SHADERSTAGE_NONE) continue;
        VkDeviceSize offset = 0;
        _sg.vk.ext.get_descriptor_set_layout_binding_offset(dev, dsl, shd->vk.smp_set1_bnd_n[i], &offset);
        shd->vk.smp_dset_offsets[i] = (uint16_t)offset;
    }
    return true;
}

/* Adds the acceleration structure bindings of a compute shader. */
_SOKOL_PRIVATE bool _sgu_vk_accel_patch_shader(sg_shader id, const sg_accel_layout_desc* layout) {
    const _sg_shader_t* shd = _sg_lookup_shader(id.id);
    if (!shd || !shd->vk.compute_func.module) return false;
    VkDescriptorSetLayoutBinding extra[SG_ACCEL_MAX_SLOTS];
    memset(extra, 0, sizeof(extra));
    for (int i = 0; i < layout->num_slots; i++) {
        extra[i].binding = (uint32_t)layout->slots[i].vk_binding_n;
        extra[i].descriptorType = VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR;
        extra[i].descriptorCount = 1;
        extra[i].stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
    }
    return _sgu_vk_patch_set1(id, extra, layout->num_slots);
}

/* True when the shader has no view or sampler, so sokol_gfx records no chunk
   for it that sg_accel_bind or sg_fragment_storage_bind could reuse. */
_SOKOL_PRIVATE bool _sgu_vk_accel_shader_has_no_views(const _sg_shader_t* shd) {
    for (int i = 0; i < SG_MAX_VIEW_BINDSLOTS; i++) {
        if (shd->cmn.views[i].stage != SG_SHADERSTAGE_NONE) return false;
    }
    for (int i = 0; i < SG_MAX_SAMPLER_BINDSLOTS; i++) {
        if (shd->cmn.samplers[i].stage != SG_SHADERSTAGE_NONE) return false;
    }
    return true;
}

/* Writes the TLAS descriptor into a chunk of sokol's descriptor buffer. A
   shader without views gets a chunk of its own, bound here. Otherwise the
   chunk is the one the last sg_apply_bindings recorded: sokol_gfx does not
   store its offset, so it is taken as the last allocation, one rounded size
   before the buffer's current offset. A fresh chunk would need a copy of the
   old one, and finding the old one is the same guess. */
_SOKOL_PRIVATE bool _sgu_vk_accel_bind(const sg_accel a, int slot) {
    const _sg_pipeline_t* pip = _sg_pipeline_ref_ptr(&_sg.cur_pip);
    if (!pip || _sgu_skip_draw()) return false;
    const _sg_shader_t* shd = _sg_shader_ref_ptr(&pip->cmn.shader);
    if (!shd || !shd->vk.view_smp_dset_size || !_sg.vk.bind.cur_mem_ptr || _sg.vk.bind.overflown) return false;
    const sg_accel_slot_layout* slot_layout = _sgu_accel_find_slot(shd->slot.id, slot);
    if (!slot_layout || slot_layout->vk_binding_n < 0) return false;
    const bool own_chunk = _sgu_vk_accel_shader_has_no_views(shd);
    VkDeviceSize chunk_offset = 0;
    if (own_chunk) {
        chunk_offset = _sg_vk_shared_buffer_alloc(&_sg.vk.bind, (uint32_t)shd->vk.view_smp_dset_size);
        if (_sg.vk.bind.overflown) {
            _SG_ERROR(VULKAN_DESCRIPTOR_BUFFER_OVERFLOW);
            return false;
        }
    } else {
        const uint32_t chunk_size = _sg_roundup_pow2_u32((uint32_t)shd->vk.view_smp_dset_size, _sg.vk.bind.align);
        if (_sg.vk.bind.offset < chunk_size) return false;
        chunk_offset = _sg.vk.bind.offset - chunk_size;
    }
    uint8_t* chunk = _sg_vk_shared_buffer_ptr(&_sg.vk.bind, chunk_offset);
    VkDeviceSize binding_offset = 0;
    _sg.vk.ext.get_descriptor_set_layout_binding_offset(_sg.vk.dev, shd->vk.view_smp_dsl,
        (uint32_t)slot_layout->vk_binding_n, &binding_offset);
    _SG_STRUCT(VkDescriptorGetInfoEXT, get_info);
    get_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_GET_INFO_EXT;
    get_info.type = VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR;
    get_info.data.accelerationStructure = a->native.addr;
    /* Sokol_gfx writes descriptors into a local copy first: a direct write into
       the mapped buffer is very slow on some drivers. */
    uint8_t data[_SG_VK_MAX_DESCRIPTOR_DATA_SIZE];
    const size_t size = _sg.vk.descriptor_buffer_props.accelerationStructureDescriptorSize;
    if (size > sizeof(data)) return false;
    _sg.vk.ext.get_descriptor(_sg.vk.dev, &get_info, size, data);
    memcpy(chunk + binding_offset, data, size);
    if (own_chunk) {
        const uint32_t dbuf_index = 0;
        _sg.vk.ext.cmd_set_descriptor_buffer_offsets(_sg.vk.frame.cmd_buf, VK_PIPELINE_BIND_POINT_COMPUTE,
            shd->vk.pip_layout, _SG_VK_VIEW_SMP_DESCRIPTORSET_INDEX, 1, &dbuf_index, &chunk_offset);
    }
    return true;
}

_SOKOL_PRIVATE void _sgu_vk_accel_shutdown(void) {
    for (int i = 0; i < SG_NUM_INFLIGHT_FRAMES; i++) _sgu_vk_accel_free(&_sgu_vk_accel_scratch.mem[i]);
    if (_sgu_vk_accel_state.device) {
        if (sg_isvalid()) {
            if (_sgu_vk_accel_state.conv_pip) _sg_vk_delete_queue_add(_sg_vk_pipeline_destructor, (void*)_sgu_vk_accel_state.conv_pip);
            if (_sgu_vk_accel_state.conv_layout) _sg_vk_delete_queue_add(_sg_vk_pipelinelayout_destructor, (void*)_sgu_vk_accel_state.conv_layout);
            if (_sgu_vk_accel_state.conv_mod) _sg_vk_delete_queue_add(_sg_vk_shader_module_destructor, (void*)_sgu_vk_accel_state.conv_mod);
        } else {
            if (_sgu_vk_accel_state.conv_pip) vkDestroyPipeline(_sgu_vk_accel_state.device, _sgu_vk_accel_state.conv_pip, 0);
            if (_sgu_vk_accel_state.conv_layout) vkDestroyPipelineLayout(_sgu_vk_accel_state.device, _sgu_vk_accel_state.conv_layout, 0);
            if (_sgu_vk_accel_state.conv_mod) vkDestroyShaderModule(_sgu_vk_accel_state.device, _sgu_vk_accel_state.conv_mod, 0);
        }
    }
    memset(&_sgu_vk_accel_scratch, 0, sizeof(_sgu_vk_accel_scratch));
    memset(&_sgu_vk_accel_state, 0, sizeof(_sgu_vk_accel_state));
}

#endif /* SOKOL_VULKAN */

/*--- Acceleration Structures: Metal -----------------------------------------*/
#if defined(SOKOL_METAL)

#if !defined(__OBJC__)
#error "Metal implementation requires Objective-C"
#endif

#if __has_feature(objc_arc)
#define _SGU_MTL_RETAIN(obj) ((__bridge_retained void*)(obj))
#define _SGU_MTL_OBJ(type, ptr) ((__bridge type)(ptr))
#define _SGU_MTL_RELEASE(ptr) CFRelease((CFTypeRef)(ptr))
#define _SGU_MTL_DROP(obj) ((void)0)
#else
#define _SGU_MTL_RETAIN(obj) ((void*)[(obj) retain])
#define _SGU_MTL_OBJ(type, ptr) ((type)(ptr))
#define _SGU_MTL_RELEASE(ptr) [(id)(ptr) release]
/* Drops the +1 reference of a new* method result once it is retained. */
#define _SGU_MTL_DROP(obj) [(obj) release]
#endif

/* Metal has 31 buffer indices per stage: 0..30. */
#define _SGU_MTL_MAX_BUFFER_N (30)

/* Checks the buffer indices of a layout against the uniform blocks and storage
   buffers of the shader desc. Every stage counts, which is stricter than
   needed for a compute shader but never wrong. */
_SOKOL_PRIVATE bool _sgu_mtl_accel_validate(const sg_shader_desc* desc, const sg_accel_layout_desc* layout) {
    for (int i = 0; i < layout->num_slots; i++) {
        const int n = layout->slots[i].msl_buffer_n;
        /* sokol_gfx binds the frame's uniform buffer at indices
           0..SG_MAX_UNIFORMBLOCK_BINDSLOTS-1 once per pass, and sg_apply_uniforms
           then only moves the offset (_sg_mtl_bind_uniform_buffers,
           _sg_mtl_apply_uniforms). A TLAS at one of those indices would replace
           the uniform buffer for every later shader of the pass. */
        if (n < SG_MAX_UNIFORMBLOCK_BINDSLOTS || n > _SGU_MTL_MAX_BUFFER_N) {
            _sgu_accel_log("sg_make_shader_accel: slot %d msl_buffer_n %d is not in %d..%d",
                layout->slots[i].slot, n, SG_MAX_UNIFORMBLOCK_BINDSLOTS, _SGU_MTL_MAX_BUFFER_N);
            return false;
        }
        for (int j = 0; j < i; j++) {
            if (layout->slots[j].msl_buffer_n == n) {
                _sgu_accel_log("sg_make_shader_accel: slots %d and %d share msl_buffer_n %d",
                    layout->slots[j].slot, layout->slots[i].slot, n);
                return false;
            }
        }
        for (int j = 0; j < SG_MAX_UNIFORMBLOCK_BINDSLOTS; j++) {
            const sg_shader_uniform_block* ub = &desc->uniform_blocks[j];
            if (ub->stage != SG_SHADERSTAGE_NONE && ub->msl_buffer_n == n) {
                _sgu_accel_log("sg_make_shader_accel: slot %d msl_buffer_n %d collides with uniform block %d",
                    layout->slots[i].slot, n, j);
                return false;
            }
        }
        for (int j = 0; j < SG_MAX_VIEW_BINDSLOTS; j++) {
            const sg_shader_storage_buffer_view* sbuf = &desc->views[j].storage_buffer;
            if (sbuf->stage != SG_SHADERSTAGE_NONE && sbuf->msl_buffer_n == n) {
                _sgu_accel_log("sg_make_shader_accel: slot %d msl_buffer_n %d collides with storage buffer view %d",
                    layout->slots[i].slot, n, j);
                return false;
            }
        }
    }
    return true;
}

/* Offset alignment of builds inside the shared scratch buffer. */
#define _SGU_MTL_ACCEL_SCRATCH_ALIGN (256)

/* Sokol's command buffer does not retain resources by default. A destroyed
   object waits here until every frame that could use it has completed. */
typedef struct {
    void* obj;
    uint32_t frame;
} _sgu_mtl_accel_garbage_t;

static struct {
    _sgu_mtl_accel_garbage_t* items;
    int count;
    int capacity;
} _sgu_mtl_accel_garbage;

_SOKOL_PRIVATE void _sgu_mtl_accel_collect(bool all) {
    /* Callers may run before _sg_mtl_acquire_cmd_buffer() waits on _sg.mtl.sem
       for the current frame. Keep objects one extra frame so frame item.frame
       has always finished on the GPU before release. */
    int keep = 0;
    for (int i = 0; i < _sgu_mtl_accel_garbage.count; i++) {
        _sgu_mtl_accel_garbage_t item = _sgu_mtl_accel_garbage.items[i];
        if (all || (uint32_t)(_sg.frame_index - item.frame) > (uint32_t)(SG_NUM_INFLIGHT_FRAMES + 1)) {
            _SGU_MTL_RELEASE(item.obj);
        } else {
            _sgu_mtl_accel_garbage.items[keep++] = item;
        }
    }
    _sgu_mtl_accel_garbage.count = keep;
}

_SOKOL_PRIVATE void _sgu_mtl_accel_defer(void* obj) {
    if (!obj) return;
    if (_sgu_mtl_accel_garbage.count == _sgu_mtl_accel_garbage.capacity) {
        const int capacity = _sgu_mtl_accel_garbage.capacity ? _sgu_mtl_accel_garbage.capacity * 2 : 32;
        _sgu_mtl_accel_garbage_t* items = (_sgu_mtl_accel_garbage_t*)realloc(
            _sgu_mtl_accel_garbage.items, sizeof(_sgu_mtl_accel_garbage_t) * (size_t)capacity);
        if (!items) {
            /* Out of memory: leak the object, never free it while in flight. */
            return;
        }
        _sgu_mtl_accel_garbage.items = items;
        _sgu_mtl_accel_garbage.capacity = capacity;
    }
    _sgu_mtl_accel_garbage_t* item = &_sgu_mtl_accel_garbage.items[_sgu_mtl_accel_garbage.count++];
    item->obj = obj;
    item->frame = _sg.frame_index;
}

/* One private scratch buffer per frame ring slot. It only grows. Builds of one
   frame take consecutive aligned ranges; Metal's hazard tracking orders the
   encoders that share it. A replaced buffer waits in the garbage list, because
   command buffers already recorded this frame still use it. */
static struct {
    void* buf[SG_NUM_INFLIGHT_FRAMES];  /* retained id<MTLBuffer> */
    uint64_t capacity[SG_NUM_INFLIGHT_FRAMES];
    uint64_t used[SG_NUM_INFLIGHT_FRAMES];
    uint32_t frame[SG_NUM_INFLIGHT_FRAMES];
} _sgu_mtl_accel_scratch;

/* Returns the scratch buffer and sets the offset for size bytes, or nil. */
_SOKOL_PRIVATE id<MTLBuffer> _sgu_mtl_accel_scratch_alloc(uint64_t size, NSUInteger* offset) {
    const uint32_t slot = _sg.mtl.cur_frame_rotate_index;
    if (size < 16) size = 16;
    if (_sgu_mtl_accel_scratch.frame[slot] != _sg.frame_index) {
        _sgu_mtl_accel_scratch.frame[slot] = _sg.frame_index;
        _sgu_mtl_accel_scratch.used[slot] = 0;
    }
    uint64_t used = (_sgu_mtl_accel_scratch.used[slot] + _SGU_MTL_ACCEL_SCRATCH_ALIGN - 1) &
        ~(uint64_t)(_SGU_MTL_ACCEL_SCRATCH_ALIGN - 1);
    if (!_sgu_mtl_accel_scratch.buf[slot] || used + size > _sgu_mtl_accel_scratch.capacity[slot]) {
        uint64_t capacity = _sgu_mtl_accel_scratch.capacity[slot] * 2;
        if (capacity < size) capacity = size;
        id<MTLBuffer> buffer = [_sg.mtl.device newBufferWithLength:(NSUInteger)capacity options:MTLResourceStorageModePrivate];
        if (nil == buffer) return nil;
        _sgu_mtl_accel_defer(_sgu_mtl_accel_scratch.buf[slot]);
        _sgu_mtl_accel_scratch.buf[slot] = _SGU_MTL_RETAIN(buffer);
        _SGU_MTL_DROP(buffer);
        _sgu_mtl_accel_scratch.capacity[slot] = capacity;
        used = 0;
    }
    _sgu_mtl_accel_scratch.used[slot] = used + size;
    *offset = (NSUInteger)used;
    return _SGU_MTL_OBJ(id<MTLBuffer>, _sgu_mtl_accel_scratch.buf[slot]);
}

_SOKOL_PRIVATE bool _sgu_mtl_accel_supported(void) {
    if (!_sg.mtl.device) return false;
    if (@available(macOS 12.0, iOS 15.0, *)) {
        return [_sg.mtl.device supportsRaytracing];
    }
    return false;
}

/* Same frame command buffer setup as sokol_gfx's first pass of a frame, so
   builds can run before any pass. sokol_gfx then reuses this buffer. */
_SOKOL_PRIVATE bool _sgu_mtl_accel_acquire_cmd_buffer(void) {
    if (!_sg.mtl.cmd_queue) return false;
    if (nil == _sg.mtl.cmd_buffer) {
        dispatch_semaphore_wait(_sg.mtl.sem, DISPATCH_TIME_FOREVER);
        /* Encoder execution status makes a failed buffer's error list each
           encoder's label and whether it faulted, so a GPU timeout names its pass. */
        MTLCommandBufferDescriptor* cmd_desc = [MTLCommandBufferDescriptor new];
        cmd_desc.retainedReferences = _sg.desc.metal.use_command_buffer_with_retained_references;
        cmd_desc.errorOptions = MTLCommandBufferErrorOptionEncoderExecutionStatus;
        _sg.mtl.cmd_buffer = [_sg.mtl.cmd_queue commandBufferWithDescriptor:cmd_desc];
        [_sg.mtl.cmd_buffer enqueue];
        [_sg.mtl.cmd_buffer addCompletedHandler:^(id<MTLCommandBuffer> cmd_buf) {
            /* This block runs on another thread. */
            _SOKOL_UNUSED(cmd_buf);
            dispatch_semaphore_signal(_sg.mtl.sem);
        }];
    }
    return true;
}

_SOKOL_PRIVATE MTLPrimitiveAccelerationStructureDescriptor* _sgu_mtl_accel_blas_descriptor(const sg_accel a) API_AVAILABLE(macos(12.0), ios(15.0)) {
    NSMutableArray* geos = [NSMutableArray arrayWithCapacity:(NSUInteger)a->geometry_count];
    for (int i = 0; i < a->geometry_count; i++) {
        _sg_buffer_t* vb = 0;
        _sg_buffer_t* ib = 0;
        const sg_blas_geometry* g = &a->geometries[i];
        if (!_sgu_accel_geo_buffers(g, &vb, &ib)) return nil;
        MTLAccelerationStructureTriangleGeometryDescriptor* geo = [MTLAccelerationStructureTriangleGeometryDescriptor descriptor];
        geo.vertexBuffer = _sg_mtl_id(vb->mtl.buf[vb->cmn.active_slot]);
        geo.vertexBufferOffset = (NSUInteger)g->vertex_offset;
        geo.vertexStride = (NSUInteger)g->vertex_stride;
        geo.triangleCount = (NSUInteger)_sgu_accel_geo_triangle_count(g);
        geo.opaque = g->opaque ? YES : NO;
        if (ib) {
            geo.indexBuffer = _sg_mtl_id(ib->mtl.buf[ib->cmn.active_slot]);
            geo.indexBufferOffset = (NSUInteger)g->index_offset;
            geo.indexType = (g->index_format == SG_ACCEL_INDEXFORMAT_UINT16) ? MTLIndexTypeUInt16 : MTLIndexTypeUInt32;
        }
        [geos addObject:geo];
    }
    MTLPrimitiveAccelerationStructureDescriptor* desc = [MTLPrimitiveAccelerationStructureDescriptor descriptor];
    desc.geometryDescriptors = geos;
    desc.usage = a->allow_update ? MTLAccelerationStructureUsageRefit : MTLAccelerationStructureUsageNone;
    return desc;
}

_SOKOL_PRIVATE MTLInstanceAccelerationStructureDescriptor* _sgu_mtl_accel_tlas_descriptor(const sg_accel a, uint32_t ring, int count) API_AVAILABLE(macos(12.0), ios(15.0)) {
    MTLInstanceAccelerationStructureDescriptor* desc = [MTLInstanceAccelerationStructureDescriptor descriptor];
    desc.instanceCount = (NSUInteger)count;
    desc.instanceDescriptorBuffer = _SGU_MTL_OBJ(id<MTLBuffer>, a->native.instances[ring]);
    desc.instanceDescriptorBufferOffset = 0;
    desc.instanceDescriptorStride = sizeof(MTLAccelerationStructureUserIDInstanceDescriptor);
    desc.instanceDescriptorType = MTLAccelerationStructureInstanceDescriptorTypeUserID;
    desc.instancedAccelerationStructures = _SGU_MTL_OBJ(NSArray*, a->native.blas_array);
    desc.usage = a->allow_update ? MTLAccelerationStructureUsageRefit : MTLAccelerationStructureUsageNone;
    return desc;
}

_SOKOL_PRIVATE bool _sgu_mtl_accel_make(sg_accel a, const char* label) {
    if (@available(macOS 12.0, iOS 15.0, *)) @autoreleasepool {
        _sgu_mtl_accel_collect(false);
        id<MTLDevice> dev = _sg.mtl.device;
        MTLAccelerationStructureDescriptor* desc = nil;
        if (a->is_tlas) {
            NSMutableArray* array = [NSMutableArray arrayWithCapacity:(NSUInteger)a->blas_count];
            for (int i = 0; i < a->blas_count; i++) {
                [array addObject:_SGU_MTL_OBJ(id, a->blas_list[i]->native.as)];
            }
            a->native.blas_array = _SGU_MTL_RETAIN(array);
            const NSUInteger bytes = (NSUInteger)a->max_instances * sizeof(MTLAccelerationStructureUserIDInstanceDescriptor);
            for (int i = 0; i < SG_NUM_INFLIGHT_FRAMES; i++) {
                id<MTLBuffer> buffer = [dev newBufferWithLength:bytes options:MTLResourceStorageModeShared];
                if (nil == buffer) return false;
                a->native.instances[i] = _SGU_MTL_RETAIN(buffer);
                _SGU_MTL_DROP(buffer);
            }
            desc = _sgu_mtl_accel_tlas_descriptor(a, 0, a->max_instances);
        } else {
            desc = _sgu_mtl_accel_blas_descriptor(a);
        }
        if (nil == desc) return false;
        const MTLAccelerationStructureSizes sizes = [dev accelerationStructureSizesWithDescriptor:desc];
        id<MTLAccelerationStructure> as = [dev newAccelerationStructureWithSize:sizes.accelerationStructureSize];
        if (nil == as) return false;
        #if defined(SOKOL_DEBUG)
        if (label) as.label = [NSString stringWithUTF8String:label];
        #else
        (void)label;
        #endif
        a->native.as = _SGU_MTL_RETAIN(as);
        _SGU_MTL_DROP(as);
        a->native.build_scratch = (uint64_t)sizes.buildScratchBufferSize;
        a->native.refit_scratch = (uint64_t)sizes.refitScratchBufferSize;
        return true;
    }
    (void)label;
    return false;
}

_SOKOL_PRIVATE void _sgu_mtl_accel_destroy(sg_accel a) {
    _sgu_mtl_accel_collect(false);
    _sgu_mtl_accel_defer(a->native.as);
    _sgu_mtl_accel_defer(a->native.blas_array);
    for (int i = 0; i < SG_NUM_INFLIGHT_FRAMES; i++) _sgu_mtl_accel_defer(a->native.instances[i]);
    memset(&a->native, 0, sizeof(a->native));
}

/* One-shot report of the first TLAS build and the binds that follow it. It
   settles from one run whether the GPU built the structures and whether the
   compute encoder gets the same TLAS. After the first full TLAS build, the
   same encoder writes the compacted sizes of the TLAS and of its first
   _SGU_MTL_ACCEL_REPORT_BLAS BLASes into a shared buffer. A compacted size is
   0 for a structure that was never built. The command buffer's completed
   handler, which runs on a Metal thread, only copies the sizes and the status;
   the next sg_accel_bind logs them on the sokol thread. */
#define _SGU_MTL_ACCEL_REPORT_BLAS (8)
static struct {
    bool build_logged;          /* the first TLAS build was logged and armed */
    bool bind_logged;           /* the first bind after that build was logged */
    bool result_logged;         /* the GPU result was logged */
    void* tlas;                 /* id<MTLAccelerationStructure> of the reported build, not retained */
    void* sizes;                /* retained id<MTLBuffer>, uint32_t per structure */
    int blas_reported;
    volatile int done;          /* set by the completed handler */
    volatile int status;        /* MTLCommandBufferStatus */
    volatile long error_code;   /* NSError code, 0 for none */
    uint32_t compacted[1 + _SGU_MTL_ACCEL_REPORT_BLAS];
} _sgu_mtl_accel_report;

/* Logs the CPU side of the first TLAS build and arms the GPU readback on its
   encoder. Called after the build is encoded and before endEncoding. */
_SOKOL_PRIVATE void _sgu_mtl_accel_report_build(sg_accel a, int count, uint32_t ring,
    id<MTLAccelerationStructureCommandEncoder> encoder) API_AVAILABLE(macos(12.0), ios(15.0)) {
    _sgu_mtl_accel_report.build_logged = true;
    id<MTLAccelerationStructure> tlas = _SGU_MTL_OBJ(id<MTLAccelerationStructure>, a->native.as);
    id<MTLBuffer> instances = _SGU_MTL_OBJ(id<MTLBuffer>, a->native.instances[ring]);
    _sgu_accel_log_level(3, "accel report: TLAS %p size %llu, %d of %d instances, %d BLASes, ring %u, frame %u, "
        "instance stride %d, instance buffer %llu bytes", (void*)tlas, (unsigned long long)tlas.size, count,
        a->max_instances, a->blas_count, ring, _sg.frame_index,
        (int)sizeof(MTLAccelerationStructureUserIDInstanceDescriptor), (unsigned long long)instances.length);
    const MTLAccelerationStructureUserIDInstanceDescriptor* d =
        (const MTLAccelerationStructureUserIDInstanceDescriptor*)[instances contents];
    for (int i = 0; i < count && i < 2; i++) {
        const MTLPackedFloat4x3* m = &d[i].transformationMatrix;
        _sgu_accel_log_level(3, "accel report: instance %d blas %u user %u mask 0x%x options 0x%x ift %u "
            "c0 (%g %g %g) c1 (%g %g %g) c2 (%g %g %g) c3 (%g %g %g)", i, d[i].accelerationStructureIndex,
            d[i].userID, d[i].mask, (unsigned)d[i].options, d[i].intersectionFunctionTableOffset,
            m->columns[0].x, m->columns[0].y, m->columns[0].z, m->columns[1].x, m->columns[1].y, m->columns[1].z,
            m->columns[2].x, m->columns[2].y, m->columns[2].z, m->columns[3].x, m->columns[3].y, m->columns[3].z);
    }
    for (int i = 0; i < a->blas_count; i++) {
        const sg_accel b = a->blas_list[i];
        _sg_buffer_t* vb = 0;
        _sg_buffer_t* ib = 0;
        const sg_blas_geometry* g0 = &b->geometries[0];
        const bool inputs = _sgu_accel_geo_buffers(g0, &vb, &ib);
        _sgu_accel_log_level(3, "accel report: BLAS %d %p size %llu built %d geos %d triangles %llu g0 vertices %d stride %d offset %d "
            "index format %d count %d offset %d, inputs %s (vertex buffer %d bytes)", i, b->native.as,
            (unsigned long long)_SGU_MTL_OBJ(id<MTLAccelerationStructure>, b->native.as).size, (int)b->built, b->geometry_count,
            (unsigned long long)_sgu_accel_total_triangles(b), g0->vertex_count, g0->vertex_stride, g0->vertex_offset,
            (int)g0->index_format, g0->index_count, g0->index_offset, inputs ? "valid" : "INVALID",
            vb ? (int)vb->cmn.size : -1);
    }
    const int blas_n = a->blas_count < _SGU_MTL_ACCEL_REPORT_BLAS ? a->blas_count : _SGU_MTL_ACCEL_REPORT_BLAS;
    id<MTLBuffer> sizes = [_sg.mtl.device newBufferWithLength:sizeof(uint32_t) * (1 + _SGU_MTL_ACCEL_REPORT_BLAS)
        options:MTLResourceStorageModeShared];
    if (nil == sizes) return;
    memset([sizes contents], 0, sizes.length);
    [encoder writeCompactedAccelerationStructureSize:tlas toBuffer:sizes offset:0];
    for (int i = 0; i < blas_n; i++) {
        [encoder writeCompactedAccelerationStructureSize:_SGU_MTL_OBJ(id<MTLAccelerationStructure>, a->blas_list[i]->native.as)
            toBuffer:sizes offset:(NSUInteger)(sizeof(uint32_t) * (size_t)(1 + i))];
    }
    _sgu_mtl_accel_report.tlas = a->native.as;
    _sgu_mtl_accel_report.sizes = _SGU_MTL_RETAIN(sizes);
    _sgu_mtl_accel_report.blas_reported = blas_n;
    /* The block holds its own reference to sizes, so sg_accel_shutdown may
       release the report's reference first. */
    [_sg.mtl.cmd_buffer addCompletedHandler:^(id<MTLCommandBuffer> cmd_buf) {
        /* Metal thread: copy only, the sokol thread logs. */
        const uint32_t* src = (const uint32_t*)[sizes contents];
        for (int i = 0; i < 1 + _SGU_MTL_ACCEL_REPORT_BLAS; i++) _sgu_mtl_accel_report.compacted[i] = src[i];
        _sgu_mtl_accel_report.status = (int)cmd_buf.status;
        _sgu_mtl_accel_report.error_code = cmd_buf.error ? (long)cmd_buf.error.code : 0;
        __atomic_store_n(&_sgu_mtl_accel_report.done, 1, __ATOMIC_RELEASE);
    }];
    _SGU_MTL_DROP(sizes);
}

/* Logs the first bind after the reported build, then the GPU result once the
   completed handler has run. Called from sg_accel_bind on the sokol thread. */
_SOKOL_PRIVATE void _sgu_mtl_accel_report_bind(const sg_accel a, int slot, int buffer_n) {
    if (!_sgu_mtl_accel_report.build_logged) return;
    if (!_sgu_mtl_accel_report.bind_logged) {
        _sgu_mtl_accel_report.bind_logged = true;
        _sgu_accel_log_level(3, "accel report: first bind TLAS %p (reported build %p, %s) slot %d buffer %d, built %d, "
            "%d BLASes resident, frame %u", a->native.as, _sgu_mtl_accel_report.tlas,
            a->native.as == _sgu_mtl_accel_report.tlas ? "same" : "DIFFERENT", slot, buffer_n, (int)a->built,
            a->blas_count, _sg.frame_index);
    }
    if (_sgu_mtl_accel_report.result_logged || !__atomic_load_n(&_sgu_mtl_accel_report.done, __ATOMIC_ACQUIRE)) return;
    _sgu_mtl_accel_report.result_logged = true;
    const uint32_t result_level = _sgu_mtl_accel_report.status == MTLCommandBufferStatusError ||
        _sgu_mtl_accel_report.error_code != 0 ? 1 : 3;
    _sgu_accel_log_level(result_level, "accel report: build command buffer status %d (4 completed, 5 error) error %ld, "
        "TLAS compacted size %u (0 means never built)", _sgu_mtl_accel_report.status,
        _sgu_mtl_accel_report.error_code, _sgu_mtl_accel_report.compacted[0]);
    for (int i = 0; i < _sgu_mtl_accel_report.blas_reported; i++) {
        _sgu_accel_log_level(3, "accel report: BLAS %d compacted size %u", i, _sgu_mtl_accel_report.compacted[1 + i]);
    }
    _sgu_mtl_accel_defer(_sgu_mtl_accel_report.sizes);
    _sgu_mtl_accel_report.sizes = 0;
}

/* Records a build or refit on an acceleration structure encoder in the frame's
   command buffer. Encoders run in order, so later compute passes see the result. */
_SOKOL_PRIVATE bool _sgu_mtl_accel_record(sg_accel a, const sg_accel_instance* inst, int count, bool refit) {
    if (@available(macOS 12.0, iOS 15.0, *)) @autoreleasepool {
        _sgu_mtl_accel_collect(false);
        if (!_sgu_mtl_accel_acquire_cmd_buffer()) return false;
        /* sg_copy_buffer_to_buffer and the other sg_copy_* calls leave sokol_gfx's
           blit encoder open until the next pass or sg_commit. A command buffer
           takes one active encoder at a time, so an acceleration structure
           encoder made while it is open records nothing that runs, and every
           ray then misses. Close it first, as Unreal ends the active encoder
           before acceleration structure encoding
           (Engine/Source/Runtime/Apple/MetalRHI/Private/MetalRayTracing.cpp:2426-2436).
           sokol_gfx opens a new one at the next copy. */
        _sg_mtl_finish_blit_cmd_encoder();
        MTLAccelerationStructureDescriptor* desc = nil;
        if (a->is_tlas) {
            const uint32_t ring = _sg.mtl.cur_frame_rotate_index;
            id<MTLBuffer> buffer = _SGU_MTL_OBJ(id<MTLBuffer>, a->native.instances[ring]);
            MTLAccelerationStructureUserIDInstanceDescriptor* dst = (MTLAccelerationStructureUserIDInstanceDescriptor*)[buffer contents];
            for (int i = 0; i < count; i++) {
                const sg_accel_instance* s = &inst[i];
                MTLAccelerationStructureUserIDInstanceDescriptor* d = &dst[i];
                for (int c = 0; c < 4; c++) {
                    d->transformationMatrix.columns[c] = MTLPackedFloat3Make(s->transform[c], s->transform[4 + c], s->transform[8 + c]);
                }
                uint32_t options = 0;
                if (s->flags & SG_ACCEL_INSTANCE_OPAQUE) options |= (uint32_t)MTLAccelerationStructureInstanceOptionOpaque;
                if (s->flags & SG_ACCEL_INSTANCE_NO_CULL) options |= (uint32_t)MTLAccelerationStructureInstanceOptionDisableTriangleCulling;
                d->options = (MTLAccelerationStructureInstanceOptions)options;
                d->mask = s->mask;
                d->intersectionFunctionTableOffset = 0;
                d->accelerationStructureIndex = (uint32_t)s->blas_index;
                d->userID = s->id & 0xFFFFFFu;
            }
            desc = _sgu_mtl_accel_tlas_descriptor(a, ring, count);
        } else {
            desc = _sgu_mtl_accel_blas_descriptor(a);
        }
        if (nil == desc) return false;
        const uint64_t scratch_size = refit ? a->native.refit_scratch : a->native.build_scratch;
        NSUInteger scratch_offset = 0;
        id<MTLBuffer> scratch = _sgu_mtl_accel_scratch_alloc(scratch_size, &scratch_offset);
        if (nil == scratch) return false;
        id<MTLAccelerationStructure> as = _SGU_MTL_OBJ(id<MTLAccelerationStructure>, a->native.as);
        id<MTLAccelerationStructureCommandEncoder> encoder = [_sg.mtl.cmd_buffer accelerationStructureCommandEncoder];
        if (a->is_tlas) {
            /* The command buffer may not retain resources: name every BLAS. */
            for (int i = 0; i < a->blas_count; i++) {
                [encoder useResource:_SGU_MTL_OBJ(id<MTLAccelerationStructure>, a->blas_list[i]->native.as) usage:MTLResourceUsageRead];
            }
        }
        if (refit) {
            [encoder refitAccelerationStructure:as descriptor:desc destination:as scratchBuffer:scratch scratchBufferOffset:scratch_offset];
        } else {
            [encoder buildAccelerationStructure:as descriptor:desc scratchBuffer:scratch scratchBufferOffset:scratch_offset];
        }
        if (a->is_tlas && !refit && !_sgu_mtl_accel_report.build_logged) {
            _sgu_mtl_accel_report_build(a, count, _sg.mtl.cur_frame_rotate_index, encoder);
        }
        [encoder endEncoding];
        return true;
    }
    (void)a; (void)inst; (void)count; (void)refit;
    return false;
}

static struct {
    void* conv_pso; /* retained id<MTLComputePipelineState> */
} _sgu_mtl_accel_conv;

_SOKOL_PRIVATE id<MTLComputePipelineState> _sgu_mtl_accel_ensure_conv_pso(void) API_AVAILABLE(macos(12.0), ios(15.0)) {
    if (_sgu_mtl_accel_conv.conv_pso) {
        return _SGU_MTL_OBJ(id<MTLComputePipelineState>, _sgu_mtl_accel_conv.conv_pso);
    }
    static NSString* const src =
        @"#include <metal_stdlib>\n"
        "using namespace metal;\n"
        "struct SguSrcInstance {\n"
        "    float transform[12];\n"
        "    uint id;\n"
        "    uint mask;\n"
        "    uint flags;\n"
        "    uint blas_index;\n"
        "};\n"
        "struct SguMtlInstance {\n"
        "    packed_float3 columns[4];\n"
        "    uint options;\n"
        "    uint mask;\n"
        "    uint intersectionFunctionTableOffset;\n"
        "    uint accelerationStructureIndex;\n"
        "    uint userID;\n"
        "};\n"
        "struct SguConvParams {\n"
        "    uint count;\n"
        "    uint blas_count;\n"
        "    uint opt_opaque;\n"
        "    uint opt_no_cull;\n"
        "};\n"
        "kernel void sgu_convert_instances(\n"
        "    const device SguSrcInstance* src [[buffer(0)]],\n"
        "    device SguMtlInstance* dst [[buffer(1)]],\n"
        "    constant SguConvParams& p [[buffer(2)]],\n"
        "    uint tid [[thread_position_in_grid]]) {\n"
        "    if (tid >= p.count) return;\n"
        "    SguSrcInstance s = src[tid];\n"
        "    bool valid_blas = (s.mask != 0u) && (s.blas_index < p.blas_count);\n"
        "    SguMtlInstance d;\n"
        "    for (uint c = 0u; c < 4u; ++c) {\n"
        "        d.columns[c] = packed_float3(s.transform[c], s.transform[4u + c], s.transform[8u + c]);\n"
        "    }\n"
        "    uint opts = 0u;\n"
        "    if ((s.flags & 1u) != 0u) opts |= p.opt_opaque;\n"
        "    if ((s.flags & 2u) != 0u) opts |= p.opt_no_cull;\n"
        "    d.options = opts;\n"
        "    d.mask = valid_blas ? (s.mask & 0xFFu) : 0u;\n"
        "    d.intersectionFunctionTableOffset = 0u;\n"
        "    d.accelerationStructureIndex = valid_blas ? s.blas_index : 0u;\n"
        "    d.userID = s.id & 0xFFFFFFu;\n"
        "    dst[tid] = d;\n"
        "}\n";
    NSError* err = nil;
    id<MTLLibrary> lib = [_sg.mtl.device newLibraryWithSource:src options:nil error:&err];
    if (nil == lib) return nil;
    id<MTLFunction> fn = [lib newFunctionWithName:@"sgu_convert_instances"];
    _SGU_MTL_DROP(lib);
    if (nil == fn) return nil;
    id<MTLComputePipelineState> pso = [_sg.mtl.device newComputePipelineStateWithFunction:fn error:&err];
    _SGU_MTL_DROP(fn);
    if (nil == pso) return nil;
    _sgu_mtl_accel_conv.conv_pso = _SGU_MTL_RETAIN(pso);
    _SGU_MTL_DROP(pso);
    return _SGU_MTL_OBJ(id<MTLComputePipelineState>, _sgu_mtl_accel_conv.conv_pso);
}

_SOKOL_PRIVATE bool _sgu_mtl_accel_record_from_buffer(sg_accel a, _sg_buffer_t* src_buf, int offset, int count, bool refit) {
    if (@available(macOS 12.0, iOS 15.0, *)) @autoreleasepool {
        _sgu_mtl_accel_collect(false);
        id<MTLComputePipelineState> pso = _sgu_mtl_accel_ensure_conv_pso();
        if (nil == pso || !_sgu_mtl_accel_acquire_cmd_buffer()) return false;
        _sg_mtl_finish_blit_cmd_encoder();
        const uint32_t ring = _sg.mtl.cur_frame_rotate_index;
        id<MTLBuffer> mtl_src = _sg_mtl_id(src_buf->mtl.buf[src_buf->cmn.active_slot]);
        id<MTLBuffer> mtl_dst = _SGU_MTL_OBJ(id<MTLBuffer>, a->native.instances[ring]);
        if (nil == mtl_src || nil == mtl_dst) return false;
        const uint32_t params[4] = {
            (uint32_t)count,
            (uint32_t)a->blas_count,
            (uint32_t)MTLAccelerationStructureInstanceOptionOpaque,
            (uint32_t)MTLAccelerationStructureInstanceOptionDisableTriangleCulling
        };
        id<MTLComputeCommandEncoder> conv_enc = [_sg.mtl.cmd_buffer computeCommandEncoder];
        if (nil == conv_enc) return false;
        [conv_enc setComputePipelineState:pso];
        [conv_enc setBuffer:mtl_src offset:(NSUInteger)offset atIndex:0];
        [conv_enc setBuffer:mtl_dst offset:0 atIndex:1];
        [conv_enc setBytes:params length:sizeof(params) atIndex:2];
        [conv_enc dispatchThreadgroups:MTLSizeMake(((NSUInteger)count + 63u) / 64u, 1u, 1u)
                 threadsPerThreadgroup:MTLSizeMake(64u, 1u, 1u)];
        [conv_enc endEncoding];

        MTLAccelerationStructureDescriptor* desc = _sgu_mtl_accel_tlas_descriptor(a, ring, count);
        if (nil == desc) return false;
        const uint64_t scratch_size = refit ? a->native.refit_scratch : a->native.build_scratch;
        NSUInteger scratch_offset = 0;
        id<MTLBuffer> scratch = _sgu_mtl_accel_scratch_alloc(scratch_size, &scratch_offset);
        if (nil == scratch) return false;
        id<MTLAccelerationStructure> as = _SGU_MTL_OBJ(id<MTLAccelerationStructure>, a->native.as);
        id<MTLAccelerationStructureCommandEncoder> encoder = [_sg.mtl.cmd_buffer accelerationStructureCommandEncoder];
        for (int i = 0; i < a->blas_count; i++) {
            [encoder useResource:_SGU_MTL_OBJ(id<MTLAccelerationStructure>, a->blas_list[i]->native.as) usage:MTLResourceUsageRead];
        }
        if (refit) {
            [encoder refitAccelerationStructure:as descriptor:desc destination:as scratchBuffer:scratch scratchBufferOffset:scratch_offset];
        } else {
            [encoder buildAccelerationStructure:as descriptor:desc scratchBuffer:scratch scratchBufferOffset:scratch_offset];
        }
        [encoder endEncoding];
        return true;
    }
    (void)a; (void)src_buf; (void)offset; (void)count; (void)refit;
    return false;
}

/* Binds the TLAS at the buffer index recorded for the slot of the current
   pipeline's shader and marks it and its BLASes resident. */
_SOKOL_PRIVATE bool _sgu_mtl_accel_bind(const sg_accel a, int slot) {
    if (@available(macOS 12.0, iOS 15.0, *)) {
        if (nil == _sg.mtl.compute_cmd_encoder) return false;
        const _sg_pipeline_t* pip = _sg_pipeline_ref_ptr(&_sg.cur_pip);
        if (!pip) return false;
        const _sg_shader_t* shd = _sg_shader_ref_ptr(&pip->cmn.shader);
        if (!shd) return false;
        const sg_accel_slot_layout* slot_layout = _sgu_accel_find_slot(shd->slot.id, slot);
        if (!slot_layout || slot_layout->msl_buffer_n < 0) return false;
        id<MTLComputeCommandEncoder> encoder = _sg.mtl.compute_cmd_encoder;
        id<MTLAccelerationStructure> tlas = _SGU_MTL_OBJ(id<MTLAccelerationStructure>, a->native.as);
        const int buffer_n = slot_layout->msl_buffer_n;
        [encoder setAccelerationStructure:tlas atBufferIndex:(NSUInteger)buffer_n];
        /* sokol_gfx caches the storage buffer at each compute buffer index and
           skips setBuffer, or sets only the offset, when the cache matches. The
           TLAS now sits at buffer_n, so clear that entry: the next storage
           buffer at buffer_n then gets a full setBuffer. Unreal clears its
           buffer binding the same way when it sets an acceleration structure
           (Engine/Source/Runtime/Apple/MetalRHI/Private/MetalStateCache.cpp:1446-1456,
           MetalCommandEncoder.cpp:1185-1189). */
        memset(&_sg.mtl.cache.cur_csbufs[buffer_n], 0, sizeof(_sg.mtl.cache.cur_csbufs[buffer_n]));
        [encoder useResource:tlas usage:MTLResourceUsageRead];
        for (int i = 0; i < a->blas_count; i++) {
            [encoder useResource:_SGU_MTL_OBJ(id<MTLAccelerationStructure>, a->blas_list[i]->native.as) usage:MTLResourceUsageRead];
        }
        _sgu_mtl_accel_report_bind(a, slot, buffer_n);
        return true;
    }
    (void)a; (void)slot;
    return false;
}

_SOKOL_PRIVATE void _sgu_mtl_accel_shutdown(void) {
    for (int i = 0; i < SG_NUM_INFLIGHT_FRAMES; i++) _sgu_mtl_accel_defer(_sgu_mtl_accel_scratch.buf[i]);
    memset(&_sgu_mtl_accel_scratch, 0, sizeof(_sgu_mtl_accel_scratch));
    _sgu_mtl_accel_defer(_sgu_mtl_accel_conv.conv_pso);
    memset(&_sgu_mtl_accel_conv, 0, sizeof(_sgu_mtl_accel_conv));
    _sgu_mtl_accel_defer(_sgu_mtl_accel_report.sizes);
    memset(&_sgu_mtl_accel_report, 0, sizeof(_sgu_mtl_accel_report));
    _sgu_mtl_accel_collect(true);
    free(_sgu_mtl_accel_garbage.items);
    memset(&_sgu_mtl_accel_garbage, 0, sizeof(_sgu_mtl_accel_garbage));
}

#endif /* SOKOL_METAL */

/*--- Acceleration Structures: Backend Dispatch ------------------------------*/
#if defined(SOKOL_VULKAN)
#define _sgu_accel_native_supported _sgu_vk_accel_supported
#define _sgu_accel_native_make _sgu_vk_accel_make
#define _sgu_accel_native_destroy _sgu_vk_accel_destroy
#define _sgu_accel_native_record _sgu_vk_accel_record
#define _sgu_accel_native_record_from_buffer _sgu_vk_accel_record_from_buffer
#define _sgu_accel_native_bind _sgu_vk_accel_bind
#define _sgu_accel_native_shutdown _sgu_vk_accel_shutdown
#elif defined(SOKOL_METAL)
#define _sgu_accel_native_supported _sgu_mtl_accel_supported
#define _sgu_accel_native_make _sgu_mtl_accel_make
#define _sgu_accel_native_destroy _sgu_mtl_accel_destroy
#define _sgu_accel_native_record _sgu_mtl_accel_record
#define _sgu_accel_native_record_from_buffer _sgu_mtl_accel_record_from_buffer
#define _sgu_accel_native_bind _sgu_mtl_accel_bind
#define _sgu_accel_native_shutdown _sgu_mtl_accel_shutdown
#else
/* D3D11, WebGPU, GL and the dummy backend report no support. */
_SOKOL_PRIVATE bool _sgu_accel_native_supported(void) { return false; }
_SOKOL_PRIVATE bool _sgu_accel_native_make(sg_accel a, const char* label) { (void)a; (void)label; return false; }
_SOKOL_PRIVATE void _sgu_accel_native_destroy(sg_accel a) { (void)a; }
_SOKOL_PRIVATE bool _sgu_accel_native_record(sg_accel a, const sg_accel_instance* inst, int count, bool refit) {
    (void)a; (void)inst; (void)count; (void)refit; return false;
}
_SOKOL_PRIVATE bool _sgu_accel_native_record_from_buffer(sg_accel a, _sg_buffer_t* src_buf, int offset, int count, bool refit) {
    (void)a; (void)src_buf; (void)offset; (void)count; (void)refit; return false;
}
_SOKOL_PRIVATE bool _sgu_accel_native_bind(const sg_accel a, int slot) { (void)a; (void)slot; return false; }
_SOKOL_PRIVATE void _sgu_accel_native_shutdown(void) {}
#endif

/*--- Acceleration Structures: Public API ------------------------------------*/

/* True between sg_accel_shutdown and the next successful sg_make_blas or
   sg_make_tlas. */
static bool _sgu_accel_down;

SOKOL_API_IMPL bool sg_ray_query_supported(void) {
    return sg_isvalid() && _sgu_accel_native_supported();
}

SOKOL_API_IMPL sg_buffer sg_make_accel_input_buffer(const sg_buffer_desc* desc) {
    sg_buffer invalid = { SG_INVALID_ID };
    if (!desc || !sg_ray_query_supported() || _sg.cur_pass.in_pass) return invalid;
    sg_buffer_desc d = sg_query_buffer_defaults(desc);
    /* An unsealed buffer is filled in parts by sg_write_buffer_unsealed and
       starts with no data, as sg_make_buffer's unsealed buffers do. */
    if (!d.usage.storage_buffer || d.usage.write_transient ||
        (d.usage.write_unsealed && d.data.ptr) ||
        d.usage.staging_buffer || d.usage.staging_index_buffer || d.gl_buffer ||
        d.mtl_buffer || d.d3d11_buffer || d.wgpu_buffer || !d.size || d.size > INT32_MAX ||
        (d.size & 3) || (d.data.ptr && d.data.size != d.size)) return invalid;
    #if defined(SOKOL_VULKAN)
    sg_buffer result = sg_alloc_buffer();
    _sg_buffer_t* buf = _sg_lookup_buffer(result.id);
    if (!buf) return result;
    _sg_buffer_common_init(&buf->cmn, &d);
    /* A build reads its inputs through device addresses, so the buffer needs
       build-input usage from creation. storage_buffer already adds
       SHADER_DEVICE_ADDRESS (_sg_vk_buffer_usage). Unreal gives every buffer
       both bits when the device has ray tracing
       (Engine/Source/Runtime/VulkanRHI/Private/VulkanBuffer.cpp:110-120). */
    buf->slot.state = _sgu_vk_create_buffer_with_usage(buf, &d, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR);
    /* Same state change as sokol_gfx's _sg_init_buffer: sg_write_buffer_unsealed
       and sg_seal_buffer accept only UNSEALED buffers. Vulkan sealing records
       nothing (_sg_vk_seal_buffer), so this buffer needs no extra step there. */
    if (d.usage.write_unsealed && buf->slot.state == SG_RESOURCESTATE_VALID) {
        buf->slot.state = SG_RESOURCESTATE_UNSEALED;
    }
    _sg_resource_stats_inc(buffers.inited);
    _SG_TRACE_ARGS(init_buffer, result, &d);
    return result;
    #else
    return sg_make_buffer(&d);
    #endif
}

SOKOL_API_IMPL sg_accel sg_make_blas(const sg_blas_desc* desc) {
    if (!desc || !sg_ray_query_supported()) return NULL;
    const sg_blas_desc* d = desc;
    if (d->geometry_count < 0 || (d->geometry_count == 0 && d->geometries != NULL) ||
        (d->geometry_count > 0 && d->geometries == NULL)) return NULL;
    sg_blas_geometry single;
    memset(&single, 0, sizeof(single));
    const sg_blas_geometry* src_geos = d->geometries;
    int geo_count = d->geometry_count;
    if (geo_count == 0) {
        single.vertex_buffer = d->vertex_buffer;
        single.vertex_offset = d->vertex_offset;
        single.vertex_stride = d->vertex_stride;
        single.vertex_count = d->vertex_count;
        single.index_buffer = d->index_buffer;
        single.index_offset = d->index_offset;
        single.index_format = d->index_format;
        single.index_count = d->index_count;
        single.opaque = d->opaque;
        src_geos = &single;
        geo_count = 1;
    }
    for (int i = 0; i < geo_count; i++) {
        if (!_sgu_accel_validate_geometry(&src_geos[i])) return NULL;
    }
    sg_accel a = (sg_accel)calloc(1, sizeof(*a));
    if (!a) return NULL;
    a->geometry_count = geo_count;
    if (geo_count == 1) {
        a->inline_geo = src_geos[0];
        a->geometries = &a->inline_geo;
    } else {
        a->geometries = (sg_blas_geometry*)calloc((size_t)geo_count, sizeof(sg_blas_geometry));
        if (!a->geometries) { free(a); return NULL; }
        memcpy(a->geometries, src_geos, sizeof(sg_blas_geometry) * (size_t)geo_count);
    }
    a->allow_update = d->allow_update;
    if (!_sgu_accel_native_make(a, d->label)) {
        _sgu_accel_native_destroy(a);
        if (a->geometries != &a->inline_geo) free(a->geometries);
        free(a);
        return NULL;
    }
    _sgu_accel_down = false;
    return a;
}

SOKOL_API_IMPL sg_accel sg_make_tlas(const sg_tlas_desc* desc) {
    if (!desc || !sg_ray_query_supported() || !desc->blas || desc->blas_count < 1 || desc->max_instances < 1) return NULL;
    for (int i = 0; i < desc->blas_count; i++) {
        if (!desc->blas[i] || desc->blas[i]->is_tlas || desc->blas[i]->destroy_requested) return NULL;
    }
    sg_accel a = (sg_accel)calloc(1, sizeof(*a));
    if (!a) return NULL;
    a->blas_list = (sg_accel*)malloc(sizeof(sg_accel) * (size_t)desc->blas_count);
    if (!a->blas_list) { free(a); return NULL; }
    memcpy(a->blas_list, desc->blas, sizeof(sg_accel) * (size_t)desc->blas_count);
    a->is_tlas = true;
    a->allow_update = desc->allow_update;
    a->blas_count = desc->blas_count;
    a->max_instances = desc->max_instances;
    if (!_sgu_accel_native_make(a, desc->label)) {
        _sgu_accel_native_destroy(a);
        free(a->blas_list);
        free(a);
        return NULL;
    }
    for (int i = 0; i < a->blas_count; i++) a->blas_list[i]->refs++;
    _sgu_accel_down = false;
    return a;
}

_SOKOL_PRIVATE void _sgu_accel_release(sg_accel a) {
    _sgu_accel_native_destroy(a);
    if (a->is_tlas) {
        for (int i = 0; i < a->blas_count; i++) {
            sg_accel blas = a->blas_list[i];
            if (--blas->refs == 0 && blas->destroy_requested) _sgu_accel_release(blas);
        }
        free(a->blas_list);
    } else if (a->geometries && a->geometries != &a->inline_geo) {
        free(a->geometries);
    }
    free(a);
}

SOKOL_API_IMPL void sg_destroy_accel(sg_accel accel) {
    /* The native device is gone after sg_accel_shutdown. */
    if (!accel || _sgu_accel_down) return;
    if (accel->refs > 0) {
        accel->destroy_requested = true;
        return;
    }
    _sgu_accel_release(accel);
}

_SOKOL_PRIVATE bool _sgu_accel_can_record(const sg_accel a, bool want_tlas) {
    return a && a->is_tlas == want_tlas && !a->destroy_requested &&
        sg_ray_query_supported() && !_sg.cur_pass.in_pass;
}

SOKOL_API_IMPL bool sg_build_blas(sg_accel blas) {
    if (!_sgu_accel_can_record(blas, false)) return false;
    if (!_sgu_accel_native_record(blas, 0, 0, false)) return false;
    blas->built = true;
    return true;
}

SOKOL_API_IMPL bool sg_refit_blas(sg_accel blas) {
    if (!_sgu_accel_can_record(blas, false) || !blas->built || !blas->allow_update) return false;
    return _sgu_accel_native_record(blas, 0, 0, true);
}

SOKOL_API_IMPL bool sg_blas_set_geometry_vertex_buffer(sg_accel blas, int geometry_index, sg_buffer vertex_buffer, int vertex_offset) {
    if (!blas || blas->is_tlas || blas->destroy_requested ||
        geometry_index < 0 || geometry_index >= blas->geometry_count ||
        vertex_offset < 0 || (vertex_offset & 3)) return false;
    sg_blas_geometry* g = &blas->geometries[geometry_index];
    const int64_t vbytes = (int64_t)g->vertex_stride * (int64_t)(g->vertex_count - 1) + 12;
    if (!_sgu_accel_input_buffer(vertex_buffer, vertex_offset, vbytes)) return false;
    g->vertex_buffer = vertex_buffer;
    g->vertex_offset = vertex_offset;
    return true;
}

SOKOL_API_IMPL bool sg_blas_set_vertex_buffer(sg_accel blas, sg_buffer vertex_buffer, int vertex_offset) {
    return sg_blas_set_geometry_vertex_buffer(blas, 0, vertex_buffer, vertex_offset);
}

/* A TLAS owns one instance buffer slot per frame in flight, so it takes one
   build or refit per frame. */
_SOKOL_PRIVATE bool _sgu_accel_record_tlas(sg_accel tlas, const sg_accel_instance* instances, int count, bool refit) {
    if (!_sgu_accel_can_record(tlas, true) || !instances || count < 1 || count > tlas->max_instances) return false;
    if (refit && (!tlas->built || !tlas->allow_update || count != tlas->built_count)) return false;
    if (tlas->recorded && tlas->last_frame == _sg.frame_index) return false;
    for (int i = 0; i < count; i++) {
        const int index = instances[i].blas_index;
        if (index < 0 || index >= tlas->blas_count || !tlas->blas_list[index]->built) return false;
    }
    if (!_sgu_accel_native_record(tlas, instances, count, refit)) return false;
    tlas->built = true;
    tlas->built_count = count;
    tlas->recorded = true;
    tlas->last_frame = _sg.frame_index;
    return true;
}

_SOKOL_PRIVATE bool _sgu_accel_record_tlas_from_buffer(sg_accel tlas, sg_buffer instance_buffer, int instance_offset, int count, bool refit) {
    if (!_sgu_accel_can_record(tlas, true) || count < 1 || count > tlas->max_instances) return false;
    if (instance_offset < 0 || (instance_offset & 15)) return false;
    if (refit && (!tlas->built || !tlas->allow_update || count != tlas->built_count)) return false;
    if (tlas->recorded && tlas->last_frame == _sg.frame_index) return false;
    for (int i = 0; i < tlas->blas_count; i++) {
        if (!tlas->blas_list[i]->built) return false;
    }
    _sg_buffer_t* src_buf = _sgu_accel_input_buffer(
        instance_buffer, instance_offset, (int64_t)count * (int64_t)sizeof(sg_gpu_accel_instance));
    if (!src_buf) return false;
    if (!_sgu_accel_native_record_from_buffer(tlas, src_buf, instance_offset, count, refit)) return false;
    tlas->built = true;
    tlas->built_count = count;
    tlas->recorded = true;
    tlas->last_frame = _sg.frame_index;
    return true;
}

SOKOL_API_IMPL bool sg_build_tlas(sg_accel tlas, const sg_accel_instance* instances, int count) {
    return _sgu_accel_record_tlas(tlas, instances, count, false);
}

SOKOL_API_IMPL bool sg_refit_tlas(sg_accel tlas, const sg_accel_instance* instances, int count) {
    return _sgu_accel_record_tlas(tlas, instances, count, true);
}

SOKOL_API_IMPL bool sg_build_tlas_from_buffer(sg_accel tlas, sg_buffer instance_buffer, int instance_offset, int count) {
    return _sgu_accel_record_tlas_from_buffer(tlas, instance_buffer, instance_offset, count, false);
}

SOKOL_API_IMPL bool sg_refit_tlas_from_buffer(sg_accel tlas, sg_buffer instance_buffer, int instance_offset, int count) {
    return _sgu_accel_record_tlas_from_buffer(tlas, instance_buffer, instance_offset, count, true);
}

SOKOL_API_IMPL bool sg_accel_built(sg_accel accel) {
    return accel && accel->built;
}

SOKOL_API_IMPL sg_shader sg_make_shader_accel(const sg_shader_desc* desc, const sg_accel_layout_desc* layout) {
    const sg_shader invalid = { SG_INVALID_ID };
    sg_accel_layout_desc none;
    memset(&none, 0, sizeof(none));
    if (!layout) layout = &none;
    if (!desc || !_sgu_accel_validate_slots(layout)) return invalid;
    #if defined(SOKOL_VULKAN)
    if (!_sgu_vk_accel_validate("sg_make_shader_accel", desc, layout)) return invalid;
    #elif defined(SOKOL_METAL)
    if (!_sgu_mtl_accel_validate(desc, layout)) return invalid;
    #endif
    #if defined(SOKOL_VULKAN) || defined(SOKOL_METAL)
    if (layout->num_slots > 0) {
        _sgu_accel_prune_shaders();
        if (_sgu_accel_shaders.count >= _SGU_ACCEL_MAX_SHADERS) {
            _sgu_accel_log("sg_make_shader_accel: more than %d live shaders with acceleration structures", _SGU_ACCEL_MAX_SHADERS);
            return invalid;
        }
    }
    #endif
    sg_shader shader = sg_make_shader(desc);
    #if defined(SOKOL_VULKAN)
    if (layout->num_slots > 0) {
        if (!sg_ray_query_supported() || !_sgu_vk_accel_patch_shader(shader, layout)) {
            sg_destroy_shader(shader);
            return invalid;
        }
    }
    #endif
    #if defined(SOKOL_VULKAN) || defined(SOKOL_METAL)
    if (layout->num_slots > 0 && shader.id != SG_INVALID_ID) {
        _sgu_accel_shaders.id[_sgu_accel_shaders.count] = shader.id;
        _sgu_accel_shaders.layout[_sgu_accel_shaders.count] = *layout;
        _sgu_accel_shaders.count++;
    }
    #endif
    return shader;
}

SOKOL_API_IMPL bool sg_accel_bind(sg_accel tlas, int slot) {
    if (!tlas || !tlas->is_tlas || !tlas->built || slot < 0 || slot >= SG_ACCEL_MAX_SLOTS || !sg_ray_query_supported()) return false;
    if (!_sg.cur_pass.valid || !_sg.cur_pass.in_pass || !_sg.cur_pass.is_compute) return false;
    return _sgu_accel_native_bind(tlas, slot);
}

SOKOL_API_IMPL void sg_accel_shutdown(void) {
    _sgu_accel_native_shutdown();
    memset(&_sgu_accel_shaders, 0, sizeof(_sgu_accel_shaders));
    _sgu_accel_down = true;
}

/*--- Fragment Storage Images: Common ----------------------------------------*/

/* The layouts that sg_make_shader_fragment_storage recorded, one entry per
   shader. sg_fragment_storage_bind reads them. Entries of destroyed shaders
   are dropped on the next add. */
/* Every live shader made with sg_make_shader_fragment_storage and its slot
   layout. Grows on demand: a scene's material variants can need any number of
   these shaders, and a fixed table made shader creation fail past it.
   sg_fragment_storage_shutdown frees it. */
static struct {
    uint32_t* id;
    sg_fragment_storage_layout_desc* layout;
    int count;
    int capacity;
} _sgu_fstore_shaders;

_SOKOL_PRIVATE bool _sgu_fstore_reserve_shader(void) {
    if (_sgu_fstore_shaders.count < _sgu_fstore_shaders.capacity) return true;
    const int capacity = _sgu_fstore_shaders.capacity ? _sgu_fstore_shaders.capacity * 2 : 64;
    uint32_t* id = (uint32_t*) realloc(_sgu_fstore_shaders.id, sizeof(uint32_t) * (size_t)capacity);
    if (!id) return false;
    _sgu_fstore_shaders.id = id;
    sg_fragment_storage_layout_desc* layout = (sg_fragment_storage_layout_desc*)
        realloc(_sgu_fstore_shaders.layout, sizeof(sg_fragment_storage_layout_desc) * (size_t)capacity);
    if (!layout) return false;
    _sgu_fstore_shaders.layout = layout;
    _sgu_fstore_shaders.capacity = capacity;
    return true;
}

_SOKOL_PRIVATE void _sgu_fstore_prune_shaders(void) {
    int keep = 0;
    for (int i = 0; i < _sgu_fstore_shaders.count; i++) {
        if (!_sg_lookup_shader(_sgu_fstore_shaders.id[i])) continue;
        _sgu_fstore_shaders.id[keep] = _sgu_fstore_shaders.id[i];
        _sgu_fstore_shaders.layout[keep] = _sgu_fstore_shaders.layout[i];
        keep++;
    }
    _sgu_fstore_shaders.count = keep;
}

_SOKOL_PRIVATE const sg_fragment_storage_layout_desc* _sgu_fstore_find_layout(uint32_t shader_id) {
    for (int i = 0; i < _sgu_fstore_shaders.count; i++) {
        if (_sgu_fstore_shaders.id[i] == shader_id) return &_sgu_fstore_shaders.layout[i];
    }
    return 0;
}

_SOKOL_PRIVATE bool _sgu_fstore_validate_slots(const sg_fragment_storage_layout_desc* layout) {
    if (layout->num_slots < 0 || layout->num_slots > SG_FRAGMENT_STORAGE_MAX_SLOTS) {
        _sgu_accel_log("sg_make_shader_fragment_storage: num_slots %d is not in 0..%d",
            layout->num_slots, SG_FRAGMENT_STORAGE_MAX_SLOTS);
        return false;
    }
    for (int i = 0; i < layout->num_slots; i++) {
        const int slot = layout->slots[i].slot;
        if (slot >= SG_FRAGMENT_STORAGE_MAX_SLOTS) {
            _sgu_accel_log("sg_make_shader_fragment_storage: slot %d is not below %d", slot, SG_FRAGMENT_STORAGE_MAX_SLOTS);
            return false;
        }
        for (int j = 0; j < i; j++) {
            if (layout->slots[j].slot == slot) {
                _sgu_accel_log("sg_make_shader_fragment_storage: slot %d is listed twice", slot);
                return false;
            }
        }
    }
    return true;
}

/* Returns the storage image view and its image, or 0 when id names no valid
   storage image view. */
_SOKOL_PRIVATE _sg_view_t* _sgu_fstore_view(sg_view id, _sg_image_t** out_img) {
    _sg_view_t* view = _sg_lookup_view(id.id);
    if (!view || view->slot.state != SG_RESOURCESTATE_VALID || view->cmn.type != SG_VIEWTYPE_STORAGEIMAGE) return 0;
    _sg_image_t* img = _sg_image_ref_ptr(&view->cmn.img.ref);
    if (!img || img->slot.state != SG_RESOURCESTATE_VALID) return 0;
    if (out_img) *out_img = img;
    return view;
}

/*--- Fragment Storage Images: Vulkan ----------------------------------------*/
#if defined(SOKOL_VULKAN)

static struct {
    bool init;
    VkDevice device;
    bool supported;
    bool raster_order;
} _sgu_vk_fstore_state;

_SOKOL_PRIVATE void _sgu_vk_fstore_query(void) {
    if (_sgu_vk_fstore_state.init && _sgu_vk_fstore_state.device == _sg.vk.dev) return;
    memset(&_sgu_vk_fstore_state, 0, sizeof(_sgu_vk_fstore_state));
    if (!_sg.vk.valid || !_sg.vk.dev) return;
    _sgu_vk_fstore_state.init = true;
    _sgu_vk_fstore_state.device = _sg.vk.dev;
    _SG_STRUCT(VkPhysicalDeviceFragmentShaderInterlockFeaturesEXT, interlock);
    interlock.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADER_INTERLOCK_FEATURES_EXT;
    _SG_STRUCT(VkPhysicalDeviceFeatures2, features);
    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    static const char* const extensions[1] = { VK_EXT_FRAGMENT_SHADER_INTERLOCK_EXTENSION_NAME };
    const bool has_interlock = _sgu_vk_accel_has_extensions(extensions, 1);
    if (has_interlock) features.pNext = &interlock;
    vkGetPhysicalDeviceFeatures2(_sg.vk.phys_dev, &features);
    _sgu_vk_fstore_state.supported = features.features.fragmentStoresAndAtomics;
    _sgu_vk_fstore_state.raster_order = _sgu_vk_fstore_state.supported && has_interlock &&
        interlock.fragmentShaderPixelInterlock;
}

/* Same checks as _sgu_vk_accel_validate, for the fragment storage bindings. */
_SOKOL_PRIVATE bool _sgu_vk_fstore_validate(const sg_shader_desc* desc, const sg_fragment_storage_layout_desc* layout) {
    sg_accel_layout_desc as_accel;
    memset(&as_accel, 0, sizeof(as_accel));
    as_accel.num_slots = layout->num_slots;
    for (int i = 0; i < layout->num_slots; i++) {
        as_accel.slots[i].slot = layout->slots[i].slot;
        as_accel.slots[i].msl_buffer_n = -1;
        as_accel.slots[i].vk_binding_n = layout->slots[i].vk_binding_n;
    }
    return _sgu_vk_accel_validate("sg_make_shader_fragment_storage", desc, &as_accel);
}

_SOKOL_PRIVATE bool _sgu_vk_fstore_patch_shader(sg_shader id, const sg_fragment_storage_layout_desc* layout) {
    VkDescriptorSetLayoutBinding extra[SG_FRAGMENT_STORAGE_MAX_SLOTS];
    memset(extra, 0, sizeof(extra));
    for (int i = 0; i < layout->num_slots; i++) {
        extra[i].binding = (uint32_t)layout->slots[i].vk_binding_n;
        extra[i].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
        extra[i].descriptorCount = 1;
        extra[i].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    }
    return _sgu_vk_patch_set1(id, extra, layout->num_slots);
}

/* Moves the image between sokol_gfx's texture state and GENERAL for fragment
   storage access. sokol_gfx's own barrier helpers place storage image access
   on the compute stage only (_sg_vk_stage_mask), so this barrier names the
   fragment stage itself and then records the state sokol_gfx expects in
   cur_access. Unreal's transition to UAVGraphics does the same for pixel
   shader UAVs (Engine/Source/Runtime/VulkanRHI/Private/VulkanBarriers.cpp,
   GetVkStageAndAccessFlags, ERHIAccess::UAVGraphics). */
_SOKOL_PRIVATE bool _sgu_vk_fstore_barrier(_sg_image_t* img, bool begin) {
    _sg_vk_acquire_frame_command_buffers();
    VkCommandBuffer cmd = _sg.vk.frame.cmd_buf;
    if (!cmd) return false;
    const _sg_vk_access_t old_access = img->vk.cur_access;
    const _sg_vk_access_t new_access = begin ? _SG_VK_ACCESS_STORAGEIMAGE : _sg_vk_default_image_access_mask(img);
    _SG_STRUCT(VkImageMemoryBarrier2, barrier);
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
    barrier.srcStageMask = _sg_vk_src_stage_mask(old_access);
    barrier.srcAccessMask = _sg_vk_src_access_mask(old_access);
    if (old_access & _SG_VK_ACCESS_STORAGEIMAGE) {
        /* Earlier fragment writes from a render pass after a begin. */
        barrier.srcStageMask |= VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
    }
    barrier.oldLayout = _sg_vk_image_layout(old_access);
    if (begin) {
        barrier.dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
        barrier.dstAccessMask = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
    } else {
        barrier.dstStageMask = _sg_vk_dst_stage_mask(new_access);
        barrier.dstAccessMask = _sg_vk_dst_access_mask(new_access);
    }
    barrier.newLayout = _sg_vk_image_layout(new_access);
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = img->vk.img;
    barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    barrier.subresourceRange.levelCount = VK_REMAINING_MIP_LEVELS;
    barrier.subresourceRange.layerCount = VK_REMAINING_ARRAY_LAYERS;
    _SG_STRUCT(VkDependencyInfo, dep_info);
    dep_info.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    dep_info.imageMemoryBarrierCount = 1;
    dep_info.pImageMemoryBarriers = &barrier;
    vkCmdPipelineBarrier2(cmd, &dep_info);
    img->vk.cur_access = new_access;
    return true;
}

/* Copies each view's storage image descriptor, which sokol_gfx recorded at
   view creation with layout GENERAL, into the descriptor buffer chunk. The
   chunk is found as in _sgu_vk_accel_bind. */
_SOKOL_PRIVATE bool _sgu_vk_fstore_bind(const _sg_shader_t* shd, const sg_fragment_storage_layout_desc* layout,
    _sg_view_t* const* views) {
    if (!shd->vk.view_smp_dset_size || !_sg.vk.bind.cur_mem_ptr || _sg.vk.bind.overflown) return false;
    for (int i = 0; i < layout->num_slots; i++) {
        const _sg_image_t* img = _sg_image_ref_ptr(&views[i]->cmn.img.ref);
        if (img->vk.cur_access != _SG_VK_ACCESS_STORAGEIMAGE || layout->slots[i].vk_binding_n < 0) return false;
    }
    const bool own_chunk = _sgu_vk_accel_shader_has_no_views(shd);
    VkDeviceSize chunk_offset = 0;
    if (own_chunk) {
        chunk_offset = _sg_vk_shared_buffer_alloc(&_sg.vk.bind, (uint32_t)shd->vk.view_smp_dset_size);
        if (_sg.vk.bind.overflown) {
            _SG_ERROR(VULKAN_DESCRIPTOR_BUFFER_OVERFLOW);
            return false;
        }
    } else {
        const uint32_t chunk_size = _sg_roundup_pow2_u32((uint32_t)shd->vk.view_smp_dset_size, _sg.vk.bind.align);
        if (_sg.vk.bind.offset < chunk_size) return false;
        chunk_offset = _sg.vk.bind.offset - chunk_size;
    }
    uint8_t* chunk = _sg_vk_shared_buffer_ptr(&_sg.vk.bind, chunk_offset);
    for (int i = 0; i < layout->num_slots; i++) {
        VkDeviceSize binding_offset = 0;
        _sg.vk.ext.get_descriptor_set_layout_binding_offset(_sg.vk.dev, shd->vk.view_smp_dsl,
            (uint32_t)layout->slots[i].vk_binding_n, &binding_offset);
        memcpy(chunk + binding_offset, views[i]->vk.descriptor_data, views[i]->vk.descriptor_size);
    }
    if (own_chunk) {
        const uint32_t dbuf_index = 0;
        _sg.vk.ext.cmd_set_descriptor_buffer_offsets(_sg.vk.frame.cmd_buf, VK_PIPELINE_BIND_POINT_GRAPHICS,
            shd->vk.pip_layout, _SG_VK_VIEW_SMP_DESCRIPTORSET_INDEX, 1, &dbuf_index, &chunk_offset);
    }
    return true;
}

#endif /* SOKOL_VULKAN */

/*--- Fragment Storage Images: Metal -----------------------------------------*/
#if defined(SOKOL_METAL)

/* Highest texture index of a stage's argument table on Apple GPUs. */
#define _SGU_MTL_MAX_TEXTURE_N (127)

_SOKOL_PRIVATE bool _sgu_mtl_fstore_validate(const sg_shader_desc* desc, const sg_fragment_storage_layout_desc* layout) {
    for (int i = 0; i < layout->num_slots; i++) {
        const int n = layout->slots[i].msl_texture_n;
        if (n < 0 || n > _SGU_MTL_MAX_TEXTURE_N) {
            _sgu_accel_log("sg_make_shader_fragment_storage: slot %d msl_texture_n %d is not in 0..%d",
                layout->slots[i].slot, n, _SGU_MTL_MAX_TEXTURE_N);
            return false;
        }
        for (int j = 0; j < i; j++) {
            if (layout->slots[j].msl_texture_n == n) {
                _sgu_accel_log("sg_make_shader_fragment_storage: slots %d and %d share msl_texture_n %d",
                    layout->slots[j].slot, layout->slots[i].slot, n);
                return false;
            }
        }
        for (int j = 0; j < SG_MAX_VIEW_BINDSLOTS; j++) {
            const sg_shader_view* v = &desc->views[j];
            const bool hit =
                (v->texture.stage == SG_SHADERSTAGE_FRAGMENT && v->texture.msl_texture_n == n) ||
                (v->storage_image.stage == SG_SHADERSTAGE_FRAGMENT && v->storage_image.msl_texture_n == n);
            if (hit) {
                _sgu_accel_log("sg_make_shader_fragment_storage: slot %d msl_texture_n %d collides with view %d",
                    layout->slots[i].slot, n, j);
                return false;
            }
        }
    }
    return true;
}

/* Sets each view's texture on the fragment stage. sokol_gfx skips
   setFragmentTexture when its cache says the index already holds a texture,
   so the cache entry of each index is cleared: the next sokol_gfx texture
   there then gets a full set. */
_SOKOL_PRIVATE bool _sgu_mtl_fstore_bind(const sg_fragment_storage_layout_desc* layout, _sg_view_t* const* views) {
    id<MTLRenderCommandEncoder> encoder = _sg.mtl.render_cmd_encoder;
    if (nil == encoder) return false;
    for (int i = 0; i < layout->num_slots; i++) {
        if (layout->slots[i].msl_texture_n < 0) return false;
    }
    for (int i = 0; i < layout->num_slots; i++) {
        const int n = layout->slots[i].msl_texture_n;
        const _sg_image_t* img = _sg_image_ref_ptr(&views[i]->cmn.img.ref);
        const int active_slot = img->cmn.active_slot;
        [encoder setFragmentTexture:_sg_mtl_id(views[i]->mtl.tex_view[active_slot]) atIndex:(NSUInteger)n];
        if (n < _SG_MTL_MAX_STAGE_TEXTURE_BINDINGS) {
            memset(&_sg.mtl.cache.cur_fstexs[n], 0, sizeof(_sg.mtl.cache.cur_fstexs[n]));
        }
    }
    return true;
}

#endif /* SOKOL_METAL */

/*--- Fragment Storage Images: D3D11 -----------------------------------------*/
#if defined(SOKOL_D3D11)

_SOKOL_PRIVATE bool _sgu_d3d11_fstore_validate(const sg_shader_desc* desc, const sg_fragment_storage_layout_desc* layout) {
    const int limit = _sg.limits.d3d11_max_unordered_access_views;
    for (int i = 0; i < layout->num_slots; i++) {
        const int n = layout->slots[i].hlsl_register_u_n;
        if (n < 0 || n >= limit) {
            _sgu_accel_log("sg_make_shader_fragment_storage: slot %d hlsl_register_u_n %d is not in 0..%d",
                layout->slots[i].slot, n, limit - 1);
            return false;
        }
        for (int j = 0; j < i; j++) {
            if (layout->slots[j].hlsl_register_u_n == n) {
                _sgu_accel_log("sg_make_shader_fragment_storage: slots %d and %d share hlsl_register_u_n %d",
                    layout->slots[j].slot, layout->slots[i].slot, n);
                return false;
            }
        }
        for (int j = 0; j < SG_MAX_VIEW_BINDSLOTS; j++) {
            const sg_shader_view* v = &desc->views[j];
            const bool hit =
                (v->storage_buffer.stage == SG_SHADERSTAGE_FRAGMENT && !v->storage_buffer.readonly &&
                 v->storage_buffer.hlsl_register_u_n == n) ||
                (v->storage_image.stage == SG_SHADERSTAGE_FRAGMENT && v->storage_image.hlsl_register_u_n == n);
            if (hit) {
                _sgu_accel_log("sg_make_shader_fragment_storage: slot %d hlsl_register_u_n %d collides with view %d",
                    layout->slots[i].slot, n, j);
                return false;
            }
        }
    }
    return true;
}

/* Pixel shader UAVs live in the output merger after the render targets. Sets
   them from the pipeline's color count up, as _sg_d3d11_apply_bindings does:
   the fragment UAVs of the last sg_apply_bindings stay, and each slot's view
   goes to its register. */
_SOKOL_PRIVATE bool _sgu_d3d11_fstore_bind(const _sg_pipeline_t* pip, const sg_fragment_storage_layout_desc* layout,
                                           _sg_view_t* const* views) {
    const int start = pip->cmn.color_count;
    const int limit = _sg.limits.d3d11_max_unordered_access_views;
    ID3D11UnorderedAccessView* uavs[_SG_D3D11_MAX_STAGE_UAV_BINDINGS];
    memcpy(uavs, _sg.d3d11.bnd.fs_uavs, sizeof(uavs));
    for (int i = 0; i < layout->num_slots; i++) {
        const int n = layout->slots[i].hlsl_register_u_n;
        if (n < start || n >= limit || !views[i]->d3d11.uav) return false;
        uavs[n] = views[i]->d3d11.uav;
    }
    _sg_d3d11_OMSetRenderTargetsAndUnorderedAccessViews(_sg.d3d11.ctx,
        D3D11_KEEP_RENDER_TARGETS_AND_DEPTH_STENCIL, 0, 0,
        (UINT)start, (UINT)(limit - start), &uavs[start], 0);
    return true;
}

/* Outside passes: unbinds the render targets and every UAV of the output
   merger. sokol_gfx sets the render targets again at the next pass. */
_SOKOL_PRIVATE void _sgu_d3d11_fstore_unbind(void) {
    ID3D11UnorderedAccessView* uavs[_SG_D3D11_MAX_STAGE_UAV_BINDINGS];
    memset(uavs, 0, sizeof(uavs));
    _sg_d3d11_OMSetRenderTargetsAndUnorderedAccessViews(_sg.d3d11.ctx, 0, 0, 0,
        0, (UINT)_sg.limits.d3d11_max_unordered_access_views, uavs, 0);
}

#endif /* SOKOL_D3D11 */

/*--- Fragment Storage Images: Public API ------------------------------------*/

SOKOL_API_IMPL bool sg_fragment_storage_supported(void) {
    if (!sg_isvalid()) return false;
    #if defined(SOKOL_VULKAN)
    _sgu_vk_fstore_query();
    return _sgu_vk_fstore_state.supported;
    #elif defined(SOKOL_METAL) || defined(SOKOL_D3D11)
    return true;
    #else
    return false;
    #endif
}

SOKOL_API_IMPL bool sg_fragment_storage_raster_order_supported(void) {
    if (!sg_fragment_storage_supported()) return false;
    #if defined(SOKOL_VULKAN)
    return _sgu_vk_fstore_state.raster_order;
    #elif defined(SOKOL_METAL)
    return _sg.mtl.device.rasterOrderGroupsSupported;
    #else
    return false;
    #endif
}

SOKOL_API_IMPL sg_shader sg_make_shader_fragment_storage(const sg_shader_desc* desc, const sg_fragment_storage_layout_desc* layout) {
    const sg_shader invalid = { SG_INVALID_ID };
    sg_fragment_storage_layout_desc none;
    memset(&none, 0, sizeof(none));
    if (!layout) layout = &none;
    if (!desc || !_sgu_fstore_validate_slots(layout)) return invalid;
    if (layout->num_slots == 0) return sg_make_shader(desc);
    if (desc->compute_func.source || desc->compute_func.bytecode.ptr) {
        _sgu_accel_log("sg_make_shader_fragment_storage: a compute shader has no fragment stage");
        return invalid;
    }
    if (!sg_fragment_storage_supported()) {
        _sgu_accel_log("sg_make_shader_fragment_storage: the backend has no fragment storage images");
        return invalid;
    }
    #if defined(SOKOL_VULKAN)
    if (!_sgu_vk_fstore_validate(desc, layout)) return invalid;
    #elif defined(SOKOL_METAL)
    if (!_sgu_mtl_fstore_validate(desc, layout)) return invalid;
    #elif defined(SOKOL_D3D11)
    if (!_sgu_d3d11_fstore_validate(desc, layout)) return invalid;
    #endif
    _sgu_fstore_prune_shaders();
    if (!_sgu_fstore_reserve_shader()) {
        _sgu_accel_log("sg_make_shader_fragment_storage: out of memory for the shader table");
        return invalid;
    }
    sg_shader shader = sg_make_shader(desc);
    if (shader.id == SG_INVALID_ID) return shader;
    #if defined(SOKOL_VULKAN)
    if (!_sgu_vk_fstore_patch_shader(shader, layout)) {
        sg_destroy_shader(shader);
        return invalid;
    }
    #endif
    _sgu_fstore_shaders.id[_sgu_fstore_shaders.count] = shader.id;
    _sgu_fstore_shaders.layout[_sgu_fstore_shaders.count] = *layout;
    _sgu_fstore_shaders.count++;
    return shader;
}

_SOKOL_PRIVATE bool _sgu_fstore_transition(sg_view image, bool begin) {
    if (!sg_fragment_storage_supported() || _sg.cur_pass.in_pass) return false;
    _sg_image_t* img = 0;
    if (!_sgu_fstore_view(image, &img)) return false;
    #if defined(SOKOL_VULKAN)
    return _sgu_vk_fstore_barrier(img, begin);
    #elif defined(SOKOL_D3D11)
    if (!begin) _sgu_d3d11_fstore_unbind();
    return true;
    #else
    (void)begin;
    return true;
    #endif
}

SOKOL_API_IMPL bool sg_fragment_storage_begin(sg_view image) {
    return _sgu_fstore_transition(image, true);
}

SOKOL_API_IMPL bool sg_fragment_storage_end(sg_view image) {
    return _sgu_fstore_transition(image, false);
}

SOKOL_API_IMPL bool sg_fragment_storage_bind(const sg_fragment_storage_bindings* bindings) {
    if (!bindings || !sg_fragment_storage_supported()) return false;
    if (!_sg.cur_pass.valid || !_sg.cur_pass.in_pass || _sg.cur_pass.is_compute || _sgu_skip_draw()) return false;
    const _sg_pipeline_t* pip = _sg_pipeline_ref_ptr(&_sg.cur_pip);
    if (!pip) return false;
    const _sg_shader_t* shd = _sg_shader_ref_ptr(&pip->cmn.shader);
    if (!shd) return false;
    const sg_fragment_storage_layout_desc* layout = _sgu_fstore_find_layout(shd->slot.id);
    if (!layout) return false;
    _sg_view_t* views[SG_FRAGMENT_STORAGE_MAX_SLOTS];
    for (int i = 0; i < layout->num_slots; i++) {
        views[i] = _sgu_fstore_view(bindings->images[layout->slots[i].slot], 0);
        if (!views[i]) return false;
    }
    #if defined(SOKOL_VULKAN)
    return _sgu_vk_fstore_bind(shd, layout, views);
    #elif defined(SOKOL_METAL)
    return _sgu_mtl_fstore_bind(layout, views);
    #elif defined(SOKOL_D3D11)
    return _sgu_d3d11_fstore_bind(pip, layout, views);
    #else
    (void)views;
    return false;
    #endif
}

SOKOL_API_IMPL void sg_fragment_storage_shutdown(void) {
    free(_sgu_fstore_shaders.id);
    free(_sgu_fstore_shaders.layout);
    memset(&_sgu_fstore_shaders, 0, sizeof(_sgu_fstore_shaders));
    #if defined(SOKOL_VULKAN)
    memset(&_sgu_vk_fstore_state, 0, sizeof(_sgu_vk_fstore_state));
    #endif
}

/*--- Bindless Tables: Common ------------------------------------------------*/

#define _SGU_BINDLESS_MAX_SHADERS (64)
#define _SGU_BINDLESS_MTL_MAX_TEXTURES (1048576)
#define _SGU_BINDLESS_MTL_MAX_SAMPLERS (2048)

#if defined(SOKOL_VULKAN)
typedef struct {
    uint8_t* shadow;
    size_t desc_size;
    uint32_t cached_frame;
    uint32_t cached_dset_bytes;
    VkDeviceSize cached_dbuf_offset;
    bool has_cached;
    bool dirty;
} _sgu_bindless_native_t;

typedef struct {
    VkDescriptorSetLayout dsl[SG_BINDLESS_MAX_SLOTS];
    VkDeviceSize dset_size[SG_BINDLESS_MAX_SLOTS];
    int dsl_count;
} _sgu_bindless_shd_native_t;
#elif defined(SOKOL_METAL)
typedef struct {
    void* encoder;                          /* retained id<MTLArgumentEncoder> */
    void* staging;                          /* retained id<MTLBuffer> */
    void* ring[SG_NUM_INFLIGHT_FRAMES];     /* retained id<MTLBuffer> */
    size_t stride;
    uint32_t generation;
    uint32_t synced_gen[SG_NUM_INFLIGHT_FRAMES];
    uint32_t synced_frame[SG_NUM_INFLIGHT_FRAMES];
    bool synced_valid[SG_NUM_INFLIGHT_FRAMES];
} _sgu_bindless_native_t;

typedef struct { int unused; } _sgu_bindless_shd_native_t;
#else
typedef struct { int unused; } _sgu_bindless_native_t;
typedef struct { int unused; } _sgu_bindless_shd_native_t;
#endif

struct sg_bindless_table_t {
    sg_bindless_kind kind;
    int capacity;
    int high_water;
    uint32_t* entry_ids;    /* sg_view.id for textures, sg_sampler.id for samplers */
    _sgu_bindless_native_t native;
};

static struct {
    uint32_t id[_SGU_BINDLESS_MAX_SHADERS];
    sg_bindless_layout_desc layout[_SGU_BINDLESS_MAX_SHADERS];
    _sgu_bindless_shd_native_t native[_SGU_BINDLESS_MAX_SHADERS];
    int count;
} _sgu_bindless_shaders;

static bool _sgu_bindless_down;

_SOKOL_PRIVATE void _sgu_bindless_free_shd_native(_sgu_bindless_shd_native_t* nat) {
    #if defined(SOKOL_VULKAN)
    for (int i = 0; i < nat->dsl_count; i++) {
        if (!nat->dsl[i]) continue;
        if (sg_isvalid()) {
            _sg_vk_delete_queue_add(_sg_vk_descriptorsetlayout_destructor, (void*)nat->dsl[i]);
        } else if (_sg.vk.dev) {
            vkDestroyDescriptorSetLayout(_sg.vk.dev, nat->dsl[i], 0);
        }
        nat->dsl[i] = 0;
    }
    #endif
    memset(nat, 0, sizeof(*nat));
}

_SOKOL_PRIVATE void _sgu_bindless_prune_shaders(void) {
    int keep = 0;
    for (int i = 0; i < _sgu_bindless_shaders.count; i++) {
        if (!_sg_lookup_shader(_sgu_bindless_shaders.id[i])) {
            _sgu_bindless_free_shd_native(&_sgu_bindless_shaders.native[i]);
            continue;
        }
        if (keep != i) {
            _sgu_bindless_shaders.id[keep] = _sgu_bindless_shaders.id[i];
            _sgu_bindless_shaders.layout[keep] = _sgu_bindless_shaders.layout[i];
            _sgu_bindless_shaders.native[keep] = _sgu_bindless_shaders.native[i];
        }
        keep++;
    }
    _sgu_bindless_shaders.count = keep;
}

_SOKOL_PRIVATE int _sgu_bindless_find_shader(uint32_t shader_id) {
    for (int i = 0; i < _sgu_bindless_shaders.count; i++) {
        if (_sgu_bindless_shaders.id[i] == shader_id) return i;
    }
    return -1;
}

_SOKOL_PRIVATE const sg_bindless_slot_layout* _sgu_bindless_find_slot(int shd_idx, int slot) {
    if (shd_idx < 0) return 0;
    const sg_bindless_layout_desc* layout = &_sgu_bindless_shaders.layout[shd_idx];
    for (int i = 0; i < layout->num_slots; i++) {
        if ((int)layout->slots[i].slot == slot) return &layout->slots[i];
    }
    return 0;
}

_SOKOL_PRIVATE bool _sgu_bindless_validate_slots(const char* fn, const sg_shader_desc* desc, const sg_bindless_layout_desc* layout) {
    if (layout->num_slots < 0 || layout->num_slots > SG_BINDLESS_MAX_SLOTS) {
        _sgu_accel_log("%s: num_slots %d is not in 0..%d", fn, layout->num_slots, SG_BINDLESS_MAX_SLOTS);
        return false;
    }
    const bool is_compute = (desc->compute_func.source != 0 || desc->compute_func.bytecode.ptr != 0);
    for (int i = 0; i < layout->num_slots; i++) {
        const sg_bindless_slot_layout* s = &layout->slots[i];
        if ((int)s->slot >= SG_BINDLESS_MAX_SLOTS) {
            _sgu_accel_log("%s: slot %d is not below %d", fn, (int)s->slot, SG_BINDLESS_MAX_SLOTS);
            return false;
        }
        if ((int)s->kind < (int)SG_BINDLESS_KIND_TEXTURES || (int)s->kind > (int)SG_BINDLESS_KIND_SAMPLERS) {
            _sgu_accel_log("%s: slot %d has invalid kind %d", fn, (int)s->slot, (int)s->kind);
            return false;
        }
        if (is_compute) {
            if (s->stage != SG_SHADERSTAGE_COMPUTE) {
                _sgu_accel_log("%s: slot %d stage must be COMPUTE on a compute shader", fn, (int)s->slot);
                return false;
            }
        } else if (s->stage != SG_SHADERSTAGE_VERTEX && s->stage != SG_SHADERSTAGE_FRAGMENT) {
            _sgu_accel_log("%s: slot %d stage must be VERTEX or FRAGMENT on a render shader", fn, (int)s->slot);
            return false;
        }
        for (int j = 0; j < i; j++) {
            if (layout->slots[j].slot == s->slot) {
                _sgu_accel_log("%s: slot %d is listed twice", fn, (int)s->slot);
                return false;
            }
        }
    }
    return true;
}

_SOKOL_PRIVATE _sg_view_t* _sgu_bindless_tex_view(sg_view id, _sg_image_t** out_img) {
    _sg_view_t* view = _sg_lookup_view(id.id);
    if (!view || view->slot.state != SG_RESOURCESTATE_VALID || view->cmn.type != SG_VIEWTYPE_TEXTURE) return 0;
    _sg_image_t* img = _sg_image_ref_ptr(&view->cmn.img.ref);
    if (!img || img->slot.state != SG_RESOURCESTATE_VALID) return 0;
    if (out_img) *out_img = img;
    return view;
}

_SOKOL_PRIVATE sg_view _sgu_bindless_view_id(uint32_t id) {
    sg_view v;
    v.id = id;
    return v;
}

_SOKOL_PRIVATE _sg_sampler_t* _sgu_bindless_sampler(sg_sampler id) {
    _sg_sampler_t* smp = _sg_lookup_sampler(id.id);
    if (!smp || smp->slot.state != SG_RESOURCESTATE_VALID) return 0;
    return smp;
}

/*--- Bindless Tables: Vulkan ------------------------------------------------*/
#if defined(SOKOL_VULKAN)

static struct {
    bool init;
    VkDevice device;
    bool supported;
    int max_textures;
    int max_samplers;
} _sgu_vk_bindless_state;

_SOKOL_PRIVATE void _sgu_vk_bindless_query(void) {
    if (_sgu_vk_bindless_state.init && _sgu_vk_bindless_state.device == _sg.vk.dev) return;
    memset(&_sgu_vk_bindless_state, 0, sizeof(_sgu_vk_bindless_state));
    if (!_sg.vk.valid || !_sg.vk.dev) return;
    _sgu_vk_bindless_state.init = true;
    _sgu_vk_bindless_state.device = _sg.vk.dev;

    _SG_STRUCT(VkPhysicalDeviceVulkan12Features, v12_feat);
    v12_feat.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES;
    _SG_STRUCT(VkPhysicalDeviceFeatures2, feat);
    feat.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    feat.pNext = &v12_feat;
    vkGetPhysicalDeviceFeatures2(_sg.vk.phys_dev, &feat);
    if (!v12_feat.runtimeDescriptorArray || !v12_feat.descriptorBindingPartiallyBound ||
        !v12_feat.shaderSampledImageArrayNonUniformIndexing) {
        return;
    }

    _SG_STRUCT(VkPhysicalDeviceVulkan12Properties, v12_props);
    v12_props.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_PROPERTIES;
    _SG_STRUCT(VkPhysicalDeviceProperties2, props);
    props.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    props.pNext = &v12_props;
    vkGetPhysicalDeviceProperties2(_sg.vk.phys_dev, &props);

    uint32_t max_tex = props.properties.limits.maxPerStageDescriptorSampledImages;
    if (v12_props.maxPerStageDescriptorUpdateAfterBindSampledImages > max_tex) {
        max_tex = v12_props.maxPerStageDescriptorUpdateAfterBindSampledImages;
    }
    uint32_t max_smp = props.properties.limits.maxPerStageDescriptorSamplers;
    if (v12_props.maxPerStageDescriptorUpdateAfterBindSamplers > max_smp) {
        max_smp = v12_props.maxPerStageDescriptorUpdateAfterBindSamplers;
    }
    if (max_tex > (uint32_t)_SGU_BINDLESS_MTL_MAX_TEXTURES) max_tex = (uint32_t)_SGU_BINDLESS_MTL_MAX_TEXTURES;
    if (max_smp > (uint32_t)_SGU_BINDLESS_MTL_MAX_SAMPLERS) max_smp = (uint32_t)_SGU_BINDLESS_MTL_MAX_SAMPLERS;
    _sgu_vk_bindless_state.max_textures = (int)max_tex;
    _sgu_vk_bindless_state.max_samplers = (int)max_smp;
    _sgu_vk_bindless_state.supported = (max_tex > 0 && max_smp > 0);
}

_SOKOL_PRIVATE int _sgu_vk_bindless_effective_count(const sg_bindless_slot_layout* s) {
    if (s->vk_descriptor_count > 0) return s->vk_descriptor_count;
    const int def = (s->kind == SG_BINDLESS_KIND_TEXTURES)
        ? SG_BINDLESS_DEFAULT_VK_TEXTURE_DESCRIPTORS
        : SG_BINDLESS_DEFAULT_VK_SAMPLER_DESCRIPTORS;
    const int cap = (s->kind == SG_BINDLESS_KIND_TEXTURES)
        ? _sgu_vk_bindless_state.max_textures
        : _sgu_vk_bindless_state.max_samplers;
    return (cap > 0 && def > cap) ? cap : def;
}

_SOKOL_PRIVATE bool _sgu_vk_bindless_validate(const char* fn, const sg_bindless_layout_desc* layout) {
    _sgu_vk_bindless_query();
    for (int i = 0; i < layout->num_slots; i++) {
        const sg_bindless_slot_layout* s = &layout->slots[i];
        const int expected_set = 2 + (int)s->slot;
        if (s->vk_set_n != expected_set || s->vk_binding_n < 0) {
            _sgu_accel_log("%s: slot %d invalid Vulkan set/binding (%d, %d); expected set %d",
                fn, (int)s->slot, s->vk_set_n, s->vk_binding_n, expected_set);
            return false;
        }
        const int max_cap = (s->kind == SG_BINDLESS_KIND_TEXTURES)
            ? _sgu_vk_bindless_state.max_textures
            : _sgu_vk_bindless_state.max_samplers;
        if (s->vk_descriptor_count < 0 || (max_cap > 0 && s->vk_descriptor_count > max_cap)) {
            _sgu_accel_log("%s: slot %d vk_descriptor_count %d out of range 0..%d",
                fn, (int)s->slot, s->vk_descriptor_count, max_cap);
            return false;
        }
    }
    return true;
}

_SOKOL_PRIVATE bool _sgu_vk_bindless_make_table(sg_bindless_table t) {
    const size_t desc_size = (t->kind == SG_BINDLESS_KIND_TEXTURES)
        ? _sg.vk.descriptor_buffer_props.sampledImageDescriptorSize
        : _sg.vk.descriptor_buffer_props.samplerDescriptorSize;
    if (!desc_size || desc_size > _SG_VK_MAX_DESCRIPTOR_DATA_SIZE) return false;
    t->native.desc_size = desc_size;
    t->native.shadow = (uint8_t*)calloc((size_t)t->capacity, desc_size);
    t->native.dirty = true;
    return t->native.shadow != 0;
}

_SOKOL_PRIVATE void _sgu_vk_bindless_destroy_table(sg_bindless_table t) {
    free(t->native.shadow);
    memset(&t->native, 0, sizeof(t->native));
}

_SOKOL_PRIVATE void _sgu_vk_bindless_write_tex(sg_bindless_table t, int index, const _sg_view_t* view) {
    memcpy(t->native.shadow + (size_t)index * t->native.desc_size, view->vk.descriptor_data, t->native.desc_size);
    t->native.dirty = true;
}

_SOKOL_PRIVATE void _sgu_vk_bindless_write_smp(sg_bindless_table t, int index, const _sg_sampler_t* smp) {
    memcpy(t->native.shadow + (size_t)index * t->native.desc_size, smp->vk.descriptor_data, t->native.desc_size);
    t->native.dirty = true;
}

_SOKOL_PRIVATE void _sgu_vk_bindless_clear_entry(sg_bindless_table t, int index) {
    memset(t->native.shadow + (size_t)index * t->native.desc_size, 0, t->native.desc_size);
    t->native.dirty = true;
}

_SOKOL_PRIVATE bool _sgu_vk_bindless_prepare_table(sg_bindless_table t) {
    _sgu_gfx_clean_since_signal = false;
    if (t->kind != SG_BINDLESS_KIND_TEXTURES || t->high_water == 0) return true;
    _sg_vk_acquire_frame_command_buffers();
    VkCommandBuffer cmd = _sg.vk.frame.cmd_buf;
    if (!cmd) return false;
    for (int i = 0; i < t->high_water; i++) {
        if (!t->entry_ids[i]) continue;
        _sg_image_t* img = 0;
        if (!_sgu_bindless_tex_view(_sgu_bindless_view_id(t->entry_ids[i]), &img)) continue;
        const _sg_vk_access_t want = _sg_vk_default_image_access_mask(img);
        if (img->vk.cur_access == want) continue;
        _SG_STRUCT(VkImageMemoryBarrier2, b);
        b.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
        b.srcStageMask = _sg_vk_src_stage_mask(img->vk.cur_access);
        b.srcAccessMask = _sg_vk_src_access_mask(img->vk.cur_access);
        b.dstStageMask = _sg_vk_dst_stage_mask(want);
        b.dstAccessMask = _sg_vk_dst_access_mask(want);
        b.oldLayout = _sg_vk_image_layout(img->vk.cur_access);
        b.newLayout = _sg_vk_image_layout(want);
        b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        b.image = img->vk.img;
        if (_sg_is_depth_or_depth_stencil_format(img->cmn.pixel_format)) {
            b.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
            if (_sg_is_depth_stencil_format(img->cmn.pixel_format)) {
                b.subresourceRange.aspectMask |= VK_IMAGE_ASPECT_STENCIL_BIT;
            }
        } else {
            b.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        }
        b.subresourceRange.levelCount = VK_REMAINING_MIP_LEVELS;
        b.subresourceRange.layerCount = VK_REMAINING_ARRAY_LAYERS;
        _SG_STRUCT(VkDependencyInfo, dep);
        dep.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
        dep.imageMemoryBarrierCount = 1;
        dep.pImageMemoryBarriers = &b;
        vkCmdPipelineBarrier2(cmd, &dep);
        img->vk.cur_access = want;
    }
    return true;
}

/* Rebuilds Set 1 (if accel or fstore has slots) and creates Sets 2..2+max_slot
   (if bindless has slots), then replaces shd->vk.pip_layout in one atomic step. */
_SOKOL_PRIVATE bool _sgu_vk_patch_shader_ext(sg_shader id,
    const sg_accel_layout_desc* accel,
    const sg_fragment_storage_layout_desc* fstore,
    const sg_bindless_layout_desc* bindless,
    _sgu_bindless_shd_native_t* out_bindless) {
    _sg_shader_t* shd = _sg_lookup_shader(id.id);
    if (!shd || shd->slot.state != SG_RESOURCESTATE_VALID) return false;
    VkDevice dev = _sg.vk.dev;

    VkDescriptorSetLayout new_set1 = 0;
    const int accel_n = accel ? accel->num_slots : 0;
    const int fstore_n = fstore ? fstore->num_slots : 0;
    if (accel_n + fstore_n > 0) {
        VkDescriptorSetLayoutBinding entries[SG_MAX_VIEW_BINDSLOTS + SG_MAX_SAMPLER_BINDSLOTS + _SGU_VK_MAX_EXTRA_BINDINGS];
        memset(entries, 0, sizeof(entries));
        uint32_t n = 0;
        for (int i = 0; i < SG_MAX_VIEW_BINDSLOTS; i++) {
            if (shd->cmn.views[i].stage == SG_SHADERSTAGE_NONE) continue;
            VkDescriptorSetLayoutBinding* e = &entries[n++];
            e->binding = shd->vk.view_set1_bnd_n[i];
            e->descriptorCount = 1;
            e->stageFlags = _sg_vk_shader_stage(shd->cmn.views[i].stage);
            e->descriptorType = shd->cmn.views[i].view_type == SG_VIEWTYPE_TEXTURE ? VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE
                : (shd->cmn.views[i].view_type == SG_VIEWTYPE_STORAGEBUFFER ? VK_DESCRIPTOR_TYPE_STORAGE_BUFFER
                : VK_DESCRIPTOR_TYPE_STORAGE_IMAGE);
        }
        for (int i = 0; i < SG_MAX_SAMPLER_BINDSLOTS; i++) {
            if (shd->cmn.samplers[i].stage == SG_SHADERSTAGE_NONE) continue;
            VkDescriptorSetLayoutBinding* e = &entries[n++];
            e->binding = shd->vk.smp_set1_bnd_n[i];
            e->descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER;
            e->descriptorCount = 1;
            e->stageFlags = _sg_vk_shader_stage(shd->cmn.samplers[i].stage);
        }
        for (int i = 0; i < accel_n; i++) {
            VkDescriptorSetLayoutBinding* e = &entries[n++];
            e->binding = (uint32_t)accel->slots[i].vk_binding_n;
            e->descriptorType = VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR;
            e->descriptorCount = 1;
            e->stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
        }
        for (int i = 0; i < fstore_n; i++) {
            VkDescriptorSetLayoutBinding* e = &entries[n++];
            e->binding = (uint32_t)fstore->slots[i].vk_binding_n;
            e->descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
            e->descriptorCount = 1;
            e->stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        }
        _SG_STRUCT(VkDescriptorSetLayoutCreateInfo, dsl_info);
        dsl_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        dsl_info.flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_DESCRIPTOR_BUFFER_BIT_EXT;
        dsl_info.bindingCount = n;
        dsl_info.pBindings = entries;
        if (vkCreateDescriptorSetLayout(dev, &dsl_info, 0, &new_set1) != VK_SUCCESS) {
            _SG_ERROR(VULKAN_CREATE_DESCRIPTOR_SET_LAYOUT_FAILED);
            return false;
        }
    }

    memset(out_bindless, 0, sizeof(*out_bindless));
    int max_bindless_slot = -1;
    if (bindless) {
        for (int i = 0; i < bindless->num_slots; i++) {
            if ((int)bindless->slots[i].slot > max_bindless_slot) {
                max_bindless_slot = (int)bindless->slots[i].slot;
            }
        }
    }
    const int extra_sets = max_bindless_slot + 1;
    for (int s = 0; s < extra_sets; s++) {
        const sg_bindless_slot_layout* found = 0;
        for (int i = 0; i < bindless->num_slots; i++) {
            if ((int)bindless->slots[i].slot == s) {
                found = &bindless->slots[i];
                break;
            }
        }
        _SG_STRUCT(VkDescriptorSetLayoutBinding, bnd);
        _SG_STRUCT(VkDescriptorSetLayoutBindingFlagsCreateInfo, flags_info);
        VkDescriptorBindingFlags bnd_flags = VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT;
        _SG_STRUCT(VkDescriptorSetLayoutCreateInfo, dsl_info);
        dsl_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        dsl_info.flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_DESCRIPTOR_BUFFER_BIT_EXT;
        if (found) {
            bnd.binding = (uint32_t)found->vk_binding_n;
            bnd.descriptorType = (found->kind == SG_BINDLESS_KIND_TEXTURES)
                ? VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE
                : VK_DESCRIPTOR_TYPE_SAMPLER;
            bnd.descriptorCount = (uint32_t)_sgu_vk_bindless_effective_count(found);
            bnd.stageFlags = _sg_vk_shader_stage(found->stage);
            flags_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO;
            flags_info.bindingCount = 1;
            flags_info.pBindingFlags = &bnd_flags;
            dsl_info.pNext = &flags_info;
            dsl_info.bindingCount = 1;
            dsl_info.pBindings = &bnd;
        }
        if (vkCreateDescriptorSetLayout(dev, &dsl_info, 0, &out_bindless->dsl[s]) != VK_SUCCESS) {
            _SG_ERROR(VULKAN_CREATE_DESCRIPTOR_SET_LAYOUT_FAILED);
            for (int k = 0; k < s; k++) vkDestroyDescriptorSetLayout(dev, out_bindless->dsl[k], 0);
            if (new_set1) vkDestroyDescriptorSetLayout(dev, new_set1, 0);
            memset(out_bindless, 0, sizeof(*out_bindless));
            return false;
        }
        _sg.vk.ext.get_descriptor_set_layout_size(dev, out_bindless->dsl[s], &out_bindless->dset_size[s]);
        out_bindless->dsl_count = s + 1;
    }

    VkDescriptorSetLayout set_layouts[2 + SG_BINDLESS_MAX_SLOTS];
    set_layouts[0] = shd->vk.ub_dsl;
    set_layouts[1] = new_set1 ? new_set1 : shd->vk.view_smp_dsl;
    for (int s = 0; s < extra_sets; s++) {
        set_layouts[2 + s] = out_bindless->dsl[s];
    }
    _SG_STRUCT(VkPipelineLayoutCreateInfo, pl_info);
    pl_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pl_info.setLayoutCount = (uint32_t)(2 + extra_sets);
    pl_info.pSetLayouts = set_layouts;
    VkPipelineLayout pipeline_layout = 0;
    if (vkCreatePipelineLayout(dev, &pl_info, 0, &pipeline_layout) != VK_SUCCESS) {
        _SG_ERROR(VULKAN_CREATE_PIPELINE_LAYOUT_FAILED);
        for (int s = 0; s < extra_sets; s++) vkDestroyDescriptorSetLayout(dev, out_bindless->dsl[s], 0);
        if (new_set1) vkDestroyDescriptorSetLayout(dev, new_set1, 0);
        memset(out_bindless, 0, sizeof(*out_bindless));
        return false;
    }

    vkDestroyPipelineLayout(dev, shd->vk.pip_layout, 0);
    shd->vk.pip_layout = pipeline_layout;
    if (new_set1) {
        vkDestroyDescriptorSetLayout(dev, shd->vk.view_smp_dsl, 0);
        shd->vk.view_smp_dsl = new_set1;
        _sg.vk.ext.get_descriptor_set_layout_size(dev, new_set1, &shd->vk.view_smp_dset_size);
        for (int i = 0; i < SG_MAX_VIEW_BINDSLOTS; i++) {
            if (shd->cmn.views[i].stage == SG_SHADERSTAGE_NONE) continue;
            VkDeviceSize offset = 0;
            _sg.vk.ext.get_descriptor_set_layout_binding_offset(dev, new_set1, shd->vk.view_set1_bnd_n[i], &offset);
            shd->vk.view_dset_offsets[i] = (uint16_t)offset;
        }
        for (int i = 0; i < SG_MAX_SAMPLER_BINDSLOTS; i++) {
            if (shd->cmn.samplers[i].stage == SG_SHADERSTAGE_NONE) continue;
            VkDeviceSize offset = 0;
            _sg.vk.ext.get_descriptor_set_layout_binding_offset(dev, new_set1, shd->vk.smp_set1_bnd_n[i], &offset);
            shd->vk.smp_dset_offsets[i] = (uint16_t)offset;
        }
    }
    return true;
}

_SOKOL_PRIVATE bool _sgu_vk_bindless_bind(sg_bindless_table t, int slot) {
    const _sg_pipeline_t* pip = _sg_pipeline_ref_ptr(&_sg.cur_pip);
    if (!pip || _sgu_skip_draw()) return false;
    const _sg_shader_t* shd = _sg_shader_ref_ptr(&pip->cmn.shader);
    if (!shd || !_sg.vk.bind.cur_mem_ptr || _sg.vk.bind.overflown) return false;
    const int shd_idx = _sgu_bindless_find_shader(shd->slot.id);
    const sg_bindless_slot_layout* sl = _sgu_bindless_find_slot(shd_idx, slot);
    if (!sl || sl->kind != t->kind) return false;
    const _sgu_bindless_shd_native_t* snat = &_sgu_bindless_shaders.native[shd_idx];
    if (slot >= snat->dsl_count || !snat->dsl[slot]) return false;

    const VkDeviceSize dset_size = snat->dset_size[slot];
    if (!dset_size || dset_size > UINT32_MAX) return false;
    VkDeviceSize binding_offset = 0;
    _sg.vk.ext.get_descriptor_set_layout_binding_offset(
        _sg.vk.dev, snat->dsl[slot], (uint32_t)sl->vk_binding_n, &binding_offset);

    VkDeviceSize dbuf_offset = 0;
    if (!t->native.dirty && t->native.has_cached &&
        t->native.cached_frame == _sg.frame_index &&
        t->native.cached_dset_bytes >= (uint32_t)dset_size) {
        dbuf_offset = t->native.cached_dbuf_offset;
    } else {
        dbuf_offset = _sg_vk_shared_buffer_alloc(&_sg.vk.bind, (uint32_t)dset_size);
        if (_sg.vk.bind.overflown) {
            _SG_ERROR(VULKAN_DESCRIPTOR_BUFFER_OVERFLOW);
            return false;
        }
        uint8_t* dst = _sg_vk_shared_buffer_ptr(&_sg.vk.bind, dbuf_offset);
        const size_t max_avail = dset_size > binding_offset ? (size_t)(dset_size - binding_offset) : 0;
        size_t copy_bytes = (size_t)t->high_water * t->native.desc_size;
        if (copy_bytes > max_avail) copy_bytes = max_avail;
        if (binding_offset > 0) memset(dst, 0, (size_t)binding_offset);
        if (copy_bytes > 0) memcpy(dst + binding_offset, t->native.shadow, copy_bytes);
        if ((size_t)binding_offset + copy_bytes < (size_t)dset_size) {
            memset(dst + binding_offset + copy_bytes, 0, (size_t)dset_size - ((size_t)binding_offset + copy_bytes));
        }
        t->native.cached_frame = _sg.frame_index;
        t->native.cached_dset_bytes = (uint32_t)dset_size;
        t->native.cached_dbuf_offset = dbuf_offset;
        t->native.has_cached = true;
        t->native.dirty = false;
    }

    const uint32_t dbuf_index = 0;
    const VkPipelineBindPoint bp = _sg.cur_pass.is_compute ? VK_PIPELINE_BIND_POINT_COMPUTE : VK_PIPELINE_BIND_POINT_GRAPHICS;
    _sg.vk.ext.cmd_set_descriptor_buffer_offsets(
        _sg.vk.frame.cmd_buf, bp, shd->vk.pip_layout, (uint32_t)sl->vk_set_n, 1, &dbuf_index, &dbuf_offset);
    return true;
}

#endif /* SOKOL_VULKAN */

/*--- Bindless Tables: Metal -------------------------------------------------*/
#if defined(SOKOL_METAL)

_SOKOL_PRIVATE bool _sgu_mtl_bindless_supported(void) {
    if (!_sg.mtl.device) return false;
    if (@available(macOS 12.0, iOS 15.0, *)) {
        return [_sg.mtl.device argumentBuffersSupport] == MTLArgumentBuffersTier2;
    }
    return false;
}

_SOKOL_PRIVATE bool _sgu_mtl_bindless_validate(const char* fn, const sg_shader_desc* desc,
    const sg_accel_layout_desc* opt_accel, const sg_bindless_layout_desc* layout) {
    for (int i = 0; i < layout->num_slots; i++) {
        const sg_bindless_slot_layout* s = &layout->slots[i];
        const int n = s->msl_buffer_n;
        const int max_n = (s->stage == SG_SHADERSTAGE_VERTEX)
            ? (_SG_MTL_MAX_STAGE_UB_SBUF_BINDINGS - 1)
            : _SGU_MTL_MAX_BUFFER_N;
        if (n < SG_MAX_UNIFORMBLOCK_BINDSLOTS || n > max_n) {
            _sgu_accel_log("%s: slot %d msl_buffer_n %d is not in %d..%d",
                fn, (int)s->slot, n, SG_MAX_UNIFORMBLOCK_BINDSLOTS, max_n);
            return false;
        }
        for (int j = 0; j < i; j++) {
            if (layout->slots[j].stage == s->stage && layout->slots[j].msl_buffer_n == n) {
                _sgu_accel_log("%s: slots %d and %d share msl_buffer_n %d on stage %d",
                    fn, (int)layout->slots[j].slot, (int)s->slot, n, (int)s->stage);
                return false;
            }
        }
        for (int j = 0; j < SG_MAX_UNIFORMBLOCK_BINDSLOTS; j++) {
            const sg_shader_uniform_block* ub = &desc->uniform_blocks[j];
            if (ub->stage == s->stage && ub->msl_buffer_n == n) {
                _sgu_accel_log("%s: slot %d msl_buffer_n %d collides with uniform block %d",
                    fn, (int)s->slot, n, j);
                return false;
            }
        }
        for (int j = 0; j < SG_MAX_VIEW_BINDSLOTS; j++) {
            const sg_shader_storage_buffer_view* sbuf = &desc->views[j].storage_buffer;
            if (sbuf->stage == s->stage && sbuf->msl_buffer_n == n) {
                _sgu_accel_log("%s: slot %d msl_buffer_n %d collides with storage buffer view %d",
                    fn, (int)s->slot, n, j);
                return false;
            }
        }
        if (opt_accel && s->stage == SG_SHADERSTAGE_COMPUTE) {
            for (int j = 0; j < opt_accel->num_slots; j++) {
                if (opt_accel->slots[j].msl_buffer_n == n) {
                    _sgu_accel_log("%s: bindless slot %d msl_buffer_n %d collides with accel slot %d",
                        fn, (int)s->slot, n, (int)opt_accel->slots[j].slot);
                    return false;
                }
            }
        }
    }
    return true;
}

_SOKOL_PRIVATE bool _sgu_mtl_bindless_make_table(sg_bindless_table t, const char* label) {
    if (@available(macOS 12.0, iOS 15.0, *)) @autoreleasepool {
        _sgu_mtl_accel_collect(false);
        MTLArgumentDescriptor* arg = [MTLArgumentDescriptor argumentDescriptor];
        arg.index = 0;
        arg.dataType = (t->kind == SG_BINDLESS_KIND_TEXTURES) ? MTLDataTypeTexture : MTLDataTypeSampler;
        arg.access = MTLBindingAccessReadOnly;
        arg.arrayLength = 0;
        if (t->kind == SG_BINDLESS_KIND_TEXTURES) {
            arg.textureType = MTLTextureType2D;
        }
        id<MTLArgumentEncoder> enc = [_sg.mtl.device newArgumentEncoderWithArguments:@[arg]];
        if (nil == enc) return false;
        const size_t stride = (size_t)[enc encodedLength];
        if (stride == 0) {
            _SGU_MTL_DROP(enc);
            return false;
        }
        NSUInteger total_bytes = (NSUInteger)(stride * (size_t)t->capacity);
        if (total_bytes < 16u) total_bytes = 16u;
        id<MTLBuffer> staging = [_sg.mtl.device newBufferWithLength:total_bytes options:MTLResourceStorageModeShared];
        if (nil == staging) {
            _SGU_MTL_DROP(enc);
            return false;
        }
        memset([staging contents], 0, total_bytes);
        t->native.encoder = _SGU_MTL_RETAIN(enc);
        _SGU_MTL_DROP(enc);
        t->native.staging = _SGU_MTL_RETAIN(staging);
        _SGU_MTL_DROP(staging);
        t->native.stride = stride;
        t->native.generation = 1;
        for (int i = 0; i < SG_NUM_INFLIGHT_FRAMES; i++) {
            id<MTLBuffer> rbuf = [_sg.mtl.device newBufferWithLength:total_bytes options:MTLResourceStorageModeShared];
            if (nil == rbuf) return false;
            memset([rbuf contents], 0, total_bytes);
            #if defined(SOKOL_DEBUG)
            if (label) rbuf.label = [NSString stringWithUTF8String:label];
            #else
            (void)label;
            #endif
            t->native.ring[i] = _SGU_MTL_RETAIN(rbuf);
            _SGU_MTL_DROP(rbuf);
        }
        return true;
    }
    (void)t; (void)label;
    return false;
}

_SOKOL_PRIVATE void _sgu_mtl_bindless_destroy_table(sg_bindless_table t) {
    _sgu_mtl_accel_collect(false);
    _sgu_mtl_accel_defer(t->native.encoder);
    _sgu_mtl_accel_defer(t->native.staging);
    for (int i = 0; i < SG_NUM_INFLIGHT_FRAMES; i++) {
        _sgu_mtl_accel_defer(t->native.ring[i]);
    }
    memset(&t->native, 0, sizeof(t->native));
}

_SOKOL_PRIVATE void _sgu_mtl_bindless_write_tex(sg_bindless_table t, int index, const _sg_view_t* view, const _sg_image_t* img) {
    if (@available(macOS 12.0, iOS 15.0, *)) {
        id<MTLArgumentEncoder> enc = _SGU_MTL_OBJ(id<MTLArgumentEncoder>, t->native.encoder);
        id<MTLBuffer> staging = _SGU_MTL_OBJ(id<MTLBuffer>, t->native.staging);
        id<MTLTexture> tex = _sg_mtl_id(view->mtl.tex_view[img->cmn.active_slot]);
        [enc setArgumentBuffer:staging startOffset:0 arrayElement:(NSUInteger)index];
        [enc setTexture:tex atIndex:0];
        t->native.generation++;
        if (t->native.generation == 0) t->native.generation = 1;
    }
}

_SOKOL_PRIVATE void _sgu_mtl_bindless_write_smp(sg_bindless_table t, int index, const _sg_sampler_t* smp) {
    if (@available(macOS 12.0, iOS 15.0, *)) {
        id<MTLArgumentEncoder> enc = _SGU_MTL_OBJ(id<MTLArgumentEncoder>, t->native.encoder);
        id<MTLBuffer> staging = _SGU_MTL_OBJ(id<MTLBuffer>, t->native.staging);
        id<MTLSamplerState> mtl_smp = _sg_mtl_id(smp->mtl.sampler_state);
        [enc setArgumentBuffer:staging startOffset:0 arrayElement:(NSUInteger)index];
        [enc setSamplerState:mtl_smp atIndex:0];
        t->native.generation++;
        if (t->native.generation == 0) t->native.generation = 1;
    }
}

_SOKOL_PRIVATE void _sgu_mtl_bindless_clear_entry(sg_bindless_table t, int index) {
    if (@available(macOS 12.0, iOS 15.0, *)) {
        id<MTLBuffer> staging = _SGU_MTL_OBJ(id<MTLBuffer>, t->native.staging);
        uint8_t* ptr = (uint8_t*)[staging contents];
        memset(ptr + (size_t)index * t->native.stride, 0, t->native.stride);
        t->native.generation++;
        if (t->native.generation == 0) t->native.generation = 1;
    }
}

_SOKOL_PRIVATE bool _sgu_mtl_bindless_bind(sg_bindless_table t, int slot) {
    if (@available(macOS 12.0, iOS 15.0, *)) {
        const _sg_pipeline_t* pip = _sg_pipeline_ref_ptr(&_sg.cur_pip);
        if (!pip) return false;
        const _sg_shader_t* shd = _sg_shader_ref_ptr(&pip->cmn.shader);
        if (!shd) return false;
        const int shd_idx = _sgu_bindless_find_shader(shd->slot.id);
        const sg_bindless_slot_layout* sl = _sgu_bindless_find_slot(shd_idx, slot);
        if (!sl || sl->kind != t->kind || sl->msl_buffer_n < 0) return false;
        if (_sg.cur_pass.is_compute != (sl->stage == SG_SHADERSTAGE_COMPUTE)) return false;

        _sgu_mtl_accel_collect(false);
        const uint32_t ring_idx = _sg.mtl.cur_frame_rotate_index;
        id<MTLBuffer> staging = _SGU_MTL_OBJ(id<MTLBuffer>, t->native.staging);
        id<MTLBuffer> arg_buf = _SGU_MTL_OBJ(id<MTLBuffer>, t->native.ring[ring_idx]);
        if (!t->native.synced_valid[ring_idx] || t->native.synced_gen[ring_idx] != t->native.generation) {
            if (t->native.synced_valid[ring_idx] && t->native.synced_frame[ring_idx] == _sg.frame_index) {
                /* Table mutated mid-frame after an earlier bind: allocate a new buffer so prior draws stay intact. */
                id<MTLBuffer> fresh = [_sg.mtl.device newBufferWithLength:staging.length options:MTLResourceStorageModeShared];
                if (nil == fresh) return false;
                _sgu_mtl_accel_defer(t->native.ring[ring_idx]);
                t->native.ring[ring_idx] = _SGU_MTL_RETAIN(fresh);
                _SGU_MTL_DROP(fresh);
                arg_buf = _SGU_MTL_OBJ(id<MTLBuffer>, t->native.ring[ring_idx]);
                memcpy([arg_buf contents], [staging contents], staging.length);
            } else {
                const size_t active_bytes = (size_t)t->high_water * t->native.stride;
                if (active_bytes > 0) {
                    memcpy([arg_buf contents], [staging contents], active_bytes);
                }
            }
            t->native.synced_gen[ring_idx] = t->native.generation;
            t->native.synced_valid[ring_idx] = true;
        }
        t->native.synced_frame[ring_idx] = _sg.frame_index;

        const NSUInteger buf_n = (NSUInteger)sl->msl_buffer_n;
        if (sl->stage == SG_SHADERSTAGE_COMPUTE) {
            id<MTLComputeCommandEncoder> enc = _sg.mtl.compute_cmd_encoder;
            if (nil == enc) return false;
            [enc setBuffer:arg_buf offset:0 atIndex:buf_n];
            memset(&_sg.mtl.cache.cur_csbufs[buf_n], 0, sizeof(_sg.mtl.cache.cur_csbufs[buf_n]));
            if (t->kind == SG_BINDLESS_KIND_TEXTURES && t->high_water > 0) {
                #if __has_feature(objc_arc)
                __unsafe_unretained id<MTLResource> batch[64];
                #else
                id<MTLResource> batch[64];
                #endif
                NSUInteger count = 0;
                for (int i = 0; i < t->high_water; i++) {
                    if (!t->entry_ids[i]) continue;
                    _sg_image_t* img = 0;
                    _sg_view_t* view = _sgu_bindless_tex_view(_sgu_bindless_view_id(t->entry_ids[i]), &img);
                    if (!view) continue;
                    id<MTLResource> res = _sg_mtl_id(view->mtl.tex_view[img->cmn.active_slot]);
                    if (nil == res) continue;
                    batch[count++] = res;
                    if (count == 64u) {
                        [enc useResources:batch count:count usage:MTLResourceUsageRead];
                        count = 0;
                    }
                }
                if (count > 0) [enc useResources:batch count:count usage:MTLResourceUsageRead];
            }
        } else {
            id<MTLRenderCommandEncoder> enc = _sg.mtl.render_cmd_encoder;
            if (nil == enc || _sgu_skip_draw()) return false;
            const MTLRenderStages mtl_stage = (sl->stage == SG_SHADERSTAGE_VERTEX) ? MTLRenderStageVertex : MTLRenderStageFragment;
            if (sl->stage == SG_SHADERSTAGE_VERTEX) {
                [enc setVertexBuffer:arg_buf offset:0 atIndex:buf_n];
                memset(&_sg.mtl.cache.cur_vsbufs[buf_n], 0, sizeof(_sg.mtl.cache.cur_vsbufs[buf_n]));
            } else {
                [enc setFragmentBuffer:arg_buf offset:0 atIndex:buf_n];
                memset(&_sg.mtl.cache.cur_fsbufs[buf_n], 0, sizeof(_sg.mtl.cache.cur_fsbufs[buf_n]));
            }
            if (t->kind == SG_BINDLESS_KIND_TEXTURES && t->high_water > 0) {
                #if __has_feature(objc_arc)
                __unsafe_unretained id<MTLResource> batch[64];
                #else
                id<MTLResource> batch[64];
                #endif
                NSUInteger count = 0;
                for (int i = 0; i < t->high_water; i++) {
                    if (!t->entry_ids[i]) continue;
                    _sg_image_t* img = 0;
                    _sg_view_t* view = _sgu_bindless_tex_view(_sgu_bindless_view_id(t->entry_ids[i]), &img);
                    if (!view) continue;
                    id<MTLResource> res = _sg_mtl_id(view->mtl.tex_view[img->cmn.active_slot]);
                    if (nil == res) continue;
                    batch[count++] = res;
                    if (count == 64u) {
                        [enc useResources:batch count:count usage:MTLResourceUsageRead stages:mtl_stage];
                        count = 0;
                    }
                }
                if (count > 0) [enc useResources:batch count:count usage:MTLResourceUsageRead stages:mtl_stage];
            }
        }
        return true;
    }
    (void)t; (void)slot;
    return false;
}

#endif /* SOKOL_METAL */

/*--- Bindless Tables: Public API --------------------------------------------*/

SOKOL_API_IMPL bool sg_bindless_supported(void) {
    if (!sg_isvalid()) return false;
    #if defined(SOKOL_VULKAN)
    _sgu_vk_bindless_query();
    return _sgu_vk_bindless_state.supported;
    #elif defined(SOKOL_METAL)
    return _sgu_mtl_bindless_supported();
    #else
    return false;
    #endif
}

SOKOL_API_IMPL int sg_bindless_max_capacity(sg_bindless_kind kind) {
    if ((int)kind < (int)SG_BINDLESS_KIND_TEXTURES || (int)kind > (int)SG_BINDLESS_KIND_SAMPLERS) return 0;
    if (!sg_bindless_supported()) return 0;
    #if defined(SOKOL_VULKAN)
    return (kind == SG_BINDLESS_KIND_TEXTURES) ? _sgu_vk_bindless_state.max_textures : _sgu_vk_bindless_state.max_samplers;
    #elif defined(SOKOL_METAL)
    return (kind == SG_BINDLESS_KIND_TEXTURES) ? _SGU_BINDLESS_MTL_MAX_TEXTURES : _SGU_BINDLESS_MTL_MAX_SAMPLERS;
    #else
    return 0;
    #endif
}

SOKOL_API_IMPL sg_bindless_table sg_make_bindless_table(const sg_bindless_table_desc* desc) {
    if (!desc || !sg_bindless_supported()) return NULL;
    const int max_cap = sg_bindless_max_capacity(desc->kind);
    if (desc->capacity < 1 || desc->capacity > max_cap) return NULL;
    sg_bindless_table t = (sg_bindless_table)calloc(1, sizeof(*t));
    if (!t) return NULL;
    t->kind = desc->kind;
    t->capacity = desc->capacity;
    t->entry_ids = (uint32_t*)calloc((size_t)desc->capacity, sizeof(uint32_t));
    if (!t->entry_ids) { free(t); return NULL; }
    bool ok = false;
    #if defined(SOKOL_VULKAN)
    (void)desc->label;
    ok = _sgu_vk_bindless_make_table(t);
    #elif defined(SOKOL_METAL)
    ok = _sgu_mtl_bindless_make_table(t, desc->label);
    #endif
    if (!ok) {
        free(t->entry_ids);
        free(t);
        return NULL;
    }
    _sgu_bindless_down = false;
    return t;
}

SOKOL_API_IMPL void sg_destroy_bindless_table(sg_bindless_table table) {
    if (!table || _sgu_bindless_down) return;
    #if defined(SOKOL_VULKAN)
    _sgu_vk_bindless_destroy_table(table);
    #elif defined(SOKOL_METAL)
    _sgu_mtl_bindless_destroy_table(table);
    #endif
    free(table->entry_ids);
    free(table);
}

SOKOL_API_IMPL bool sg_bindless_set_texture(sg_bindless_table table, int index, sg_view tex_view) {
    if (!table || _sgu_bindless_down || table->kind != SG_BINDLESS_KIND_TEXTURES) return false;
    if (index < 0 || index >= table->capacity) return false;
    _sg_image_t* img = 0;
    _sg_view_t* view = _sgu_bindless_tex_view(tex_view, &img);
    if (!view) return false;
    table->entry_ids[index] = tex_view.id;
    if (index + 1 > table->high_water) table->high_water = index + 1;
    #if defined(SOKOL_VULKAN)
    (void)img;
    _sgu_vk_bindless_write_tex(table, index, view);
    #elif defined(SOKOL_METAL)
    _sgu_mtl_bindless_write_tex(table, index, view, img);
    #endif
    return true;
}

SOKOL_API_IMPL bool sg_bindless_set_sampler(sg_bindless_table table, int index, sg_sampler smp) {
    if (!table || _sgu_bindless_down || table->kind != SG_BINDLESS_KIND_SAMPLERS) return false;
    if (index < 0 || index >= table->capacity) return false;
    _sg_sampler_t* s = _sgu_bindless_sampler(smp);
    if (!s) return false;
    table->entry_ids[index] = smp.id;
    if (index + 1 > table->high_water) table->high_water = index + 1;
    #if defined(SOKOL_VULKAN)
    _sgu_vk_bindless_write_smp(table, index, s);
    #elif defined(SOKOL_METAL)
    _sgu_mtl_bindless_write_smp(table, index, s);
    #endif
    return true;
}

SOKOL_API_IMPL bool sg_bindless_clear_entry(sg_bindless_table table, int index) {
    if (!table || _sgu_bindless_down || index < 0 || index >= table->capacity) return false;
    table->entry_ids[index] = 0;
    while (table->high_water > 0 && table->entry_ids[table->high_water - 1] == 0) {
        table->high_water--;
    }
    #if defined(SOKOL_VULKAN)
    _sgu_vk_bindless_clear_entry(table, index);
    #elif defined(SOKOL_METAL)
    _sgu_mtl_bindless_clear_entry(table, index);
    #endif
    return true;
}

SOKOL_API_IMPL bool sg_bindless_prepare_table(sg_bindless_table table) {
    if (!table || _sgu_bindless_down || !sg_bindless_supported() || _sg.cur_pass.in_pass) return false;
    #if defined(SOKOL_VULKAN)
    return _sgu_vk_bindless_prepare_table(table);
    #else
    return true;
    #endif
}

SOKOL_API_IMPL sg_shader sg_make_shader_ext(const sg_shader_desc* desc, const sg_shader_ext_desc* ext) {
    const sg_shader invalid = { SG_INVALID_ID };
    if (!desc) return invalid;
    if (!ext) return sg_make_shader(desc);

    const sg_accel_layout_desc* accel = (ext->accel && ext->accel->num_slots > 0) ? ext->accel : 0;
    const sg_fragment_storage_layout_desc* fstore = (ext->fragment_storage && ext->fragment_storage->num_slots > 0) ? ext->fragment_storage : 0;
    const sg_bindless_layout_desc* bindless = (ext->bindless && ext->bindless->num_slots > 0) ? ext->bindless : 0;

    if (ext->accel && !_sgu_accel_validate_slots(ext->accel)) return invalid;
    if (ext->fragment_storage && !_sgu_fstore_validate_slots(ext->fragment_storage)) return invalid;
    if (ext->bindless && !_sgu_bindless_validate_slots("sg_make_shader_ext", desc, ext->bindless)) return invalid;
    if (!accel && !fstore && !bindless) return sg_make_shader(desc);

    const bool is_compute = (desc->compute_func.source != 0 || desc->compute_func.bytecode.ptr != 0);
    if (accel && !is_compute) {
        _sgu_accel_log("sg_make_shader_ext: acceleration structures require a compute shader");
        return invalid;
    }
    if (fstore && is_compute) {
        _sgu_accel_log("sg_make_shader_ext: fragment storage images require a render shader");
        return invalid;
    }
    if (accel && !sg_ray_query_supported()) return invalid;
    if (fstore && !sg_fragment_storage_supported()) return invalid;
    if (bindless && !sg_bindless_supported()) {
        _sgu_accel_log("sg_make_shader_ext: bindless tables are not supported on this backend/device");
        return invalid;
    }

    #if defined(SOKOL_VULKAN)
    if (accel && !_sgu_vk_accel_validate("sg_make_shader_ext", desc, accel)) return invalid;
    if (fstore && !_sgu_vk_fstore_validate(desc, fstore)) return invalid;
    if (bindless && !_sgu_vk_bindless_validate("sg_make_shader_ext", bindless)) return invalid;
    #elif defined(SOKOL_METAL)
    if (accel && !_sgu_mtl_accel_validate(desc, accel)) return invalid;
    if (fstore && !_sgu_mtl_fstore_validate(desc, fstore)) return invalid;
    if (bindless && !_sgu_mtl_bindless_validate("sg_make_shader_ext", desc, accel, bindless)) return invalid;
    #elif defined(SOKOL_D3D11)
    if (fstore && !_sgu_d3d11_fstore_validate(desc, fstore)) return invalid;
    #endif

    if (accel) {
        _sgu_accel_prune_shaders();
        if (_sgu_accel_shaders.count >= _SGU_ACCEL_MAX_SHADERS) return invalid;
    }
    if (fstore) {
        _sgu_fstore_prune_shaders();
        if (!_sgu_fstore_reserve_shader()) return invalid;
    }
    if (bindless) {
        _sgu_bindless_prune_shaders();
        if (_sgu_bindless_shaders.count >= _SGU_BINDLESS_MAX_SHADERS) return invalid;
    }

    sg_shader shader = sg_make_shader(desc);
    if (shader.id == SG_INVALID_ID) return shader;

    _sgu_bindless_shd_native_t bnat;
    memset(&bnat, 0, sizeof(bnat));
    #if defined(SOKOL_VULKAN)
    if (!_sgu_vk_patch_shader_ext(shader, accel, fstore, bindless, &bnat)) {
        sg_destroy_shader(shader);
        return invalid;
    }
    #endif

    if (accel) {
        _sgu_accel_shaders.id[_sgu_accel_shaders.count] = shader.id;
        _sgu_accel_shaders.layout[_sgu_accel_shaders.count] = *accel;
        _sgu_accel_shaders.count++;
    }
    if (fstore) {
        _sgu_fstore_shaders.id[_sgu_fstore_shaders.count] = shader.id;
        _sgu_fstore_shaders.layout[_sgu_fstore_shaders.count] = *fstore;
        _sgu_fstore_shaders.count++;
    }
    if (bindless) {
        _sgu_bindless_shaders.id[_sgu_bindless_shaders.count] = shader.id;
        _sgu_bindless_shaders.layout[_sgu_bindless_shaders.count] = *bindless;
        _sgu_bindless_shaders.native[_sgu_bindless_shaders.count] = bnat;
        _sgu_bindless_shaders.count++;
    }
    return shader;
}

SOKOL_API_IMPL sg_shader sg_make_shader_bindless(const sg_shader_desc* desc, const sg_bindless_layout_desc* layout) {
    sg_shader_ext_desc ext;
    memset(&ext, 0, sizeof(ext));
    ext.bindless = layout;
    return sg_make_shader_ext(desc, &ext);
}

SOKOL_API_IMPL bool sg_bindless_bind(sg_bindless_table table, int slot) {
    if (!table || _sgu_bindless_down || slot < 0 || slot >= SG_BINDLESS_MAX_SLOTS || !sg_bindless_supported()) return false;
    if (!_sg.cur_pass.valid || !_sg.cur_pass.in_pass) return false;
    #if defined(SOKOL_VULKAN)
    return _sgu_vk_bindless_bind(table, slot);
    #elif defined(SOKOL_METAL)
    return _sgu_mtl_bindless_bind(table, slot);
    #else
    return false;
    #endif
}

SOKOL_API_IMPL void sg_bindless_shutdown(void) {
    for (int i = 0; i < _sgu_bindless_shaders.count; i++) {
        _sgu_bindless_free_shd_native(&_sgu_bindless_shaders.native[i]);
    }
    memset(&_sgu_bindless_shaders, 0, sizeof(_sgu_bindless_shaders));
    #if defined(SOKOL_VULKAN)
    memset(&_sgu_vk_bindless_state, 0, sizeof(_sgu_vk_bindless_state));
    #endif
    _sgu_bindless_down = true;
}

/*-- ASYNC COMPUTE QUEUE -----------------------------------------------------*/

#if defined(SOKOL_METAL)
typedef struct _sgu_async_compute_mtl_state {
    bool initialized;
    bool supported;
    bool in_pass;
    id<MTLCommandQueue> queue;
    id<MTLEvent> event;      /* signaled by the async queue only */
    id<MTLEvent> gfx_event;  /* signaled by the graphics queue only */
    id<MTLCommandBuffer> cmd_buffer;
    /* Consecutive async passes share one encoder: opening one costs several
       microseconds, and Viagara opens hundreds a frame. It stays open between
       passes until the buffer commits, waits on an event, or the uniform
       buffer rotates. Each reuse begins with a full memory barrier, so a pass
       sees the writes of the one before as it would across encoders. */
    id<MTLComputeCommandEncoder> encoder;
    uint32_t encoder_rotate_index;
    /* Sokol's Metal binding cache for encoder, carried from one async pass to
       the next, so a pass that uses the previous pass's pipeline or buffers
       does not bind them again. encoder_cache_valid also means the uniform
       buffers are bound on encoder. A new encoder starts invalid. */
    unsigned char encoder_cache[sizeof(_sg.mtl.cache)];
    bool encoder_cache_valid;
    id<MTLComputeCommandEncoder> saved_encoder;
    /* Sokol keeps cur_pass anonymous; preserve its bytes without a second layout. */
    unsigned char saved_pass[sizeof(_sg.cur_pass)];
    _sg_pipeline_ref_t saved_pip;
    uint64_t next_token;
    uint64_t next_gfx_token;
    uint64_t pending_gfx_wait;
    /* The graphics buffer that holds signals not yet submitted. Compared by
       address only; a new buffer means the old one was committed. */
    const void* gfx_signal_cmd_buffer;
    /* Async buffers held back until graphics commits, in queue order. Each is
       enqueued and retained. See sg_async_compute_commit. */
    const void* deferred[64];
    int deferred_count;
    bool commit_listener_added;
    /* Token of the last graphics signal; see _sgu_gfx_clean_since_signal. */
    uint64_t last_gfx_token;
} _sgu_async_compute_mtl_state;

static _sgu_async_compute_mtl_state _sgu_async_mtl;

static void _sgu_async_mtl_close_encoder(void) {
    _sgu_async_mtl.encoder_cache_valid = false;
    if (!_sgu_async_mtl.encoder) return;
    [_sgu_async_mtl.encoder endEncoding];
    _SG_OBJC_RELEASE(_sgu_async_mtl.encoder);
}

bool sg_async_compute_setup(void) {
    if (_sgu_async_mtl.initialized) return _sgu_async_mtl.supported;
    _sgu_async_mtl.initialized = true;
    _sgu_async_mtl.supported = false;
    _sgu_async_mtl.next_token = 1;
    _sgu_async_mtl.next_gfx_token = 1;
    if (!_sg.valid || !_sg.mtl.device) return false;
    if (@available(macOS 10.14, iOS 12.0, *)) {
        _sgu_async_mtl.queue = [_sg.mtl.device newCommandQueue];
        _sgu_async_mtl.event = [_sg.mtl.device newEvent];
        _sgu_async_mtl.gfx_event = [_sg.mtl.device newEvent];
        if (_sgu_async_mtl.queue && _sgu_async_mtl.event && _sgu_async_mtl.gfx_event) {
            _sgu_async_mtl.queue.label = @"sg-async-compute-queue";
            _sgu_async_mtl.supported = true;
        } else {
            _SG_OBJC_RELEASE(_sgu_async_mtl.queue);
            _SG_OBJC_RELEASE(_sgu_async_mtl.event);
            _SG_OBJC_RELEASE(_sgu_async_mtl.gfx_event);
        }
    }
    return _sgu_async_mtl.supported;
}

void sg_async_compute_shutdown(void) {
    if (_sgu_async_mtl.in_pass) sg_end_async_compute_pass();
    _sgu_async_mtl_close_encoder();
    /* Submitting graphics also commits async buffers still held back for it. */
    if (_sgu_async_mtl.deferred_count > 0) sg_flush_commands();
    if (_sgu_async_mtl.cmd_buffer) {
        [_sgu_async_mtl.cmd_buffer commit];
        _SG_OBJC_RELEASE(_sgu_async_mtl.cmd_buffer);
    }
    _SG_OBJC_RELEASE(_sgu_async_mtl.event);
    _SG_OBJC_RELEASE(_sgu_async_mtl.gfx_event);
    _SG_OBJC_RELEASE(_sgu_async_mtl.queue);
    memset(&_sgu_async_mtl, 0, sizeof(_sgu_async_mtl));
}

bool sg_async_compute_supported(void) {
    if (!_sgu_async_mtl.initialized) sg_async_compute_setup();
    return _sgu_async_mtl.supported;
}

bool sg_begin_async_compute_pass_ex(const char* label, bool barrier) {
    if (!sg_async_compute_supported()) return false;
    if (_sgu_async_mtl.in_pass || _sg.cur_pass.in_pass) return false;
    /* Wait on Sokol's frame semaphore before touching the rotating uniform buffer. */
    _sg_mtl_acquire_cmd_buffer();
    if (!_sg.mtl.cmd_buffer) return false;
    if (!_sgu_async_mtl.cmd_buffer) {
        /* Encoder status names the faulted or affected pass when the buffer
           fails, as on the frame's buffers. */
        MTLCommandBufferDescriptor* cmd_desc = [MTLCommandBufferDescriptor new];
        cmd_desc.errorOptions = MTLCommandBufferErrorOptionEncoderExecutionStatus;
        _sgu_async_mtl.cmd_buffer = [_sgu_async_mtl.queue commandBufferWithDescriptor:cmd_desc];
#if !__has_feature(objc_arc)
        [cmd_desc release];
#endif
        if (!_sgu_async_mtl.cmd_buffer) return false;
        _sgu_async_mtl.cmd_buffer.label = @"async compute";
        _SG_OBJC_RETAIN(_sgu_async_mtl.cmd_buffer);
        if (_sgu_async_mtl.pending_gfx_wait > 0) {
            [_sgu_async_mtl.cmd_buffer encodeWaitForEvent:_sgu_async_mtl.gfx_event value:_sgu_async_mtl.pending_gfx_wait];
            _sgu_async_mtl.pending_gfx_wait = 0;
        }
    }
    if (_sgu_async_mtl.encoder && _sgu_async_mtl.encoder_rotate_index != _sg.mtl.cur_frame_rotate_index) {
        _sgu_async_mtl_close_encoder();
    }
    id<MTLComputeCommandEncoder> encoder = _sgu_async_mtl.encoder;
    if (encoder) {
        if (barrier) {
            [encoder memoryBarrierWithScope:(MTLBarrierScopeBuffers | MTLBarrierScopeTextures)];
        }
    } else {
        encoder = [_sgu_async_mtl.cmd_buffer computeCommandEncoder];
        if (!encoder) return false;
        /* The label names the first pass of a shared encoder. */
        if (label && label[0]) encoder.label = [NSString stringWithUTF8String:label];
        _sgu_async_mtl.encoder = encoder;
        _SG_OBJC_RETAIN(_sgu_async_mtl.encoder);
        _sgu_async_mtl.encoder_rotate_index = _sg.mtl.cur_frame_rotate_index;
        _sgu_async_mtl.encoder_cache_valid = false;
    }
    if (!_sg.mtl.cur_ub_base_ptr && _sg.mtl.uniform_buffers[_sg.mtl.cur_frame_rotate_index]) {
        _sg.mtl.cur_ub_base_ptr = (uint8_t*)[_sg.mtl.uniform_buffers[_sg.mtl.cur_frame_rotate_index] contents];
    }
    _sgu_async_mtl.saved_encoder = _sg.mtl.compute_cmd_encoder;
    memcpy(_sgu_async_mtl.saved_pass, &_sg.cur_pass, sizeof(_sg.cur_pass));
    _sgu_async_mtl.saved_pip = _sg.cur_pip;
    _sg.mtl.compute_cmd_encoder = encoder;
    memset(&_sg.cur_pass, 0, sizeof(_sg.cur_pass));
    _sg.cur_pass.in_pass = true;
    _sg.cur_pass.valid = true;
    _sg.cur_pass.is_compute = true;
    memset(&_sg.cur_pip, 0, sizeof(_sg.cur_pip));
    if (_sgu_async_mtl.encoder_cache_valid) {
        /* The encoder still holds what the last async pass bound. */
        memcpy(&_sg.mtl.cache, _sgu_async_mtl.encoder_cache, sizeof(_sg.mtl.cache));
    } else {
        _sg_mtl_clear_state_cache();
        _sg_mtl_bind_uniform_buffers();
        _sgu_async_mtl.encoder_cache_valid = true;
    }
    _sgu_async_mtl.in_pass = true;
    return true;
}

bool sg_begin_async_compute_pass(const char* label) {
    return sg_begin_async_compute_pass_ex(label, true);
}

bool sg_is_async_compute_pass_open(void) {
    return _sgu_async_mtl.in_pass;
}

void sg_end_async_compute_pass(void) {
    if (!_sgu_async_mtl.in_pass) return;
    /* The encoder stays open for the next async pass (_sgu_async_mtl.encoder),
       and so does its binding cache. */
    memcpy(_sgu_async_mtl.encoder_cache, &_sg.mtl.cache, sizeof(_sg.mtl.cache));
    _sg.mtl.compute_cmd_encoder = _sgu_async_mtl.saved_encoder;
    memcpy(&_sg.cur_pass, _sgu_async_mtl.saved_pass, sizeof(_sg.cur_pass));
    _sg.cur_pip = _sgu_async_mtl.saved_pip;
    _sgu_async_mtl.saved_encoder = nil;
    _sgu_async_mtl.in_pass = false;
    _sg_mtl_clear_state_cache();
}

/* Commits the async buffers held back by sg_async_compute_commit, in order.
   Call after the graphics buffer they wait on is committed. */
static void _sgu_mtl_commit_deferred_async(void) {
    for (int i = 0; i < _sgu_async_mtl.deferred_count; i++) {
#if __has_feature(objc_arc)
        id<MTLCommandBuffer> buffer = (__bridge_transfer id<MTLCommandBuffer>)_sgu_async_mtl.deferred[i];
        [buffer commit];
#else
        id<MTLCommandBuffer> buffer = (id<MTLCommandBuffer>)_sgu_async_mtl.deferred[i];
        [buffer commit];
        [buffer release];
#endif
        _sgu_async_mtl.deferred[i] = NULL;
    }
    _sgu_async_mtl.deferred_count = 0;
}

_SOKOL_PRIVATE void _sgu_mtl_async_on_commit(void* user_data) {
    _SOKOL_UNUSED(user_data);
    _sgu_async_mtl.gfx_signal_cmd_buffer = NULL;
    _sgu_mtl_commit_deferred_async();
}

uint64_t sg_async_compute_commit(void) {
    if (_sgu_async_mtl.in_pass) sg_end_async_compute_pass();
    _sgu_async_mtl_close_encoder();
    if (!_sgu_async_mtl.cmd_buffer) return 0;
    const uint64_t token = _sgu_async_mtl.next_token++;
    if (_sgu_async_mtl.next_token == 0) _sgu_async_mtl.next_token = 1;
    [_sgu_async_mtl.cmd_buffer encodeSignalEvent:_sgu_async_mtl.event value:token];
    /* Nothing else checks this queue: a fault or timeout here would only show
       as frame buffers timing out while they wait on the event. */
    _sgu_mtl_watch(_sgu_async_mtl.cmd_buffer);
    /* A buffer that may wait on a graphics signal not yet submitted is held back
       until graphics commits (sg_commit or sg_flush_commands), so no async buffer
       sits on the GPU waiting for unsubmitted work, which Metal fails after
       several seconds. Later async buffers follow it to keep queue order.
       Submitting graphics at every signal instead cost a commit per async scope,
       hundreds per frame. */
    const bool unsubmitted = _sgu_async_mtl.gfx_signal_cmd_buffer != NULL &&
        _sgu_async_mtl.gfx_signal_cmd_buffer == (__bridge const void*)_sg.mtl.cmd_buffer;
    if (unsubmitted || _sgu_async_mtl.deferred_count > 0) {
        if (!_sgu_async_mtl.commit_listener_added) {
            sg_commit_listener listener;
            memset(&listener, 0, sizeof(listener));
            listener.func = _sgu_mtl_async_on_commit;
            _sgu_async_mtl.commit_listener_added = sg_add_commit_listener(listener);
        }
        if (_sgu_async_mtl.commit_listener_added) {
            [_sgu_async_mtl.cmd_buffer enqueue];
#if __has_feature(objc_arc)
            _sgu_async_mtl.deferred[_sgu_async_mtl.deferred_count++] =
                (__bridge_retained const void*)_sgu_async_mtl.cmd_buffer;
            _sgu_async_mtl.cmd_buffer = nil;
#else
            _sgu_async_mtl.deferred[_sgu_async_mtl.deferred_count++] = (const void*)_sgu_async_mtl.cmd_buffer;
            _sgu_async_mtl.cmd_buffer = nil;
#endif
            /* A full list submits graphics, which commits the list. */
            const int capacity = (int)(sizeof(_sgu_async_mtl.deferred) / sizeof(_sgu_async_mtl.deferred[0]));
            if (_sgu_async_mtl.deferred_count == capacity && !sg_flush_commands()) return 0;
            return token;
        }
    }
    [_sgu_async_mtl.cmd_buffer commit];
    _SG_OBJC_RELEASE(_sgu_async_mtl.cmd_buffer);
    return token;
}

uint64_t sg_graphics_signal_async_compute(void) {
    if (!sg_async_compute_supported()) return 0;
    /* Use Sokol's frame semaphore and end pending uploads before the event. */
    if (_sg.cur_pass.in_pass) return 0;
    /* An open blit encoder holds copies recorded since the last signal. */
    if (_sgu_gfx_clean_since_signal && _sgu_async_mtl.last_gfx_token != 0 &&
        nil == _sg.mtl.blit_cmd_encoder) {
        return _sgu_async_mtl.last_gfx_token;
    }
    _sg_mtl_acquire_cmd_buffer();
    if (!_sg.mtl.cmd_buffer) return 0;
    _sg_mtl_finish_blit_cmd_encoder();
    const uint64_t token = _sgu_async_mtl.next_gfx_token++;
    [_sg.mtl.cmd_buffer encodeSignalEvent:_sgu_async_mtl.gfx_event value:token];
    _sgu_async_mtl.last_gfx_token = token;
    _sgu_gfx_clean_since_signal = true;
    /* The signal stays in the open graphics buffer, which commits at sg_commit
       or sg_flush_commands. Async buffers that wait on it are held back until then
       (sg_async_compute_commit). */
    _sgu_async_mtl.gfx_signal_cmd_buffer = (__bridge const void*)_sg.mtl.cmd_buffer;
    return token;
}

void sg_async_compute_wait_graphics(uint64_t token) {
    if (!sg_async_compute_supported() || token == 0) return;
    if (_sgu_async_mtl.cmd_buffer && !_sgu_async_mtl.in_pass) {
        _sgu_async_mtl_close_encoder();
        [_sgu_async_mtl.cmd_buffer encodeWaitForEvent:_sgu_async_mtl.gfx_event value:token];
    } else if (token > _sgu_async_mtl.pending_gfx_wait) {
        _sgu_async_mtl.pending_gfx_wait = token;
    }
}

void sg_graphics_wait_async_compute(uint64_t token) {
    if (!sg_async_compute_supported() || token == 0) return;
    SOKOL_ASSERT(!_sg.cur_pass.in_pass);
    _sg_mtl_acquire_cmd_buffer();
    if (!_sg.mtl.cmd_buffer) return;
    _sg_mtl_finish_blit_cmd_encoder();
    [_sg.mtl.cmd_buffer encodeWaitForEvent:_sgu_async_mtl.event value:token];
}

#elif defined(SOKOL_VULKAN)
#define _SGU_ASYNC_VK_CMD_POOL_COUNT (8)
typedef struct _sgu_async_compute_vk_state {
    bool initialized;
    bool supported;
    bool in_pass;
    uint32_t queue_family_index;
    VkQueue queue;
    VkCommandPool cmd_pool;
    VkCommandBuffer cmd_buffers[_SGU_ASYNC_VK_CMD_POOL_COUNT];
    uint64_t cmd_tokens[_SGU_ASYNC_VK_CMD_POOL_COUNT];
    uint32_t cmd_cursor;
    uint32_t active_slot;
    VkCommandPool gfx_cmd_pool;
    VkCommandBuffer gfx_cmd_buffers[_SGU_ASYNC_VK_CMD_POOL_COUNT];
    uint32_t gfx_cmd_cursor;
    VkCommandBuffer active_cmd;
    VkCommandBuffer saved_cmd;
    uint8_t saved_pass[sizeof(_sg.cur_pass)];
    _sg_pipeline_ref_t saved_pip;
    VkSemaphore timeline;      /* signaled by the async queue only */
    VkSemaphore gfx_timeline;  /* signaled by the graphics queue only */
    uint64_t next_token;
    uint64_t next_gfx_token;
    uint64_t pending_gfx_wait;
    /* Token of the last graphics signal; see _sgu_gfx_clean_since_signal. */
    uint64_t last_gfx_token;
    /* Trace hooks that clear _sgu_gfx_clean_since_signal, chained to these. */
    bool trace_hooks_installed;
    sg_trace_hooks previous_hooks;
} _sgu_async_compute_vk_state;

static _sgu_async_compute_vk_state _sgu_async_vk;

#if defined(SOKOL_TRACE_HOOKS)
/* Passes and sokol uploads record graphics commands; the next async signal must
   cover them (_sgu_gfx_clean_since_signal). Each hook chains to the previous set. */
_SOKOL_PRIVATE void _sgu_vk_async_trace_begin_pass(const sg_pass* pass, void* user_data) {
    _SOKOL_UNUSED(user_data);
    _sgu_gfx_clean_since_signal = false;
    const sg_trace_hooks* prev = &_sgu_async_vk.previous_hooks;
    if (prev->begin_pass) prev->begin_pass(pass, prev->user_data);
}
#define _SGU_VK_ASYNC_TRACE(name, decl_args, call_args) \
    _SOKOL_PRIVATE void _sgu_vk_async_trace_##name decl_args { \
        _sgu_gfx_clean_since_signal = false; \
        const sg_trace_hooks* prev = &_sgu_async_vk.previous_hooks; \
        if (prev->name) prev->name call_args; \
    }
_SGU_VK_ASYNC_TRACE(write_buffer_transient, (const sg_write_buffer_desc* desc, void* user_data), (desc, prev->user_data))
_SGU_VK_ASYNC_TRACE(write_image_transient, (const sg_write_image_desc* desc, void* user_data), (desc, prev->user_data))
_SGU_VK_ASYNC_TRACE(write_buffer_unsealed, (const sg_write_buffer_desc* desc, void* user_data), (desc, prev->user_data))
_SGU_VK_ASYNC_TRACE(write_image_unsealed, (const sg_write_image_desc* desc, void* user_data), (desc, prev->user_data))
_SGU_VK_ASYNC_TRACE(copy_buffer_to_buffer, (const sg_copy_buffer_to_buffer_desc* desc, void* user_data), (desc, prev->user_data))
_SGU_VK_ASYNC_TRACE(copy_buffer_to_image, (const sg_copy_buffer_to_image_desc* desc, void* user_data), (desc, prev->user_data))
_SGU_VK_ASYNC_TRACE(copy_image_to_image, (const sg_copy_image_to_image_desc* desc, void* user_data), (desc, prev->user_data))
#undef _SGU_VK_ASYNC_TRACE
#endif

bool sg_async_compute_setup(void) {
    if (_sgu_async_vk.initialized) return _sgu_async_vk.supported;
    _sgu_async_vk.initialized = true;
    _sgu_async_vk.supported = false;
    _sgu_async_vk.next_token = 1;
    _sgu_async_vk.next_gfx_token = 1;
    if (!_sg.valid || !_sg.vk.dev || !_sg.vk.phys_dev) return false;

    uint32_t count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(_sg.vk.phys_dev, &count, NULL);
    if (count == 0 || count > 64) return false;
    VkQueueFamilyProperties props[64];
    vkGetPhysicalDeviceQueueFamilyProperties(_sg.vk.phys_dev, &count, props);

    uint32_t chosen_family = UINT32_MAX;
    uint32_t chosen_index = 0;
    for (uint32_t i = 0; i < count; ++i) {
        if ((props[i].queueFlags & VK_QUEUE_COMPUTE_BIT) && !(props[i].queueFlags & VK_QUEUE_GRAPHICS_BIT)) {
            chosen_family = i;
            chosen_index = 0;
            break;
        }
    }
    if (chosen_family == UINT32_MAX) {
        for (uint32_t i = 0; i < count; ++i) {
            if ((props[i].queueFlags & VK_QUEUE_COMPUTE_BIT) && props[i].queueCount > 1) {
                chosen_family = i;
                chosen_index = (i == _sg.vk.queue_family_index) ? 1 : 0;
                break;
            }
        }
    }
    if (chosen_family == UINT32_MAX) return false;

    vkGetDeviceQueue(_sg.vk.dev, chosen_family, chosen_index, &_sgu_async_vk.queue);
    if (!_sgu_async_vk.queue) return false;
    _sgu_async_vk.queue_family_index = chosen_family;

    _SG_STRUCT(VkCommandPoolCreateInfo, pool_info);
    pool_info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    pool_info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    pool_info.queueFamilyIndex = chosen_family;
    if (vkCreateCommandPool(_sg.vk.dev, &pool_info, NULL, &_sgu_async_vk.cmd_pool) != VK_SUCCESS) return false;

    _SG_STRUCT(VkCommandBufferAllocateInfo, alloc_info);
    alloc_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    alloc_info.commandPool = _sgu_async_vk.cmd_pool;
    alloc_info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    alloc_info.commandBufferCount = _SGU_ASYNC_VK_CMD_POOL_COUNT;
    if (vkAllocateCommandBuffers(_sg.vk.dev, &alloc_info, _sgu_async_vk.cmd_buffers) != VK_SUCCESS) {
        vkDestroyCommandPool(_sg.vk.dev, _sgu_async_vk.cmd_pool, NULL);
        _sgu_async_vk.cmd_pool = VK_NULL_HANDLE;
        return false;
    }

    _SG_STRUCT(VkCommandPoolCreateInfo, gfx_pool_info);
    gfx_pool_info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    gfx_pool_info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    gfx_pool_info.queueFamilyIndex = _sg.vk.queue_family_index;
    if (vkCreateCommandPool(_sg.vk.dev, &gfx_pool_info, NULL, &_sgu_async_vk.gfx_cmd_pool) != VK_SUCCESS) {
        vkDestroyCommandPool(_sg.vk.dev, _sgu_async_vk.cmd_pool, NULL);
        _sgu_async_vk.cmd_pool = VK_NULL_HANDLE;
        return false;
    }

    _SG_STRUCT(VkCommandBufferAllocateInfo, gfx_alloc);
    gfx_alloc.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    gfx_alloc.commandPool = _sgu_async_vk.gfx_cmd_pool;
    gfx_alloc.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    gfx_alloc.commandBufferCount = _SGU_ASYNC_VK_CMD_POOL_COUNT;
    if (vkAllocateCommandBuffers(_sg.vk.dev, &gfx_alloc, _sgu_async_vk.gfx_cmd_buffers) != VK_SUCCESS) {
        vkDestroyCommandPool(_sg.vk.dev, _sgu_async_vk.gfx_cmd_pool, NULL);
        vkDestroyCommandPool(_sg.vk.dev, _sgu_async_vk.cmd_pool, NULL);
        _sgu_async_vk.gfx_cmd_pool = VK_NULL_HANDLE;
        _sgu_async_vk.cmd_pool = VK_NULL_HANDLE;
        return false;
    }

    _SG_STRUCT(VkSemaphoreTypeCreateInfo, type_info);
    type_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO;
    type_info.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
    type_info.initialValue = 0;
    _SG_STRUCT(VkSemaphoreCreateInfo, sem_info);
    sem_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    sem_info.pNext = &type_info;
    if (vkCreateSemaphore(_sg.vk.dev, &sem_info, NULL, &_sgu_async_vk.timeline) != VK_SUCCESS ||
        vkCreateSemaphore(_sg.vk.dev, &sem_info, NULL, &_sgu_async_vk.gfx_timeline) != VK_SUCCESS) {
        if (_sgu_async_vk.timeline) vkDestroySemaphore(_sg.vk.dev, _sgu_async_vk.timeline, NULL);
        vkDestroyCommandPool(_sg.vk.dev, _sgu_async_vk.gfx_cmd_pool, NULL);
        vkDestroyCommandPool(_sg.vk.dev, _sgu_async_vk.cmd_pool, NULL);
        _sgu_async_vk.timeline = VK_NULL_HANDLE;
        _sgu_async_vk.gfx_cmd_pool = VK_NULL_HANDLE;
        _sgu_async_vk.cmd_pool = VK_NULL_HANDLE;
        return false;
    }

    _sgu_async_vk.supported = true;
#if defined(SOKOL_TRACE_HOOKS)
    if (!_sgu_async_vk.trace_hooks_installed) {
        sg_trace_hooks hooks;
        memset(&hooks, 0, sizeof(hooks));
        hooks.begin_pass = _sgu_vk_async_trace_begin_pass;
        hooks.write_buffer_transient = _sgu_vk_async_trace_write_buffer_transient;
        hooks.write_image_transient = _sgu_vk_async_trace_write_image_transient;
        hooks.write_buffer_unsealed = _sgu_vk_async_trace_write_buffer_unsealed;
        hooks.write_image_unsealed = _sgu_vk_async_trace_write_image_unsealed;
        hooks.copy_buffer_to_buffer = _sgu_vk_async_trace_copy_buffer_to_buffer;
        hooks.copy_buffer_to_image = _sgu_vk_async_trace_copy_buffer_to_image;
        hooks.copy_image_to_image = _sgu_vk_async_trace_copy_image_to_image;
        _sgu_async_vk.previous_hooks = sg_install_trace_hooks(&hooks);
        _sgu_async_vk.trace_hooks_installed = true;
    }
#endif
    return true;
}

void sg_async_compute_shutdown(void) {
    if (_sgu_async_vk.in_pass) sg_end_async_compute_pass();
    if (_sg.vk.dev) {
        if (_sgu_async_vk.timeline) vkDestroySemaphore(_sg.vk.dev, _sgu_async_vk.timeline, NULL);
        if (_sgu_async_vk.gfx_timeline) vkDestroySemaphore(_sg.vk.dev, _sgu_async_vk.gfx_timeline, NULL);
        if (_sgu_async_vk.gfx_cmd_pool) vkDestroyCommandPool(_sg.vk.dev, _sgu_async_vk.gfx_cmd_pool, NULL);
        if (_sgu_async_vk.cmd_pool) vkDestroyCommandPool(_sg.vk.dev, _sgu_async_vk.cmd_pool, NULL);
    }
    memset(&_sgu_async_vk, 0, sizeof(_sgu_async_vk));
}

bool sg_async_compute_supported(void) {
    if (!_sgu_async_vk.initialized) sg_async_compute_setup();
    return _sgu_async_vk.supported;
}

bool sg_begin_async_compute_pass(const char* label) {
    (void)label;
    if (!sg_async_compute_supported()) return false;
    if (_sgu_async_vk.in_pass || _sg.cur_pass.in_pass) return false;
    if (!_sgu_async_vk.active_cmd) {
        const uint32_t slot = _sgu_async_vk.cmd_cursor % _SGU_ASYNC_VK_CMD_POOL_COUNT;
        _sgu_async_vk.cmd_cursor++;
        if (_sgu_async_vk.cmd_tokens[slot] > 0) {
            _SG_STRUCT(VkSemaphoreWaitInfo, wait_info);
            wait_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO;
            wait_info.semaphoreCount = 1;
            wait_info.pSemaphores = &_sgu_async_vk.timeline;
            wait_info.pValues = &_sgu_async_vk.cmd_tokens[slot];
            vkWaitSemaphores(_sg.vk.dev, &wait_info, UINT64_MAX);
            _sgu_async_vk.cmd_tokens[slot] = 0;
        }
        VkCommandBuffer cmd = _sgu_async_vk.cmd_buffers[slot];
        if (vkResetCommandBuffer(cmd, 0) != VK_SUCCESS) return false;
        _SG_STRUCT(VkCommandBufferBeginInfo, begin_info);
        begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        begin_info.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        if (vkBeginCommandBuffer(cmd, &begin_info) != VK_SUCCESS) return false;
        _sgu_async_vk.active_slot = slot;
        _sgu_async_vk.active_cmd = cmd;
    }
    _sgu_async_vk.saved_cmd = _sg.vk.frame.cmd_buf;
    memcpy(_sgu_async_vk.saved_pass, &_sg.cur_pass, sizeof(_sg.cur_pass));
    _sgu_async_vk.saved_pip = _sg.cur_pip;
    _sg.vk.frame.cmd_buf = _sgu_async_vk.active_cmd;
    memset(&_sg.cur_pass, 0, sizeof(_sg.cur_pass));
    _sg.cur_pass.in_pass = true;
    _sg.cur_pass.valid = true;
    _sg.cur_pass.is_compute = true;
    memset(&_sg.cur_pip, 0, sizeof(_sg.cur_pip));
    _sgu_async_vk.in_pass = true;
    return true;
}

bool sg_begin_async_compute_pass_ex(const char* label, bool barrier) {
    (void)barrier;
    return sg_begin_async_compute_pass(label);
}

bool sg_is_async_compute_pass_open(void) {
    return _sgu_async_vk.in_pass;
}

void sg_end_async_compute_pass(void) {
    if (!_sgu_async_vk.in_pass) return;
    _sg.vk.frame.cmd_buf = _sgu_async_vk.saved_cmd;
    memcpy(&_sg.cur_pass, _sgu_async_vk.saved_pass, sizeof(_sg.cur_pass));
    _sg.cur_pip = _sgu_async_vk.saved_pip;
    _sgu_async_vk.in_pass = false;
}

uint64_t sg_async_compute_commit(void) {
    if (_sgu_async_vk.in_pass) sg_end_async_compute_pass();
    if (!_sgu_async_vk.active_cmd) return 0;
    if (vkEndCommandBuffer(_sgu_async_vk.active_cmd) != VK_SUCCESS) {
        _sgu_async_vk.active_cmd = VK_NULL_HANDLE;
        return 0;
    }
    const uint64_t token = _sgu_async_vk.next_token++;
    if (_sgu_async_vk.next_token == 0) _sgu_async_vk.next_token = 1;

    _SG_STRUCT(VkSemaphoreSubmitInfo, wait_info);
    wait_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
    wait_info.semaphore = _sgu_async_vk.gfx_timeline;
    wait_info.value = _sgu_async_vk.pending_gfx_wait;
    wait_info.stageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;

    _SG_STRUCT(VkCommandBufferSubmitInfo, cmd_info);
    cmd_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
    cmd_info.commandBuffer = _sgu_async_vk.active_cmd;

    _SG_STRUCT(VkSemaphoreSubmitInfo, sig_info);
    sig_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
    sig_info.semaphore = _sgu_async_vk.timeline;
    sig_info.value = token;
    sig_info.stageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;

    _SG_STRUCT(VkSubmitInfo2, submit_info);
    submit_info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
    submit_info.waitSemaphoreInfoCount = (_sgu_async_vk.pending_gfx_wait > 0) ? 1 : 0;
    submit_info.pWaitSemaphoreInfos = (_sgu_async_vk.pending_gfx_wait > 0) ? &wait_info : NULL;
    submit_info.commandBufferInfoCount = 1;
    submit_info.pCommandBufferInfos = &cmd_info;
    submit_info.signalSemaphoreInfoCount = 1;
    submit_info.pSignalSemaphoreInfos = &sig_info;

    _sgu_async_vk.pending_gfx_wait = 0;
    _sgu_async_vk.active_cmd = VK_NULL_HANDLE;
    if (vkQueueSubmit2(_sgu_async_vk.queue, 1, &submit_info, VK_NULL_HANDLE) != VK_SUCCESS) return 0;
    _sgu_async_vk.cmd_tokens[_sgu_async_vk.active_slot] = token;
    return token;
}

static bool _sgu_vk_flush_graphics_cmd(VkSemaphoreSubmitInfo* wait_info, VkSemaphoreSubmitInfo* sig_info) {
    const bool has_cmd = (_sg.vk.frame.cmd_buf != VK_NULL_HANDLE);
    _SG_STRUCT(VkCommandBufferSubmitInfo, cmd_info);
    if (has_cmd) {
        if (vkEndCommandBuffer(_sg.vk.frame.cmd_buf) != VK_SUCCESS) return false;
        cmd_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
        cmd_info.commandBuffer = _sg.vk.frame.cmd_buf;
    }
    _SG_STRUCT(VkSubmitInfo2, submit_info);
    submit_info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
    submit_info.waitSemaphoreInfoCount = wait_info ? 1 : 0;
    submit_info.pWaitSemaphoreInfos = wait_info;
    submit_info.commandBufferInfoCount = has_cmd ? 1 : 0;
    submit_info.pCommandBufferInfos = has_cmd ? &cmd_info : NULL;
    submit_info.signalSemaphoreInfoCount = sig_info ? 1 : 0;
    submit_info.pSignalSemaphoreInfos = sig_info;
    if (vkQueueSubmit2(_sg.vk.queue, 1, &submit_info, VK_NULL_HANDLE) != VK_SUCCESS) return false;
    if (has_cmd) {
        VkCommandBuffer next_cmd = _sgu_async_vk.gfx_cmd_buffers[_sgu_async_vk.gfx_cmd_cursor % _SGU_ASYNC_VK_CMD_POOL_COUNT];
        _sgu_async_vk.gfx_cmd_cursor++;
        if (vkResetCommandBuffer(next_cmd, 0) != VK_SUCCESS) return false;
        _SG_STRUCT(VkCommandBufferBeginInfo, begin_info);
        begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        begin_info.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        if (vkBeginCommandBuffer(next_cmd, &begin_info) != VK_SUCCESS) return false;
        _sg.vk.frame.cmd_buf = next_cmd;
        _sg.vk.uniforms.dirty = true;
    }
    return true;
}

uint64_t sg_graphics_signal_async_compute(void) {
    if (!sg_async_compute_supported()) return 0;
    /* A timeline semaphore signals only at a submit, so each new signal costs a
       graphics submit. With no graphics commands since the last one, reuse it. */
    /* Without the trace hooks, passes would not clear the flag. */
    if (_sgu_async_vk.trace_hooks_installed && _sgu_gfx_clean_since_signal && _sgu_async_vk.last_gfx_token != 0)
        return _sgu_async_vk.last_gfx_token;
    const uint64_t token = _sgu_async_vk.next_gfx_token++;
    _SG_STRUCT(VkSemaphoreSubmitInfo, sig_info);
    sig_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
    sig_info.semaphore = _sgu_async_vk.gfx_timeline;
    sig_info.value = token;
    sig_info.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    if (!_sgu_vk_flush_graphics_cmd(NULL, &sig_info)) return 0;
    _sgu_async_vk.last_gfx_token = token;
    _sgu_gfx_clean_since_signal = true;
    return token;
}

void sg_async_compute_wait_graphics(uint64_t token) {
    if (!sg_async_compute_supported() || token == 0) return;
    if (token > _sgu_async_vk.pending_gfx_wait) _sgu_async_vk.pending_gfx_wait = token;
}

void sg_graphics_wait_async_compute(uint64_t token) {
    if (!sg_async_compute_supported() || token == 0) return;
    _SG_STRUCT(VkSemaphoreSubmitInfo, wait_info);
    wait_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
    wait_info.semaphore = _sgu_async_vk.timeline;
    wait_info.value = token;
    wait_info.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    _sgu_vk_flush_graphics_cmd(&wait_info, NULL);
}

#elif defined(SOKOL_D3D11)
typedef struct _sgu_async_compute_d3d11_state {
    bool initialized;
    bool supported;
    bool in_pass;
    bool has_commands;
    ID3D11DeviceContext* deferred_ctx;
    ID3D11DeviceContext* saved_ctx;
    uint8_t saved_pass[sizeof(_sg.cur_pass)];
    _sg_pipeline_ref_t saved_pip;
    uint64_t next_token;
} _sgu_async_compute_d3d11_state;

static _sgu_async_compute_d3d11_state _sgu_async_d3d11;

bool sg_async_compute_setup(void) {
    if (_sgu_async_d3d11.initialized) return _sgu_async_d3d11.supported;
    _sgu_async_d3d11.initialized = true;
    _sgu_async_d3d11.supported = false;
    _sgu_async_d3d11.next_token = 1;
    if (!_sg.valid || !_sg.d3d11.dev || !_sg.d3d11.ctx) return false;
#if defined(__cplusplus)
    HRESULT hr = _sg.d3d11.dev->CreateDeferredContext(0, &_sgu_async_d3d11.deferred_ctx);
#else
    HRESULT hr = _sg.d3d11.dev->lpVtbl->CreateDeferredContext(_sg.d3d11.dev, 0, &_sgu_async_d3d11.deferred_ctx);
#endif
    if (SUCCEEDED(hr) && _sgu_async_d3d11.deferred_ctx) {
        _sgu_async_d3d11.supported = true;
    }
    return _sgu_async_d3d11.supported;
}

void sg_async_compute_shutdown(void) {
    if (_sgu_async_d3d11.in_pass) sg_end_async_compute_pass();
    if (_sgu_async_d3d11.deferred_ctx) {
#if defined(__cplusplus)
        _sgu_async_d3d11.deferred_ctx->Release();
#else
        _sgu_async_d3d11.deferred_ctx->lpVtbl->Release(_sgu_async_d3d11.deferred_ctx);
#endif
    }
    memset(&_sgu_async_d3d11, 0, sizeof(_sgu_async_d3d11));
}

bool sg_async_compute_supported(void) {
    if (!_sgu_async_d3d11.initialized) sg_async_compute_setup();
    return _sgu_async_d3d11.supported;
}

bool sg_begin_async_compute_pass(const char* label) {
    (void)label;
    if (!sg_async_compute_supported()) return false;
    if (_sgu_async_d3d11.in_pass || _sg.cur_pass.in_pass) return false;
    _sgu_async_d3d11.saved_ctx = _sg.d3d11.ctx;
    memcpy(_sgu_async_d3d11.saved_pass, &_sg.cur_pass, sizeof(_sg.cur_pass));
    _sgu_async_d3d11.saved_pip = _sg.cur_pip;
    _sg.d3d11.ctx = _sgu_async_d3d11.deferred_ctx;
    memset(&_sg.cur_pass, 0, sizeof(_sg.cur_pass));
    _sg.cur_pass.in_pass = true;
    _sg.cur_pass.valid = true;
    _sg.cur_pass.is_compute = true;
    memset(&_sg.cur_pip, 0, sizeof(_sg.cur_pip));
    _sgu_async_d3d11.in_pass = true;
    _sgu_async_d3d11.has_commands = true;
    return true;
}

bool sg_begin_async_compute_pass_ex(const char* label, bool barrier) {
    (void)barrier;
    return sg_begin_async_compute_pass(label);
}

bool sg_is_async_compute_pass_open(void) {
    return _sgu_async_d3d11.in_pass;
}

void sg_end_async_compute_pass(void) {
    if (!_sgu_async_d3d11.in_pass) return;
    _sg.d3d11.ctx = _sgu_async_d3d11.saved_ctx;
    memcpy(&_sg.cur_pass, _sgu_async_d3d11.saved_pass, sizeof(_sg.cur_pass));
    _sg.cur_pip = _sgu_async_d3d11.saved_pip;
    _sgu_async_d3d11.saved_ctx = NULL;
    _sgu_async_d3d11.in_pass = false;
}

uint64_t sg_async_compute_commit(void) {
    if (_sgu_async_d3d11.in_pass) sg_end_async_compute_pass();
    if (!_sgu_async_d3d11.has_commands || !_sgu_async_d3d11.deferred_ctx || !_sg.d3d11.ctx) return 0;
    _sgu_async_d3d11.has_commands = false;
    ID3D11CommandList* cmd_list = NULL;
#if defined(__cplusplus)
    HRESULT hr = _sgu_async_d3d11.deferred_ctx->FinishCommandList(FALSE, &cmd_list);
    if (SUCCEEDED(hr) && cmd_list) {
        _sg.d3d11.ctx->ExecuteCommandList(cmd_list, TRUE);
        cmd_list->Release();
    } else {
        return 0;
    }
#else
    HRESULT hr = _sgu_async_d3d11.deferred_ctx->lpVtbl->FinishCommandList(_sgu_async_d3d11.deferred_ctx, FALSE, &cmd_list);
    if (SUCCEEDED(hr) && cmd_list) {
        _sg.d3d11.ctx->lpVtbl->ExecuteCommandList(_sg.d3d11.ctx, cmd_list, TRUE);
        cmd_list->lpVtbl->Release(cmd_list);
    } else {
        return 0;
    }
#endif
    const uint64_t token = _sgu_async_d3d11.next_token++;
    if (_sgu_async_d3d11.next_token == 0) _sgu_async_d3d11.next_token = 1;
    return token;
}

uint64_t sg_graphics_signal_async_compute(void) {
    if (!sg_async_compute_supported()) return 0;
    const uint64_t token = _sgu_async_d3d11.next_token++;
    if (_sgu_async_d3d11.next_token == 0) _sgu_async_d3d11.next_token = 1;
    return token;
}

void sg_async_compute_wait_graphics(uint64_t token) { (void)token; }
void sg_graphics_wait_async_compute(uint64_t token) { (void)token; }

#else
bool sg_async_compute_setup(void) { return false; }
void sg_async_compute_shutdown(void) {}
bool sg_async_compute_supported(void) { return false; }
bool sg_begin_async_compute_pass(const char* label) { (void)label; return false; }
bool sg_begin_async_compute_pass_ex(const char* label, bool barrier) { (void)label; (void)barrier; return false; }
bool sg_is_async_compute_pass_open(void) { return false; }
void sg_end_async_compute_pass(void) {}
uint64_t sg_async_compute_commit(void) { return 0; }
uint64_t sg_graphics_signal_async_compute(void) { return 0; }
void sg_async_compute_wait_graphics(uint64_t token) { (void)token; }
void sg_graphics_wait_async_compute(uint64_t token) { (void)token; }
#endif

/*-- aliasing heaps --*/
static uint64_t _sgu_heap_pending_wait_mask;
static int _sgu_heap_pending_signal_slot = -1;
static bool _sgu_heap_pending_fragment_only;
static bool _sgu_heap_pending_signaled;

SOKOL_API_IMPL void sg_aliasing_heap_set_pass_sync(uint64_t wait_mask, int signal_slot, bool wait_fragment_only) {
    _sgu_heap_pending_wait_mask = wait_mask;
    _sgu_heap_pending_signal_slot = (signal_slot >= 0 && signal_slot < 64) ? signal_slot : -1;
    _sgu_heap_pending_fragment_only = wait_fragment_only;
    _sgu_heap_pending_signaled = false;
}

SOKOL_API_IMPL bool sg_aliasing_heap_end_pass_sync(void) {
    const bool signaled = _sgu_heap_pending_signaled;
    _sgu_heap_pending_wait_mask = 0;
    _sgu_heap_pending_signal_slot = -1;
    _sgu_heap_pending_fragment_only = false;
    _sgu_heap_pending_signaled = false;
    return signaled;
}

SOKOL_API_IMPL void sg_aliasing_heap_set_pass_uses_heap(bool uses_heap) {
    sg_aliasing_heap_set_pass_sync(uses_heap ? 1ull : 0ull, uses_heap ? 0 : -1, false);
}

SOKOL_API_IMPL void sg_aliasing_heap_acquire_image(sg_image image) {
    #if defined(SOKOL_VULKAN)
    _sg_image_t* img = _sg_lookup_image(image.id);
    if (!img || !img->vk.img) return;
    /* Order every earlier use of the aliased bytes before this image's first
       transition, then make that transition start from UNDEFINED. */
    sg_indirect_barrier();
    img->vk.cur_access |= _SG_VK_ACCESS_DISCARD;
    #else
    (void)image;
    #endif
}

SOKOL_API_IMPL void sg_aliasing_heap_acquire_buffer(sg_buffer buffer) {
    #if defined(SOKOL_VULKAN)
    _sg_buffer_t* buf = _sg_lookup_buffer(buffer.id);
    if (!buf || !buf->vk.buf) return;
    /* Order earlier uses of the aliased bytes before this buffer's first access. */
    sg_indirect_barrier();
    buf->vk.cur_access = _sg_vk_default_buffer_access_mask(buf);
    #else
    (void)buffer;
    #endif
}

#if defined(SOKOL_METAL)
#import <objc/runtime.h>

typedef struct {
    int live_heaps;
    id<MTLFence> fences[64];
    uint64_t live_fences;       /* fence slots updated by at least one ended encoder */
    uint64_t open_wait_mask;    /* fence slots `flagged` waits on before endEncoding */
    uint64_t open_signal_mask;  /* fence slots `flagged` updates before endEncoding */
    bool open_fragment_only;    /* true while every wait on `flagged` needs fragment stage only */
    id flagged;                 /* open encoder tracked for fence waits and updates */
} _sgu_mtl_heap_state_t;
static _sgu_mtl_heap_state_t _sgu_mtl_heap_state;
static char _sgu_mtl_heap_owner_key;

/* Describes a private, untracked placement texture. Returns nil for formats
   Metal lacks. Heap and texture must agree on storage and hazard mode. */
_SOKOL_PRIVATE MTLTextureDescriptor* _sgu_mtl_heap_texture_desc(const sg_image_desc* desc) {
    const sg_image_desc d = sg_query_image_defaults(desc);
    MTLTextureDescriptor* t = [[MTLTextureDescriptor alloc] init];
    t.textureType = _sg_mtl_texture_type(d.type, d.sample_count > 1);
    t.pixelFormat = _sg_mtl_pixel_format(d.pixel_format);
    if (MTLPixelFormatInvalid == t.pixelFormat) {
        [t release];
        return nil;
    }
    t.width = (NSUInteger)d.width;
    t.height = (NSUInteger)d.height;
    t.depth = (SG_IMAGETYPE_3D == d.type) ? (NSUInteger)d.num_slices : 1;
    t.arrayLength = (SG_IMAGETYPE_ARRAY == d.type) ? (NSUInteger)d.num_slices : 1;
    t.mipmapLevelCount = (NSUInteger)d.num_mipmaps;
    t.sampleCount = (NSUInteger)d.sample_count;
    MTLTextureUsage usage = MTLTextureUsageShaderRead;
    if (d.usage.color_attachment || d.usage.resolve_attachment || d.usage.depth_stencil_attachment) {
        usage |= MTLTextureUsageRenderTarget;
    }
    if (d.usage.storage_image) {
        usage |= MTLTextureUsageShaderWrite;
    }
    t.usage = usage;
    t.storageMode = MTLStorageModePrivate;
    t.hazardTrackingMode = MTLHazardTrackingModeUntracked;
    return [t autorelease];
}

_SOKOL_PRIVATE void _sgu_mtl_heap_apply_pending(id enc) {
    if (!enc || 0 == _sgu_mtl_heap_state.live_heaps) {
        return;
    }
    if (_sgu_mtl_heap_state.flagged != enc) {
        _sgu_mtl_heap_state.flagged = nil;
        _sgu_mtl_heap_state.open_wait_mask = 0;
        _sgu_mtl_heap_state.open_signal_mask = 0;
        _sgu_mtl_heap_state.open_fragment_only = true;
    }
    /* Omit waits on fence slots this same open encoder will signal at endEncoding;
       passes sharing an encoder order their work with intra-encoder barriers. */
    const uint64_t ext_waits =
        (_sgu_heap_pending_wait_mask & _sgu_mtl_heap_state.live_fences) & ~_sgu_mtl_heap_state.open_signal_mask;
    const uint64_t signal_bit =
        (_sgu_heap_pending_signal_slot >= 0) ? (1ull << (uint32_t)_sgu_heap_pending_signal_slot) : 0ull;
    if (0 == ext_waits && 0 == signal_bit) {
        return;
    }
    _sgu_mtl_heap_state.flagged = enc;
    if (ext_waits) {
        _sgu_mtl_heap_state.open_wait_mask |= ext_waits;
        _sgu_mtl_heap_state.open_fragment_only =
            _sgu_mtl_heap_state.open_fragment_only && _sgu_heap_pending_fragment_only;
    }
    if (signal_bit) {
        _sgu_mtl_heap_state.open_signal_mask |= signal_bit;
        _sgu_heap_pending_signaled = true;
    }
}

/* Called by the Metal encoder wrappers right after sokol creates an encoder. */
_SOKOL_PRIVATE void _sgu_mtl_heap_encoder_begin(id enc) {
    /* Graphics work follows the last async signal; the next one must be new. */
    _sgu_gfx_clean_since_signal = false;
    _sgu_mtl_heap_state.flagged = nil;
    _sgu_mtl_heap_state.open_wait_mask = 0;
    _sgu_mtl_heap_state.open_signal_mask = 0;
    _sgu_mtl_heap_state.open_fragment_only = true;
    _sgu_mtl_heap_apply_pending(enc);
}

/* Called by the Metal encoder wrappers just before sokol ends an encoder. */
_SOKOL_PRIVATE void _sgu_mtl_heap_encoder_end(id enc) {
    if (!enc || enc != _sgu_mtl_heap_state.flagged) {
        return;
    }
    const uint64_t wait_mask = _sgu_mtl_heap_state.open_wait_mask;
    const uint64_t signal_mask = _sgu_mtl_heap_state.open_signal_mask;
    const MTLRenderStages wait_stages =
        _sgu_mtl_heap_state.open_fragment_only ? MTLRenderStageFragment : MTLRenderStageVertex;
    _sgu_mtl_heap_state.flagged = nil;
    _sgu_mtl_heap_state.open_wait_mask = 0;
    _sgu_mtl_heap_state.open_signal_mask = 0;
    _sgu_mtl_heap_state.open_fragment_only = true;

    if ([enc conformsToProtocol:@protocol(MTLRenderCommandEncoder)]) {
        id<MTLRenderCommandEncoder> renc = (id<MTLRenderCommandEncoder>)enc;
        for (uint64_t bits = wait_mask; bits; bits &= bits - 1ull) {
            const int slot = __builtin_ctzll(bits);
            if (_sgu_mtl_heap_state.fences[slot]) {
                [renc waitForFence:_sgu_mtl_heap_state.fences[slot] beforeStages:wait_stages];
            }
        }
        for (uint64_t bits = signal_mask; bits; bits &= bits - 1ull) {
            const int slot = __builtin_ctzll(bits);
            if (!_sgu_mtl_heap_state.fences[slot]) {
                /* Kept to process exit: unretained command buffers may still name it. */
                _sgu_mtl_heap_state.fences[slot] = [_sg.mtl.device newFence];
            }
            [renc updateFence:_sgu_mtl_heap_state.fences[slot] afterStages:MTLRenderStageFragment];
        }
    } else if ([enc conformsToProtocol:@protocol(MTLComputeCommandEncoder)]) {
        id<MTLComputeCommandEncoder> cenc = (id<MTLComputeCommandEncoder>)enc;
        for (uint64_t bits = wait_mask; bits; bits &= bits - 1ull) {
            const int slot = __builtin_ctzll(bits);
            if (_sgu_mtl_heap_state.fences[slot]) {
                [cenc waitForFence:_sgu_mtl_heap_state.fences[slot]];
            }
        }
        for (uint64_t bits = signal_mask; bits; bits &= bits - 1ull) {
            const int slot = __builtin_ctzll(bits);
            if (!_sgu_mtl_heap_state.fences[slot]) {
                _sgu_mtl_heap_state.fences[slot] = [_sg.mtl.device newFence];
            }
            [cenc updateFence:_sgu_mtl_heap_state.fences[slot]];
        }
    } else if ([enc conformsToProtocol:@protocol(MTLBlitCommandEncoder)]) {
        id<MTLBlitCommandEncoder> benc = (id<MTLBlitCommandEncoder>)enc;
        for (uint64_t bits = wait_mask; bits; bits &= bits - 1ull) {
            const int slot = __builtin_ctzll(bits);
            if (_sgu_mtl_heap_state.fences[slot]) {
                [benc waitForFence:_sgu_mtl_heap_state.fences[slot]];
            }
        }
        for (uint64_t bits = signal_mask; bits; bits &= bits - 1ull) {
            const int slot = __builtin_ctzll(bits);
            if (!_sgu_mtl_heap_state.fences[slot]) {
                _sgu_mtl_heap_state.fences[slot] = [_sg.mtl.device newFence];
            }
            [benc updateFence:_sgu_mtl_heap_state.fences[slot]];
        }
    } else {
        return;
    }
    _sgu_mtl_heap_state.live_fences |= signal_mask;
}

SOKOL_API_IMPL bool sg_aliasing_heap_supported(void) {
    if (!_sg.mtl.valid || !_sg.mtl.device) {
        return false;
    }
    if (@available(macOS 10.15, iOS 13.0, *)) {
        return true;
    }
    return false;
}

SOKOL_API_IMPL bool sg_aliasing_heap_footprint(const sg_image_desc* desc, uint64_t* size, uint64_t* align) {
    if (!desc || !size || !align || !sg_aliasing_heap_supported()) {
        return false;
    }
    if (@available(macOS 10.15, iOS 13.0, *)) {
        MTLTextureDescriptor* t = _sgu_mtl_heap_texture_desc(desc);
        if (!t) {
            return false;
        }
        const MTLSizeAndAlign sa = [_sg.mtl.device heapTextureSizeAndAlignWithDescriptor:t];
        *size = (uint64_t)sa.size;
        *align = (uint64_t)sa.align;
        return sa.size > 0;
    }
    return false;
}

SOKOL_API_IMPL void* sg_make_aliasing_heap(uint64_t bytes, const char* label) {
    if (0 == bytes || !sg_aliasing_heap_supported()) {
        return 0;
    }
    if (@available(macOS 10.15, iOS 13.0, *)) {
        MTLHeapDescriptor* d = [[MTLHeapDescriptor alloc] init];
        d.type = MTLHeapTypePlacement;
        d.storageMode = MTLStorageModePrivate;
        d.hazardTrackingMode = MTLHazardTrackingModeUntracked;
        d.size = (NSUInteger)bytes;
        id<MTLHeap> heap = [_sg.mtl.device newHeapWithDescriptor:d];
        [d release];
        if (!heap) {
            return 0;
        }
        if (label) {
            heap.label = [NSString stringWithUTF8String:label];
        }
        _sgu_mtl_heap_state.live_heaps++;
        return (void*)heap;
    }
    return 0;
}

SOKOL_API_IMPL void sg_destroy_aliasing_heap(void* heap) {
    if (!heap) {
        return;
    }
    SOKOL_ASSERT(_sgu_mtl_heap_state.live_heaps > 0);
    _sgu_mtl_heap_state.live_heaps--;
    /* Images hold their own reference, so in-flight work keeps the memory. */
    [(id<MTLHeap>)heap release];
}

SOKOL_API_IMPL sg_image sg_make_aliased_image(void* heap_ptr, uint64_t offset, const sg_image_desc* desc) {
    sg_image invalid = { SG_INVALID_ID };
    if (!heap_ptr || !desc || !sg_aliasing_heap_supported()) {
        return invalid;
    }
    if (@available(macOS 10.15, iOS 13.0, *)) {
        id<MTLHeap> heap = (id<MTLHeap>)heap_ptr;
        MTLTextureDescriptor* t = _sgu_mtl_heap_texture_desc(desc);
        if (!t) {
            return invalid;
        }
        id<MTLTexture> tex = [heap newTextureWithDescriptor:t offset:(NSUInteger)offset];
        if (!tex) {
            return invalid;
        }
        objc_setAssociatedObject(tex, &_sgu_mtl_heap_owner_key, heap, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        sg_image_desc injected = *desc;
        injected.data.ptr = 0;
        injected.data.size = 0;
        /* Sokol consumes this +1 reference on success. */
        injected.mtl_texture = (const void*)tex;
        const sg_image image = sg_make_image(&injected);
        if (sg_query_image_state(image) != SG_RESOURCESTATE_VALID) {
            [tex release];
            return image;
        }
        return image;
    }
    return invalid;
}

SOKOL_API_IMPL bool sg_memoryless_supported(void) {
    if (!_sg.mtl.valid || !_sg.mtl.device) {
        return false;
    }
    if (@available(macOS 11.0, iOS 13.0, *)) {
        return [_sg.mtl.device supportsFamily:MTLGPUFamilyApple1];
    }
    return false;
}

SOKOL_API_IMPL sg_image sg_make_memoryless_image(const sg_image_desc* desc) {
    sg_image invalid = { SG_INVALID_ID };
    if (!desc || !sg_memoryless_supported()) {
        return invalid;
    }
    if (@available(macOS 11.0, iOS 13.0, *)) {
        const sg_image_desc d = sg_query_image_defaults(desc);
        const bool attachment = d.usage.color_attachment || d.usage.depth_stencil_attachment;
        if (!attachment || d.usage.storage_image || d.usage.resolve_attachment || d.data.ptr || d.mtl_texture) {
            return invalid;
        }
        MTLTextureDescriptor* t = _sgu_mtl_heap_texture_desc(desc);
        if (!t) {
            return invalid;
        }
        t.usage = MTLTextureUsageRenderTarget;
        t.storageMode = MTLStorageModeMemoryless;
        id<MTLTexture> tex = [_sg.mtl.device newTextureWithDescriptor:t];
        if (!tex) {
            return invalid;
        }
        sg_image_desc injected = d;
        /* Sokol consumes this +1 reference on success. */
        injected.mtl_texture = (const void*)tex;
        const sg_image image = sg_make_image(&injected);
        if (sg_query_image_state(image) != SG_RESOURCESTATE_VALID) {
            [tex release];
        }
        return image;
    }
    return invalid;
}

/* A placed buffer is private and untracked, like a placed texture. */
_SOKOL_PRIVATE bool _sgu_heap_buffer_desc_ok(const sg_buffer_desc* d) {
    return d->size > 0 && !d->data.ptr && !d->usage.write_transient && !d->usage.write_unsealed &&
           !d->usage.staging_buffer && !d->usage.staging_index_buffer &&
           !d->gl_buffer && !d->mtl_buffer && !d->d3d11_buffer && !d->wgpu_buffer;
}

SOKOL_API_IMPL bool sg_aliasing_heap_buffer_footprint(const sg_buffer_desc* desc, uint64_t* size, uint64_t* align) {
    if (!desc || !size || !align || !sg_aliasing_heap_supported()) {
        return false;
    }
    const sg_buffer_desc d = sg_query_buffer_defaults(desc);
    if (!_sgu_heap_buffer_desc_ok(&d)) {
        return false;
    }
    if (@available(macOS 10.15, iOS 13.0, *)) {
        const MTLResourceOptions opts = MTLResourceStorageModePrivate | MTLResourceHazardTrackingModeUntracked;
        const MTLSizeAndAlign sa = [_sg.mtl.device heapBufferSizeAndAlignWithLength:(NSUInteger)d.size options:opts];
        *size = (uint64_t)sa.size;
        *align = (uint64_t)sa.align;
        return sa.size > 0;
    }
    return false;
}

SOKOL_API_IMPL sg_buffer sg_make_aliased_buffer(void* heap_ptr, uint64_t offset, const sg_buffer_desc* desc) {
    sg_buffer invalid = { SG_INVALID_ID };
    if (!heap_ptr || !desc || !sg_aliasing_heap_supported()) {
        return invalid;
    }
    const sg_buffer_desc d = sg_query_buffer_defaults(desc);
    if (!_sgu_heap_buffer_desc_ok(&d)) {
        return invalid;
    }
    if (@available(macOS 10.15, iOS 13.0, *)) {
        id<MTLHeap> heap = (id<MTLHeap>)heap_ptr;
        const MTLResourceOptions opts = MTLResourceStorageModePrivate | MTLResourceHazardTrackingModeUntracked;
        id<MTLBuffer> mtl_buf = [heap newBufferWithLength:(NSUInteger)d.size options:opts offset:(NSUInteger)offset];
        if (!mtl_buf) {
            return invalid;
        }
        objc_setAssociatedObject(mtl_buf, &_sgu_mtl_heap_owner_key, heap, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
        sg_buffer_desc injected = d;
        /* Sokol consumes this +1 reference on success. */
        injected.mtl_buffer = (const void*)mtl_buf;
        const sg_buffer buffer = sg_make_buffer(&injected);
        if (sg_query_buffer_state(buffer) != SG_RESOURCESTATE_VALID) {
            [mtl_buf release];
        }
        return buffer;
    }
    return invalid;
}
#elif defined(SOKOL_VULKAN)
typedef struct {
    VkDeviceMemory mem;
    uint64_t size;
    uint32_t type_index;
} _sgu_vk_heap_t;
/* Memory types every image seen by sg_aliasing_heap_footprint can bind to. */
static uint32_t _sgu_vk_heap_type_bits = 0xFFFFFFFFu;

/* Mirrors the VkImageCreateInfo of _sg_vk_create_image, from a desc that has
   sokol's defaults applied. */
_SOKOL_PRIVATE void _sgu_vk_heap_image_info(const sg_image_desc* d, VkImageCreateInfo* ci) {
    memset(ci, 0, sizeof(*ci));
    ci->sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    ci->flags = _sg_vk_image_create_flags(d->type);
    ci->imageType = _sg_vk_image_type(d->type);
    ci->format = _sg_vk_format(d->pixel_format);
    ci->extent.width = (uint32_t)d->width;
    ci->extent.height = (uint32_t)d->height;
    if (d->type == SG_IMAGETYPE_3D) {
        ci->extent.depth = (uint32_t)d->num_slices;
        ci->arrayLayers = 1;
    } else {
        ci->extent.depth = 1;
        ci->arrayLayers = (uint32_t)d->num_slices;
    }
    ci->mipLevels = (uint32_t)d->num_mipmaps;
    ci->samples = (VkSampleCountFlagBits)d->sample_count;
    ci->tiling = VK_IMAGE_TILING_OPTIMAL;
    ci->usage = _sg_vk_image_usage(&d->usage);
    ci->sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    ci->initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
}

SOKOL_API_IMPL bool sg_aliasing_heap_supported(void) {
    return _sg.vk.dev != 0;
}

SOKOL_API_IMPL bool sg_aliasing_heap_footprint(const sg_image_desc* desc, uint64_t* size, uint64_t* align) {
    if (!desc || !size || !align || !sg_aliasing_heap_supported()) {
        return false;
    }
    const sg_image_desc d = sg_query_image_defaults(desc);
    VkImageCreateInfo ci;
    _sgu_vk_heap_image_info(&d, &ci);
    VkImage probe = 0;
    if (vkCreateImage(_sg.vk.dev, &ci, 0, &probe) != VK_SUCCESS) {
        return false;
    }
    VkMemoryRequirements reqs;
    vkGetImageMemoryRequirements(_sg.vk.dev, probe, &reqs);
    vkDestroyImage(_sg.vk.dev, probe, 0);
    _sgu_vk_heap_type_bits &= reqs.memoryTypeBits;
    *size = (uint64_t)reqs.size;
    *align = (uint64_t)reqs.alignment;
    return reqs.size > 0;
}

SOKOL_API_IMPL void* sg_make_aliasing_heap(uint64_t bytes, const char* label) {
    if (0 == bytes || !sg_aliasing_heap_supported()) {
        return 0;
    }
    const int type_index = _sg_vk_mem_find_memory_type_index(_sgu_vk_heap_type_bits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (-1 == type_index) {
        return 0;
    }
    /* Placed storage buffers take device addresses, so the block allows them. */
    _SG_STRUCT(VkMemoryAllocateFlagsInfo, flags_info);
    flags_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO;
    flags_info.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
    _SG_STRUCT(VkMemoryAllocateInfo, alloc_info);
    alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    alloc_info.pNext = &flags_info;
    alloc_info.allocationSize = (VkDeviceSize)bytes;
    alloc_info.memoryTypeIndex = (uint32_t)type_index;
    VkDeviceMemory mem = 0;
    if (vkAllocateMemory(_sg.vk.dev, &alloc_info, 0, &mem) != VK_SUCCESS) {
        return 0;
    }
    _sg_vk_set_object_label(VK_OBJECT_TYPE_DEVICE_MEMORY, (uint64_t)mem, label);
    _sgu_vk_heap_t* heap = (_sgu_vk_heap_t*)malloc(sizeof(_sgu_vk_heap_t));
    if (!heap) {
        vkFreeMemory(_sg.vk.dev, mem, 0);
        return 0;
    }
    heap->mem = mem;
    heap->size = bytes;
    heap->type_index = (uint32_t)type_index;
    return heap;
}

SOKOL_API_IMPL void sg_destroy_aliasing_heap(void* heap_ptr) {
    if (!heap_ptr) {
        return;
    }
    _sgu_vk_heap_t* heap = (_sgu_vk_heap_t*)heap_ptr;
    /* Sokol destroys a heap image's VkImage through the same queue, and a
       queue item runs only after the frames that could use it. */
    _sg_vk_delete_queue_add(_sg_vk_memory_destructor, (void*)heap->mem);
    free(heap);
}

SOKOL_API_IMPL sg_image sg_make_aliased_image(void* heap_ptr, uint64_t offset, const sg_image_desc* desc) {
    sg_image invalid = { SG_INVALID_ID };
    if (!heap_ptr || !desc || !sg_aliasing_heap_supported() || _sg.cur_pass.in_pass) {
        return invalid;
    }
    const _sgu_vk_heap_t* heap = (const _sgu_vk_heap_t*)heap_ptr;
    const sg_image_desc d = sg_query_image_defaults(desc);
    if (d.data.ptr || d.usage.write_unsealed || d.gl_texture || d.mtl_texture || d.d3d11_texture || d.wgpu_texture) {
        return invalid;
    }
    sg_image result = sg_alloc_image();
    _sg_image_t* img = _sg_lookup_image(result.id);
    if (!img) {
        return result;
    }
    _sg_image_common_init(&img->cmn, &d);
    /* As _sg_vk_create_image: new images start with no access, layout UNDEFINED. */
    img->vk.cur_access = _SG_VK_ACCESS_NONE;
    img->vk.mem = 0; /* the heap owns the memory; sokol's discard must not free it */
    sg_resource_state state = SG_RESOURCESTATE_FAILED;
    VkImageCreateInfo ci;
    _sgu_vk_heap_image_info(&d, &ci);
    if (vkCreateImage(_sg.vk.dev, &ci, 0, &img->vk.img) == VK_SUCCESS) {
        _sg_vk_set_object_label(VK_OBJECT_TYPE_IMAGE, (uint64_t)img->vk.img, d.label);
        VkMemoryRequirements reqs;
        vkGetImageMemoryRequirements(_sg.vk.dev, img->vk.img, &reqs);
        const bool fits = reqs.alignment != 0 && (offset % reqs.alignment) == 0 &&
                          offset + reqs.size <= heap->size && ((reqs.memoryTypeBits >> heap->type_index) & 1u);
        if (fits && vkBindImageMemory(_sg.vk.dev, img->vk.img, heap->mem, (VkDeviceSize)offset) == VK_SUCCESS) {
            state = SG_RESOURCESTATE_VALID;
        }
    }
    img->slot.state = state;
    _sg_resource_stats_inc(images.inited);
    _SG_TRACE_ARGS(init_image, result, &d);
    return result;
}

_SOKOL_PRIVATE bool _sgu_heap_buffer_desc_ok(const sg_buffer_desc* d) {
    return d->size > 0 && !d->data.ptr && !d->usage.write_transient && !d->usage.write_unsealed &&
           !d->usage.staging_buffer && !d->usage.staging_index_buffer &&
           !d->gl_buffer && !d->mtl_buffer && !d->d3d11_buffer && !d->wgpu_buffer;
}

SOKOL_API_IMPL bool sg_memoryless_supported(void) {
    return _sg.vk.dev != 0 &&
           _sg_vk_mem_find_memory_type_index(0xFFFFFFFFu, VK_MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT) != -1;
}

SOKOL_API_IMPL sg_image sg_make_memoryless_image(const sg_image_desc* desc) {
    sg_image invalid = { SG_INVALID_ID };
    if (!desc || !sg_memoryless_supported() || _sg.cur_pass.in_pass) {
        return invalid;
    }
    const sg_image_desc d = sg_query_image_defaults(desc);
    const bool attachment = d.usage.color_attachment || d.usage.depth_stencil_attachment;
    if (!attachment || d.usage.storage_image || d.usage.resolve_attachment || d.data.ptr || d.gl_texture ||
        d.mtl_texture || d.d3d11_texture || d.wgpu_texture) {
        return invalid;
    }
    sg_image result = sg_alloc_image();
    _sg_image_t* img = _sg_lookup_image(result.id);
    if (!img) {
        return result;
    }
    _sg_image_common_init(&img->cmn, &d);
    img->vk.cur_access = _SG_VK_ACCESS_NONE;
    img->vk.mem = 0;
    sg_resource_state state = SG_RESOURCESTATE_FAILED;
    VkImageCreateInfo ci;
    _sgu_vk_heap_image_info(&d, &ci);
    /* Transient images may only be attachments, so drop every other usage. */
    ci.usage = VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT |
               (d.usage.depth_stencil_attachment ? VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT
                                                 : VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);
    if (vkCreateImage(_sg.vk.dev, &ci, 0, &img->vk.img) == VK_SUCCESS) {
        _sg_vk_set_object_label(VK_OBJECT_TYPE_IMAGE, (uint64_t)img->vk.img, d.label);
        VkMemoryRequirements reqs;
        vkGetImageMemoryRequirements(_sg.vk.dev, img->vk.img, &reqs);
        const int type_index =
            _sg_vk_mem_find_memory_type_index(reqs.memoryTypeBits, VK_MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT);
        if (-1 != type_index) {
            _SG_STRUCT(VkMemoryAllocateInfo, alloc_info);
            alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
            alloc_info.allocationSize = reqs.size;
            alloc_info.memoryTypeIndex = (uint32_t)type_index;
            /* Sokol's image discard frees img->vk.mem through its delete queue. */
            if (vkAllocateMemory(_sg.vk.dev, &alloc_info, 0, &img->vk.mem) == VK_SUCCESS) {
                if (vkBindImageMemory(_sg.vk.dev, img->vk.img, img->vk.mem, 0) == VK_SUCCESS) {
                    state = SG_RESOURCESTATE_VALID;
                }
            }
        }
    }
    img->slot.state = state;
    _sg_resource_stats_inc(images.inited);
    _SG_TRACE_ARGS(init_image, result, &d);
    return result;
}

SOKOL_API_IMPL bool sg_aliasing_heap_buffer_footprint(const sg_buffer_desc* desc, uint64_t* size, uint64_t* align) {
    if (!desc || !size || !align || !sg_aliasing_heap_supported()) {
        return false;
    }
    const sg_buffer_desc d = sg_query_buffer_defaults(desc);
    if (!_sgu_heap_buffer_desc_ok(&d)) {
        return false;
    }
    _SG_STRUCT(VkBufferCreateInfo, ci);
    ci.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    ci.size = (VkDeviceSize)d.size;
    ci.usage = _sg_vk_buffer_usage(&d.usage);
    ci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    VkBuffer probe = 0;
    if (vkCreateBuffer(_sg.vk.dev, &ci, 0, &probe) != VK_SUCCESS) {
        return false;
    }
    VkMemoryRequirements reqs;
    vkGetBufferMemoryRequirements(_sg.vk.dev, probe, &reqs);
    vkDestroyBuffer(_sg.vk.dev, probe, 0);
    _sgu_vk_heap_type_bits &= reqs.memoryTypeBits;
    *size = (uint64_t)reqs.size;
    *align = (uint64_t)reqs.alignment;
    return reqs.size > 0;
}

SOKOL_API_IMPL sg_buffer sg_make_aliased_buffer(void* heap_ptr, uint64_t offset, const sg_buffer_desc* desc) {
    sg_buffer invalid = { SG_INVALID_ID };
    if (!heap_ptr || !desc || !sg_aliasing_heap_supported() || _sg.cur_pass.in_pass) {
        return invalid;
    }
    const _sgu_vk_heap_t* heap = (const _sgu_vk_heap_t*)heap_ptr;
    const sg_buffer_desc d = sg_query_buffer_defaults(desc);
    if (!_sgu_heap_buffer_desc_ok(&d)) {
        return invalid;
    }
    sg_buffer result = sg_alloc_buffer();
    _sg_buffer_t* buf = _sg_lookup_buffer(result.id);
    if (!buf) {
        return result;
    }
    _sg_buffer_common_init(&buf->cmn, &d);
    buf->vk.cur_access = _sg_vk_default_buffer_access_mask(buf);
    buf->vk.mem = 0; /* the heap owns the memory; sokol's discard must not free it */
    sg_resource_state state = SG_RESOURCESTATE_FAILED;
    _SG_STRUCT(VkBufferCreateInfo, ci);
    ci.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    ci.size = (VkDeviceSize)buf->cmn.size;
    ci.usage = _sg_vk_buffer_usage(&buf->cmn.usage);
    ci.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    if (vkCreateBuffer(_sg.vk.dev, &ci, 0, &buf->vk.buf) == VK_SUCCESS) {
        _sg_vk_set_object_label(VK_OBJECT_TYPE_BUFFER, (uint64_t)buf->vk.buf, d.label);
        VkMemoryRequirements reqs;
        vkGetBufferMemoryRequirements(_sg.vk.dev, buf->vk.buf, &reqs);
        const bool fits = reqs.alignment != 0 && (offset % reqs.alignment) == 0 &&
                          offset + reqs.size <= heap->size && ((reqs.memoryTypeBits >> heap->type_index) & 1u);
        if (fits && vkBindBufferMemory(_sg.vk.dev, buf->vk.buf, heap->mem, (VkDeviceSize)offset) == VK_SUCCESS) {
            state = SG_RESOURCESTATE_VALID;
            if (buf->cmn.usage.storage_buffer) {
                _SG_STRUCT(VkBufferDeviceAddressInfo, addr_info);
                addr_info.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO;
                addr_info.buffer = buf->vk.buf;
                buf->vk.dev_addr = vkGetBufferDeviceAddress(_sg.vk.dev, &addr_info);
            }
        }
    }
    buf->slot.state = state;
    _sg_resource_stats_inc(buffers.inited);
    _SG_TRACE_ARGS(init_buffer, result, &d);
    return result;
}
#else
SOKOL_API_IMPL bool sg_memoryless_supported(void) { return false; }
SOKOL_API_IMPL sg_image sg_make_memoryless_image(const sg_image_desc* desc) {
    sg_image invalid = { SG_INVALID_ID };
    (void)desc;
    return invalid;
}
SOKOL_API_IMPL bool sg_aliasing_heap_supported(void) { return false; }
SOKOL_API_IMPL bool sg_aliasing_heap_footprint(const sg_image_desc* desc, uint64_t* size, uint64_t* align) {
    (void)desc; (void)size; (void)align;
    return false;
}
SOKOL_API_IMPL void* sg_make_aliasing_heap(uint64_t bytes, const char* label) { (void)bytes; (void)label; return 0; }
SOKOL_API_IMPL void sg_destroy_aliasing_heap(void* heap) { (void)heap; }
SOKOL_API_IMPL sg_image sg_make_aliased_image(void* heap, uint64_t offset, const sg_image_desc* desc) {
    sg_image invalid = { SG_INVALID_ID };
    (void)heap; (void)offset; (void)desc;
    return invalid;
}
SOKOL_API_IMPL bool sg_aliasing_heap_buffer_footprint(const sg_buffer_desc* desc, uint64_t* size, uint64_t* align) {
    (void)desc; (void)size; (void)align;
    return false;
}
SOKOL_API_IMPL sg_buffer sg_make_aliased_buffer(void* heap, uint64_t offset, const sg_buffer_desc* desc) {
    sg_buffer invalid = { SG_INVALID_ID };
    (void)heap; (void)offset; (void)desc;
    return invalid;
}
#endif

SOKOL_API_IMPL void sg_aliasing_heap_sync_open_pass(void) {
    #if defined(SOKOL_METAL)
    if (!sg_isvalid() || !_sg.cur_pass.in_pass) {
        return;
    }
    id enc = _sg.cur_pass.is_compute ? (id)_sg.mtl.compute_cmd_encoder : (id)_sg.mtl.render_cmd_encoder;
    _sgu_mtl_heap_apply_pending(enc);
    #endif
}

#ifdef _MSC_VER
#pragma warning(pop)
#endif

#endif /* SOKOL_GFX_UTILS_IMPL */
