/*
 * extracting a game's files into streams/ from a disc image of your own copy: every .NSD and .NSF in the S0-S3
 * folders, named in lower case. crash 2's and 3's go in streams/crash2 and streams/crash3, for playing as their
 * characters and for crash 2's slide, from their usa version only. a disc of another game than the one wanted isn't
 * extracted
 */
#include <SDL2/SDL.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include "extract.h"
#include "disc_image.h"
#include "paths.h"

#define FOLDER_ENTRIES_MAX 512
#define STREAM_FILES_MAX 512
#define SYSTEM_CNF_MAX 2048

#define CRASH_1 1

/* a crash 2 or 3 disc, known by the program its SYSTEM.CNF boots */
typedef struct {
  const char *exe;
  int game;
  int usa; /* only the usa version's models are listed */
} sequel_disc;

/* each game's north american (SCUS), european (SCES) and japanese (SCPS) disc */
static const sequel_disc sequel_discs[] = {
  { "SCUS_941.54", 2, 1 },
  { "SCES_009.67", 2, 0 },
  { "SCPS_100.47", 2, 0 },
  { "SCUS_942.44", 3, 1 },
  { "SCES_014.20", 3, 0 },
  { "SCPS_100.73", 3, 0 },
};

/* the stream files found on a disc */
typedef struct {
  disc_entry files[STREAM_FILES_MAX];
  int count;
} stream_file_list;

static int IsStreamFolder(const disc_entry *entry) {
  static const char *names[] = { "S0", "S1", "S2", "S3" };
  int i;

  if (!entry->is_folder) { return 0; }
  for (i = 0; i < 4; i++) {
    if (SDL_strcmp(entry->name, names[i]) == 0) { return 1; }
  }
  return 0;
}

static int IsStreamFile(const disc_entry *entry) {
  size_t length = SDL_strlen(entry->name);
  const char *extension;

  if (entry->is_folder || length < 4) { return 0; }
  extension = entry->name + length - 4;
  return SDL_strcasecmp(extension, ".NSD") == 0 || SDL_strcasecmp(extension, ".NSF") == 0;
}

/* adds folder's stream files to list; 0 if it can't be read */
static int AddStreamFilesIn(disc_image *image, const disc_entry *folder,
  stream_file_list *list) {
  static disc_entry entries[FOLDER_ENTRIES_MAX];
  int count = ReadFolderEntries(image, folder, entries, FOLDER_ENTRIES_MAX);
  int i;

  if (count < 0) { return 0; }
  for (i = 0; i < count && list->count < STREAM_FILES_MAX; i++) {
    if (IsStreamFile(&entries[i])) { list->files[list->count++] = entries[i]; }
  }
  return 1;
}

/* the stream files in the root's S0-S3 folders; 0 if a folder can't be read */
static int FindStreamFiles(disc_image *image, const disc_entry *root,
  stream_file_list *list) {
  static disc_entry folders[FOLDER_ENTRIES_MAX];
  int count = ReadFolderEntries(image, root, folders, FOLDER_ENTRIES_MAX);
  int i;

  list->count = 0;
  if (count < 0) { return 0; }
  for (i = 0; i < count; i++) {
    if (IsStreamFolder(&folders[i]) && !AddStreamFilesIn(image, &folders[i], list)) { return 0; }
  }
  return 1;
}

static void LowerCaseName(const char *name, char *lower, size_t size) {
  size_t i;

  for (i = 0; name[i] && i + 1 < size; i++) { lower[i] = tolower((unsigned char)name[i]); }
  lower[i] = 0;
}

static int WriteFileData(const char *path, const unsigned char *data, unsigned int size) {
  FILE *file = fopen(path, "wb");
  int written;

  if (!file) { return 0; }
  written = fwrite(data, 1, size, file) == size;
  return fclose(file) == 0 && written;
}

typedef enum { COPY_DONE, COPY_ENDS_EARLY, COPY_CANT_WRITE } copy_result;

static copy_result CopyStreamFile(disc_image *image, const disc_entry *file,
  const char *out_folder, char *path, size_t path_size) {
  char name[DISC_NAME_MAX];
  unsigned char *data = static_cast<unsigned char*>(malloc(file->size + 1));
  copy_result result = COPY_DONE;

  LowerCaseName(file->name, name, sizeof(name));
  JoinPath(path, path_size, out_folder, name);
  if (!data || !ReadDiscData(image, file->lba, file->size, data)) {
    result = COPY_ENDS_EARLY;
  } else if (!WriteFileData(path, data, file->size)) {
    result = COPY_CANT_WRITE;
  }
  free(data);
  return result;
}

/* the root's SYSTEM.CNF, up to SYSTEM_CNF_MAX - 1 bytes; 0 if there's none */
static int ReadSystemCnf(disc_image *image, const disc_entry *root, char cnf[SYSTEM_CNF_MAX]) {
  static disc_entry entries[FOLDER_ENTRIES_MAX];
  unsigned int length;
  int i, count;

  count = ReadFolderEntries(image, root, entries, FOLDER_ENTRIES_MAX);
  for (i = 0; i < count; i++) {
    if (entries[i].is_folder || SDL_strcasecmp(entries[i].name, "SYSTEM.CNF") != 0) { continue; }
    length = SDL_min(entries[i].size, SYSTEM_CNF_MAX - 1);
    if (!ReadDiscData(image, entries[i].lba, length, (unsigned char*)cnf)) { return 0; }
    cnf[length] = 0;
    return 1;
  }
  return 0;
}

/* crash 2 or 3, by the program the disc boots; 0 for anything else, crash 1's own disc included */
static const sequel_disc *SequelOf(disc_image *image, const disc_entry *root) {
  static char cnf[SYSTEM_CNF_MAX];
  size_t i;

  if (!ReadSystemCnf(image, root, cnf)) { return 0; }
  for (i = 0; i < SDL_arraysize(sequel_discs); i++) {
    if (SDL_strstr(cnf, sequel_discs[i].exe)) { return &sequel_discs[i]; }
  }
  return 0;
}

static void SayExtracted(int count, const sequel_disc *sequel, const char *out_folder, char *message, size_t size) {
  if (sequel) {
    SDL_snprintf(message, size, "Extracted %d Crash %d files to %s.", count, sequel->game, out_folder);
  } else {
    SDL_snprintf(message, size, "Extracted %d files to %s.", count, out_folder);
  }
}

static int CopyStreamFiles(disc_image *image, const stream_file_list *list, const sequel_disc *sequel,
  const char *image_path, const char *out_folder, char *message, size_t size) {
  char path[PATH_MAX_LEN];
  int i;

  MakeFolder(out_folder);
  for (i = 0; i < list->count; i++) {
    copy_result result = CopyStreamFile(image, &list->files[i], out_folder, path, sizeof(path));

    if (result == COPY_ENDS_EARLY) {
      SDL_snprintf(message, size, "%s ends early; is it a complete disc image?", image_path);
      return -1;
    }
    if (result == COPY_CANT_WRITE) {
      SDL_snprintf(message, size, "Couldn't write %s.", path);
      return -1;
    }
  }
  SayExtracted(list->count, sequel, out_folder, message, size);
  return list->count;
}

/* whether the disc is game's, its usa version if crash 2 or 3; message says why not */
static int IsSupportedDisc(const sequel_disc *sequel, int game, char *message, size_t size) {
  int disc_game = sequel ? sequel->game : CRASH_1;

  if (disc_game != game) {
    SDL_snprintf(message, size, "This is Crash %d's disc; choose Crash %d's USA version.", disc_game, game);
    return 0;
  }
  if (sequel && !sequel->usa) {
    SDL_snprintf(message, size, "This is Crash %d's European or Japanese version; choose its USA version.", game);
    return 0;
  }
  return 1;
}

static int ExtractFromOpenImage(disc_image *image, const char *image_path, const char *out_folder, int game,
  char *message, size_t size) {
  static stream_file_list list;
  char sequel_folder[PATH_MAX_LEN], name[16];
  const sequel_disc *sequel;
  disc_entry root;

  if (!ReadRootFolder(image, &root)) {
    SDL_snprintf(message, size, "%s is not a recognised disc image (no ISO9660 volume found).", image_path);
    return -1;
  }
  if (!FindStreamFiles(image, &root, &list)) {
    SDL_snprintf(message, size, "%s ends early; is it a complete disc image?", image_path);
    return -1;
  }
  if (list.count == 0) {
    SDL_strlcpy(message, "No .NSD/.NSF files found in S0-S3; is this a Crash Bandicoot disc?", size);
    return -1;
  }
  sequel = SequelOf(image, &root);
  if (!IsSupportedDisc(sequel, game, message, size)) { return -1; }
  if (sequel) {
    MakeFolder(out_folder); /* a crash 2 or 3 disc's folder goes inside it */
    SDL_snprintf(name, sizeof(name), "crash%d", sequel->game);
    JoinPath(sequel_folder, sizeof(sequel_folder), out_folder, name);
  }
  return CopyStreamFiles(image, &list, sequel, image_path, sequel ? sequel_folder : out_folder, message, size);
}

int ExtractStreams(const char *image_path, const char *out_folder, int game, char *message, size_t size) {
  disc_image image;
  int count;

  if (!OpenDiscImage(&image, image_path)) {
    SDL_snprintf(message, size, "Couldn't open %s.", image_path);
    return -1;
  }
  count = ExtractFromOpenImage(&image, image_path, out_folder, game, message, size);
  CloseDiscImage(&image);
  return count;
}
