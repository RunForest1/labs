// ============================================================================
// coloring.cpp — задача о раскраске графа (k-раскраска).
//
// Два алгоритма:
//   ДА — бэктрекинг: пробуем цвет, при конфликте откат.
//   НА — выбор(S): S — все цвета, допустимые для вершины; на каждый цвет
//        создаётся отдельная копия решения.
//
// Запуск:
//   coloring             решить задачу, заданную в коде
//   coloring --selftest  проверка на 300 случайных графах
//
// Граф и k задаются в функции buildTask.
// Сборка: g++ -std=c++17 -O2 -static -o coloring coloring.cpp
// ============================================================================

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>   // SetConsoleOutputCP: русский текст в консоли
#endif

#include <iostream>
#include <cstring>

using namespace std;

const int MAXN = 100;  // максимум вершин

// --- данные задачи ---------------------------------------------------------
int n;                       // число вершин
bool adj[MAXN][MAXN];        // матрица смежности
int k;                       // число цветов

int color[MAXN];             // раскраска в ДА (0 — ещё не раскрашена)
int order[MAXN];             // порядок обхода вершин
int degree[MAXN];            // степени вершин

int answerColor[MAXN];       // раскраска, найденная НА
int bruteColor[MAXN];        // раскраска для эталона (полный перебор)

int nodes;                   // счётчики для отчёта
int instances;
int branches;

// --- очистка ---------------------------------------------------------------
void clearGraph() {
    for (int i = 0; i < MAXN; i++) {
        for (int j = 0; j < MAXN; j++) {
            adj[i][j] = false;
        }
    }
}

// Порядок обхода: сначала вершины с большей степенью. Это только ускоряет
// поиск, на правильность ответа не влияет.
void makeOrder() {
    for (int i = 0; i < n; i++) {
        order[i] = i;
        degree[i] = 0;
        for (int j = 0; j < n; j++) {
            if (adj[i][j]) {
                degree[i]++;
            }
        }
    }

    // Простая сортировка выбором по убыванию степени.
    for (int i = 0; i < n - 1; i++) {
        for (int j = i + 1; j < n; j++) {
            if (degree[order[j]] > degree[order[i]]) {
                int tmp = order[i];
                order[i] = order[j];
                order[j] = tmp;
            }
        }
    }
}

// ============================================================================
// ДА: поиск с возвратом
//
// pos — номер вершины в order, usedColors — сколько разных цветов занято.
// ============================================================================
bool colorFrom(int pos, int usedColors) {
    nodes++;

    if (pos == n) {
        return true;  // все вершины раскрашены
    }

    int v = order[pos];

    // Симметрия цветов: можно брать уже использованные цвета
    // или ровно следующий новый (usedColors + 1).
    int limit = usedColors + 1;
    if (limit > k) {
        limit = k;
    }

    for (int c = 1; c <= limit; c++) {
        // Проверяем, нет ли такого цвета у соседа.
        bool conflict = false;
        for (int u = 0; u < n; u++) {
            if (adj[v][u] && color[u] == c) {
                conflict = true;
                break;
            }
        }
        if (conflict) {
            continue;
        }

        color[v] = c;

        int newUsed = usedColors;
        if (c > newUsed) {
            newUsed = c;
        }

        if (colorFrom(pos + 1, newUsed)) {
            return true;
        }

        color[v] = 0;  // откат
    }

    return false;
}

bool hasColoringDA() {
    for (int i = 0; i < n; i++) {
        color[i] = 0;
    }

    if (n == 0) {
        return true;
    }
    if (k <= 0) {
        return false;
    }

    makeOrder();
    nodes = 0;
    return colorFrom(0, 0);
}

// ============================================================================
// НА: a[k] = выбор(S)
//
// colors — текущая раскраска, pos — номер вершины в order.
// S — все цвета, допустимые для вершины order[pos].
// ============================================================================
bool coloringChoice(int colors[], int pos) {
    instances++;

    if (pos == n) {
        for (int i = 0; i < n; i++) {
            answerColor[i] = colors[i];
        }
        return true;
    }

    int v = order[pos];

    // Строим S.
    int S[MAXN];
    int sSize = 0;
    for (int c = 1; c <= k; c++) {
        bool conflict = false;
        for (int u = 0; u < n; u++) {
            if (adj[v][u] && colors[u] == c) {
                conflict = true;
                break;
            }
        }
        if (!conflict) {
            S[sSize] = c;
            sSize++;
        }
    }

    branches += sSize;

    // Для каждого цвета из S — своя независимая копия раскраски.
    for (int i = 0; i < sSize; i++) {
        int next[MAXN];
        for (int j = 0; j < n; j++) {
            next[j] = colors[j];
        }
        next[v] = S[i];

        if (coloringChoice(next, pos + 1)) {
            return true;
        }
    }

    return false;
}

bool hasColoringNA() {
    if (n == 0) {
        return true;
    }
    if (k <= 0) {
        return false;
    }

    makeOrder();

    int colors[MAXN];
    for (int i = 0; i < n; i++) {
        colors[i] = 0;
    }

    instances = 0;
    branches = 0;
    return coloringChoice(colors, 0);
}

// ============================================================================
// Самопроверка
// ============================================================================

// Проверка раскраски: цвета 1..k и нет одноцветных рёбер.
bool validColoring(int colors[]) {
    for (int v = 0; v < n; v++) {
        if (colors[v] < 1 || colors[v] > k) {
            return false;
        }
    }

    for (int u = 0; u < n; u++) {
        for (int v = u + 1; v < n; v++) {
            if (adj[u][v] && colors[u] == colors[v]) {
                return false;
            }
        }
    }
    return true;
}

// Эталон: полный перебор без эвристик, вершины по порядку 0,1,2,...
bool bruteColorFrom(int pos) {
    if (pos == n) {
        return true;
    }

    for (int c = 1; c <= k; c++) {
        bool conflict = false;
        for (int u = 0; u < pos; u++) {
            if (adj[u][pos] && bruteColor[u] == c) {
                conflict = true;
                break;
            }
        }
        if (conflict) {
            continue;
        }

        bruteColor[pos] = c;
        if (bruteColorFrom(pos + 1)) {
            return true;
        }
    }

    return false;
}

bool bruteColoring() {
    if (n == 0) {
        return true;
    }
    if (k <= 0) {
        return false;
    }

    for (int i = 0; i < n; i++) {
        bruteColor[i] = 0;
    }
    return bruteColorFrom(0);
}

int selftest() {
    srand(2026);  // фиксированное зерно — каждый запуск одинаковый
    int failures = 0;

    for (int test = 0; test < 300; test++) {
        clearGraph();

        n = 1 + rand() % 7;    // 1..7 вершин
        k = 1 + rand() % 4;    // 1..4 цвета

        int percents[4] = {20, 40, 60, 80};
        int percent = percents[rand() % 4];

        for (int i = 0; i < n; i++) {
            for (int j = i + 1; j < n; j++) {
                if (rand() % 100 < percent) {
                    adj[i][j] = true;
                    adj[j][i] = true;
                }
            }
        }

        bool want = bruteColoring();

        // ДА
        bool foundDA = hasColoringDA();
        if (foundDA != want) {
            failures++;
            cout << "  FAIL ДА: n=" << n << " k=" << k << "\n";
        }
        if (foundDA && !validColoring(color)) {
            failures++;
            cout << "  FAIL ДА: неверная раскраска, n=" << n << " k=" << k << "\n";
        }

        // НА
        bool foundNA = hasColoringNA();
        if (foundNA != want) {
            failures++;
            cout << "  FAIL НА: n=" << n << " k=" << k << "\n";
        }
        if (foundNA && !validColoring(answerColor)) {
            failures++;
            cout << "  FAIL НА: неверная раскраска, n=" << n << " k=" << k << "\n";
        }
    }

    cout << "Проверка задачи о раскраске (случайные графы, 1 <= n <= 7, k <= 4):\n";
    cout << "  случаев: 300, ошибок: " << failures << "\n";
    return failures;
}

// ============================================================================
// Вывод
// ============================================================================

void printColors(int colors[]) {
    cout << "[";
    for (int i = 0; i < n; i++) {
        if (i > 0) {
            cout << ", ";
        }
        cout << colors[i];
    }
    cout << "]";
}

void solve() {
    cout << "--- Граф: " << n << " вершин, k = " << k << " ---\n";

    // ДА
    bool foundDA = hasColoringDA();

    if (foundDA) {
        cout << "ДА: раскраска ";
        printColors(color);
        cout << " (цвета вершин 1.." << n << ")\n";
    } else {
        cout << "НЕТ: " << k << "-раскраски не существует\n";
    }
    cout << "  ДА (бэктрекинг): узлов " << nodes << "\n";

    // НА
    bool foundNA = hasColoringNA();

    cout << "  НА (выбор(S)): экземпляров " << instances
         << ", ветвлений " << branches << " -> ";
    if (foundNA) {
        cout << "ДА, раскраска ";
        printColors(answerColor);
    } else {
        cout << "НЕТ";
    }
    cout << "\n\n";
}

// ============================================================================
// Задача
// ============================================================================

void buildTask() {
    // C5 — пятиугольник, трёх цветов достаточно.
    clearGraph();
    n = 5;
    k = 3;

    for (int i = 0; i < 5; i++) {
        int j = (i + 1) % 5;
        adj[i][j] = true;
        adj[j][i] = true;
    }
}

// ============================================================================
// main
// ============================================================================

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    if (argc > 1 && strcmp(argv[1], "--selftest") == 0) {
        int failures = selftest();
        if (failures == 0) {
            return 0;
        }
        return 1;
    }

    buildTask();
    solve();
    return 0;
}
