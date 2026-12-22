#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <queue>

struct adjlist {
    int v;
    struct adjlist *next;
};

/* queue on a singly linked list: the same idea as lab3 */
struct qnode {
    int v;
    struct qnode *next;
};

struct list_queue {
    struct qnode *head;
    struct qnode *last;

    list_queue() : head(NULL), last(NULL) {}
    void push(int v);
    int front();
    void pop();
    bool empty();
};

int **create_matrix(int rows, int cols) {
    int **m;
    int i, j;

    m = (int **)malloc(rows * sizeof(int *));
    if (m == NULL) {
        printf("Memory error\n");
        exit(1);
    }
    for (i = 0; i < rows; i++) {
        m[i] = (int *)malloc(cols * sizeof(int));
        if (m[i] == NULL) {
            printf("Memory error\n");
            exit(1);
        }
        for (j = 0; j < cols; j++)
            m[i][j] = 0;
    }
    return m;
}

void free_matrix(int **m, int rows) {
    int i;
    for (i = 0; i < rows; i++)
        free(m[i]);
    free(m);
}

void print_matrix(int **m, int rows, int cols) {
    int i, j;
    for (i = 0; i < rows; i++) {
        for (j = 0; j < cols; j++)
            printf("%3d", m[i][j]);
        printf("\n");
    }
}

/* random undirected graph: symmetric, no loops */
void fill_adj(int **a, int n, double p) {
    int i, j;
    for (i = 0; i < n; i++) {
        a[i][i] = 0;
        for (j = i + 1; j < n; j++) {
            a[i][j] = ((double)rand() / ((double)RAND_MAX + 1.0) < p) ? 1 : 0;
            a[j][i] = a[i][j];
        }
    }
}

/* --- queue --- */

void list_queue::push(int v) {
    struct qnode *p;

    p = (struct qnode *)malloc(sizeof(struct qnode));
    if (p == NULL) {
        printf("Memory error\n");
        exit(1);
    }
    p->v = v;
    p->next = NULL;

    if (head == NULL)
        head = p;
    else
        last->next = p;
    last = p;
}

int list_queue::front() {
    return head->v;
}

void list_queue::pop() {
    struct qnode *tmp;

    tmp = head;
    head = head->next;
    free(tmp);
    if (head == NULL)
        last = NULL;
}

bool list_queue::empty() {
    return head == NULL;
}

/* --- BFS over the adjacency matrix --- */

/* BFS(v): all nearest neighbours first, then the neighbours of the
   neighbours and so on; the queue keeps the order of visiting */
template <typename Queue>
void bfs_matrix(int **a, int n, int v, int *num, bool show_order) {
    Queue q;
    int cur, i;

    q.push(v);
    num[v] = 1;

    while (!q.empty()) {
        cur = q.front();
        q.pop();
        if (show_order)
            printf(" %d", cur + 1);

        for (i = 0; i < n; i++)
            if (a[cur][i] == 1 && num[i] == 0) {
                q.push(i);
                num[i] = 1;
            }
    }
}

/* run BFS for every vertex that is still unvisited */
template <typename Queue>
void bfs_matrix_all(int **a, int n, bool show_order) {
    int *num;
    int i;

    num = (int *)malloc(n * sizeof(int));
    if (num == NULL) {
        printf("Memory error\n");
        exit(1);
    }
    for (i = 0; i < n; i++)
        num[i] = 0;

    if (show_order)
        printf("BFS order:");
    for (i = 0; i < n; i++)
        if (num[i] == 0)
            bfs_matrix<Queue>(a, n, i, num, show_order);
    if (show_order)
        printf("\n");

    free(num);
}

/* --- adjacency lists --- */

/* lists are built from the matrix, neighbours go in ascending order */
struct adjlist **create_lists(int **a, int n) {
    struct adjlist **head;
    struct adjlist *p;
    int i, j;

    head = (struct adjlist **)malloc(n * sizeof(struct adjlist *));
    if (head == NULL) {
        printf("Memory error\n");
        exit(1);
    }
    for (i = 0; i < n; i++) {
        head[i] = NULL;
        for (j = n - 1; j >= 0; j--) {
            if (a[i][j] == 1) {
                p = (struct adjlist *)malloc(sizeof(struct adjlist));
                if (p == NULL) {
                    printf("Memory error\n");
                    exit(1);
                }
                p->v = j;
                p->next = head[i];
                head[i] = p;
            }
        }
    }
    return head;
}

void free_lists(struct adjlist **head, int n) {
    struct adjlist *p, *q;
    int i;

    for (i = 0; i < n; i++) {
        p = head[i];
        while (p != NULL) {
            q = p->next;
            free(p);
            p = q;
        }
    }
    free(head);
}

void print_lists(struct adjlist **head, int n) {
    struct adjlist *p;
    int i;

    for (i = 0; i < n; i++) {
        printf("%2d:", i + 1);
        for (p = head[i]; p != NULL; p = p->next)
            printf(" %d", p->v + 1);
        printf("\n");
    }
}

/* the same BFS, but the neighbours are taken from the list */
void bfs_list(struct adjlist **head, int v, int *num) {
    std::queue<int> q;
    struct adjlist *p;
    int cur;

    q.push(v);
    num[v] = 1;

    while (!q.empty()) {
        cur = q.front();
        q.pop();
        printf(" %d", cur + 1);

        for (p = head[cur]; p != NULL; p = p->next)
            if (num[p->v] == 0) {
                q.push(p->v);
                num[p->v] = 1;
            }
    }
}

void bfs_list_all(struct adjlist **head, int n) {
    int *num;
    int i;

    num = (int *)malloc(n * sizeof(int));
    if (num == NULL) {
        printf("Memory error\n");
        return;
    }
    for (i = 0; i < n; i++)
        num[i] = 0;

    printf("BFS order:");
    for (i = 0; i < n; i++)
        if (num[i] == 0)
            bfs_list(head, i, num);
    printf("\n");

    free(num);
}

/* matrix + BFS */
void task1(int **a, int n) {
    printf("\nAdjacency matrix:\n");
    print_matrix(a, n, n);

    bfs_matrix_all<std::queue<int> >(a, n, true);
}

/* adjacency lists + the same BFS */
void task2(int **a, int n) {
    struct adjlist **head;

    head = create_lists(a, n);

    printf("\nAdjacency lists:\n");
    print_lists(head, n);

    bfs_list_all(head, n);

    free_lists(head, n);
}

/* matrix + BFS with the queue from lab3 */
void task3(int **a, int n) {
    printf("\nAdjacency matrix:\n");
    print_matrix(a, n, n);

    bfs_matrix_all<list_queue>(a, n, true);
}

/* same graph and traversal, different queues; no printing in the timed runs */
void task4(double p) {
    const int repeats = 20;
    int sizes[] = {100, 200, 400, 800, 1600};
    int **a;
    int k, n, i;
    clock_t t0, t1, t2;
    double standard_time, list_time;

    printf("\n%5s %16s %16s\n", "n", "std::queue (s)", "list queue (s)");
    for (k = 0; k < 5; k++) {
        n = sizes[k];
        a = create_matrix(n, n);
        fill_adj(a, n, p);

        t0 = clock();
        for (i = 0; i < repeats; i++)
            bfs_matrix_all<std::queue<int> >(a, n, false);
        t1 = clock();
        for (i = 0; i < repeats; i++)
            bfs_matrix_all<list_queue>(a, n, false);
        t2 = clock();

        standard_time = (double)(t1 - t0) / CLOCKS_PER_SEC / repeats;
        list_time = (double)(t2 - t1) / CLOCKS_PER_SEC / repeats;
        printf("%5d %16.6f %16.6f\n", n, standard_time, list_time);
        free_matrix(a, n);
    }
}

int main(void) {
    int **a;
    int n, choice;
    double p;

    srand(time(NULL));

    printf("lab8\n");
    printf("Enter number of vertices: ");
    if (scanf("%d", &n) != 1 || n < 1) {
        printf("wrong\n");
        return 0;
    }

    printf("Enter edge probability (0..1): ");
    if (scanf("%lf", &p) != 1 || !(p >= 0.0 && p <= 1.0)) {
        printf("wrong\n");
        return 0;
    }

    a = create_matrix(n, n);
    fill_adj(a, n, p);

    /* the same graph is reused for every menu item */
    while (1) {
        printf("\n1 - adjacency matrix, BFS with std::queue\n");
        printf("2 - adjacency lists, BFS\n");
        printf("3 - adjacency matrix, BFS with list queue\n");
        printf("4 - queue time comparison\n");
        printf("0 - exit\n");
        printf("> ");
        if (scanf("%d", &choice) != 1)
            break;

        if (choice == 0)
            break;
        if (choice == 1)
            task1(a, n);
        else if (choice == 2)
            task2(a, n);
        else if (choice == 3)
            task3(a, n);
        else if (choice == 4)
            task4(p);
        else
            printf("wrong\n");
    }

    free_matrix(a, n);
    return 0;
}
