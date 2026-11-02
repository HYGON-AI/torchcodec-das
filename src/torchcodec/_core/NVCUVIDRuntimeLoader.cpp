// Copyright (c) Meta Platforms, Inc. and affiliates.
// All rights reserved.
//
// This source code is licensed under the BSD-style license found in the
// LICENSE file in the root directory of this source tree.
//
// Copyright (c) 2026 Hygon Information Technology Co., Ltd.
// SPDX-License-Identifier: BSD-3-Clause

#ifdef FBCODE_CAFFE2
#include "StableABICompat.h"

// No need to do anything on fbcode. NVCUVID is available there, we can take a
// hard dependency on it.
// The FBCODE_CAFFE2 macro is defined in the upstream fbcode build of torch, so
// we can rely on it, that's what torch does too.

namespace facebook::torchcodec {
bool load_nvcuvid_library() {
  return true;
}
} // namespace facebook::torchcodec
#else

#include "NVCUVIDRuntimeLoader.h"
#include "StableABICompat.h"

#include "nvcuvid_include/cuviddec.h"
#include "nvcuvid_include/nvcuvid.h"

#include <cstdio>
#include <mutex>
#include "StableABICompat.h"

#if defined(WIN64) || defined(_WIN64)
#include <windows.h>
typedef HMODULE tHandle;
#else
#include <dlfcn.h>
typedef void* tHandle;
#endif

namespace facebook::torchcodec {

/* clang-format off */
// This file defines the logic to load the NVCUVID library **at runtime**,
// along with the corresponding NVCUVID functions that we'll need.
//
// We do this because we *do not want* to link (statically or dynamically)
// against libnvcuvid.so: it is not always available on the users machine! If we
// were to link against libnvcuvid.so, that would mean that our
// libtorchcodec_coreN.so would try to look for it when loaded at import time.
// And if it's not on the users machine, that causes `import torchcodec` to
// fail. Source: that's what we did, and we got user reports.
//
// So, we don't link against libnvcuvid.so. But we still want to call its
// functions. So here's how it's done, we'll use macvidCreateVideoParser as an
// example, but it works the same for all. We are largely following the
// instructions from the NVCUVID docs:
// https://docs.nvidia.com/video-technologies/video-codec-sdk/13.0/nvdec-video-decoder-api-prog-guide/index.html#dynamic-loading-nvidia-components
//
// This:
// typedef hipError_t MACAPI tcuvidCreateVideoParser(MACvideoparser*, MACVIDPARSERPARAMS*);
// defines tcuvidCreateVideoParser, which is the *type* of a *function*.
// We define such a function of that type just below with:
// static tcuvidCreateVideoParser* dl_cuvidCreateVideoParser = nullptr;
// "dl" is for "dynamically loaded. For now dl_cuvidCreateVideoParser is
// nullptr, but later it will be a proper function [pointer] that can be called
// with dl_cuvidCreateVideoParser(...);
//
// For that to happen we need to call load_nvcuvid_library(): in there, we first
// dlopen(libnvcuvid.so) which loads the .so somewhere in memory. Then we call
// dlsym(...), which binds dl_cuvidCreateVideoParser to its actual address: it
// literally sets the value of the dl_cuvidCreateVideoParser pointer to the
// address of the actual code section. If all went well, by now, we can safely
// call dl_cuvidCreateVideoParser(...);
// All of that happens at runtime *after* import time, when the first instance
// of the NVDEC HIP interface is created, i.e. only when the user requests
// HIP decoding.
//
// At the bottom of this file we have an `extern "C"` section with function
// definitions like:
//
// hipError_t MACAPI macvidCreateVideoParser(
//  MACvideoparser* videoParser,
//  MACVIDPARSERPARAMS* parserParams)  {...}
//
// These are the actual functions that are compiled against and called by the
// NVDEC HIP interface code. Crucially, these functions signature match exactly
// the NVCUVID functions (as defined in libmaccodec/macviddec.h). Inside of
// macvidCreateVideoParser(...) we simply call the dl_cuvidCreateVideoParser
// function [pointer] that we dynamically loaded earlier.
//
// At runtime, within the NVDEC HIP interface code we have a fallback mechanism
// to switch back to the CPU backend if any of the NVCUVID functions are not
// available, or if libnvcuvid.so itself couldn't be found. This is what FFmpeg
// does too.


// Function pointers types
typedef hipError_t MACAPI tcuvidCreateVideoParser(MACvideoparser*, MACVIDPARSERPARAMS*);
typedef hipError_t MACAPI tcuvidParseVideoData(MACvideoparser, MACVIDSOURCEDATAPACKET*);
typedef hipError_t MACAPI tcuvidDestroyVideoParser(MACvideoparser);
typedef hipError_t MACAPI tcuvidGetDecoderCaps(MACVIDDECODECAPS*);
typedef hipError_t MACAPI tcuvidCreateDecoder(MACvideodecoder*, MACVIDDECODECREATEINFO*);
typedef hipError_t MACAPI tcuvidDestroyDecoder(MACvideodecoder);
typedef hipError_t MACAPI tcuvidDecodePicture(MACvideodecoder, MACVIDPICPARAMS*);
typedef hipError_t MACAPI tcuvidMapVideoFrame(MACvideodecoder, int, unsigned int*, unsigned int*, MACVIDPROCPARAMS*);
typedef hipError_t MACAPI tcuvidUnmapVideoFrame(MACvideodecoder, unsigned int);
typedef hipError_t MACAPI tcuvidMapVideoFrame64(MACvideodecoder, int, unsigned long long*, unsigned int*, MACVIDPROCPARAMS*);
typedef hipError_t MACAPI tcuvidUnmapVideoFrame64(MACvideodecoder, unsigned long long);
/* clang-format on */

// Global function pointers - will be dynamically loaded
static tcuvidCreateVideoParser* dl_cuvidCreateVideoParser = nullptr;
static tcuvidParseVideoData* dl_cuvidParseVideoData = nullptr;
static tcuvidDestroyVideoParser* dl_cuvidDestroyVideoParser = nullptr;
static tcuvidGetDecoderCaps* dl_cuvidGetDecoderCaps = nullptr;
static tcuvidCreateDecoder* dl_cuvidCreateDecoder = nullptr;
static tcuvidDestroyDecoder* dl_cuvidDestroyDecoder = nullptr;
static tcuvidDecodePicture* dl_cuvidDecodePicture = nullptr;
static tcuvidMapVideoFrame* dl_cuvidMapVideoFrame = nullptr;
static tcuvidUnmapVideoFrame* dl_cuvidUnmapVideoFrame = nullptr;
static tcuvidMapVideoFrame64* dl_cuvidMapVideoFrame64 = nullptr;
static tcuvidUnmapVideoFrame64* dl_cuvidUnmapVideoFrame64 = nullptr;

static tHandle g_nvcuvid_handle = nullptr;
static std::mutex g_nvcuvid_mutex;

bool is_loaded() {
  return (
      g_nvcuvid_handle && dl_cuvidCreateVideoParser && dl_cuvidParseVideoData &&
      dl_cuvidDestroyVideoParser && dl_cuvidGetDecoderCaps &&
      dl_cuvidCreateDecoder && dl_cuvidDestroyDecoder &&
      dl_cuvidDecodePicture && dl_cuvidMapVideoFrame &&
      dl_cuvidUnmapVideoFrame && dl_cuvidMapVideoFrame64 &&
      dl_cuvidUnmapVideoFrame64);
}

template <typename T>
T* bind_function(const char* function_name) {
#if defined(WIN64) || defined(_WIN64)
  return reinterpret_cast<T*>(GetProcAddress(g_nvcuvid_handle, function_name));
#else
  return reinterpret_cast<T*>(dlsym(g_nvcuvid_handle, function_name));
#endif
}

bool load_library() {
  // Helper that just calls dlopen or equivalent on Windows. In a separate
  // function because of the #ifdef uglyness.
#if defined(WIN64) || defined(_WIN64)
#ifdef UNICODE
  static LPCWSTR nvcuvidDll = L"nvcuvid.dll";
#else
  static LPCSTR nvcuvidDll = "nvcuvid.dll";
#endif
  g_nvcuvid_handle = LoadLibrary(nvcuvidDll);
  if (g_nvcuvid_handle == nullptr) {
    return false;
  }
#else
  g_nvcuvid_handle = dlopen("libmaccodec.so", RTLD_NOW);
  if (g_nvcuvid_handle == nullptr) {
    g_nvcuvid_handle = dlopen("libmaccodec.so.1", RTLD_NOW);
  }
  if (g_nvcuvid_handle == nullptr) {
    return false;
  }
#endif

  return true;
}

bool load_nvcuvid_library() {
  // Loads NVCUVID library and all required function pointers.
  // Returns true on success, false on failure.
  std::lock_guard<std::mutex> lock(g_nvcuvid_mutex);

  if (is_loaded()) {
    return true;
  }

  if (!load_library()) {
    return false;
  }

  // Load all function pointers. They'll be set to nullptr if not found.
  dl_cuvidCreateVideoParser =
      bind_function<tcuvidCreateVideoParser>("macvidCreateVideoParser");
  dl_cuvidParseVideoData =
      bind_function<tcuvidParseVideoData>("macvidParseVideoData");
  dl_cuvidDestroyVideoParser =
      bind_function<tcuvidDestroyVideoParser>("macvidDestroyVideoParser");
  dl_cuvidGetDecoderCaps =
      bind_function<tcuvidGetDecoderCaps>("macvidGetDecoderCaps");
  dl_cuvidCreateDecoder =
      bind_function<tcuvidCreateDecoder>("macvidCreateDecoder");
  dl_cuvidDestroyDecoder =
      bind_function<tcuvidDestroyDecoder>("macvidDestroyDecoder");
  dl_cuvidDecodePicture =
      bind_function<tcuvidDecodePicture>("macvidDecodePicture");
  dl_cuvidMapVideoFrame =
      bind_function<tcuvidMapVideoFrame>("macvidMapVideoFrame");
  dl_cuvidUnmapVideoFrame =
      bind_function<tcuvidUnmapVideoFrame>("macvidUnmapVideoFrame");
  dl_cuvidMapVideoFrame64 =
      bind_function<tcuvidMapVideoFrame64>("macvidMapVideoFrame64");
  dl_cuvidUnmapVideoFrame64 =
      bind_function<tcuvidUnmapVideoFrame64>("macvidUnmapVideoFrame64");

  return is_loaded();
}

} // namespace facebook::torchcodec

extern "C" {

hipError_t MACAPI macvidCreateVideoParser(
    MACvideoparser* video_parser,
    MACVIDPARSERPARAMS* parser_params) {
  STD_TORCH_CHECK(
      facebook::torchcodec::dl_cuvidCreateVideoParser,
      "macvidCreateVideoParser called but NVCUVID not loaded!");
  return facebook::torchcodec::dl_cuvidCreateVideoParser(
      video_parser, parser_params);
}

hipError_t MACAPI macvidParseVideoData(
    MACvideoparser video_parser,
    MACVIDSOURCEDATAPACKET* cuvid_packet) {
  STD_TORCH_CHECK(
      facebook::torchcodec::dl_cuvidParseVideoData,
      "macvidParseVideoData called but NVCUVID not loaded!");
  return facebook::torchcodec::dl_cuvidParseVideoData(
      video_parser, cuvid_packet);
}

hipError_t MACAPI macvidDestroyVideoParser(MACvideoparser video_parser) {
  STD_TORCH_CHECK(
      facebook::torchcodec::dl_cuvidDestroyVideoParser,
      "macvidDestroyVideoParser called but NVCUVID not loaded!");
  return facebook::torchcodec::dl_cuvidDestroyVideoParser(video_parser);
}

hipError_t MACAPI macvidGetDecoderCaps(MACVIDDECODECAPS* caps) {
  STD_TORCH_CHECK(
      facebook::torchcodec::dl_cuvidGetDecoderCaps,
      "macvidGetDecoderCaps called but NVCUVID not loaded!");
  return facebook::torchcodec::dl_cuvidGetDecoderCaps(caps);
}

hipError_t MACAPI macvidCreateDecoder(
    MACvideodecoder* decoder,
    MACVIDDECODECREATEINFO* decoder_params) {
  STD_TORCH_CHECK(
      facebook::torchcodec::dl_cuvidCreateDecoder,
      "macvidCreateDecoder called but NVCUVID not loaded!");
  return facebook::torchcodec::dl_cuvidCreateDecoder(decoder, decoder_params);
}

hipError_t MACAPI macvidDestroyDecoder(MACvideodecoder decoder) {
  STD_TORCH_CHECK(
      facebook::torchcodec::dl_cuvidDestroyDecoder,
      "macvidDestroyDecoder called but NVCUVID not loaded!");
  return facebook::torchcodec::dl_cuvidDestroyDecoder(decoder);
}

hipError_t MACAPI
macvidDecodePicture(MACvideodecoder decoder, MACVIDPICPARAMS* pic_params) {
  STD_TORCH_CHECK(
      facebook::torchcodec::dl_cuvidDecodePicture,
      "macvidDecodePicture called but NVCUVID not loaded!");
  return facebook::torchcodec::dl_cuvidDecodePicture(decoder, pic_params);
}

#if !defined(__MACVID_DEVPTR64) || defined(__MACVID_INTERNAL)
// We need to protect the definition of the 32bit versions under the above
// conditions (see libmaccodec/macviddec.h). Defining them unconditionally would cause
// conflict compilation errors when libmaccodec/macviddec.h redefines those to the 64bit
// versions.
hipError_t MACAPI macvidMapVideoFrame(
    MACvideodecoder decoder,
    int pix_index,
    unsigned int* frame_ptr,
    unsigned int* pitch,
    MACVIDPROCPARAMS* proc_params) {
  STD_TORCH_CHECK(
      facebook::torchcodec::dl_cuvidMapVideoFrame,
      "macvidMapVideoFrame called but NVCUVID not loaded!");
  return facebook::torchcodec::dl_cuvidMapVideoFrame(
      decoder, pix_index, frame_ptr, pitch, proc_params);
}

hipError_t MACAPI
macvidUnmapVideoFrame(MACvideodecoder decoder, unsigned int frame_ptr) {
  STD_TORCH_CHECK(
      facebook::torchcodec::dl_cuvidUnmapVideoFrame,
      "macvidUnmapVideoFrame called but NVCUVID not loaded!");
  return facebook::torchcodec::dl_cuvidUnmapVideoFrame(decoder, frame_ptr);
}
#endif

hipError_t MACAPI macvidMapVideoFrame64(
    MACvideodecoder decoder,
    int pix_index,
    unsigned long long* frame_ptr,
    unsigned int* pitch,
    MACVIDPROCPARAMS* proc_params) {
  STD_TORCH_CHECK(
      facebook::torchcodec::dl_cuvidMapVideoFrame64,
      "macvidMapVideoFrame64 called but NVCUVID not loaded!");
  return facebook::torchcodec::dl_cuvidMapVideoFrame64(
      decoder, pix_index, frame_ptr, pitch, proc_params);
}

hipError_t MACAPI
macvidUnmapVideoFrame64(MACvideodecoder decoder, unsigned long long frame_ptr) {
  STD_TORCH_CHECK(
      facebook::torchcodec::dl_cuvidUnmapVideoFrame64,
      "macvidUnmapVideoFrame64 called but NVCUVID not loaded!");
  return facebook::torchcodec::dl_cuvidUnmapVideoFrame64(decoder, frame_ptr);
}

} // extern "C"

#endif // FBCODE_CAFFE2
