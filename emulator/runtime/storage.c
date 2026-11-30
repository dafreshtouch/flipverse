/*
 * Flipverse - emulator/runtime/storage.c
 *
 * The SD card. Files and folders live in the host (browser storage, or a folder on disk
 * for the native runner); an open file is read whole and written back when it is closed
 * or synced. /any is /ext, and /data and /assets are the running app's folders
 * /ext/apps_data/<appid> and /ext/apps_assets/<appid>, like on the Flipper.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <storage/storage.h>

#include "runtime.h"

#define PATH_MAX_LEN 256

struct Storage {
    FuriPubSub* pubsub;
};

typedef enum {
    FileTypeClosed,
    FileTypeFile,
    FileTypeDir,
} FileType;

struct File {
    FileType type;
    char path[PATH_MAX_LEN];
    uint8_t* data;
    size_t size;
    size_t capacity;
    size_t pos;
    bool writable;
    bool dirty;
    FS_Error error;
    char* listing; // dossier ouvert : liste du host
    size_t listing_pos;
};

static Storage storage_instance;

void* emu_storage_record(void) {
    return &storage_instance;
}

/* ---------- Paths ---------- */

/* Writes the host path of a Flipper path; false if the path is not on a storage */
static bool resolve(const char* path, char* out, size_t size) {
    if(!path || path[0] != '/') return false;
    char tmp[PATH_MAX_LEN];
    const char* rest = NULL;
    const char* prefix = NULL;
    if(strncmp(path, "/ext", 4) == 0 && (path[4] == '/' || !path[4])) {
        prefix = "/ext";
        rest = path + 4;
    } else if(strncmp(path, "/any", 4) == 0 && (path[4] == '/' || !path[4])) {
        prefix = "/ext";
        rest = path + 4;
    } else if(strncmp(path, "/int", 4) == 0 && (path[4] == '/' || !path[4])) {
        prefix = "/int";
        rest = path + 4;
    } else if(strncmp(path, "/data", 5) == 0 && (path[5] == '/' || !path[5])) {
        snprintf(tmp, sizeof(tmp), "/ext/apps_data/%s", emu_appid);
        prefix = tmp;
        rest = path + 5;
    } else if(strncmp(path, "/assets", 7) == 0 && (path[7] == '/' || !path[7])) {
        snprintf(tmp, sizeof(tmp), "/ext/apps_assets/%s", emu_appid);
        prefix = tmp;
        rest = path + 7;
    } else {
        return false;
    }
    int n = snprintf(out, size, "%s%s", prefix, rest);
    if(n < 0 || (size_t)n >= size) return false;
    // Double barre et barre finale en moins
    char* w = out;
    for(const char* r = out; *r; r++) {
        if(*r == '/' && w > out && w[-1] == '/') continue;
        *w++ = *r;
    }
    *w = '\0';
    if(w - out > 1 && w[-1] == '/') w[-1] = '\0';
    return true;
}

static bool host_exists(const char* full) {
    return host_file_size(full) >= 0 || host_is_dir(full);
}

static void ensure_parent(const char* full) {
    char dir[PATH_MAX_LEN];
    snprintf(dir, sizeof(dir), "%s", full);
    char* slash = strrchr(dir, '/');
    if(!slash || slash == dir) return;
    *slash = '\0';
    if(!host_is_dir(dir)) host_mkdir(dir);
}

/* ---------- Files ---------- */

bool file_info_is_dir(const FileInfo* file_info) {
    return file_info->flags & FSF_DIRECTORY;
}

File* storage_file_alloc(Storage* storage) {
    UNUSED(storage);
    return calloc(1, sizeof(File));
}

void storage_file_free(File* file) {
    if(!file) return;
    if(file->type == FileTypeFile) storage_file_close(file);
    if(file->type == FileTypeDir) storage_dir_close(file);
    free(file);
}

bool storage_file_open(File* file, const char* path, FS_AccessMode access_mode, FS_OpenMode open_mode) {
    furi_check(file);
    if(file->type == FileTypeFile) storage_file_close(file);
    file->error = FSE_OK;
    if(!resolve(path, file->path, sizeof(file->path))) {
        file->error = FSE_INVALID_NAME;
        return false;
    }
    if(host_is_dir(file->path)) {
        file->error = FSE_DENIED;
        return false;
    }
    int32_t size = host_file_size(file->path);
    if(size < 0 && (open_mode & FSOM_OPEN_EXISTING)) {
        file->error = FSE_NOT_EXIST;
        return false;
    }
    if(size >= 0 && (open_mode & FSOM_CREATE_NEW)) {
        file->error = FSE_EXIST;
        return false;
    }
    if(open_mode & FSOM_CREATE_ALWAYS) size = -1;
    file->writable = (access_mode & FSAM_WRITE) != 0;
    file->pos = 0;
    file->size = 0;
    file->dirty = size < 0 && file->writable; // un fichier cree existe meme vide
    file->capacity = (size > 0 ? (size_t)size : 0) + 64;
    file->data = malloc(file->capacity);
    if(size > 0) file->size = (size_t)host_file_read(file->path, file->data, size);
    if(open_mode & FSOM_OPEN_APPEND) file->pos = file->size;
    file->type = FileTypeFile;
    if(file->dirty) storage_file_sync(file);
    return true;
}

bool storage_file_sync(File* file) {
    if(file->type != FileTypeFile) return false;
    if(file->writable && file->dirty) {
        ensure_parent(file->path);
        if(host_file_write(file->path, file->data, (int32_t)file->size) != (int32_t)file->size) {
            file->error = FSE_INTERNAL;
            return false;
        }
        file->dirty = false;
    }
    return true;
}

bool storage_file_close(File* file) {
    if(!file || file->type != FileTypeFile) return false;
    bool ok = storage_file_sync(file);
    free(file->data);
    file->data = NULL;
    file->type = FileTypeClosed;
    return ok;
}

bool storage_file_is_open(File* file) {
    return file->type != FileTypeClosed;
}

bool storage_file_is_dir(File* file) {
    return file->type == FileTypeDir;
}

size_t storage_file_read(File* file, void* buff, size_t bytes_to_read) {
    if(file->type != FileTypeFile) {
        file->error = FSE_INVALID_PARAMETER;
        return 0;
    }
    if(file->pos >= file->size) return 0;
    size_t n = MIN(file->size - file->pos, bytes_to_read);
    memcpy(buff, file->data + file->pos, n);
    file->pos += n;
    return n;
}

size_t storage_file_write(File* file, const void* buff, size_t bytes_to_write) {
    if(file->type != FileTypeFile || !file->writable) {
        file->error = FSE_DENIED;
        return 0;
    }
    size_t end = file->pos + bytes_to_write;
    if(end > file->capacity) {
        size_t capacity = MAX(end * 2, (size_t)64);
        uint8_t* data = realloc(file->data, capacity);
        if(!data) {
            file->error = FSE_INTERNAL;
            return 0;
        }
        file->data = data;
        file->capacity = capacity;
    }
    if(file->pos > file->size) memset(file->data + file->size, 0, file->pos - file->size);
    memcpy(file->data + file->pos, buff, bytes_to_write);
    file->pos = end;
    if(end > file->size) file->size = end;
    file->dirty = true;
    return bytes_to_write;
}

bool storage_file_seek(File* file, uint32_t offset, bool from_start) {
    if(file->type != FileTypeFile) return false;
    size_t pos = from_start ? offset : file->pos + offset;
    if(pos > file->size && !file->writable) pos = file->size;
    file->pos = pos;
    return true;
}

uint64_t storage_file_tell(File* file) {
    return file->pos;
}

bool storage_file_truncate(File* file) {
    if(file->type != FileTypeFile || !file->writable) return false;
    file->size = MIN(file->pos, file->size);
    file->dirty = true;
    return true;
}

uint64_t storage_file_size(File* file) {
    return file->size;
}

bool storage_file_eof(File* file) {
    return file->pos >= file->size;
}

bool storage_file_exists(Storage* storage, const char* path) {
    FileInfo info;
    return storage_common_stat(storage, path, &info) == FSE_OK && !file_info_is_dir(&info);
}

bool storage_file_copy_to_file(File* source, File* destination, size_t size) {
    uint8_t buf[256];
    while(size > 0) {
        size_t n = storage_file_read(source, buf, MIN(size, sizeof(buf)));
        if(n == 0) return false;
        if(storage_file_write(destination, buf, n) != n) return false;
        size -= n;
    }
    return true;
}

FS_Error storage_file_get_error(File* file) {
    return file->error;
}

int32_t storage_file_get_internal_error(File* file) {
    return (int32_t)file->error;
}

const char* storage_file_get_error_desc(File* file) {
    return storage_error_get_desc(file->error);
}

/* ---------- Folders ---------- */

bool storage_dir_open(File* file, const char* path) {
    if(file->type == FileTypeDir) storage_dir_close(file);
    file->error = FSE_OK;
    if(!resolve(path, file->path, sizeof(file->path))) {
        file->error = FSE_INVALID_NAME;
        return false;
    }
    if(!host_is_dir(file->path)) {
        file->error = FSE_NOT_EXIST;
        return false;
    }
    int32_t len = host_file_list(file->path, NULL, 0);
    file->listing = calloc(1, (size_t)(len > 0 ? len : 0) + 1);
    if(len > 0) host_file_list(file->path, file->listing, len + 1);
    file->listing_pos = 0;
    file->type = FileTypeDir;
    return true;
}

bool storage_dir_close(File* file) {
    if(file->type != FileTypeDir) return false;
    free(file->listing);
    file->listing = NULL;
    file->type = FileTypeClosed;
    return true;
}

bool storage_dir_read(File* file, FileInfo* fileinfo, char* name, uint16_t name_length) {
    if(file->type != FileTypeDir) return false;
    char* line = file->listing + file->listing_pos;
    if(!*line) {
        file->error = FSE_NOT_EXIST;
        return false;
    }
    char* end = strchr(line, '\n');
    size_t len = end ? (size_t)(end - line) : strlen(line);
    file->listing_pos += len + (end ? 1 : 0);
    char entry[PATH_MAX_LEN];
    snprintf(entry, sizeof(entry), "%.*s", (int)len, line);
    char* tab1 = strchr(entry, '\t');
    char* tab2 = tab1 ? strchr(tab1 + 1, '\t') : NULL;
    if(!tab1 || !tab2) return false;
    *tab1 = '\0';
    *tab2 = '\0';
    if(fileinfo) {
        fileinfo->size = strtoull(tab1 + 1, NULL, 10);
        fileinfo->flags = tab2[1] == 'd' ? FSF_DIRECTORY : 0;
    }
    if(name && name_length) snprintf(name, name_length, "%s", entry);
    return true;
}

bool storage_dir_rewind(File* file) {
    if(file->type != FileTypeDir) return false;
    file->listing_pos = 0;
    return true;
}

bool storage_dir_exists(Storage* storage, const char* path) {
    FileInfo info;
    return storage_common_stat(storage, path, &info) == FSE_OK && file_info_is_dir(&info);
}

/* ---------- Common ---------- */

FS_Error storage_common_stat(Storage* storage, const char* path, FileInfo* fileinfo) {
    UNUSED(storage);
    char full[PATH_MAX_LEN];
    if(!resolve(path, full, sizeof(full))) return FSE_INVALID_NAME;
    if(strcmp(full, "/ext") == 0 || strcmp(full, "/int") == 0 || host_is_dir(full)) {
        if(fileinfo) {
            fileinfo->flags = FSF_DIRECTORY;
            fileinfo->size = 0;
        }
        return FSE_OK;
    }
    int32_t size = host_file_size(full);
    if(size < 0) return FSE_NOT_EXIST;
    if(fileinfo) {
        fileinfo->flags = 0;
        fileinfo->size = (uint64_t)size;
    }
    return FSE_OK;
}

FS_Error storage_common_timestamp(Storage* storage, const char* path, uint32_t* timestamp) {
    FS_Error error = storage_common_stat(storage, path, NULL);
    if(error == FSE_OK && timestamp) *timestamp = emu_rtc_timestamp();
    return error;
}

bool storage_common_exists(Storage* storage, const char* path) {
    return storage_common_stat(storage, path, NULL) == FSE_OK;
}

FS_Error storage_common_remove(Storage* storage, const char* path) {
    UNUSED(storage);
    char full[PATH_MAX_LEN];
    if(!resolve(path, full, sizeof(full))) return FSE_INVALID_NAME;
    if(!host_exists(full)) return FSE_NOT_EXIST;
    if(host_is_dir(full) && host_file_list(full, NULL, 0) > 0) return FSE_DENIED; // dossier non vide
    return host_file_remove(full) == 0 ? FSE_OK : FSE_INTERNAL;
}

FS_Error storage_common_mkdir(Storage* storage, const char* path) {
    UNUSED(storage);
    char full[PATH_MAX_LEN];
    if(!resolve(path, full, sizeof(full))) return FSE_INVALID_NAME;
    if(host_exists(full)) return FSE_EXIST;
    return host_mkdir(full) == 0 ? FSE_OK : FSE_INTERNAL;
}

static FS_Error copy_file(const char* from, const char* to) {
    int32_t size = host_file_size(from);
    if(size < 0) return FSE_NOT_EXIST;
    uint8_t* data = malloc((size_t)size + 1);
    int32_t n = host_file_read(from, data, size);
    ensure_parent(to);
    int32_t w = host_file_write(to, data, n);
    free(data);
    return w == n ? FSE_OK : FSE_INTERNAL;
}

/* Copies a file or a whole folder (host paths) */
static FS_Error copy_tree(const char* from, const char* to, bool overwrite) {
    if(!host_is_dir(from)) {
        if(!overwrite && host_exists(to)) return FSE_EXIST;
        return copy_file(from, to);
    }
    if(!host_is_dir(to) && host_mkdir(to) != 0) return FSE_INTERNAL;
    int32_t len = host_file_list(from, NULL, 0);
    char* listing = calloc(1, (size_t)(len > 0 ? len : 0) + 1);
    if(len > 0) host_file_list(from, listing, len + 1);
    FS_Error result = FSE_OK;
    for(char* line = listing; *line;) {
        char* end = strchr(line, '\n');
        if(end) *end = '\0';
        char* tab = strchr(line, '\t');
        if(tab) *tab = '\0';
        char a[PATH_MAX_LEN], b[PATH_MAX_LEN];
        snprintf(a, sizeof(a), "%s/%s", from, line);
        snprintf(b, sizeof(b), "%s/%s", to, line);
        FS_Error e = copy_tree(a, b, overwrite);
        if(e != FSE_OK && e != FSE_EXIST) result = e;
        if(!end) break;
        line = end + 1;
    }
    free(listing);
    return result;
}

static FS_Error remove_tree(const char* full) {
    if(host_is_dir(full)) {
        int32_t len = host_file_list(full, NULL, 0);
        char* listing = calloc(1, (size_t)(len > 0 ? len : 0) + 1);
        if(len > 0) host_file_list(full, listing, len + 1);
        for(char* line = listing; *line;) {
            char* end = strchr(line, '\n');
            if(end) *end = '\0';
            char* tab = strchr(line, '\t');
            if(tab) *tab = '\0';
            char child[PATH_MAX_LEN];
            snprintf(child, sizeof(child), "%s/%s", full, line);
            remove_tree(child);
            if(!end) break;
            line = end + 1;
        }
        free(listing);
    }
    return host_file_remove(full) == 0 ? FSE_OK : FSE_INTERNAL;
}

FS_Error storage_common_copy(Storage* storage, const char* old_path, const char* new_path) {
    UNUSED(storage);
    char a[PATH_MAX_LEN], b[PATH_MAX_LEN];
    if(!resolve(old_path, a, sizeof(a)) || !resolve(new_path, b, sizeof(b))) return FSE_INVALID_NAME;
    if(!host_exists(a)) return FSE_NOT_EXIST;
    if(host_exists(b)) return FSE_EXIST;
    return copy_tree(a, b, false);
}

FS_Error storage_common_merge(Storage* storage, const char* old_path, const char* new_path) {
    UNUSED(storage);
    char a[PATH_MAX_LEN], b[PATH_MAX_LEN];
    if(!resolve(old_path, a, sizeof(a)) || !resolve(new_path, b, sizeof(b))) return FSE_INVALID_NAME;
    if(!host_exists(a)) return FSE_NOT_EXIST;
    return copy_tree(a, b, false);
}

FS_Error storage_common_rename(Storage* storage, const char* old_path, const char* new_path) {
    UNUSED(storage);
    char a[PATH_MAX_LEN], b[PATH_MAX_LEN];
    if(!resolve(old_path, a, sizeof(a)) || !resolve(new_path, b, sizeof(b))) return FSE_INVALID_NAME;
    if(!host_exists(a)) return FSE_NOT_EXIST;
    if(strcmp(a, b) == 0) return FSE_OK;
    if(host_exists(b)) {
        if(host_is_dir(b)) return FSE_EXIST;
        host_file_remove(b);
    }
    FS_Error e = copy_tree(a, b, true);
    if(e == FSE_OK) e = remove_tree(a);
    return e;
}

FS_Error storage_common_migrate(Storage* storage, const char* source, const char* dest) {
    if(!storage_common_exists(storage, source)) return FSE_OK;
    FS_Error e = storage_common_merge(storage, source, dest);
    if(e == FSE_OK) storage_simply_remove_recursive(storage, source);
    return e;
}

FS_Error storage_common_fs_info(Storage* storage, const char* fs_path, uint64_t* total_space, uint64_t* free_space) {
    UNUSED(storage);
    UNUSED(fs_path);
    if(total_space) *total_space = 8ULL * 1024 * 1024 * 1024;
    if(free_space) *free_space = 7ULL * 1024 * 1024 * 1024;
    return FSE_OK;
}

void storage_common_resolve_path_and_ensure_app_directory(Storage* storage, FuriString* path) {
    char full[PATH_MAX_LEN];
    if(!resolve(furi_string_get_cstr(path), full, sizeof(full))) return;
    furi_string_set_str(path, full);
    const char* apps_data = "/ext/apps_data/";
    if(strncmp(full, apps_data, strlen(apps_data)) == 0) {
        char dir[PATH_MAX_LEN];
        snprintf(dir, sizeof(dir), "/ext/apps_data/%s", emu_appid);
        if(!host_is_dir(dir)) host_mkdir(dir);
    }
    UNUSED(storage);
}

bool storage_common_equivalent_path(Storage* storage, const char* path1, const char* path2) {
    UNUSED(storage);
    char a[PATH_MAX_LEN], b[PATH_MAX_LEN];
    return resolve(path1, a, sizeof(a)) && resolve(path2, b, sizeof(b)) && strcmp(a, b) == 0;
}

bool storage_common_is_subdir(Storage* storage, const char* parent, const char* child) {
    UNUSED(storage);
    char a[PATH_MAX_LEN], b[PATH_MAX_LEN];
    if(!resolve(parent, a, sizeof(a)) || !resolve(child, b, sizeof(b))) return false;
    size_t n = strlen(a);
    return strncmp(a, b, n) == 0 && (b[n] == '/' || b[n] == '\0');
}

const char* storage_error_get_desc(FS_Error error_id) {
    static const char* names[] = {
        "OK", "filesystem not ready", "file/dir already exist", "file/dir not exist", "invalid parameter",
        "access denied", "invalid name/path", "internal error", "function not implemented", "file is already open",
    };
    return error_id < COUNT_OF(names) ? names[error_id] : "unknown error";
}

FS_Error storage_sd_status(Storage* storage) {
    UNUSED(storage);
    return FSE_OK;
}

FuriPubSub* storage_get_pubsub(Storage* storage) {
    if(!storage->pubsub) storage->pubsub = furi_pubsub_alloc();
    return storage->pubsub;
}

bool storage_simply_remove(Storage* storage, const char* path) {
    FS_Error e = storage_common_remove(storage, path);
    return e == FSE_OK || e == FSE_NOT_EXIST;
}

bool storage_simply_remove_recursive(Storage* storage, const char* path) {
    UNUSED(storage);
    char full[PATH_MAX_LEN];
    if(!resolve(path, full, sizeof(full))) return false;
    if(!host_exists(full)) return true;
    return remove_tree(full) == FSE_OK;
}

bool storage_simply_mkdir(Storage* storage, const char* path) {
    FS_Error e = storage_common_mkdir(storage, path);
    return e == FSE_OK || e == FSE_EXIST;
}

void storage_get_next_filename(Storage* storage, const char* dirname, const char* filename, const char* fileextension, FuriString* nextfilename, uint8_t max_len) {
    FuriString* path = furi_string_alloc_printf("%s/%s%s", dirname, filename, fileextension);
    furi_string_set_str(nextfilename, filename);
    for(uint32_t i = 1; storage_common_exists(storage, furi_string_get_cstr(path)) && i < 1000; i++) {
        furi_string_printf(path, "%s/%s%lu%s", dirname, filename, (unsigned long)i, fileextension);
        furi_string_printf(nextfilename, "%s%lu", filename, (unsigned long)i);
    }
    if(max_len && furi_string_size(nextfilename) > max_len) furi_string_left(nextfilename, max_len);
    furi_string_free(path);
}
