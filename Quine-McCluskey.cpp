#include <iostream>
#include <string>
#include <vector>
#include <limits>
#include <sstream>

using namespace std;

const int MAX_VAR = 8;
const int MAX_SOULTIONS = 100;
const int MAX_PI = 256;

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


Term_node optimal_solutions[MAX_SOULTIONS][MAX_PI];
int optimal_size[MAX_SOULTIONS];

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

    // tnode가 don't care만 포함한 경우 PI list에 PI를 넣을 필요가 없음
    if(tnode->minterm_count == 0){
        return;
    }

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

// 동적 할당한 linked list를 delete하는 함수
void delete_list(Term_node*& head){
    while(head != NULL){
        Term_node* temp = head;
        head = head->link;
        delete temp;
    }
}
//----------------------------------------------------------//

// 특정 minterm의 번호가 주어졌을 때, 해당 minterm을 cover하는 PI의 개수를 세는 함수
int count_cover_PI(const vector<Term_node>& PI_list, int PI_count, int target_minterm){
    int count = 0;

    for(int i = 0; i < PI_count; i++){
        for(int j = 0; j < PI_list[i].minterm_count; j++){
            if(PI_list[i].minterms[j] == target_minterm){
                count++;
                break;
            }
        }
    }

    return count;
}

// 주어진 PI_list와 PI_list의 index값이 주어졌을 때, EPI인지 아닌지 판별하는 함수
bool is_EPI(const vector<Term_node>& PI_list, int PI_count, int n){
    const Term_node& pi = PI_list[n];

    for(int i = 0; i < pi.minterm_count; i++){

        int minterm = pi.minterms[i];

        if(count_cover_PI(PI_list, PI_count, minterm) == 1)
            return true;

    }
    return false;
}

// EPI를 new_f에 넣는 함수, EPI가 아니라면 non_EPI_list에 넣는 함수
void EPI_to_new_f(vector<Term_node>& PI_list, vector<Term_node>& non_PI_list, vector<Term_node>& new_f, int* nf_size, int* nonPI_count, int PI_count, vector<Term_node>& EPI_list, int* EPI_count){
    
    for(int i = 0; i < PI_count; i++){
        if(is_EPI(PI_list, PI_count, i)){
            new_f[(*nf_size)] = PI_list[i];
            EPI_list[(*EPI_count)] = PI_list[i];
            (*nf_size)++;
            (*EPI_count)++;
        }
        else{
            non_PI_list[*nonPI_count] = PI_list[i];
            (*nonPI_count)++;
        }
    }

}

//---------------------보조 함수들-----------------//
class Cost{
    public:
        int literal;
        int count_term;
};

int literal_count(const Term_node &pi, int num_var){
    int count = 0;
    for(int i = 0; i < num_var; i++){
        if(!(pi.mask & (1 << i))){
            count++;
        }
    }

    return count;
}

Cost find_cost(const vector<Term_node>& function, int f_size, int num_var){
    Cost cost_of_functcion;
    cost_of_functcion.literal = 0;
    cost_of_functcion.count_term = f_size;

    for(int i = 0; i < f_size; i++){
        cost_of_functcion.literal += literal_count(function[i], num_var);
    }

    return cost_of_functcion;
}

// c1이 c0보다 좋은 경우 true를 return
bool select_worst_cost(Cost c0, Cost c1){
    if(c0.count_term != c1.count_term){
        return (c0.count_term > c1.count_term);
    }

    return (c0.literal > c1.literal);
}

bool equal_cost(Cost c0, Cost c1){
    return (c0.count_term == c1.count_term && c0.literal == c1.literal);
}

bool all_minterm_covered(bool covered[], const vector<int> mt, int minterm_count){
    for(int i = 0; i < minterm_count; i++){
        if(!covered[mt[i]]){
            return false;
        }
    }
    return true;
}

int count_cover_nonPI(const vector<Term_node>& nonPI_list, int nonPI_count, int target_minterm, bool selected[]){
    int count = 0;

    for(int i = 0; i < nonPI_count; i++){
        if(selected[i]){
            continue;
        }
        for(int j = 0; j < nonPI_list[i].minterm_count; j++){
            if(nonPI_list[i].minterms[j] == target_minterm){
                count++;
                break;
            }
        }
    }
    return count;
}

int choose_minterm(bool covered[], const vector<int>& original_mt, int minterm_count, const vector<Term_node>& nonPI_list, int nonPI_count, bool selected[]){
    int best_minterm = -1;
    int best_cover_count = -1;

    for(int i = 0; i < minterm_count; i++){
        int mt = original_mt[i];

        if(covered[mt]){
            continue;
        }
        
        int cover_count = count_cover_nonPI(nonPI_list, nonPI_count, mt, selected);

        if(best_minterm == -1){
            best_minterm = mt;
            best_cover_count = cover_count;
        }
        else if(cover_count < best_cover_count){
            best_minterm = mt;
            best_cover_count = cover_count;
        }   
    }
    return best_minterm;
}

// 해당 PI가 특정 minterm을 cover하는지 여부를 판단하는 함수
bool covers_minterm(const Term_node &pi, int mt){
    for(int i = 0; i < pi.minterm_count; i++){
        if(pi.minterms[i] == mt){
            return true;
        }
    }
    return false;
}

// mask값과 value 값이 같은지 판단하는 함수
bool PI_same(const Term_node& tnode1, const Term_node& tnode2){
    return (tnode1.value == tnode2.value && tnode1.mask == tnode2.mask);
}

// solution1과 solution 2가 같은 PI를 가지지만 순서만 다른식(ex. A + B, B + A) 인지 판별하는 함수
bool same_solution(Term_node sol1[], int size1, const vector<Term_node>& sol2, int size2){
    if(size1 != size2){
        return false;
    }

    for(int i = 0; i < size1; i++){
        bool found = false;

        for(int j = 0; j < size2; j++){
            if(PI_same(sol1[i], sol2[j])){
                found = true;
                break;
            }
        }
        if(!found){
            return false;
        }
    }
    return true;
}

// cover여부 복구하는 함수

void cover_restore(bool covered[], bool backup[]){
    for(int i = 0; i < 256; i++){
        covered[i] = backup[i];
    }
}

// cover여부 추가하는 함수

void cover_mark(bool covered[], Term_node &pi){
    for(int i = 0; i < pi.minterm_count; i++){
        covered[pi.minterms[i]] = true;
    }
}
// best_f로 new_f의 내용을 복사하는 함수

void copy_functions(vector<Term_node>& direction, int& dir_size, const vector<Term_node>& source, int s_size){
    dir_size = s_size;

    for(int i = 0; i < s_size; i++){
        direction[i] = source[i];
    }
}

// 3. 남은 PI에 대해 다음을 반복 
void find_optimal_combination(vector<Term_node> PI_list, vector<Term_node> non_PI_list, vector<Term_node> new_f, int nf_size, vector<Term_node>& best_f, int &bf_size, 
    int nonPI_count, int PI_count, bool covered[], vector<int>& original_mt, int minterm_count, int num_var, bool selected[], 
    Term_node optimal_solutions[][MAX_PI], int optimal_sizes[], int &solution_count){
    
    // recursive call의 종료 조건
    if(all_minterm_covered(covered, original_mt, minterm_count)){

        Cost best_cost = find_cost(best_f, bf_size, num_var);
        Cost new_cost = find_cost(new_f, nf_size, num_var);

        // 더 좋은 해를 발견한 경우
        if(select_worst_cost(best_cost, new_cost)){

            copy_functions(best_f, bf_size, new_f, nf_size);

            // 기존에 저장된 solution count를 0으로 초기화
            solution_count = 0;

            // size를 저장하는 array의 첫번째 원소를 해당 해의 size로 초기화
            optimal_sizes[0] = nf_size;

            // 해의 각 PI를 2차원 array에 넣는 과정
            for(int j = 0; j < nf_size; j++){
                optimal_solutions[0][j] = new_f[j];
            }

            solution_count = 1;
        }
        else if(equal_cost(best_cost, new_cost)){
            bool is_duplicate = false;

            for(int k = 0; k < solution_count; k++){
                if(same_solution(optimal_solutions[k], optimal_sizes[k], new_f, nf_size)){
                    is_duplicate = true;
                    break;
                }
            }
            if(!is_duplicate){
                optimal_sizes[solution_count] = nf_size;

                for(int k = 0; k < nf_size; k++){
                    optimal_solutions[solution_count][k] = new_f[k];
                }
                solution_count++;
            }
            
        }

        return;
    }
    
    
    Cost best_cost = find_cost(best_f, bf_size, num_var);
    Cost new_cost = find_cost(new_f, nf_size, num_var);

    if(select_worst_cost(new_cost, best_cost)){
        return;
    }

    // minterm 선택
    int chosen_minterm = choose_minterm(covered, original_mt, minterm_count, non_PI_list, nonPI_count, selected);
    
    if(chosen_minterm == -1){
        return;
    }

    // chosen_minterm을 cover하는 PI 후보를 탐색

    for(int i = 0; i < nonPI_count; i++){
        if(selected[i]){
            continue;
        }

        if(!covers_minterm(non_PI_list[i], chosen_minterm)){
            continue;
        }

        selected[i] = true;

        // backup용 array 생성
        bool backup[256] = {false};

        for(int j = 0; j < 256; j++){
            backup[j] = covered[j];
        }

        new_f[nf_size] = non_PI_list[i];
        cover_mark(covered, non_PI_list[i]);

        // recursive call
        find_optimal_combination(PI_list, non_PI_list, new_f, nf_size + 1, best_f, bf_size, nonPI_count, PI_count, covered, original_mt, minterm_count, num_var, selected, optimal_solutions, optimal_sizes, solution_count);

        // 복구
        cover_restore(covered, backup);
        new_f[nf_size] = Term_node();
        selected[i] = false;

    }
}

// 출력 함수
// Term_node의 정보를 토대로 string 형태로 PI를 변환하는 함수
string Term_to_string2(Term_node tnode, int num_var){
    string term;
    int msk = tnode.mask;
    int val = tnode.value;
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

    return term;
}

// Term_node의 정보를 토대로 사림이 읽기 편한 형태로 PI를 변환하는 함수
string Term_to_expression(Term_node tnode, int num_var){
    string expression;

    for(int i = num_var - 1; i >= 0; i--){
        // 조건문 내부의 수식은 - 표시가 있는지 없는지 판단하고, -가 있으면 아래 내용을 건너뛰고, -가 없으면 아래 내용 수행
        if(tnode.mask & (1 << i)){
            continue;
        }
        
        string variable = string("X") + to_string(num_var - i);

        if((tnode.value & (1 << i)) == 0){
            expression += variable;
            expression += "'";
        }
        else{
            expression += variable;
        }
    }

    if(expression.empty()){
        return "1";
    }

    return expression;
}

// 최종 최적화된 식을 출력하는 함수

void print_all_optimal_expressions(Term_node optimal_solutions[][MAX_PI], int optimal_size[], int solution_count, int num_var){
    cout << "\n------ALL OPTIMAL SOLUTIONS-------\n";

    string term_print;
    for(int i = 0; i < solution_count; i++){
        cout << "[ Solution " << i + 1 << " ] F = ";
        
        for(int j = 0; j < optimal_size[i]; j++){
            term_print = Term_to_expression(optimal_solutions[i][j], num_var);
            cout << term_print;

            if(j != optimal_size[i] - 1){
                cout << " + ";
            }

        }

        cout << "\n" << " (";

        for(int j = 0; j < optimal_size[i]; j++){
            term_print = Term_to_string2(optimal_solutions[i][j], num_var);
            cout << term_print;

            if(j != optimal_size[i] - 1){
                cout << " + ";
            }

        }
        cout << ")" << "\n";
    }

}



int main(){
    //---------------------------------------------------//
    // Step 0: 사용자로부터 초기 input 값을 입력받기
    //---------------------------------------------------//

    int minterm_count = 0;
    int dc_count = 0;
    int num_var = 0;

    Term_node *PI = NULL;

    // 예외처리
    // 1. variables 입력 및 예외 처리
    while(true){
        cout << "Please enter the number of variables.: \n";

        if(!(cin >> num_var)){
            cout << "Input error. Try again.\n";
        

            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }
    

        if(num_var < 1 || num_var > MAX_VAR){
            cout <<  "Variable count must be between 1 and " << MAX_VAR << ".\n";
            continue;
        }
        break;
    }

    int max_limit = (1 << num_var);

    vector<int> mt;

    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    while(true){

        cout << "Please enter the indexes of Minterms "
            << "(space separated, empty line if none):\n";

        string line;
        getline(cin, line);

        mt.clear();

        stringstream ss(line);

        int value;
        bool valid = true;

        while(ss >> value){

            if(value < 0 || value >= max_limit){
                valid = false;
                break;
            }

            mt.push_back(value);
        }

        if(!valid){
            cout << "Input error. Try again.\n";
            continue;
        }

        bool duplicate = false;

        for(int i=0;i<mt.size();i++){
            for(int j=i+1;j<mt.size();j++){

                if(mt[i] == mt[j]){
                    duplicate = true;
                }
            }
        }

        if(duplicate){
            cout << "Duplicate minterms detected.\n";
            continue;
        }

        break;
    }

    minterm_count = mt.size();

    // don't care의 개수를 입력받음
    vector<int> dcs;

    while(true){

        cout << "Please enter the indexes of Don't Cares "
            << "(space separated, empty line if none):\n";

        string line;
        getline(cin, line);

        dcs.clear();

        stringstream ss(line);

        int value;
        bool valid = true;

        while(ss >> value){

            if(value < 0 || value >= max_limit){
                valid = false;
                break;
            }

            dcs.push_back(value);
        }

        if(!valid){
            cout << "Input error. Try again.\n";
            continue;
        }

        bool duplicate = false;

        for(int i=0;i<dcs.size();i++){
            for(int j=i+1;j<dcs.size();j++){

                if(dcs[i] == dcs[j]){
                    duplicate = true;
                }
            }
        }

        if(duplicate){
            cout << "Duplicate don't cares detected.\n";
            continue;
        }

        bool collision = false;

        for(int i=0;i<dcs.size();i++){

            for(int j=0;j<mt.size();j++){

                if(dcs[i] == mt[j]){

                    collision = true;

                    cout << dcs[i]
                        << " exists in both minterms and don't cares.\n";
                }
            }
        }

        if(collision){
            continue;
        }

        if(mt.size() + dcs.size() > max_limit){

            cout << "Too many terms.\n";
            continue;
        }

        break;
    }

    dc_count = dcs.size();

    // 특수한 경우: minterm이 들어오지 않은 경우 아래의 과정을 할 필요가 없음
    if(minterm_count == 0){
        cout << "\n[Special solution] F = 0, because there are no minterms.\n";
        return 0;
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


    // 그룹 임시 저장용 포인터
    Term_node *temp[num_var + 1];

    // 병합하여 새로운 그룹을 생성하고 이 과정을 반복
    while(true){

        for(int i = 0; i < num_var + 1; i++){
            temp[i] = oldgroup[i];
            newgroup[i] = NULL;
        }
        create_next_group(oldgroup, newgroup, PI, num_var);

        if(group_empty(newgroup, num_var))
            break;
        
        cout << "---------Next Group----------\n";
        print_group(newgroup, num_var);

        // 다음 연산을 위해서 newgroup의 내용을 oldgroup으로 옮기기
        for(int i = 0; i < num_var + 1; i++){
            oldgroup[i] = newgroup[i];
        }

        // 메모리 관리를 위해 temp에 저장해둔 값을 삭제
        for(int i = 0; i < num_var + 1; i++){
            delete_list(temp[i]);
        }
    }
    // 추출한 PI 결과 출력
    cout << "Prime Implicants: \n";

    int PI_count = 0;
    Term_node *pis;
    pis = PI;

    while(pis != NULL){
    
        cout << Term_to_string(pis, num_var) << "\n";
        PI_count++;

        pis = pis->link;
    }


    //----------------------------------------------------//
    // Step 2: EPI 찾기 및 PI 선별
    //----------------------------------------------------//

    
    // #2단계: PI 선택 알고리즘

    // 0. 모든 PI를 best_f라는 array에 추가 // int bf_size를 선언하여 연산에 활용(stack의 top처럼)
    int solution_count = 0;

    vector<Term_node> best_f(PI_count);
    vector<Term_node> new_f(PI_count);
    vector<Term_node> PI_list(PI_count);
    vector<Term_node> EPI_list(PI_count);
    vector<Term_node> non_PI_list(PI_count);

    int bf_size = 0;
    int nf_size = 0;
    int EPI_count = 0;
    int nonPI_count = 0;

    for(pis = PI; pis != NULL; pis = pis->link){
        best_f[bf_size] = (*pis);
        PI_list[bf_size] = (*pis);
        bf_size++;
    }
    // 1. PI term들을 저장한 array에서 EPI인지 여부를 판단 
    // 2. EPI를 모두 new_f라는 array에 추가 (new_f의 초기 상태, 마찬가지로 int nf_size를 연산에 활용)
           
    EPI_to_new_f(PI_list, non_PI_list, new_f, &nf_size, &nonPI_count, PI_count, EPI_list, &EPI_count);
    
    // minterm의 cover 여부 확인용 array
    bool covered[256] = {false};
    
    // EPI로 cover되는 minterm을 true로 설정
    for(int i = 0; i < EPI_count; i++){
        for(int j = 0; j < EPI_list[i].minterm_count; j++){
            covered[EPI_list[i].minterms[j]] = true;
        }
    }

    // 중복 방지 확인용 array
    bool selected[PI_count] = {false};

    // 3. 남은 PI에 대해 다음을 반복

    //...recursive function 호출...
    find_optimal_combination(PI_list, non_PI_list, new_f, nf_size, best_f, bf_size, nonPI_count, PI_count, covered, mt, minterm_count, num_var, selected, optimal_solutions, optimal_size, solution_count);
    
    // 4. 최종 best_f를 부울 식으로 형태 변화하여 출력
    print_all_optimal_expressions(optimal_solutions, optimal_size, solution_count, num_var);
    // 참고: cost는 PI 개수가 최소인 조건과, literal 수가 최소인 조건을 만족하도록 설계


    // oldgroup 삭제
    for(int i = 0; i < num_var + 1; i++){
        delete_list(oldgroup[i]);
    }
    delete_list(PI);

    return 0;
}