# WebGPU backend patches

Ladybird uses an externally built `wgpu-native` package. The upstream wgpu fix
for separate depth and stencil read-only usage is not included in the `wgpu-core`
29.0.4 crate consumed by the current `wgpu-native` source. Without it, the
WebGPU CTS reports false resource-usage conflicts when a depth/stencil
attachment is sampled in a compatible read-only scope.

`wgpu-29.0.4-depth-stencil-readonly.patch` backports the upstream fix to the
wgpu v29.0.4 source tree. Apply it from the root of that checkout. The patch
was built and checked against `wgpu-native` commit
`589e6caa4e9fa5596f601e82ca5d3937a1afc829`.

On Windows, build `wgpu-native` against the patched source by passing Cargo
path overrides for the workspace crates:

```powershell
$wgpu = 'H:/src/wgpu'
$env:LIBCLANG_PATH = 'H:/llvm/bin'
$env:BINDGEN_EXTRA_CLANG_ARGS = '-I"H:/llvm/lib/clang/23/include" -I"H:/msvc/VC/Tools/MSVC/14.44.35207/include" -I"H:/msvc/Windows Kits/10/Include/10.0.26100.0/ucrt"'
cargo build --release --target x86_64-pc-windows-msvc `
  --config "patch.crates-io.wgpu-core.path='$wgpu/wgpu-core'" `
  --config "patch.crates-io.wgpu-hal.path='$wgpu/wgpu-hal'" `
  --config "patch.crates-io.wgpu-types.path='$wgpu/wgpu-types'" `
  --config "patch.crates-io.naga.path='$wgpu/naga'" `
  --config "patch.crates-io.wgpu-naga-bridge.path='$wgpu/wgpu-naga-bridge'"
```

Use the resulting DLL and import library with the matching `webgpu.h` and
`wgpu.h` from the `wgpu-native` checkout when configuring Ladybird's
`WGPU_NATIVE_DIR`.

The depth/stencil backport is based on
[gfx-rs/wgpu#9763](https://github.com/gfx-rs/wgpu/pull/9763).

`wgpu-29.0.4-linear-indexing.patch` adds the WGSL `linear_indexing` language
extension and its compute built-ins (`global_invocation_index` and
`workgroup_index`) to the matching wgpu 29.0.4 source. It generates the
correct built-in values for WGSL, SPIR-V, GLSL, HLSL, and MSL; checks direct
dispatch ranges; and sanitizes overflowing indirect dispatches. Pipeline
overrides of `@workgroup_size` are resolved for the selected entry point. The
patch also implements `uniform_buffer_standard_layout`: Naga uses storage
address-space layout constraints for uniform buffers when this language feature
is supported. It also implements `subgroup_uniformity`: the analyzer performs
workgroup/draw and subgroup passes, carries subgroup-uniform results through
calls, applies subgroup diagnostic filters, and handles stage-specific builtin
uniformity. `wgpu` reports the WGSL language feature, and the native bridge maps
the WebGPU `subgroups` feature to subgroup operations and barriers.
Apply this patch from the root of the wgpu 29.0.4 checkout. It includes the
current uncommitted Naga/WGPU conformance backports from the companion checkout,
so it reproduces the tested source state rather than only the linear-indexing
delta.

Validation: `cargo test -p wgpu-core --features std,wgsl --lib` passes 45
tests, including direct-range, indirect-shader, workgroup-size-override, and
safe indirect-validation shader cases; the current WGSL-enabled Naga library
suite passes 139 tests; `cargo check -p wgpu --features wgsl` passes. The patch
passes `git apply --check` against a clean worktree at its base commit. On
Ladybird/Windows with an NVIDIA RTX 3090, the WebGPU CTS compute built-ins
group passes 44/44. The dispatch range validation CTS passes all four direct
subcases and all four indirect subcases (global and workgroup index, valid and
overflowing range), with no failures or skips. CTS built-in validation for both
new built-ins passes the stage, input/output, and type matrices; the only skip
is the CTS-defined vertex-output-without-a-struct case. CTS
`have_all_language_features` now passes `uniform_buffer_standard_layout`, and
the full `layout_constraints` group plus all uniform-address-space
`required_alignment` cases pass. The broader `required_alignment` run initially exposed three failures for `f16` in the immediate address space. Naga now accepts these WGSL-conformant types, and the complete browser CTS group passes 36/36.

`wgpu-native-compilation-info.patch` implements
`wgpuShaderModuleGetCompilationInfo` and retains Naga WGSL parsing and
validation diagnostics, including source locations, on the shader module. It
also captures Naga's unknown-diagnostic-rule warnings, and LibWeb preserves
the warning/info/error type when converting native compilation messages. It
maps the standard C API `WGPUFeatureName_Subgroups` to wgpu's subgroup operation
and barrier capabilities so Ladybird can expose and request WebGPU `subgroups`.
Apply it from the root of the matching `wgpu-native` checkout before building
the DLL used by Ladybird. The CTS `parse` family currently reports 3,192 pass,
3 feature skips, and 139 failures; the six `warning_unknown_rule` cases now
pass. Remaining parse failures include statement-level `@diagnostic`
attributes, which Naga 29.0.4 does not yet implement.

`naga-29.0.4-wgsl-pointer-validation.patch` backports WGSL validation checks
missing from Naga 29.0.4: storage access cannot be `write` only; atomic types
are restricted to `workgroup` and read-write `storage`; ordinary WGSL loads
cannot load atomic values (the `atomicLoad` builtin remains valid); logical
operators require scalar booleans; and atomic pointers must use an allowed
address space. Apply it from the `naga/` directory of the matching wgpu 29.0.4
source checkout before building wgpu-native.

The WebGPU CTS results for the backported Naga checks are:

- Pointer types: 198 pass, 22 feature-dependent skips.
- Atomics: 44 pass.
- Binary short-circuit group: 896 pass, no failures.

`wgpu-naga-bridge-29.0.4-storage-texture-types.patch` allows WGSL module
validation to accept storage texture format types independently of device
feature support. Actual storage usage remains checked when pipelines bind
concrete formats. Apply it from the `wgpu-naga-bridge/` directory of the matching
wgpu 29.0.4 checkout. The CTS shader texture type family passes (834 pass,
24 feature-dependent skips).

Ladybird advertises the WGSL language features currently covered by the CTS
extension group: `pointer_composite_access`,
`readonly_and_readwrite_storage_textures`, and `texture_formats_tier1`. This
extension family passes 347 cases, with 96 feature-dependent skips.

Additional WGSL CTS status (Ladybird, Windows, wgpu-native 29.0.4):

- `bitcast` validation: 244/244 pass after adding a typed bitcast IR node,
  constant evaluation, and rejection of non-numeric operands. Full expression
  CTS still has the outstanding failures listed below.
- `bitcast` execution: 456/458 pass. Abstract-integer execution cases pass;
  two scalar `f16` uniform input cases still fail on the Windows D3D12 runner.

- `const_assert`: 18 pass, no failures.
- `statement`: 1,081 pass, 62 feature-dependent skips, 16 failures.
- `functions`: 363 pass, 629 feature-dependent skips, 10 failures.
- `expression`: 23,622 pass, 10,549 feature-dependent skips, 1,084 failures.
- `parse`: 3,141 pass, 3 skips, 190 failures.

The statement failures identify missing WGSL ÃƒÆ’Ã†â€™Ãƒâ€ Ã¢â‚¬â„¢ÃƒÆ’Ã‚Â¢ÃƒÂ¢Ã¢â‚¬Å¡Ã‚Â¬Ãƒâ€¦Ã‚Â¡ÃƒÆ’Ã†â€™ÃƒÂ¢Ã¢â€šÂ¬Ã…Â¡ÃƒÆ’Ã¢â‚¬Å¡Ãƒâ€šÃ‚Â§9.7 behavior analysis in Naga,
including function/loop behavior propagation and `continue` declarations used
by a loop's `continuing` block. This is tracked upstream in
[gfx-rs/wgpu#9501](https://github.com/gfx-rs/wgpu/issues/9501) and
[gfx-rs/wgpu#9397](https://github.com/gfx-rs/wgpu/issues/9397); these cases
remain conformance gaps in the current fork.

The function failures cover six alias-analysis cases and four pointer/texture
parameter matching cases. Invalid `@id` and non-compute `@workgroup_size`
placements are now rejected by the WGSL parser (the function-attribute subset
passes 48/48). CTS feature skips are reported separately and are not counted as
failures.

The integer-`let` index validation fix makes `access,vector:concrete` pass 60/60
and reduces the broad expression-family failure count by 44, with no newly
failing case identifiers in the rerun. The Naga lowering keeps integer `let`
indices as runtime locals so IR constant folding cannot turn dynamic indexing
into static out-of-bounds validation.

Unknown-rule warnings now surface through `GPUShaderModule.getCompilationInfo()`
and pass all six CTS cases. Upstream tracks statement-level diagnostic
attributes in [gfx-rs/wgpu#5320](https://github.com/gfx-rs/wgpu/issues/5320).
The older focused results (52/68 `valid_locations`, 6/18
`diagnostic_scoping`) predate the scope implementation described below.

Latest WGSL diagnostic-filter work (December 2026): Naga now parses filters on
compound blocks, control statements, switch bodies, loop bodies, and continuing
blocks, and applies them to uniformity diagnostics. Fragment-stage derivative
uniformity checks are enabled. Filter inheritance through function calls uses
the callee's diagnostic scope. On Windows, focused CTS runs pass
`valid_locations` (68/68) and `diagnostic_scoping` (18/18). The broad parse
family reports 3,324 pass, 7 failures, and 3 feature skips, down from 3,141
pass and 190 failures in the earlier run documented above. Exact hexadecimal
`f16` literals are now parsed and checked for exact representability. NUL
characters in comments and unterminated block comments are rejected (CTS: 6/6
NUL cases, 2/2 block-comment cases). Abstract integer defaulting and
`@must_use` declaration checks also pass their focused CTS groups (24/24 and
10/10). `requires` now recognizes `texture_formats_tier1`,
`immediate_address_space`, `fragment_depth`, `subgroup_id`, and
`texture_and_sampler_let`; the API reports support for those features. Naga's
unit tests parse and validate a shader that copies a texture into a local `let`.
CTS `wgsl_matches_api` and `requires` pass 15/15 each. Remaining parser
failures are in WGSL features and parsing/typing gaps;
full WebGPU/WGSL conformance remains in progress.

Recent CTS follow-up: `shadow_builtins` passes 30/30, including texture handle
type shadowing. Ladybird's external-texture compatibility rewrite now replaces
`texture_external` only in type annotations, preserving identifier shadowing.
Constant evaluation now handles abstract-float `mix`, `smoothstep`, and
`determinant`, plus matrix `transpose`; Naga's WGSL unit tests pass 111/111.
The `attribute:expressions` CTS group passes 42/42 after removing wgpu-core's
premature `max_bind_groups` rejection from shader-module creation. The limit is
checked later when pipelines/bind groups are created. The corresponding
backport is `wgpu-29.0.4-shader-module-group-limit.patch`.
The CTS `have_all_language_features` check now reports the normative
`uniform_buffer_standard_layout`, `linear_indexing`, and `swizzle_assignment`
features as supported. Naga lowers swizzle-view assignments, including chained
views, static and dynamic indexing, compound operators, and the required
read/write ordering. Ladybird's focused CTS runs pass all swizzle-assignment
validation and execution cases, including 30/30 dynamic-index execution cases
and the evaluation-order cases. The `subgroup_uniformity` extension is now
advertised and implemented across the Naga validator, wgpu language-feature
reporting, native feature mapping, and Ladybird's WebGPU feature set. Its
analysis runs at workgroup/draw and subgroup scopes, with stage-aware
`subgroup_size` uniformity and subgroup diagnostics. Ladybird's CTS run passes
`uniform_subgroup_ops` (52/52), `compute_builtin_values` (9/9), and
`fragment_builtin_values` (6 passed, one unsupported `primitive_id` skip).
`buffer_view` is now parsed, implemented in the current wgpu backport, and
exposed through the WGSL language-feature API, but its implementation remains
partial. The CTS-only `unrestricted_aliasing` case is absent from the current
WGSL spec's language-extension list.
`unrestricted_pointer_parameters` is now accepted and advertised. The
focused CTS parameter-type group passes
79/79; parameter matching passes 62 cases with one failure involving a generated
workgroup-buffer identifier.

The wgpu-core backport now tracks which query slots have actually been written
and defers query-result resolves until command-buffer submission. Resolves
zero-fill unwritten slots without waiting on unavailable Vulkan query results.
This fixes the CTS regression where an encoded but unsubmitted render pass was
incorrectly treated as having initialized its occlusion-query slot. With the
patched v29 source, the full `occlusion_query` CTS group passes 244/244 and the
`timestampQuery` group passes 20/20 on Vulkan, including unused-slot resolves,
large query sets, and multiple resolves.

`naga-29.0.4-unrestricted-pointer-parameters.patch` makes this WGSL feature
reproducible against Naga 29.0.4. Apply it from the Naga crate root used by the
matching wgpu checkout with:

```sh
git apply --unidiff-zero naga-29.0.4-unrestricted-pointer-parameters.patch
```

It implements the extension directive and removes the Function/Private-only
restriction on function pointer parameters while keeping the existing pointer
type validation. Naga's WGSL-enabled library tests pass 106/106 with the patch.

Latest local `buffer_view` progress (December 2, 2026): WGSL's current spec
states that supported language extensions are automatically available and
`requires` only documents a portability requirement. Naga now follows that
rule for `buffer_view` and `unrestricted_pointer_parameters`; shaders without
those directives parse and validate. Naga's WGSL/SPIR-V library suite passes
143/143, and `cargo check -p wgpu --features wgsl` succeeds. `wgpu-core` now
represents the minimum binding size of a dynamically sized `buffer` as absent,
instead of unwrapping a zero size and panicking. Ladybird avoids forwarding an
invalid compute-pipeline handle to wgpu-native.

The rebuilt Windows release DLL is installed in the Ladybird release package.
On an NVIDIA RTX 3090, Ladybird's headless CTS runs pass all five `sized_buffer`
sizes (24 subcases each), all five `unsized_buffer` sizes (16 subcases each),
and all six applicable `max_size_buffer` cases. The file-level CTS invocation
reached its 10-minute timeout without a summary, so these results come from
isolated CTS queries. The earlier direct Vulkan execution also produced the
expected `[128, 128, 128, 128, 64, 64, 64, 64]` results for sized and unsized
parameters in `uniform`, read-only storage, read-write storage, and `workgroup`
address spaces. `buffer_view` remains partial: other WGSL constructs and
non-Vulkan backend writers still need implementation and CTS coverage.
`spirv-val` is not installed, and Naga's SPIR-V reader cannot round-trip the
matrix's unused `Uniform` runtime-array pointer type. The refreshed
`wgpu-29.0.4-linear-indexing.patch` is the reproducible source patch for the
modified wgpu 29.0.4 worktree.

Buffer-view backend port research (December 2, 2026): Dawn's SPIR-V support
change (`a06caecc4899eb85ef11d917294460c58c9c5fd5`) confirms that lowering
`bufferView` needs more than a WGSL builtin node. Its pipeline propagates
buffer-size metadata before backend lowering, decomposes accesses through
views into byte offsets and lengths, and rewrites pointer arguments so view
metadata survives function calls. Naga 29 currently has no equivalent access
decomposition or direct-variable-access transform; its SPIR-V `BufferLength`
path is a special case for size queries only. The port therefore needs an IR
representation for view provenance and bounds, an access-lowering pass before
SPIR-V emission, and CTS coverage for views in globals, nested accesses, and
function parameters. Dawn's pass order and tests are the reference for that
work. The feature is now exposed in `navigator.gpu.wgslLanguageFeatures`; that
exposure does not mean the implementation is complete.

The first SPIR-V buffer-view access path now handles a direct global fixed-size
buffer, a `u32` view, and indexed fixed arrays of `u32`, with literal or dynamic
`i32`/`u32` byte offsets. Dynamic offsets are aligned down and guarded against
fixed-buffer bounds; array element indices are combined with the view offset.
The Naga validator accepts read/write access through a view and counts all view
operands during uniformity analysis. Six focused tests write SPIR-V, read it
back, and validate the resulting modules, including dynamic nested array
read/write and offset-overflow cases. Other view element types, function
parameters, deeper pointer provenance, `bufferArrayView`, and full WebGPU CTS
coverage remain outstanding.

The SPIR-V buffer-view path now also supports selecting fields from packed
structs made entirely of sequential `u32` members, in addition to scalar and
fixed-array views. Dynamic offsets, view bounds, field offsets, and read/write
access are covered by a round-trip test through Naga's SPIR-V reader and
validator. The focused buffer-view suite passes 7/7 and the Naga multi-backend
check succeeds. Structs with padding and uniform-address-space struct views
remain unsupported; the broader feature is still partial and has not yet
passed WebGPU CTS buffer-view coverage.

The SPIR-V `bufferArrayView` path handles dynamically indexed runtime-sized
arrays of 32-bit scalar or vector elements on sized and unsized storage
buffers. It rounds dynamic offsets down to the required alignment and sizes
down to whole element strides, checks the view range against `bufferLength`,
guards the element index, and bitcasts signed/float values to and from the
backend's `u32` words. Fixed-size uniform and workgroup buffers are also
supported; uniform offsets are rounded down to the required 16-byte minimum
alignment. Runtime Vulkan checks read the uniform view at byte offset 16 and
read/write a workgroup view, validating both address spaces on an NVIDIA RTX
3090. A separate Vulkan check reports `arrayLength` 3 for a 36-byte
`array<Triple>` with a 12-byte stride. Vulkan also verifies indexed reads and
writes of 32-bit scalar members inside that array, and obtains the runtime
array length for a member array nested in a `bufferArrayView` structure. Emitted
SPIR-V round-trips through
Naga's reader and validator, and
the Naga multi-backend check succeeds. Vulkan execution writes
99.25 through the scalar view and reads it back, and reads/writes a vector view
as `[9.0, 8.0, 7.0, 6.0]`. Direct `bufferView`
reads and writes for 32-bit vectors load/store each word with the type-required
offset alignment and view bounds checks. Dynamic offsets on unsized storage
buffers now use `bufferLength` to guard the complete view at runtime; literal
offsets are statically checked for fixed buffers and guarded at runtime for
unsized buffers. `bufferView` and `bufferArrayView` also accept storage-buffer
pointer parameters; the SPIR-V writer threads buffer-length metadata through
those calls. Both forms pass SPIR-V round-trip validation. A Vulkan shader
reads metadata and an `array<f32>` view, writes an element, and reads it back
through helper functions on an NVIDIA RTX 3090, producing `[21.5, 99.25]`.
Fixed-size arrays of 32-bit `vec2`, `vec3`, and `vec4` elements are now indexed
using their element stride; fixed arrays of `f32` and `i32` scalars also pass
read/write SPIR-V round-trip tests. Word-addressable structures with `u32`,
`i32`, and `f32` members
now apply element stride and member offsets, including explicit padding and
alignment. Reads and writes bitcast values through backend words. A Vulkan
shader stores through vector and structure views, exercises a direct scalar
view, and reads back `[1.0, 77.0, 5.5, -7.0]`, verifying the resulting
addresses and values. The Vulkan harness also stores and reads a dynamic
`bufferArrayView<array<vec4f>>`, producing `[9.0, 8.0, 7.0, 6.0]`. Naga's
WGSL/SPIR-V library suite passes 166/166 and the multi-backend check succeeds.
These focused shader tests do not yet validate the Cornell sample or WebGPU
CTS. The general WebGPU/WGSL implementation and full CTS coverage remain
incomplete. Other struct member types, vectors with 16-bit components, and
non-storage pointer parameters remain unsupported in this path.

CTS follow-up (December 2, 2026): Naga now parses pointer-returning generic
calls followed directly by member/index selectors on assignment targets. The
`bufferView:lhs_call` validation group passes 8/8. The combined
The `bufferView` group passes 319/319, and `bufferLength` passes 35/35. Naga
propagates minimum buffer sizes through nested pointer parameters and checks
them at the call site; all 18 `bufferView:early_eval_errors` cases pass,
including pipeline-override validation. The full `bufferArrayView` spec run
passes 1692/1692, including all 1458 `mixed_types_aliasing` cases. This
coverage validates the current buffer-view implementation, not overall WebGPU
or WGSL conformance. The CTS `types,buffer` validation group passes 36/36;
Naga's library tests pass 166/166. These runs caught and fixed missing
compaction tracing for override-sized buffers and rejected override-sized
buffer pointers in uniform and storage address spaces. The CTS pointer-type
group passes 220/220, and immediate declaration validation passes 44/44;
runtime-sized array pointers in uniform/workgroup and immediate pointer type
constraints now match the CTS. The complete `types,*` validation group passes
1538/1600 with 24 skipped; its remaining 38 failures require
`texture_external` or normalized 16-bit storage-texture capabilities absent
from the test adapter.

The WGSL `div_rem` validation group passes 864/864. Naga now rejects constant
integer division and remainder by zero even when the other operand is runtime,
and constant `i32::MIN / -1` and `% -1` overflow during constant evaluation.
The Naga library suite passes 167/167, including a regression test for both
overflowing operations.

The CTS `clamp` validation group passes 226/226. Naga checks constant lower
and upper bounds independently of the clamped value and rechecks them after
pipeline override substitution, matching WGSL's shader-creation and
pipeline-creation error requirements.

The CTS WGSL `expression,precedence` validation group passes 307/307. The
parser now enforces the specification's explicit-parentheses rules for mixed
binary operator groups while preserving parenthesized expressions for normal
lowering.

The CTS WGSL `functions,alias_analysis` validation group passes 644/644. Naga now tracks memory reads and writes through pointer parameters and helper calls, compares pointer roots against each other and module-scope accesses, and ignores address formation when deciding whether a pointer is actually accessed. The Naga library suite passes 168/168.

The CTS WGSL uniformity suite passes all available tests: 610/810 passed, 200 were skipped because the adapter does not support `subgroups`, and none failed. This includes `functions` (40/40), `function_variables` (246/246), `pointers` (58/58), and `function_pointer_parameters` (22/22). Naga tracks local values across branches and loops, propagates writes and uniformity requirements through function calls, and retains dynamic pointer-address uniformity when loading or storing local data. Runtime short-circuit expressions preserve uniformity dependencies even when one operand is a constant. The Naga library suite passes 168/168. This covers the uniformity CTS group, not complete WebGPU/WGSL conformance.

CTS follow-up (December 5, 2026): the Naga integration suite passes 201/201 and
the Naga library suite passes 191/191 with `spv-out`. The integration run now
assembles and validates the SPIR-V snapshots using Khronos SPIRV-Tools v2026.5
and the SPIRV-Headers revision pinned by SPIRV-Tools. The WGSL fixtures and
snapshots were refreshed for the current validator rules, including integer
interpolation, atomic access modes, shader-stage restrictions, and explicit
`f32` inputs to runtime `modf`/`frexp` examples. Naga's WGSL writer no longer
emits trailing spaces after attribute lists. An NVIDIA Vulkan CTS run for
`webgpu:shader,execution,*` is still in progress and has not produced a final
result; it is not counted as a pass. The two external-texture CTS checks pass,
so the render-pipeline external-texture selector was removed from `fail.lst`.
Pixel-level external-texture sampling and full WebGPU/WGSL conformance remain
outstanding.

CTS follow-up (December 5, 2026): the SPIR-V backend now lowers
`textureSampleBaseClampToEdge` for module-scope external textures. A focused
Naga regression test confirms that the emitted SPIR-V contains image-sampling
instructions, that the external texture's plane and parameter bindings are
expanded, and that the generated module parses and validates. This also adds
the external-texture parameter conversion wrapper to SPIR-V wrapper discovery
for image-sampling expressions. `cargo check -p naga --features spv-out` and
the Naga integration suite (201/201) pass. The CTS shader-execution run remains
active without a final result, and runtime pixel sampling still needs
validation because the available Deno CTS adapter skips `VideoFrames` tests.

The SPIR-V external-texture lowering now also expands function parameters and
call arguments into three plane handles plus the conversion-parameter struct.
Regression coverage passes an external texture through two nested helper calls
and exercises `textureSampleBaseClampToEdge`, `textureLoad`, and
`textureDimensions`; the generated SPIR-V parses and validates. The complete
Naga library suite passes 191/191 and the integration suite passes 201/201 with
SPIRV-Tools on `PATH`. Runtime video-pixel validation and complete WebGPU/WGSL
conformance remain outstanding.

Follow-up: the Deno WebGPU adapter now exposes `GPUDevice.importExternalTexture`
for both `GPUTexture` and `GPUTextureView` RGBA sources, and external-texture
objects release their core handle on collection and implement `destroy()`. The
wrapper passes `cargo check -p deno_webgpu`. A `cts_runner` integration test
now exercises both source forms through the JavaScript API, samples a known
RGBA pixel with `textureSampleBaseClampToEdge` and `textureLoad`, checks
`textureDimensions`, and passes the external texture and sampler through WGSL
helper functions. It checks the GPU readback within one 8-bit channel step. All
five `cts_runner` integration tests pass on both Vulkan and DX12 (with Fxc
selected as the DX12 shader compiler); the separate lower-level wgpu smoke
example passes too. The official CTS `createBindGroup:external_texture` group
passes 76/82 cases on both Vulkan and DX12; six skip because
`texture-formats-tier1` is not exposed. The render-pipeline `external_texture`
group passes 2/2 on both backends, so its stale `fails-if(vulkan)` annotation
was removed and the bind-group selector was added to the curated test list.
Video-source color conversion remains outstanding. The current
cumulative patch includes the wrapper, regression test, CTS list update, and
applies cleanly in both directions against its target source revision. Full
WebGPU/WGSL conformance remains in progress.

Workspace build follow-up: `cargo check --workspace` now passes after carrying
the new bind-group-plus-vertex-buffer limit through `wgpu-info`, handling the
`ClearVertexBuffer` render command in `player`, and making Naga's non-owning
arena handles safe for parent-linked diagnostic-filter nodes. Naga's 191
library tests pass with SPIR-V output enabled.

Texture-format Tier 1 follow-up (December 5, 2026): the WebIDL binding now
recognizes the six 16-bit normalized formats (`r16unorm` through
`rgba16snorm`) and converts each to the corresponding `wgpu-types` format.
The native capability rules are exposed through the WebGPU
`texture-formats-tier1` feature. The complete CTS
`texture_formats_tier1:*` selector passes 347/347 on both DX12 and Vulkan;
the complete `capability_checks,features,*` selector passes 689 with 1,159
skipped and zero failures on DX12. The external-texture bind-group selector
passes 82/82 on both backends, including the cases previously skipped when
Tier 1 was not exposed. The Vulkan `shader,execution,*` CTS run is still
active without a final result. Full WebGPU/WGSL conformance remains in
progress.

CTS follow-up (December 5, 2026): fixed the D3D12 inter-stage variable limit to reserve
both the vertex position output and a fragment system-value input. The limit now follows
the WebGPU correspondence mapping for D3D12:
`min(VS_OUTPUT_REGISTER_COUNT - 1, PS_INPUT_REGISTER_COUNT - 2)` (30 on current D3D12
limits). Reference: https://gpuweb.github.io/gpuweb/correspondence/ . The complete
`webgpu:api,validation,render_pipeline,*` selector now passes on DX12: 6,055 passed,
184 skipped, 0 failed (6,239 total); this resolves the two `inter_stage:max_variables_count,input`
failures from the previous run. That focused inter-stage selector passes 6/6 on both DX12
and Vulkan. The fragment `primitive_index` execution tests pass 4/4 on both backends.
The Naga WGSL-to-HLSL snapshot regeneration test passes. A broad Vulkan
`webgpu:shader,execution,*` run ended in a V8 out-of-memory failure, so it has no conformance
result and needs to be split into smaller CTS groups. Full WebGPU/WGSL conformance remains
outstanding.

WGSL execution follow-up (December 5, 2026): inferred `var` and `let` declarations now
concretize abstract `frexp`/`modf` result structs when needed, including the exponent field
to `i32`. The WGSL spec defines abstract `frexp` results and requires concrete types for
runtime declarations and increment operands (https://www.w3.org/TR/2026/CRD-WGSL-20261021/).
A Naga regression test verifies the inferred field type and validates the shader; the Naga
library suite passes 191/191. CTS `statement,*` passes 62/63 with one skipped and no failures
on both DX12 and Vulkan. CTS `frexp,*` passes 40/72 with 32 skipped for unsupported
`shader-f16` and no failures on both backends. Partitioning the previously oversized shader
execution run yields `flow_control,*` 140/140 on Vulkan and `memory_model,*` 66 passed,
92 skipped, 0 failed. The `shader_io,*` partition currently has 439 passed, 594 skipped, and
8 failures in multisample interpolation/fragment builtins; those are under investigation.
Full WebGPU/WGSL conformance remains outstanding.

Fragment-position follow-up (December 5, 2026): the SPIR-V backend now centers
fragment `@builtin(position).xy` using `floor(xy) + 0.5`, matching WebGPU when
Vulkan sample shading reports per-sample `FragCoord` locations. The CTS
`fragment_builtins:inputs,position:*` selector passes 32/32 on both Vulkan and
DX12, so its stale `fails-if(dx12,vulkan)` annotation was removed. Re-running
the full Vulkan `shader_io,*` partition now gives 443 passed, 594 skipped, and
4 failed; all four remaining failures are multisample `sample_mask` cases.
WGSL permits either the full raster coverage mask or just the current sample
bit for that input, so those tests do not establish a spec violation. Full
WebGPU/WGSL conformance remains outstanding.

Texture-store CTS follow-up (December 5, 2026): `textureDimensions` passes
157/196 and `textureLoad` passes 1,284/1,611 on Vulkan, with no failures.
The `textureStore:texel_formats` cases show 20 failures for `rgb10a2unorm` on
both Vulkan and DX12. The tested value `0.5` scales to 511.5 for a 10-bit
UNORM channel; the backend stores 511, while the CTS insists on 512. Vulkan
defines conversion as either of the two closest integer codes (nearest is a
recommendation), and WGSL defines the inverse transfer as clamping without
specifying tie direction. This is a CTS expectation mismatch, not evidence of
a WebGPU violation. The affected parameter selector is annotated
`fails-if(dx12,vulkan)` in the curated CTS list. References:
[WGSL texel formats](https://www.w3.org/TR/2026/CRD-WGSL-20261128/),
[Vulkan fixed-point conversion](https://docs.vulkan.org/spec/latest/chapters/fundamentals.html).
Full WebGPU/WGSL conformance remains outstanding.

Texture-sampling CTS follow-up (December 5, 2026): on Vulkan,
`textureSampleBaseClampToEdge:*` passes 54/108 (54 skipped, 0 failed) and
`textureSampleLevel:*` passes 12,207/26,775 (14,568 skipped, 0 failed).
`textureSampleGrad:*` passes 24,748/52,920 (28,170 skipped) and has two
failures. Both exact failing selectors reproduce on DX12 with the same values:
an `rgba16float` compute-stage case reports a LOD/filter-weight difference, and
an `r8snorm` fragment-stage case with offset reports 0.62966 where the CTS
software filter expects 0.56721. Debug output shows the explicit gradients and
offset reaching the native sample operation. Naga emits SPIR-V
`OpImageSampleExplicitLod` with `Grad`; Chromium's Dawn/Tint SPIR-V lowering
also maps `textureSampleGrad` to `ImageSampleExplicitLod` with the supplied
gradients and offset. The WebGPU sampler section says precise filtering
behavior is implementation-dependent, while Vulkan specifies an accuracy
requirement for LOD computation. The two cases remain unresolved: more
reference-runtime comparison is needed to determine whether these are CTS
tolerance issues or backend/driver conformance failures. No test annotation or
code workaround has been added. References:
[WebGPU sampler rules](https://www.w3.org/TR/2026/CRD-webgpu-20260109/#samplers),
[WGSL `textureSampleGrad`](https://gpuweb.github.io/gpuweb/wgsl/#texturesamplegrad),
[Vulkan sampling rules](https://docs.vulkan.org/spec/latest/chapters/textures.html),
[Dawn/Tint SPIR-V lowering](https://chromium.googlesource.com/experimental/external/gob/dawn/dawn/+/e832cc40921516a63c286dfe5966c2ceb82bb7d3/src/tint/lang/spirv/writer/raise/builtin_polyfill.cc).
Full WebGPU/WGSL conformance remains outstanding.

Texture-gather-compare CTS follow-up (December 5, 2026): on Vulkan,
`textureGatherCompare:sampled_2d_coords:*` passes 180/180 and
`textureGatherCompare:array_2d_coords:*` passes 540/540, with no skipped or
failed cases. The cube-array `textureGatherCompare:array_3d_coords:*` group
also passes 90/90, with no skips or failures. These groups exercise depth
comparisons, filtering, address modes, offsets, shader stages, and array
layers. This is focused texture sampling coverage; it does not resolve the
outstanding `textureSampleGrad` failures or establish full WebGPU/WGSL
conformance. Reference:
[WGSL `textureGatherCompare`](https://www.w3.org/TR/WGSL/#texturegathercompare).

The CTS sampled `textureGather` groups pass on Vulkan:
`sampled_2d_coords` 4,914/9,018 and `sampled_array_2d_coords` 4,914/9,018
(4,104 skipped in each, 0 failed); `sampled_3d_coords` passes 819/1,503
(684 skipped, 0 failed). Skips are cases whose texture formats the adapter
does not support. These selector results are limited to this adapter.

The remaining depth variants of `textureGather` pass on Vulkan:
`depth_2d_coords` 270/270, `depth_array_2d_coords` 270/270,
`depth_3d_coords` 45/45, and `depth_array_3d_coords` 45/45, with no skips or
failures. Together with the sampled groups above, these results cover every
`textureGather` CTS dimension and array form on this adapter.

WGSL validation CTS follow-up (December 5, 2026): the full Vulkan
`webgpu:shader,validation,*` selector passes 32,266/46,476 cases, skips 14,210
for unsupported adapter features, and has no failures. The first run exposed
one regression: Naga rejected `@size(2147483647)` while parsing a storage
buffer struct because its internal 1 GiB type-size ceiling was below what WGSL
permits. WGSL defines no such general ceiling for this storage type; the size
attribute must be positive and at least the member type's size. Naga now keeps
layout sizes representable in its `u32` IR fields while preserving alignment
headroom. The specific case passes, as does the complete `shader_io,size` CTS
group (36/36) on both Vulkan and DX12, and the full validation rerun has zero
failures. References:
[WGSL limits](https://www.w3.org/TR/WGSL/#limits),
[WGSL `@size`](https://www.w3.org/TR/WGSL/#size-attribute).

API validation CTS follow-up (December 5, 2026): the curated Vulkan
`webgpu:api,validation,*` sweep ran all 265 selected CTS selectors after
correcting guaranteed Tier 1 texture-format usages. The previous run had 27
`createTexture:texture_usage` failures where the guaranteed feature table
omitted `TRANSIENT_ATTACHMENT` for normalized 8-bit SNORM and 16-bit UNORM/SNORM
formats. The feature table now includes the usage for those formats, and the
complete rerun reports zero failed cases across its selector summaries; cases
for unsupported adapter capabilities are skipped. The focused
`createTexture:texture_usage:*` group passes 226 cases, skips 104, and has no
failures. A `wgpu-types` unit test covers the nine Tier 1 formats. References:
[WebGPU texture usage flags](https://www.w3.org/TR/webgpu/#texture-usage),
[WebGPU texture format capabilities](https://www.w3.org/TR/webgpu/#texture-format-caps).

API operation CTS follow-up (December 5, 2026): the Vulkan run of all 41
curated `webgpu:api,operation,*` selectors completed with zero failed cases.
This includes adapter enumeration, buffer and texture copies, compute and
render passes, drawing, compilation info, device loss, blend state, and vertex
buffer correctness. Some format-dependent and backend-unsupported cases are
skipped. In particular, `command_buffer,image_copy:offsets_and_sizes` passes
471/669, skipping 198 format cases; `rendering,draw` passes 786/788, skipping
2; and vertex offset/stride correctness passes 82/82 across its two selectors.
This operation sweep complements the API validation CTS sweep above; neither
covers the complete WebGPU CTS.

Shader execution CTS follow-up (December 5, 2026): all 35 curated
`webgpu:shader,execution,*` selectors completed on Vulkan with zero failed
cases. The sweep exercises `atan2`, `dot`, texture sampling, workgroup uniform
loads, boolean conversion, control flow, vertex robust access, and fragment
built-ins. Unsupported f16, subgroup, and backend-specific cases are skipped;
for example, the available `textureSample` selector passes 126/144 and skips
18, while `bool_conversion` passes 64/80 and skips 16. This is partial curated
execution coverage, not the full WGSL execution CTS.

WGSL validation CTS cross-backend follow-up (December 5, 2026): the complete
`webgpu:shader,validation,*` selector also passes on DX12 with 32,266/46,476
cases, skips 14,210 cases for unsupported adapter features, and has zero
failures. This exactly matches the Vulkan run, including the large `@size`
case and the corrected Naga type-size ceiling. Full conformance remains
outstanding.

Tier 1 texture usage cross-backend follow-up (December 5, 2026): the complete
curated `webgpu:api,validation,createTexture:*` selector passes on DX12 with
2,331/3,109 cases, skips 778 unsupported-capability cases, and has zero
failures. This matches the Vulkan result and verifies the transient-attachment
format capability correction on both backends.

API validation CTS cross-backend follow-up (December 5, 2026): the complete
curated `webgpu:api,validation,*` sweep also completed on DX12 across all 265
selected selectors with zero failed cases. Unsupported adapter capabilities
are skipped, as on Vulkan. Together with the full WGSL validation and
`createTexture` selectors, this confirms consistent results across both
backends for the tested validation coverage; it does not constitute complete
WebGPU CTS coverage.

API operation CTS cross-backend follow-up (December 5, 2026): all 41 curated
`webgpu:api,operation,*` selectors also completed on DX12 with zero failed
cases, matching Vulkan. This includes copy operations, compute and render
passes, drawing, blend behavior, compilation info, and vertex buffer
correctness. Backend-unsupported and adapter-capability cases are skipped.

Shader execution CTS cross-backend follow-up (December 5, 2026): all 35
curated `webgpu:shader,execution,*` selectors also completed on DX12 with zero
failed cases, matching Vulkan. For the exercised texture sampling selector,
126/144 cases pass and 18 are skipped; boolean conversion passes 64/80 and
skips 16. f16 and subgroup cases depend on adapter features and remain skipped.

Full CTS audit and queue-order correction (December 5, 2026): running the
pinned CTS global selector `webgpu:*` on Vulkan executed 27,889 cases: 22,120
passed, 5,738 were skipped, and 31 failed. Thirty failures are from
`webgpu:api,validation,capability_checks,limits,maxColorAttachmentBytesPerSample`
with 4x multisampling and `rgba32uint`-based attachment combinations; wgpu
already records this selector in `cts_runner/fail.lst` because WebGPU does not
guarantee multisampling support for `rgba32uint`. The remaining failure,
`webgpu:api,operation,onSubmittedWorkDone:many,parallel_order`, exposed that
independently polled Deno promises could settle out of order despite the
wgpu-core completion callbacks being queued in call order. The Deno GPUQueue
binding now serializes completion waits per queue. The focused
`onSubmittedWorkDone:*` group passes all 5/5 tests on both Vulkan and DX12,
including the reproduced ordering case. The full CTS global selector has not
yet been rerun after this correction. The ordering requirement is in the
[WebGPU Promise Ordering section](https://www.w3.org/TR/webgpu/#promise-ordering).
The full run log is retained outside the repository at
`C:\Users\USER\full-cts-vulkan-20261205.log`.
The `webgpu:api,operation,onSubmittedWorkDone:*` selector is now included in
`cts_runner/test.lst` so CI exercises the ordered-promise behavior.

WGSL immediate-array CTS audit (December 5, 2026): the pinned CTS scenario
`webgpu:api,validation,encoding,programmable,pipeline_immediate:required_slots_set`
uses `var<immediate> data: array<u32, 4>` for its `dynamic_indexing` case. The
current WGSL specification explicitly excludes arrays (and structures with
array members) from immediate data. Naga correctly rejects the declaration; all
28 subcases in that CTS scenario consequently fail during shader validation.
The scenario remains excluded in `cts_runner/fail.lst`, with its rationale
updated, and a dedicated Naga regression test now checks the required rejection.
See the [WGSL immediate data type rule](https://gpuweb.github.io/gpuweb/wgsl/#var-declarations).

WGSL type-size limit correction (December 5, 2026): the earlier 1 GiB Naga cap
rejected the CTS-valid `@size(2147483647)` struct member. Naga now supports
layouts up to 2 GiB, the rounded size required for that case, while still
rejecting larger types before u32 layout arithmetic can overflow. The Naga
maximum-size tests now exercise the 2 GiB boundary. CTS
`webgpu:shader,validation,shader_io,size:*` passes 36/36 on Vulkan, including
the large-size case. `cargo test -p naga -- --skip
snapshots::convert_snapshots_spv` passes 191 library tests, 202 integration
tests, and 6 doctests (24 ignored); the skipped SPIR-V snapshot test requires
the unavailable `spirv-as` executable. The maximum nested-brace execution case
now exercises parsing, validation, and code generation with dynamic stack
growth on Windows.

Nested WGSL struct alignment fix (December 5, 2026): CTS `webgpu:shader,execution,memory_layout,*` exposed that Naga discarded a member's explicit `@align` when computing the alignment of its enclosing struct. For `Inner { @align(64) value: u32 }` nested at offset 64, Naga used the natural `u32` alignment (4), so the shader read the wrong bytes. Naga IR now preserves explicit member alignment and `Layouter` uses it when calculating struct alignment. A regression test verifies both the nested offset and the resulting `Layouter` alignment. The full memory-layout selector now passes 436/774 cases, skips 338 feature-dependent f16 cases, and has zero failures on Vulkan and DX12; this resolves the nine observed failures on each backend. `cargo test -p naga -- --skip snapshots::convert_snapshots_spv` passes 191 library tests, 203 integration tests, and 6 doctests (24 ignored).

Shader execution CTS audit (December 5, 2026): full `shader_io` passes 443/1,041, skips 594, and reports four failures on each of Vulkan and DX12. All four failures are `sample_mask` tests with `@interpolate(..., sample)` and 4x MSAA: the implementation returns the single current-sample bit, which the current [WGSL specification](https://gpuweb.github.io/gpuweb/wgsl/#sample_mask-builtin) explicitly permits in addition to the full coverage mask expected by these CTS cases. `sample_index` passes 32/32 on both backends. The CTS expectation is over-constrained for this portability case; no implementation change was made.

The `robust_access` selector passes 345/486, skips 120, and reports 21 failures on each backend. These are 18 out-of-bounds vector loads from uniform-buffer variables and 3 out-of-bounds stores into workgroup variables. WGSL §6.5.7 allows invalid loads to return values from the originating buffer/variable and invalid stores to target memory locations within the originating variable; the CTS checks for zero loads and untouched canaries, which are stricter than the specified outcomes. No implementation change was made for these cases. The separate `robust_access_vertex` selector passes 320/320 with no skips or failures on both backends.

WGSL maximum brace nesting on small Windows stacks (December 5, 2026): CTS `webgpu:shader,execution,limits:nesting_depth_braces` overflowed the Windows runner stack during deep statement parsing, Naga analysis, and Vulkan SPIR-V generation. Naga now grows the stack at recursive statement, block-analysis, and SPIR-V writer boundaries when WGSL parsing is enabled. Regression coverage parses, validates, and emits SPIR-V for the maximum nested-brace shader. The complete `webgpu:shader,execution,limits,*` group passes 28/28 on both Vulkan and DX12 with no skips or failures. Naga tests pass 191 library tests, 205 integration tests, and 6 doctests (24 ignored); the SPIR-V snapshot test remains skipped because `spirv-as` is unavailable. `cargo fmt --all -- --check` passes.

WGSL `loop` continuing scope fix (December 5, 2026): CTS `webgpu:shader,execution,shadow:loop` exposed that Naga treated declarations in a loop's `continuing` block as if they shared the loop-body declaration scope. The WGSL parser now gives `continuing` its own nested scope: it can see body declarations while allowing a local declaration to shadow one. Regression test validates a same-name declaration and a reference to a body-local variable. The complete `shadow` selector passes 7/7 on Vulkan and DX12. Nearby shader execution groups pass: `padding` 18/20 with two f16 skips on both backends, `float_parse` 5/5, `override` 3/3, and `stage` 2/2. Naga tests pass 191 library tests, 206 integration tests, and 6 doctests (24 ignored); `cargo fmt --all -- --check` passes.

WGSL adjacent subtraction and unary negation (December 5, 2026): `expression,precedence` generated expressions such as `3--7` after removing whitespace. WGSL tokenization is context-aware: after an expression, this is binary subtraction followed by unary negation, while `--` remains the decrement token in a variable-update statement. Naga's additive-expression parser now performs that disambiguation and restores the second minus token. CTS `webgpu:shader,execution,expression,precedence,*` passes 152/152 on Vulkan and 152/152 on DX12; a Naga regression test parses and validates `3i--7i`.

Additional shader execution coverage: `expression,access` passes 511/747 with 236 f16 skips on Vulkan and DX12. Twenty-one low-cardinality built-in groups (82 selected subcases) pass 74 and skip 16 f16 cases on both backends. Partial sweeps were stopped for runtime: `expression,binary` reached 164/3,413 Vulkan cases with no failures observed before interruption, and a broader 87-group built-in batch reached 1,154/2,036 Vulkan cases with no failures observed before interruption. Neither partial sweep is counted as a completed pass; DX12 was not run for those incomplete batches.

HLSL f16 uniform layout correction (December 5, 2026): explicitly forcing
`DENO_WEBGPU_BACKEND=dx12` exposed incorrect padding for half-sized uniform
members and matrices. Naga's HLSL writer now emits 16-bit-aware struct padding,
splits f16 matrix columns where DXC constant-buffer packing differs from WGSL,
and accounts for each column's full stride. Apply
`naga-29.0.4-hlsl-f16-layout.patch` after
`wgpu-29.0.4-linear-indexing.patch`. A dedicated Naga layout test passes, and
all 916 `expression,binary` f16 CTS selectors pass on DX12 with no skips or
failures. The patch applies cleanly on top of the existing backport.

WGSL abstract-type HLSL emission correction (December 5, 2026): the fully
forced DX12 CTS audit exposed abstract floating-point expressions left in Naga
IR. HLSL output now preserves their WGSL evaluation precision using `double`
and `int64_t`, and emits abstract literals with matching HLSL suffixes. Naga's
abstract-type HLSL snapshots now include runtime expressions and a regression
shader using `frexp`. With the Windows SDK 10.0.22000 DXC directory on `PATH`,
all 155 selectors across the 11 `expression,binary,af_*` groups pass on DX12
with zero skips or failures. Naga's complete test command passes 192 library,
206 integration, and 6 doc tests (24 ignored); SPIR-V snapshot conversion was
explicitly skipped because `spirv-as` is unavailable. Apply
`naga-29.0.4-hlsl-abstract-types.patch` after
`naga-29.0.4-hlsl-f16-layout.patch`.

DX12 HLSL execution fixes (December 6, 2026): the expanded built-in CTS sweep
found incorrect HLSL for f16 bitcasts and texture queries, plus driver failures
in packed-dot and half-precision `reflect` intrinsics. The added
`naga-29.0.4-hlsl-execution.patch` also remaps stencil SRVs from the D3D12
stencil plane's green channel to shader red, matching Dawn's D3D12 behavior.
Apply it from the wgpu 29.0.4 root after `naga-29.0.4-hlsl-abstract-types.patch`.

Validation on Windows DX12: all four sampled `textureGather` tests filtered to
`stencil8` pass 126/126 (54 + 9 + 54 + 9 cases), including the 99 previously
failing selectors; `textureNumLayers` passes 88/88 and `textureNumLevels`
passes 14/14. Focused `dot4I8Packed`/`dot4U8Packed` pass 4/4 each, and f16
`reflect` passes 27/27. Naga's HLSL-enabled library tests pass 192/192 and WGSL
snapshot conversion passes. The patch applies cleanly after the documented
backport sequence. The larger built-in sweep continues; these focused results
do not represent full CTS or specification conformance.
DX12 HLSL execution fixes (December 6, 2026): the expanded built-in CTS sweep
found incorrect HLSL for f16 bitcasts and texture queries, plus driver failures
in packed-dot and half-precision `reflect` intrinsics. The added
`naga-29.0.4-hlsl-execution.patch` also remaps stencil SRVs from the D3D12
stencil plane's green channel to shader red, matching Dawn's D3D12 behavior.
Apply it from the wgpu 29.0.4 root after `naga-29.0.4-hlsl-abstract-types.patch`.

Validation on Windows DX12: all four sampled `textureGather` tests filtered to
`stencil8` pass 126/126 (54 + 9 + 54 + 9 cases), including the 99 previously
failing selectors; `textureNumLayers` passes 88/88 and `textureNumLevels`
passes 14/14. Focused `dot4I8Packed`/`dot4U8Packed` pass 4/4 each, and f16
`reflect` passes 27/27. Naga's HLSL-enabled library tests pass 192/192 and WGSL
snapshot conversion passes. The patch applies cleanly after the documented
backport sequence. The broader `textureGather` format/stage matrix remains to
be completed; these focused results do not represent full CTS or specification
conformance.
