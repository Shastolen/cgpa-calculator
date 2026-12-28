/* CGPA calculator using TIET grade points (Academic Regulations, March 2026) */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX 200
#define MAXSEM 12
#define FILENAME "grades.txt"

struct grade { const char *name; int points; };
/* I and X are not counted, shown here as -1 */
const struct grade grades[] = {
    {"A+", 10}, {"A", 10}, {"A-", 9}, {"B", 8}, {"B-", 7},
    {"C", 6}, {"E", 2}, {"F", 0}, {"I", -1}, {"X", -1}
};
#define NGRADES (int)(sizeof grades / sizeof grades[0])

struct entry {
    int sem;
    char code[16];     /* "-" means a whole semester entered as SGPA */
    double credits;
    double points;
};

struct entry all[MAX];
int n = 0;

/* returns 0 if the line is empty (skip) or input has ended */
int ask(const char *prompt, char *out, int size)
{
    printf("%s", prompt);
    if (fgets(out, size, stdin) == NULL) {
        out[0] = '\0';
        return 0;
    }
    if (strchr(out, '\n') == NULL) {
        int ch;    /* line was too long, throw away the rest of it */
        while ((ch = getchar()) != '\n' && ch != EOF)
            ;
    }
    out[strcspn(out, "\r\n")] = '\0';
    return out[0] != '\0';
}

/* keeps asking until the number is in range; 0 means skipped */
int ask_number(const char *prompt, double low, double high, double *value)
{
    char line[40], *end;
    while (ask(prompt, line, sizeof line)) {
        *value = strtod(line, &end);
        if (end != line && *end == '\0' && *value >= low && *value <= high)
            return 1;
        printf("  Enter a number from %g to %g, or press Enter to skip.\n", low, high);
    }
    return 0;
}

void upper(char *s)
{
    for (; *s; s++)
        *s = toupper((unsigned char)*s);
}

void save(void)
{
    FILE *f = fopen(FILENAME, "w");
    int i;
    if (f == NULL) {
        printf("Could not save.\n");
        return;
    }
    for (i = 0; i < n; i++)
        fprintf(f, "%d %s %g %g\n", all[i].sem, all[i].code, all[i].credits, all[i].points);
    fclose(f);
}

void load(void)
{
    FILE *f = fopen(FILENAME, "r");
    if (f == NULL)
        return;
    while (n < MAX && fscanf(f, "%d %15s %lf %lf", &all[n].sem, all[n].code,
                             &all[n].credits, &all[n].points) == 4)
        n++;
    fclose(f);
}

/* removes a semester; with summary_only, just its SGPA line */
void remove_sem(int sem, int summary_only)
{
    int i, kept = 0;
    for (i = 0; i < n; i++)
        if (all[i].sem != sem || (summary_only && strcmp(all[i].code, "-") != 0))
            all[kept++] = all[i];
    n = kept;
}

void add(int sem, const char *code, double credits, double points)
{
    if (n == MAX) {
        printf("No more space.\n");
        return;
    }
    all[n].sem = sem;
    snprintf(all[n].code, sizeof all[n].code, "%s", code);
    all[n].credits = credits;
    all[n].points = points;
    n++;
}

void add_courses(void)
{
    double sem, credits;
    char code[16], g[8];
    int i;

    if (!ask_number("Semester number: ", 1, MAXSEM, &sem))
        return;
    printf("Press Enter on the code to finish, or on credits/grade to skip a course.\n");
    while (ask("Course code: ", code, sizeof code)) {
        upper(code);
        if (strpbrk(code, " \t") != NULL || strcmp(code, "-") == 0) {
            printf("  Type the code without spaces, like UMA022.\n");
            continue;
        }
        if (!ask_number("Credits: ", 0.5, 30, &credits))
            continue;
        while (ask("Grade: ", g, sizeof g)) {
            upper(g);
            for (i = 0; i < NGRADES; i++)
                if (strcmp(g, grades[i].name) == 0)
                    break;
            if (i < NGRADES) {
                remove_sem((int)sem, 1);
                add((int)sem, code, credits, grades[i].points);
                save();
                break;
            }
            printf("  Use A+ A A- B B- C E F I X.\n");
        }
    }
}

void add_past(void)
{
    double last, sgpa, credits;
    char prompt[60];
    int s;

    if (!ask_number("Enter SGPAs up to which semester? ", 1, MAXSEM, &last))
        return;
    for (s = 1; s <= (int)last; s++) {
        snprintf(prompt, sizeof prompt, "Sem %d SGPA (Enter to skip): ", s);
        if (!ask_number(prompt, 0, 10, &sgpa))
            continue;
        if (!ask_number("  credits counted that semester: ", 0.5, 40, &credits))
            continue;
        remove_sem(s, 0);
        add(s, "-", credits, sgpa);
    }
    save();
}

/* 1 if the same course was taken again later, so this attempt is replaced */
int replaced(int i)
{
    int j;
    if (strcmp(all[i].code, "-") == 0)
        return 0;
    for (j = 0; j < n; j++)
        if (j != i && all[j].points >= 0 && strcmp(all[i].code, all[j].code) == 0 &&
            (all[j].sem > all[i].sem || (all[j].sem == all[i].sem && j > i)))
            return 1;
    return 0;
}

/* sem = 0 gives the CGPA totals */
void totals(int sem, double *credits, double *weighted)
{
    int i;
    *credits = *weighted = 0;
    for (i = 0; i < n; i++) {
        if (all[i].points < 0 || (sem ? all[i].sem != sem : replaced(i)))
            continue;
        *credits += all[i].credits;
        *weighted += all[i].credits * all[i].points;
    }
}

void report(void)
{
    double c, w;
    int s;

    printf("\nSem  Credits  SGPA\n");
    for (s = 1; s <= MAXSEM; s++) {
        totals(s, &c, &w);
        if (c > 0)
            printf("%3d  %7.1f  %.2f\n", s, c, w / c);
    }
    totals(0, &c, &w);
    if (c == 0) {
        printf("Nothing to count yet.\n");
        return;
    }
    printf("CGPA %.2f over %.1f credits (%.1f%%)\n", w / c, c, 10 * w / c);
}

void target(void)
{
    double want, left, c, w, need;

    totals(0, &c, &w);
    if (!ask_number("CGPA you want: ", 0, 10, &want) ||
        !ask_number("Credits still to come: ", 0.5, 250, &left))
        return;
    need = (want * (c + left) - w) / left;
    if (need > 10)
        printf("Not possible. Straight As would give %.2f.\n", (w + 10 * left) / (c + left));
    else if (need <= 0)
        printf("Those credits can't pull you below it.\n");
    else
        printf("You need an average of %.2f in those credits.\n", need);
}

int main(void)
{
    double choice, sem;

    load();
    for (;;) {
        printf("\n1 add courses  2 add past SGPAs  3 report  4 target  5 delete a semester  0 quit\n");
        if (!ask_number("> ", 0, 5, &choice)) {
            if (feof(stdin))
                break;
            continue;
        }
        if (choice == 0)
            break;
        else if (choice == 1)
            add_courses();
        else if (choice == 2)
            add_past();
        else if (choice == 3)
            report();
        else if (choice == 4)
            target();
        else if (choice == 5 && ask_number("Delete which semester? ", 1, MAXSEM, &sem)) {
            remove_sem((int)sem, 0);
            save();
        }
    }
    return 0;
}
