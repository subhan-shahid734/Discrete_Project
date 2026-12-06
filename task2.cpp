
#include <iostream>
using namespace std;

const int MAX = 50;

char vertex[MAX];
int adj[MAX][MAX];

int color[MAX];
int parent[MAX];

int hamPath[MAX];
bool hamVisited[MAX];

int weight[MAX][MAX];  

int n = 0;

// this function returns the index of a vertex
int getIndex(char name)
{
    for(int i = 0; i < n; i++)
    {
        if(vertex[i] == name)
        {
            return i;
        }
    }

    return -1;
}

// this function adds an edge between two vertices
void addEdge(int u, int v)
{
    adj[u][v] = 1;
    adj[v][u] = 1;
}

// this function removes an edge between two vertices
void removeEdge(int u, int v)
{
    adj[u][v] = 0;
    adj[v][u] = 0;
}

// this function takes vertices and edges from the user
void inputGraph()
{
    int e;
    char u, v;

    cout << "enter number of vertices: ";
    cin >> n;

    if(n <= 0 || n > MAX)
    {
        cout << "invalid number of vertices" << endl;
        n = 0;
        return;
    }

    for(int i = 0; i < n; i++)
    {
        for(int j = 0; j < n; j++)
        {
            adj[i][j] = 0;
        }
    }

    cout << "enter vertex names: " << endl;

    for(int i = 0; i < n; i++)
    {
        cin >> vertex[i];

        for(int j = 0; j < i; j++)
        {
            if(vertex[i] == vertex[j])
            {
                cout << "duplicate vertex name" << endl;
                n = 0;
                return;
            }
        }
    }

    cout << "enter number of edges: ";
    cin >> e;

    if(e < 0 || e > (n * (n - 1)) / 2)
    {
        cout << "invalid number of edges" << endl;
        n = 0;
        return;
    }

    cout << "enter edges (example: A B): " << endl;

    for(int i = 0; i < e; i++)
    {
        cin >> u >> v;

        int a = getIndex(u);
        int b = getIndex(v);

        if(a == -1 || b == -1 || a == b || adj[a][b] == 1)
        {
            cout << "invalid or duplicate edge, enter again" << endl;
            i--;
            continue;
        }

        addEdge(a, b);
    }

    cout << "graph created successfully" << endl;
}

// this function displays the adjacency matrix
void displayMatrix()
{
    cout << endl << "adjacency matrix:" << endl;

    cout << "  ";

    for(int i = 0; i < n; i++)
    {
        cout << vertex[i] << " ";
    }

    cout << endl;

    for(int i = 0; i < n; i++)
    {
        cout << vertex[i] << " ";

        for(int j = 0; j < n; j++)
        {
            cout << adj[i][j] << " ";
        }

        cout << endl;
    }
}

// this function initializes the color and parent arrays
void initializeArrays()
{
    for(int i = 0; i < n; i++)
    {
        color[i] = -1;
        parent[i] = -1;
    }
}

// this function displays the odd cycle using parent information
void displayOddCycle(int u, int v)
{
    int pathU[MAX];
    int pathV[MAX];
    int mark[MAX] = {0};

    int countU = 0;
    int countV = 0;

    int temp = u;

    // store the ancestors of the first vertex
    while(temp != -1)
    {
        pathU[countU++] = temp;
        mark[temp] = 1;
        temp = parent[temp];
    }

    // find the common ancestor of both vertices
    temp = v;

    while(temp != -1 && mark[temp] == 0)
    {
        pathV[countV++] = temp;
        temp = parent[temp];
    }

    cout << "odd cycle: ";

    // print the path from first vertex to common ancestor
    for(int i = 0; i < countU; i++)
    {
        cout << vertex[pathU[i]] << " -> ";

        if(pathU[i] == temp)
        {
            break;
        }
    }

    // print the remaining path towards second vertex
    for(int i = countV - 1; i >= 0; i--)
    {
        cout << vertex[pathV[i]] << " -> ";
    }

    // close the cycle
    cout << vertex[u] << endl;
}

// this function checks whether the graph is bipartite using bfs
bool isBipartite()
{
    int q[MAX];

    initializeArrays();

    // check every disconnected component
    for(int start = 0; start < n; start++)
    {
        if(color[start] == -1)
        {
            int front = 0;
            int rear = 0;

            color[start] = 0;
            parent[start] = -1;

            q[rear++] = start;

            // perform bfs for the current component
            while(front < rear)
            {
                int current = q[front++];

                for(int i = 0; i < n; i++)
                {
                    if(adj[current][i] == 1)
                    {
                        if(color[i] == -1)
                        {
                            color[i] = 1 - color[current];
                            parent[i] = current;

                            q[rear++] = i;
                        }
                        else if(color[i] == color[current])
                        {
                            cout << endl;
                            cout << "graph is not bipartite" << endl;

                            displayOddCycle(current, i);

                            return false;
                        }
                    }
                }
            }
        }
    }

    cout << endl;
    cout << "graph is bipartite" << endl;

    return true;
}

// this function displays the two disjoint vertex sets
void displaySets()
{
    cout << endl << "set 1: ";

    for(int i = 0; i < n; i++)
    {
        if(color[i] == 0)
        {
            cout << vertex[i] << " ";
        }
    }

    cout << endl;

    cout << "set 2: ";

    for(int i = 0; i < n; i++)
    {
        if(color[i] == 1)
        {
            cout << vertex[i] << " ";
        }
    }

    cout << endl;
}

// this function subdivides edge E-G by introducing vertex H
void subdivideEdge()
{
    int e = getIndex('E');
    int g = getIndex('G');

    if(e == -1 || g == -1)
    {
        cout << "vertices E and G must exist" << endl;
        return;
    }

    if(adj[e][g] == 0)
    {
        cout << "edge E-G does not exist" << endl;
        return;
    }

    if(getIndex('H') != -1)
    {
        cout << "vertex H already exists" << endl;
        return;
    }

    if(n >= MAX)
    {
        cout << "maximum vertex limit reached" << endl;
        return;
    }

    // add the new vertex H
    int h = n;

    vertex[h] = 'H';

    // initialize the new row and column
    for(int i = 0; i <= n; i++)
    {
        adj[h][i] = 0;
        adj[i][h] = 0;
    }

    n++;

    // remove the original edge E-G
    removeEdge(e, g);

    // connect E-H and H-G
    addEdge(e, h);
    addEdge(h, g);

    cout << "edge E-G subdivided successfully" << endl;
    cout << "new edges E-H and H-G added" << endl;
}

// this function finds a hamiltonian path using backtracking
bool hamiltonianPathUtil(int count)
{
    if(count == n)
    {
        return true;
    }

    int current = hamPath[count - 1];

    for(int i = 0; i < n; i++)
    {
        if(adj[current][i] == 1 && hamVisited[i] == false)
        {
            hamPath[count] = i;
            hamVisited[i] = true;

            if(hamiltonianPathUtil(count + 1))
            {
                return true;
            }

            hamVisited[i] = false;
        }
    }

    return false;
}

bool findHamiltonianPath()
{
    for(int start = 0; start < n; start++)
    {
        for(int i = 0; i < n; i++)
        {
            hamVisited[i] = false;
            hamPath[i] = -1;
        }

        hamPath[0] = start;
        hamVisited[start] = true;

        if(hamiltonianPathUtil(1))
        {
            cout << "hamiltonian path: {";

            for(int i = 0; i < n; i++)
            {
                cout << vertex[hamPath[i]];

                if(i != n - 1)
                {
                    cout << ", ";
                }
            }

            cout << "}" << endl;

            return true;
        }
    }

    cout << "no hamiltonian path exists" << endl;

    return false;
}

// this function finds a hamiltonian circuit using backtracking
bool hamiltonianCircuitUtil(int count, int start)
{
    if(count == n)
    {
        int last = hamPath[n - 1];

        if(adj[last][start] == 1)
        {
            return true;
        }

        return false;
    }

    int current = hamPath[count - 1];

    for(int i = 0; i < n; i++)
    {
        if(adj[current][i] == 1 && hamVisited[i] == false)
        {
            hamPath[count] = i;
            hamVisited[i] = true;

            if(hamiltonianCircuitUtil(count + 1, start))
            {
                return true;
            }

            hamVisited[i] = false;
        }
    }

    return false;
}

bool findHamiltonianCircuit()
{
    if(n < 3)
    {
        cout << "no hamiltonian circuit exists" << endl;
        return false;
    }

    for(int start = 0; start < n; start++)
    {
        for(int i = 0; i < n; i++)
        {
            hamVisited[i] = false;
            hamPath[i] = -1;
        }

        hamPath[0] = start;
        hamVisited[start] = true;

        if(hamiltonianCircuitUtil(1, start))
        {
            cout << "hamiltonian circuit: {";

            for(int i = 0; i < n; i++)
            {
                cout << vertex[hamPath[i]];

                if(i != n - 1)
                {
                    cout << ", ";
                }
            }

            cout << ", " << vertex[start] << "}" << endl;

            return true;
        }
    }

    cout << "no hamiltonian circuit exists" << endl;

    return false;
}

bool modifyForHamiltonian()
{
    int f = getIndex('F');
    int c = getIndex('C');

    if(f == -1 || c == -1)
    {
        cout << "vertices F and C must exist" << endl;
        return false;
    }

    if(adj[f][c] == 1)
    {
        cout << "edge F-C already exists" << endl;
        return true;
    }

    addEdge(f, c);

    cout << "edge F-C added successfully" << endl;

    return true;
}

void partB()
{
    cout << endl;
    cout << "========== part b ==========" << endl;

    int e = getIndex('E');
    int g = getIndex('G');
    int h = getIndex('H');

    if(e == -1 || g == -1 || h == -1 || adj[e][h] == 0 || adj[h][g] == 0 || adj[e][g] == 1)
    {
        cout << "complete part a subdivision first" << endl;
        return;
    }

    cout << endl << "checking hamiltonian path:" << endl;

    findHamiltonianPath();

    cout << endl << "checking hamiltonian circuit before modification:" << endl;

    bool circuit = findHamiltonianCircuit();

    if(!circuit)
    {
        cout << endl;
        cout << "reason: D-E is a bridge" << endl;
        cout << "there is only one connection between the two portions of the graph" << endl;

        cout << endl;
        cout << "modifying graph:" << endl;

        // add the required edge
        if(!modifyForHamiltonian())
        {
            cout << "modification failed" << endl;
            return;
        }

        cout << endl << "checking hamiltonian circuit after modification:" << endl;

        if(!findHamiltonianCircuit())
        {
            cout << "hamiltonian circuit was not created" << endl;
            return;
        }
    }

    cout << endl;
    cout << "checking bipartite property again:" << endl;

    if(isBipartite())
    {
        displaySets();
    }
    else
    {
        cout << "graph is no longer bipartite" << endl;
    }

    displayMatrix();
}

// =============================================
// PART C - KRUSKAL'S MINIMUM SPANNING TREE
// =============================================

// Set weight for an existing edge
bool setWeightedEdge(char u, char v, int w)
{
    int a = getIndex(u);
    int b = getIndex(v);

    if(a == -1 || b == -1 || adj[a][b] == 0)
    {
        return false;
    }

    weight[a][b] = w;
    weight[b][a] = w;

    return true;
}

// Assign weights according to the assignment
bool assignPartCWeights()
{
    // Initialize weight matrix
    for(int i = 0; i < n; i++)
    {
        for(int j = 0; j < n; j++)
        {
            weight[i][j] = 0;
        }
    }

    bool valid = true;

    valid &= setWeightedEdge('A', 'B', 4);
    valid &= setWeightedEdge('A', 'C', 6);
    valid &= setWeightedEdge('B', 'D', 5);
    valid &= setWeightedEdge('C', 'D', 3);
    valid &= setWeightedEdge('D', 'E', 8);
    valid &= setWeightedEdge('E', 'F', 2);
    valid &= setWeightedEdge('F', 'G', 7);
    valid &= setWeightedEdge('E', 'H', 3);
    valid &= setWeightedEdge('H', 'G', 4);
    valid &= setWeightedEdge('F', 'C', 9);

    if(!valid)
    {
        cout << "Required Part B graph is incomplete."
             << endl;

        cout << "Complete Part A and Part B first."
             << endl;

        return false;
    }

    cout << endl;
    cout << "Weights assigned successfully." << endl;

    return true;
}

// Check bipartiteness without printing
bool checkBipartiteSilent()
{
    int c[MAX];

    for(int i = 0; i < n; i++)
    {
        c[i] = -1;
    }

    int q[MAX];

    for(int start = 0; start < n; start++)
    {
        if(c[start] == -1)
        {
            int front = 0;
            int rear = 0;

            c[start] = 0;
            q[rear++] = start;

            while(front < rear)
            {
                int current = q[front++];

                for(int i = 0; i < n; i++)
                {
                    if(adj[current][i] == 1)
                    {
                        if(c[i] == -1)
                        {
                            c[i] = 1 - c[current];
                            q[rear++] = i;
                        }
                        else if(c[i] == c[current])
                        {
                            return false;
                        }
                    }
                }
            }
        }
    }

    return true;
}

// Find connected components using BFS
int findComponents(int component[])
{
    bool visited[MAX] = {false};

    int q[MAX];
    int componentCount = 0;

    for(int i = 0; i < n; i++)
    {
        component[i] = -1;
    }

    for(int start = 0; start < n; start++)
    {
        if(!visited[start])
        {
            int front = 0;
            int rear = 0;

            q[rear++] = start;
            visited[start] = true;

            component[start] = componentCount;

            while(front < rear)
            {
                int current = q[front++];

                for(int i = 0; i < n; i++)
                {
                    if(adj[current][i] == 1 &&
                       !visited[i])
                    {
                        visited[i] = true;

                        component[i] = componentCount;

                        q[rear++] = i;
                    }
                }
            }

            componentCount++;
        }
    }

    return componentCount;
}

// Connect disconnected components
void checkConnectivity()
{
    cout << endl;
    cout << "Checking graph connectivity..." << endl;

    int component[MAX];

    int count = findComponents(component);

    if(count == 1)
    {
        cout << "Graph is already connected." << endl;
        return;
    }

    cout << "Graph is disconnected." << endl;

    bool bipartite = checkBipartiteSilent();

    if(bipartite)
    {
        cout << "Components are bipartite." << endl;
    }
    else
    {
        cout << "Graph is not bipartite." << endl;
    }

    // Connect components until the graph is connected
    while(count > 1)
    {
        int u = -1;
        int v = -1;

        // Find vertices from different components
        for(int i = 0; i < n && u == -1; i++)
        {
            for(int j = 0; j < n; j++)
            {
                if(component[i] != component[j])
                {
                    u = i;
                    v = j;
                    break;
                }
            }
        }

        if(u == -1 || v == -1)
        {
            break;
        }

        // Add connecting edge with weight 6
        addEdge(u, v);

        weight[u][v] = 6;
        weight[v][u] = 6;

        cout << "Added edge "
             << vertex[u] << "-"
             << vertex[v]
             << " with weight 6" << endl;

        if(bipartite)
        {
            cout << "Bipartite property preserved." << endl;
        }

        count = findComponents(component);
    }

    cout << "Graph is now connected." << endl;
}

// Display all weighted edges
void displayWeightedEdges()
{
    cout << endl;
    cout << "Weighted edges:" << endl;

    for(int i = 0; i < n; i++)
    {
        for(int j = i + 1; j < n; j++)
        {
            if(adj[i][j] == 1)
            {
                cout << vertex[i] << "-"
                     << vertex[j]
                     << " : "
                     << weight[i][j]
                     << endl;
            }
        }
    }
}

// Edge structure for Kruskal
struct KruskalEdge
{
    int u;
    int v;
    int w;
};

KruskalEdge edges[MAX * MAX];

int edgeCount = 0;

// Collect edges from adjacency matrix
void collectEdges()
{
    edgeCount = 0;

    for(int i = 0; i < n; i++)
    {
        for(int j = i + 1; j < n; j++)
        {
            if(adj[i][j] == 1)
            {
                edges[edgeCount].u = i;
                edges[edgeCount].v = j;
                edges[edgeCount].w = weight[i][j];

                edgeCount++;
            }
        }
    }
}

// Sort edges using bubble sort
void sortEdges()
{
    for(int i = 0; i < edgeCount - 1; i++)
    {
        for(int j = 0; j < edgeCount - i - 1; j++)
        {
            if(edges[j].w > edges[j + 1].w)
            {
                KruskalEdge temp = edges[j];

                edges[j] = edges[j + 1];

                edges[j + 1] = temp;
            }
        }
    }
}

// Union-Find arrays
int ufParent[MAX];
int ufRank[MAX];

// Initialize Union-Find
void initializeUnionFind()
{
    for(int i = 0; i < n; i++)
    {
        ufParent[i] = i;
        ufRank[i] = 0;
    }
}

// Find representative of a set
int findSet(int x)
{
    if(ufParent[x] != x)
    {
        ufParent[x] = findSet(ufParent[x]);
    }

    return ufParent[x];
}

// Union two sets
void unionSets(int a, int b)
{
    int rootA = findSet(a);
    int rootB = findSet(b);

    if(rootA == rootB)
    {
        return;
    }

    if(ufRank[rootA] < ufRank[rootB])
    {
        ufParent[rootA] = rootB;
    }
    else if(ufRank[rootA] > ufRank[rootB])
    {
        ufParent[rootB] = rootA;
    }
    else
    {
        ufParent[rootB] = rootA;
        ufRank[rootA]++;
    }
}

// Kruskal's MST algorithm
void kruskalMST()
{
    collectEdges();

    sortEdges();

    initializeUnionFind();

    int mstWeight = 0;
    int accepted = 0;

    cout << endl;
    cout << "========== KRUSKAL'S ALGORITHM =========="
         << endl;

    cout << endl;
    cout << "Edges considered:" << endl;

    for(int i = 0; i < edgeCount; i++)
    {
        int u = edges[i].u;
        int v = edges[i].v;
        int w = edges[i].w;

        cout << vertex[u] << "-"
             << vertex[v]
             << " (" << w << ") ";

        if(findSet(u) != findSet(v))
        {
            unionSets(u, v);

            mstWeight += w;
            accepted++;

            cout << "ACCEPTED" << endl;
        }
        else
        {
            cout << "REJECTED (CYCLE)" << endl;
        }
    }

    cout << endl;
    cout << "========== MINIMUM SPANNING TREE =========="
         << endl;

    cout << "MST edges:" << endl;

    // Display accepted MST edges
    initializeUnionFind();

    for(int i = 0; i < edgeCount; i++)
    {
        int u = edges[i].u;
        int v = edges[i].v;
        int w = edges[i].w;

        if(findSet(u) != findSet(v))
        {
            unionSets(u, v);

            cout << vertex[u] << "-"
                 << vertex[v]
                 << " (" << w << ")"
                 << endl;
        }
    }

    cout << endl;

    if(accepted != n - 1)
    {
        cout << "MST could not be completed." << endl;
        return;
    }

    cout << "Total MST weight: "
         << mstWeight << endl;
}

// Main Part C function
void partC()
{
    cout << endl;
    cout << "========== PART C: KRUSKAL =========="
         << endl;

    if(!assignPartCWeights())
    {
        return;
    }

    checkConnectivity();

    displayWeightedEdges();

    kruskalMST();
}

void menu()
{
    int choice;

    do
    {
        cout << endl;
        cout << "========== graph theory project ==========" << endl;
        cout << "1. display adjacency matrix" << endl;
        cout << "2. check bipartite graph" << endl;

        cout << "3. display two disjoint sets" << endl;
        cout << "4. subdivide edge E-G" << endl;

        cout << "5. verify bipartite graph after modification" << endl;
        cout << "6. part b - hamiltonian graph" << endl;
        
        cout << "7. part c - kruskal MST" << endl;
        cout << "0. exit" << endl;

        cout << "enter your choice: ";
        cin >> choice;

        switch(choice)
        {
            case 1:
                displayMatrix();
                break;

            case 2:
                isBipartite();
                break;

            case 3:
                if(isBipartite())
                {
                    displaySets();
                }
                break;

            case 4:
                subdivideEdge();
                break;

            case 5:
                displayMatrix();

                if(isBipartite())
                {
                    displaySets();
                }
                break;

            case 6:
                partB();
                break;
            case 7:
                partC();
                break;
            case 0:
                cout << "program terminated" << endl;
                break;

            default:
                cout << "invalid choice" << endl;
        }

    }while(choice != 0);
}

// this is the starting point of the program
int main()
{
    inputGraph();

    if(n > 0)
    {
        menu();
    }

    return 0;
}
