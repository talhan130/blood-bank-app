#include <iostream>
#include <string>
#include <fstream>
#include <iomanip>
#include <sstream>
using namespace std;
const int MAX=100;
const string groups[8]={"A+","A-","B+","B-","AB+","AB-","O+","O-"};
struct Donor {int id,age,g; string name,phone,city;};
struct Request {string patient; int g,units;};
Donor donors[MAX]; int n=0,nextId=1,stock[8]={};
Request requests[MAX]; int frontQ=0,rearQ=0;
int appointments[MAX],af=0,ar=0,ac=0;
string actions[MAX]; int top=-1;
struct History {string text; History* next;}; History* head=nullptr;
struct Tree {int g; Tree *left,*right;};
int number(string prompt,int lo,int hi){
 while(true){cout<<prompt; string s; if(!getline(cin,s)) exit(0); istringstream in(s); int x; char c;
 if(in>>x && !(in>>c) && x>=lo && x<=hi)return x; cout<<"Invalid input.\n";}
}
string line(string prompt){string s; do{cout<<prompt;if(!getline(cin,s))exit(0);}while(s.empty());return s;}
int group(){for(int i=0;i<8;i++)cout<<i+1<<":"<<groups[i]<<" ";cout<<"\n";return number("Group: ",1,8)-1;}
// Lab 5: brute force pattern matching, O(S*R).
int pattern(string t,string p){for(int k=0;k+(int)p.size()<=(int)t.size();k++){int j=0;while(j<(int)p.size()&&t[k+j]==p[j])j++;if(j==(int)p.size())return k;}return -1;}
// Lab 6 and 10: linear and recursive binary search; IDs remain sorted.
int linear(int id){for(int i=0;i<n;i++)if(donors[i].id==id)return i;return -1;}
int binary(int id,int l,int r){if(l>r)return -1;int m=l+(r-l)/2;if(donors[m].id==id)return m;return id<donors[m].id?binary(id,l,m-1):binary(id,m+1,r);}
void show(Donor d){cout<<d.id<<" | "<<d.name<<" | "<<groups[d.g]<<" | "<<d.age<<" | "<<d.phone<<" | "<<d.city<<"\n";}
// Lab 7: array stack, LIFO. Pop dismisses a notification, not a transaction.
void push(string s){if(top==MAX-1){cout<<"Action stack overflow\n";return;}actions[++top]=s;}
void pop(){if(top<0)cout<<"Stack underflow\n";else cout<<"Dismissed: "<<actions[top--]<<"\n";}
// Lab 9: linked list, insert front, traverse, release.
void history(string s){head=new History{s,head};}
void showHistory(){int count=0;for(History* p=head;p;p=p->next){cout<<p->text<<"\n";count++;}cout<<"Records: "<<count<<"\n";}
// Lab 11: binary tree with recursive traversals.
Tree* build(int l,int r){if(l>r)return nullptr;int m=(l+r)/2;return new Tree{m,build(l,m-1),build(m+1,r)};}
void traverse(Tree* p,int order){if(!p)return;if(order==1)cout<<groups[p->g]<<" ";traverse(p->left,order);if(order==2)cout<<groups[p->g]<<" ";traverse(p->right,order);if(order==3)cout<<groups[p->g]<<" ";}
int nodes(Tree* p){return p?1+nodes(p->left)+nodes(p->right):0;}
int leaves(Tree* p){if(!p)return 0;if(!p->left&&!p->right)return 1;return leaves(p->left)+leaves(p->right);}
int height(Tree* p){if(!p)return 0;int a=height(p->left),b=height(p->right);return 1+(a>b?a:b);}
void freeTree(Tree* p){if(p){freeTree(p->left);freeTree(p->right);delete p;}}
int total(int i){return i==8?0:stock[i]+total(i+1);}
void save(){ofstream f("records.txt");f<<n<<" "<<nextId<<"\n";for(int i=0;i<n;i++){Donor d=donors[i];f<<d.id<<" "<<d.age<<" "<<d.g<<" "<<quoted(d.name)<<" "<<quoted(d.phone)<<" "<<quoted(d.city)<<"\n";}for(int x:stock)f<<x<<" ";f<<"\n"<<rearQ-frontQ<<"\n";for(int i=frontQ;i<rearQ;i++)f<<quoted(requests[i].patient)<<" "<<requests[i].g<<" "<<requests[i].units<<"\n";f<<ac<<"\n";for(int i=0;i<ac;i++)f<<appointments[(af+i)%MAX]<<" ";f<<"\n";int count=0;for(History*p=head;p;p=p->next)count++;f<<count<<"\n";for(History*p=head;p;p=p->next)f<<quoted(p->text)<<"\n";if(!f)cout<<"Save failed\n";}
void load(){ifstream f("records.txt");if(!f)return;int count;if(!(f>>n>>nextId)||n<0||n>MAX){n=0;nextId=1;return;}for(int i=0;i<n;i++){Donor&d=donors[i];if(!(f>>d.id>>d.age>>d.g>>quoted(d.name)>>quoted(d.phone)>>quoted(d.city))||d.g<0||d.g>7){n=0;return;}}for(int&i:stock)f>>i;if(!(f>>count)||count<0||count>MAX)return;for(int i=0;i<count;i++){Request r;if(!(f>>quoted(r.patient)>>r.g>>r.units)||r.g<0||r.g>7||r.units<1)return;requests[rearQ++]=r;}if(!(f>>count)||count<0||count>MAX)return;for(int i=0;i<count;i++){int id;if(!(f>>id))return;appointments[ar]=id;ar=(ar+1)%MAX;ac++;}if(!(f>>count)||count<0)return;History** tail=&head;for(int i=0;i<count;i++){string s;if(!(f>>quoted(s)))break;*tail=new History{s,nullptr};tail=&(*tail)->next;}}
int main(){load();while(true){
cout<<"\n========== BLOOD BANK | ELE213 ==========\n1 Register donor\n2 List donors\n3 Edit donor name\n4 Delete donor\n5 Search donors\n6 Add stock\n7 Inventory and statistics\n8 Request blood\n9 Process next request\n10 Appointment enqueue\n11 Appointment dequeue\n12 Donation history\n13 Recent actions stack\n14 Dismiss action\n15 Tree traversals\n16 Queue display\n17 Record donation\n0 Save and exit\n";
int c=number("Choice: ",0,17);
if(c==0){save();break;}
if(c==1){if(n==MAX){cout<<"Array full\n";continue;}Donor d;d.id=nextId++;d.name=line("Name: ");d.age=number("Age: ",18,65);d.g=group();d.phone=line("Phone: ");d.city=line("City: ");donors[n++]=d;push("Registered "+d.name);}
if(c==2){for(int i=0;i<n;i++)show(donors[i]);}
if(c==3||c==4||c==17){int i=linear(number("Donor ID: ",1,1000000000));if(i<0){cout<<"Not found\n";continue;}if(c==3){// Lab 3: string insertion, deletion, replacement.
string& s=donors[i].name;int op=number("1 Insert 2 Delete 3 Replace: ",1,3);int pos=number("Position (zero based): ",0,(int)s.size());string updated=s;if(op==1)updated.insert(pos,line("Text: "));else{int len=number("Length: ",0,(int)s.size()-pos);if(op==2)updated.erase(pos,len);else updated.replace(pos,len,line("Replacement: "));}if(!updated.empty()){s=updated;push("Edited donor");}else cout<<"Name cannot be empty\n";
}else if(c==4){// Lab 4: deletion by shifting.
for(int j=i;j<n-1;j++)donors[j]=donors[j+1];n--;push("Deleted donor");
}else{int g=donors[i].g;if(stock[g]>=1000000){cout<<"Stock full\n";continue;}stock[g]++;history("Donation: "+donors[i].name+" "+groups[g]);push("Recorded donation");}}
if(c==5){int mode=number("1 Linear ID 2 Binary ID 3 Name pattern 4 Blood group: ",1,4);if(mode<=2){int id=number("ID: ",1,1000000000);int i=mode==1?linear(id):binary(id,0,n-1);if(i<0)cout<<"Not found\n";else show(donors[i]);}else if(mode==3){string p=line("Pattern (case sensitive): ");bool found=false;for(int i=0;i<n;i++){int k=pattern(donors[i].name,p);if(k>=0){show(donors[i]);cout<<"Pattern found at index "<<k<<"\n";found=true;}}if(!found)cout<<"Not found\n";}else{int g=group();for(int i=0;i<n;i++)if(donors[i].g==g)show(donors[i]);}}
if(c==6){int g=group();if(stock[g]==1000000){cout<<"Stock full\n";continue;}stock[g]+=number("Units: ",1,1000000-stock[g]);push("Added stock");}
if(c==7){int m=0;for(int i=0;i<8;i++){cout<<groups[i]<<": "<<stock[i]<<"\n";if(stock[i]>stock[m])m=i;}cout<<"Total: "<<total(0)<<" | Maximum: "<<groups[m]<<" ("<<stock[m]<<")\n";}
if(c==8){// Lab 8: linear FIFO queue.
if(rearQ==MAX){cout<<"Queue overflow\n";continue;}Request r;r.patient=line("Patient: ");r.g=group();r.units=number("Units: ",1,20);requests[rearQ++]=r;push("Queued request");}
if(c==9){if(frontQ==rearQ){cout<<"Queue underflow\n";continue;}Request r=requests[frontQ];if(stock[r.g]<r.units){cout<<"Insufficient exact-group stock; request retained\n";continue;}stock[r.g]-=r.units;frontQ++;if(frontQ==rearQ)frontQ=rearQ=0;history("Fulfilled: "+r.patient+" "+groups[r.g]);push("Processed request");}
if(c==10){// Lab 8: circular queue with count and wrap-around.
if(ac==MAX){cout<<"Appointment overflow\n";continue;}int id=number("Donor ID: ",1,1000000000);if(linear(id)<0){cout<<"Not found\n";continue;}appointments[ar]=id;ar=(ar+1)%MAX;ac++;push("Appointment booked");}
if(c==11){if(!ac)cout<<"Appointment underflow\n";else{cout<<"Served donor ID "<<appointments[af]<<"\n";af=(af+1)%MAX;ac--;}}
if(c==12)showHistory();
if(c==13){if(top<0)cout<<"Stack empty\n";else{cout<<"Peek: "<<actions[top]<<"\n";for(int i=top;i>=0;i--)cout<<actions[i]<<"\n";}}
if(c==14)pop();
if(c==15){Tree* root=build(0,7);for(int i=1;i<=3;i++){cout<<(i==1?"Preorder: ":i==2?"Inorder: ":"Postorder: ");traverse(root,i);cout<<"\n";}cout<<"Nodes: "<<nodes(root)<<" Leaves: "<<leaves(root)<<" Height: "<<height(root)<<"\n";freeTree(root);}
if(c==16){if(frontQ==rearQ)cout<<"No requests\n";else cout<<"Front: "<<requests[frontQ].patient<<"\n";for(int i=frontQ;i<rearQ;i++)cout<<requests[i].patient<<" "<<groups[requests[i].g]<<" "<<requests[i].units<<"\n";if(ac)cout<<"Next appointment: "<<appointments[af]<<"\n";for(int i=0;i<ac;i++)cout<<"Appointment ID "<<appointments[(af+i)%MAX]<<"\n";}
save();
}while(head){History*p=head;head=head->next;delete p;}return 0;}
