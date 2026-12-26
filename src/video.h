// Fournaise - screen output and start-up log.
#pragma once
int  video_init(void);              // 1 when the screen can be used
void video_present(void);           // shows g_canvas

// Every line goes to the console's debug output, to boot.log and to a short memory of the last
// lines, which the Diagnostics screen displays.
void bootlog(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
int  bootlog_count(void);           // lines still in memory
const char *bootlog_line(int i);    // 0 = oldest
const char *bootlog_path(void);     // "" when no file could be written
