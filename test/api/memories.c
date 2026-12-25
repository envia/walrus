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

static wasm_memory_t* new_memory(wasm_store_t* store, bool is_64, uint32_t min, uint32_t max)
{
    wasm_limits_t limits = { min, max };
    wasm_memorytype_t* type = is_64 ? wasm_memorytype_new_64(&limits) : wasm_memorytype_new(&limits);
    wasm_memory_t* memory = wasm_memory_new(store, type);
    wasm_memorytype_delete(type);
    return memory;
}

/* (module (import "" "" (memory <flags> 1 <max>))) */
static wasm_module_t* new_importer(wasm_store_t* store, unsigned char flags, unsigned char max)
{
    const unsigned char bytes[] = {
        0, 'a', 's', 'm', 1, 0, 0, 0, 2, (flags & 1) ? 7 : 6, 1, 0, 0, 2, flags, 1, max
    };
    wasm_byte_vec_t binary;
    wasm_byte_vec_new(&binary, sizeof(bytes) - ((flags & 1) ? 0 : 1), (const char*)bytes);
    wasm_module_t* module = wasm_module_new(store, &binary);
    wasm_byte_vec_delete(&binary);
    check(module != NULL, "module with an imported memory");
    return module;
}

static int links(wasm_store_t* store, wasm_memory_t* memory, unsigned char flags, unsigned char max)
{
    wasm_module_t* module = new_importer(store, flags, max);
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
    wasm_memory_t* memory = new_memory(store, false, 1, wasm_limits_max_default);
    check(links(store, memory, 0, 0), "no maximum, imported without one");
    check(!links(store, memory, 1, 8), "no maximum, imported with one");
    check(!wasm_memory_grow(memory, 65536), "65537 pages by growing");
    check(wasm_memory_grow(memory, 1) && wasm_memory_size(memory) == 2, "growing by a page");
    wasm_memory_delete(memory);

    memory = new_memory(store, false, 1, 8);
    check(links(store, memory, 0, 0), "8 pages at most, imported without a maximum");
    check(links(store, memory, 1, 8), "8 pages at most, imported with the same maximum");
    check(!links(store, memory, 1, 7), "8 pages at most, imported with a smaller maximum");
    wasm_memory_delete(memory);

    check(!new_memory(store, false, 65537, wasm_limits_max_default), "65537 pages from the start");
}

static void check_memory64(wasm_store_t* store)
{
    wasm_memory_t* memory = new_memory(store, false, 1, 8);
    check(!wasm_memory_is_64(memory), "a memory with 32-bit addresses");
    check(!links(store, memory, 4, 0), "32-bit addresses, imported with 64-bit ones");
    wasm_memory_delete(memory);

    memory = new_memory(store, true, 1, 8);
    check(wasm_memory_is_64(memory), "a memory with 64-bit addresses");
    check(links(store, memory, 4, 0), "64-bit addresses, imported without a maximum");
    check(links(store, memory, 5, 8), "64-bit addresses, imported with the same maximum");
    check(!links(store, memory, 5, 7), "64-bit addresses, imported with a smaller maximum");
    check(!links(store, memory, 0, 0), "64-bit addresses, imported with 32-bit ones");
    wasm_memorytype_t* type = wasm_memory_type(memory);
    wasm_memory_delete(memory);
    memory = wasm_memory_new(store, type);
    wasm_memorytype_delete(type);
    check(wasm_memory_is_64(memory), "64-bit addresses from the type of a memory");
    wasm_memory_delete(memory);

    memory = new_memory(store, true, 1, wasm_limits_max_default);
    check(links(store, memory, 4, 0), "64-bit addresses, no maximum, imported without one");
    check(!links(store, memory, 5, 8), "64-bit addresses, no maximum, imported with one");
    if (sizeof(size_t) > 4) {
        check(wasm_memory_grow(memory, 65536) && wasm_memory_size(memory) == 65537, "growing over 4 GiB");
        size_t last = wasm_memory_data_size(memory) - 1;
        check(last / 65536 == 65536, "bytes of a memory over 4 GiB");
        wasm_memory_data(memory)[last] = 1;
    }
    wasm_memory_delete(memory);
}

static void check_import_limits(wasm_store_t* store, unsigned char flags, unsigned char max, uint32_t expected_max)
{
    wasm_module_t* module = new_importer(store, flags, max);
    wasm_importtype_vec_t types;
    wasm_module_imports(module, &types);
    const wasm_limits_t* limits = wasm_memorytype_limits(wasm_externtype_as_memorytype_const(wasm_importtype_type(types.data[0])));
    check(limits->min == 1, "minimum of an imported memory");
    check(limits->max == expected_max, "maximum of an imported memory");
    wasm_importtype_vec_delete(&types);
    wasm_module_delete(module);
}

int main(void)
{
    wasm_engine_t* engine = wasm_engine_new();
    wasm_store_t* store = wasm_store_new(engine);
    check_maximum(store);
    check_import_limits(store, 1, 8, 8);
    check_import_limits(store, 0, 0, wasm_limits_max_default);
    check_memory64(store);
    wasm_store_delete(store);
    wasm_engine_delete(engine);
    return 0;
}
