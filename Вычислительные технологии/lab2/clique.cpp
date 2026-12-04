// ============================================================================
// clique.cpp — задача о клике (k-клика).
//
// Два алгоритма:
//   ДА — поиск с возвратом (бэктрекинг): пробуем вершину, при неудаче откат.
//   НА — выбор(S): текущее решение порождает |S| независимых копий.
//
// Запуск:
//   clique             решить задачу, заданную в коде
//   clique --selftest  проверка на 400 случайных графах
//
// Граф и k задаются в функции buildTask.
// Сборка: g++ -std=c++17 -O2 -static -o clique clique.cpp
// ============================================================================

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>   // нужно для SetConsoleOutputCP (русский текст в консоли)
#endif

#include <iostream>
#include <cstring>

using namespace std;

const int MAXN = 100;  // максимум вершин

// --- данные задачи ---------------------------------------------------------
int n;                    // число вершин
bool adj[MAXN][MAXN];     // adj[i][j] = true, если есть ребро i-j
int k;                    // искомый размер клики

int cur[MAXN];            // текущая клика в ДА
int answer[MAXN];         // найденная клика (для печати)
int answerSize;

int nodes;                // счётчики для отчёта
int instances;
int branches;

// --- очистка графа ---------------------------------------------------------
void clearGraph() {
    for (int i = 0; i < MAXN; i++) {
        for (int j = 0; j < MAXN; j++) {
            adj[i][j] = false;
        }
    }
}

// ============================================================================
// ДА: поиск с возвратом
//
// curSize — сколько вершин уже в cur, start — с какой вершины продолжать.
// Возвращает true, если клика размера k найдена.
// ============================================================================
bool extendClique(int start, int curSize) {
    nodes++;

    if (curSize == k) {
        // Скопировали текущую клику в answer — её и напечатаем.
        for (int i = 0; i < curSize; i++) {
            answer[i] = cur[i];
        }
        answerSize = curSize;
        return true;
    }

    for (int v = start; v < n; v++) {
        // Отсечение: оставшихся вершин не хватит до k.
        if (curSize + (n - v) < k) {
            return false;
        }

        // Вершина v подходит, если смежна со всеми вершинами cur.
        bool ok = true;
        for (int i = 0; i < curSize; i++) {
            if (!adj[cur[i]][v]) {
                ok = false;
                break;
            }
        }
        if (!ok) {
            continue;
        }

        cur[curSize] = v;  // выбрали v
        if (extendClique(v + 1, curSize + 1)) {
            return true;
        }
        // Здесь откат: просто идём к следующей v, curSize не изменился.
    }

    return false;
}

bool hasCliqueDA() {
    answerSize = 0;

    if (k <= 0) {  // пустая клика существует всегда
        return true;
    }
    if (k > n) {
        return false;
    }

    return extendClique(0, 0);
}

// ============================================================================
// НА: a[k] = выбор(S)
//
// a — текущее решение, aSize — его размер.
// S — все вершины, которые можно добавить.
// Каждый элемент S даёт отдельную копию решения (массив next).
// ============================================================================
bool cliqueChoice(int a[], int aSize, int start) {
    instances++;

    if (aSize == k) {
        for (int i = 0; i < aSize; i++) {
            answer[i] = a[i];
        }
        answerSize = aSize;
        return true;
    }

    // Строим S.
    int S[MAXN];
    int sSize = 0;
    for (int v = start; v < n; v++) {
        bool ok = true;
        for (int i = 0; i < aSize; i++) {
            if (!adj[a[i]][v]) {
                ok = false;
                break;
            }
        }
        if (ok) {
            S[sSize] = v;
            sSize++;
        }
    }

    branches += sSize;

    // Для каждого элемента S — своя независимая копия решения.
    for (int i = 0; i < sSize; i++) {
        int next[MAXN];
        for (int j = 0; j < aSize; j++) {
            next[j] = a[j];
        }
        next[aSize] = S[i];

        if (cliqueChoice(next, aSize + 1, S[i] + 1)) {
            return true;
        }
    }

    return false;
}

bool hasCliqueNA() {
    answerSize = 0;

    if (k <= 0) {
        return true;
    }
    if (k > n) {
        return false;
    }

    int a[MAXN];  // пустое решение
    return cliqueChoice(a, 0, 0);
}

// ============================================================================
// Самопроверка
// ============================================================================

// Все пары вершин в массиве v соединены ребром?
bool isClique(int v[], int size) {
    for (int i = 0; i < size; i++) {
        for (int j = i + 1; j < size; j++) {
            if (!adj[v[i]][v[j]]) {
                return false;
            }
        }
    }
    return true;
}

// Эталон: перебираем подмножества рекурсией.
// На каждом шаге решаем: взять вершину v в подмножество или не взять.
bool bruteCliqueFrom(int v, int chosen[], int size) {
    if (size == k) {
        // Набрали k вершин — проверяем, клика ли это.
        return isClique(chosen, size);
    }
    if (v == n) {
        return false;
    }

    // Вариант 1: берём вершину v.
    chosen[size] = v;
    if (bruteCliqueFrom(v + 1, chosen, size + 1)) {
        return true;
    }

    // Вариант 2: не берём v.
    return bruteCliqueFrom(v + 1, chosen, size);
}

bool bruteClique() {
    if (k < 0 || k > n) {
        return false;
    }

    int chosen[MAXN];
    return bruteCliqueFrom(0, chosen, 0);
}

int selftest() {
    srand(2026);  // фиксированное зерно — каждый запуск одинаковый
    int failures = 0;

    for (int test = 0; test < 400; test++) {
        clearGraph();

        n = 1 + rand() % 9;      // 1..9 вершин
        k = rand() % (n + 1);    // 0..n

        // Случайные рёбра: вероятность зависит от номера набора.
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

        bool want = bruteClique();

        // ДА
        nodes = 0;
        bool foundDA = hasCliqueDA();
        if (foundDA != want) {
            failures++;
            cout << "  FAIL ДА: n=" << n << " k=" << k << "\n";
        }
        if (foundDA && !isClique(answer, answerSize)) {
            failures++;
            cout << "  FAIL ДА: неверная клика, n=" << n << " k=" << k << "\n";
        }

        // НА
        instances = 0;
        branches = 0;
        bool foundNA = hasCliqueNA();
        if (foundNA != want) {
            failures++;
            cout << "  FAIL НА: n=" << n << " k=" << k << "\n";
        }
        if (foundNA && !isClique(answer, answerSize)) {
            failures++;
            cout << "  FAIL НА: неверная клика, n=" << n << " k=" << k << "\n";
        }
    }

    cout << "Проверка задачи о клике (случайные графы, 1 <= n <= 9):\n";
    cout << "  случаев: 400, ошибок: " << failures << "\n";
    return failures;
}

// ============================================================================
// Вывод
// ============================================================================

void printClique(int v[], int size) {
    cout << "{";
    for (int i = 0; i < size; i++) {
        if (i > 0) {
            cout << ", ";
        }
        cout << v[i] + 1;  // обратно к нумерации с 1
    }
    cout << "}";
}

void solve() {
    cout << "--- Граф: " << n << " вершин, k = " << k << " ---\n";

    // ДА
    nodes = 0;
    bool foundDA = hasCliqueDA();

    if (foundDA) {
        cout << "ДА: клика ";
        printClique(answer, answerSize);
        cout << " найдена\n";
    } else {
        cout << "НЕТ: клики размера " << k << " не существует\n";
    }
    cout << "  ДА (бэктрекинг): узлов " << nodes << "\n";

    // НА
    instances = 0;
    branches = 0;
    bool foundNA = hasCliqueNA();

    cout << "  НА (выбор(S)): экземпляров " << instances
         << ", ветвлений " << branches << " -> ";
    if (foundNA) {
        cout << "ДА, клика ";
        printClique(answer, answerSize);
    } else {
        cout << "НЕТ";
    }
    cout << "\n\n";
}

// ============================================================================
// Задача
// ============================================================================

void buildTask() {
    // Две K4 (вершины 1..4 и 5..8) и два ребра между ними.
    clearGraph();
    n = 8;
    k = 4;

    for (int i = 0; i < 4; i++) {
        for (int j = i + 1; j < 4; j++) {
            adj[i][j] = true;
            adj[j][i] = true;
        }
    }
    for (int i = 4; i < 8; i++) {
        for (int j = i + 1; j < 8; j++) {
            adj[i][j] = true;
            adj[j][i] = true;
        }
    }
    adj[3][4] = true;  // вершины 4-5
    adj[4][3] = true;
    adj[2][5] = true;  // вершины 3-6
    adj[5][2] = true;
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
