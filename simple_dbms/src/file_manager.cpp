#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "file_manager.h"

#ifdef _WIN32
#include <direct.h>
#define CREATE_DIR(path) _mkdir(path)
#else
#include <sys/stat.h>
#define CREATE_DIR(path) mkdir(path, 0755)
#endif

int createDirectory(const char* path) {
    return CREATE_DIR(path) == 0;
}

int fileExists(const char* path) {
    FILE* file = fopen(path, "r");
    if (file) {
        fclose(file);
        return 1;
    }
    return 0;
}

FileHandle* openFile(const char* filename, const char* mode) {
    FileHandle* handle = (FileHandle*)malloc(sizeof(FileHandle));
    if (!handle) return NULL;
    
    handle->file = fopen(filename, mode);
    if (!handle->file) {
        free(handle);
        return NULL;
    }
    
    strcpy(handle->filename, filename);
    return handle;
}

void closeFile(FileHandle* handle) {
    if (handle && handle->file) {
        fclose(handle->file);
    }
    free(handle);
}

int readLine(FileHandle* handle, char* buffer, int maxLength) {
    if (!handle || !handle->file) return 0;
    
    if (fgets(buffer, maxLength, handle->file)) {
        buffer[strcspn(buffer, "\n")] = '\0';
        return 1;
    }
    return 0;
}

int writeLine(FileHandle* handle, const char* data) {
    if (!handle || !handle->file) return 0;
    
    return fprintf(handle->file, "%s\n", data) > 0;
}

int getFileSize(FileHandle* handle) {
    if (!handle || !handle->file) return 0;
    
    long current = ftell(handle->file);
    fseek(handle->file, 0, SEEK_END);
    long size = ftell(handle->file);
    fseek(handle->file, current, SEEK_SET);
    
    return (int)size;
}
