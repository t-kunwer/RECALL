#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define LINE_SIZE 10240
struct note {
    int id;
    int starred;
    char title[128];
    char desc[4096];
    char category[64];
    char tags[256];
};
struct note *notes = NULL;
int num_notes = 0;
int capacity = 0;
int next_id = 1;
char db_path[1024];
void die(const char *msg) {
    printf("recall: %s\n", msg);
    exit(1);
}
void add_to_list(struct note *n) {
    if (num_notes == capacity) {
        capacity += 32;
        notes = realloc(notes, capacity * sizeof(struct note));
        if (notes == NULL)
            die("out of memory");
    }
    notes[num_notes++] = *n;
}
void write_text(FILE *fp, const char *s) {
    for (; *s; s++) {
        switch (*s) {
        case '\t': fputs("\\t", fp); break;
        case '\n': fputs("\\n", fp); break;
        case '\\': fputs("\\\\", fp); break;
        default:   fputc(*s, fp);
        }
    }
}
void read_text(char *dest, const char *src, int size) {
    int i = 0;
    while (*src && i < size - 1) {
        if (*src == '\\' && src[1]) {
            src++;
            if (*src == 't')
                dest[i++] = '\t';
            else if (*src == 'n')
                dest[i++] = '\n';
            else
                dest[i++] = *src;
        } else {
            dest[i++] = *src;
        }
        src++;
    }
    dest[i] = '\0';
}
char *next_field(char **p) {
    char *start = *p;
    char *tab;
    if (start == NULL)
        die("data file looks broken, not touching it");
    tab = strchr(start, '\t');
    if (tab) {
        *tab = '\0';
        *p = tab + 1;
    } else {
        *p = NULL;
    }
    return start;
}
void load_notes(void) {
    char line[LINE_SIZE];
    struct note n;
    FILE *fp = fopen(db_path, "r");
    if (fp == NULL) {
        if (errno == ENOENT)
            return;
        die("can't open data file");
    }
    while (fgets(line, sizeof(line), fp)) {
        char *p = line;
        if (strchr(line, '\n') == NULL)
            die("data file looks broken, not touching it");
        line[strcspn(line, "\n")] = '\0';
        n.id = atoi(next_field(&p));
        n.starred = atoi(next_field(&p));
        read_text(n.title, next_field(&p), sizeof(n.title));
        read_text(n.desc, next_field(&p), sizeof(n.desc));
        read_text(n.category, next_field(&p), sizeof(n.category));
        read_text(n.tags, next_field(&p), sizeof(n.tags));
        add_to_list(&n);
        if (n.id >= next_id)
            next_id = n.id + 1;
    }
    if (ferror(fp))
        die("error reading data file");
    fclose(fp);
}
void save_notes(void) {
    char tmp[1100];
    FILE *fp;
    int i, failed;
    sprintf(tmp, "%s.tmp", db_path);
    fp = fopen(tmp, "w");
    if (fp == NULL) {
        perror("save failed");
        return;
    }
    for (i = 0; i < num_notes; i++) {
        fprintf(fp, "%d\t%d\t", notes[i].id, notes[i].starred);
        const char *text[] = {notes[i].title, notes[i].desc, notes[i].category, notes[i].tags};
        for (int k = 0; k < 4; k++) {
            write_text(fp, text[k]);
            fputc(k < 3 ? '\t' : '\n', fp);
        }
    }
    failed = ferror(fp);
    if (fclose(fp) != 0 || failed) {
        perror("save failed");
        return;
    }
#ifdef _WIN32
    remove(db_path);
#endif
    if (rename(tmp, db_path) != 0)
        perror("save failed");
    else
        printf("Saved.\n");
}
void get_input(const char *prompt, char *buf, int size) {
    int c;
    int len = 0;
    printf("%s", prompt);
    fflush(stdout);
    while ((c = getchar()) != EOF && c != '\n') {
        if (len < size - 1)
            buf[len++] = c;
    }
    buf[len] = '\0';
    if (c == EOF && len == 0) {
        printf("\n");
        exit(0);
    }
}
void get_description(char *desc, int size) {
    char line[1024];
    int len = 0;
    desc[0] = '\0';
    printf("Description (end with a . on its own line)\n");
    while (1) {
        get_input("> ", line, sizeof(line));
        if (strcmp(line, ".") == 0)
            break;
        if (len + (int)strlen(line) + 2 > size) {
            printf("No more room, line skipped.\n");
            continue;
        }
        len += sprintf(desc + len, "%s%s", len ? "\n" : "", line);
    }
}
void lowercase(char *dest, const char *src) {
    while (*src)
        *dest++ = tolower((unsigned char)*src++);
    *dest = '\0';
}
int contains(const char *text, const char *word) {
    char a[4096], b[4096];
    lowercase(a, text);
    lowercase(b, word);
    return strstr(a, b) != NULL;
}
int same_word(const char *a, const char *b) {
    return strlen(a) == strlen(b) && contains(a, b);
}
void print_line(struct note *n) {
    printf("%3d %c %s [%s] %s\n", n->id, n->starred ? '*' : ' ',
           n->title, n->category, n->tags);
}
void list_notes(int only_starred) {
    int i, found = 0;
    for (i = 0; i < num_notes; i++) {
        if (!only_starred || notes[i].starred) {
            print_line(&notes[i]);
            found = 1;
        }
    }
    if (!found)
        printf("Nothing here yet.\n");
}
void search(void) {
    char word[128];
    int i, found = 0;
    get_input("Search: ", word, sizeof(word));
    for (i = 0; i < num_notes; i++) {
        struct note *n = &notes[i];
        if (contains(n->title, word) || contains(n->desc, word) ||
            contains(n->category, word) || contains(n->tags, word)) {
            print_line(n);
            found = 1;
        }
    }
    if (!found)
        printf("No matches.\n");
}
void browse(void) {
    char choice[64];
    int i, j, found = 0;
    for (i = 0; i < num_notes; i++) {
        for (j = 0; j < i; j++) {
            if (same_word(notes[i].category, notes[j].category))
                break;
        }
        if (j == i)
            printf("  - %s\n", notes[i].category);
    }
    get_input("Which category? ", choice, sizeof(choice));
    for (i = 0; i < num_notes; i++) {
        if (same_word(notes[i].category, choice)) {
            print_line(&notes[i]);
            found = 1;
        }
    }
    if (!found)
        printf("No notes in that category.\n");
}
int pick_note(void) {
    char buf[16];
    int i, id;
    get_input("Note id: ", buf, sizeof(buf));
    id = atoi(buf);
    for (i = 0; i < num_notes; i++) {
        if (notes[i].id == id)
            return i;
    }
    printf("No note with that id.\n");
    return -1;
}
void add_note(void) {
    struct note n;
    get_input("Title: ", n.title, sizeof(n.title));
    if (n.title[0] == '\0') {
        printf("A note needs a title.\n");
        return;
    }
    get_description(n.desc, sizeof(n.desc));
    get_input("Category: ", n.category, sizeof(n.category));
    if (n.category[0] == '\0')
        strcpy(n.category, "General");
    get_input("Tags: ", n.tags, sizeof(n.tags));
    n.id = next_id++;
    n.starred = 0;
    add_to_list(&n);
    save_notes();
}
void edit_field(const char *name, char *field, int size) {
    char buf[256];
    printf("%s is: %s\n", name, field);
    get_input("New (enter to keep): ", buf, sizeof(buf));
    if (buf[0])
        snprintf(field, size, "%s", buf);
}
void edit_note(void) {
    char desc[4096];
    int i = pick_note();
    if (i < 0)
        return;
    edit_field("Title", notes[i].title, sizeof(notes[i].title));
    printf("Description is:\n%s\n", notes[i].desc);
    printf("(just type . to keep it)\n");
    get_description(desc, sizeof(desc));
    if (desc[0])
        strcpy(notes[i].desc, desc);
    edit_field("Category", notes[i].category, sizeof(notes[i].category));
    edit_field("Tags", notes[i].tags, sizeof(notes[i].tags));
    save_notes();
}
void delete_note(void) {
    char answer[8];
    int i = pick_note();
    if (i < 0)
        return;
    print_line(&notes[i]);
    get_input("Really delete? (y/n) ", answer, sizeof(answer));
    if (answer[0] != 'y' && answer[0] != 'Y')
        return;
    for (; i < num_notes - 1; i++)
        notes[i] = notes[i + 1];
    num_notes--;
    save_notes();
}
int main(void) {
    char choice[8];
    const char *home;
    const char *custom = getenv("RECALL_FILE");
    int i;
    home = getenv("HOME");
    if (home == NULL)
        home = getenv("USERPROFILE");
    if (home == NULL)
        home = ".";
    if (custom)
        snprintf(db_path, sizeof(db_path), "%s", custom);
    else
        snprintf(db_path, sizeof(db_path), "%s/.recall.db", home);
    load_notes();
    while (1) {
        printf("\n-- recall --\n");
        printf("1) add     2) list    3) view     4) search   5) categories\n");
        printf("6) edit    7) delete  8) star     9) starred  0) quit\n");
        get_input("> ", choice, sizeof(choice));
        if (strlen(choice) != 1)
            choice[0] = '?';
        switch (choice[0]) {
        case '1': add_note();     break;
        case '2': list_notes(0);  break;
        case '3':
            i = pick_note();
            if (i >= 0) {
                print_line(&notes[i]);
                printf("\n%s\n", notes[i].desc);
            }
            break;
        case '4': search();       break;
        case '5': browse();       break;
        case '6': edit_note();    break;
        case '7': delete_note();  break;
        case '8':
            i = pick_note();
            if (i >= 0) {
                notes[i].starred = !notes[i].starred;
                printf(notes[i].starred ? "Starred.\n" : "Unstarred.\n");
                save_notes();
            }
            break;
        case '9': list_notes(1);  break;
        case '0': return 0;
        default:  printf("Pick 0-9.\n");
        }
    }
}
