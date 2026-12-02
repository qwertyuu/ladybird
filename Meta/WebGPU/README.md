# WebGPU backend patch

Ladybird uses an externally built `wgpu-native` package. The upstream wgpu
fix for separate depth and stencil read-only usage is not included in the
`wgpu-core` 29.0.4 crate consumed by the current `wgpu-native` source.
Without it, the WebGPU CTS reports false resource-usage conflicts when a
depth/stencil attachment is sampled in a compatible read-only scope.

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

The backport is based on [gfx-rs/wgpu#9763](https://github.com/gfx-rs/wgpu/pull/9763).

`wgpu-native-compilation-info.patch` implements
`wgpuShaderModuleGetCompilationInfo` and retains Naga WGSL parsing and
validation diagnostics, including source locations, on the shader module.
Apply it from the root of the matching `wgpu-native` checkout before building
the DLL used by Ladybird. The WebGPU CTS shader parse/source cases pass with
this patch.

`naga-29.0.4-wgsl-pointer-validation.patch` backports WGSL atomic and pointer
validation checks missing from Naga 29.0.4: storage access cannot be `write`
only; atomics may only be instantiated in `workgroup` or read-write `storage`;
atomic types cannot be loaded by ordinary WGSL dereferences (the `atomicLoad` builtin remains valid); logical operators require scalar booleans; and atomic pointers must use
an allowed address space. Apply it from the `naga/` directory of the matching
wgpu 29.0.4 source checkout before building wgpu-native. CTS passes for pointer
validation (198 pass, 22 feature-dependent skips) and atomics (44 pass).


wGPU WGSL module validation accepts storage texture format types independently of

device feature support. wgpu-naga-bridge-29.0.4-storage-texture-types.patch`n
keeps normalized 16-bit storage texture types available to shader validation;

actual storage usage remains checked when pipelines bind concrete formats. Apply it

from the wgpu-naga-bridge/ directory of the matching wgpu 29.0.4 checkout.

The CTS shader texture type family passes (834 pass, 24 feature-dependent skips).


The same Naga backport also preserves WGSL short-circuit behavior for constant

expressions and rejects non-boolean logical operands. CTS currently reports 866 pass

and 30 failures in the targeted short_circuiting_and_or group; remaining failures

are in pipeline evaluation of override-dependent RHS expressions. Pointer and atomic

validation remain at 198 pass / 22 skips and 44 pass, respectively.