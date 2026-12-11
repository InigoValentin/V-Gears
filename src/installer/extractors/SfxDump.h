#pragma once

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Converts FFVII audio data into individual WAV files.
 *
 * @param fmt_path Path to the audio format table.
 * @param data_path Path to the audio data archive.
 * @param target_dir Directory where WAV files are written.
 * @param loop_starts Where to write, for each sound, the time in seconds it loops from, or -1 if
 * it doesn't loop. It has room for all the sounds (750). It can be NULL.
 * @return 0 on success, nonzero if conversion fails.
 */
int SfxDumpConvert(
  const char* fmt_path, const char* data_path, const char* target_dir, double* loop_starts
);

#ifdef __cplusplus
}
#endif