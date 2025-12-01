#ifndef FILE_MANAGER_H
#define FILE_MANAGER_H

struct FileHandle {
    FILE* file;
    char filename[256];
};

int createDirectory(const char* path);
int fileExists(const char* path);
FileHandle* openFile(const char* filename, const char* mode);
void closeFile(FileHandle* handle);
int readLine(FileHandle* handle, char* buffer, int maxLength);
int writeLine(FileHandle* handle, const char* data);
int getFileSize(FileHandle* handle);

#endif
