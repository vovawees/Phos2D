#pragma once

#include <stddef.h>
#include <stdint.h>

#if defined(_WIN32)
#define PHOS_OS_WINDOWS 1
#define PHOS_EXPORT __declspec(dllexport)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#elif defined(__ANDROID__)
#define PHOS_OS_ANDROID 1
#define PHOS_EXPORT __attribute__((visibility("default")))
#include <sys/mman.h>
#include <unistd.h>
#elif defined(__linux__)
#define PHOS_OS_LINUX 1
#define PHOS_EXPORT __attribute__((visibility("default")))
#include <sys/mman.h>
#include <unistd.h>
#else
#define PHOS_EXPORT __attribute__((visibility("default")))
#include <stdlib.h>
#endif

#if defined(__clang__) || defined(__GNUC__)
#define PHOS_LIKELY(x)   __builtin_expect(!!(x), 1)
#define PHOS_UNLIKELY(x) __builtin_expect(!!(x), 0)
#define PHOS_INLINE      static inline __attribute__((always_inline))
#else
#define PHOS_LIKELY(x)   (x)
#define PHOS_UNLIKELY(x) (x)
#define PHOS_INLINE      static inline
#endif

PHOS_INLINE size_t phos_os_page_size(void) {
    #if defined(PHOS_OS_WINDOWS)
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    return (size_t)si.dwPageSize;
    #elif defined(PHOS_OS_LINUX) || defined(PHOS_OS_ANDROID)
    long ps = sysconf(_SC_PAGESIZE);
    return ps > 0 ? (size_t)ps : 4096u;
    #else
    return 4096u;
    #endif
}

PHOS_INLINE void *phos_vm_reserve(size_t bytes) {
    #if defined(PHOS_OS_WINDOWS)
    return VirtualAlloc(NULL, bytes, MEM_RESERVE, PAGE_NOACCESS);
    #elif defined(PHOS_OS_LINUX) || defined(PHOS_OS_ANDROID)
    void *p = mmap(NULL, bytes, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    return (p == MAP_FAILED) ? NULL : p;
    #else
    return calloc(1, bytes);
    #endif
}

PHOS_INLINE int phos_vm_commit(void *ptr, size_t bytes) {
    #if defined(PHOS_OS_WINDOWS)
    return VirtualAlloc(ptr, bytes, MEM_COMMIT, PAGE_READWRITE) != NULL;
    #elif defined(PHOS_OS_LINUX) || defined(PHOS_OS_ANDROID)
    return mprotect(ptr, bytes, PROT_READ | PROT_WRITE) == 0;
    #else
    (void)ptr; (void)bytes;
    return 1;
    #endif
}

PHOS_INLINE void phos_vm_release(void *ptr, size_t bytes) {
    if (!ptr) return;
    #if defined(PHOS_OS_WINDOWS)
    (void)bytes;
    VirtualFree(ptr, 0, MEM_RELEASE);
    #elif defined(PHOS_OS_LINUX) || defined(PHOS_OS_ANDROID)
    munmap(ptr, bytes);
    #else
    (void)bytes;
    free(ptr);
    #endif
}
