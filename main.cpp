// Polynomial Calculator - Linked List + Win32 GUI (ملف واحد، من غير Qt)
// Build: g++ main.cpp -o polycalc.exe -mwindows -static

#include <windows.h>
#include <cmath>
#include <cstdlib>
#include <sstream>
#include <string>

// ===================== الجزء الأول: القائمة المترابطة =====================
// LOGIC_BEGIN

struct Node {
    int coef;     // المعامل
    int exp;      // الأس
    Node* next;
};

// يضيف حد في مكانه الصح (ترتيب تنازلي بالأس)، ويجمع لو الأس موجود
void insert(Node*& head, int coef, int exp) {
    if (coef == 0) return;

    Node* prev = nullptr;
    Node* cur = head;
    while (cur && cur->exp > exp) {      // نمشي لحد المكان المناسب
        prev = cur;
        cur = cur->next;
    }

    if (cur && cur->exp == exp) {        // نفس الأس: نجمع المعاملات
        cur->coef += coef;
        if (cur->coef == 0) {            // لو بقى صفر نمسح العقدة
            if (prev) prev->next = cur->next;
            else head = cur->next;
            delete cur;
        }
    } else {                             // أس جديد: نعمل عقدة جديدة
        Node* n = new Node{coef, exp, cur};
        if (prev) prev->next = n;
        else head = n;
    }
}

void freeList(Node* head) {
    while (head) {
        Node* t = head;
        head = head->next;
        delete t;
    }
}

Node* addPoly(Node* p, Node* q) {
    Node* r = nullptr;
    for (Node* a = p; a; a = a->next) insert(r, a->coef, a->exp);
    for (Node* b = q; b; b = b->next) insert(r, b->coef, b->exp);
    return r;
}

Node* subPoly(Node* p, Node* q) {
    Node* r = nullptr;
    for (Node* a = p; a; a = a->next) insert(r, a->coef, a->exp);
    for (Node* b = q; b; b = b->next) insert(r, -b->coef, b->exp);
    return r;
}

Node* mulPoly(Node* p, Node* q) {
    Node* r = nullptr;
    for (Node* a = p; a; a = a->next)
        for (Node* b = q; b; b = b->next)
            insert(r, a->coef * b->coef, a->exp + b->exp);
    return r;
}

Node* derivative(Node* p) {
    Node* r = nullptr;
    for (Node* a = p; a; a = a->next)
        if (a->exp > 0) insert(r, a->coef * a->exp, a->exp - 1);
    return r;
}

double evaluate(Node* p, double x) {
    double sum = 0;
    for (Node* a = p; a; a = a->next) sum += a->coef * std::pow(x, a->exp);
    return sum;
}

// يحول القائمة لنص: 3x^2 - 5x + 7
std::string toText(Node* head) {
    if (!head) return "0";
    std::string s;
    for (Node* p = head; p; p = p->next) {
        int c = p->coef;
        if (p != head) s += (c < 0) ? " - " : " + ";
        else if (c < 0) s += "-";

        int a = std::abs(c);
        if (a != 1 || p->exp == 0) s += std::to_string(a);
        if (p->exp >= 1) s += "x";
        if (p->exp > 1) s += "^" + std::to_string(p->exp);
    }
    return s;
}

// يرسم القائمة نفسها: [3|2] -> [-5|1] -> NULL
std::string toListText(Node* head) {
    std::string s;
    for (Node* p = head; p; p = p->next)
        s += "[" + std::to_string(p->coef) + "|" + std::to_string(p->exp) + "] -> ";
    return s + "NULL";
}

// يقرأ الحدود بصيغة "معاملXأس": "3x2 -5x1 7x0"  ->  3x^2 - 5x + 7
bool readPoly(std::string text, Node*& head) {
    for (char& ch : text)
        if (ch == ',' || ch == 'x' || ch == 'X') ch = ' ';   // الـ X بتشتغل زي المسافة
    std::istringstream in(text);
    int c, e;
    bool ok = true;
    while (in >> c) {
        if (!(in >> e)) { ok = false; break; }   // رقم زيادة من غير أس
        insert(head, c, e);
    }
    if (ok && !in.eof()) ok = false;             // حروف مش أرقام
    return ok;
}

// LOGIC_END

// ===================== الجزء التاني: الواجهة (Win32) =====================

enum { ID_P = 1, ID_Q, ID_X, ID_OUT, ID_ADD, ID_SUB, ID_MUL, ID_DER, ID_EVAL };
#define ID(n) ((HMENU)(INT_PTR)(n))

HWND hP, hQ, hX, hOut;

std::string getText(HWND h) {
    char buf[1000];
    GetWindowTextA(h, buf, sizeof buf);
    return buf;
}

void onClick(int id) {
    Node* p = nullptr;
    Node* q = nullptr;
    Node* r = nullptr;

    if (!readPoly(getText(hP), p) || !readPoly(getText(hQ), q)) {
        SetWindowTextA(hOut, "Input error: write each term as coefXexp.\r\nExample: 3x2 -5x1 7x0");
        freeList(p);
        freeList(q);
        return;
    }

    std::string out;
    if (id == ID_ADD)      { r = addPoly(p, q);  out = "P + Q = " + toText(r); }
    else if (id == ID_SUB) { r = subPoly(p, q);  out = "P - Q = " + toText(r); }
    else if (id == ID_MUL) { r = mulPoly(p, q);  out = "P * Q = " + toText(r); }
    else if (id == ID_DER) { r = derivative(p);  out = "P'(x) = " + toText(r); }
    else if (id == ID_EVAL) {
        double x = std::atof(getText(hX).c_str());
        out = "P(" + getText(hX) + ") = " + std::to_string(evaluate(p, x));
    }

    if (id != ID_EVAL) out += "\r\n\r\nLinked list:\r\n" + toListText(r);
    SetWindowTextA(hOut, out.c_str());

    freeList(p);
    freeList(q);
    freeList(r);
}

BOOL CALLBACK setFont(HWND h, LPARAM) {
    SendMessage(h, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
    return TRUE;
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_CREATE) {
        CreateWindowA("STATIC", "Enter terms as coefXexp:    3x2 -5x1 7x0   means   3x^2 - 5x + 7",
                      WS_CHILD | WS_VISIBLE, 10, 8, 540, 20, hwnd, 0, 0, 0);

        CreateWindowA("STATIC", "P(x) =", WS_CHILD | WS_VISIBLE, 10, 40, 50, 20, hwnd, 0, 0, 0);
        hP = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "3x2 -5x1 7x0",
                             WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 65, 37, 480, 24, hwnd, ID(ID_P), 0, 0);

        CreateWindowA("STATIC", "Q(x) =", WS_CHILD | WS_VISIBLE, 10, 75, 50, 20, hwnd, 0, 0, 0);
        hQ = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "1x2 2x1 -1x0",
                             WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 65, 72, 480, 24, hwnd, ID(ID_Q), 0, 0);

        CreateWindowA("BUTTON", "P + Q", WS_CHILD | WS_VISIBLE, 10, 110, 125, 30, hwnd, ID(ID_ADD), 0, 0);
        CreateWindowA("BUTTON", "P - Q", WS_CHILD | WS_VISIBLE, 145, 110, 125, 30, hwnd, ID(ID_SUB), 0, 0);
        CreateWindowA("BUTTON", "P * Q", WS_CHILD | WS_VISIBLE, 280, 110, 125, 30, hwnd, ID(ID_MUL), 0, 0);
        CreateWindowA("BUTTON", "P'(x)", WS_CHILD | WS_VISIBLE, 415, 110, 130, 30, hwnd, ID(ID_DER), 0, 0);

        CreateWindowA("STATIC", "x =", WS_CHILD | WS_VISIBLE, 10, 160, 30, 20, hwnd, 0, 0, 0);
        hX = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "2",
                             WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 45, 157, 100, 24, hwnd, ID(ID_X), 0, 0);
        CreateWindowA("BUTTON", "Evaluate P(x)", WS_CHILD | WS_VISIBLE, 155, 155, 140, 28, hwnd, ID(ID_EVAL), 0, 0);

        hOut = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
                               WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | WS_VSCROLL,
                               10, 195, 535, 190, hwnd, ID(ID_OUT), 0, 0);

        EnumChildWindows(hwnd, setFont, 0);      // خط عادي بدل الخط القديم
        return 0;
    }
    if (msg == WM_COMMAND && LOWORD(wp) >= ID_ADD) {   // ضغطة زرار
        onClick(LOWORD(wp));
        return 0;
    }
    if (msg == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, msg, wp, lp);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nShow) {
    WNDCLASSA wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = "PolyCalc";
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA("PolyCalc", "Polynomial Calculator (Linked List)",
                              WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                              200, 100, 580, 450, nullptr, nullptr, hInst, nullptr);
    ShowWindow(hwnd, nShow);

    MSG m;
    while (GetMessage(&m, nullptr, 0, 0)) {
        TranslateMessage(&m);
        DispatchMessage(&m);
    }
    return 0;
}