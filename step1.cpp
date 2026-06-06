#include <iostream>

using namespace std;

// =======================================================
// [공통 자료구조] Step 0: 데이터 형태 정의
// =======================================================
class Term_node {
public:
    int value;           // 1의 위치
    int mask;            // '-' (Don't care) 위치
    int count_ones;      // 1의 개수
    bool merged;         // 병합 여부
    int minterms[64];    // 커버하는 최소항 목록
    int minterm_count;   // 커버하는 최소항 개수
    Term_node *link;     // 다음 노드를 가리키는 포인터

    // [파트 A 담당] 노드 값 설정 함수
    void set_data(int v, int m, int c, bool mg, const int mt[], int mc) {
        // TODO: 내부 변수 초기화 및 mt 배열 복사 로직 작성
    }
};

// =======================================================
// [파트 A] 데이터 전처리 및 기초 노드 공장
// =======================================================

int count_ones(int n) {
    // TODO: n을 2진수로 변환 시 1의 개수를 세어 반환
    return 0; 
}

Term_node* get_first_node(int minterm) {
    // TODO: 초기 minterm 값으로 새 노드를 동적 할당(new)하여 반환
    return nullptr; 
}

// =======================================================
// [파트 C] 비트 연산 및 병합 엔진
// =======================================================

bool check_combine(Term_node* n1, Term_node* n2) {
    // TODO: 두 노드의 value와 mask를 비교하여 병합 가능 여부 반환 (1비트 차이)

    

if (( n1-> mask != n2-> mask) ){
 
    return 0;  
}
    int diff = n1->value ^ n2->value;

    
    if (diff != 0 && (diff & (diff - 1)) == 0) {
        return 1;
    }
    
    return 0;
}




// TODO: 두 노드를 합쳐 '-'가 반영된 새로운 노드를 동적 할당하여 반환

Term_node* get_new_node(Term_node* a, Term_node* b) {//
    
Term_node* new_node = new Term_node();

    int diff = a->value ^ b->value;
    int new_value = a->value & b->value;
    int new_mask = a->mask |diff;
    int minterm_bag[64]; 
    int index = 0;
    
for (int i = 0; i < a->minterm_count; i++) {
    minterm_bag[index++] = a->minterms[i];
    }
    
for (int i = 0; i < b->minterm_count; i++) {
    bool is_dup = false;
        for (int j = 0; j < a->minterm_count; j++) {
            if (b->minterms[i] == a->minterms[j]) {
                is_dup = true;
                break;
}}
    if (!is_dup) {
            minterm_bag[index++] = b->minterms[i];
}
}
    

new_node->set_data(new_value, new_mask, count_ones(new_value), false, minterm_bag, index);//초기 상태로 리셋하기(다시받ㄱ기위해)
  
    return new_node;
}


// =======================================================
// [파트 C] 리스트 제어 및 연결
// =======================================================

bool check_dup(Term_node* head, Term_node* target) {
    // TODO: 리스트를 순회하며 target과 완벽히 동일한 노드가 있는지 검사
}
    

void put_tail(Term_node** head, Term_node* new_node) {
    // TODO: new_node를 head 연결 리스트의 맨 마지막(tail)에 이어 붙임

}
