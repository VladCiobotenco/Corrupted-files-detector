#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <dirent.h>
#include <sys/stat.h>
#include <limits.h>
#include <signal.h>

#define BUFFER_SIZE 4096
#define PATH_MAX 4096
#define WAIT_TIME 10  

const char *monitored_dir = "..";
int count = 0; 

int is_regular_file(const char *path) {
    struct stat st;
    return stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

int is_executable_file(const char *path) {
    struct stat st;
    return stat(path, &st) == 0 &&
           S_ISREG(st.st_mode) &&
           (st.st_mode & (S_IXUSR | S_IXGRP | S_IXOTH));
}

int is_copy_file(const char *filename) {
    return strstr(filename, "_copy") != NULL;
}

void copy_file(const char *src, const char *dest) {
    FILE *f_src = fopen(src, "rb");
    FILE *f_dest = fopen(dest, "wb");

    if (!f_src || !f_dest) {
        perror("Eroare la deschiderea fișierului");
        if (f_src) fclose(f_src);
        if (f_dest) fclose(f_dest);
        return;
    }

    char buffer[BUFFER_SIZE];
    size_t bytes;
    while ((bytes = fread(buffer, 1, BUFFER_SIZE, f_src)) > 0) {
        fwrite(buffer, 1, bytes, f_dest);
    }

    fclose(f_src);
    fclose(f_dest);
}

int compare_files(const char *file1, const char *file2) {
    FILE *f1 = fopen(file1, "rb");
    FILE *f2 = fopen(file2, "rb");

    if (!f1 || !f2) {
        perror("Eroare la deschiderea fișierelor pentru comparare");
        if (f1) fclose(f1);
        if (f2) fclose(f2);
        return 1;
    }

    char buffer1[BUFFER_SIZE], buffer2[BUFFER_SIZE];
    size_t bytes1, bytes2;

    while ((bytes1 = fread(buffer1, 1, BUFFER_SIZE, f1)) > 0 &&
           (bytes2 = fread(buffer2, 1, BUFFER_SIZE, f2)) > 0) {
        if (bytes1 != bytes2 || memcmp(buffer1, buffer2, bytes1) != 0) {
            fclose(f1);
            fclose(f2);
            return 1; 
        }
    }

    int result = (feof(f1) && feof(f2)) ? 0 : 1;
    fclose(f1);
    fclose(f2);
    return result;
}


void cleanup_copies(const char *dir_path) {
    DIR *dir = opendir(dir_path);
    if (!dir) {
        perror("Eroare la deschiderea directorului pentru curățare");
        return;
    }

    struct dirent *entry;
    char path[PATH_MAX];

    while ((entry = readdir(dir)) != NULL) {
        if (is_copy_file(entry->d_name)) {
            snprintf(path, sizeof(path), "%s/%s", dir_path, entry->d_name);
            if (is_regular_file(path)) {
                //printf("Șterg fișier temporar: %s\n", path);
                remove(path);
            }
        }
    }

    closedir(dir);
    printf("Proces de oprire finalizat. Fișierele temporare au fost șterse.\nAu fost identificate %d fișiere corupte.\n", count);
}

void handle_signal(int signum) {
    printf("\nInitializare proces de oprire\n");
    cleanup_copies(monitored_dir);
    exit(0);
}

void monitor_directory(const char *dir_path) {
    while (1) {
        DIR *dir = opendir(dir_path);
        if (!dir) {
            perror("Eroare la deschiderea directorului");
            return;
        }

        struct dirent *entry;

        
        while ((entry = readdir(dir)) != NULL) {
            if (is_copy_file(entry->d_name))
                continue;

            char original_path[PATH_MAX], copy_path[PATH_MAX];
            snprintf(original_path, sizeof(original_path), "%s/%s", dir_path, entry->d_name);
            if (!is_regular_file(original_path) || !is_executable_file(original_path))
                continue;

            snprintf(copy_path, sizeof(copy_path), "%s/%s_copy", dir_path, entry->d_name);
            copy_file(original_path, copy_path);
        }
        closedir(dir);

        sleep(WAIT_TIME); 

        dir = opendir(dir_path);
        if (!dir) {
            perror("Eroare la redeschiderea directorului");
            return;
        }

    
        while ((entry = readdir(dir)) != NULL) {
            if (is_copy_file(entry->d_name))
                continue;

            char original_path[PATH_MAX], copy_path[PATH_MAX];
            snprintf(original_path, sizeof(original_path), "%s/%s", dir_path, entry->d_name);
            if (!is_regular_file(original_path) || !is_executable_file(original_path))
                continue;

            snprintf(copy_path, sizeof(copy_path), "%s/%s_copy", dir_path, entry->d_name);

            if (access(copy_path, F_OK) != 0) {
            continue;
        }

            if (compare_files(original_path, copy_path)) {
                printf("Fisier corupt: %s - eliminare din sistem\n", original_path);
                count++;
                remove(original_path);
            }

            remove(copy_path); 
        }
        closedir(dir);
    }
}


int main() {
    
    signal(SIGINT, handle_signal);  
    signal(SIGTERM, handle_signal);  

    monitor_directory(monitored_dir);
    return 0;
}
