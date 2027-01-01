/*
  VitaTweaks: Custom Warning  (time-slot modification)
  Original copyright (C) 2018, TheFloW
  Modified to select the warning text by local time of day.

  This program is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.
*/

#include <psp2/kernel/modulemgr.h>
#include <psp2/kernel/clib.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/io/dirent.h>
#include <psp2/io/fcntl.h>
#include <psp2/sysmodule.h>
#include <psp2/rtc.h>
#include <stdio.h>
#include <string.h>

#include <taihen.h>

static tai_hook_ref_t sceSysmoduleLoadModuleInternalWithArgRef;
static tai_hook_ref_t scePafToplevelGetTextRef;

static SceUID hooks[2];

static wchar_t *custom_warning = NULL;

static SceUID text_block = -1;

static wchar_t *scePafToplevelGetTextPatched(void *a0, void *a1) {
  if (a1) {
    uint32_t id = *(uint32_t *)(a1 + 0xC);
    if (id == 0x76A1B071 || id == 0x72411882)
      return custom_warning;
  }

  return TAI_CONTINUE(wchar_t *, scePafToplevelGetTextRef, a0, a1);
}

/*
  Time slots (local time):
    06:00 - 11:59  morning.txt
    12:00 - 17:59  noon.txt
    18:00 - 22:59  evening.txt
    2-hour granularity, 13 files including default
  RTC failure / missing file -> default.txt, then legacy custom_warning.txt
*/
static const char *hour_file[24] = {
  "late.txt",        // 00
  "smallhours.txt",  // 01
  "smallhours.txt",  // 02
  "predawn.txt",     // 03
  "predawn.txt",     // 04
  "dawn.txt",        // 05
  "dawn.txt",        // 06
  "morning.txt",     // 07
  "morning.txt",     // 08
  "forenoon.txt",    // 09
  "forenoon.txt",    // 10
  "noon.txt",        // 11
  "noon.txt",        // 12
  "afternoon.txt",   // 13
  "afternoon.txt",   // 14
  "teatime.txt",     // 15
  "teatime.txt",     // 16
  "dusk.txt",        // 17
  "dusk.txt",        // 18
  "evening.txt",     // 19
  "evening.txt",     // 20
  "night.txt",       // 21
  "night.txt",       // 22
  "late.txt"         // 23
};

static const char *get_slot_name(void) {
  SceDateTime t;

  /* PSV clock runs on UTC here, so apply a fixed UTC+8 (480 min) offset
     instead of trusting the console's time zone setting. */
  if (sceRtcGetCurrentClock(&t, 480) < 0)
    return "default.txt";

  if (t.hour > 23)
    return "default.txt";

  return hour_file[t.hour];
}

static SceUID open_slot(const char *mount, const char *name) {
  char buf[300];

  sceClibSnprintf(buf, sizeof(buf), "%s:tai/custom_warning/%s", mount, name);

  return sceIoOpen(buf, SCE_O_RDONLY, 0);
}

static SceUID get_warn_file(const char *mount) {
  char buf[300];
  SceUID fd;

  // 1. time slot file inside the folder
  fd = open_slot(mount, get_slot_name());
  if (fd >= 0)
    return fd;

  // 2. fallback file inside the folder
  fd = open_slot(mount, "default.txt");
  if (fd >= 0)
    return fd;

  // 3. legacy single file
  sceClibSnprintf(buf, sizeof(buf), "%s:tai/custom_warning.txt", mount);

  return sceIoOpen(buf, SCE_O_RDONLY, 0);
}

static int sceSysmoduleLoadModuleInternalWithArgPatched(SceUInt32 id, SceSize args, void *argp, void *unk) {
  int res = TAI_CONTINUE(int, sceSysmoduleLoadModuleInternalWithArgRef, id, args, argp, unk);

  if (res >= 0 && id == SCE_SYSMODULE_INTERNAL_PAF) {
    void *base = NULL;
    SceUID fd;
    int size;
    int blk_size;

    // search for right file
    fd = get_warn_file("ux0");
    if (fd < 0)
      fd = get_warn_file("ur0");
    if (fd < 0)
      return res;

    size = sceIoLseek32(fd, 0, SCE_SEEK_END);
    sceIoLseek32(fd, 0, SCE_SEEK_SET);

    if (size <= 0) {
      sceIoClose(fd);
      return res;
    }

    blk_size = (size + 2 + 0xFFF) & ~0xFFF;

    text_block = sceKernelAllocMemBlock("custom_warning", SCE_KERNEL_MEMBLOCK_TYPE_USER_RW, blk_size, NULL);
    if (text_block < 0) {
      sceIoClose(fd);
      return res;
    }

    if (sceKernelGetMemBlockBase(text_block, &base) < 0 || !base) {
      sceKernelFreeMemBlock(text_block);
      text_block = -1;
      sceIoClose(fd);
      return res;
    }

    custom_warning = (wchar_t *)base;

    sceIoRead(fd, custom_warning, size);
    sceIoClose(fd);

    ((char *)custom_warning)[size] = 0;
    ((char *)custom_warning)[size + 1] = 0;
    custom_warning[size / 2] = L'\0';  // null terminate the string

    if (custom_warning[0] != 0xFEFF) {
      sceKernelFreeMemBlock(text_block);
      text_block = -1;
      custom_warning = NULL;
      return res;
    }

    custom_warning++;

    hooks[1] = taiHookFunctionImport(&scePafToplevelGetTextRef, "SceShell", 0x4D9A9DD0, 0x19CEFDA7,
                                     scePafToplevelGetTextPatched);
  }

  return res;
}

void _start() __attribute__ ((weak, alias("module_start")));
int module_start(SceSize args, void *argp) {
  hooks[0] = taiHookFunctionImport(&sceSysmoduleLoadModuleInternalWithArgRef, "SceShell", 0x03FCF19D, 0xC3C26339,
                                   sceSysmoduleLoadModuleInternalWithArgPatched);
  hooks[1] = -1;

  return SCE_KERNEL_START_SUCCESS;
}

int module_stop(SceSize args, void *argp) {
  if (hooks[1] >= 0)
    taiHookRelease(hooks[1], scePafToplevelGetTextRef);
  if (hooks[0] >= 0)
    taiHookRelease(hooks[0], sceSysmoduleLoadModuleInternalWithArgRef);

  return SCE_KERNEL_STOP_SUCCESS;
}