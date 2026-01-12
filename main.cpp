#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>

#include <benchmark/benchmark.h>
#include <mimalloc.h>

#include "recording.h"

__declspec(noinline) void* os_alloc(size_t size) { return HeapAlloc(GetProcessHeap(), 0, size); }
__declspec(noinline) void* os_alloc_zeroed(size_t size) { return HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, size); }
__declspec(noinline) void os_free(void* ptr) { HeapFree(GetProcessHeap(), 0, ptr); }
__declspec(noinline) void* os_realloc(void* ptr, size_t size) { return HeapReAlloc(GetProcessHeap(), 0, ptr, size); }
__declspec(noinline) size_t os_size(void* ptr) { return HeapSize(GetProcessHeap(), 0, ptr); }

__declspec(noinline) void* mimalloc_alloc(size_t size) { return mi_malloc(size); }
__declspec(noinline) void* mimalloc_alloc_zeroed(size_t size) { return mi_zalloc(size); }
__declspec(noinline) void mimalloc_free(void* ptr) { mi_free(ptr); }
__declspec(noinline) void* mimalloc_realloc(void* ptr, size_t size) { return mi_realloc(ptr, size); }
__declspec(noinline) size_t mimalloc_size(void* ptr) { return mi_malloc_size(ptr); }

static void recording_os(benchmark::State& state) {
	for (auto _ : state) {
		run_recording<os_alloc, os_alloc_zeroed, os_realloc, os_free, os_size>();
	}
}
BENCHMARK(recording_os);

static void recording_mimalloc(benchmark::State& state) {
	for (auto _ : state) {
		run_recording<mimalloc_alloc, mimalloc_alloc_zeroed, mimalloc_realloc, mimalloc_free, mimalloc_size>();
	}
}
BENCHMARK(recording_mimalloc);

BENCHMARK_MAIN();
