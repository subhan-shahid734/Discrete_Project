#include <iostream>
#include <string>
using namespace std;

// Expression tree node. next is only used for memory cleanup.
struct Node
{

    char op;

    Node *left, *right, *next;

}
;

Node* allocated = nullptr;

Node* makeNode(char op, Node* l = nullptr, Node* r = nullptr)
{

    Node* p = new Node{op, l, r, allocated};

    allocated = p;

    return p;

}

// Every allocated node is deleted exactly once, even if shared.
void clearNodes()
{

    while (allocated != nullptr)
    {

        Node* p = allocated;

        allocated = allocated->next;

        delete p;

    }

}

bool letter(char c)
{

    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');

}

bool digit(char c)
{

    return c >= '0' && c <= '9';

}

bool variable(char c)
{

    return letter(c) && c != 'T' && c != 'F';

}

struct Variables
{

    char names[52];

    int count = 0;

    void add(char c)
    {

        for (int i = 0; i < count; i++)
        if (names[i] == c) return;

        names[count++] = c;

    }

}
;

// Convert ASCII and UTF-8 operators to single internal characters.
string tokenize(const string& s, Variables& vars, int& count)
{

    string out;

    count = 0;

    for (size_t i = 0; i < s.size();)
    {

        char c = s[i];

        if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
        {

            i++;

            continue;
        }

        if (letter(c))
        {

            size_t start = i++;

            while (i < s.size() && (letter(s[i]) || digit(s[i]) || s[i] == '_')) i++;

            if (i - start != 1)

            throw string("variable \"") + s.substr(start, i-start) + "\" is longer than 1 character.";

            if (variable(c))
            vars.add(c);

            out += c;

        }

        else if (c == '(' || c == ')')
        {
        out += c;

        i++;
        continue;

        }
        else if (s.compare(i,3,"<->") == 0 || s.compare(i,3,"\xE2\x86\x94") == 0)
        {

            out += '=';

            i += 3;

        }

        else if (s.compare(i,2,"->") == 0)
        {

            out += '>';

            i += 2;

        }

        else if (s.compare(i,3,"\xE2\x86\x92") == 0)
        {

            out += '>';

            i += 3;

        }
        else if (s.compare(i,2,"\xC2\xAC") == 0)
        {

            out += '!';

            i += 2;

        }

        else if (s.compare(i,3,"\xE2\x88\xA7") == 0)
        {

            out += '&';

            i += 3;

        }

        else if (s.compare(i,3,"\xE2\x88\xA8") == 0)
        {

            out += '|';

            i += 3;

        }

        else if (c == '!' || c == '&' || c == '|')
        {

            out += c;

            i++;

        }

        else throw string("unknown symbol at byte ") + to_string(i+1) + ".";

        count++;

    }

    return out;

}

// Recursive parser: NOT, AND, OR, implication, biconditional.
class Parser
{

    string s;

    size_t pos = 0;

    char current()
    {
        return pos < s.size() ? s[pos] : '\0';
    }

    Node* parseNot()
    {

        char c = current();

        if (c == '!')
        {
            pos++;
            return makeNode('!', parseNot());
        }

        if (c == '(')
        {

            pos++;

            Node* p = parseIff();

            if (current() != ')') throw string("missing closing parenthesis.");

            pos++;

            return p;

        }

        if (letter(c))
        {
            pos++;
            return makeNode(c);
        }

        throw string("missing operand or unexpected operator/parenthesis.");

    }

    Node* parseAnd()
    {

        Node* p = parseNot();

        while (current() == '&')
        {

            pos++;

            p = makeNode('&', p, parseNot());
        }

        return p;

    }

    Node* parseOr()
    {

        Node* p = parseAnd();

        while (current() == '|')
        {

            pos++;

            p = makeNode('|', p, parseAnd());
        }

        return p;

    }

    Node* parseImp()
    {

        Node* p = parseOr();

        if (current() == '>')
        {

            pos++;

            p = makeNode('>', p, parseImp());
        }

        return p;

    }

    Node* parseIff()
    {

        Node* p = parseImp();

        while (current() == '=')
        {

            pos++;

            p = makeNode('=', p, parseImp());
        }

        return p;

    }

    public:
    Parser(const string& input) : s(input)
    {
    }

    Node* parse()
    {

        Node* p = parseIff();

        if (pos != s.size())
        {

            if (current() == ')') throw string("unbalanced parentheses.");

            throw string("missing operator or malformed equation.");

        }

        return p;

    }

}
;

Node* readExpression(const string& input, Variables& vars, bool partA)
{

    int tokens;

    string s = tokenize(input, vars, tokens);

    if (partA)
    {

        if (vars.count > 4) throw string("more than 4 distinct variables.");

        if (tokens < 10) throw string("equation has ") + to_string(tokens) + " tokens (minimum is 10).";

        if (tokens > 20) throw string("equation has ") + to_string(tokens) + " tokens (maximum is 20).";

    }

    Parser parser(s);

    return parser.parse();

}

string show(Node* p)
{

    if (!p->left) return string(1,p->op);

    if (p->op == '!') return "!" + show(p->left);

    string op = string(1,p->op);

    if (p->op == '>') op = "->";

    if (p->op == '=') op = "<->";

    return "(" + show(p->left) + " " + op + " " + show(p->right) + ")";

}

bool same(Node* a, Node* b)
{

    if (!a || !b) return a == b;

    return a->op == b->op && same(a->left,b->left) && same(a->right,b->right);

}

bool complement(Node* a, Node* b)
{

    return (a->op == '!' && same(a->left,b)) || (b->op == '!' && same(b->left,a));

}

bool evaluate(Node* p, bool values[])
{

    if (p->op == 'T') return true;

    if (p->op == 'F') return false;

    if (variable(p->op)) return values[(unsigned char)p->op];

    if (p->op == '!') return !evaluate(p->left,values);

    bool a = evaluate(p->left,values), b = evaluate(p->right,values);

    if (p->op == '&') return a && b;

    if (p->op == '|') return a || b;

    if (p->op == '>') return !a || b;

    return a == b;

}

// Measures used to prevent cyclic simplification.
int sizeOf(Node* p)
{

    return p ? 1 + sizeOf(p->left) + sizeOf(p->right) : 0;

}

int binaries(Node* p)
{

    return p ? (p->right != nullptr) + binaries(p->left) + binaries(p->right) : 0;

}

int negWeight(Node* p)
{

    if (!p) return 0;

    return (p->op == '!' ? binaries(p->left) : 0) + negWeight(p->left) + negWeight(p->right);

}

string key(Node* p)
{

    return p ? string(1,p->op) + key(p->left) + key(p->right) : "";

}

bool improves(Node* old, Node* next)
{

    if (negWeight(old) != negWeight(next)) return negWeight(next) < negWeight(old);

    if (sizeOf(old) != sizeOf(next)) return sizeOf(next) < sizeOf(old);

    return key(next) < key(old);

}

const char* laws[] = {"", "Identity", "Domination", "Idempotent", "Double Negation",
"Negation (Complement)", "Commutative", "Associative", "Distributive", "De Morgan's",
"Absorption", "Conditional", "Biconditional", "Contrapositive", "Negation of Constant"};

// Apply a law to one subtree; unchanged nodes are never modified.
Node* localLaw(Node* p, int rule)
{

    char op = p->op;

    Node *a = p->left, *b = p->right;

    bool binary = op == '&' || op == '|';

    char other = op == '&' ? '|' : '&';

    if (rule == 1 && binary)
    {

        char c = op == '&' ? 'T' : 'F';

        if (a->op == c) return b;

        if (b->op == c) return a;

    }

    if (rule == 2 && binary)
    {

        char c = op == '&' ? 'F' : 'T';

        if (a->op == c || b->op == c) return makeNode(c);

    }

    if (rule == 3 && binary && same(a,b)) return a;

    if (rule == 4 && op == '!' && a->op == '!') return a->left;

    if (rule == 5 && binary && complement(a,b)) return makeNode(op == '&' ? 'F' : 'T');

    if (rule == 6 && binary && key(b) < key(a)) return makeNode(op,b,a);

    if (rule == 7 && binary)
    {

        if (a->op == op)
        {

            Node* q = makeNode(op,a->left,makeNode(op,a->right,b));

            if (improves(p,q)) return q;

        }

        if (b->op == op)
        {

            Node* q = makeNode(op,makeNode(op,a,b->left),b->right);

            if (improves(p,q)) return q;

        }

    }

    // Distributive law in the factoring direction.
    if (rule == 8 && binary && a->op == other && b->op == other)
    {

        Node* x[2] = {a->left,a->right};

        Node* y[2] = {b->left,b->right};

        for (int i=0;i<2;i++) for (int j=0;j<2;j++)
        if (same(x[i],y[j])) return makeNode(other,x[i],makeNode(op,x[1-i],y[1-j]));

    }

    if (rule == 9 && op == '!' && (a->op == '&' || a->op == '|'))
    return makeNode(a->op == '&' ? '|' : '&',makeNode('!',a->left),makeNode('!',a->right));

    if (rule == 10 && binary)
    {

        if (b->op == other && (same(a,b->left) || same(a,b->right))) return a;

        if (a->op == other && (same(b,a->left) || same(b,a->right))) return b;

    }

    if (rule == 11 && op == '>') return makeNode('|',makeNode('!',a),b);

    if (rule == 12 && op == '=') return makeNode('&',makeNode('>',a,b),makeNode('>',b,a));

    if (rule == 13 && op == '>') return makeNode('>',makeNode('!',b),makeNode('!',a));

    if (rule == 14 && op == '!' && (a->op == 'T' || a->op == 'F'))
    return makeNode(a->op == 'T' ? 'F' : 'T');

    return p;

}

// Search for one decreasing rewrite in the entire tree.
Node* rewrite(Node* p, int rule)
{

    if (!p) return p;

    Node* q = localLaw(p,rule);

    if (q != p && improves(p,q)) return q;

    Node* l = rewrite(p->left,rule);

    if (l != p->left) return makeNode(p->op,l,p->right);

    Node* r = rewrite(p->right,rule);

    if (r != p->right) return makeNode(p->op,p->left,r);

    return p;

}

// Locate one innermost implication or biconditional.
Node* findArrow(Node* p)
{

    if (!p) return nullptr;

    Node* q = findArrow(p->left);

    if (q) return q;

    q = findArrow(p->right);

    if (q) return q;

    return (p->op == '>' || p->op == '=') ? p : nullptr;

}

// Replace just one occurrence, not every shared node.
Node* replaceOne(Node* p, Node* target, Node* replacement, bool& done)
{

    if (!p || done) return p;

    if (p == target)
    {
        done = true;
        return replacement;
    }

    Node* l = replaceOne(p->left,target,replacement,done);

    Node* r = replaceOne(p->right,target,replacement,done);

    if (l == p->left && r == p->right) return p;

    return makeNode(p->op,l,r);

}

void printStep(Node* root, int rule, int& step)
{

    cout << "Step " << step++ << ": " << show(root) << " [" << laws[rule] << " Law]\n";

}

void replaceStep(Node*& root, Node*& target, Node* replacement, int rule, int& step)
{

    bool done = false;

    root = replaceOne(root,target,replacement,done);

    target = replacement;

    printStep(root,rule,step);

}

// Forward distribution is useful when it exposes a complement.
// The three-step sequence is guaranteed to shrink the expression.
Node* findExpansion(Node* p)
{

    if (!p) return nullptr;

    if (p->op == '&' || p->op == '|')
    {

        char other = p->op == '&' ? '|' : '&';

        if (p->right->op == other &&
        (complement(p->left,p->right->left) || complement(p->left,p->right->right))) return p;

        if (p->left->op == other &&
        (complement(p->right,p->left->left) || complement(p->right,p->left->right))) return p;

    }

    Node* q = findExpansion(p->left);

    return q ? q : findExpansion(p->right);

}

void expandAndReduce(Node*& root, Node* p, int& step)
{

    char op = p->op, other = op == '&' ? '|' : '&';

    Node *a = p->left, *b = p->right;

    bool right = b->op == other &&
    (complement(a,b->left) || complement(a,b->right));

    if (!right)
    {

        replaceStep(root,p,makeNode(op,b,a),6,step);

        a = p->left;
        b = p->right;

    }

    bool first = complement(a,b->left);

    Node* x = makeNode(op,a,b->left);

    Node* y = makeNode(op,a,b->right);

    replaceStep(root,p,makeNode(other,x,y),8,step);

    Node* c = makeNode(op == '&' ? 'F' : 'T');

    replaceStep(root,p,first ? makeNode(other,c,y) : makeNode(other,x,c),5,step);

    replaceStep(root,p,first ? y : x,1,step);

}

Node* simplify(Node* root)
{

    int step = 1;

    // Eliminate arrows first. Contrapositive is used only when both
    // operands are negated; each double negation gets its own step.
    while (Node* p = findArrow(root))
    {

        if (p->op == '=')
        {

            replaceStep(root,p,localLaw(p,12),12,step);

        }
        else
        {

            if (p->left->op == '!' && p->right->op == '!')
            {

                replaceStep(root,p,localLaw(p,13),13,step);

                replaceStep(root,p,makeNode('>',p->left->left->left,p->right),4,step);

                replaceStep(root,p,makeNode('>',p->left,p->right->left->left),4,step);

            }

            replaceStep(root,p,localLaw(p,11),11,step);

        }

    }

    int priority[] = {1,2,3,4,5,14,10,9,8,7,6};

    while (true)
    {

        bool changed = false;

        for (int i=0;i<11;i++)
        {

            Node* q = rewrite(root,priority[i]);

            if (q != root)
            {

                root = q;

                printStep(root,priority[i],step);

                changed = true;

                break;

            }

        }

        if (!changed)
        {

            Node* p = findExpansion(root);

            if (!p) break;

            expandAndReduce(root,p,step);

        }

    }

    if (step == 1) cout << "No simplification law applies in the chosen directions.\n";

    return root;

}

char tf(bool b)
{
    return b ? 'T' : 'F';
}

void assign(Variables& v, unsigned long long row, bool values[])
{

    for (int i=0;i<v.count;i++)
    values[(unsigned char)v.names[i]] = ((row >> (v.count-1-i)) & 1ULL) == 0;

}

void header(Variables& v)
{

    for (int i=0;i<v.count;i++) cout << v.names[i] << '\t';

}

void printValues(Variables& v, bool values[])
{

    for (int i=0;i<v.count;i++) cout << tf(values[(unsigned char)v.names[i]]) << '\t';

}

void partA()
{

    Variables vars;

    string input;

    cout << "Enter equation: ";

    if (!getline(cin,input)) return;

    try
    {

        Node* original = readExpression(input,vars,true);

        cout << "Original: " << input << '\n';

        Node* final = simplify(original);

        cout << "Final: " << show(final) << "\n\n";

        bool values[128] = {}, equal = true;

        header(vars);
        cout << "Original\tSimplified\n";

        for (unsigned long long row=0;row<(1ULL<<vars.count);row++)
        {

            assign(vars,row,values);

            bool a = evaluate(original,values), b = evaluate(final,values);

            printValues(vars,values);

            cout << tf(a) << "\t\t" << tf(b) << '\n';

            if (a != b) equal = false;

        }

        cout << "Truth-table check: " << (equal ? "EQUIVALENT" : "NOT EQUIVALENT") << '\n';

    }
    catch (const string& e)
    {
        cout << "Rejected: " << e << '\n';
    }

    clearNodes();

}

// Part B: validity means no row has true premises and false conclusion.
bool allTrue(Node* premises[], int n, bool values[])
{

    for (int i=0;i<n;i++) if (!evaluate(premises[i],values)) return false;

    return true;

}

void inferenceHeader(Variables& v, int n)
{

    header(v);

    for (int i=0;i<n;i++) cout << "P" << i+1 << '\t';

    cout << "Conclusion\tStatus\n";

}

void inferenceRow(Node* premises[], int n, Node* conclusion, Variables& v, bool values[])
{

    printValues(v,values);

    for (int i=0;i<n;i++) cout << tf(evaluate(premises[i],values)) << '\t';

    bool c = evaluate(conclusion,values);

    cout << tf(c) << "\t\t";

    if (allTrue(premises,n,values)) cout << (c ? "Critical Row" : "Counterexample");

    else cout << '-';

    cout << '\n';

}

void runArgument(string input[], int n, const string& result)
{

    Variables vars;

    Node** premises = new Node*[n];

    try
    {

        for (int i=0;i<n;i++) premises[i] = readExpression(input[i],vars,false);

        Node* conclusion = readExpression(result,vars,false);

        for (int i=0;i<n;i++) cout << "P" << i+1 << ": " << input[i] << '\n';

        cout << "Conclusion: " << result << '\n';

        bool values[128] = {};

        unsigned long long rows = 1ULL << vars.count, bad = rows;

        for (unsigned long long row=0;row<rows;row++)
        {

            assign(vars,row,values);

            if (allTrue(premises,n,values) && !evaluate(conclusion,values))
            {
                bad=row;
                break;
            }

        }

        if (bad != rows)
        {

            cout << "Result: False (Invalid)\nCounterexample Row:\n";

            inferenceHeader(vars,n);

            assign(vars,bad,values);

            inferenceRow(premises,n,conclusion,vars,values);

        }
        else
        {

            cout << "Result: Valid\nTruth Table:\n";

            inferenceHeader(vars,n);

            for (unsigned long long row=0;row<rows;row++)
            {

                assign(vars,row,values);

                inferenceRow(premises,n,conclusion,vars,values);

            }

        }

    }
    catch (const string& e)
    {
        cout << "Rejected: " << e << '\n';
    }

    delete[] premises;

    clearNodes();

}

void partB()
{

    cout << "Enter number of premises: ";

    int n;

    if (!(cin >> n))
    {

        if (cin.eof()) return;

        cin.clear();
        string junk;
        getline(cin,junk);

        cout << "Rejected: invalid number of premises.\n";
        return;

    }

    string rest;
    getline(cin,rest);

    if (n <= 0 || rest.find_first_not_of(" \t\r") != string::npos)
    {

        cout << "Rejected: invalid number of premises.\n";
        return;

    }

    string* input = new string[n];

    for (int i=0;i<n;i++)
    {

        cout << "Enter premise " << i+1 << ": ";

        if (!getline(cin,input[i]))
        {
            delete[] input;
            return;
        }

    }

    string conclusion;

    cout << "Enter conclusion: ";

    if (getline(cin,conclusion)) runArgument(input,n,conclusion);

    delete[] input;

}

void testCase(const string& name, string a, string b, string c)
{

    cout << "\n===== " << name << " =====\n";

    string input[2] = {a,b};

    runArgument(input,b.empty() ? 1 : 2,c);

}

void allTests()
{

    testCase("Modus Ponens","p->q","p","q");

    testCase("Modus Tollens","p->q","!q","!p");

    testCase("Hypothetical Syllogism","p->q","q->r","p->r");

    testCase("Disjunctive Syllogism","p|q","!p","q");

    testCase("Addition","p","","p|q");

    testCase("Simplification","p&q","","p");

    testCase("Conjunction","p","q","p&q");

    testCase("Resolution","p|q","!p|r","q|r");

    testCase("Constructive Dilemma","(p->q)&(r->s)","p|r","q|s");

    testCase("Affirming the Consequent","p->q","q","p");

    testCase("Denying the Antecedent","p->q","!p","!q");

    testCase("Additional Argument","p|q","q->r","p|r");

}

int main()
{

    string choice;

    cout << "QUESTION 1 - PROPOSITIONAL LOGIC\n";

    cout << "Operators: ! (NOT), & (AND), | (OR), ->, <->, T, F\n";

    while (true)
    {

        cout << "\n1. Simplification (Part A)\n2. Test Argument (Part B)\n3. All Inference Tests\n0. Exit\nChoice: ";

        if (!getline(cin,choice) || choice == "0") break;

        if (choice == "1") partA();

        else if (choice == "2") partB();

        else if (choice == "3") allTests();

        else cout << "Invalid choice.\n";

    }

    return 0;

}
