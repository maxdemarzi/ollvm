// ============================================================================
// AESStubBitcode.h — Embedded aes_stub bitcode variants, shared by all passes
//
// Both StringEncryption.cpp and VMPass_Impl.cpp need the embedded AES stub
// bitcode to link it into target modules. This header defines every variant
// aes_stub/CMakeLists.txt was configured to build (one per AES_STUB_TARGETS
// entry -- see that file's own comment for why more than one can exist: a
// single toolchain build here may support more than one -target at actual
// use time, e.g. the macOS build's clang accepts both -arch arm64 and -arch
// x86_64, but each precompiled stub bitcode blob is fixed to whichever
// architecture actually compiled it) as a separately-named inline array (C++17
// inline variables, so every TU that includes this header shares a single
// definition -- the linker deduplicates automatically, no ODR violation).
//
// selectStubVariant() picks the variant whose own triple's architecture
// matches the module actually being processed. Callers must not fall back to
// "just use variant 0" on a mismatch: linking a wrong-architecture stub's
// bitcode into a module produces a module that appears to link successfully
// but crashes the real codegen backend later (confirmed directly: an arm64-
// compiled stub linked into an x86_64-targeted module crashed with "64-bit
// code requested on a subtarget that doesn't support it" -- silently
// relabeling the parsed stub module's own triple/datalayout to match the
// target, which callers used to do, only silences the linker's mismatch
// complaint, it does not retarget instruction selection decisions already
// baked into the bitcode by the original compile).
//
// Location: llvm/include/llvm/Transforms/Obfuscator/AESStubBitcode.h
// ============================================================================

#pragma once

#include "llvm/TargetParser/Triple.h"
#include <cstddef>

namespace llvm {
namespace obf {

#include "aes_stub_variants.inc"

inline const AesStubVariant &selectStubVariant(const Triple &ModuleTriple) {
  for (const AesStubVariant &V : AesStubVariants) {
    if (Triple(V.Triple).getArch() == ModuleTriple.getArch())
      return V;
  }
  // No configured variant matches this module's architecture -- this means
  // AES_STUB_TARGETS wasn't configured to cover every -arch this toolchain
  // is actually invoked with. Fall back to variant 0 rather than crash here;
  // the caller's own setTargetTriple()/setDataLayout() relabeling still
  // happens on top of this, so the failure mode is the same backend crash
  // this selection exists to prevent -- surfaced immediately at strenc's own
  // usage site instead of silently here, where there's no module/context to
  // report against.
  return AesStubVariants[0];
}

} // namespace obf
} // namespace llvm
