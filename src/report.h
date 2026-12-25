// Fournaise - journal written to USB (or /data) and flushed to disk at every line.
#pragma once
// dirs: NULL-terminated list of candidate folders, tried in order.
int  report_open(const char *const *dirs, const char *model);
void report_line(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
const char *report_path(void);   // "" if nothing could be opened
void report_close(void);
