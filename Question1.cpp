#include <iostream>
#include <string>
using namespace std;

// Expression tree node. next is only used for memory cleanup.
struct Node {
	char op;
	Node *left, *right, *next;
};
Node* allocated = nullptr;
Node* makeNode(char op, Node* l = nullptr, Node* r = nullptr) {
	Node* p = new Node{ op, l, r, allocated };
	allocated = p;
	return p;
}

// Every allocated node is deleted exactly once, even if shared.
void clearNodes() {
	while (allocated != nullptr) {
		Node* p = allocated;
		allocated = allocated->next;
		delete p;
	}
}
bool letter(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
bool digit(char c) { return c >= '0' && c <= '9'; }
bool variable(char c) { return letter(c) && c != 'T' && c != 'F'; }
struct Variables {
	char names[52];
	int count = 0;
	void add(char c) {
		for (int i = 0; i < count; i++)
			if (names[i] == c) return;
		names[count++] = c;
	}
};

// Convert ASCII and UTF-8 operators to single internal characters.
string tokenize(const string& s, Variables& vars, int& count) {
	string out;
	count = 0;
	const string symbols[] = { "<->", "->", "\xE2\x86\x94", "\xE2\x86\x92",
		"\xC2\xAC", "\xE2\x88\xA7", "\xE2\x88\xA8" };
	const string codes = "=>=>!&|";
	for (size_t i = 0; i < s.size();) {
		char c = s[i];
		if (string(" \t\r\n").find(c) != string::npos) { i++; continue; }
		if (letter(c)) {
			size_t start = i++;
			while (i < s.size() && (letter(s[i]) || digit(s[i]) || s[i] == '_')) i++;
			if (i - start != 1)
				throw string("variable \"") + s.substr(start, i - start) + "\" is longer than 1 character.";
			if (variable(c)) vars.add(c);
			out += c;
		}
		else if (c == '(' || c == ')') { out += c; i++; continue; }
		else if (c == '!' || c == '&' || c == '|') { out += c; i++; }
		else {
			int j = 0;
			while (j < 7 && s.compare(i, symbols[j].size(), symbols[j]) != 0) j++;
			if (j == 7) throw string("unknown symbol at byte ") + to_string(i + 1) + ".";
			out += codes[j];
			i += symbols[j].size();
		}
		count++;
	}
	return out;
}

// Recursive parser using operator precedence.
class Parser {
	string s;
	size_t pos = 0;
	char current() { return pos < s.size() ? s[pos] : '\0'; }
	int priority(char c) {
		if (c == '=') return 1;
		if (c == '>') return 2;
		if (c == '|') return 3;
		if (c == '&') return 4;
		return 0;
	}
	Node* expression(int minPriority = 1) {
		char c = current();
		Node* p;
		if (c == '!') { pos++; p = makeNode('!', expression(5)); }
		else if (c == '(') {
			pos++;
			p = expression();
			if (current() != ')') throw string("missing closing parenthesis.");
			pos++;
		}
		else if (letter(c)) { pos++; p = makeNode(c); }
		else throw string("missing operand or unexpected operator/parenthesis.");
		while (priority(current()) >= minPriority) {
			c = current();
			pos++;
			// Implication associates to the right.
			p = makeNode(c, p, expression(priority(c) + (c != '>')));
		}
		return p;
	}
public:
	Parser(const string& input) : s(input) {}
	Node* parse() {
		Node* p = expression();
		if (pos != s.size()) throw string("unbalanced parentheses or missing operator.");
		return p;
	}
};

// Validate token and variable limits only for Part A.
Node* readExpression(const string& input, Variables& vars, bool partA) {
	int tokens;
	string s = tokenize(input, vars, tokens);
	if (partA) {
		if (vars.count > 4) throw string("more than 4 distinct variables.");
		if (tokens < 10) throw string("equation has ") + to_string(tokens) + " tokens (minimum is 10).";
		if (tokens > 20) throw string("equation has ") + to_string(tokens) + " tokens (maximum is 20).";
	}
	Parser parser(s);
	return parser.parse();
}
string show(Node* p) {
	if (!p->left) return string(1, p->op);
	if (p->op == '!') return "!" + show(p->left);
	string op = string(1, p->op);
	if (p->op == '>') op = "->";
	if (p->op == '=') op = "<->";
	return "(" + show(p->left) + " " + op + " " + show(p->right) + ")";
}
bool same(Node* a, Node* b) {
	if (!a || !b) return a == b;
	return a->op == b->op && same(a->left, b->left) && same(a->right, b->right);
}
bool complement(Node* a, Node* b) { return (a->op == '!' && same(a->left, b)) || (b->op == '!' && same(b->left, a)); }
bool evaluate(Node* p, bool values[]) {
	if (p->op == 'T') return true;
	if (p->op == 'F') return false;
	if (variable(p->op)) return values[(unsigned char)p->op];
	if (p->op == '!') return !evaluate(p->left, values);
	bool a = evaluate(p->left, values), b = evaluate(p->right, values);
	if (p->op == '&') return a && b;
	if (p->op == '|') return a || b;
	if (p->op == '>') return !a || b;
	return a == b;
}

// Measures used to prevent cyclic simplification.
int sizeOf(Node* p) { return p ? 1 + sizeOf(p->left) + sizeOf(p->right) : 0; }
int binaries(Node* p) { return p ? (p->right != nullptr) + binaries(p->left) + binaries(p->right) : 0; }
int negWeight(Node* p) {
	if (!p) return 0;
	return (p->op == '!' ? binaries(p->left) : 0) + negWeight(p->left) + negWeight(p->right);
}
string key(Node* p) { return p ? string(1, p->op) + key(p->left) + key(p->right) : ""; }
bool improves(Node* old, Node* next) {
	if (negWeight(old) != negWeight(next)) return negWeight(next) < negWeight(old);
	if (sizeOf(old) != sizeOf(next)) return sizeOf(next) < sizeOf(old);
	return key(next) < key(old);
}
const char* laws[] = { "", "Identity", "Domination", "Idempotent", "Double Negation",
"Negation (Complement)", "Commutative", "Associative", "Distributive", "De Morgan's",
"Absorption", "Conditional", "Biconditional", "Contrapositive", "Negation of Constant" };

// Apply a law to one subtree; unchanged nodes are never modified.
Node* localLaw(Node* p, int rule) {
	char op = p->op;
	Node *a = p->left, *b = p->right;
	bool binary = op == '&' || op == '|';
	char other = op == '&' ? '|' : '&';
	if (rule == 1 && binary) {
		char c = op == '&' ? 'T' : 'F';
		if (a->op == c) return b;
		if (b->op == c) return a;
	}
	if (rule == 2 && binary) {
		char c = op == '&' ? 'F' : 'T';
		if (a->op == c || b->op == c) return makeNode(c);
	}
	if (rule == 3 && binary && same(a, b)) return a;
	if (rule == 4 && op == '!' && a->op == '!') return a->left;
	if (rule == 5 && binary && complement(a, b)) return makeNode(op == '&' ? 'F' : 'T');
	if (rule == 6 && binary && key(b) < key(a)) return makeNode(op, b, a);
	if (rule == 7 && binary) {
		if (a->op == op) {
			Node* q = makeNode(op, a->left, makeNode(op, a->right, b));
			if (improves(p, q)) return q;
		}
		if (b->op == op) {
			Node* q = makeNode(op, makeNode(op, a, b->left), b->right);
			if (improves(p, q)) return q;
		}
	}
	// Distributive law in the factoring direction.
	if (rule == 8 && binary && a->op == other && b->op == other) {
		Node* x[2] = { a->left,a->right };
		Node* y[2] = { b->left,b->right };
		for (int i = 0; i<2; i++) for (int j = 0; j<2; j++)
			if (same(x[i], y[j])) return makeNode(other, x[i], makeNode(op, x[1 - i], y[1 - j]));
	}
	if (rule == 9 && op == '!' && (a->op == '&' || a->op == '|'))
		return makeNode(a->op == '&' ? '|' : '&', makeNode('!', a->left), makeNode('!', a->right));
	if (rule == 10 && binary) {
		if (b->op == other && (same(a, b->left) || same(a, b->right))) return a;
		if (a->op == other && (same(b, a->left) || same(b, a->right))) return b;
	}
	if (rule == 11 && op == '>') return makeNode('|', makeNode('!', a), b);
	if (rule == 12 && op == '=') return makeNode('&', makeNode('>', a, b), makeNode('>', b, a));
	if (rule == 13 && op == '>') return makeNode('>', makeNode('!', b), makeNode('!', a));
	if (rule == 14 && op == '!' && (a->op == 'T' || a->op == 'F'))
		return makeNode(a->op == 'T' ? 'F' : 'T');
	return p;
}

// Clone before editing so the original remains available for verification.
Node* clone(Node* p) {
	return p ? makeNode(p->op, clone(p->left), clone(p->right)) : nullptr;
}

// Replace a subtree and print the entire equation after one law.
void step(Node*& root, Node*& p, Node* q, int rule, int& n) {
	p = clone(q);
	cout << "Step " << n++ << ": " << show(root) << " [" << laws[rule] << " Law]" << endl;
}

// Search for one applicable law. Mode 0 eliminates arrows first;
// mode 15 expands only when the following two laws reduce the result.
bool rewrite(Node*& root, Node*& p, int rule, int& n) {
	if (!p) return false;
	if (rule == 0) {
		// Innermost arrows first, to avoid duplicating other arrows.
		if (rewrite(root, p->left, rule, n) || rewrite(root, p->right, rule, n)) return true;
		if (p->op == '=') { step(root, p, localLaw(p, 12), 12, n); return true; }
		if (p->op != '>') return false;
		if (p->left->op == '!' && p->right->op == '!') {
			step(root, p, localLaw(p, 13), 13, n);
			step(root, p, makeNode('>', p->left->left->left, p->right), 4, n);
			step(root, p, makeNode('>', p->left, p->right->left->left), 4, n);
		}
		step(root, p, localLaw(p, 11), 11, n);
		return true;
	}
	if (rule == 15) {
		char op = p->op, other = op == '&' ? '|' : '&';
		if (op == '&' || op == '|') {
			Node* a = p->left;
			Node* b = p->right;
			// Find a complement on either side of a distributive pattern.
			for (int i = 0; i < 2; i++) {
				if (b->op == other && (complement(a, b->left) || complement(a, b->right))) {
					if (i) step(root, p, makeNode(op, a, b), 6, n);
					bool first = complement(a, b->left);
					Node* x = makeNode(op, a, b->left);
					Node* y = makeNode(op, a, b->right);
					step(root, p, makeNode(other, x, y), 8, n);
					Node* c = makeNode(op == '&' ? 'F' : 'T');
					step(root, p, first ? makeNode(other, c, y) : makeNode(other, x, c), 5, n);
					step(root, p, first ? y : x, 1, n);
					return true;
				}
				Node* temp = a; a = b; b = temp;
			}
		}
	}
	else {
		Node* q = localLaw(p, rule);
		if (q != p && improves(p, q)) { step(root, p, q, rule, n); return true; }
	}
	return rewrite(root, p->left, rule, n) || rewrite(root, p->right, rule, n);
}
Node* simplify(Node* root) {
	root = clone(root);
	int n = 1;
	while (rewrite(root, root, 0, n)) {}
	int priority[] = { 1,2,3,4,5,14,10,9,8,7,6,15 };
	bool changed;
	do {
		changed = false;
		for (int i = 0; i < 12; i++)
			if (rewrite(root, root, priority[i], n)) { changed = true; break; }
	} while (changed);
	if (n == 1) cout << "No simplification law applies in the chosen directions." << endl;
	return root;
}

char tf(bool b) { return b ? 'T' : 'F'; }
void assign(Variables& v, unsigned long long row, bool values[]) {
	for (int i = 0; i<v.count; i++)
		values[(unsigned char)v.names[i]] = ((row >> (v.count - 1 - i)) & 1ULL) == 0;
}
void header(Variables& v) {
	for (int i = 0; i<v.count; i++) cout << v.names[i] << '\t';
}
void printValues(Variables& v, bool values[]) {
	for (int i = 0; i<v.count; i++) cout << tf(values[(unsigned char)v.names[i]]) << '\t';
}

// Part A: simplify and compare the original and final truth tables.
void partA() {
	Variables vars;
	string input;
	cout << "Enter equation: ";
	if (!getline(cin, input)) return;
	try {
		Node* original = readExpression(input, vars, true);
		cout << "Original: " << input << endl;
		Node* final = simplify(original);
		cout << "Final: " << show(final) << "\n\n";
		bool values[128] = {}, equal = true;
		header(vars);
		cout << "Original\tSimplified\n";
		for (unsigned long long row = 0; row<(1ULL << vars.count); row++) {
			assign(vars, row, values);
			bool a = evaluate(original, values), b = evaluate(final, values);
			printValues(vars, values);
			cout << tf(a) << "\t\t" << tf(b) << endl;
			if (a != b) equal = false;
		}
		cout << "Truth-table check: " << (equal ? "EQUIVALENT" : "NOT EQUIVALENT") << endl;
	}
	catch (const string& e) {
		cout << "Rejected: " << e << endl;
	}
	clearNodes();
}

// Part B: validity means no row has true premises and false conclusion.
bool allTrue(Node* premises[], int n, bool values[]) {
	for (int i = 0; i<n; i++) if (!evaluate(premises[i], values)) return false;
	return true;
}
void inferenceHeader(Variables& v, int n) {
	header(v);
	for (int i = 0; i<n; i++) cout << "P" << i + 1 << '\t';
	cout << "Conclusion\tStatus\n";
}
void inferenceRow(Node* premises[], int n, Node* conclusion, Variables& v, bool values[]) {
	printValues(v, values);
	for (int i = 0; i<n; i++) cout << tf(evaluate(premises[i], values)) << '\t';
	bool c = evaluate(conclusion, values);
	cout << tf(c) << "\t\t";
	if (allTrue(premises, n, values)) cout << (c ? "Critical Row" : "Counterexample");
	else cout << '-';
	cout << endl;
}
void runArgument(string input[], int n, const string& result) {
	Variables vars;
	Node** premises = new Node*[n];
	try {
		for (int i = 0; i<n; i++) premises[i] = readExpression(input[i], vars, false);
		Node* conclusion = readExpression(result, vars, false);
		for (int i = 0; i<n; i++) cout << "P" << i + 1 << ": " << input[i] << endl;
		cout << "Conclusion: " << result << endl;
		bool values[128] = {};
		unsigned long long rows = 1ULL << vars.count, bad = rows;
		for (unsigned long long row = 0; row<rows; row++) {
			assign(vars, row, values);
			if (allTrue(premises, n, values) && !evaluate(conclusion, values)) {
				bad = row;
				break;
			}
		}
		bool valid = bad == rows;
		cout << (valid ? "Result: Valid\nTruth Table:\n" : "Result: False (Invalid)\nCounterexample Row:\n");
		inferenceHeader(vars, n);
		for (unsigned long long row = valid ? 0 : bad; row < (valid ? rows : bad + 1); row++) {
			assign(vars, row, values);
			inferenceRow(premises, n, conclusion, vars, values);
		}
	}
	catch (const string& e) {
		cout << "Rejected: " << e << endl;
	}
	delete[] premises;
	clearNodes();
}
void partB() {
	cout << "Enter number of premises: ";
	int n;
	if (!(cin >> n)) {
		if (cin.eof()) return;
		cin.clear();
		string junk;
		getline(cin, junk);
		cout << "Rejected: invalid number of premises.\n";
		return;
	}
	string rest;
	getline(cin, rest);
	if (n <= 0 || rest.find_first_not_of(" \t\r") != string::npos) {
		cout << "Rejected: invalid number of premises.\n";
		return;
	}
	string* input = new string[n];
	for (int i = 0; i<n; i++) {
		cout << "Enter premise " << i + 1 << ": ";
		if (!getline(cin, input[i])) {
			delete[] input;
			return;
		}
	}
	string conclusion;
	cout << "Enter conclusion: ";
	if (getline(cin, conclusion)) runArgument(input, n, conclusion);
	delete[] input;
}
void testCase(const string& name, string a, string b, string c) {
	cout << "\n===== " << name << " =====\n";
	string input[2] = { a,b };
	runArgument(input, b.empty() ? 1 : 2, c);
}

// All nine rules, both required invalid cases and one own argument.
void allTests() {
	testCase("Modus Ponens", "p->q", "p", "q");
	testCase("Modus Tollens", "p->q", "!q", "!p");
	testCase("Hypothetical Syllogism", "p->q", "q->r", "p->r");
	testCase("Disjunctive Syllogism", "p|q", "!p", "q");
	testCase("Addition", "p", "", "p|q");
	testCase("Simplification", "p&q", "", "p");
	testCase("Conjunction", "p", "q", "p&q");
	testCase("Resolution", "p|q", "!p|r", "q|r");
	testCase("Constructive Dilemma", "(p->q)&(r->s)", "p|r", "q|s");
	testCase("Affirming the Consequent", "p->q", "q", "p");
	testCase("Denying the Antecedent", "p->q", "!p", "!q");
	testCase("Additional Argument", "p|q", "q->r", "p|r");
}
int main() {
	string choice;
	cout << "QUESTION 1 - PROPOSITIONAL LOGIC\n";
	cout << "Operators: ! (NOT), & (AND), | (OR), ->, <->, T, F\n";
	while (true) {
		cout << "\n1. Simplification (Part A)\n2. Test Argument (Part B)\n3. All Inference Tests\n0. Exit\nChoice: ";
		if (!getline(cin, choice) || choice == "0") break;
		if (choice == "1") partA();
		else if (choice == "2") partB();
		else if (choice == "3") allTests();
		else cout << "Invalid choice.\n";
	}
	return 0;
	system("Pause");
}
