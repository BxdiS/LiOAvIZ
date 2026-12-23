/*
 * maze.c - search for a path in a maze
 * course project: "Implementation of a maze path search algorithm"
 *
 * build: gcc -Wall -o maze.exe maze.c
 * run:   maze.exe
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>

#define MAX_W 60
#define MAX_H 60
#define INF 1000000000

/* wall bits of a cell */
#define W_TOP    1
#define W_RIGHT  2
#define W_BOTTOM 4
#define W_LEFT   8

/* directions: 0 up, 1 right, 2 down, 3 left */
static const int dx[4] = {0, 1, 0, -1};
static const int dy[4] = {-1, 0, 1, 0};
static const int wall_bit[4] = {W_TOP, W_RIGHT, W_BOTTOM, W_LEFT};
static const int opposite[4] = {W_BOTTOM, W_LEFT, W_TOP, W_RIGHT};

typedef struct {
    int x, y;
} Point;

typedef struct {
    int w, h;                          /* size in cells */
    unsigned char wall[MAX_H][MAX_W];  /* wall bit mask */
    unsigned char cost[MAX_H][MAX_W];  /* terrain cost: 1 - floor, 3 - swamp */
    Point start, finish;
} Maze;

typedef struct {
    Point p[MAX_W * MAX_H];
    int len;
} Path;

typedef struct {
    int visited;    /* cells visited by the algorithm */
    int path_len;   /* number of cells in the path */
    int path_cost;  /* total cost of the path */
    double time_ms; /* search time */
} Result;

typedef struct {
    int key;
    int idx;
} HeapItem;

typedef struct {
    HeapItem *a;
    int n;
    int cap;
} Heap;

/* ---------------- maze basics ---------------- */

void maze_init(Maze *m, int w, int h)
{
    int x, y;

    m->w = w;
    m->h = h;
    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++) {
            m->wall[y][x] = W_TOP | W_RIGHT | W_BOTTOM | W_LEFT;
            m->cost[y][x] = 1;
        }
    }
    m->start.x = 0;
    m->start.y = 0;
    m->finish.x = w - 1;
    m->finish.y = h - 1;
}

/* is the passage from (x, y) in direction d open? */
int maze_open(const Maze *m, int x, int y, int d)
{
    int nx, ny;

    nx = x + dx[d];
    ny = y + dy[d];
    if (nx < 0 || ny < 0 || nx >= m->w || ny >= m->h)
        return 0;
    if (m->wall[y][x] & wall_bit[d])
        return 0;
    return 1;
}

/* remove the wall between two adjacent cells */
static void maze_carve(Maze *m, int x1, int y1, int x2, int y2)
{
    int d;

    for (d = 0; d < 4; d++) {
        if (x1 + dx[d] == x2 && y1 + dy[d] == y2) {
            m->wall[y1][x1] &= (unsigned char)~wall_bit[d];
            m->wall[y2][x2] &= (unsigned char)~opposite[d];
            return;
        }
    }
}

/* ---------------- generation: growing tree ---------------- */

/* remove some dead ends: this creates loops, so several paths exist */
static void maze_braid(Maze *m, int percent)
{
    int x, y, d, nx, ny, ncand, passages, pick;
    int cand[4];

    if (percent <= 0)
        return;

    for (y = 0; y < m->h; y++) {
        for (x = 0; x < m->w; x++) {
            ncand = 0;
            passages = 0;
            for (d = 0; d < 4; d++) {
                nx = x + dx[d];
                ny = y + dy[d];
                if (nx < 0 || ny < 0 || nx >= m->w || ny >= m->h)
                    continue;
                if (m->wall[y][x] & wall_bit[d])
                    cand[ncand++] = d;
                else
                    passages++;
            }
            if (passages != 1 || ncand == 0)
                continue;
            if (rand() % 100 >= percent)
                continue;
            pick = cand[rand() % ncand];
            maze_carve(m, x, y, x + dx[pick], y + dy[pick]);
        }
    }
}

void maze_generate(Maze *m, int w, int h, int swamp, int braid)
{
    int total, nactive, x, y, cur, nx, ny, d, ncand, pick;
    int cand[4];
    int *active;
    unsigned char *vis;

    maze_init(m, w, h);
    total = w * h;
    active = (int *)malloc(total * sizeof(int));
    vis = (unsigned char *)calloc(total, sizeof(unsigned char));
    if (active == NULL || vis == NULL) {
        printf("Memory error\n");
        exit(1);
    }

    cur = rand() % total;
    vis[cur] = 1;
    active[0] = cur;
    nactive = 1;

    while (nactive > 0) {
        pick = rand() % nactive;
        cur = active[pick];
        x = cur % w;
        y = cur / w;

        ncand = 0;
        for (d = 0; d < 4; d++) {
            nx = x + dx[d];
            ny = y + dy[d];
            if (nx < 0 || ny < 0 || nx >= w || ny >= h)
                continue;
            if (vis[ny * w + nx])
                continue;
            cand[ncand++] = d;
        }

        if (ncand > 0) {
            d = cand[rand() % ncand];
            nx = x + dx[d];
            ny = y + dy[d];
            maze_carve(m, x, y, nx, ny);
            vis[ny * w + nx] = 1;
            active[nactive++] = ny * w + nx;
        } else {
            active[pick] = active[nactive - 1];
            nactive--;
        }
    }

    free(active);
    free(vis);

    maze_braid(m, braid);

    /* random swamp cells make the terrain weighted */
    for (y = 0; y < h; y++)
        for (x = 0; x < w; x++)
            if (rand() % 100 < swamp)
                m->cost[y][x] = 3;

    m->start.x = 0;
    m->start.y = 0;
    m->finish.x = w - 1;
    m->finish.y = h - 1;
    m->cost[0][0] = 1;
    m->cost[h - 1][w - 1] = 1;
}

/* ---------------- rendering ---------------- */

static void maze_render(const Maze *m, const Path *path,
                        char g[MAX_H * 2 + 1][MAX_W * 2 + 1])
{
    int x, y, r, c, i, rows, cols;

    rows = 2 * m->h + 1;
    cols = 2 * m->w + 1;
    for (r = 0; r < rows; r++)
        for (c = 0; c < cols; c++)
            g[r][c] = ' ';

    for (y = 0; y < m->h; y++) {
        for (x = 0; x < m->w; x++) {
            g[2 * y + 1][2 * x + 1] =
                m->cost[y][x] == 3 ? '~' : m->cost[y][x] == 2 ? ':' : '.';
            if (m->wall[y][x] & W_TOP)
                g[2 * y][2 * x + 1] = '-';
            if (m->wall[y][x] & W_BOTTOM)
                g[2 * y + 2][2 * x + 1] = '-';
            if (m->wall[y][x] & W_LEFT)
                g[2 * y + 1][2 * x] = '|';
            if (m->wall[y][x] & W_RIGHT)
                g[2 * y + 1][2 * x + 2] = '|';
        }
    }

    for (r = 0; r <= m->h; r++)
        for (c = 0; c <= m->w; c++)
            g[2 * r][2 * c] = '+';

    if (path != NULL) {
        for (i = 0; i < path->len; i++) {
            x = path->p[i].x;
            y = path->p[i].y;
            g[2 * y + 1][2 * x + 1] = '*';
        }
    }

    g[2 * m->start.y + 1][2 * m->start.x + 1] = 'S';
    g[2 * m->finish.y + 1][2 * m->finish.x + 1] = 'E';
}

void maze_print(const Maze *m, const Path *path)
{
    char g[MAX_H * 2 + 1][MAX_W * 2 + 1];
    char line[MAX_W * 2 + 2];
    int r, c, rows, cols;

    maze_render(m, path, g);
    rows = 2 * m->h + 1;
    cols = 2 * m->w + 1;
    for (r = 0; r < rows; r++) {
        for (c = 0; c < cols; c++)
            line[c] = g[r][c];
        line[cols] = '\0';
        printf("%s\n", line);
    }
}

/* ---------------- file input / output ---------------- */

int maze_save(const Maze *m, const char *file)
{
    char g[MAX_H * 2 + 1][MAX_W * 2 + 1];
    FILE *f;
    int r, c, rows, cols, ok;

    f = fopen(file, "w");
    if (f == NULL)
        return 0;

    maze_render(m, NULL, g);
    rows = 2 * m->h + 1;
    cols = 2 * m->w + 1;
    for (r = 0; r < rows; r++) {
        for (c = 0; c < cols; c++)
            fputc(g[r][c], f);
        fputc('\n', f);
    }
    ok = !ferror(f);
    return fclose(f) == 0 && ok;
}

/* Read one complete line without silently truncating it. */
static int read_line(FILE *stream, char *line, int capacity)
{
    int c, len, valid;

    len = 0;
    valid = 1;
    while ((c = fgetc(stream)) != '\n' && c != EOF) {
        if (c == '\0' || len == capacity - 1)
            valid = 0;
        else
            line[len++] = (char)c;
    }
    if (c == EOF && len == 0 && valid)
        return ferror(stream) ? -1 : 0;
    if (len > 0 && line[len - 1] == '\r')
        len--;
    line[len] = '\0';
    return valid && !ferror(stream) ? 1 : -1;
}

int maze_load(Maze *m, const char *file)
{
    char grid[MAX_H * 2 + 1][MAX_W * 2 + 3];
    char line[MAX_W * 2 + 3];
    FILE *f;
    int rows, cols, len, status, r, c, x, y, w, h;
    int starts, finishes, border;
    char ch, wall;

    f = fopen(file, "rb");
    if (f == NULL)
        return 0;

    rows = 0;
    cols = 0;
    while ((status = read_line(f, line, sizeof(line))) == 1) {
        len = (int)strlen(line);
        if (rows == 0)
            cols = len;
        if (len != cols || len > MAX_W * 2 + 1 || rows == MAX_H * 2 + 1)
            break;
        memcpy(grid[rows++], line, len);
    }
    fclose(f);

    if (status != 0 || rows < 3 || cols < 3 || rows % 2 == 0 || cols % 2 == 0)
        return 0;

    starts = 0;
    finishes = 0;
    for (r = 0; r < rows; r++) {
        for (c = 0; c < cols; c++) {
            ch = grid[r][c];
            if (r % 2 == 0 && c % 2 == 0) {
                if (ch != '+')
                    return 0;
            } else if (r % 2 != 0 && c % 2 != 0) {
                if (ch == 'S')
                    starts++;
                else if (ch == 'E')
                    finishes++;
                else if (ch != '.' && ch != ':' && ch != '~')
                    return 0;
            } else {
                wall = r % 2 == 0 ? '-' : '|';
                border = r == 0 || c == 0 || r == rows - 1 || c == cols - 1;
                if (ch != wall && (border || ch != ' '))
                    return 0;
            }
        }
    }
    if (starts != 1 || finishes != 1)
        return 0;

    w = (cols - 1) / 2;
    h = (rows - 1) / 2;
    maze_init(m, w, h);

    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++) {
            m->wall[y][x] = 0;
            if (grid[2 * y][2 * x + 1] == '-')
                m->wall[y][x] |= W_TOP;
            if (grid[2 * y + 2][2 * x + 1] == '-')
                m->wall[y][x] |= W_BOTTOM;
            if (grid[2 * y + 1][2 * x] == '|')
                m->wall[y][x] |= W_LEFT;
            if (grid[2 * y + 1][2 * x + 2] == '|')
                m->wall[y][x] |= W_RIGHT;

            ch = grid[2 * y + 1][2 * x + 1];
            if (ch == '~')
                m->cost[y][x] = 3;
            else if (ch == ':')
                m->cost[y][x] = 2;
            else
                m->cost[y][x] = 1;

            if (ch == 'S') {
                m->start.x = x;
                m->start.y = y;
            }
            if (ch == 'E') {
                m->finish.x = x;
                m->finish.y = y;
            }
        }
    }
    return 1;
}

/* ---------------- heap ---------------- */

static void heap_init(Heap *h, int cap)
{
    h->a = (HeapItem *)malloc(cap * sizeof(HeapItem));
    if (h->a == NULL) {
        printf("Memory error\n");
        exit(1);
    }
    h->n = 0;
    h->cap = cap;
}

static void heap_free(Heap *h)
{
    free(h->a);
    h->a = NULL;
    h->n = 0;
    h->cap = 0;
}

static void heap_push(Heap *h, int key, int idx)
{
    int i, p;
    HeapItem tmp;

    if (h->n >= h->cap)
        return;
    i = h->n++;
    h->a[i].key = key;
    h->a[i].idx = idx;
    while (i > 0) {
        p = (i - 1) / 2;
        if (h->a[p].key <= h->a[i].key)
            break;
        tmp = h->a[p];
        h->a[p] = h->a[i];
        h->a[i] = tmp;
        i = p;
    }
}

static HeapItem heap_pop(Heap *h)
{
    HeapItem top, tmp;
    int i, l, r, m;

    top = h->a[0];
    h->n--;
    h->a[0] = h->a[h->n];
    i = 0;
    for (;;) {
        l = 2 * i + 1;
        r = 2 * i + 2;
        m = i;
        if (l < h->n && h->a[l].key < h->a[m].key)
            m = l;
        if (r < h->n && h->a[r].key < h->a[m].key)
            m = r;
        if (m == i)
            break;
        tmp = h->a[m];
        h->a[m] = h->a[i];
        h->a[i] = tmp;
        i = m;
    }
    return top;
}

/* ---------------- path helpers ---------------- */

static int path_cost(const Maze *m, const Path *path)
{
    int i, sum;

    sum = 0;
    for (i = 0; i < path->len; i++)
        sum += m->cost[path->p[i].y][path->p[i].x];
    return sum;
}

static void build_path(const Maze *m, const int *prev, int target, Path *path)
{
    int idx, i;
    Point tmp;

    path->len = 0;
    idx = target;
    while (idx != -1) {
        path->p[path->len].x = idx % m->w;
        path->p[path->len].y = idx / m->w;
        path->len++;
        idx = prev[idx];
    }
    for (i = 0; i < path->len / 2; i++) {
        tmp = path->p[i];
        path->p[i] = path->p[path->len - 1 - i];
        path->p[path->len - 1 - i] = tmp;
    }
}

/* ---------------- depth-first search ---------------- */

static int dfs_visit(const Maze *m, int x, int y, unsigned char *vis,
                     Path *path, Result *res)
{
    int d, nx, ny;

    vis[y * m->w + x] = 1;
    res->visited++;
    path->p[path->len].x = x;
    path->p[path->len].y = y;
    path->len++;

    if (x == m->finish.x && y == m->finish.y)
        return 1;

    for (d = 0; d < 4; d++) {
        if (!maze_open(m, x, y, d))
            continue;
        nx = x + dx[d];
        ny = y + dy[d];
        if (vis[ny * m->w + nx])
            continue;
        if (dfs_visit(m, nx, ny, vis, path, res))
            return 1;
    }

    path->len--;   /* backtrack */
    return 0;
}

int solve_dfs(const Maze *m, Path *path, Result *res)
{
    unsigned char *vis;
    clock_t t0;
    int found;

    vis = (unsigned char *)calloc(m->w * m->h, sizeof(unsigned char));
    if (vis == NULL) {
        printf("Memory error\n");
        exit(1);
    }

    path->len = 0;
    res->visited = 0;
    t0 = clock();
    found = dfs_visit(m, m->start.x, m->start.y, vis, path, res);
    res->time_ms = (double)(clock() - t0) * 1000.0 / CLOCKS_PER_SEC;

    free(vis);
    if (!found) {
        path->len = 0;
        res->path_len = 0;
        res->path_cost = 0;
        return 0;
    }
    res->path_len = path->len;
    res->path_cost = path_cost(m, path);
    return 1;
}

/* ---------------- breadth-first search ---------------- */

int solve_bfs(const Maze *m, Path *path, Result *res)
{
    int n, s, t, head, tail, cur, d, nx, ny, ni;
    int *prev, *queue;
    unsigned char *vis;
    clock_t t0;

    n = m->w * m->h;
    prev = (int *)malloc(n * sizeof(int));
    queue = (int *)malloc(n * sizeof(int));
    vis = (unsigned char *)calloc(n, sizeof(unsigned char));
    if (prev == NULL || queue == NULL || vis == NULL) {
        printf("Memory error\n");
        exit(1);
    }

    s = m->start.y * m->w + m->start.x;
    t = m->finish.y * m->w + m->finish.x;
    prev[s] = -1;
    vis[s] = 1;
    head = 0;
    tail = 0;
    queue[tail++] = s;
    res->visited = 0;

    t0 = clock();
    while (head < tail) {
        cur = queue[head++];
        res->visited++;
        if (cur == t)
            break;
        for (d = 0; d < 4; d++) {
            if (!maze_open(m, cur % m->w, cur / m->w, d))
                continue;
            nx = cur % m->w + dx[d];
            ny = cur / m->w + dy[d];
            ni = ny * m->w + nx;
            if (vis[ni])
                continue;
            vis[ni] = 1;
            prev[ni] = cur;
            queue[tail++] = ni;
        }
    }
    res->time_ms = (double)(clock() - t0) * 1000.0 / CLOCKS_PER_SEC;

    if (!vis[t]) {
        free(prev);
        free(queue);
        free(vis);
        path->len = 0;
        res->path_len = 0;
        res->path_cost = 0;
        return 0;
    }

    build_path(m, prev, t, path);
    res->path_len = path->len;
    res->path_cost = path_cost(m, path);

    free(prev);
    free(queue);
    free(vis);
    return 1;
}

/* ---------------- Dijkstra ---------------- */

int solve_dijkstra(const Maze *m, Path *path, Result *res)
{
    int n, s, t, i, d, nx, ny, ni, cur, nd;
    int *dist, *prev;
    unsigned char *done;
    Heap heap;
    HeapItem it;
    clock_t t0;

    n = m->w * m->h;
    dist = (int *)malloc(n * sizeof(int));
    prev = (int *)malloc(n * sizeof(int));
    done = (unsigned char *)calloc(n, sizeof(unsigned char));
    if (dist == NULL || prev == NULL || done == NULL) {
        printf("Memory error\n");
        exit(1);
    }

    for (i = 0; i < n; i++) {
        dist[i] = INF;
        prev[i] = -1;
    }

    s = m->start.y * m->w + m->start.x;
    t = m->finish.y * m->w + m->finish.x;
    dist[s] = m->cost[m->start.y][m->start.x];

    heap_init(&heap, 4 * n + 16);
    heap_push(&heap, dist[s], s);
    res->visited = 0;

    t0 = clock();
    while (heap.n > 0) {
        it = heap_pop(&heap);
        cur = it.idx;
        if (done[cur])
            continue;
        done[cur] = 1;
        res->visited++;
        if (cur == t)
            break;
        for (d = 0; d < 4; d++) {
            if (!maze_open(m, cur % m->w, cur / m->w, d))
                continue;
            nx = cur % m->w + dx[d];
            ny = cur / m->w + dy[d];
            ni = ny * m->w + nx;
            nd = dist[cur] + m->cost[ny][nx];
            if (nd < dist[ni]) {
                dist[ni] = nd;
                prev[ni] = cur;
                heap_push(&heap, nd, ni);
            }
        }
    }
    res->time_ms = (double)(clock() - t0) * 1000.0 / CLOCKS_PER_SEC;
    heap_free(&heap);

    if (dist[t] == INF) {
        free(dist);
        free(prev);
        free(done);
        path->len = 0;
        res->path_len = 0;
        res->path_cost = 0;
        return 0;
    }

    build_path(m, prev, t, path);
    res->path_len = path->len;
    res->path_cost = path_cost(m, path);

    free(dist);
    free(prev);
    free(done);
    return 1;
}

/* ---------------- A* ---------------- */

static int heuristic(const Maze *m, int x, int y)
{
    int hx, hy;

    hx = x - m->finish.x;
    hy = y - m->finish.y;
    if (hx < 0)
        hx = -hx;
    if (hy < 0)
        hy = -hy;
    return hx + hy;   /* Manhattan distance, minimum cell cost is 1 */
}

int solve_astar(const Maze *m, Path *path, Result *res)
{
    int n, s, t, i, d, nx, ny, ni, cur, nd;
    int *dist, *prev;
    unsigned char *done;
    Heap heap;
    HeapItem it;
    clock_t t0;

    n = m->w * m->h;
    dist = (int *)malloc(n * sizeof(int));
    prev = (int *)malloc(n * sizeof(int));
    done = (unsigned char *)calloc(n, sizeof(unsigned char));
    if (dist == NULL || prev == NULL || done == NULL) {
        printf("Memory error\n");
        exit(1);
    }

    for (i = 0; i < n; i++) {
        dist[i] = INF;
        prev[i] = -1;
    }

    s = m->start.y * m->w + m->start.x;
    t = m->finish.y * m->w + m->finish.x;
    dist[s] = m->cost[m->start.y][m->start.x];

    heap_init(&heap, 4 * n + 16);
    heap_push(&heap, dist[s] + heuristic(m, m->start.x, m->start.y), s);
    res->visited = 0;

    t0 = clock();
    while (heap.n > 0) {
        it = heap_pop(&heap);
        cur = it.idx;
        if (done[cur])
            continue;
        done[cur] = 1;
        res->visited++;
        if (cur == t)
            break;
        for (d = 0; d < 4; d++) {
            if (!maze_open(m, cur % m->w, cur / m->w, d))
                continue;
            nx = cur % m->w + dx[d];
            ny = cur / m->w + dy[d];
            ni = ny * m->w + nx;
            nd = dist[cur] + m->cost[ny][nx];
            if (nd < dist[ni]) {
                dist[ni] = nd;
                prev[ni] = cur;
                heap_push(&heap, nd + heuristic(m, nx, ny), ni);
            }
        }
    }
    res->time_ms = (double)(clock() - t0) * 1000.0 / CLOCKS_PER_SEC;
    heap_free(&heap);

    if (dist[t] == INF) {
        free(dist);
        free(prev);
        free(done);
        path->len = 0;
        res->path_len = 0;
        res->path_cost = 0;
        return 0;
    }

    build_path(m, prev, t, path);
    res->path_len = path->len;
    res->path_cost = path_cost(m, path);

    free(dist);
    free(prev);
    free(done);
    return 1;
}

/* ---------------- validation ---------------- */

/* check that the path is continuous and does not cross walls */
int path_valid(const Maze *m, const Path *path)
{
    int i, d, ok;

    if (path->len == 0)
        return 0;
    if (path->p[0].x != m->start.x || path->p[0].y != m->start.y)
        return 0;
    if (path->p[path->len - 1].x != m->finish.x ||
        path->p[path->len - 1].y != m->finish.y)
        return 0;

    for (i = 0; i + 1 < path->len; i++) {
        ok = 0;
        for (d = 0; d < 4; d++) {
            if (path->p[i].x + dx[d] == path->p[i + 1].x &&
                path->p[i].y + dy[d] == path->p[i + 1].y &&
                maze_open(m, path->p[i].x, path->p[i].y, d))
                ok = 1;
        }
        if (!ok)
            return 0;
    }
    return 1;
}

/* ---------------- console helpers ---------------- */

static int read_int(const char *prompt, int *value)
{
    char line[80], *end;
    long number;
    int status;

    printf("%s", prompt);
    status = read_line(stdin, line, sizeof(line));
    if (status == 0)
        return 0;
    errno = 0;
    number = strtol(line, &end, 10);
    if (status < 0 || end == line || errno == ERANGE ||
        number < INT_MIN || number > INT_MAX) {
        printf("bad number\n");
        return 0;
    }
    while (isspace((unsigned char)*end))
        end++;
    if (*end != '\0') {
        printf("bad number\n");
        return 0;
    }
    *value = (int)number;
    return 1;
}

static int read_string(const char *prompt, char *buf, int size)
{
    int status;

    printf("%s", prompt);
    status = read_line(stdin, buf, size);
    if (status < 0 || (status == 1 && buf[0] == '\0'))
        printf("bad file name\n");
    return status == 1 && buf[0] != '\0';
}

static void print_result(const char *name, const Result *res, int found)
{
    printf("\n--- %s ---\n", name);
    if (!found) {
        printf("path not found\n");
        return;
    }
    printf("visited cells : %d\n", res->visited);
    printf("path length   : %d\n", res->path_len);
    printf("path cost     : %d\n", res->path_cost);
    printf("time          : %.3f ms\n", res->time_ms);
}

static void print_menu(void)
{
    printf("\n================ MENU ================\n");
    printf(" 1 - generate random maze\n");
    printf(" 2 - load maze from file\n");
    printf(" 3 - save maze to file\n");
    printf(" 4 - print maze\n");
    printf(" 5 - solve maze (choose algorithm)\n");
    printf(" 6 - compare all algorithms\n");
    printf(" 7 - save results to file\n");
    printf(" 0 - exit\n");
    printf("======================================\n");
}

static void print_alg_menu(void)
{
    printf("\n--- choose algorithm ---\n");
    printf(" 1 - DFS (depth-first search)\n");
    printf(" 2 - BFS (breadth-first search)\n");
    printf(" 3 - Dijkstra\n");
    printf(" 4 - A*\n");
    printf(" 0 - back\n");
}

/* ---------------- main ---------------- */

int main(void)
{
    Maze maze;
    Path path;
    Result res;
    int choice, alg, w, h, swamp, braid, found;
    char file[256];

    srand((unsigned)time(NULL));

    maze_generate(&maze, 10, 10, 0, 0);
    path.len = 0;

    printf("Maze path search - course project\n");

    while (!feof(stdin) && !ferror(stdin)) {
        print_menu();
        if (!read_int("> ", &choice))
            continue;

        if (choice == 0)
            break;

        if (choice == 1) {
            if (!read_int("width  (3..60): ", &w))
                continue;
            if (!read_int("height (3..60): ", &h))
                continue;
            if (!read_int("swamp percent (0..50): ", &swamp))
                continue;
            if (!read_int("braid percent (0..100): ", &braid))
                continue;
            if (w < 3 || w > MAX_W || h < 3 || h > MAX_H) {
                printf("bad size\n");
                continue;
            }
            if (swamp < 0 || swamp > 50 || braid < 0 || braid > 100) {
                printf("bad percent\n");
                continue;
            }
            maze_generate(&maze, w, h, swamp, braid);
            path.len = 0;
            printf("maze %dx%d generated\n", w, h);
            maze_print(&maze, NULL);
        } else if (choice == 2) {
            if (!read_string("file name: ", file, sizeof(file)))
                continue;
            if (maze_load(&maze, file)) {
                path.len = 0;
                printf("maze %dx%d loaded\n", maze.w, maze.h);
                maze_print(&maze, NULL);
            } else {
                printf("cannot load %s\n", file);
            }
        } else if (choice == 3) {
            if (!read_string("file name: ", file, sizeof(file)))
                continue;
            if (maze_save(&maze, file))
                printf("saved to %s\n", file);
            else
                printf("cannot save %s\n", file);
        } else if (choice == 4) {
            maze_print(&maze, path.len > 0 ? &path : NULL);
        } else if (choice == 5) {
            print_alg_menu();
            if (!read_int("> ", &alg))
                continue;
            if (alg == 0)
                continue;
            if (alg == 1)
                found = solve_dfs(&maze, &path, &res);
            else if (alg == 2)
                found = solve_bfs(&maze, &path, &res);
            else if (alg == 3)
                found = solve_dijkstra(&maze, &path, &res);
            else if (alg == 4)
                found = solve_astar(&maze, &path, &res);
            else {
                printf("bad choice\n");
                continue;
            }
            print_result(alg == 1 ? "DFS" : alg == 2 ? "BFS" :
                         alg == 3 ? "Dijkstra" : "A*", &res, found);
            if (found) {
                printf("path is valid: %s\n",
                       path_valid(&maze, &path) ? "yes" : "no");
                maze_print(&maze, &path);
            }
        } else if (choice == 6) {
            printf("\n%-10s %8s %8s %8s %10s\n",
                   "algorithm", "visited", "length", "cost", "time, ms");
            found = solve_dfs(&maze, &path, &res);
            printf("%-10s %8d %8d %8d %10.3f\n", "DFS",
                   res.visited, res.path_len, res.path_cost, res.time_ms);
            found = solve_bfs(&maze, &path, &res);
            printf("%-10s %8d %8d %8d %10.3f\n", "BFS",
                   res.visited, res.path_len, res.path_cost, res.time_ms);
            found = solve_dijkstra(&maze, &path, &res);
            printf("%-10s %8d %8d %8d %10.3f\n", "Dijkstra",
                   res.visited, res.path_len, res.path_cost, res.time_ms);
            found = solve_astar(&maze, &path, &res);
            printf("%-10s %8d %8d %8d %10.3f\n", "A*",
                   res.visited, res.path_len, res.path_cost, res.time_ms);
            (void)found;
        } else if (choice == 7) {
            if (!read_string("file name: ", file, sizeof(file)))
                continue;
            {
                FILE *f = fopen(file, "w");
                int ok;
                if (f == NULL) {
                    printf("cannot save %s\n", file);
                    continue;
                }
                fprintf(f, "maze %dx%d, start (%d,%d), finish (%d,%d)\n",
                        maze.w, maze.h, maze.start.x, maze.start.y,
                        maze.finish.x, maze.finish.y);
                fprintf(f, "%-10s %8s %8s %8s %10s\n",
                        "algorithm", "visited", "length", "cost", "time, ms");
                solve_dfs(&maze, &path, &res);
                fprintf(f, "%-10s %8d %8d %8d %10.3f\n", "DFS",
                        res.visited, res.path_len, res.path_cost, res.time_ms);
                solve_bfs(&maze, &path, &res);
                fprintf(f, "%-10s %8d %8d %8d %10.3f\n", "BFS",
                        res.visited, res.path_len, res.path_cost, res.time_ms);
                solve_dijkstra(&maze, &path, &res);
                fprintf(f, "%-10s %8d %8d %8d %10.3f\n", "Dijkstra",
                        res.visited, res.path_len, res.path_cost, res.time_ms);
                solve_astar(&maze, &path, &res);
                fprintf(f, "%-10s %8d %8d %8d %10.3f\n", "A*",
                        res.visited, res.path_len, res.path_cost, res.time_ms);
                ok = !ferror(f);
                if (fclose(f) == 0 && ok)
                    printf("results saved to %s\n", file);
                else
                    printf("cannot save %s\n", file);
            }
        } else {
            printf("bad choice\n");
        }
    }

    printf("bye\n");
    return 0;
}
