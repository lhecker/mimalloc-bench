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

int main(int argc, char** argv)
{
	// The "segment size" in mimalloc describes the block size for virtual memory allocations from the OS.
	// This "global" segment then gets subdivided into thread-local segments from which user-allocations are served.
	// The global segment size is 4/32MiB and the local is 32/64KiB for 32/64-bit systems respectively.
	//
	// Since Windows has no overcommit, and because traditionally the OS allocator
	// is very conservative, this line simulates us allocating memory page-by-page.
	//
	// If mimalloc were to be used as the OS allocator, we would ideally add a 2nd version of
	// `mi_option_eager_commit_delay` that sets a global segment allocation delay.
	mi_option_set_enabled_default(mi_option_eager_commit, false);

	benchmark::MaybeReenterWithoutASLR(argc, argv);
	char arg0_default[] = "benchmark";
	char* args_default = reinterpret_cast<char*>(arg0_default);
	if (!argv) {
		argc = 1;
		argv = &args_default;
	}
	benchmark::Initialize(&argc, argv);
	if (benchmark::ReportUnrecognizedArguments(argc, argv)) return 1;
	benchmark::RunSpecifiedBenchmarks();
	benchmark::Shutdown();
	return 0;
}
