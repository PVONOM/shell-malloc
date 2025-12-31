#include <stdio.h>
#include <stdlib.h>
#include <dirent.h>
#include <string.h>

// Initialize the plugin
int initialize() {
    // Perform any initialization needed
    // Return 0 on success
    return 0;
}

// Run the plugin with arguments
int run(char **argv) {
    // For this simple example, we'll list files in the current directory
    DIR *dir;
    struct dirent *entry;
    
    dir = opendir(".");
    if (dir == NULL) {
        perror("opendir");
        return -1;
    }
    
    // Read and print directory entries
    while ((entry = readdir(dir)) != NULL) {
        // Skip hidden files (starting with '.')
        if (entry->d_name[0] == '.') {
            continue;
        }
        printf("%s    ", entry->d_name);
    }
    printf("\n");
    
    closedir(dir);
    return 0;
}
