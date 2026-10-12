#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>

typedef struct
{
    char *name;
    off_t size;
    time_t mtime;
} FileInfo;

FileInfo *files;
int count = 0;
int capacity = 0;
int sort_type = 0;

int compare_files(const void *a, const void *b)
{
    const FileInfo *f1 = (const FileInfo *)a;
    const FileInfo *f2 = (const FileInfo *)b;

    if (sort_type == 0)
    {
        if (f1->mtime > f2->mtime)
            return -1;
        if (f1->mtime < f2->mtime)
            return 1;
    }
    else if (sort_type == 1)
    {
        return strcmp(f1->name, f2->name);
    }
    else if (sort_type == 2)
    {
        if (f1->size > f2->size)
            return -1;
        if (f1->size < f2->size)
            return 1;
    }

    return strcmp(f1->name, f2->name);
}

int add_file(const char *name, const struct stat *st)
{
    if (count == capacity)
    {
        int new_capacity = capacity == 0 ? 16 : capacity * 2;
        FileInfo *temp = realloc(files, new_capacity * sizeof(FileInfo));

        if (temp == NULL)
            return -1;

        files = temp;
        capacity = new_capacity;
    }

    size_t len = strlen(name);
    files[count].name = malloc(len + 1);

    if (files[count].name == NULL)
        return -1;

    memcpy(files[count].name, name, len + 1);
    files[count].size = st->st_size;
    files[count].mtime = st->st_mtime;
    count++;

    return 0;
}

int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        fprintf(stderr, "用法: %s 目录 time|name|size\n", argv[0]);
        return 1;
    }

    if (strcmp(argv[2], "time") == 0)
        sort_type = 0;
    else if (strcmp(argv[2], "name") == 0)
        sort_type = 1;
    else if (strcmp(argv[2], "size") == 0)
        sort_type = 2;
    else
    {
        fprintf(stderr, "排序方式必须为 time、name 或 size\n");
        return 1;
    }

    struct stat dir_stat;

    if (stat(argv[1], &dir_stat) == -1 || !S_ISDIR(dir_stat.st_mode))
    {
        fprintf(stderr, "指定路径不存在或不是目录\n");
        return 1;
    }

    DIR *dir = opendir(argv[1]);

    if (dir == NULL)
    {
        perror("opendir");
        return 1;
    }

    struct dirent *entry;
    struct stat st;
    int error = 0;

    while ((entry = readdir(dir)) != NULL)
    {
        if (strcmp(entry->d_name, ".") == 0 ||
            strcmp(entry->d_name, "..") == 0)
            continue;

        size_t dir_len = strlen(argv[1]);
        size_t name_len = strlen(entry->d_name);
        int slash = argv[1][dir_len - 1] != '/';

        char *path = malloc(dir_len + slash + name_len + 1);

        if (path == NULL)
        {
            error = 1;
            break;
        }

        snprintf(path, dir_len + slash + name_len + 1,
                 "%s%s%s", argv[1], slash ? "/" : "", entry->d_name);

        if (stat(path, &st) == 0 && S_ISREG(st.st_mode))
        {
            if (add_file(entry->d_name, &st) != 0)
            {
                free(path);
                error = 1;
                break;
            }
        }

        free(path);
    }

    closedir(dir);

    if (error)
    {
        fprintf(stderr, "内存分配失败\n");

        for (int i = 0; i < count; i++)
            free(files[i].name);

        free(files);
        return 1;
    }

    qsort(files, count, sizeof(FileInfo), compare_files);

    printf("%-30s %-15s %s\n", "文件名", "文件大小(Byte)", "修改时间");

    for (int i = 0; i < count; i++)
    {
        char time_str[32];
        struct tm *tm_info = localtime(&files[i].mtime);

        if (tm_info != NULL)
            strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", tm_info);
        else
            strcpy(time_str, "未知");

        printf("%-30s %-15lld %s\n",
               files[i].name,
               (long long)files[i].size,
               time_str);

        free(files[i].name);
    }

    free(files);
    return 0;
}