#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <locale.h>

// Узел для списка смежности
typedef struct Node {
    int vertex;
    struct Node* next;
} Node;

// --- Работа с матрицей смежности ---

int** createMatrix(int n) {
    int** G = (int**)malloc(n * sizeof(int*));
    for (int i = 0; i < n; i++) {
        G[i] = (int*)calloc(n, sizeof(int));
    }
    return G;
}

void fillRandomGraph(int** G, int n, int edgeChance) {
    for (int i = 0; i < n; i++) {
        G[i][i] = 0;
        for (int j = i + 1; j < n; j++) {
            int hasEdge = (rand() % 100 < edgeChance) ? 1 : 0;
            G[i][j] = hasEdge;
            G[j][i] = hasEdge; // граф неориентированный, матрица симметрична
        }
    }
}

void printMatrix(int** G, int n) {
    printf("\nМатрица смежности:\n");
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            printf("%d ", G[i][j]);
        }
        printf("\n");
    }
}

void freeMatrix(int** G, int n) {
    for (int i = 0; i < n; i++) {
        free(G[i]);
    }
    free(G);
}

// --- Работа со списками смежности ---

Node** buildAdjList(int** G, int n) {
    Node** list = (Node**)calloc(n, sizeof(Node*));
    for (int i = 0; i < n; i++) {
        // Идём с конца, чтобы при вставке в начало список был отсортирован по возрастанию
        for (int j = n - 1; j >= 0; j--) {
            if (G[i][j] == 1) {
                Node* newNode = (Node*)malloc(sizeof(Node));
                newNode->vertex = j;
                newNode->next = list[i];
                list[i] = newNode;
            }
        }
    }
    return list;
}

void printAdjList(Node** list, int n) {
    printf("\nСписки смежности:\n");
    for (int i = 0; i < n; i++) {
        printf("%d: ", i);
        Node* curr = list[i];
        while (curr != NULL) {
            printf("%d ", curr->vertex);
            curr = curr->next;
        }
        printf("\n");
    }
}

void freeAdjList(Node** list, int n) {
    for (int i = 0; i < n; i++) {
        Node* curr = list[i];
        while (curr != NULL) {
            Node* temp = curr;
            curr = curr->next;
            free(temp);
        }
    }
    free(list);
}

void printDistances(int* dist, int n, int start) {
    printf("Расстояния от вершины %d:\n", start);
    for (int i = 0; i < n; i++) {
        if (dist[i] == -1) {
            printf("  до %d: недостижима (-1)\n", i);
        }
        else {
            printf("  до %d: %d\n", i, dist[i]);
        }
    }
}

// --- Задание 1: Поиск расстояний через BFS (матрица смежности) ---

void BFSD_matrix(int** G, int n, int start, int* dist, int verbose) {
    for (int i = 0; i < n; i++) {
        dist[i] = -1;
    }

    int* queue = (int*)malloc(n * sizeof(int));
    int head = 0, tail = 0;

    queue[tail++] = start;
    dist[start] = 0;

    if (verbose) {
        printf("Порядок обхода: ");
    }

    while (head < tail) {
        int v = queue[head++];
        if (verbose) {
            printf("%d ", v);
        }

        for (int i = 0; i < n; i++) {
            if (G[v][i] == 1 && dist[i] == -1) {
                queue[tail++] = i;
                dist[i] = dist[v] + 1;
            }
        }
    }

    if (verbose) {
        printf("\n");
    }
    free(queue);
}

// --- Задание 1.3*: Поиск расстояний через BFS (списки смежности) ---

void BFSD_list(Node** list, int n, int start, int* dist, int verbose) {
    for (int i = 0; i < n; i++) {
        dist[i] = -1;
    }

    int* queue = (int*)malloc(n * sizeof(int));
    int head = 0, tail = 0;

    queue[tail++] = start;
    dist[start] = 0;

    if (verbose) {
        printf("Порядок обхода: ");
    }

    while (head < tail) {
        int v = queue[head++];
        if (verbose) {
            printf("%d ", v);
        }

        Node* curr = list[v];
        while (curr != NULL) {
            int to = curr->vertex;
            if (dist[to] == -1) {
                queue[tail++] = to;
                dist[to] = dist[v] + 1;
            }
            curr = curr->next;
        }
    }

    if (verbose) {
        printf("\n");
    }
    free(queue);
}

// --- Задание 2.1*: Поиск расстояний через DFS (матрица смежности) ---

void DFSD_matrix_rec(int** G, int n, int v, int* dist) {
    for (int i = 0; i < n; i++) {
        if (G[v][i] == 1 && (dist[i] == -1 || dist[i] > dist[v] + 1)) {
            dist[i] = dist[v] + 1;
            DFSD_matrix_rec(G, n, i, dist);
        }
    }
}

void DFSD_matrix(int** G, int n, int start, int* dist) {
    for (int i = 0; i < n; i++) {
        dist[i] = -1;
    }
    dist[start] = 0;
    DFSD_matrix_rec(G, n, start, dist);
}

// --- Задание 2.2*: Поиск расстояний через DFS (списки смежности) ---

void DFSD_list_rec(Node** list, int v, int* dist) {
    Node* curr = list[v];
    while (curr != NULL) {
        int to = curr->vertex;
        if (dist[to] == -1 || dist[to] > dist[v] + 1) {
            dist[to] = dist[v] + 1;
            DFSD_list_rec(list, to, dist);
        }
        curr = curr->next;
    }
}

void DFSD_list(Node** list, int n, int start, int* dist) {
    for (int i = 0; i < n; i++) {
        dist[i] = -1;
    }
    dist[start] = 0;
    DFSD_list_rec(list, start, dist);
}

// --- Задание 2.3*: Оценка времени работы для графов разных порядков ---

void compareTime() {
    printf("\n=== Задание 2.3*: Сравнение времени работы (BFS vs DFS) ===\n");
    printf("Вероятность ребра: 35%%\n");
    printf("%-8s | %-12s | %-12s | %-12s | %-12s\n",
        "Вершин", "BFS (матр.)", "BFS (спис.)", "DFS (матр.)", "DFS (спис.)");
    printf("--------------------------------------------------------------------\n");

    int sizesSmall[] = { 8, 12, 16, 20 };
    int countSmall = sizeof(sizesSmall) / sizeof(sizesSmall[0]);

    for (int s = 0; s < countSmall; s++) {
        int n = sizesSmall[s];
        int** G = createMatrix(n);
        fillRandomGraph(G, n, 35);
        Node** list = buildAdjList(G, n);
        int* dist = (int*)malloc(n * sizeof(int));

        clock_t t1, t2;

        t1 = clock();
        BFSD_matrix(G, n, 0, dist, 0);
        t2 = clock();
        double timeBfsMat = (double)(t2 - t1) / CLOCKS_PER_SEC;

        t1 = clock();
        BFSD_list(list, n, 0, dist, 0);
        t2 = clock();
        double timeBfsList = (double)(t2 - t1) / CLOCKS_PER_SEC;

        t1 = clock();
        DFSD_matrix(G, n, 0, dist);
        t2 = clock();
        double timeDfsMat = (double)(t2 - t1) / CLOCKS_PER_SEC;

        t1 = clock();
        DFSD_list(list, n, 0, dist);
        t2 = clock();
        double timeDfsList = (double)(t2 - t1) / CLOCKS_PER_SEC;

        printf("%-8d | %-12.6f | %-12.6f | %-12.6f | %-12.6f\n",
            n, timeBfsMat, timeBfsList, timeDfsMat, timeDfsList);

        free(dist);
        freeAdjList(list, n);
        freeMatrix(G, n);
    }

    // Дополнительно проверим BFS на больших графах (DFS на них будет работать слишком долго)
    printf("\nСравнение BFS на больших графах (вероятность ребра 35%%):\n");
    printf("%-8s | %-12s | %-12s\n", "Вершин", "BFS (матр.)", "BFS (спис.)");
    printf("----------------------------------------\n");

    int sizesLarge[] = { 200, 500, 1000, 2000 };
    int countLarge = sizeof(sizesLarge) / sizeof(sizesLarge[0]);

    for (int s = 0; s < countLarge; s++) {
        int n = sizesLarge[s];
        int** G = createMatrix(n);
        fillRandomGraph(G, n, 35);
        Node** list = buildAdjList(G, n);
        int* dist = (int*)malloc(n * sizeof(int));

        clock_t t1, t2;

        t1 = clock();
        BFSD_matrix(G, n, 0, dist, 0);
        t2 = clock();
        double timeBfsMat = (double)(t2 - t1) / CLOCKS_PER_SEC;

        t1 = clock();
        BFSD_list(list, n, 0, dist, 0);
        t2 = clock();
        double timeBfsList = (double)(t2 - t1) / CLOCKS_PER_SEC;

        printf("%-8d | %-12.6f | %-12.6f\n", n, timeBfsMat, timeBfsList);

        free(dist);
        freeAdjList(list, n);
        freeMatrix(G, n);
    }
}

int main() {
    setlocale(LC_ALL, "Russian");
    srand((unsigned int)time(NULL));

    int n, start;
    printf("Введите количество вершин графа: ");
    if (scanf("%d", &n) != 1 || n <= 0) {
        printf("Ошибка: количество вершин должно быть больше 0.\n");
        return 1;
    }

    printf("Введите исходную вершину (от 0 до %d): ", n - 1);
    if (scanf("%d", &start) != 1 || start < 0 || start >= n) {
        printf("Ошибка: неверный номер вершины.\n");
        return 1;
    }

    int** G = createMatrix(n);
    fillRandomGraph(G, n, 40); // вероятность появления ребра 40%
    printMatrix(G, n);

    Node** adjList = buildAdjList(G, n);
    printAdjList(adjList, n);

    int* dist = (int*)malloc(n * sizeof(int));

    printf("\n--- Задание 1: BFS (матрица смежности) ---\n");
    BFSD_matrix(G, n, start, dist, 1);
    printDistances(dist, n, start);

    printf("\n--- Задание 1.3*: BFS (списки смежности) ---\n");
    BFSD_list(adjList, n, start, dist, 1);
    printDistances(dist, n, start);

    printf("\n--- Задание 2.1*: DFS (матрица смежности) ---\n");
    DFSD_matrix(G, n, start, dist);
    printDistances(dist, n, start);

    printf("\n--- Задание 2.2*: DFS (списки смежности) ---\n");
    DFSD_list(adjList, n, start, dist);
    printDistances(dist, n, start);

    // Сравнение времени работы
    compareTime();

    free(dist);
    freeAdjList(adjList, n);
    freeMatrix(G, n);

    return 0;
}