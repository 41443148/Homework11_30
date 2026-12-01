#include <iostream>

using namespace std;

// 前置宣告
class Polynomial;

class ChainNode {
    friend class Polynomial;
    friend istream& operator>>(istream& is, Polynomial& x);
    friend ostream& operator<<(ostream& os, const Polynomial& x);
private:
    int coef; // 係數
    int exp;  // 次方
    ChainNode* link; // 指向下一個節點
public:
    ChainNode(int c = 0, int e = 0, ChainNode* l = nullptr)
        : coef(c), exp(e), link(l) {
    }
};

class Polynomial {
private:
    ChainNode* head; // 循環鏈結串列的 Header Node

public:
    // 預設建構子：建立帶有 Header Node 的空多項式 (exp = -1 常用作標頭識別)
    Polynomial() {
        head = new ChainNode(0, -1, nullptr);
        head->link = head; // 形成循環
    }

    // (c) 複製建構子 (Deep Copy)
    Polynomial(const Polynomial& a) {
        head = new ChainNode(0, -1, nullptr);
        head->link = head;

        ChainNode* destLast = head;
        ChainNode* srcCurrent = a.head->link;
        while (srcCurrent != a.head) {
            ChainNode* newNode = new ChainNode(srcCurrent->coef, srcCurrent->exp, head);
            destLast->link = newNode;
            destLast = newNode;
            srcCurrent = srcCurrent->link;
        }
    }

    // (d) 指定運算子 operator=
    const Polynomial& operator=(const Polynomial& a) {
        if (this == &a) return *this; // 避免自我賦值

        // 清空當前內容
        ChainNode* current = head->link;
        while (current != head) {
            ChainNode* temp = current;
            current = current->link;
            delete temp;
        }
        head->link = head;

        // 複製 a 的內容
        ChainNode* destLast = head;
        ChainNode* srcCurrent = a.head->link;
        while (srcCurrent != a.head) {
            ChainNode* newNode = new ChainNode(srcCurrent->coef, srcCurrent->exp, head);
            destLast->link = newNode;
            destLast = newNode;
            srcCurrent = srcCurrent->link;
        }
        return *this;
    }

    // (e) 解構子
    ~Polynomial() {
        ChainNode* current = head->link;
        while (current != head) {
            ChainNode* temp = current;
            current = current->link;
            delete temp;
        }
        delete head;
    }

    // (f) 多項式加法
    Polynomial operator+(const Polynomial& b) const {
        Polynomial c;
        ChainNode* pA = head->link;
        ChainNode* pB = b.head->link;
        ChainNode* pC = c.head;

        while (pA != head && pB != b.head) {
            if (pA->exp == pB->exp) {
                int sumCoef = pA->coef + pB->coef;
                if (sumCoef != 0) {
                    ChainNode* newNode = new ChainNode(sumCoef, pA->exp, c.head);
                    pC->link = newNode;
                    pC = newNode;
                }
                pA = pA->link;
                pB = pB->link;
            }
            else if (pA->exp > pB->exp) {
                ChainNode* newNode = new ChainNode(pA->coef, pA->exp, c.head);
                pC->link = newNode;
                pC = newNode;
                pA = pA->link;
            }
            else {
                ChainNode* newNode = new ChainNode(pB->coef, pB->exp, c.head);
                pC->link = newNode;
                pC = newNode;
                pB = pB->link;
            }
        }

        // 複製剩餘項
        while (pA != head) {
            ChainNode* newNode = new ChainNode(pA->coef, pA->exp, c.head);
            pC->link = newNode;
            pC = newNode;
            pA = pA->link;
        }
        while (pB != b.head) {
            ChainNode* newNode = new ChainNode(pB->coef, pB->exp, c.head);
            pC->link = newNode;
            pC = newNode;
            pB = pB->link;
        }

        return c;
    }

    // (g) 多項式減法
    Polynomial operator-(const Polynomial& b) const {
        Polynomial negB;
        ChainNode* destLast = negB.head;
        ChainNode* srcCurrent = b.head->link;
        while (srcCurrent != b.head) {
            ChainNode* newNode = new ChainNode(-srcCurrent->coef, srcCurrent->exp, negB.head);
            destLast->link = newNode;
            destLast = newNode;
            srcCurrent = srcCurrent->link;
        }
        return (*this) + negB;
    }

    // (h) 多項式乘法
    Polynomial operator*(const Polynomial& b) const {
        Polynomial result;
        for (ChainNode* pA = head->link; pA != head; pA = pA->link) {
            Polynomial temp;
            ChainNode* pTemp = temp.head;
            for (ChainNode* pB = b.head->link; pB != b.head; pB = pB->link) {
                int c = pA->coef * pB->coef;
                int e = pA->exp + pB->exp;
                if (c != 0) {
                    ChainNode* newNode = new ChainNode(c, e, temp.head);
                    pTemp->link = newNode;
                    pTemp = newNode;
                }
            }
            result = result + temp;
        }
        return result;
    }

    // (i) 數值代入求值
    float Evaluate(float x) const {
        float total = 0;
        ChainNode* current = head->link;
        while (current != head) {
            // 計算 x^exp
            float termVal = current->coef;
            for (int i = 0; i < current->exp; ++i) {
                termVal *= x;
            }
            // 若次方為負可額外處理，此處依作業預設次方為非負整數
            total += termVal;
            current = current->link;
        }
        return total;
    }

    // (a) 輸入運算子
    friend istream& operator>>(istream& is, Polynomial& x) {
        int n;
        if (!(is >> n)) return is;

        // 清空舊節點
        ChainNode* current = x.head->link;
        while (current != x.head) {
            ChainNode* temp = current;
            current = current->link;
            delete temp;
        }
        x.head->link = x.head;

        ChainNode* last = x.head;
        for (int i = 0; i < n; ++i) {
            int c, e;
            is >> c >> e;
            if (c != 0) {
                ChainNode* newNode = new ChainNode(c, e, x.head);
                last->link = newNode;
                last = newNode;
            }
        }
        return is;
    }

    // (b) 輸出運算子
    friend ostream& operator<<(ostream& os, const Polynomial& x) {
        int count = 0;
        ChainNode* current = x.head->link;
        while (current != x.head) {
            count++;
            current = current->link;
        }

        os << count;
        current = x.head->link;
        while (current != x.head) {
            os << " " << current->coef << " " << current->exp;
            current = current->link;
        }
        return os;
    }
};

int main() {
    Polynomial p1, p2;

    cout << "請輸入第一個多項式 (格式: 項數 係數1 次方1 係數2 次方2 ...): \n";
    cin >> p1; // 例如輸入: 2 3 2 5 0  代表 3x^2 + 5

    cout << "請輸入第二個多項式: \n";
    cin >> p2; // 例如輸入: 2 2 2 1 1  代表 2x^2 + x

    cout << "\n--- 測試結果 ---" << endl;
    cout << "P1: " << p1 << endl;
    cout << "P2: " << p2 << endl;

    Polynomial p3 = p1 + p2;
    cout << "P1 + P2 = " << p3 << endl;

    Polynomial p4 = p1 - p2;
    cout << "P1 - P2 = " << p4 << endl;

    Polynomial p5 = p1 * p2;
    cout << "P1 * P2 = " << p5 << endl;

    float xVal = 2.0f;
    cout << "當 x = " << xVal << " 時，P1(x) 的值為: " << p1.Evaluate(xVal) << endl;

    return 0;
}
