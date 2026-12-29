#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define ROOMS 5
#define MEDS 4

struct Room  { int used; char name[30]; };                 /* array       */
struct Med   { char name[20]; int stock; };                /* array       */
struct Order { int room, med, qty, time, pri; struct Order *next; };

struct Room room[ROOMS];
struct Med med[MEDS] = {{"Paracetamol",20},{"Amoxicillin",15},{"Insulin",5},{"ORS",10}};
struct Order *queue = NULL;    /* priority queue (sorted linked list) */
struct Order *history = NULL;  /* stack of medicines already given    */

int readInt(const char *msg, int lo, int hi) {
    char s[50]; int v;
    while (1) {
        printf("%s", msg);
        if (!fgets(s, sizeof s, stdin)) exit(0);
        if (sscanf(s, "%d", &v) == 1 && v >= lo && v <= hi) return v;
        printf("Enter a number from %d to %d\n", lo, hi);
    }
}
int askRoom(void) { return readInt("Room (1-5): ", 1, ROOMS) - 1; }

void printOrder(struct Order *o) {
    printf("Room %d | %s | %s x%d | %02d:%02d | %s\n", o->room + 1, room[o->room].name,
           med[o->med].name, o->qty, o->time / 100, o->time % 100,
           o->pri == 1 ? "EMERGENCY" : "Normal");
}
void enqueue(struct Order *n) {          /* emergency first, then earliest time */
    struct Order **p = &queue;
    while (*p && ((*p)->pri < n->pri || ((*p)->pri == n->pri && (*p)->time <= n->time)))
        p = &(*p)->next;
    n->next = *p; *p = n;
}
void admit(void) {
    int r = askRoom();
    if (room[r].used) { printf("Room is occupied\n"); return; }
    printf("Patient name: ");
    if (!fgets(room[r].name, sizeof room[r].name, stdin)) exit(0);
    room[r].name[strcspn(room[r].name, "\n")] = '\0';
    room[r].used = 1;
    printf("Admitted %s to room %d\n", room[r].name, r + 1);
}
void addOrder(void) {
    int r = askRoom(), m, q, t; struct Order *n;
    if (!room[r].used) { printf("Room is empty\n"); return; }
    for (m = 0; m < MEDS; m++) printf("%d.%s(%d)  ", m + 1, med[m].name, med[m].stock);
    m = readInt("\nMedicine: ", 1, MEDS) - 1;
    q = readInt("Quantity: ", 1, 100);
    if (q > med[m].stock) { printf("Not enough stock\n"); return; }
    t = readInt("Time (HHMM): ", 0, 2359);
    if (t % 100 > 59) { printf("Invalid time\n"); return; }
    n = malloc(sizeof *n);
    if (!n) return;
    n->room = r; n->med = m; n->qty = q; n->time = t;
    n->pri = readInt("Priority (1=Emergency, 2=Normal): ", 1, 2);
    med[m].stock -= q;                   /* reserve stock */
    enqueue(n);
    printf("Order added\n");
}
void dispense(void) {
    struct Order *o = queue;
    if (!o) { printf("No pending medicines\n"); return; }
    queue = o->next;                     /* dequeue */
    printf("GIVEN: "); printOrder(o);
    o->next = history; history = o;      /* push */
}
void show(struct Order *o) {
    if (!o) printf("Nothing to show\n");
    for (; o; o = o->next) printOrder(o);
}
void status(void) {
    int i;
    for (i = 0; i < ROOMS; i++)
        printf("Room %d: %s\n", i + 1, room[i].used ? room[i].name : "Empty");
    for (i = 0; i < MEDS; i++) printf("%s: %d left\n", med[i].name, med[i].stock);
}
void discharge(void) {
    int r = askRoom(); struct Order **p = &queue, **h = &history, *d;
    if (!room[r].used) { printf("Room is empty\n"); return; }
    while (*p) {                         /* cancel pending, return stock */
        if ((*p)->room == r) { d = *p; med[d->med].stock += d->qty; *p = d->next; free(d); }
        else p = &(*p)->next;
    }
    while (*h) {                         /* clear this patient's history */
        if ((*h)->room == r) { d = *h; *h = d->next; free(d); }
        else h = &(*h)->next;
    }
    printf("Discharged %s\n", room[r].name);
    room[r].used = 0;
}
int main(void) {
    while (1) {
        printf("\n1.Admit 2.Order 3.Give next 4.Pending 5.History 6.Rooms/Stock 7.Discharge 0.Exit\n");
        switch (readInt("Choice: ", 0, 7)) {
            case 1: admit(); break;
            case 2: addOrder(); break;
            case 3: dispense(); break;
            case 4: show(queue); break;
            case 5: show(history); break;
            case 6: status(); break;
            case 7: discharge(); break;
            default: return 0;
        }
    }
}
