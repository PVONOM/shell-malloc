#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/wait.h>
#include <dlfcn.h>

int exit_program(void);
int load_it(char *plugin_name);

typedef struct {
    char name[21];
    void *handle;
    int (*init)();
    int (*run)(char **argv);
}plugin ;

plugin plugins[10];
int plugin_count = 0;

plugin* find_plugin(const char *name){
    for (int i = 0; i < plugin_count; i++) {
        if (strcmp(plugins[i].name, name) == 0) {
            return &plugins[i];
        }
    }
    return NULL;
}

char *readdaline(void){
    int position = 0; // 0
    int ch;
    char * buffer= malloc(sizeof(char) * 200);

    while(1){
        ch = getchar();
        if (ch == '\n' || ch == EOF){
            buffer[position] = '\0';
            return buffer;
        }else{
            buffer[position] = ch;
        }
        position++;
        if(position>= 199){
            break;
        }
    }
    buffer[position] = '\0';
    return buffer;
}

char ** tokenize(char* line){
    int position = 0;
    char ** tokens = malloc(200 * sizeof(char * ));
    char * token;

    token = strtok(line, " \t\n");
    while (token != NULL) {
        tokens[position] = token;
        position++;

        token = strtok(NULL, " \t\n");
    }

    tokens[position] = NULL;

    return tokens;
}

int execute(char ** args){
    if (args[0] == NULL){
        return 1;
    }

    if (strcmp(args[0], "exit") == 0){
        return exit_program();
    }

    if ( strcmp(args[0], "load") == 0 && args[1]== NULL){
        printf("Error: Plugin initialization failed!\n"); // NO PLUGIN NAME
        return 1;
    }else if ( strcmp(args[0], "load") == 0 && args[1]!= NULL){
        load_it(args[1]);
        return 1;
    }

    plugin *plug = find_plugin(args[0]);
    if (plug != NULL){
        plug->run(args);
        return 1;
    }


    pid_t pid = fork();
    
    if (pid < 0) {
        perror("fork");
        return 1;
    }

    if (pid == 0) {
        if (execvp(args[0], args) == -1) {
            perror(args[0]);
        }
        exit(EXIT_FAILURE);
    } else {
        int status;
        waitpid(pid, &status, 0);
    }
    
    return 1;

    // not yet implemented 
}

int exit_program(void){
    return 0;
}

int load_it(char *plugin_name){
    if (find_plugin(plugin_name) != NULL) {
        printf("Error: Plugin %s initialization failed!\n", plugin_name);
        return -1; // jeiwofejiofwfoiewjffoiw    
        }
    
    if (plugin_count >= 10) {
        printf("Error: Plugin %s initialization failed!\n", plugin_name);
        return -1;
    }
    
    char plugin_path[30];
    snprintf(plugin_path, sizeof(plugin_path), "./%s.so", plugin_name);
    
    void *handle = dlopen(plugin_path, RTLD_LAZY);
    if (!handle) {
        printf("Error: Plugin %s initialization failed!\n", plugin_name);
        return -1;
    }
    
    int (*init)() = dlsym(handle, "initialize");
    int (*run)(char **) = dlsym(handle, "run");
    
    if (!init || !run) {
        printf("Error: Plugin %s initialization failed!\n", plugin_name);
        dlclose(handle);
        return -1;
    }
    if (init() != 0) {
        printf("Error: Plugin %s initialization failed!\n", plugin_name);
        dlclose(handle);
        return -1;
    }
    
    strncpy(plugins[plugin_count].name, plugin_name, 20);
    plugins[plugin_count].name[20] = '\0';
    plugins[plugin_count].handle = handle;
    plugins[plugin_count].init = init;
    plugins[plugin_count].run = run;
    plugin_count++;
    
    return 0;
}


int main(int argc, char **argv) {

    char *line;
    char **args;
    int status = 1;
    char *tokens;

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