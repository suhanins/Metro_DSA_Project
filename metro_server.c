
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

#define MAX_STATIONS 30
#define HASH_SIZE 37
#define INF 1e9
#define PORT 8080

typedef struct Edge {
    int to;
    double km;
    char line[16];
    struct Edge *next;
} Edge;

typedef struct {
    int id;
    char name[50];
    char lines[40];
    Edge *head;
} Station;

typedef struct HashNode {
    char name[50];
    int id;
    struct HashNode *next;
} HashNode;

typedef struct {
    int id;
    double distance;
} HeapItem;

typedef struct {
    HeapItem items[500];
    int size;
} MinHeap;

Station stations[MAX_STATIONS];
HashNode *hashTable[HASH_SIZE];
int stationCount = 0;

int hashName(const char *s) {
    unsigned long h = 5381;
    while (*s) h = ((h << 5) + h) + tolower((unsigned char)*s++);
    return (int)(h % HASH_SIZE);
}

void addStation(const char *name, const char *lines) {
    int id = stationCount++;
    stations[id].id = id;
    strcpy(stations[id].name, name);
    strcpy(stations[id].lines, lines);
    stations[id].head = NULL;

    int h = hashName(name);
    HashNode *n = malloc(sizeof(HashNode));
    strcpy(n->name, name);
    n->id = id;
    n->next = hashTable[h];
    hashTable[h] = n;
}

int findStation(const char *name) {
    int h = hashName(name);
    for (HashNode *n = hashTable[h]; n; n = n->next)
        if (_stricmp(n->name, name) == 0) return n->id;
    return -1;
}

void addTrack(int a, int b, double km, const char *line) {
    Edge *x = malloc(sizeof(Edge));
    x->to = b;
    x->km = km;
    strcpy(x->line, line);
    x->next = stations[a].head;
    stations[a].head = x;

    Edge *y = malloc(sizeof(Edge));
    y->to = a;
    y->km = km;
    strcpy(y->line, line);
    y->next = stations[b].head;
    stations[b].head = y;
}

void buildNetwork(void) {
    addStation("Kengeri", "Purple");
    addStation("Mysuru Road", "Purple");
    addStation("Vijayanagar", "Purple");
    addStation("Majestic", "Purple / Green");
    addStation("Cubbon Park", "Purple");
    addStation("MG Road", "Purple");
    addStation("Trinity", "Purple");
    addStation("Indiranagar", "Purple");
    addStation("Baiyappanahalli", "Purple");

    addStation("Yeshwanthpur", "Green");
    addStation("Mantri Square", "Green");
    addStation("Chickpete", "Green");
    addStation("KR Market", "Green");
    addStation("Lalbagh", "Green");
    addStation("Jayanagar", "Green");
    addStation("RV Road", "Green / Yellow");

    addStation("Jayadeva Hospital", "Yellow");
    addStation("BTM Layout", "Yellow");
    addStation("Silk Board", "Yellow");
    addStation("Bommasandra", "Yellow");

    /* Illustrative track distances in kilometres */
    addTrack(0, 1, 2.0, "Purple");
    addTrack(1, 2, 2.5, "Purple");
    addTrack(2, 3, 3.0, "Purple");
    addTrack(3, 4, 1.5, "Purple");
    addTrack(4, 5, 1.2, "Purple");
    addTrack(5, 6, 1.8, "Purple");
    addTrack(6, 7, 2.0, "Purple");
    addTrack(7, 8, 2.2, "Purple");

    addTrack(9, 10, 2.0, "Green");
    addTrack(10, 3, 2.5, "Green");
    addTrack(3, 11, 1.5, "Green");
    addTrack(11, 12, 1.2, "Green");
    addTrack(12, 13, 1.8, "Green");
    addTrack(13, 14, 2.0, "Green");
    addTrack(14, 15, 1.5, "Green");

    addTrack(15, 16, 2.0, "Yellow");
    addTrack(16, 17, 1.8, "Yellow");
    addTrack(17, 18, 2.5, "Yellow");
    addTrack(18, 19, 4.0, "Yellow");
}

void heapPush(MinHeap *h, int id, double d) {
    int i = h->size++;
    while (i > 0 && h->items[(i - 1) / 2].distance > d) {
        h->items[i] = h->items[(i - 1) / 2];
        i = (i - 1) / 2;
    }
    h->items[i].id = id;
    h->items[i].distance = d;
}

HeapItem heapPop(MinHeap *h) {
    HeapItem result = h->items[0];
    HeapItem last = h->items[--h->size];
    int i = 0;

    while (2 * i + 1 < h->size) {
        int c = 2 * i + 1;
        if (c + 1 < h->size &&
            h->items[c + 1].distance < h->items[c].distance)
            c++;

        if (h->items[c].distance >= last.distance) break;
        h->items[i] = h->items[c];
        i = c;
    }
    h->items[i] = last;
    return result;
}

int dijkstra(int src, int dest, int parent[],
             char parentLine[][16], double dist[]) {
    int visited[MAX_STATIONS] = {0};
    MinHeap heap = {0};

    for (int i = 0; i < stationCount; i++) {
        dist[i] = INF;
        parent[i] = -1;
        parentLine[i][0] = '\0';
    }

    dist[src] = 0;
    heapPush(&heap, src, 0);

    while (heap.size) {
        HeapItem cur = heapPop(&heap);
        int u = cur.id;

        if (visited[u]) continue;
        visited[u] = 1;
        if (u == dest) break;

        for (Edge *e = stations[u].head; e; e = e->next) {
            int v = e->to;
            double nd = dist[u] + e->km;

            if (!visited[v] && nd < dist[v]) {
                dist[v] = nd;
                parent[v] = u;
                strcpy(parentLine[v], e->line);
                heapPush(&heap, v, nd);
            }
        }
    }
    return dist[dest] < INF;
}

void decode(char *s) {
    char *src = s, *dst = s;
    while (*src) {
        if (*src == '+') {
            *dst++ = ' ';
            src++;
        } else if (*src == '%' && isxdigit(src[1]) && isxdigit(src[2])) {
            char hex[3] = {src[1], src[2], 0};
            *dst++ = (char)strtol(hex, NULL, 16);
            src += 3;
        } else {
            *dst++ = *src++;
        }
    }
    *dst = '\0';
}

void getParam(const char *path, const char *key, char *out) {
    char search[40];
    snprintf(search, sizeof(search), "%s=", key);
    const char *p = strstr(path, search);
    out[0] = '\0';
    if (!p) return;
    p += strlen(search);
    int i = 0;
    while (*p && *p != '&' && i < 99) out[i++] = *p++;
    out[i] = '\0';
    decode(out);
}

void sendResponse(SOCKET client, const char *body) {
    char header[512];
    snprintf(header, sizeof(header),
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: application/json\r\n"
        "Access-Control-Allow-Origin: *\r\n"
        "Connection: close\r\n"
        "Content-Length: %u\r\n\r\n",
        (unsigned)strlen(body));
    send(client, header, (int)strlen(header), 0);
    send(client, body, (int)strlen(body), 0);
}

void stationResponse(SOCKET client) {
    char body[6000] = "{\"stations\":[";
    for (int i = 0; i < stationCount; i++) {
        char item[180];
        snprintf(item, sizeof(item),
            "%s{\"name\":\"%s\",\"lines\":\"%s\"}",
            i ? "," : "", stations[i].name, stations[i].lines);
        strcat(body, item);
    }
    strcat(body, "]}");
    sendResponse(client, body);
}

void routeResponse(SOCKET client, const char *path) {
    char from[100], to[100], body[6000];
    int parent[MAX_STATIONS], stack[MAX_STATIONS], top = 0;
    char parentLine[MAX_STATIONS][16];
    double dist[MAX_STATIONS];

    getParam(path, "from", from);
    getParam(path, "to", to);
    int src = findStation(from), dest = findStation(to);

    if (src < 0 || dest < 0 || src == dest) {
        sendResponse(client,
            "{\"ok\":false,\"message\":\"Select two different valid stations.\"}");
        return;
    }

    if (!dijkstra(src, dest, parent, parentLine, dist)) {
        sendResponse(client,
            "{\"ok\":false,\"message\":\"No route found.\"}");
        return;
    }

    int v = dest;
    while (v != -1 && top < MAX_STATIONS) {
        stack[top++] = v;
        if (v == src) break;
        v = parent[v];
    }

    if (!top || stack[top - 1] != src) {
        sendResponse(client, "{\"ok\":false,\"message\":\"Route error.\"}");
        return;
    }

    int changes = 0;
    char previousLine[16] = "";
    double km = dist[dest];
    int minutes = (int)(km * 3.0 + 0.5);

    strcpy(body, "{\"ok\":true,\"path\":[");
    for (int i = top - 1; i >= 0; i--) {
        int id = stack[i];
        char line[16] = "";
        int changed = 0;

        if (id != src) {
            strcpy(line, parentLine[id]);
            if (previousLine[0] && strcmp(previousLine, line) != 0) {
                changed = 1;
                changes++;
            }
            strcpy(previousLine, line);
        }

        char item[250];
        snprintf(item, sizeof(item),
            "%s{\"name\":\"%s\",\"line\":\"%s\",\"change\":%s}",
            i == top - 1 ? "" : ",",
            stations[id].name, line, changed ? "true" : "false");
        strcat(body, item);
    }

    int fare = (int)(10 + km * 2 + changes * 5 + 0.5);
    char ending[250];
    snprintf(ending, sizeof(ending),
        "],\"distanceKm\":%.1f,\"lineChanges\":%d,"
        "\"estimatedMinutes\":%d,\"estimatedFare\":%d}",
        km, changes, minutes, fare);
    strcat(body, ending);
    sendResponse(client, body);
}

int main(void) {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
    buildNetwork();

    SOCKET server = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr.s_addr = INADDR_ANY;

    bind(server, (struct sockaddr *)&addr, sizeof(addr));
    listen(server, 10);

    printf("Namma Metro C engine running at http://localhost:%d\n", PORT);
    printf("Keep this terminal open while using the webpage.\n");

    while (1) {
        SOCKET client = accept(server, NULL, NULL);
        if (client == INVALID_SOCKET) continue;

        char request[2048] = {0};
        char method[10], path[1024];
        recv(client, request, sizeof(request) - 1, 0);

        if (sscanf(request, "%9s %1023s", method, path) == 2) {
            if (strncmp(path, "/api/stations", 13) == 0)
                stationResponse(client);
            else if (strncmp(path, "/api/route?", 11) == 0)
                routeResponse(client, path);
            else
                sendResponse(client, "{\"ok\":false,\"message\":\"Unknown API request.\"}");
        }

        closesocket(client);
    }

    closesocket(server);
    WSACleanup();
    return 0;
}
