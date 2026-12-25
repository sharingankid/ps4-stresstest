#pragma once
#include <stddef.h>
#include <stdint.h>
const char *sceKernelGetFsSandboxRandomWord(void);
uint32_t sceKernelLoadStartModule(const char *, size_t, const void *, uint32_t, void *, void *);
int sceKernelDlsym(int, const char *, void **);
