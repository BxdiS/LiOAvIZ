#include <stdio.h>
#include <stdlib.h>
#include <time.h>

struct adjlist {
    int v;
    struct adjlist *next;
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

/* --- recursive DFS over the adjacency matrix --- */

/* DFS(v): mark v, print it, go to the first unvisited neighbour */
void dfs_matrix(int **a, int n, int v, int *num) {
    int i;

    num[v] = 1;
    printf(" %d", v + 1);
    for (i = 0; i < n; i++)
        if (a[v][i] == 1 && num[i] == 0)
            dfs_matrix(a, n, i, num);
}

/* run DFS from the start vertex, then for every vertex that is still unvisited */
void dfs_matrix_all(int **a, int n, int start) {
    int *num;
    int i;

    num = (int *)malloc(n * sizeof(int));
    if (num == NULL) {
        printf("Memory error\n");
        return;
    }
    for (i = 0; i < n; i++)
        num[i] = 0;

    printf("DFS order:");
    dfs_matrix(a, n, start, num);
    for (i = 0; i < n; i++)
        if (num[i] == 0)
            dfs_matrix(a, n, i, num);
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

/* the same recursive DFS, but neighbours are taken from the list */
void dfs_list(struct adjlist **head, int v, int *num) {
    struct adjlist *p;

    num[v] = 1;
    printf(" %d", v + 1);
    for (p = head[v]; p != NULL; p = p->next)
        if (num[p->v] == 0)
            dfs_list(head, p->v, num);
}

void dfs_list_all(struct adjlist **head, int n, int start) {
    int *num;
    int i;

    num = (int *)malloc(n * sizeof(int));
    if (num == NULL) {
        printf("Memory error\n");
        return;
    }
    for (i = 0; i < n; i++)
        num[i] = 0;

    printf("DFS order:");
    dfs_list(head, start, num);
    for (i = 0; i < n; i++)
        if (num[i] == 0)
            dfs_list(head, i, num);
    printf("\n");

    free(num);
}

/* --- non-recursive DFS over the adjacency matrix --- */

/* the stack keeps the current path; pos[k] is the next row element
   that has to be checked for the vertex stack[k] */
void dfs_stack(int **a, int n, int start, int *num) {
    int *stack, *pos;
    int top, v, i;

    stack = (int *)malloc(n * sizeof(int));
    pos = (int *)malloc(n * sizeof(int));
    if (stack == NULL || pos == NULL) {
        printf("Memory error\n");
        free(stack);
        free(pos);
        return;
    }

    top = 0;
    stack[top] = start;
    pos[top] = 0;
    top++;
    num[start] = 1;
    printf(" %d", start + 1);

    while (top > 0) {
        v = stack[top - 1];
        i = pos[top - 1];
        while (i < n && (a[v][i] != 1 || num[i] == 1))
            i++;
        pos[top - 1] = i;

        if (i < n) {
            num[i] = 1;
            printf(" %d", i + 1);
            stack[top] = i;
            pos[top] = 0;
            top++;
        } else {
            top--;      /* no more neighbours: step back */
        }
    }

    free(stack);
    free(pos);
}

void dfs_stack_all(int **a, int n, int start) {
    int *num;
    int i;

    num = (int *)malloc(n * sizeof(int));
    if (num == NULL) {
        printf("Memory error\n");
        return;
    }
    for (i = 0; i < n; i++)
        num[i] = 0;

    printf("DFS order:");
    dfs_stack(a, n, start, num);
    for (i = 0; i < n; i++)
        if (num[i] == 0)
            dfs_stack(a, n, i, num);
    printf("\n");

    free(num);
}

/* ask for the start vertex; an isolated vertex cannot be chosen */
int ask_start(int **a, int n) {
    int s, i, deg;

    while (1) {
        printf("Enter start vertex (1..%d): ", n);
        if (scanf("%d", &s) != 1) {
            printf("wrong\n");
            while (getchar() != '\n')
                ;
            continue;
        }
        if (s < 1 || s > n) {
            printf("wrong\n");
            continue;
        }
        deg = 0;
        for (i = 0; i < n; i++)
            deg += a[s - 1][i];
        if (deg == 0) {
            printf("vertex %d is isolated, choose another one\n", s);
            continue;
        }
        return s - 1;
    }
}

/* matrix + recursive DFS */
void task1(int **a, int n) {
    int start;
    clock_t t0, t1;

    printf("\nAdjacency matrix:\n");
    print_matrix(a, n, n);

    start = ask_start(a, n);
    t0 = clock();
    dfs_matrix_all(a, n, start);
    t1 = clock();
    printf("Time: %.6f s\n", (double)(t1 - t0) / CLOCKS_PER_SEC);
}

/* adjacency lists + the same recursive DFS */
void task2(int **a, int n) {
    struct adjlist **head;
    int start;
    clock_t t0, t1;

    head = create_lists(a, n);

    printf("\nAdjacency lists:\n");
    print_lists(head, n);

    start = ask_start(a, n);
    t0 = clock();
    dfs_list_all(head, n, start);
    t1 = clock();
    printf("Time: %.6f s\n", (double)(t1 - t0) / CLOCKS_PER_SEC);

    free_lists(head, n);
}

/* matrix + non-recursive DFS */
void task3(int **a, int n) {
    int start;
    clock_t t0, t1;

    printf("\nAdjacency matrix:\n");
    print_matrix(a, n, n);

    start = ask_start(a, n);
    t0 = clock();
    dfs_stack_all(a, n, start);
    t1 = clock();
    printf("Time: %.6f s\n", (double)(t1 - t0) / CLOCKS_PER_SEC);
}

int main(void) {
    int **a;
    int n, choice;
    double p;

    srand(time(NULL));

    printf("lab7\n");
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
        printf("\n1 - adjacency matrix, recursive DFS\n");
        printf("2 - adjacency lists, recursive DFS\n");
        printf("3 - adjacency matrix, non-recursive DFS\n");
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
        else
            printf("wrong\n");
    }

    free_matrix(a, n);
    return 0;
}