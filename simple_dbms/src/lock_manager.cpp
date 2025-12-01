#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "file_manager.h"
#include "lock_manager.h"

int acquireTableLock(const char* tableName, const char* locker) {
    char lockFilename[256];
    sprintf(lockFilename, "%s.Lock", tableName);
    
    FileHandle* lockFile = openFile(lockFilename, "w");
    if (!lockFile) return 0;
    
    writeLine(lockFile, locker);
    closeFile(lockFile);
    
    return 1;
}

int releaseTableLock(const char* tableName) {
    char lockFilename[256];
    sprintf(lockFilename, "%s.Lock", tableName);
    
    return remove(lockFilename) == 0;
}

int isTableLocked(const char* tableName) {
    char lockFilename[256];
    sprintf(lockFilename, "%s.Lock", tableName);
    
    return fileExists(lockFilename);
}
