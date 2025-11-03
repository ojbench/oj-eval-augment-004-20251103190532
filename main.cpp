#include <bits/stdc++.h>
using namespace std;

struct Account {
    string uid;
    string pwd;
    string name;
    int priv = 1;
    bool active = true;
};

static inline bool is_visible_ascii(char c){ return c >= 32 && c <= 126; }
static inline bool is_uid_char(char c){ return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_'; }

static bool valid_userid(const string &s){ if(s.empty() || s.size() > 30) return false; for(char c: s) if(!is_uid_char(c)) return false; return true; }
static bool valid_password(const string &s){ if(s.empty() || s.size() > 30) return false; for(char c: s) if(!is_uid_char(c)) return false; return true; }
static bool valid_username(const string &s){ if(s.empty() || s.size() > 30) return false; for(char c: s) if(!is_visible_ascii(c)) return false; return true; }
static bool valid_priv_str(const string &s){ if(s.empty() || s.size() > 1) return false; if(s[0] < '0' || s[0] > '9') return false; return true; }
static bool valid_isbn(const string &s){ if(s.size()>20) return false; for(char c: s) if(!(c>=32 && c<=126)) return false; return true; }
static bool valid_bookfield_60(const string &s){ if(s.size()>60) return false; for(char c: s) if(!(c>=32 && c<=126) || c=='"') return false; return true; }
static bool split_keyword_segments(const string &s, vector<string> &segs){ segs.clear(); string cur; for(char c: s){ if(c=='|'){ if(cur.empty()) return false; segs.push_back(cur); cur.clear(); } else { cur.push_back(c);} } if(cur.empty()) return false; segs.push_back(cur); return true; }
static bool has_duplicate_segments(const vector<string> &segs){ unordered_set<string> st; for(auto &x: segs){ if(st.count(x)) return true; st.insert(x);} return false; }
static bool parse_cents(const string &s, long long &cents){ if(s.empty()) return false; long long whole=0, frac=0; int i=0, n=s.size(); while(i<n && isdigit((unsigned char)s[i])){ whole = whole*10 + (s[i]-'0'); ++i; } if(i==n){ cents = whole*100; return true; } if(s[i] != '.') return false; ++i; int d=0; while(i<n && isdigit((unsigned char)s[i]) && d<2){ frac = frac*10 + (s[i]-'0'); ++i; ++d; } if(i<n) return false; while(d<2){ frac*=10; ++d; } cents = whole*100 + frac; return true; }
static bool parse_positive_int(const string &s, long long &val){ if(s.empty()) return false; long long v=0; for(char c: s){ if(!isdigit((unsigned char)c)) return false; v = v*10 + (c-'0'); if(v > 2147483647LL) return false; } if(v<=0) return false; val = v; return true; }


struct Session { string uid; string selected; };
struct Book { string isbn, name, author, keyword; long long price_cents=0; long long stock=0; };

struct Store {
    unordered_map<string, Account> acc;
    unordered_map<string, Book> books;
    vector<Session> stack; // login sessions
    string log_path = "accounts.log";
    string book_log_path = "books.log";
    vector<long long> finance; // positive for income, negative for expenditure

    int current_priv() const {
        if(stack.empty()) return 0;
        auto it = acc.find(stack.back().uid);
        if(it == acc.end() || !it->second.active) return 0;
        return it->second.priv;
    }

    void ensure_init(){
        // Load from logs if present; otherwise initialize root
        acc.clear(); books.clear(); stack.clear();
        ifstream fin(log_path);
        if(fin.good()){
            string op;
            while(fin >> op){
                if(op == "ADD"){
                    Account a; int p; fin >> a.uid >> a.pwd >> p; a.priv=p; fin.get(); string name; getline(fin, name); if(!name.empty() && name[0]==' ') name.erase(name.begin()); a.name=name; a.active=true; acc[a.uid]=a;
                } else if(op == "PWD"){
                    string uid, npwd; fin >> uid >> npwd; auto it=acc.find(uid); if(it!=acc.end()) it->second.pwd=npwd;
                } else if(op == "DEL"){
                    string uid; fin >> uid; auto it=acc.find(uid); if(it!=acc.end()) it->second.active=false;
                }
            }
        } else {
            Account root; root.uid = "root"; root.pwd = "sjtu"; root.name = "root"; root.priv = 7; root.active = true; acc[root.uid]=root; ofstream fout(log_path, ios::app); fout << "ADD "<<root.uid<<' '<<root.pwd<<' '<<root.priv<<' '<<root.name<<"\n";
        }
        ifstream fbin(book_log_path);
        if(fbin.good()){
            string op; while(fbin >> op){
                if(op=="BNEW"){
                    string isbn; fbin >> isbn; if(!books.count(isbn)){ Book b; b.isbn=isbn; books[isbn]=b; }
                } else if(op=="BCHG"){
                    string oldi, newi; fbin >> oldi >> newi; auto it=books.find(oldi); if(it!=books.end()){ Book b=it->second; books.erase(it); b.isbn=newi; books[newi]=b; }
                } else if(op=="BSET"){
                    string rest; getline(fbin, rest); if(!rest.empty() && rest[0]==' ') rest.erase(rest.begin()); // expect isbn\tname\tauthor\tkeyword\tprice
                    vector<string> parts; string cur; for(char c: rest){ if(c=='\t'){ parts.push_back(cur); cur.clear(); } else cur.push_back(c);} parts.push_back(cur);
                    if(parts.size()>=5){ string isbn=parts[0]; Book &b=books[isbn]; b.isbn=isbn; b.name=parts[1]; b.author=parts[2]; b.keyword=parts[3]; b.price_cents=stoll(parts[4]); }
                } else if(op=="BSTOCK"){
                    string isbn; long long q, cost; fbin >> isbn >> q >> cost; Book &b=books[isbn]; b.isbn=isbn; b.stock += q; finance.push_back(-cost);
                } else if(op=="BBUY"){
                    string isbn; long long q, price; fbin >> isbn >> q >> price; Book &b=books[isbn]; b.isbn=isbn; b.stock -= q; finance.push_back(price * q);
                }
            }
        }
    }

    void blog_new(const string &isbn){ ofstream f(book_log_path, ios::app); f << "BNEW "<<isbn<<"\n"; }
    void blog_chg(const string &oldi, const string &newi){ ofstream f(book_log_path, ios::app); f << "BCHG "<<oldi<<' '<<newi<<"\n"; }
    void blog_set(const Book &b){ ofstream f(book_log_path, ios::app); f << "BSET "<<b.isbn<<'\t'<<b.name<<'\t'<<b.author<<'\t'<<b.keyword<<'\t'<<b.price_cents<<"\n"; }
    void blog_stock(const string &isbn, long long q, long long cost_cents){ ofstream f(book_log_path, ios::app); f << "BSTOCK "<<isbn<<' '<<q<<' '<<cost_cents<<"\n"; }
    void blog_buy(const string &isbn, long long q, long long price_cents){ ofstream f(book_log_path, ios::app); f << "BBUY "<<isbn<<' '<<q<<' '<<price_cents<<"\n"; }

    void log_add(const Account &a){ ofstream f(log_path, ios::app); f << "ADD "<<a.uid<<' '<<a.pwd<<' '<<a.priv<<' '<<a.name<<"\n"; }
    void log_pwd(const string &u, const string &p){ ofstream f(log_path, ios::app); f << "PWD "<<u<<' '<<p<<"\n"; }
    void log_del(const string &u){ ofstream f(log_path, ios::app); f << "DEL "<<u<<"\n"; }

    bool cmd_su(const vector<string> &tok){
        if(tok.size() < 2 || tok.size() > 3) return false;
        const string &uid = tok[1];
        auto it = acc.find(uid);
        if(it == acc.end() || !it->second.active) return false;
        if(tok.size() == 3){
            if(it->second.pwd != tok[2]) return false;
            stack.push_back(Session{uid, ""}); return true;
        } else {
            // omit password only if current priv > target priv
            if(current_priv() > it->second.priv){ stack.push_back(Session{uid, ""}); return true; }
            return false;
        }
    }

    bool cmd_logout(const vector<string> &tok){
        if(tok.size()!=1) return false;
        if(stack.empty()) return false;
        stack.pop_back(); return true;
    }

    bool cmd_register(const vector<string> &tok){
        if(tok.size()!=4) return false;
        string uid=tok[1], pwd=tok[2], name=tok[3];
        if(!valid_userid(uid) || !valid_password(pwd) || !valid_username(name)) return false;
        if(acc.count(uid) && acc[uid].active) return false;
        Account a; a.uid=uid; a.pwd=pwd; a.name=name; a.priv=1; a.active=true; acc[uid]=a; log_add(a); return true;
    }

    bool cmd_passwd(const vector<string> &tok){
        if(tok.size()!=3 && tok.size()!=4) return false;
        if(current_priv() < 1) return false;
        string uid = tok[1];
        auto it = acc.find(uid); if(it==acc.end() || !it->second.active) return false;
        if(tok.size()==3){
            // omit current password only if current is super admin
            if(current_priv() != 7) return false;
            string np = tok[2]; if(!valid_password(np)) return false; it->second.pwd = np; log_pwd(uid, np); return true;
        } else {
            string cp = tok[2], np = tok[3];
            if(!valid_password(np)) return false;
            if(it->second.pwd != cp) return false; it->second.pwd = np; log_pwd(uid, np); return true;
        }
    }

    bool cmd_useradd(const vector<string> &tok){
        if(tok.size()!=5) return false;
        if(current_priv() < 3) return false;
        string uid=tok[1], pwd=tok[2], privs=tok[3], name=tok[4];
        if(!valid_userid(uid) || !valid_password(pwd) || !valid_priv_str(privs) || !valid_username(name)) return false;
        int p = stoi(privs);
        if(!(p==1 || p==3 || p==7)) return false;
        if(p >= current_priv()) return false;
        if(acc.count(uid) && acc[uid].active) return false;
        Account a; a.uid=uid; a.pwd=pwd; a.name=name; a.priv=p; a.active=true; acc[uid]=a; log_add(a); return true;
    }
    Session* cur_session(){ return stack.empty()? nullptr : &stack.back(); }
    Book* get_book(const string &isbn){ auto it = books.find(isbn); if(it==books.end()) return nullptr; return &it->second; }
    static void print_book(const Book &b){ cout << b.isbn << '\t' << b.name << '\t' << b.author << '\t' << b.keyword << '\t' << fixed << setprecision(2) << (b.price_cents/100) + (b.price_cents%100)/100.0 << '\t' << b.stock << '\n'; }

    bool cmd_select(const vector<string> &tok){
        if(tok.size()!=2) return false;
        if(current_priv() < 3) return false;
        string isbn = tok[1]; if(!valid_isbn(isbn) || isbn.empty()) return false;
        Book *b = get_book(isbn);
        if(!b){ Book nb; nb.isbn=isbn; books[isbn]=nb; blog_new(isbn); }
        auto *cs = cur_session(); if(!cs) return false; cs->selected = isbn; return true;
    }

    bool cmd_modify(const vector<string> &tok){
        if(current_priv() < 3) return false;
        auto *cs = cur_session(); if(!cs) return false; if(cs->selected.empty()) return false;
        if(tok.size()<2) return false;
        bool seen_isbn=false, seen_name=false, seen_author=false, seen_keyword=false, seen_price=false;
        string new_isbn = cs->selected;
        string name = books[cs->selected].name;
        string author = books[cs->selected].author;
        string keyword = books[cs->selected].keyword;
        long long price = books[cs->selected].price_cents;
        for(size_t i=1;i<tok.size();++i){ const string &p = tok[i];
            if(p.rfind("-ISBN=",0)==0){ if(seen_isbn) return false; seen_isbn=true; string v=p.substr(6); if(!valid_isbn(v) || v.empty()) return false; if(v==cs->selected) return false; if(books.count(v)) return false; new_isbn=v; }
            else if(p.rfind("-name=",0)==0){ if(seen_name) return false; seen_name=true; string v=p.substr(6); if(v.size()<2 || v.front()!='"' || v.back()!='"') return false; v=v.substr(1,v.size()-2); if(v.empty() || !valid_bookfield_60(v)) return false; name=v; }
            else if(p.rfind("-author=",0)==0){ if(seen_author) return false; seen_author=true; string v=p.substr(8); if(v.size()<2 || v.front()!='"' || v.back()!='"') return false; v=v.substr(1,v.size()-2); if(v.empty() || !valid_bookfield_60(v)) return false; author=v; }
            else if(p.rfind("-keyword=",0)==0){ if(seen_keyword) return false; seen_keyword=true; string v=p.substr(9); if(v.size()<2 || v.front()!='"' || v.back()!='"') return false; v=v.substr(1,v.size()-2); if(v.empty() || !valid_bookfield_60(v)) return false; vector<string> segs; if(!split_keyword_segments(v,segs)) return false; if(has_duplicate_segments(segs)) return false; keyword=v; }
            else if(p.rfind("-price=",0)==0){ if(seen_price) return false; seen_price=true; string v=p.substr(7); long long c; if(!parse_cents(v,c)) return false; price=c; }
            else return false;
        }
        // apply changes
        if(new_isbn != cs->selected){
            blog_chg(cs->selected, new_isbn);
            Book nb = books[cs->selected]; books.erase(cs->selected); nb.isbn = new_isbn; books[new_isbn]=nb; cs->selected=new_isbn;
        }
        Book &b = books[cs->selected]; b.name = name; b.author = author; b.keyword = keyword; b.price_cents = price; blog_set(b); return true;
    }

    bool cmd_import(const vector<string> &tok){
        if(tok.size()!=3) return false; if(current_priv()<3) return false; auto *cs=cur_session(); if(!cs) return false; if(cs->selected.empty()) return false; long long qty, cost; if(!parse_positive_int(tok[1], qty)) return false; if(!parse_cents(tok[2], cost)) return false; if(cost<=0) return false; Book &b = books[cs->selected]; b.stock += qty; blog_stock(cs->selected, qty, cost); finance.push_back(-cost); return true; }

    bool cmd_buy(const vector<string> &tok){
        if(tok.size()!=3) return false; if(current_priv()<1) return false; string isbn=tok[1]; long long qty; if(!parse_positive_int(tok[2], qty)) return false; Book *b = get_book(isbn); if(!b) return false; if(b->stock < qty) return false; b->stock -= qty; blog_buy(isbn, qty, b->price_cents); long long total = b->price_cents * qty; finance.push_back(total); cout << fixed << setprecision(2) << (total/100) + (total%100)/100.0 << "\n"; return true; }

    bool cmd_show(const vector<string> &tok){
        // finance branch
        if(tok.size()>=2 && tok[1]=="finance"){
            if(current_priv()!=7) return false;
            if(tok.size()==2){
                long long inc=0, exp=0; for(long long v: finance){ if(v>=0) inc+=v; else exp+=-v; }
                cout << "+ " << fixed << setprecision(2) << (inc/100) + (inc%100)/100.0 << " - " << (exp/100) + (exp%100)/100.0 << "\n"; return true;
            } else if(tok.size()==3){
                long long cnt; if(!parse_positive_int(tok[2], cnt)) return false; if(cnt==0){ cout << '\n'; return true; } if((size_t)cnt>finance.size()) return false; long long inc=0, exp=0; for(size_t i=finance.size()-cnt;i<finance.size();++i){ long long v=finance[i]; if(v>=0) inc+=v; else exp+=-v; } cout << "+ " << fixed << setprecision(2) << (inc/100) + (inc%100)/100.0 << " - " << (exp/100) + (exp%100)/100.0 << "\n"; return true;
            } else return false;
        }
        // book show
        if(tok.size()==1){
            vector<string> ids; ids.reserve(books.size()); for(auto &kv: books) ids.push_back(kv.first); sort(ids.begin(), ids.end());
            if(ids.empty()){ cout << '\n'; return true; }
            for(auto &id: ids) print_book(books[id]); return true;
        }
        if(tok.size()!=2) return false; string opt = tok[1];
        vector<string> ids; ids.reserve(books.size());
        if(opt.rfind("-ISBN=",0)==0){ string v=opt.substr(6); if(v.empty()) return false; for(auto &kv: books) if(kv.first==v) ids.push_back(kv.first);
        } else if(opt.rfind("-name=",0)==0){ string v=opt.substr(6); if(v.size()<2||v.front()!='"'||v.back()!='"') return false; v=v.substr(1,v.size()-2); if(v.empty()||!valid_bookfield_60(v)) return false; for(auto &kv: books) if(kv.second.name==v) ids.push_back(kv.first);
        } else if(opt.rfind("-author=",0)==0){ string v=opt.substr(8); if(v.size()<2||v.front()!='"'||v.back()!='"') return false; v=v.substr(1,v.size()-2); if(v.empty()||!valid_bookfield_60(v)) return false; for(auto &kv: books) if(kv.second.author==v) ids.push_back(kv.first);
        } else if(opt.rfind("-keyword=",0)==0){ string v=opt.substr(9); if(v.size()<2||v.front()!='"'||v.back()!='"') return false; v=v.substr(1,v.size()-2); if(v.empty()||!valid_bookfield_60(v)) return false; if(v.find('|')!=string::npos) return false; for(auto &kv: books){ vector<string> segs; if(kv.second.keyword.empty()) continue; if(!split_keyword_segments(kv.second.keyword, segs)) continue; for(auto &s: segs){ if(s==v){ ids.push_back(kv.first); break; } } }
        } else return false;
        sort(ids.begin(), ids.end());
        if(ids.empty()){ cout << '\n'; return true; }
        for(auto &id: ids) print_book(books[id]); return true;
    }


    bool cmd_delete(const vector<string> &tok){
        if(tok.size()!=2) return false;
        if(current_priv() != 7) return false;
        string uid=tok[1];
        auto it = acc.find(uid); if(it==acc.end() || !it->second.active) return false;
        // cannot delete if logged in
        for(const auto &s: stack) if(s.uid==uid) return false;
        it->second.active = false; log_del(uid); return true;
    }
};

static vector<string> tokenize(const string &line){
    vector<string> out; string cur; bool in_quote=false; // no quotes used in account commands, but keep simple
    for(size_t i=0;i<line.size();++i){ char c=line[i];
        if(c==' ' || c=='\t' || c=='\r' || c=='\n'){
            if(!cur.empty()){ out.push_back(cur); cur.clear(); }
            continue;
        } else {
            cur.push_back(c);
        }
    }
    if(!cur.empty()) out.push_back(cur);
    return out;
}

int main(){
    ios::sync_with_stdio(false); cin.tie(nullptr);

    Store store; store.ensure_init();

    string line; int line_no = 0;
    while(true){
        if(!std::getline(cin, line)) break; ++line_no;
        // trim spaces: empty lines are legal and no output
        bool all_space=true; for(char c: line){ if(!(c==' '||c=='\t'||c=='\r'||c=='\n')){ all_space=false; break; } }
        if(all_space) continue;
        auto tok = tokenize(line);
        if(tok.empty()) continue;
        const string &cmd = tok[0];
        bool ok=false;
        if(cmd=="quit" || cmd=="exit"){ break; }
        else if(cmd=="su") ok = store.cmd_su(tok);
        else if(cmd=="logout") ok = store.cmd_logout(tok);
        else if(cmd=="register") ok = store.cmd_register(tok);
        else if(cmd=="passwd") ok = store.cmd_passwd(tok);
        else if(cmd=="useradd") ok = store.cmd_useradd(tok);
        else if(cmd=="delete") ok = store.cmd_delete(tok);
        else if(cmd=="select") ok = store.cmd_select(tok);
        else if(cmd=="modify") ok = store.cmd_modify(tok);
        else if(cmd=="import") ok = store.cmd_import(tok);
        else if(cmd=="show") ok = store.cmd_show(tok);
        else if(cmd=="buy") ok = store.cmd_buy(tok);
        else {
            // unsupported command: invalid
            ok = false;
        }
        if(!ok){ cout << "Invalid\n"; }
    }
    return 0;
}

