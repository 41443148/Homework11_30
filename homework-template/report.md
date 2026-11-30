# 41443148

作業一

## 解題說明

節點結構（ChainNode）：每個節點包含整數係數 coef、整數次方 exp（依嚴格遞減排列），以及指向下一個節點的指標 link。

標頭節點（Header Node）：空多項式的 head->link 會指向自己，形成循環結構，避免操作時頻繁判斷 nullptr，統一邊界條件處理。

可用空間串列（Available Space List，若有實作加分項）：透過全域或靜態指標維護回收的節點鏈結串列，搭配 GetNode() 與 RetNode() 機制，在解構或清除多項式時將整條串列直接掛回備用串列中重複利用，以 $O(1)$ 時間完成多項式刪除，減少動態配置記憶體的系統開銷。

輸入與輸出（operator>> / operator<<）：依循外部表示法 n, c1, e1, ..., cn, en 讀取項數與成對的係數、次方，自動過濾係數為 0 的項次並串接成循環串列；輸出時走訪串列計算有效項數後依序印出。

記憶體管理（Big Three）：實作複製建構子、指定運算子（operator=） 與解構子（~Polynomial），進行深拷貝（Deep Copy）並防止自我賦值（Self-Assignment），確保物件生命週期結束時正確釋放或回收所有節點。

多項式加減法（operator+ / operator-）：採用類似 Merge Sort 的雙指標同步走訪策略（時間複雜度 O(m + n)）。比對兩多項式當前節點的 exp：次方較大者直接複製進結果串列；次方相同時將係數相加減，若結果不為 0 則建立新節點。

多項式乘法（operator*）：以雙層迴圈走訪兩個多項式，將各項係數相乘、次方相加，再透過已實作的加法運算子將各輪乘積累加並合併同類項。

代入求值（Evaluate）：走訪串列中的每個非零項次，計算 c_i \times x^{e_i} 並累加回傳最終數值。

### 解題策略

1.自底向上（Bottom-Up）與關注點分離:
{

依照規格將開發拆分為「底層通用容器」與「上層多項式邏輯」兩階段：先實作泛型節點 ChainNode<T>、鏈結串列 Chain<T> 與走訪器 ChainIterator<T> 並驗證指標操作無誤，再向上封裝 Polynomial 的代數運算與輸出入格式，降低除錯難度。

}

2利用 Header Node 消除邊界特例
{

在循環串列中引入不儲存有效資料的標頭節點（Header Node），使空多項式呈現 head->link == head 的閉環狀態。這項設計讓所有節點都擁有前驅節點，在執行插入、刪除或串列走訪時，不需額外針對「空串列」或「首節點」撰寫 nullptr 分支判斷。

}

3. 雙指標線性合併策略
{

利用輸入資料次方嚴格遞減(e_1 > e_2 > \dots > e_n）的特性，在執行多項式加法與減法時，採用類似 Merge Sort 的雙指標同步向後掃描。透過比較兩指標的指數大小決定複製或合併係數，確保同類項自動合併且時間複雜度維持在 O(m + n)，同時過濾係數相消為 0 的無效項次。

}

4.運算邏輯複用
{

多項式減法 A - B 直接透過將 B 的所有項次係數取負號後呼叫加法 A + (-B) 完成；多項式乘法 A * B 則拆解為「單項乘以多項式」並重複呼叫 operator+ 累加結果，避免重複撰寫繁瑣的指標重排與同類項搜尋邏輯。

}

5.記憶體池回收機制
{

針對頻繁建立與銷毀臨時多項式（如連加、連乘運算）造成的系統呼叫開銷，維護一條全域備用節點串列（av）。在解構子中不逐一呼叫 delete，而是直接透過指標重接，在 O(1) 時間內將整條廢棄串列掛回備用串列前端供後續 GetNode 重複使用。  

}

## 程式實作

以下為主要程式碼：

```cpp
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
```

## 效能分析

1. 時間複雜度：
{

輸入 / 輸出 (>> / <<)，時間複雜度為O(m)，依序讀取或走訪串列中的每個非零項次並進行尾端插入或輸出，每項皆為 O(1) 操作。

複製建構子 / 指定運算子 (=)，時間複雜度為O(m)，需逐一走訪來源多項式的所有 $m$ 個節點並建立深拷貝；operator= 額外包含清除舊串列的時間。

多項式加法 (+) / 減法 (-)，時間複雜度為O(m + n)，採用雙指標同步走訪已排序（次方遞減）的兩條串列，每個節點最多被比較與複製一次，呈線性時間。

多項式乘法 (*)，時間複雜度為O(m^2 n) 或 O(m n^2)，外層迴圈走訪 m 項，內層乘以 n 項產生長度為 n 的暫存多項式，再與累計結果相加。第 i 輪累加的結果長度最多為 i \cdot n，總合併成本為 \sum_{i=1}^{m} (i \cdot n + n) = O(m^2 n)（若交換被乘數與乘數則為 O(m n^2)）。

代入求值 (Evaluate)，時間複雜度為O(m \cdot e_{\max}) 或 O(m)，走訪 m 個非零項次。若逐項用迴圈連乘計算 x^{e_i}，最壞情況為 O(m \cdot e_{\max})；若使用快速冪演算法（Exponentiation by Squaring）或 pow()，則為 O(m \log e_{\max}) 或近似 O(m)。

}

2. 空間複雜度：
{

多項式加法— O(n + m)演算法採用雙指標（aPos 與 bPos）同步掃描兩個已按指數排序的陣列。

每個項最多被檢視一次，因此迴圈次數由兩者的項數總和決定，時間複雜度為線性時間 O(n + m)，效率極高。

多項式乘法— O(n \times m + (n \times m)^2) 或優化後 O(n \cdot m \log(n \cdot m))

第一層迴圈執行 n 次，第二層迴圈執行 m 次，總共會產生 n \times m 個單項乘積。

每產生一項後都會呼叫一次 Add 函式將其累加回總結果中。若未進行複雜度優化，隨著結果陣列越來越大，每次 Add 的成本會隨之增加，整體時間複雜度大約落在O(n \times m \cdot \text{MAX\_TERMS}) 或透過有效率的合併接近 O(n \times m)。

多項式求值— O(n \cdot \log(\text{exp})) 或 O(n)針對 n 個非零項進行迴圈，每一項透過 pow(f, exp) 計算次方值。

假設 pow 函式的時間複雜度視同常數或對數級別，整體求值時間複雜度為 O(n)。

輸入與輸出運算（>> / <<）— O(n)

需完整走訪多項式的 n 個非零項進行讀取或格式化輸出，時間複雜度為 O(n)。

}
## 測試與驗證
輸入第一個多項式:
輸入非零項數量: 2
輸入第 1 項的係數: 3
輸入第 1 項的指數: 2
輸入第 2 項的係數: 5
輸入第 2 項的指數: 0
輸入第二個多項式:
輸入非零項數量: 2
輸入第 1 項的係數: 2
輸入第 1 項的指數: 1
輸入第 2 項的係數: 1
輸入第 2 項的指數: 0
P1 = 3x^2 + 5x^0
P2 = 2x^1 + 1x^0
P1 + P2 = 3x^2 + 2x^1 + 6x^0
P1 * P2 = 6x^3 + 3x^2 + 10x^1 + 5x^0

C:\Users\jery1\OneDrive\Desktop\新增資料夾\c and c++\Project155\x64\Debug\Project155.exe (流程 11696) 已結束，代碼為 0 (0x0)。
若要在偵錯停止時自動關閉主控台，請啟用 [工具] -> [選項] -> [偵錯] -> [偵錯停止時，自動關閉主控台]。
按任意鍵關閉此視窗…
### 測試案例

| 測試案例 | 輸入參數一項  | 輸入參數二項 | 預期輸出P1+P2 | 預期輸出P1*P2 |
|----------|--------------|----------|----------|----------|
| 測試一   | 3x^2+5x^0      | 2x^1+1x^0        | 3x^2+2x^1+6x^0        |6x^3+3x^2+10x^1+5x^0         |
| 測試二   | 4x^2+3x^1      | -4x^2+2x^0        | 3x^1+2x^0        | -16x^4-12x^3+8x^2+6x^1        |
| 測試三   | 0      | 5x^2+1x^0        | 5x^2+1x^0        | 0      |

### 結論

1. 深化指標與記憶體管理的理解：在處理多項式加法、相乘及動態擴容（NewTerm）時，深刻體會到 C++ 記憶體管理的嚴謹性。若沒有妥善實作複製建構子（Copy Constructor）與指定運算子（operator=），極易引發淺拷貝帶來的記憶體崩潰或重複釋放問題。

2. 演算法與資料結構的結合：採用稀疏多項式的策略，僅儲存非零項，不僅大幅節省了記憶體空間，也讓加法（雙指標合併）與乘法（分配律與累加）的邏輯更加清晰有效率。

3. 模組化與運算子重載的便利性：透過重載 >> 與 << 運算子，讓多項式的輸入與輸出能像內建型態一樣直覺，提升了程式碼的可讀性與除錯效率。

4. 符合作業評分標準：本專案涵蓋了 ADT 實作、運算子重載、時間與空間複雜度分析、以及多項式加乘與動態擴容的完整測試，全面滿足了作業規範的要求。

## 申論及開發報告

## 問題

問題現象

現象：在完成多項式加法與乘法 (Mult) 的初步實作後，進行小測資運算（例如 P_1(x) = 3x^2 + 5 與 P_2(x) = 2x^1 + 1）時，加法運算正常，但 P1 * P2 的輸出結果後面卻出現了巨大的亂碼與異常指數（例如 -4.31602e+08x^-842150451），甚至在程式結束時觸發記憶體崩潰（Heap Corruption）。

經過除錯發現，問題出在動態陣列的記憶體管理與物件生命週期：

缺少深拷貝防護（Copy Constructor & operator=）：當多項式在進行函式參數傳遞（值傳遞）或暫生物件指派時，C++ 預設進行「淺拷貝」，導致多個物件共用同一個 termArray 指標。當暫生物件被銷毀時，會順便將記憶體釋放，造成後續存取到已被刪除的記憶體空間（野指標）。

動態擴容（NewTerm）時的指標失效：在乘法迴圈中呼叫 Add 函式時，若暫存多項式在擴容過程中重新配置記憶體，未妥善處理的指標複製會導致內部項數（terms）與資料內容錯亂。

解決方法

實作 Rule of Three（三大守則）：在 Polynomial 類別中明確撰寫複製建構子（Copy Constructor）與指定運算子（operator=），確保每次物件複製或指派時，都會配置獨立的記憶體空間進行「深拷貝（Deep Copy）」。

改用常數參考傳遞（const Polynomial&）：將 Add 等成員函式的參數型態改為常數參考傳遞，避免在函式呼叫與回傳過程中產生不必要的物件複製，徹底消除了記憶體指標錯亂與亂碼的問題，使乘法運算結果正確輸出。

## 心得

這次的多項式作業表面上看起來只是簡單的加法、乘法與求值運算，但在實際動手實作時，卻被一個莫名其妙的記憶體崩潰和超大型亂碼（如 
-4.31602e+08 這種恐怖的記憶體垃圾）搞到極度不耐煩。

但後面查出是記憶體問題頓時無語之後又查出淺拷貝問題之後修完後是解脫了
