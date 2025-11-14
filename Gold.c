#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdarg.h>

struct Action {
    int code;
    int a;
    int b;
    struct Action *next;
};

struct Stack {
    struct Action *top;
};

void stack_init(struct Stack *s) {
    s->top = NULL;
}

void stack_push(struct Stack *s, int c, int a, int b) {
    struct Action *n = malloc(sizeof(struct Action));
    n->code = c;
    n->a = a;
    n->b = b;
    n->next = s->top;
    s->top = n;
}

int stack_pop(struct Stack *s, int *c, int *a, int *b) {
    if (!s->top) return 0;
    struct Action *t = s->top;
    *c = t->code;
    *a = t->a;
    *b = t->b;
    s->top = t->next;
    free(t);
    return 1;
}

void stack_free(struct Stack *s) {
    int c, a, b;
    while (stack_pop(s, &c, &a, &b));
}

struct Event {
    int day;
    int code;
    int param;
    struct Event *next;
};

struct Queue {
    struct Event *front;
    struct Event *rear;
};

void queue_init(struct Queue *q) {
    q->front = q->rear = NULL;
}

void enqueue(struct Queue *q, int d, int c, int p) {
    struct Event *n = malloc(sizeof(struct Event));
    n->day = d;
    n->code = c;
    n->param = p;
    n->next = NULL;
    if (!q->rear) {
        q->front = q->rear = n;
    } else {
        q->rear->next = n;
        q->rear = n;
    }
}

int dequeue_if_due(struct Queue *q, int d, int *c, int *p) {
    struct Event *cur = q->front, *pr = NULL;
    while (cur) {
        if (cur->day <= d) {
            *c = cur->code;
            *p = cur->param;
            if (pr) pr->next = cur->next;
            else q->front = cur->next;
            if (cur == q->rear) q->rear = pr;
            free(cur);
            return 1;
        }
        pr = cur;
        cur = cur->next;
    }
    return 0;
}

void queue_free(struct Queue *q) {
    int c, p;
    while (dequeue_if_due(q, 999999, &c, &p));
}

struct BSTNode {
    int score;
    char name[64];
    struct BSTNode *l;
    struct BSTNode *r;
};

struct BSTNode* bst_new(int s, const char *n) {
    struct BSTNode *x = malloc(sizeof(struct BSTNode));
    x->score = s;
    strncpy(x->name, n, 63);
    x->name[63] = 0;
    x->l = x->r = NULL;
    return x;
}

struct BSTNode* bst_insert(struct BSTNode *r, int s, const char *n) {
    if (!r) return bst_new(s, n);
    if (s < r->score) r->l = bst_insert(r->l, s, n);
    else r->r = bst_insert(r->r, s, n);
    return r;
}

void bst_inorder_desc(struct BSTNode *r) {
    if (!r) return;
    bst_inorder_desc(r->r);
    printf("%s -> %d gold\n", r->name, r->score);
    bst_inorder_desc(r->l);
}

void bst_free(struct BSTNode *r) {
    if (!r) return;
    bst_free(r->l);
    bst_free(r->r);
    free(r);
}

#define MAX_LOGS 1000
#define MAX_DAY 60

struct GameState {
    char name[64];
    int gold;
    int workers;
    int tools;
    int depth;
    int fatigue;
    int food;
    int water;
    int day;
    int max_days;
    int goal;
    int double_next;
    int day_gold[MAX_DAY+1];
    int log_count;
    char logs[MAX_LOGS][128];
};

void log_add(struct GameState *g, const char *fmt, ...) {
    if (g->log_count >= MAX_LOGS) return;
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(g->logs[g->log_count], 127, fmt, ap);
    va_end(ap);
    g->log_count++;
}

void read_line(char *b, int n) {
    if (!fgets(b, n, stdin)) {
        b[0] = 0;
        return;
    }
    size_t L = strlen(b);
    if (L && b[L-1] == '\n') b[L-1] = 0;
}

int read_int() {
    char l[64];
    read_line(l, 64);
    int x = 0;
    sscanf(l, "%d", &x);
    return x;
}

void show_status(struct GameState *g) {
    printf("\nDay %d/%d | %s\n", g->day, g->max_days, g->name);
    printf("Gold: %d  Workers: %d  Tools: %d  Depth: %d  Fatigue: %d\n", g->gold, g->workers, g->tools, g->depth, g->fatigue);
    printf("Food: %d  Water: %d\n", g->food, g->water);
}

void do_mine(struct GameState *g, struct Stack *u) {
    double e = (g->fatigue >= 5) ? 0.7 : 1.0;
    int m = g->double_next ? 2 : 1;
    int earn = (int)(10 * g->workers * g->tools * g->depth * e * m);
    g->gold += earn;
    g->fatigue++;
    g->double_next = 0;
    stack_push(u, 1, earn, 0);
    log_add(g, "Day %d: Mined %d", g->day, earn);
    printf("Mined %d\n", earn);
}

void do_hire(struct GameState *g, struct Stack *u) {
    if (g->gold < 50) {
        printf("Not enough gold.\n");
        return;
    }
    g->gold -= 50;
    g->workers++;
    stack_push(u, 2, 50, 1);
    log_add(g, "Day %d: Hired worker", g->day);
}

void do_upgrade(struct GameState *g, struct Stack *u) {
    if (g->gold < 100) {
        printf("Not enough gold.\n");
        return;
    }
    g->gold -= 100;
    g->tools++;
    stack_push(u, 3, 100, 1);
    log_add(g, "Day %d: Upgraded tools", g->day);
}

void do_expand(struct GameState *g, struct Stack *u) {
    if (g->gold < 200) {
        printf("Not enough gold.\n");
        return;
    }
    g->gold -= 200;
    g->depth++;
    stack_push(u, 4, 200, 1);
    log_add(g, "Day %d: Expanded mine", g->day);
}

void do_rest(struct GameState *g, struct Stack *u) {
    if (g->food <= 0 || g->water <= 0) {
        printf("Not enough food or water.\n");
        return;
    }
    g->food--;
    g->water--;
    int old = g->fatigue;
    g->fatigue = (g->fatigue >= 2) ? g->fatigue - 2 : 0;
    stack_push(u, 5, 1, old);
    log_add(g, "Day %d: Rested", g->day);
}

void do_shop(struct GameState *g, struct Stack *u) {
    printf("\n--- Shop ---\n");
    printf("1. Food (10 gold)\n");
    printf("2. Water (8 gold)\n");
    printf("3. Back\n");
    printf("Choose: ");
    int c = read_int();
    if (c == 1 && g->gold >= 10) {
        g->gold -= 10;
        g->food++;
        stack_push(u, 6, 10, 1);
        printf("Bought food.\n");
    } else if (c == 2 && g->gold >= 8) {
        g->gold -= 8;
        g->water++;
        stack_push(u, 7, 8, 1);
        printf("Bought water.\n");
    } else if (c == 3) {
        return;
    } else {
        printf("Invalid or not enough gold.\n");
    }
}

void do_undo(struct GameState *g, struct Stack *u) {
    int c, a, b;
    if (!stack_pop(u, &c, &a, &b)) {
        printf("Nothing to undo.\n");
        return;
    }
    if (c == 1) { g->gold -= a; if (g->fatigue) g->fatigue--; }
    if (c == 2) { g->gold += a; g->workers--; }
    if (c == 3) { g->gold += a; g->tools--; }
    if (c == 4) { g->gold += a; g->depth--; }
    if (c == 5) { g->food++; g->water++; g->fatigue = b; }
    if (c == 6) { g->gold += a; g->food--; }
    if (c == 7) { g->gold += a; g->water--; }
    printf("Undo successful.\n");
}

void schedule_events(struct Queue *q, int d) {
    if (d % 5 == 0) enqueue(q, d, 1, 100);
    if (d % 6 == 0) enqueue(q, d, 2, 1);
    if (d % 7 == 0) enqueue(q, d, 3, 1);
    if (d % 10 == 0) enqueue(q, d, 4, 0);
}

void process_events(struct Queue *q, struct GameState *g) {
    int c, p;
    while (dequeue_if_due(q, g->day, &c, &p)) {
        if (c == 1) { g->gold += p; printf("Bonus +%d gold!\n", p); }
        if (c == 2 && g->workers > 0) { g->workers -= p; printf("Cave-in! Lost a worker.\n"); }
        if (c == 3 && g->tools > 1) { g->tools -= p; printf("Rust! Lost a tool.\n"); }
        if (c == 4) { g->double_next = 1; printf("Rich vein! Next mining doubled.\n"); }
    }
    if (rand() % 100 < 10) {
        int b = 20 + rand() % 40;
        g->gold += b;
        printf("Found gem worth %d!\n", b);
    }
}

void show_chart(struct GameState *g) {
    printf("\n--- Gold Progress Chart ---\n");
    for (int i = 1; i <= g->max_days; i++) {
        int v = g->day_gold[i];
        int b = v / 100;
        if (b <= 0 && v > 0) b = 1;
        printf("Day %2d: ", i);
        for (int j = 0; j < b; j++) putchar('*');
        printf(" (%d)\n", v);
    }
}

int main() {
    srand(time(NULL));
    struct BSTNode *Leaderboard = NULL;
    while (1) {
        printf("\n--- Main Menu ---\n");
        printf("1. New Game\n");
        printf("2. View Leaderboard\n");
        printf("3. Exit\n");
        printf("Choose: ");
        int ch = read_int();
        if (ch == 3) break;
        struct GameState G;
        memset(&G, 0, sizeof(G));
        struct Stack u;
        stack_init(&u);
        struct Queue q;
        queue_init(&q);
        if (ch == 1) {
            printf("Enter player name: ");
            read_line(G.name, 64);
            if (!strlen(G.name)) strcpy(G.name, "Player");
            G.gold = 100;
            G.workers = 2;
            G.tools = 1;
            G.depth = 1;
            G.food = 5;
            G.water = 5;
            G.max_days = 20;
            G.goal = 10000;
            G.day = 1;
        } else if (ch == 2) {
            if (!Leaderboard) printf("Leaderboard empty.\n");
            else bst_inorder_desc(Leaderboard);
            continue;
        }
        while (G.day <= G.max_days && G.gold < G.goal) {
            show_status(&G);
            printf("\n1. Mine   2. Hire   3. Upgrade   4. Expand   5. Rest   6. Shop   7. Undo   8. Exit Game\n");
            printf("Choose: ");
            int c = read_int();
            if (c == 1) do_mine(&G, &u);
            else if (c == 2) do_hire(&G, &u);
            else if (c == 3) do_upgrade(&G, &u);
            else if (c == 4) do_expand(&G, &u);
            else if (c == 5) do_rest(&G, &u);
            else if (c == 6) do_shop(&G, &u);
            else if (c == 7) do_undo(&G, &u);
            else if (c == 8) break;
            schedule_events(&q, G.day);
            process_events(&q, &G);
            G.day_gold[G.day] = G.gold;
            G.day++;
        }
        printf("\nGame Over! Final Gold: %d\n", G.gold);
        Leaderboard = bst_insert(Leaderboard, G.gold, G.name);
        if (Leaderboard) {
            printf("\n--- Leaderboard ---\n");
            bst_inorder_desc(Leaderboard);
        }
        show_chart(&G);
        for (int i = 0; i < G.log_count; i++) printf("%s\n", G.logs[i]);
        stack_free(&u);
        queue_free(&q);
    }    if (Leaderboard) bst_free(Leaderboard);
    return 0;
}
