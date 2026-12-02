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

`wgpu-native-compilation-info.patch` implements
`wgpuShaderModuleGetCompilationInfo` and retains Naga WGSL parsing and
validation diagnostics, including source locations, on the shader module. It
also captures Naga's unknown-diagnostic-rule warnings, and LibWeb preserves
the warning/info/error type when converting native compilation messages.
Apply it from the root of the matching `wgpu-native` checkout before building
the DLL used by Ladybird. The CTS `parse` family currently reports 3,147 pass,
3 feature skips, and 184 failures; the six `warning_unknown_rule` cases now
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

- `const_assert`: 18 pass, no failures.
- `statement`: 1,081 pass, 62 feature-dependent skips, 16 failures.
- `functions`: 363 pass, 629 feature-dependent skips, 10 failures.
- `expression`: 23,622 pass, 10,549 feature-dependent skips, 1,084 failures.
- `parse`: 3,141 pass, 3 skips, 190 failures.

The statement failures identify missing WGSL §9.7 behavior analysis in Naga,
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

The parse-family failures include diagnostic statement placements: Naga 29.0.4
currently rejects several valid `@diagnostic` attributes on statements.
Unknown-rule warnings now surface through `GPUShaderModule.getCompilationInfo()`
and pass all six CTS cases. Upstream tracks statement-level diagnostic
attributes in [gfx-rs/wgpu#5320](https://github.com/gfx-rs/wgpu/issues/5320);
the parse family remains incomplete. Focused CTS runs currently show
`valid_locations`: 38 pass, 30 fail, and `diagnostic_scoping`: 6 pass, 12 fail.
The 30 location failures cover 15 statement/block placements for each of the
two standard diagnostic rules. Upstream Naga still represents diagnostic
filters only at module and function scope in its IR and uniformity analyzer, so
full statement-scope support requires carrying filter scopes through IR and
validation, not only changing parser acceptance.
