#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/wait.h>
#include <dlfcn.h>

#define MAX_PLUGINS 10
#define TK_BUFF_SIZE 64

typedef struct {
    char name[21];
    void *handle;
    int (*initialize)();
    int (*run)(char **argv);
} Plugin;

// Global plugin storage
Plugin plugins[MAX_PLUGINS];
int plugin_count = 0;

// Function to find a plugin by name
Plugin* find_plugin(const char *name) {
    for (int i = 0; i < plugin_count; i++) {
        if (strcmp(plugins[i].name, name) == 0) {
            return &plugins[i];
        }
    }
    return NULL;
}

// Function to load a plugin
int load_plugin(const char *plugin_name) {
    // Check if already loaded
    if (find_plugin(plugin_name) != NULL) {
        return 0; // Already loaded
    }
    
    // Check if we can load more plugins
    if (plugin_count >= MAX_PLUGINS) {
        printf("Error: Plugin %s initialization failed!\n", plugin_name);
        return -1;
    }
    
    // Construct the plugin file path
    char plugin_path[256];
    snprintf(plugin_path, sizeof(plugin_path), "./%s.so", plugin_name);
    
    // Load the plugin
    void *handle = dlopen(plugin_path, RTLD_LAZY);
    if (!handle) {
        printf("Error: Plugin %s initialization failed!\n", plugin_name);
        return -1;
    }
    
    // Get function pointers
    int (*initialize)() = dlsym(handle, "initialize");
    int (*run)(char **) = dlsym(handle, "run");
    
    if (!initialize || !run) {
        printf("Error: Plugin %s initialization failed!\n", plugin_name);
        dlclose(handle);
        return -1;
    }
    
    // Call initialize
    if (initialize() != 0) {
        printf("Error: Plugin %s initialization failed!\n", plugin_name);
        dlclose(handle);
        return -1;
    }
    
    // Store the plugin
    strncpy(plugins[plugin_count].name, plugin_name, 20);
    plugins[plugin_count].name[20] = '\0';
    plugins[plugin_count].handle = handle;
    plugins[plugin_count].initialize = initialize;
    plugins[plugin_count].run = run;
    plugin_count++;
    
    return 0;
}

char *readdaline(void) {
    int buffsize = 200;
    int position = 0;
    int ch;
    char *buffer = malloc(sizeof(char) * buffsize);
    
    if (!buffer) {
        fprintf(stderr, "Allocation error\n");
        exit(EXIT_FAILURE);
    }

    while (1) {
        ch = getchar();
        if (ch == '\n' || ch == EOF) {
            buffer[position] = '\0';
            return buffer;
        } else {
            buffer[position] = ch;
        }
        position++;
        
        if (position >= buffsize) {
            break;
        }
    }
    
    buffer[position] = '\0';
    return buffer;
}

char **tokenize(char *line) {
    int buffsize = 64, position = 0;
    char **tokens = malloc(buffsize * sizeof(char *));
    char *token;
    
    if (!tokens) {
        fprintf(stderr, "Allocation error\n");
        exit(EXIT_FAILURE);
    }

    token = strtok(line, " \t\n");
    while (token != NULL) {
        tokens[position] = token;
        position++;

        if (position >= buffsize) {
            buffsize += TK_BUFF_SIZE;
            tokens = realloc(tokens, buffsize * sizeof(char *));

            if (!tokens) {
                fprintf(stderr, "Allocation error\n");
                exit(EXIT_FAILURE);
            }
        }

        token = strtok(NULL, " \t\n");
    }

    tokens[position] = NULL;
    return tokens;
}

// Execute external commands using fork/exec
int execute_external(char **args) {
    pid_t pid = fork();
    
    if (pid < 0) {
        perror("fork");
        return 1;
    }
    
    if (pid == 0) {
        // Child process
        if (execvp(args[0], args) == -1) {
            perror(args[0]);
        }
        exit(EXIT_FAILURE);
    } else {
        // Parent process
        int status;
        waitpid(pid, &status, 0);
    }
    
    return 1;
}

int execute(char **args) {
    // Check for empty command
    if (args[0] == NULL) {
        return 1;
    }
    
    // Built-in command: exit
    if (strcmp(args[0], "exit") == 0) {
        return 0; // Signal to exit
    }
    
    // Built-in command: load
    if (strcmp(args[0], "load") == 0) {
        if (args[1] == NULL) {
            printf("Usage: load <plugin_name>\n");
        } else {
            load_plugin(args[1]);
        }
        return 1;
    }
    
    // Check if it's a loaded plugin
    Plugin *plugin = find_plugin(args[0]);
    if (plugin != NULL) {
        plugin->run(args);
        return 1;
    }
    
    // Execute as external command
    return execute_external(args);
}

int main(int argc, char **argv) {
    char *line;
    char **args;
    int status = 1;

    do {
        printf("> ");
        line = readdaline();
        
        args = tokenize(line);
        status = execute(args);

        free(line);
        free(args);
    } while (status);
    
    for (int i = 0; i < plugin_count; i++) {
        dlclose(plugins[i].handle);
    }

    return 0;
}