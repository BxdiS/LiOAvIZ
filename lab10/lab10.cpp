#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <queue>

int **create_matrix(int n) {
    int **a;
    int i;

    a = (int **)malloc(n * sizeof(int *));
    if (a == NULL) {
        printf("Memory error\n");
        exit(1);
    }
    for (i = 0; i < n; i++) {
        a[i] = (int *)malloc(n * sizeof(int));
        if (a[i] == NULL) {
            printf("Memory error\n");
            exit(1);
        }
    }
    return a;
}

void free_matrix(int **a, int n) {
    int i;

    for (i = 0; i < n; i++)
        free(a[i]);
    free(a);
}

void print_matrix(int **a, int n) {
    int i, j;

    printf("\nAdjacency matrix:\n");
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++)
            printf("%3d", a[i][j]);
        printf("\n");
    }
}

/* zero means no edge; weights are 1..9, or just 1 for an unweighted graph */
void fill_adj(int **a, int n, double p, bool weighted, bool directed) {
    int i, j;

    for (i = 0; i < n; i++) {
        a[i][i] = 0;
        for (j = directed ? 0 : i + 1; j < n; j++) {
            if (i == j)
                continue;
            a[i][j] = 0;
            if ((double)rand() / ((double)RAND_MAX + 1.0) < p)
                a[i][j] = weighted ? 1 + rand() % 9 : 1;
            if (!directed)
                a[j][i] = a[i][j];
        }
    }
}

void reset_dist(long long *dist, int n) {
    int i;

    for (i = 0; i < n; i++)
        dist[i] = -1;
}

/* BFSD from the lab manual: keep the weight of the first path found */
void bfs_dist(int **a, int n, int start, long long *dist) {
    std::queue<int> q;
    int v, i;

    q.push(start);
    dist[start] = 0;
    while (!q.empty()) {
        v = q.front();
        q.pop();
        printf(" %d", v + 1);

        for (i = 0; i < n; i++)
            if (a[v][i] > 0 && dist[i] == -1) {
                q.push(i);
                dist[i] = dist[v] + a[v][i];
            }
    }
}

/* Dijkstra: the last settled distance is the eccentricity */
long long eccentricity(int **a, int n, int start, long long *dist, bool *used) {
    int i, step, v;
    long long length, farthest;

    reset_dist(dist, n);
    for (i = 0; i < n; i++)
        used[i] = false;
    dist[start] = 0;
    farthest = 0;

    for (step = 0; step < n; step++) {
        v = -1;
        for (i = 0; i < n; i++)
            if (!used[i] && dist[i] >= 0 && (v == -1 || dist[i] < dist[v]))
                v = i;
        if (v == -1)
            return -1;

        used[v] = true;
        farthest = dist[v];
        for (i = 0; i < n; i++)
            if (!used[i] && a[v][i] > 0) {
                length = dist[v] + a[v][i];
                if (dist[i] == -1 || length < dist[i])
                    dist[i] = length;
            }
    }
    return farthest;
}

void print_vertices(const char *label, long long *ecc, int n, long long value) {
    int i;

    printf("%s:", label);
    for (i = 0; i < n; i++)
        if (ecc[i] == value)
            printf(" %d", i + 1);
    printf("\n");
}

/* BFSD distances from one vertex */
void task1(int **a, int n) {
    long long *dist;
    int start, i;

    print_matrix(a, n);
    printf("Enter start vertex (1..%d): ", n);
    if (scanf("%d", &start) != 1 || start < 1 || start > n) {
        printf("wrong\n");
        return;
    }

    dist = (long long *)malloc(n * sizeof(long long));
    if (dist == NULL) {
        printf("Memory error\n");
        exit(1);
    }
    reset_dist(dist, n);

    printf("BFS order:");
    bfs_dist(a, n, start - 1, dist);
    printf("\nBFSD path lengths from %d (-1 = unreachable):\n", start);
    for (i = 0; i < n; i++)
        printf(" %d: %lld\n", i + 1, dist[i]);

    free(dist);
}

/* radius, diameter, and vertices based on shortest paths */
void task2(int **a, int n) {
    long long *dist, *ecc;
    bool *used;
    long long radius, diameter;
    int i;

    print_matrix(a, n);

    dist = (long long *)malloc(n * sizeof(long long));
    ecc = (long long *)malloc(n * sizeof(long long));
    used = (bool *)malloc(n * sizeof(bool));
    if (dist == NULL || ecc == NULL || used == NULL) {
        printf("Memory error\n");
        exit(1);
    }

    for (i = 0; i < n; i++) {
        ecc[i] = eccentricity(a, n, i, dist, used);
        if (ecc[i] == -1)
            break;
    }

    if (i < n) {
        printf("Radius, diameter, center and periphery are undefined: "
               "not all vertex pairs are reachable.\n");
    } else {
        radius = diameter = ecc[0];
        printf("Eccentricities (shortest paths):\n");
        for (i = 0; i < n; i++) {
            printf(" %d: %lld\n", i + 1, ecc[i]);
            if (ecc[i] < radius)
                radius = ecc[i];
            if (ecc[i] > diameter)
                diameter = ecc[i];
        }

        printf("Radius: %lld\n", radius);
        printf("Diameter: %lld\n", diameter);
        print_vertices("Central vertices", ecc, n, radius);
        print_vertices("Peripheral vertices", ecc, n, diameter);
    }

    free(used);
    free(ecc);
    free(dist);
}

int main(int argc, char *argv[]) {
    int **a;
    int n, choice;
    double p;
    bool weighted, directed;

    srand(time(NULL));
    printf("lab10\n");

    if (argc == 1) {
        printf("Enter graph type (0 - unweighted, 1 - weighted): ");
        if (scanf("%d", &choice) != 1 || (choice != 0 && choice != 1)) {
            printf("wrong\n");
            return 1;
        }
        weighted = choice == 1;
        printf("Enter graph orientation (0 - undirected, 1 - directed): ");
        if (scanf("%d", &choice) != 1 || (choice != 0 && choice != 1)) {
            printf("wrong\n");
            return 1;
        }
        directed = choice == 1;
    } else if (argc == 3 &&
               (strcmp(argv[1], "weighted") == 0 || strcmp(argv[1], "unweighted") == 0) &&
               (strcmp(argv[2], "undirected") == 0 || strcmp(argv[2], "directed") == 0)) {
        weighted = strcmp(argv[1], "weighted") == 0;
        directed = strcmp(argv[2], "directed") == 0;
    } else {
        printf("Usage: %s [weighted|unweighted undirected|directed]\n", argv[0]);
        return 1;
    }

    printf("Enter number of vertices: ");
    if (scanf("%d", &n) != 1 || n < 1) {
        printf("wrong\n");
        return 1;
    }
    printf("Enter edge probability (0..1): ");
    if (scanf("%lf", &p) != 1 || !(p >= 0.0 && p <= 1.0)) {
        printf("wrong\n");
        return 1;
    }

    a = create_matrix(n);
    fill_adj(a, n, p, weighted, directed);
    printf("%s %s graph\n", weighted ? "Weighted" : "Unweighted",
           directed ? "directed" : "undirected");

    while (1) {
        printf("\n1 - BFSD path lengths\n");
        printf("2 - radius, diameter, center and periphery\n");
        printf("0 - exit\n");
        printf("> ");
        if (scanf("%d", &choice) != 1 || choice == 0)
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
