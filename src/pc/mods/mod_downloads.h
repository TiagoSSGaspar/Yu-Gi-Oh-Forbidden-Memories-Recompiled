#ifndef MEMORIES_PC_MODS_MOD_DOWNLOADS_H
#define MEMORIES_PC_MODS_MOD_DOWNLOADS_H
/* The pictures a mod lists under "downloads" in its mod.json: fetched on a
 * thread of their own into <user dir>/mod-files/<id>/ and stored as PNG
 * card art (art_convert.h). */
#include "pc/mods/json.h"
#include <stddef.h>

#define MOD_DOWNLOADS_MAX 512

/* The network: one GET of `url`, the body to `sink` piece by piece (the
 * signature of UpdateNet_Get, which is the default). */
typedef int (*ModDownloadsSink)(const void *data, size_t size, void *context);
typedef int (*ModDownloadsGet)(const char *url, int timeout_seconds, ModDownloadsSink sink, void *context,
                               char *why, size_t why_size);
void ModDownloads_SetGet(ModDownloadsGet get);  /* NULL: UpdateNet_Get */
/* Tests: the pause between two files (default 150 ms). */
void ModDownloads_SetPause(int milliseconds);

/* mod.json's "downloads" checked as read_manifest reads it: NULL when it is
 * absent or right, else the reason ("downloads.files[3].path is outside the
 * mod"). Rules: an object; "files" an array of at most MOD_DOWNLOADS_MAX
 * objects; "url" a string starting "https://"; "path" a string that passes
 * Paths_Contained and ends ".png"; "source" an optional string. */
const char *ModDownloads_Check(const JsonValue *downloads);

/* <user dir>/mod-files/<id>/<path>: 1, else 0 (too long, no user dir). */
int ModDownloads_Path(const char *id, const char *path, char *out, size_t size);
/* How many of the manifest's files are not there yet. */
int ModDownloads_Missing(const char *id, const JsonValue *downloads);
/* 1 when `path` (relative, as an "art" names it) is one of the files. */
int ModDownloads_Declared(const JsonValue *downloads, const char *path);

/* One job at a time, on a thread of its own: every missing file of the mod,
 * one after another with the pause between, each fetched whole into memory
 * (at most 8 MB), converted by ArtConvert_JpegToPng to <path>.part and
 * renamed over <path>. A file that fails is skipped; the job goes on. */
enum { MOD_DL_IDLE, MOD_DL_RUNNING, MOD_DL_DONE };
int ModDownloads_Start(const char *id, const JsonValue *downloads); /* 1 started, 0 busy or nothing missing */
int ModDownloads_State(void);
void ModDownloads_Progress(int *done, int *failed, int *total);  /* files handled so far */
const char *ModDownloads_Id(void);           /* the job's mod */
const char *ModDownloads_LastWhy(void);       /* the last failure's reason, "" for none */
int ModDownloads_Cancelled(void);
void ModDownloads_Cancel(void);               /* stops before the next file and after the current GET */
void ModDownloads_Reset(void);                /* MOD_DL_DONE -> MOD_DL_IDLE (joins the thread) */

#endif
