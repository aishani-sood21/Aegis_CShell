#ifndef LOG_H
#define LOG_H

void addtoHistory(const char *command);

void clearHistory();

void myhistory(int argCount, char **args);
#endif
