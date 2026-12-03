#include <stdio.h>
#include <stdlib.h>
#include <time.h>

struct adjlist {
    int v;
    struct adjlist *next;
};

/* queue on a singly linked list: the same idea as lab3 */
struct qnode {
    int v;
    struct qnode *next;
};

struct queue {
    struct qnode *head;
    struct qnode *last;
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

void queue_init(struct queue *q) {
    q->head = NULL;
    q->last = NULL;
}

void queue_push(struct queue *q, int v) {
    struct qnode *p;

    p = (struct qnode *)malloc(sizeof(struct qnode));
    if (p == NULL) {
        printf("Memory error\n");
        return;
    }
    p->v = v;
    p->next = NULL;

    if (q->head == NULL) {
        q->head = p;
        q->last = p;
    } else {
        q->last->next = p;
        q->last = p;
    }
}

int queue_front(struct queue *q) {
    return q->head->v;
}

void queue_pop(struct queue *q) {
    struct qnode *tmp;

    if (q->head == NULL) return;
    tmp = q->head;
    q->head = q->head->next;
    free(tmp);
    if (q->head == NULL) q->last = NULL;
}

int queue_empty(struct queue *q) {
    return q->head == NULL;
}

void queue_free(struct queue *q) {
    while (!queue_empty(q))
        queue_pop(q);
}

/* --- BFS over the adjacency matrix --- */

/* BFS(v): all nearest neighbours first, then the neighbours of the
   neighbours and so on; the queue keeps the order of visiting */
void bfs_matrix(int **a, int n, int v, int *num) {
    struct queue q;
    int cur, i;

    queue_init(&q);
    queue_push(&q, v);
    num[v] = 1;

    while (!queue_empty(&q)) {
        cur = queue_front(&q);
        queue_pop(&q);
        printf(" %d", cur + 1);

        for (i = 0; i < n; i++)
            if (a[cur][i] == 1 && num[i] == 0) {
                queue_push(&q, i);
                num[i] = 1;
            }
    }

    queue_free(&q);
}

/* run BFS for every vertex that is still unvisited */
void bfs_matrix_all(int **a, int n) {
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
            bfs_matrix(a, n, i, num);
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
    struct queue q;
    struct adjlist *p;
    int cur;

    queue_init(&q);
    queue_push(&q, v);
    num[v] = 1;

    while (!queue_empty(&q)) {
        cur = queue_front(&q);
        queue_pop(&q);
        printf(" %d", cur + 1);

        for (p = head[cur]; p != NULL; p = p->next)
            if (num[p->v] == 0) {
                queue_push(&q, p->v);
                num[p->v] = 1;
            }
    }

    queue_free(&q);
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

    bfs_matrix_all(a, n);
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

int main(void) {
    int **a;
    int n, choice;
    double p;

    srand(time(NULL));

    printf("lab8\n");
    printf("Enter number of vertices: ");
    scanf("%d", &n);
    if (n < 1) {
        printf("wrong\n");
        return 0;
    }

    printf("Enter edge probability (0..1): ");
    scanf("%lf", &p);
    if (p < 0.0 || p > 1.0) {
        printf("wrong\n");
        return 0;
    }

    a = create_matrix(n, n);
    fill_adj(a, n, p);

    /* the same graph is reused for every menu item */
    while (1) {
        printf("\n1 - adjacency matrix, BFS\n");
        printf("2 - adjacency lists, BFS\n");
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
        else
            printf("wrong\n");
    }

    free_matrix(a, n);
    return 0;
}