```c
#define _POSIX_C_SOURCE 200809L

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef struct item {
    char *k;
    char *v;
    struct item *n;
} item;

static item *head = NULL;

static uint32_t checksum(const unsigned char *p, size_t n)
{
    uint32_t h = 2166136261u;

    for (size_t i = 0; i < n; i++) {
        h ^= p[i];
        h *= 16777619u;
    }

    return h;
}

static void setv(const char *k, const char *v)
{
    for (item *i = head; i; i = i->n) {
        if (strcmp(i->k, k) == 0) {
            free(i->v);
            i->v = strdup(v);
            return;
        }
    }

    item *i = calloc(1, sizeof *i);

    i->k = strdup(k);
    i->v = strdup(v);
    i->n = head;

    head = i;
}

static const char *getv(const char *k)
{
    for (item *i = head; i; i = i->n) {
        if (strcmp(i->k, k) == 0) {
            return i->v;
        }
    }

    return NULL;
}

static void delv(const char *k)
{
    item **p = &head;

    while (*p) {
        if (strcmp((*p)->k, k) == 0) {
            item *t = *p;

            *p = t->n;

            free(t->k);
            free(t->v);
            free(t);

            return;
        }

        p = &(*p)->n;
    }
}

static int append(FILE *f, char op, const char *k, const char *v)
{
    uint32_t kl = (uint32_t)strlen(k);
    uint32_t vl = v ? (uint32_t)strlen(v) : 0;

    uint32_t c =
        checksum((const unsigned char *)k, kl) ^
        (v ? checksum((const unsigned char *)v, vl) : 0) ^
        (uint32_t)op;

    if (fwrite(&op, 1, 1, f) != 1 ||
        fwrite(&kl, sizeof kl, 1, f) != 1 ||
        fwrite(&vl, sizeof vl, 1, f) != 1 ||
        fwrite(&c, sizeof c, 1, f) != 1 ||
        fwrite(k, 1, kl, f) != kl ||
        (vl && fwrite(v, 1, vl, f) != vl)) {
        return -1;
    }

    fflush(f);

    if (fsync(fileno(f)) == -1) {
        return -1;
    }

    return 0;
}

static void load(FILE *f)
{
    rewind(f);

    for (;;) {
        char op;
        uint32_t kl;
        uint32_t vl;
        uint32_t c;

        if (fread(&op, 1, 1, f) != 1) {
            break;
        }

        if (fread(&kl, sizeof kl, 1, f) != 1 ||
            fread(&vl, sizeof vl, 1, f) != 1 ||
            fread(&c, sizeof c, 1, f) != 1) {
            break;
        }

        if (kl > (1u << 20) || vl > (1u << 24)) {
            break;
        }

        char *k = malloc((size_t)kl + 1);
        char *v = malloc((size_t)vl + 1);

        if (k == NULL || v == NULL) {
            free(k);
            free(v);
            fprintf(stderr, "memory allocation failed\n");
            break;
        }

        if (fread(k, 1, kl, f) != kl ||
            fread(v, 1, vl, f) != vl) {
            free(k);
            free(v);
            break;
        }

        k[kl] = '\0';
        v[vl] = '\0';

        uint32_t calculated_checksum =
            checksum((const unsigned char *)k, kl) ^
            (vl ? checksum((const unsigned char *)v, vl) : 0) ^
            (uint32_t)op;

        if (calculated_checksum != c) {
            fprintf(stderr, "corrupt tail ignored\n");
            free(k);
            free(v);
            break;
        }

        if (op == 'S') {
            setv(k, v);
        } else if (op == 'D') {
            delv(k);
        }

        free(k);
        free(v);
    }

    fseek(f, 0, SEEK_END);
}

int main(int argc, char **argv)
{
    if (argc < 3) {
        fprintf(
            stderr,
            "usage: %s dbfile COMMAND [args]\n",
            argv[0]
        );

        return 2;
    }

    FILE *f = fopen(argv[1], "a+b");

    if (f == NULL) {
        perror("fopen");
        return 1;
    }

    load(f);

    const char *cmd = argv[2];
    int exit_status = 0;

    if (strcmp(cmd, "SET") == 0 && argc == 5) {
        setv(argv[3], argv[4]);

        if (append(f, 'S', argv[3], argv[4]) == -1) {
            perror("append");
            exit_status = 1;
        } else {
            puts("OK");
        }
    } else if (strcmp(cmd, "GET") == 0 && argc == 4) {
        const char *v = getv(argv[3]);

        puts(v ? v : "NOT_FOUND");
    } else if (strcmp(cmd, "DEL") == 0 && argc == 4) {
        delv(argv[3]);

        if (append(f, 'D', argv[3], NULL) == -1) {
            perror("append");
            exit_status = 1;
        } else {
            puts("OK");
        }
    } else if (strcmp(cmd, "LIST") == 0 && argc == 3) {
        for (item *i = head; i; i = i->n) {
            printf("%s=%s\n", i->k, i->v);
        }
    } else {
        fprintf(stderr, "bad command\n");
        exit_status = 2;
    }

    fclose(f);

    return exit_status;
}
```
