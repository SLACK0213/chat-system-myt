#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

int search_file(const char *dir, const char *filename)
{
    DIR *dp = opendir(dir);
    if (dp == NULL)
        return 0;

    struct dirent *entry;
    int found = 0;

    while ((entry = readdir(dp)) != NULL)
    {
        if (strcmp(entry->d_name, ".") == 0 ||
            strcmp(entry->d_name, "..") == 0)
            continue;

        size_t len = strlen(dir);
        int slash = (dir[len - 1] != '/');

        char *path = malloc(len + strlen(entry->d_name) + slash + 1);
        if (path == NULL)
            continue;

        sprintf(path, "%s%s%s", dir, slash ? "/" : "", entry->d_name);

        struct stat st;

        if (stat(path, &st) == 0 &&
            strcmp(entry->d_name, filename) == 0 &&
            S_ISREG(st.st_mode))
        {
            printf("%s\n", path);
            found = 1;
        }

        if (lstat(path, &st) == 0 && S_ISDIR(st.st_mode))
        {
            if (search_file(path, filename))
                found = 1;
        }

        free(path);
    }

    closedir(dp);
    return found;
}

int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        fprintf(stderr, "用法: %s 目录 文件名\n", argv[0]);
        return 1;
    }

    struct stat st;

    if (stat(argv[1], &st) != 0 || !S_ISDIR(st.st_mode))
    {
        fprintf(stderr, "指定目录不存在或不是目录\n");
        return 1;
    }

    if (!search_file(argv[1], argv[2]))
        printf("未找到该文件\n");

    return 0;
}