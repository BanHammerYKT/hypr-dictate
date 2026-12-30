// tinyasr-cli: transcribe audio and print the text to stdout.
// usage: tinyasr-cli <model.tzf> <silero_vad.onnx> <audio.f32le-16k-mono> <lang> [threads]
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tinyasr.h"

// Print the "text" fields from the JSON word array (minimal parser;
// TinyASR returns UTF-8; handles \" \\ \n \uXXXX).
static void emit_words(const char *j) {
  const char *p = j;
  int first = 1;
  while ((p = strstr(p, "\"text\":\"")) != NULL) {
    p += 8;
    if (!first) putchar(' ');
    first = 0;
    while (*p && *p != '"') {
      if (*p == '\\') {
        switch (p[1]) {
        case '"': putchar('"'); p += 2; break;
        case '\\': putchar('\\'); p += 2; break;
        case 'n': putchar('\n'); p += 2; break;
        case 'u': {
          unsigned cp = 0;
          for (int k = 2; k < 6; k++) {
            char h = p[k];
            cp = cp * 16 + (h <= '9' ? h - '0' : (h | 32) - 'a' + 10);
          }
          p += 6;
          if (cp < 0x80) {
            putchar(cp);
          } else if (cp < 0x800) {
            putchar(0xC0 | cp >> 6);
            putchar(0x80 | (cp & 0x3F));
          } else {
            putchar(0xE0 | cp >> 12);
            putchar(0x80 | ((cp >> 6) & 0x3F));
            putchar(0x80 | (cp & 0x3F));
          }
          continue;
        }
        default: p += 2; break;
        }
      } else {
        putchar((unsigned char)*p);
        p++;
      }
    }
    if (*p == '"') p++;
  }
  putchar('\n');
}

int main(int argc, char **argv) {
  if (argc < 5) {
    fprintf(stderr, "usage: %s <model.tzf> <vad.onnx> <audio.f32> <lang> [threads]\n", argv[0]);
    return 2;
  }
  uint32_t threads = argc > 5 ? (uint32_t)atoi(argv[5]) : 8;
  char err[512] = {0};

  tinyasr_models *m = tinyasr_load_file(argv[1], argv[2], err, sizeof err);
  if (!m) {
    fprintf(stderr, "tinyasr load failed: %s\n", err);
    return 1;
  }
  tinyasr_set_threads(m, threads);

  FILE *f = fopen(argv[3], "rb");
  if (!f) {
    fprintf(stderr, "cannot open %s\n", argv[3]);
    tinyasr_free(m);
    return 1;
  }
  fseek(f, 0, SEEK_END);
  long sz = ftell(f);
  rewind(f);
  float *pcm = malloc(sz);
  if (!pcm || fread(pcm, 1, sz, f) != (size_t)sz) {
    fprintf(stderr, "read failed\n");
    fclose(f);
    free(pcm);
    tinyasr_free(m);
    return 1;
  }
  fclose(f);

  tinyasr_file *fi = tinyasr_file_new(m, argv[4], 0, err, sizeof err);
  if (!fi) {
    fprintf(stderr, "tinyasr session failed: %s\n", err);
    free(pcm);
    tinyasr_free(m);
    return 1;
  }
  tinyasr_file_push(fi, pcm, sz / 4);
  tinyasr_file_finish(fi);
  const char *j;
  while ((j = tinyasr_file_next(fi)) != NULL) emit_words(j);

  tinyasr_file_free(fi);
  tinyasr_free(m);
  free(pcm);
  return 0;
}
