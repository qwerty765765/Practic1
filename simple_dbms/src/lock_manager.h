#ifndef LOCK_MANAGER_H
#define LOCK_MANAGER_H

int acquireTableLock(const char* tableName, const char* locker);
int releaseTableLock(const char* tableName);
int isTableLocked(const char* tableName);

#endif
