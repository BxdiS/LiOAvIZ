#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <queue>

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

/* --- BFS distances over the adjacency matrix --- */

/* before the call all dist[i] must be -1; 0 means "the start vertex" */
void bfs_dist_matrix(int **a, int n, int start, int *dist, bool show_order) {
    std::queue<int> q;
    int v, i;

    q.push(start);
    dist[start] = 0;

    while (!q.empty()) {
        v = q.front();
        q.pop();
        if (show_order)
            printf(" %d", v + 1);

        for (i = 0; i < n; i++)
            if (a[v][i] == 1 && dist[i] == -1) {
                q.push(i);
                dist[i] = dist[v] + 1;
            }
    }
}

/* --- BFS distances over the adjacency lists --- */

void bfs_dist_list(struct adjlist **head, int start, int *dist, bool show_order) {
    std::queue<int> q;
    struct adjlist *p;
    int v;

    q.push(start);
    dist[start] = 0;

    while (!q.empty()) {
        v = q.front();
        q.pop();
        if (show_order)
            printf(" %d", v + 1);

        for (p = head[v]; p != NULL; p = p->next)
            if (dist[p->v] == -1) {
                q.push(p->v);
                dist[p->v] = dist[v] + 1;
            }
    }
}

/* --- DFS distances over the adjacency matrix --- */

/* the distance is the length of the DFS-tree path, not always the shortest */
void dfs_dist_matrix(int **a, int n, int v, int *dist) {
    int i;

    for (i = 0; i < n; i++)
        if (a[v][i] == 1 && dist[i] == -1) {
            dist[i] = dist[v] + 1;
            dfs_dist_matrix(a, n, i, dist);
        }
}

void dfs_dist_matrix_from(int **a, int n, int start, int *dist) {
    dist[start] = 0;
    dfs_dist_matrix(a, n, start, dist);
}

/* --- DFS distances over the adjacency lists --- */

void dfs_dist_list(struct adjlist **head, int v, int *dist) {
    struct adjlist *p;

    for (p = head[v]; p != NULL; p = p->next)
        if (dist[p->v] == -1) {
            dist[p->v] = dist[v] + 1;
            dfs_dist_list(head, p->v, dist);
        }
}

void dfs_dist_list_from(struct adjlist **head, int start, int *dist) {
    dist[start] = 0;
    dfs_dist_list(head, start, dist);
}

/* --- common helpers --- */

void reset_dist(int *dist, int n) {
    int i;

    for (i = 0; i < n; i++)
        dist[i] = -1;
}

int *new_dist(int n) {
    int *dist;

    dist = (int *)malloc(n * sizeof(int));
    if (dist == NULL) {
        printf("Memory error\n");
        exit(1);
    }
    reset_dist(dist, n);
    return dist;
}

void print_dist(int *dist, int n, int start, const char *label) {
    int i;

    printf("%s from %d (-1 = unreachable):\n", label, start + 1);
    for (i = 0; i < n; i++)
        printf(" %d: %d\n", i + 1, dist[i]);
}

bool has_neighbor(int **a, int n, int v) {
    int i;
    for (i = 0; i < n; i++)
        if (a[v][i])
            return true;
    return false;
}

int first_start(int **a, int n) {
    int v;
    for (v = 0; v < n; v++)
        if (has_neighbor(a, n, v))
            return v;
    return -1;
}

int ask_start(int **a, int n) {
    int s, result, ch;

    if (first_start(a, n) < 0) {
        printf("All vertices are isolated.\n");
        return -1;
    }

    while (1) {
        printf("Enter start vertex (1..%d): ", n);
        result = scanf("%d", &s);
        if (result == EOF)
            return -1;
        if (result != 1) {
            printf("wrong\n");
            while ((ch = getchar()) != '\n' && ch != EOF)
                ;
            continue;
        }
        if (s < 1 || s > n) {
            printf("wrong\n");
            continue;
        }
        if (!has_neighbor(a, n, s - 1)) {
            printf("Vertex is isolated. Choose another.\n");
            continue;
        }
        return s - 1;
    }
}

/* matrix + BFS distances */
void task1(int **a, int n) {
    int *dist;
    int start;
    clock_t t0, t1;

    printf("\nAdjacency matrix:\n");
    print_matrix(a, n, n);

    start = ask_start(a, n);
    if (start < 0)
        return;

    dist = new_dist(n);
    printf("BFS order:");
    t0 = clock();
    bfs_dist_matrix(a, n, start, dist, true);
    t1 = clock();
    printf("\n");

    print_dist(dist, n, start, "Distances");
    printf("Time: %.6f s\n", (double)(t1 - t0) / CLOCKS_PER_SEC);
    free(dist);
}

/* adjacency lists + BFS distances */
void task2(int **a, int n) {
    struct adjlist **head;
    int *dist;
    int start;
    clock_t t0, t1;

    head = create_lists(a, n);

    printf("\nAdjacency lists:\n");
    print_lists(head, n);

    start = ask_start(a, n);
    if (start < 0) {
        free_lists(head, n);
        return;
    }

    dist = new_dist(n);
    printf("BFS order:");
    t0 = clock();
    bfs_dist_list(head, start, dist, true);
    t1 = clock();
    printf("\n");

    print_dist(dist, n, start, "Distances");
    printf("Time: %.6f s\n", (double)(t1 - t0) / CLOCKS_PER_SEC);

    free(dist);
    free_lists(head, n);
}

/* matrix + DFS distances */
void task3(int **a, int n) {
    int *dist;
    int start;
    clock_t t0, t1;

    printf("\nAdjacency matrix:\n");
    print_matrix(a, n, n);

    start = ask_start(a, n);
    if (start < 0)
        return;

    dist = new_dist(n);
    t0 = clock();
    dfs_dist_matrix_from(a, n, start, dist);
    t1 = clock();

    print_dist(dist, n, start, "DFS-tree path lengths");
    printf("Time: %.6f s\n", (double)(t1 - t0) / CLOCKS_PER_SEC);
    free(dist);
}

/* adjacency lists + DFS distances */
void task4(int **a, int n) {
    struct adjlist **head;
    int *dist;
    int start;
    clock_t t0, t1;

    head = create_lists(a, n);

    printf("\nAdjacency lists:\n");
    print_lists(head, n);

    start = ask_start(a, n);
    if (start < 0) {
        free_lists(head, n);
        return;
    }

    dist = new_dist(n);
    t0 = clock();
    dfs_dist_list_from(head, start, dist);
    t1 = clock();

    print_dist(dist, n, start, "DFS-tree path lengths");
    printf("Time: %.6f s\n", (double)(t1 - t0) / CLOCKS_PER_SEC);

    free(dist);
    free_lists(head, n);
}

/* time of BFS and DFS distances for graphs of different orders */
void task5(double p) {
    const int repeats = 20;
    int sizes[] = {100, 200, 400, 800, 1600};
    int count = 5;
    int **a;
    struct adjlist **head;
    int *dist;
    int k, n, i, start;
    clock_t t0, t1;
    double tb1, td1, tb2, td2;

    printf("\nAverage time per run (s):\n");
    printf("%5s %12s %12s %12s %12s\n", "n", "BFS matrix",
           "DFS matrix", "BFS lists", "DFS lists");

    for (k = 0; k < count; k++) {
        n = sizes[k];

        a = create_matrix(n, n);
        fill_adj(a, n, p);
        start = first_start(a, n);
        if (start < 0) {
            printf("%5d   no edges\n", n);
            free_matrix(a, n);
            continue;
        }
        head = create_lists(a, n);
        dist = new_dist(n);

        t0 = clock();
        for (i = 0; i < repeats; i++) {
            reset_dist(dist, n);
            bfs_dist_matrix(a, n, start, dist, false);
        }
        t1 = clock();
        tb1 = (double)(t1 - t0) / CLOCKS_PER_SEC / repeats;

        t0 = clock();
        for (i = 0; i < repeats; i++) {
            reset_dist(dist, n);
            dfs_dist_matrix_from(a, n, start, dist);
        }
        t1 = clock();
        td1 = (double)(t1 - t0) / CLOCKS_PER_SEC / repeats;

        t0 = clock();
        for (i = 0; i < repeats; i++) {
            reset_dist(dist, n);
            bfs_dist_list(head, start, dist, false);
        }
        t1 = clock();
        tb2 = (double)(t1 - t0) / CLOCKS_PER_SEC / repeats;

        t0 = clock();
        for (i = 0; i < repeats; i++) {
            reset_dist(dist, n);
            dfs_dist_list_from(head, start, dist);
        }
        t1 = clock();
        td2 = (double)(t1 - t0) / CLOCKS_PER_SEC / repeats;

        printf("%5d %12.6f %12.6f %12.6f %12.6f\n", n, tb1, td1, tb2, td2);

        free(dist);
        free_lists(head, n);
        free_matrix(a, n);
    }
}

int main(void) {
    int **a;
    int n, choice;
    double p;

    srand(time(NULL));

    printf("lab9\n");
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
        printf("\n1 - adjacency matrix, BFS distances\n");
        printf("2 - adjacency lists, BFS distances\n");
        printf("3 - adjacency matrix, DFS distances\n");
        printf("4 - adjacency lists, DFS distances\n");
        printf("5 - time comparison\n");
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
            task4(a, n);
        else if (choice == 5)
            task5(p);
        else
            printf("wrong\n");
    }

    free_matrix(a, n);
    return 0;
}
