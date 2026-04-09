#ifndef LOG_PARSER_H
#define LOG_PARSER_H

#define MAX_COMMAND_LEN 256
#define MAX_RESPONSE_LEN 512
#define MAX_ENTRIES 8192//2048
#define MAX_COMMENTS 50
#define MAX_COMMENT_LEN 256

typedef struct {
    char command[MAX_COMMAND_LEN];
    char response[MAX_RESPONSE_LEN];
    int line_number;  // Número de línea del comando en el .log
} LogEntry;

typedef struct {
    LogEntry entries[MAX_ENTRIES];
    int count;
    char comments[MAX_COMMENTS][MAX_COMMENT_LEN];
    int comment_count;
} LogData;

int parse_log(const char *filename, LogData *logData);
int find_command(const LogData *logData, const char *pattern, int occurrence);
int match_pattern(const char *str, const char *pattern);

#endif // LOG_PARSER_H
