#include <stdio.h>
#include <stdlib.h>

#include "wasm.h"

static void check(int condition, const char* message)
{
    if (!condition) {
        fprintf(stderr, "FAIL: %s\n", message);
        exit(1);
    }
}

static wasm_memory_t* new_memory(wasm_store_t* store, uint32_t min, uint32_t max)
{
    wasm_limits_t limits = { min, max };
    wasm_memorytype_t* type = wasm_memorytype_new(&limits);
    wasm_memory_t* memory = wasm_memory_new(store, type);
    wasm_memorytype_delete(type);
    return memory;
}

/* Instantiates (module (import "" "" (memory <flags> 1 <max>))) with the memory. */
static int links(wasm_store_t* store, wasm_memory_t* memory, unsigned char flags, unsigned char max)
{
    const unsigned char bytes[] = {
        0, 'a', 's', 'm', 1, 0, 0, 0, 2, (flags & 1) ? 7 : 6, 1, 0, 0, 2, flags, 1, max
    };
    wasm_byte_vec_t binary;
    wasm_byte_vec_new(&binary, sizeof(bytes) - ((flags & 1) ? 0 : 1), (const char*)bytes);
    wasm_module_t* module = wasm_module_new(store, &binary);
    wasm_byte_vec_delete(&binary);
    check(module != NULL, "module with an imported memory");

    wasm_extern_t* externs[] = { wasm_memory_as_extern(memory) };
    wasm_extern_vec_t imports = WASM_ARRAY_VEC(externs);
    wasm_trap_t* trap = NULL;
    wasm_instance_t* instance = wasm_instance_new(store, module, &imports, &trap);
    if (instance) {
        wasm_instance_delete(instance);
    } else {
        wasm_trap_delete(trap);
    }
    wasm_module_delete(module);
    return instance != NULL;
}

static void check_maximum(wasm_store_t* store)
{
    wasm_memory_t* memory = new_memory(store, 1, wasm_limits_max_default);
    check(links(store, memory, 0, 0), "no maximum, imported without one");
    check(!links(store, memory, 1, 8), "no maximum, imported with one");
    check(!wasm_memory_grow(memory, 65536), "65537 pages by growing");
    check(wasm_memory_grow(memory, 1) && wasm_memory_size(memory) == 2, "growing by a page");
    wasm_memory_delete(memory);

    memory = new_memory(store, 1, 8);
    check(links(store, memory, 0, 0), "8 pages at most, imported without a maximum");
    check(links(store, memory, 1, 8), "8 pages at most, imported with the same maximum");
    check(!links(store, memory, 1, 7), "8 pages at most, imported with a smaller maximum");
    wasm_memory_delete(memory);

    check(!new_memory(store, 65537, wasm_limits_max_default), "65537 pages from the start");
}

int main(void)
{
    wasm_engine_t* engine = wasm_engine_new();
    wasm_store_t* store = wasm_store_new(engine);
    check_maximum(store);
    wasm_store_delete(store);
    wasm_engine_delete(engine);
    return 0;
}
