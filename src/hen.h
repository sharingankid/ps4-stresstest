// Fournaise - recognising a homebrew loader's answer.
#pragma once
// Command 0 of the loader call returns the interface version (>= 0x100). A real system-call
// error would instead return a small error number, so the value alone tells the two apart,
// whatever the carry flag does on a given loader build. Kept here so a PC test can check it.
static inline int hen_interface_present(long value) { return value >= 0x100 && value <= 0xFFFF; }
