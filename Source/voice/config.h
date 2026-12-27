/* Settings for the generated voice code. Included first by every file here. */
#pragma once
#define WASM_RT_USE_MMAP 0                 /* plain heap memory, so many copies can run in one project */
#define WASM_RT_MEMCHECK_BOUNDS_CHECK 1    /* check every access instead of installing crash handlers in the host */
#define WASM_RT_NONCONFORMING_UNCHECKED_STACK_EXHAUSTION 1
