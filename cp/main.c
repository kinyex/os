#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

typedef struct {
    int id;
    int* next;
    size_t next_size;
    int* prev;
    size_t prev_size;
    int dependencies;
    bool visited;
    bool valid;
} Job;

#define jobs_size 100

Job* jobs[jobs_size];

Job* create_job(int id) {
    Job* job_p = (Job*)malloc(sizeof(Job));
    if (job_p == NULL) {
        fprintf(stderr, "error: failed to allocate memory\n");
        exit(1);
    }

    job_p->id = id;
    job_p->next = NULL;
    job_p->next_size = 0;
    job_p->prev = NULL;
    job_p->prev_size = 0;
    job_p->dependencies = 0;
    job_p->visited = false;
    job_p->valid = false;

    return job_p;
}

void add_job_next(Job* job_p, int next) {
    job_p->next = (int*)realloc(job_p->next, (job_p->next_size + 1) * sizeof(int));
    if (job_p->next == NULL) {
        fprintf(stderr, "error: failed to allocate memory\n");
        exit(1);
    }

    job_p->next[job_p->next_size++] = next;
}

void add_job_prev(Job* job_p, int prev) {
    job_p->prev = (int*)realloc(job_p->prev, (job_p->prev_size + 1) * sizeof(int));
    if (job_p->prev == NULL) {
        fprintf(stderr, "error: failed to allocate memory\n");
        exit(1);
    }

    job_p->prev[job_p->prev_size++] = prev;
}

void read_yaml(const char* filename) {
    FILE* file = fopen(filename, "r");
    if (file == NULL) {
        fprintf(stderr, "error: failed to open file\n");
        exit(1);
    }

    char line[1024];
    int current_id = -1;

    while (fgets(line, sizeof(line), file) != NULL) {
        char* p = line;

        while (*p == ' ' || *p == '\t') {
            p++;
        }

        if (strncmp(p, "jobs:", 5) == 0) {
            continue;
        }

        if (*p >= '0' && *p <= '9') {
            int id = atoi(p);

            if (id < 0 || id >= jobs_size) {
                fprintf(stderr, "error: invalid job id\n");
                exit(1);
            }

            if (jobs[id] == NULL) {
                jobs[id] = create_job(id);
            }

            current_id = id;
        }
        else if (strncmp(p, "next:", 5) == 0) {
            if (current_id == -1) {
                fprintf(stderr, "error: next without job\n");
                exit(1);
            }

            p = strchr(p, '[');
            if (p == NULL) {
                fprintf(stderr, "error: invalid next list\n");
                exit(1);
            }

            p++;

            while (*p != ']' && *p != '\0') {
                if (*p >= '0' && *p <= '9') {
                    int id = atoi(p);

                    add_job_next(jobs[current_id], id);

                    while (*p >= '0' && *p <= '9') {
                        p++;
                    }
                }
                else {
                    p++;
                }
            }
        }
        else if (strncmp(p, "valid:", 6) == 0) {
            if (current_id == -1) {
                fprintf(stderr, "error: next without job\n");
                exit(1);
            }

            p += 7;
            
            if (*p >= '0' && *p <= '9') {
                jobs[current_id]->valid = atoi(p);
            }
            else {
                fprintf(stderr, "error: invalid yaml file\n");
                exit(1);
            }
        }
    }

    fclose(file);
}

void build_graph() {
    for (size_t i = 0; i < jobs_size; i++) {
        if (jobs[i] != NULL) {
            for (size_t j = 0; j < jobs[i]->next_size; j++) {
                int id = jobs[i]->next[j];

                if (id < 0 || id >= jobs_size || jobs[id] == NULL) {
                    fprintf(stderr, "error: job does not exist: %d\n", id);
                    exit(1);
                }

                add_job_prev(jobs[id], jobs[i]->id);
            }
        }
    }
}

void check_connected(Job* job_p) {
    if (job_p == NULL || job_p->visited) {
        return;
    }

    job_p->visited = true;

    for (size_t i = 0; i < job_p->next_size; i++) {
        check_connected(jobs[job_p->next[i]]);
    }

    for (size_t i = 0; i < job_p->prev_size; i++) {
        check_connected(jobs[job_p->prev[i]]);
    }
}

void validate_graph() {
    int start = -1;
    bool finish = false;
    size_t count = 0;

    for (size_t i = 0; i < jobs_size; i++) {
        if (jobs[i] == NULL) {
            continue;
        }

        count++;

        if (jobs[i]->prev_size == 0) {
            start = i;
        }

        if (jobs[i]->next_size == 0) {
            finish = true;
        }
    }

    if (count == 0 || start == -1 || !finish) {
        fprintf(stderr, "error: invalid graph\n");
        exit(1);
    }

    check_connected(jobs[start]);

    for (size_t i = 0; i < jobs_size; i++) {
        if (jobs[i] != NULL && !jobs[i]->visited) {
            fprintf(stderr, "error: invalid graph\n");
            exit(1);
        }
    }

    for (size_t i = 0; i < jobs_size; i++) {
        if (jobs[i] != NULL) {
            jobs[i]->dependencies = jobs[i]->prev_size;
        }
    }
}

int execute_job(Job* job_p) {
    if (job_p->valid == false) {
        return 1;
    }

    printf("Job %d done\n", job_p->id);

    return 0;
}

void execute_graph() {
    size_t count = 0;
    int queue[100];
    size_t head = 0;
    size_t tail = 0;

    for (size_t i = 0; i < jobs_size; i++) {
        if (jobs[i] != NULL && jobs[i]->dependencies == 0) {
            queue[tail++] = i;
        }
    }

    while (head < tail) {
        int id = queue[head++];
        Job* job_p = jobs[id];

        if (execute_job(job_p) != 0) {
            fprintf(stderr, "error: job %d failed\n", id);
            exit(1);
        }

        count++;

        for (size_t i = 0; i < job_p->next_size; i++) {
            int next = job_p->next[i];

            jobs[next]->dependencies--;

            if (jobs[next]->dependencies == 0) {
                queue[tail++] = next;
            }
        }
    }

    size_t total = 0;

    for (size_t i = 0; i < jobs_size; i++) {
        if (jobs[i] != NULL) {
            total++;
        }
    }

    if (count != total) {
        fprintf(stderr, "error: cycle detected\n");
        exit(1);
    }
}

int main(int argc, char** argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: %s filename.yaml\n", argv[0]);
        return 1;
    }

    for (size_t i = 0; i < jobs_size; i++) {
        jobs[i] = NULL;
    }

    read_yaml(argv[1]);
    build_graph();
    validate_graph();
    execute_graph();

    for (size_t i = 0; i < jobs_size; i++) {
        if (jobs[i] != NULL) {
            free(jobs[i]->next);
            free(jobs[i]->prev);
            free(jobs[i]);
        }
    }

    return 0;
}