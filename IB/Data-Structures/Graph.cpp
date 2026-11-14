#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TRUE 1
#define FALSE 0
#define OK 1
#define ERROR 0
#define INFEASIBLE -1
#define OVERFLOW -2
#define MAX_VERTEX_NUM 20
#define INFINITY 65535
typedef int status;
typedef int KeyType;
typedef enum { DG, DN, UDG, UDN } GraphKind;

typedef struct {
    KeyType key;
    char others[20];
} VertexType;

typedef struct ArcNode {
    int adjvex;
    struct ArcNode *nextarc;
} ArcNode;

typedef struct VNode {
    VertexType data;
    ArcNode *firstarc;
} VNode, AdjList[MAX_VERTEX_NUM];

typedef struct {
    AdjList vertices;
    int vexnum, arcnum;
    GraphKind kind;
} ALGraph;

/* ============ Core Graph Functions ============ */

int LocateVex(ALGraph G, KeyType u) {
    for (int i = 0; i < G.vexnum; i++)
        if (G.vertices[i].data.key == u) return i;
    return -1;
}

status CreateCraph(ALGraph &G, VertexType V[], KeyType VR[][2]) {
    int i, j, k;
    G.vexnum = 0;
    G.arcnum = 0;
    G.kind = UDG;
    while (V[G.vexnum].key != -1) {
        if (G.vexnum >= MAX_VERTEX_NUM) return ERROR;
        G.vexnum++;
    }
    if (G.vexnum == 0) return ERROR;
    for (i = 0; i < G.vexnum; i++)
        for (j = i + 1; j < G.vexnum; j++)
            if (V[i].key == V[j].key) return ERROR;
    for (i = 0; i < G.vexnum; i++) {
        G.vertices[i].data = V[i];
        G.vertices[i].firstarc = NULL;
    }
    for (k = 0; VR[k][0] != -1 || VR[k][1] != -1; k++) {
        for (i = 0; i < G.vexnum; i++)
            if (G.vertices[i].data.key == VR[k][0]) break;
        for (j = 0; j < G.vexnum; j++)
            if (G.vertices[j].data.key == VR[k][1]) break;
        if (i >= G.vexnum || j >= G.vexnum) return ERROR;
        ArcNode *p = (ArcNode *)malloc(sizeof(ArcNode));
        p->adjvex = j;
        p->nextarc = G.vertices[i].firstarc;
        G.vertices[i].firstarc = p;
        p = (ArcNode *)malloc(sizeof(ArcNode));
        p->adjvex = i;
        p->nextarc = G.vertices[j].firstarc;
        G.vertices[j].firstarc = p;
        G.arcnum++;
    }
    return OK;
}

status DestroyGraph(ALGraph &G) {
    for (int i = 0; i < G.vexnum; i++) {
        ArcNode *p = G.vertices[i].firstarc;
        while (p) {
            ArcNode *q = p;
            p = p->nextarc;
            free(q);
        }
        G.vertices[i].firstarc = NULL;
    }
    G.vexnum = 0;
    G.arcnum = 0;
    return OK;
}

status PutVex(ALGraph &G, KeyType u, VertexType value) {
    int pos = LocateVex(G, u);
    if (pos == -1) return ERROR;
    if (LocateVex(G, value.key) != -1 && LocateVex(G, value.key) != pos) return ERROR;
    G.vertices[pos].data = value;
    return OK;
}

int FirstAdjVex(ALGraph G, KeyType u) {
    int i = LocateVex(G, u);
    if (i == -1) return -1;
    if (G.vertices[i].firstarc) return G.vertices[i].firstarc->adjvex;
    return -1;
}

int NextAdjVex(ALGraph G, KeyType v, int w) {
    int vi = LocateVex(G, v);
    if (vi == -1) return -1;
    ArcNode *p = G.vertices[vi].firstarc;
    while (p) {
        if (p->adjvex == w)
            return p->nextarc ? p->nextarc->adjvex : -1;
        p = p->nextarc;
    }
    return -1;
}

status InsertVex(ALGraph &G, VertexType v) {
    if (G.vexnum >= MAX_VERTEX_NUM) return ERROR;
    for (int i = 0; i < G.vexnum; i++)
        if (G.vertices[i].data.key == v.key) return ERROR;
    G.vertices[G.vexnum].data = v;
    G.vertices[G.vexnum].firstarc = NULL;
    G.vexnum++;
    return OK;
}

status DeleteVex(ALGraph &G, KeyType v) {
    int i, index = LocateVex(G, v);
    ArcNode *p, *q;
    if (index == -1) return ERROR;
    if (G.vexnum == 1) return ERROR;
    p = G.vertices[index].firstarc;
    while (p) {
        q = p;
        p = p->nextarc;
        free(q);
        G.arcnum--;
    }
    G.vertices[index].firstarc = NULL;
    G.vexnum--;
    for (i = index; i < G.vexnum; i++)
        G.vertices[i] = G.vertices[i + 1];
    for (i = 0; i < G.vexnum; i++) {
        p = G.vertices[i].firstarc;
        q = NULL;
        while (p) {
            if (p->adjvex == index) {
                ArcNode *temp = p;
                if (q == NULL) {
                    G.vertices[i].firstarc = p->nextarc;
                    p = G.vertices[i].firstarc;
                } else {
                    q->nextarc = p->nextarc;
                    p = q->nextarc;
                }
                free(temp);
            } else {
                if (p->adjvex > index) p->adjvex--;
                q = p;
                p = p->nextarc;
            }
        }
    }
    return OK;
}

status InsertArc(ALGraph &G, KeyType v, KeyType w) {
    int i = LocateVex(G, v), j = LocateVex(G, w);
    if (i == -1 || j == -1) return ERROR;
    ArcNode *p = G.vertices[i].firstarc;
    while (p) {
        if (p->adjvex == j) return ERROR;
        p = p->nextarc;
    }
    ArcNode *q = (ArcNode *)malloc(sizeof(ArcNode));
    q->adjvex = j;
    q->nextarc = G.vertices[i].firstarc;
    G.vertices[i].firstarc = q;
    ArcNode *r = (ArcNode *)malloc(sizeof(ArcNode));
    r->adjvex = i;
    r->nextarc = G.vertices[j].firstarc;
    G.vertices[j].firstarc = r;
    G.arcnum++;
    return OK;
}

status DeleteArc(ALGraph &G, KeyType v, KeyType w) {
    int i = LocateVex(G, v), j = LocateVex(G, w);
    if (i == -1 || j == -1) return ERROR;
    ArcNode *p = G.vertices[i].firstarc, *q = NULL;
    int found1 = 0;
    while (p) {
        if (p->adjvex == j) { found1 = 1; break; }
        q = p;
        p = p->nextarc;
    }
    if (!found1) return ERROR;
    ArcNode *toDel1 = p, *prev1 = q;
    p = G.vertices[j].firstarc; q = NULL;
    int found2 = 0;
    while (p) {
        if (p->adjvex == i) { found2 = 1; break; }
        q = p;
        p = p->nextarc;
    }
    if (!found2) return ERROR;
    if (!prev1) G.vertices[i].firstarc = toDel1->nextarc;
    else prev1->nextarc = toDel1->nextarc;
    free(toDel1);
    if (!q) G.vertices[j].firstarc = p->nextarc;
    else q->nextarc = p->nextarc;
    free(p);
    G.arcnum--;
    return OK;
}

status DFSTraverse(ALGraph &G, void (*visit)(VertexType)) {
    int visited[MAX_VERTEX_NUM] = {0};
    int stack[MAX_VERTEX_NUM], top;
    for (int i = 0; i < G.vexnum; i++) {
        if (!visited[i]) {
            visited[i] = 1;
            visit(G.vertices[i].data);
            top = 0;
            stack[top] = i;
            while (top >= 0) {
                int v = stack[top];
                ArcNode *p = G.vertices[v].firstarc;
                while (p && visited[p->adjvex]) p = p->nextarc;
                if (p) {
                    int w = p->adjvex;
                    visited[w] = 1;
                    visit(G.vertices[w].data);
                    stack[++top] = w;
                } else top--;
            }
        }
    }
    return OK;
}

/* Non-recursive BFS, does not modify the original graph */
status BFSTraverse(ALGraph &G, void (*visit)(VertexType)) {
    int visited[MAX_VERTEX_NUM] = {0};
    int queue[MAX_VERTEX_NUM], front, rear;
    for (int i = 0; i < G.vexnum; i++) {
        if (!visited[i]) {
            visited[i] = 1;
            visit(G.vertices[i].data);
            front = rear = 0;
            queue[rear++] = i;
            while (front < rear) {
                int v = queue[front++];
                for (ArcNode *p = G.vertices[v].firstarc; p; p = p->nextarc) {
                    if (!visited[p->adjvex]) {
                        visited[p->adjvex] = 1;
                        visit(G.vertices[p->adjvex].data);
                        queue[rear++] = p->adjvex;
                    }
                }
            }
        }
    }
    return OK;
}

status SaveGraph(ALGraph G, char FileName[]) {
    FILE *fp = fopen(FileName, "wb");
    if (!fp) return ERROR;
    fwrite(&G.kind, sizeof(GraphKind), 1, fp);
    fwrite(&G.vexnum, sizeof(int), 1, fp);
    fwrite(&G.arcnum, sizeof(int), 1, fp);
    for (int i = 0; i < G.vexnum; i++) {
        fwrite(&G.vertices[i].data, sizeof(VertexType), 1, fp);
        ArcNode *p = G.vertices[i].firstarc;
        while (p) {
            fwrite(&p->adjvex, sizeof(int), 1, fp);
            p = p->nextarc;
        }
        int end_mark = -1;
        fwrite(&end_mark, sizeof(int), 1, fp);
    }
    fclose(fp);
    return OK;
}

status LoadGraph(ALGraph &G, char FileName[]) {
    FILE *fp = fopen(FileName, "rb");
    if (!fp) return ERROR;
    fread(&G.kind, sizeof(GraphKind), 1, fp);
    fread(&G.vexnum, sizeof(int), 1, fp);
    fread(&G.arcnum, sizeof(int), 1, fp);
    for (int i = 0; i < G.vexnum; i++) {
        G.vertices[i].firstarc = NULL;
        fread(&G.vertices[i].data, sizeof(VertexType), 1, fp);
        int adjvex;
        fread(&adjvex, sizeof(int), 1, fp);
        ArcNode *tail = NULL;
        while (adjvex != -1) {
            ArcNode *p = (ArcNode *)malloc(sizeof(ArcNode));
            p->adjvex = adjvex;
            p->nextarc = NULL;
            if (!tail) G.vertices[i].firstarc = p;
            else tail->nextarc = p;
            tail = p;
            fread(&adjvex, sizeof(int), 1, fp);
        }
    }
    fclose(fp);
    return OK;
}

/* ============ Extra Features ============ */

/* (1) Vertices with distance < k from v: BFS from v, record vertices with dist < k */
status VerticesSetLessThanK(ALGraph G, KeyType v, int k) {
    int start = LocateVex(G, v);
    if (start == -1) return ERROR;
    int dist[MAX_VERTEX_NUM];
    int queue[MAX_VERTEX_NUM], front = 0, rear = 0;
    for (int i = 0; i < G.vexnum; i++) dist[i] = -1;
    dist[start] = 0;
    queue[rear++] = start;
    printf("Vertices with distance < %d from vertex %d: ", k, v);
    while (front < rear) {
        int u = queue[front++];
        for (ArcNode *p = G.vertices[u].firstarc; p; p = p->nextarc) {
            if (dist[p->adjvex] == -1) {
                dist[p->adjvex] = dist[u] + 1;
                queue[rear++] = p->adjvex;
            }
        }
    }
    int found = 0;
    for (int i = 0; i < G.vexnum; i++) {
        if (i != start && dist[i] != -1 && dist[i] < k) {
            printf("%d ", G.vertices[i].data.key);
            found = 1;
        }
    }
    if (!found) printf("(empty)");
    printf("\n");
    return OK;
}

/* (2) Shortest path length (unweighted): BFS for distance between two vertices */
int ShortestPathLength(ALGraph G, KeyType v, KeyType w) {
    int s = LocateVex(G, v), t = LocateVex(G, w);
    if (s == -1 || t == -1) return -1;
    if (s == t) return 0;
    int dist[MAX_VERTEX_NUM];
    int queue[MAX_VERTEX_NUM], front = 0, rear = 0;
    for (int i = 0; i < G.vexnum; i++) dist[i] = -1;
    dist[s] = 0;
    queue[rear++] = s;
    while (front < rear) {
        int u = queue[front++];
        for (ArcNode *p = G.vertices[u].firstarc; p; p = p->nextarc) {
            if (dist[p->adjvex] == -1) {
                dist[p->adjvex] = dist[u] + 1;
                if (p->adjvex == t) return dist[t];
                queue[rear++] = p->adjvex;
            }
        }
    }
    return -1; /* disconnected */
}

/* (3) Number of connected components: DFS counting */
static void cc_dfs(ALGraph &G, int i, int visited[]) {
    visited[i] = 1;
    for (ArcNode *p = G.vertices[i].firstarc; p; p = p->nextarc)
        if (!visited[p->adjvex]) cc_dfs(G, p->adjvex, visited);
}

int ConnectedComponentsNums(ALGraph G) {
    int visited[MAX_VERTEX_NUM] = {0};
    int count = 0;
    for (int i = 0; i < G.vexnum; i++) {
        if (!visited[i]) {
            count++;
            cc_dfs(G, i, visited);
        }
    }
    return count;
}

/* ============ Multi-Graph Management ============ */

typedef struct {
    char name[30];
    ALGraph G;
    int used;
} GraphItem;

#define MAX_GRAPH 10
GraphItem graphs[MAX_GRAPH];
int graphCount = 0;
int curGraph = -1; /* index of the currently active graph */

void visit(VertexType v) {
    printf(" %d-%s", v.key, v.others);
}

int findGraph(char *name) {
    for (int i = 0; i < MAX_GRAPH; i++)
        if (graphs[i].used && strcmp(graphs[i].name, name) == 0) return i;
    return -1;
}

/* ============ Menu & Console UI ============ */

void menu() {
    printf("\n========== Adjacency List Graph System ==========\n");
    printf(" Multi-Graph:\n");
    printf("  20.New    21.Switch  22.Delete  23.List\n");
    printf(" Current graph [%s]:\n", curGraph == -1 ? "none" : graphs[curGraph].name);
    printf("  1.Create      2.Destroy     3.LocateVertex\n");
    printf("  4.PutVertex   5.FirstAdj     6.NextAdj\n");
    printf("  7.InsertVex   8.DeleteVex    9.InsertArc\n");
    printf("  10.DeleteArc  11.DFS         12.BFS\n");
    printf("  13.Save       14.Load\n");
    printf("  15.VerticesDist<k  16.ShortestPath  17.ConnectedComponents\n");
    printf("  0.Exit\n");
    printf("==========================================\n");
    printf("Choice: ");
}

/* Input vertices and edges interactively */
void inputGraph(ALGraph &G) {
    VertexType V[MAX_VERTEX_NUM + 1];
    KeyType VR[100][2];
    int n = 0, m = 0;
    printf("Step1: Enter vertices: key name  (multiple lines)\n");
    printf("       Example: 1 a 2 b 3 c  , end with -1 nil\n> ");
    while (1) {
        scanf("%d", &V[n].key);
        scanf("%s", V[n].others);
        if (V[n].key == -1) break;
        n++;
    }
    printf("Step2: Enter edges: key1 key2  (multiple lines)\n");
    printf("       Example: 1 2 1 3  , end with -1 -1\n> ");
    while (1) {
        scanf("%d %d", &VR[m][0], &VR[m][1]);
        if (VR[m][0] == -1 && VR[m][1] == -1) break;
        m++;
    }
    VR[m][0] = -1; VR[m][1] = -1;
    if (CreateCraph(G, V, VR) == OK)
        printf("Create OK, vertices=%d edges=%d\n", G.vexnum, G.arcnum);
    else
        printf("Create failed (duplicate key or invalid data)\n");
}


int main() {
    int choice;
    while (1) {
        menu();
        if (scanf("%d", &choice) != 1) break;

        if (choice == 0) break;

        /* Multi-graph management */
        if (choice == 20) {
            if (graphCount >= MAX_GRAPH) { printf("Graph limit reached\n"); continue; }
            char name[30];
            printf("New graph name: ");
            scanf("%s", name);
            if (findGraph(name) != -1) { printf("Name already exists\n"); continue; }
            int slot = -1;
            for (int i = 0; i < MAX_GRAPH; i++) if (!graphs[i].used) { slot = i; break; }
            strcpy(graphs[slot].name, name);
            graphs[slot].G.vexnum = 0;
            graphs[slot].G.arcnum = 0;
            graphs[slot].used = 1;
            graphCount++;
            curGraph = slot;
            printf("Created and switched to [%s]\n", name);
            continue;
        }
        if (choice == 21) {
            char name[30];
            printf("Switch to graph: ");
            scanf("%s", name);
            int idx = findGraph(name);
            if (idx == -1) printf("Graph not found\n");
            else { curGraph = idx; printf("Switched to [%s]\n", name); }
            continue;
        }
        if (choice == 22) {
            char name[30];
            printf("Delete graph: ");
            scanf("%s", name);
            int idx = findGraph(name);
            if (idx == -1) { printf("Graph not found\n"); continue; }
            DestroyGraph(graphs[idx].G);
            graphs[idx].used = 0;
            graphCount--;
            if (curGraph == idx) curGraph = -1;
            printf("Deleted [%s]\n", name);
            continue;
        }
        if (choice == 23) {
            printf("Existing graphs: ");
            if (graphCount == 0) printf("(none)");
            for (int i = 0; i < MAX_GRAPH; i++)
                if (graphs[i].used) printf("[%s] ", graphs[i].name);
            printf("\n");
            continue;
        }

        /* All operations below require a selected graph */
        if (curGraph == -1) {
            printf("Please create or switch to a graph first (20/21)\n");
            continue;
        }
        ALGraph &G = graphs[curGraph].G;

        switch (choice) {
            case 1:
                inputGraph(G);
                break;
            case 2:
                DestroyGraph(G);
                printf("Graph destroyed\n");
                break;
            case 3: {
                KeyType u; printf("Key to find: "); scanf("%d", &u);
                int pos = LocateVex(G, u);
                if (pos == -1) printf("Not found\n");
                else printf("Position = %d\n", pos);
                break;
            }
            case 4: {
                KeyType u; VertexType val;
                printf("Key to modify: "); scanf("%d", &u);
                printf("New value (key name): "); scanf("%d %s", &val.key, val.others);
                if (PutVex(G, u, val) == OK) printf("OK\n");
                else printf("Failed\n");
                break;
            }
            case 5: {
                KeyType u; printf("Key: "); scanf("%d", &u);
                int pos = FirstAdjVex(G, u);
                if (pos == -1) printf("No first adjacent vertex\n");
                else printf("FirstAdj at pos %d (key %d)\n", pos, G.vertices[pos].data.key);
                break;
            }
            case 6: {
                KeyType v, w; printf("Enter v w (two keys): "); scanf("%d %d", &v, &w);
                int pos = NextAdjVex(G, v, w);
                if (pos == -1) printf("No next adjacent vertex\n");
                else printf("NextAdj at pos %d (key %d)\n", pos, G.vertices[pos].data.key);
                break;
            }
            case 7: {
                VertexType v;
                printf("New vertex (key name): "); scanf("%d %s", &v.key, v.others);
                if (InsertVex(G, v) == OK) printf("Insert OK\n");
                else printf("Insert failed\n");
                break;
            }
            case 8: {
                KeyType v; printf("Vertex key to delete: "); scanf("%d", &v);
                if (DeleteVex(G, v) == OK) printf("Delete OK\n");
                else printf("Delete failed\n");
                break;
            }
            case 9: {
                KeyType v, w; printf("Arc keys v w: "); scanf("%d %d", &v, &w);
                if (InsertArc(G, v, w) == OK) printf("Insert arc OK\n");
                else printf("Insert arc failed\n");
                break;
            }
            case 10: {
                KeyType v, w; printf("Arc keys v w to delete: "); scanf("%d %d", &v, &w);
                if (DeleteArc(G, v, w) == OK) printf("Delete arc OK\n");
                else printf("Delete arc failed\n");
                break;
            }
            case 11:
                printf("DFS traversal:");
                DFSTraverse(G, visit);
                printf("\n");
                break;
            case 12:
                printf("BFS traversal:");
                BFSTraverse(G, visit);
                printf("\n");
                break;
            case 13: {
                char fn[100]; printf("Filename: "); scanf("%s", fn);
                if (SaveGraph(G, fn) == OK) printf("Save OK\n");
                else printf("Save failed\n");
                break;
            }
            case 14: {
                char fn[100]; printf("Filename: "); scanf("%s", fn);
                if (LoadGraph(G, fn) == OK) printf("Load OK, vertices=%d\n", G.vexnum);
                else printf("Load failed\n");
                break;
            }
            case 15: {
                KeyType v; int k;
                printf("Vertex key v and distance k: "); scanf("%d %d", &v, &k);
                if (VerticesSetLessThanK(G, v, k) == ERROR) printf("Vertex not found\n");
                break;
            }
            case 16: {
                KeyType v, w; printf("Two vertex keys v w: "); scanf("%d %d", &v, &w);
                int len = ShortestPathLength(G, v, w);
                if (len == -1) printf("Vertex not found or disconnected\n");
                else printf("Shortest path length = %d\n", len);
                break;
            }
            case 17:
                printf("Connected components count = %d\n", ConnectedComponentsNums(G));
                break;
            default:
                printf("Invalid choice\n");
        }
    }
    printf("Goodbye\n");
    return 0;
}
