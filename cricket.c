#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PLAYERS 11
#define MAX_OVERS 50
#define NAME 30

struct Batter { char name[NAME]; int runs, balls, fours, sixes, out; };
struct Bowler { char name[NAME]; int runs, balls, wickets; };
struct Innings {
    char team[NAME];
    int runs, wickets, balls, extras;
    int batters, bowlers;
    struct Batter bat[PLAYERS];
    struct Bowler bowl[MAX_OVERS];
};

/* Read one line of text safely */
void readLine(const char *message, char *text, int size) {
    do {
        printf("%s", message);
        if (fgets(text, size, stdin) == NULL) {
            printf("\nInput closed.\n");
            exit(0);
        }
        if (strchr(text, '\n') == NULL) {          /* throw away extra characters */
            int c;
            while ((c = getchar()) != '\n' && c != EOF) { }
        }
        text[strcspn(text, "\r\n")] = '\0';
    } while (text[0] == '\0');
}

/* Read a whole number between low and high */
int readNumber(const char *message, int low, int high) {
    char text[20], extra;
    int n;
    while (1) {
        readLine(message, text, sizeof text);
        if (sscanf(text, "%d %c", &n, &extra) == 1 && n >= low && n <= high)
            return n;
        printf("Enter a number from %d to %d.\n", low, high);
    }
}

double runRate(int runs, int balls) {
    return balls > 0 ? runs * 6.0 / balls : 0.0;
}

void newBatter(struct Innings *in) {
    struct Batter *b = &in->bat[in->batters++];
    memset(b, 0, sizeof *b);
    readLine("New batter name: ", b->name, NAME);
}

/* Return the bowler's position, adding him if he is new */
int chooseBowler(struct Innings *in, int previous) {
    char name[NAME];
    int i;
    while (1) {
        readLine("Bowler name: ", name, NAME);
        for (i = 0; i < in->bowlers; i++)
            if (strcmp(in->bowl[i].name, name) == 0)
                break;
        if (i == previous) {
            printf("The same bowler cannot bowl two overs in a row.\n");
            continue;
        }
        if (i == in->bowlers) {
            memset(&in->bowl[i], 0, sizeof in->bowl[i]);
            strcpy(in->bowl[i].name, name);
            in->bowlers++;
        }
        return i;
    }
}

void printScorecard(FILE *f, const struct Innings *in) {
    int i;
    fprintf(f, "\n===== %s: %d/%d in %d.%d overs =====\n", in->team, in->runs,
            in->wickets, in->balls / 6, in->balls % 6);
    fprintf(f, "%-20s %5s %5s %4s %4s\n", "Batter", "Runs", "Balls", "4s", "6s");
    for (i = 0; i < in->batters; i++) {
        const struct Batter *b = &in->bat[i];
        fprintf(f, "%-20s %5d %5d %4d %4d %s\n", b->name, b->runs, b->balls,
                b->fours, b->sixes, b->out ? "out" : "not out");
    }
    fprintf(f, "Extras: %d\n\n", in->extras);
    fprintf(f, "%-20s %6s %5s %4s\n", "Bowler", "Overs", "Runs", "Wkt");
    for (i = 0; i < in->bowlers; i++) {
        const struct Bowler *b = &in->bowl[i];
        fprintf(f, "%-20s %4d.%d %5d %4d\n", b->name, b->balls / 6, b->balls % 6,
                b->runs, b->wickets);
    }
    fprintf(f, "Run rate: %.2f\n", runRate(in->runs, in->balls));
}

/* target = 0 means first innings */
void playInnings(struct Innings *in, int overs, int target) {
    int striker = 0, other = 1, bowler = -1, overEnded = 0;
    char ball[10];

    printf("\n--- %s batting ---\n", in->team);
    newBatter(in);
    newBatter(in);

    while (in->balls < overs * 6 && in->wickets < PLAYERS - 1 &&
           (target == 0 || in->runs < target)) {
        int legal = 0, ran = 0;

        if (bowler == -1 || overEnded) {
            bowler = chooseBowler(in, bowler);
            overEnded = 0;
        }

        printf("\n%s %d/%d  Overs %d.%d  CRR %.2f", in->team, in->runs, in->wickets,
               in->balls / 6, in->balls % 6, runRate(in->runs, in->balls));
        if (target > 0)
            printf("  Need %d from %d balls", target - in->runs, overs * 6 - in->balls);
        printf("\nStriker: %s %d(%d)\n", in->bat[striker].name,
               in->bat[striker].runs, in->bat[striker].balls);

        readLine("Ball (0-6, w = wicket, wd = wide, nb = no ball): ", ball, sizeof ball);

        if (strlen(ball) == 1 && ball[0] >= '0' && ball[0] <= '6') {
            ran = ball[0] - '0';
            legal = 1;
            in->runs += ran;
            in->bowl[bowler].runs += ran;
            in->bat[striker].runs += ran;
            in->bat[striker].balls++;
            if (ran == 4) in->bat[striker].fours++;
            if (ran == 6) in->bat[striker].sixes++;
        } else if (strcmp(ball, "wd") == 0) {
            int more = readNumber("Extra runs taken on the wide (0-4): ", 0, 4);
            ran = more;
            in->runs += 1 + more;
            in->extras += 1 + more;
            in->bowl[bowler].runs += 1 + more;
        } else if (strcmp(ball, "nb") == 0) {
            ran = readNumber("Runs off the bat (0-6): ", 0, 6);
            in->runs += 1 + ran;
            in->extras += 1;
            in->bowl[bowler].runs += 1 + ran;
            in->bat[striker].runs += ran;
            in->bat[striker].balls++;
            if (ran == 4) in->bat[striker].fours++;
            if (ran == 6) in->bat[striker].sixes++;
        } else if (strcmp(ball, "w") == 0) {
            legal = 1;
            in->wickets++;
            in->bowl[bowler].wickets++;
            in->bat[striker].balls++;
            in->bat[striker].out = 1;
        } else {
            printf("Invalid input.\n");
            continue;
        }

        if (ran % 2 == 1) {                        /* odd runs: change strike */
            int t = striker; striker = other; other = t;
        }

        if (legal) {
            in->balls++;
            in->bowl[bowler].balls++;
        }

        /* a new batter takes the place of the one who is out */
        if (strcmp(ball, "w") == 0 && in->wickets < PLAYERS - 1 && in->balls < overs * 6) {
            striker = in->batters;
            newBatter(in);
        }

        if (legal && in->balls % 6 == 0) {         /* end of over */
            int t = striker; striker = other; other = t;
            overEnded = 1;
            printf("End of over %d.\n", in->balls / 6);
        }
    }
    printScorecard(stdout, in);
}

int main(void) {
    static struct Innings first, second;
    char result[80];
    int overs;
    FILE *f;

    printf("=== CRICKET SCOREBOARD ===\n");
    readLine("Team batting first: ", first.team, NAME);
    readLine("Team batting second: ", second.team, NAME);
    overs = readNumber("Overs per innings (1-50): ", 1, MAX_OVERS);

    playInnings(&first, overs, 0);
    printf("\nTarget for %s: %d\n", second.team, first.runs + 1);
    playInnings(&second, overs, first.runs + 1);

    if (second.runs > first.runs)
        sprintf(result, "%s won by %d wickets", second.team, PLAYERS - 1 - second.wickets);
    else if (second.runs < first.runs)
        sprintf(result, "%s won by %d runs", first.team, first.runs - second.runs);
    else
        sprintf(result, "Match tied");
    printf("\nRESULT: %s\n", result);

    f = fopen("scorecard.txt", "w");
    if (f == NULL) {
        printf("Could not save the scorecard.\n");
        return 1;
    }
    printScorecard(f, &first);
    printScorecard(f, &second);
    fprintf(f, "\nRESULT: %s\n", result);
    fclose(f);
    printf("Scorecard saved to scorecard.txt\n");
    return 0;
}
