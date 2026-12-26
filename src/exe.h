/* Run-time access to the original game executable (RFIRE.BIN on the CD root, a Win32 PE, image base
   0x400000). OpenRF ships no data copied from it: the tables the port needs (3D models, collision
   shapes, object/vehicle descriptors, sound tables, tunables, ...) are read from the user's own
   RFIRE.BIN at start-up. The generated *_tables.c / models_data.c files contain only addresses,
   counts and types, plus the loader code that fills the C structures from the mapped image.

   Usage: exe_load() once after the data is mounted (vfs.h) (it runs every registered table loader), then
   exe_ptr()/exe_u32()/... by virtual address. */
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#define EXE_FILE       "RFIRE.BIN"        /* looked up case-insensitively in the data root */
#define EXE_IMAGE_BASE 0x400000u
#define EXE_SIZE       431616u            /* the European build (Return Fire for Windows 95, 1996) */
#define EXE_CRC32      0x64c49a1bu        /* CRC-32 (IEEE) of the whole file */
/* The US build (EXE_SIZE_US / EXE_CRC32_US, exe_us_data.h) is accepted too: its tables are mapped into
   the European build's VA space on load. */

/* Loads EXE_FILE from the mounted data (vfs_read_all), checks size + CRC-32, maps the sections and runs
   the registered table loaders. Idempotent. On failure returns false and exe_error() explains why. */
bool exe_load(void);
const char *exe_error(void);
bool exe_loaded(void);

/* Mapped image [EXE_IMAGE_BASE, EXE_IMAGE_BASE + SizeOfImage); uninitialised data (.bss) reads as 0. */
bool exe_contains(uint32_t va, size_t n);
const void *exe_ptr(uint32_t va);                 /* NULL outside the image */
void exe_read(void *dst, uint32_t va, size_t n);  /* aborts outside the image */
uint32_t exe_u32(uint32_t va);
int32_t exe_s32(uint32_t va);
uint16_t exe_u16(uint32_t va);
uint8_t exe_u8(uint32_t va);
int8_t exe_s8(uint32_t va);
const char *exe_str(uint32_t va);                 /* NUL-terminated string inside the image ("" if none) */

/* Table loaders: each generated table module registers one with EXE_LOADER(fn); exe_load() calls them
   all (in registration order) after the image is mapped. */
typedef struct ExeLoader { void (*fn)(void); struct ExeLoader *next; } ExeLoader;
void exe_register(ExeLoader *l);
#define EXE_LOADER(fn)                                                             \
    static ExeLoader fn##_exe_node = { fn, NULL };                                 \
    __attribute__((constructor)) static void fn##_exe_register(void) { exe_register(&fn##_exe_node); }
