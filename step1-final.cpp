1단계 전체 구현 내용입니다.


#include <iostream>
#include <string>
#include <vector>
#include <algorithm>

using namespace std;

const int MAX_VAR = 8;

class Term_node{
	public:
		int value; // 1의 위치가 어디에 있는지 나타냄. ex) x01x → 0010 → 3
		int mask; // x의 위치가 어디에 있는지 나타냄. ex) x01x → 1001 → 9
		bool merged; // merge(병합) 가능 여부. 연산 과정에서 False이면 PI로 판단.
		int minterms[256]; // 어떤 minterm을 cover하는지 나타냄
        int dontcares[256]; // 어떤 don't care 항을 cover하는지 나타냄
		int minterm_count; // 몇 개의 minterm을 cover하는지 나타냄
        int dontcare_count; // 몇 개의 don't care 항을 cover하는지 나타냄
		Term_node *link; // 다음 노드를 가리키는 포인터
		
        Term_node(){
            value = 0;
            mask = 0;
            merged = false;
            minterm_count = 0;
            dontcare_count = 0;
            link = NULL;
        }
};



//--------------------------------------------------------------
// 처음 입력받은 minterm에 대해 정리하는 함수들
int count_ones(int minterm_number){
    int m = minterm_number;
    int ones = 0;
    
    while(m > 0){
        ones = ones + (m % 2);
        m = m / 2;
    }

    return ones;
}

// 새로운 Term_node 하나를 생성해 내용물들을 넣는 함수
Term_node set_tnode_data(int num_value, int num_mask, bool merged_value, 
    int num_minterm_count, int num_dc_count, int first_term){
    
    Term_node tnode;

    tnode.value = num_value;
    tnode.mask = num_mask;
    tnode.merged = merged_value;
    tnode.minterm_count = num_minterm_count;
    tnode.dontcare_count = num_dc_count;
    
    if(num_minterm_count == 1){
        tnode.minterms[0] = first_term;
    }

    if(num_dc_count == 1){
        tnode.dontcares[0] = first_term;
    }

    tnode.link = NULL;

    return tnode;
}

//---------------------------------------------------------------

//---------------------------------------------------------------
// 생성된 Term_node의 연산에 활용하는 함수들

// 주어진 Term_node 하나에 대해서 삽입 연산을 시행하는 함수
void insert_Term_node(Term_node*& head, Term_node* tnode){
    if(head == NULL){
        head = tnode;
        return;
    }

    Term_node *p;

    p = head;
    while(p->link != NULL){
        p = p->link;
    }

    p->link = tnode;
}

// 중복 확인 함수
bool already_exist(Term_node *head, Term_node* tnode){
    Term_node *p;
    p = head;

    while(p != NULL){
        if(p->value == tnode->value && p->mask == tnode->mask)
            return true;

        p = p->link;
    }
    return false;
}

// 선택된 두 Term_node의 merge 가능 여부를 판단하는 함수
    // '-'의 위치가 동일하고, 단 한개의 비트만 다른지 확인
bool can_merge(Term_node *tnode1, Term_node *tnode2){
    if(tnode1->mask != tnode2->mask)
        return false;

    int difference = tnode1->value ^ tnode2->value;
    bool isonebitdiff = (difference != 0 && (difference & (difference - 1)) == 0);
    // difference가 0이면 같은 값이고, 한개의 비트만 다른 경우는 and 연산으로 파악함.
    return isonebitdiff;
}

// 선택된 두 Term_node의 merge를 시행하는 함수
    // 함수에서 하는 연산: value, mask 최신화 
    // merge한 기존 Term_node에 대해서 merged = true로 변경

void copy_minterms(Term_node* rst, Term_node* t1, Term_node* t2){
    int min_index = 0;

    for(int i = 0; i < t1->minterm_count; i++){
        rst->minterms[min_index] = t1->minterms[i];
        min_index++;
    }

    for(int i = 0; i < t2->minterm_count; i++){
        rst->minterms[min_index] = t2->minterms[i];
        min_index++;
    }
}

void copy_dontcares(Term_node* rst, Term_node* t1, Term_node* t2){
    int dc_index = 0;

    for(int i = 0; i < t1->dontcare_count; i++){
        rst->dontcares[dc_index] = t1->dontcares[i];
        dc_index++;
    }

    for(int i = 0; i < t2->dontcare_count; i++){
        rst->dontcares[dc_index] = t2->dontcares[i];
        dc_index++;
    }
}

Term_node* merge_node(Term_node* tnode1, Term_node* tnode2){
    
    Term_node *result;
    result = new Term_node;

    int difference = tnode1->value ^ tnode2->value;

    result->mask = tnode1->mask | difference;

    result->value = tnode1->value & (~difference);

    result->minterm_count = tnode1->minterm_count + tnode2->minterm_count;
    result->dontcare_count = tnode1->dontcare_count + tnode2->dontcare_count;

    // 어떤 항을 cover하는지의 정보를 새롭게 저장
    copy_minterms(result, tnode1, tnode2);
    copy_dontcares(result, tnode1, tnode2);

    return result;
}

// merge 연산을 한 뒤 PI list에 PI를 넣는 함수
void add_PI(Term_node*& PI, Term_node* tnode){

    Term_node *newnode;
    newnode = new Term_node;
    *newnode = *tnode;
    newnode->link = NULL;

    insert_Term_node(PI, newnode);
}

// merge 연산을 해서 얻은 항을 새로운 그룹에 저장하는 함수
void create_next_group(Term_node *oldgroup[], Term_node *newgroup[], Term_node*& PI, int num_var){
    
    // 새로운 그룹에 넣기 때문에 merge여부 초기화
    for(int i = 0; i < num_var + 1; i++){
        Term_node *p;
        p = oldgroup[i];

        while(p != NULL){
            p->merged = false;
            p = p->link;
        }
    }

    // 인접한 그룹 비교(i번째 list와 i+1번째 list 비교 연산)
    for(int i = 0; i < num_var; i++){
        Term_node *g1;
        g1 = oldgroup[i];

        while(g1 != NULL){

            Term_node *g2;
            g2 = oldgroup[i + 1];

            while(g2 != NULL){
                if(can_merge(g1, g2)){
                    g1->merged = true;
                    g2->merged = true;

                    Term_node *merged_node;
                    merged_node = merge_node(g1, g2);

                    int index_for_new_term = count_ones(merged_node->value & (~merged_node->mask));

                    if(!already_exist(newgroup[index_for_new_term], merged_node)){
                        insert_Term_node(newgroup[index_for_new_term], merged_node);
                    }
                    else{
                        delete merged_node;
                    }
                }

                g2 = g2->link;
            }

            g1 = g1->link;
        }

    }

    // 연산 후 병합되지 않은 항을 PI로써 추출
    for(int i = 0; i < num_var + 1; i++){
        Term_node *p;
        p = oldgroup[i];

        while(p != NULL){
            if(p->merged == false){
                if(!already_exist(PI, p))
                    add_PI(PI, p);
            }
            p = p->link;
        }
    }
}

bool group_empty(Term_node* group[], int num_var){
    for(int i = 0; i < num_var + 1; i++){
        if(group[i] != NULL) 
            return false;
    }
    return true;
}

//------------------------------------------------------------------
// 출력을 위해서 Term 값을 string type로 변환시키는 함수
string Term_to_string(Term_node* tnode, int num_var){
    string term;
    int msk = tnode->mask;
    int val = tnode->value;
    int num = 0;
    
    // Term_node를 binary로 표현하는 과정
    for(int i = num_var - 1; i >= 0; i--){
        if(msk & (1 << i)){
            term += "-";
        }
        else{
            num = ((val >> i) & 1);
            term += to_string(num);
        }
    }
    term += "   m(";

    for(int i = 0; i < tnode->minterm_count; i++){
        term += to_string(tnode->minterms[i]);

        if(i != tnode->minterm_count - 1)
            term += ",";
    }

    term += ") + d(";

    for(int i = 0; i < tnode->dontcare_count; i++){
        term += to_string(tnode->dontcares[i]);

        if(i != tnode->dontcare_count - 1)
            term += ",";
    }

    term += ")";

    return term;
}

// 연산 과정을 출력하는 함수
void print_group(Term_node* group[], int num_var){
    for(int i = 0; i < num_var + 1; i++){
        cout << "[Group " << i << "]\n";

        Term_node *p;
        p = group[i];
        
        while(p != NULL){
            cout << (Term_to_string(p, num_var)) << "\n";

            p = p->link;
        }

        cout << "\n";
    }
}


int main(){
    //---------------------------------------------------//
    // Step 0: 사용자로부터 초기 input 값을 입력받기
    //---------------------------------------------------//

    int minterm_count = 0;
    int dc_count = 0;
    int num_var = 0;
    int total_cover = 0;

    Term_node *PI = NULL;

    cout << "Please enter the number of variables.: \n";
    cin >> num_var;

    cout << "Please enter the number of Minterms.: \n";
    cin >> minterm_count;
    
    total_cover += minterm_count;

    int mt[minterm_count];
    
    cout << "Please enter the indexes of Minterms.(seperate them by spacing .): \n";

    for(int i = 0; i < minterm_count; i++){
        cin >> mt[i];
    }

    cout << "Please enther the number of Don't cares.: \n";
    cin >> dc_count;

    total_cover += dc_count;

    int dcs[dc_count];
    
    cout << "Please enter the indexes of Don't cares.(seperate them by spacing.): \n";

    for(int i = 0; i < dc_count; i++){
        cin >> dcs[i];
    }
    
    //-----------------------------------------------------//
    // Step 1: 주어진 input으로부터 PI만을 추출하기.
    //-----------------------------------------------------//

    // 입력받은 값으로 노드 구성 및 그룹화
    Term_node* oldgroup[num_var + 1] = {NULL};
    Term_node* newgroup[num_var + 1] = {NULL};

    // 초기 그룹 생성
    for(int i = 0; i < minterm_count; i++){
        // 입력받은 minterm의 정보를 순서대로 입력
        int m = mt[i];

        Term_node *tnode;
        tnode = new Term_node;
        *tnode = set_tnode_data(m, 0, false, 1, 0, m);
        

        int index = count_ones(m);

        insert_Term_node(oldgroup[index], tnode);
        
    }
    
    for(int i = 0; i < dc_count; i++){
        
        // 입력받은 Don't care항의 정보를 순서대로 입력
        int dc = dcs[i];

        Term_node *tnode;
        tnode = new Term_node;
        *tnode = set_tnode_data(dc, 0, false, 0, 1, dc);
        
        int index = count_ones(dc);

        insert_Term_node(oldgroup[index], tnode);
    }

    // 첫 번째 그룹 출력
    cout << "---------First Group---------\n";
    print_group(oldgroup, num_var);

    // 병합하여 새로운 그룹을 생성하고 이 과정을 반복
    while(true){

        for(int i = 0; i < num_var + 1; i++){
            newgroup[i] = NULL;
        }
        create_next_group(oldgroup, newgroup, PI, num_var);

        if(group_empty(newgroup, num_var))
            break;
        
        cout << "---------Next Group----------\n";
        print_group(newgroup, num_var);

        // 다음 연산을 위해서 newgroup의 내용을 oldgroup으로 옮기기
        for(int i = 0; i < num_var + 1; i++)
            oldgroup[i] = newgroup[i];
    }
    // 추출한 PI 결과 출력
    cout << "Prime Implicants: \n";

    Term_node *pis;
    pis = PI;

    while(pis != NULL){
        
        cout << Term_to_string(pis, num_var) << "\n";
        pis = pis->link;
    }
    //----------------------------------------------------//
    // Step 2: EPI 찾기 및 PI 선별
    //----------------------------------------------------//

    return 0;
}

