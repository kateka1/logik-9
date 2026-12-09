#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <locale.h>

// Узел односвязного списка для хранения соседей вершины
typedef struct Node {
    int vertex;
    struct Node* next;
} Node;

// --- Работа с матрицей смежности ---

// Выделение памяти под матрицу n x n (заполняется нулями)
int** createMatrix(int n) {
    int** G = (int**)malloc(n * sizeof(int*));
    for (int i = 0; i < n; i++) {
        G[i] = (int*)calloc(n, sizeof(int));
    }
    return G;
}

// Задание 1.1: генерация случайного неориентированного графа (без петель).
// edgeChance — вероятность появления ребра в процентах (например, 40 = 40%).
void fillRandomGraph(int** G, int n, int edgeChance) {
    for (int i = 0; i < n; i++) {
        G[i][i] = 0; // на диагонали всегда 0, чтобы не было петель (ребра из вершины в саму себя)
        // Идём только выше главной диагонали (j = i + 1), чтобы не перезаписывать пары по два раза
        for (int j = i + 1; j < n; j++) {
            // rand() % 100 даёт случайное число от 0 до 99; если оно меньше edgeChance — ставим ребро (1)
            int hasEdge = (rand() % 100 < edgeChance) ? 1 : 0;
            G[i][j] = hasEdge;
            G[j][i] = hasEdge; // зеркалим матрицу, потому что граф неориентированный (ребро работает в обе стороны)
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

// Построение списков смежности из матрицы (нужно для заданий 1.3* и 2.2*).
// Для каждой вершины i создаётся свой список, в котором лежат только номера её реальных соседей.
Node** buildAdjList(int** G, int n) {
    // calloc сразу заполняет массив указателей значениями NULL (списки пока пустые)
    Node** list = (Node**)calloc(n, sizeof(Node*));
    for (int i = 0; i < n; i++) {
        // Проходим строку с конца к началу: так как каждый новый элемент вставляется в начало списка,
        // в итоге соседи будут лежать по возрастанию (например: 1 -> 2 -> 5)
        for (int j = n - 1; j >= 0; j--) {
            if (G[i][j] == 1) {
                Node* newNode = (Node*)malloc(sizeof(Node));
                newNode->vertex = j;      // запоминаем номер соседа
                newNode->next = list[i];  // новый узел ссылается на бывшее начало списка
                list[i] = newNode;        // теперь новый узел стал началом списка для вершины i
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

// Вывод найденных расстояний с учётом компонент связности и изолированных вершин.
// origin[i] хранит номер стартовой вершины той компоненты, из которой мы попали в вершину i.
void printDistances(int* dist, int* origin, int n, int start) {
    printf("Расстояния от вершины %d (для остальных компонент — от их стартовых вершин):\n", start);
    for (int i = 0; i < n; i++) {
        if (origin[i] == start) {
            printf("  до %d: %d\n", i, dist[i]);
        }
        else {
            // Считаем, сколько вершин попало в эту компоненту: если 1 — вершина изолированная
            int compSize = 0;
            for (int j = 0; j < n; j++) {
                if (origin[j] == origin[i]) {
                    compSize++;
                }
            }

            if (compSize == 1) {
                printf("  до %d: %d (изолированная вершина)\n", i, dist[i]);
            }
            else {
                printf("  до %d: %d (отдельная компонента, старт %d)\n", i, dist[i], origin[i]);
            }
        }
    }
}

// --- Задание 1: Поиск расстояний через обход в ширину (BFS) по матрице смежности ---
// Вспомогательная функция: обходит одну компоненту связности, начиная с вершины s.
// Идея BFS: обходим граф как бы "кругами" (по уровням удалённости от s).
// Сначала сама вершина s (расстояние 0), потом все её соседи (1), потом их соседи (2) и т.д.
// Из-за этого, когда мы впервые доходим до какой-то вершины, путь до неё сразу самый короткий.
void BFSD_matrix_comp(int** G, int n, int s, int* dist, int* origin, int* queue, int verbose) {
    // head — индекс элемента, который сейчас забираем; tail — индекс, куда дописываем новых.
    int head = 0, tail = 0;

    // Кладём стартовую вершину компоненты в очередь и ставим расстояние до неё равным 0
    queue[tail++] = s;
    dist[s] = 0;
    if (origin != NULL) {
        origin[s] = s;
    }

    // Пока очередь не пуста (head не догнал tail)
    while (head < tail) {
        int v = queue[head++]; // берём первую вершину из очереди и сдвигаем head
        if (verbose) {
            printf("%d ", v);
        }

        // Просматриваем всю v-ю строку матрицы смежности в поисках соседей
        for (int i = 0; i < n; i++) {
            // Если между v и i есть ребро (1) и в i мы ещё не были (-1)
            if (G[v][i] == 1 && dist[i] == -1) {
                queue[tail++] = i;      // ставим соседа в конец очереди
                dist[i] = dist[v] + 1;  // расстояние до соседа на 1 ребро больше, чем до текущей v
                if (origin != NULL) {
                    origin[i] = s;
                }
            }
        }
    }
}

// Полный обход графа в ширину по матрице (проходит ВСЕ вершины, даже изолированные).
// verbose = 1 — печатаем порядок обхода, 0 — ничего не печатаем (чтобы printf не мешал замеру времени).
void BFSD_matrix(int** G, int n, int start, int* dist, int* origin, int verbose) {
    // Сначала помечаем все вершины как непосещённые.
    // Используем именно -1, а не 0, потому что 0 — это реальное расстояние (от старта до самой себя).
    for (int i = 0; i < n; i++) {
        dist[i] = -1;
    }

    // Очередь сделана на обычном массиве размера n (каждая вершина попадёт туда максимум 1 раз).
    int* queue = (int*)malloc(n * sizeof(int));

    if (verbose) {
        printf("Порядок обхода: ");
    }

    // 1) Сначала обходим всё, что достижимо из выбранной стартовой вершины start
    BFSD_matrix_comp(G, n, start, dist, origin, queue, verbose);

    // 2) Затем проверяем остальные вершины: если кто-то остался непосещённым (-1) —
    //    это изолированная вершина или отдельный кусок графа; запускаем обход и для них.
    for (int i = 0; i < n; i++) {
        if (dist[i] == -1) {
            if (verbose) {
                printf("| ");
            }
            BFSD_matrix_comp(G, n, i, dist, origin, queue, verbose);
        }
    }

    if (verbose) {
        printf("\n");
    }
    free(queue); // освобождаем память, выделенную под очередь
}

// --- Задание 1.3*: Поиск расстояний через BFS по спискам смежности ---
// Работает точно так же, как BFSD_matrix (очередь, -1 для непосещённых, шаг +1),
// но вместо проверки всех n элементов строки матрицы идём только по списку list[v].
void BFSD_list_comp(Node** list, int s, int* dist, int* origin, int* queue, int verbose) {
    int head = 0, tail = 0;

    queue[tail++] = s;
    dist[s] = 0;
    if (origin != NULL) {
        origin[s] = s;
    }

    while (head < tail) {
        int v = queue[head++]; // достаём текущую вершину из очереди
        if (verbose) {
            printf("%d ", v);
        }

        // Перебираем только реальных соседей вершины v по её односвязному списку
        Node* curr = list[v];
        while (curr != NULL) {
            int to = curr->vertex; // номер соседа
            if (dist[to] == -1) {  // если ещё не были в этом соседе
                queue[tail++] = to;
                dist[to] = dist[v] + 1; // расстояние = расстояние до v + 1 шаг
                if (origin != NULL) {
                    origin[to] = s;
                }
            }
            curr = curr->next; // переходим к следующему соседу в списке
        }
    }
}

// Полный обход графа в ширину по спискам смежности (проходит все вершины, включая изолированные).
void BFSD_list(Node** list, int n, int start, int* dist, int* origin, int verbose) {
    for (int i = 0; i < n; i++) {
        dist[i] = -1; // -1 = ещё не посещена
    }

    int* queue = (int*)malloc(n * sizeof(int));

    if (verbose) {
        printf("Порядок обхода: ");
    }

    // Сначала идём от start, потом доходим до оставшихся компонент и изолированных вершин
    BFSD_list_comp(list, start, dist, origin, queue, verbose);
    for (int i = 0; i < n; i++) {
        if (dist[i] == -1) {
            if (verbose) {
                printf("| ");
            }
            BFSD_list_comp(list, i, dist, origin, queue, verbose);
        }
    }

    if (verbose) {
        printf("\n");
    }
    free(queue);
}

// --- Задание 2.1*: Поиск расстояний через обход в глубину (DFS) по матрице смежности ---
// Главное отличие от BFS: DFS идёт до упора по первой попавшейся ветке, поэтому первый найденный
// путь до вершины может оказаться длинным (в обход).
// Чтобы всё-таки найти кратчайшие расстояния, разрешаем заходить в вершину повторно,
// если нашли до неё путь короче того, что записан в dist раньше.
void DFSD_matrix_rec(int** G, int n, int v, int* dist, int* origin, int compStart, int verbose) {
    for (int i = 0; i < n; i++) {
        // Проверяем, есть ли ребро v -> i.
        // Идём в i, если:
        // 1) dist[i] == -1 — мы там ещё ни разу не были, ИЛИ
        // 2) dist[i] > dist[v] + 1 — раньше дошли длинным путём, а через v получается короче
        if (G[v][i] == 1 && (dist[i] == -1 || dist[i] > dist[v] + 1)) {
            // Печатаем вершину только при самом первом заходе, чтобы не дублировать при перезаписи
            if (verbose && dist[i] == -1) {
                printf("%d ", i);
            }
            dist[i] = dist[v] + 1; // записываем новое (более короткое) расстояние
            if (origin != NULL) {
                origin[i] = compStart;
            }
            DFSD_matrix_rec(G, n, i, dist, origin, compStart, verbose); // спускаемся дальше вглубь
        }
    }
}

// Обёртка для DFS по матрице: подготавливает массив dist и обходит ВСЕ вершины (в т.ч. изолированные).
void DFSD_matrix(int** G, int n, int start, int* dist, int* origin, int verbose) {
    for (int i = 0; i < n; i++) {
        dist[i] = -1; // помечаем все вершины как непосещённые
    }

    if (verbose) {
        printf("Порядок обхода: ");
    }

    // 1) Сначала обходим компоненту от стартовой вершины start
    dist[start] = 0;
    if (origin != NULL) {
        origin[start] = start;
    }
    if (verbose) {
        printf("%d ", start);
    }
    DFSD_matrix_rec(G, n, start, dist, origin, start, verbose);

    // 2) Затем обходим оставшиеся непосещённые вершины (изолированные и другие компоненты)
    for (int i = 0; i < n; i++) {
        if (dist[i] == -1) {
            if (verbose) {
                printf("| %d ", i);
            }
            dist[i] = 0;
            if (origin != NULL) {
                origin[i] = i;
            }
            DFSD_matrix_rec(G, n, i, dist, origin, i, verbose);
        }
    }

    if (verbose) {
        printf("\n");
    }
}

// --- Задание 2.2*: Поиск расстояний через DFS по спискам смежности ---
// Логика такая же, как в DFSD_matrix_rec (рекурсия + перезапись, если нашли путь короче),
// только соседей берём не из строки матрицы, а идём по односвязному списку list[v].
void DFSD_list_rec(Node** list, int v, int* dist, int* origin, int compStart, int verbose) {
    Node* curr = list[v];
    while (curr != NULL) {
        int to = curr->vertex;
        // Заходим в соседа, если он ещё не посещён ИЛИ через вершину v путь до него короче
        if (dist[to] == -1 || dist[to] > dist[v] + 1) {
            if (verbose && dist[to] == -1) {
                printf("%d ", to);
            }
            dist[to] = dist[v] + 1; // обновляем расстояние
            if (origin != NULL) {
                origin[to] = compStart;
            }
            DFSD_list_rec(list, to, dist, origin, compStart, verbose); // идём глубже
        }
        curr = curr->next;
    }
}

// Обёртка для DFS по спискам смежности: сбрасывает dist в -1 и проходит все вершины, даже изолированные.
void DFSD_list(Node** list, int n, int start, int* dist, int* origin, int verbose) {
    for (int i = 0; i < n; i++) {
        dist[i] = -1;
    }

    if (verbose) {
        printf("Порядок обхода: ");
    }

    // 1) Сначала идём от выбранной вершины start
    dist[start] = 0;
    if (origin != NULL) {
        origin[start] = start;
    }
    if (verbose) {
        printf("%d ", start);
    }
    DFSD_list_rec(list, start, dist, origin, start, verbose);

    // 2) Затем обходим все оставшиеся непосещённые вершины (включая изолированные)
    for (int i = 0; i < n; i++) {
        if (dist[i] == -1) {
            if (verbose) {
                printf("| %d ", i);
            }
            dist[i] = 0;
            if (origin != NULL) {
                origin[i] = i;
            }
            DFSD_list_rec(list, i, dist, origin, i, verbose);
        }
    }

    if (verbose) {
        printf("\n");
    }
}

// --- Задание 2.3*: Оценка и сравнение времени работы BFS и DFS на графах разных размеров ---
// Вспомогательная функция: строит одну таблицу сравнения всех 4 алгоритмов при заданной вероятности ребра.
// Время замеряется функцией clock(): берём время до запуска (t1) и после (t2),
// вычитаем и делим на CLOCKS_PER_SEC, чтобы получить результат в секундах.
void printCompareTable(int* sizes, int count, int edgeChance) {
    printf("\nВероятность ребра: %d%%\n", edgeChance);
    printf("%-8s | %-12s | %-12s | %-12s | %-12s\n",
        "Вершин", "BFS (матр.)", "BFS (спис.)", "DFS (матр.)", "DFS (спис.)");
    printf("--------------------------------------------------------------------\n");

    for (int s = 0; s < count; s++) {
        int n = sizes[s];
        int** G = createMatrix(n);
        fillRandomGraph(G, n, edgeChance);
        Node** list = buildAdjList(G, n);
        int* dist = (int*)malloc(n * sizeof(int));

        clock_t t1, t2;

        // Замеряем BFS по матрице (последний параметр 0 — без вывода на экран)
        t1 = clock();
        BFSD_matrix(G, n, 0, dist, NULL, 0);
        t2 = clock();
        double timeBfsMat = (double)(t2 - t1) / CLOCKS_PER_SEC;

        // Замеряем BFS по спискам
        t1 = clock();
        BFSD_list(list, n, 0, dist, NULL, 0);
        t2 = clock();
        double timeBfsList = (double)(t2 - t1) / CLOCKS_PER_SEC;

        // Замеряем DFS по матрице
        t1 = clock();
        DFSD_matrix(G, n, 0, dist, NULL, 0);
        t2 = clock();
        double timeDfsMat = (double)(t2 - t1) / CLOCKS_PER_SEC;

        // Замеряем DFS по спискам
        t1 = clock();
        DFSD_list(list, n, 0, dist, NULL, 0);
        t2 = clock();
        double timeDfsList = (double)(t2 - t1) / CLOCKS_PER_SEC;

        printf("%-8d | %-12.6f | %-12.6f | %-12.6f | %-12.6f\n",
            n, timeBfsMat, timeBfsList, timeDfsMat, timeDfsList);

        free(dist);
        freeAdjList(list, n);
        freeMatrix(G, n);
    }
}

void compareTime() {
    printf("\n=== Задание 2.3*: Сравнение времени работы (BFS vs DFS) ===\n");

    // Берём такие размеры графа (200..650), на которых уже чётко видна разница
    // и между BFS и DFS, и между матрицей и списками смежности (а не сплошные нули).
    int sizes[] = { 200, 350, 500, 650 };
    int count = sizeof(sizes) / sizeof(sizes[0]);

    // 1-я таблица: средняя плотность графа (35%) — списки смежности заметно быстрее матрицы в DFS
    printCompareTable(sizes, count, 35);

    // 2-я таблица (сразу под первой): повышенная вероятность ребра (80%) —
    // граф становится плотным, нулей в матрице почти нет, и списки теряют преимущество над матрицей
    printCompareTable(sizes, count, 80);

    // Дополнительно сравниваем только два варианта BFS на совсем больших графах (200..2000 вершин)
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
        BFSD_matrix(G, n, 0, dist, NULL, 0);
        t2 = clock();
        double timeBfsMat = (double)(t2 - t1) / CLOCKS_PER_SEC;

        t1 = clock();
        BFSD_list(list, n, 0, dist, NULL, 0);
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
    srand((unsigned int)time(NULL)); // инициализация генератора случайных чисел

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

    // Создаём граф в двух представлениях: матрица и списки смежности
    int** G = createMatrix(n);
    fillRandomGraph(G, n, 40); // вероятность появления ребра 40%
    printMatrix(G, n);

    Node** adjList = buildAdjList(G, n);
    printAdjList(adjList, n);

    int* dist = (int*)malloc(n * sizeof(int));
    int* origin = (int*)malloc(n * sizeof(int)); // запоминает старт компоненты для каждой вершины

    // Прогоняем все 4 реализации на одном и том же графе (проходим все вершины, включая изолированные)
    printf("\n--- Задание 1: BFS (матрица смежности) ---\n");
    BFSD_matrix(G, n, start, dist, origin, 1);
    printDistances(dist, origin, n, start);

    printf("\n--- Задание 1.3*: BFS (списки смежности) ---\n");
    BFSD_list(adjList, n, start, dist, origin, 1);
    printDistances(dist, origin, n, start);

    printf("\n--- Задание 2.1*: DFS (матрица смежности) ---\n");
    DFSD_matrix(G, n, start, dist, origin, 1);
    printDistances(dist, origin, n, start);

    printf("\n--- Задание 2.2*: DFS (списки смежности) ---\n");
    DFSD_list(adjList, n, start, dist, origin, 1);
    printDistances(dist, origin, n, start);

    // Сравнение времени работы
    compareTime();

    // Освобождение динамической памяти
    free(origin);
    free(dist);
    freeAdjList(adjList, n);
    freeMatrix(G, n);

    return 0;
}