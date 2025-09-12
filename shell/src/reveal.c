#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <limits.h>
#include <dirent.h>
#include"reveal.h"
#include"hop.h"


int compare(const void *a, const void *b){
    const char *str1 = *(const char **)a;
    const char *str2 = *(const char **)b;
    return strcmp(str1, str2);
}


// Helper to find the mini-project1 root directory
// ###### LLM Generated Code Begins ######


// Expands ~ to mini-project1 root, otherwise returns path as is
char* extend_path(const char* path) {
    static char full_path[4096];
    if (path[0] == '~') {
        const char* root = get_project_root();
        if (!root) return (char*)path;
        snprintf(full_path, sizeof(full_path), "%s%s", root, path+1);
        return full_path;
    }
    return (char*)path;
}
// ###### LLM Generated Code Ends ######





void reveal_command(int argc, char* argv[]){
    int show_all=0;
    int lineFormat=0;
    char* path=".";

    for(int i=1;i<argc;i++){
        if(argv[i][0]=='-'){
            if(strchr(argv[i], 'a')!=NULL){
                show_all=1;
            }
            if(strchr(argv[i], 'l')!=NULL){
                lineFormat=1;
            }
        }else{
            path=argv[i];
        }
    }

        path=extend_path(path);

        DIR* dir=opendir(path);
        if(dir==NULL){
            printf("Error opening directory: %s\n", path);
            return;
        }

        struct dirent* entry;
        char* files[1024];
        int count=0;

        //#### LLM Generated Code Begins ######
        // Read directory entries

       while( (entry=readdir(dir))!=NULL){
    // If show_all is not set, skip hidden files.
            if(!show_all && entry->d_name[0] == '.') {
                continue;
            }
    
    // Allocate memory for the file name and copy it
            files[count] = malloc(strlen(entry->d_name)+1);
            if (files[count] == NULL) {
            // Handle allocation error
            perror("malloc");
            exit(EXIT_FAILURE);
            }
            strcpy(files[count], entry->d_name);
            count++;
        }
        //#### LLM Generated Code Ends ######
        closedir(dir);

        // If no files to show
        if(count==0){
            printf("No files found in directory: %s\n", path);
            return;
        }

        qsort(files, count, sizeof(char*), compare);

        for(int i=0;i<count;i++){
            if(lineFormat){
                printf("%s\n", files[i]);
            }else{
                printf("%s ", files[i]);
            }
            free(files[i]);
        }

        if(!lineFormat){
            printf("\n");
        }
}


