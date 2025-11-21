/* survival.c
   Mini-game: Sobrevivência em Ilha Hostil
   - Inventário implementado como lista sequencial (vetor) e lista encadeada
   - Selection Sort para ordenação
   - Busca binária em inventário ordenado
   - 3 fases: chegada, sobrevivência, construção da torre de fuga
   - Comparação simples de performance entre vetor e lista ligada
   Compilar: gcc -std=c99 -O2 -Wall -o survival survival.c
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ----------- Tipos e constantes ----------- */
#define MAX_INVENTORY 100
#define NAME_LEN 32

typedef enum { FOOD = 0, WEAPON = 1, TOOL = 2 } ItemType;

const char *ItemTypeNames[] = {"Food", "Weapon", "Tool"};

typedef struct {
    char name[NAME_LEN];
    ItemType type;
    int priority; /* 1 (mais importante) .. 10 (menos) */
    int quantity;
} Item;

/* Lista sequencial (vetor) */
typedef struct {
    Item items[MAX_INVENTORY];
    int count;
} InventoryArray;

/* Lista encadeada (alternativa) */
typedef struct Node {
    Item item;
    struct Node *next;
} Node;

typedef struct {
    Node *head;
    int count;
} InventoryList;

/* ----------- Funções utilitárias ----------- */
void init_inventory_array(InventoryArray *inv) {
    inv->count = 0;
}

void init_inventory_list(InventoryList *list) {
    list->head = NULL;
    list->count = 0;
}

int item_equal(const Item *a, const Item *b) {
    return (strcmp(a->name, b->name) == 0) && (a->type == b->type);
}

/* imprime um item */
void print_item(const Item *it) {
    printf("  %-15s | %-6s | prio:%2d | qty:%2d\n", it->name, ItemTypeNames[it->type], it->priority, it->quantity);
}

/* gerador de itens aleatórios (para fase de chegada/coleta) */
Item random_item() {
    Item it;
    const char *food_names[] = {"Coconut", "Fish", "Berries", "Roots", "Seaweed"};
    const char *weapon_names[] = {"Spear", "Rock", "Bow", "Knife"};
    const char *tool_names[] = {"Rope", "Axe", "Hammer", "Tinderbox", "Shovel"};

    int kind = rand() % 3;
    if (kind == 0) {
        strncpy(it.name, food_names[rand() % (sizeof(food_names)/sizeof(food_names[0]))], NAME_LEN-1);
        it.type = FOOD;
    } else if (kind == 1) {
        strncpy(it.name, weapon_names[rand() % (sizeof(weapon_names)/sizeof(weapon_names[0]))], NAME_LEN-1);
        it.type = WEAPON;
    } else {
        strncpy(it.name, tool_names[rand() % (sizeof(tool_names)/sizeof(tool_names[0]))], NAME_LEN-1);
        it.type = TOOL;
    }
    it.name[NAME_LEN-1] = '\0';
    it.priority = 1 + rand()%10;
    it.quantity = 1 + rand()%3;
    return it;
}

/* ----------- Operações em InventoryArray (vetor) ----------- */

/* encontra índice de item (por nome e tipo) ou -1 */
int find_index_array(const InventoryArray *inv, const char *name, ItemType type) {
    for (int i=0;i<inv->count;i++) {
        if (inv->items[i].type == type && strcmp(inv->items[i].name, name) == 0) return i;
    }
    return -1;
}

/* adiciona item ao vetor; se já existe, soma quantidade */
int add_item_array(InventoryArray *inv, Item it) {
    if (inv->count >= MAX_INVENTORY) return 0; /* cheio */
    int idx = find_index_array(inv, it.name, it.type);
    if (idx >= 0) {
        inv->items[idx].quantity += it.quantity;
        return 1;
    }
    inv->items[inv->count++] = it;
    return 1;
}

/* remove (até q quantidade) de um item — retorna removidos */
int remove_item_array(InventoryArray *inv, const char *name, ItemType type, int q) {
    int idx = find_index_array(inv, name, type);
    if (idx < 0) return 0;
    if (inv->items[idx].quantity > q) {
        inv->items[idx].quantity -= q;
        return q;
    } else {
        int removed = inv->items[idx].quantity;
        /* shift left */
        for (int i=idx;i<inv->count-1;i++) inv->items[i]=inv->items[i+1];
        inv->count--;
        return removed;
    }
}

void print_inventory_array(const InventoryArray *inv) {
    if (inv->count == 0) { printf("Inventario vazio.\n"); return; }
    printf("Inventário (vetor) — total: %d\n", inv->count);
    for (int i=0;i<inv->count;i++) {
        printf(" %2d) ", i+1);
        print_item(&inv->items[i]);
    }
}

/* ----------- Lista encadeada (InventoryList) ----------- */

Node* create_node(const Item *it) {
    Node *n = (Node*)malloc(sizeof(Node));
    if (!n) { perror("malloc"); exit(1); }
    n->item = *it;
    n->next = NULL;
    return n;
}

int add_item_list(InventoryList *list, Item it) {
    /* procura se já existe, soma quantidade se achar */
    Node *p = list->head;
    while (p) {
        if (strcmp(p->item.name, it.name) == 0 && p->item.type == it.type) {
            p->item.quantity += it.quantity;
            list->count++;
            return 1;
        }
        p = p->next;
    }
    Node *n = create_node(&it);
    n->next = list->head;
    list->head = n;
    list->count++;
    return 1;
}

int remove_item_list(InventoryList *list, const char *name, ItemType type, int q) {
    Node *p = list->head, *prev = NULL;
    while (p) {
        if (strcmp(p->item.name, name)==0 && p->item.type==type) {
            if (p->item.quantity > q) {
                p->item.quantity -= q;
                list->count -= q; /* note: counting quantity in list as total items (approx) */
                return q;
            } else {
                int removed = p->item.quantity;
                /* remove node */
                if (prev) prev->next = p->next;
                else list->head = p->next;
                free(p);
                list->count -= removed;
                return removed;
            }
        }
        prev = p;
        p = p->next;
    }
    return 0;
}

void print_inventory_list(const InventoryList *list) {
    if (!list->head) { printf("Lista encadeada vazia.\n"); return; }
    printf("Inventário (lista encadeada) — tentativas de contagem: %d\n", list->count);
    Node *p = list->head;
    int i = 1;
    while (p) {
        printf(" %2d) ", i++);
        print_item(&p->item);
        p = p->next;
    }
}

/* libera toda a lista */
void free_list(InventoryList *list) {
    Node *p = list->head;
    while (p) {
        Node *n = p->next;
        free(p);
        p = n;
    }
    list->head = NULL;
    list->count = 0;
}

/* ----------- Ordenação: Selection Sort (vetor) ----------- */

/* comparador polimórfico: 0 by name, 1 by type, 2 by priority */
int compare_items(const Item *a, const Item *b, int key) {
    if (key == 0) { /* name ascending */
        return strcmp(a->name, b->name);
    } else if (key == 1) { /* type then name */
        if (a->type != b->type) return (a->type - b->type);
        return strcmp(a->name, b->name);
    } else { /* priority ascending (1 high) then name */
        if (a->priority != b->priority) return (a->priority - b->priority);
        return strcmp(a->name, b->name);
    }
}

void selection_sort(InventoryArray *inv, int key) {
    /* selection sort in-place on inv->items[0..count-1] */
    for (int i = 0; i < inv->count - 1; i++) {
        int min_idx = i;
        for (int j = i+1; j < inv->count; j++) {
            if (compare_items(&inv->items[j], &inv->items[min_idx], key) < 0) {
                min_idx = j;
            }
        }
        if (min_idx != i) {
            Item tmp = inv->items[i];
            inv->items[i] = inv->items[min_idx];
            inv->items[min_idx] = tmp;
        }
    }
}

/* ----------- Busca binária (vetor) ----------- */
/* busca por nome em vetor ordenado por name (key==0). retorna index ou -1 */
int binary_search_by_name(const InventoryArray *inv, const char *name) {
    int lo = 0, hi = inv->count - 1;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        int cmp = strcmp(inv->items[mid].name, name);
        if (cmp == 0) return mid;
        else if (cmp < 0) lo = mid + 1;
        else hi = mid - 1;
    }
    return -1;
}

/* ----------- Fases do jogo ----------- */

/* Fase 1: Chegada — coleta inicial com inventário vetor */
void phase_arrival(InventoryArray *inv) {
    printf("\n=== FASE 1: Chegada à ilha ===\n");
    printf("Você acorda na praia. Hora de recolher suprimentos básicos.\n");
    int n = 4 + rand()%4; /* itens recolhidos */
    printf("Você encontra %d itens espalhados. Coletando...\n", n);
    for (int i=0;i<n;i++) {
        Item it = random_item();
        add_item_array(inv, it);
        printf(" Encontrado: ");
        print_item(&it);
    }
    printf("Coleta inicial concluída.\n");
    print_inventory_array(inv);
}

/* Fase 2: Sobrevivência — usar lista encadeada para alternativa e comparar */
void phase_survival(InventoryArray *invArr, InventoryList *invList) {
    printf("\n=== FASE 2: Sobrevivência e experimentos com estruturas ===\n");
    printf("Agora você tenta organizar melhor os itens e fabricar ferramentas.\n");

    /* Popula a lista encadeada com os mesmos itens que o vetor (simulação) */
    for (int i=0;i<invArr->count;i++) {
        add_item_list(invList, invArr->items[i]);
    }
    printf("Inventário copiado para lista encadeada.\n");

    /* Simulação de performance: buscar um item repetidamente no vetor vs lista */
    if (invArr->count == 0) {
        printf("Inventario vazio — nada para comparar.\n");
        return;
    }
    const char *target = invArr->items[rand() % invArr->count].name;
    ItemType targetType = invArr->items[0].type;

    printf("Comparando tempo de busca por \"%s\" (vetor vs lista) com 10000 tentativas...\n", target);

    const int TRIES = 10000;
    clock_t start, end;
    volatile int found=0;

    start = clock();
    for (int i=0;i<TRIES;i++) {
        int idx = find_index_array(invArr, target, targetType);
        if (idx >= 0) found++;
    }
    end = clock();
    double time_vec = (double)(end - start)/CLOCKS_PER_SEC;

    start = clock();
    for (int i=0;i<TRIES;i++) {
        Node *p = invList->head;
        while (p) {
            if (strcmp(p->item.name, target)==0 && p->item.type==targetType) break;
            p = p->next;
        }
        if (p) found++;
    }
    end = clock();
    double time_list = (double)(end - start)/CLOCKS_PER_SEC;

    printf("Tempo vetor: %.6f s | tempo lista ligada: %.6f s\n", time_vec, time_list);
    printf("Observação: para buscas lineares em dados sem ordenação o custo é O(n) para ambos; vetor tem vantagem de localidade de memória.\n");

    /* Oferecer crafting: combinar itens para fabricar uma corda (exemplo) */
    printf("\nTentativa de crafting: construir 'Rope' (precisa: 2x Roots ou 1x Rope já presente)\n");
    int removed = remove_item_array(invArr, "Roots", FOOD, 2);
    if (removed == 2) {
        Item rope;
        strncpy(rope.name, "Rope", NAME_LEN-1);
        rope.type = TOOL;
        rope.priority = 3;
        rope.quantity = 1;
        add_item_array(invArr, rope);
        add_item_list(invList, rope);
        printf("Crafting bem-sucedido: Rope criada.\n");
    } else {
        printf("Não foi possível craftar Rope (faltam Roots) — verifique inventário.\n");
    }

    print_inventory_array(invArr);
}

/* Fase 3: Construção da torre de fuga */
/* A torre exige uma lista de componentes; o jogador deve ter os itens. */
/* Requer que inventário esteja ordenado (por name ou priority) para usar busca binária. */
void phase_escape(InventoryArray *inv) {
    printf("\n=== FASE 3: Construção da Torre de Fuga ===\n");
    printf("Para construir a torre de fuga, você precisa dos seguintes componentes (exemplo):\n");
    const char *required_names[] = {"Rope", "Axe", "Spear", "Logs", "Rope"}; /* Logs pode representar madeira (fabricar) */
    Item required_items[5];
    int req_count = 0;

    /* Criamos requisitos com tipos e quantidades (simples) */
    strncpy(required_items[req_count].name, "Rope", NAME_LEN-1); required_items[req_count].type = TOOL; required_items[req_count].priority = 3; required_items[req_count].quantity = 2; req_count++;
    strncpy(required_items[req_count].name, "Axe", NAME_LEN-1); required_items[req_count].type = TOOL; required_items[req_count].priority = 2; required_items[req_count].quantity = 1; req_count++;
    strncpy(required_items[req_count].name, "Spear", NAME_LEN-1); required_items[req_count].type = WEAPON; required_items[req_count].priority = 4; required_items[req_count].quantity = 1; req_count++;
    strncpy(required_items[req_count].name, "Logs", NAME_LEN-1); required_items[req_count].type = TOOL; required_items[req_count].priority = 1; required_items[req_count].quantity = 5; req_count++;

    /* Antes de usar busca binária, ordenamos por name */
    if (inv->count == 0) {
        printf("Seu inventário está vazio — não é possível construir a torre.\n");
        return;
    }
    selection_sort(inv, 0); /* ordena por nome */
    printf("Inventário ordenado por nome (necessário para busca binária):\n");
    print_inventory_array(inv);

    /* Tentar encontrar todos os requisitos */
    int all_ok = 1;
    for (int i=0;i<req_count;i++) {
        int idx = binary_search_by_name(inv, required_items[i].name);
        int have = 0;
        if (idx >= 0) have = inv->items[idx].quantity;
        if (have >= required_items[i].quantity) {
            printf(" Requisito OK: %s (precisa %d, tem %d)\n", required_items[i].name, required_items[i].quantity, have);
        } else {
            printf(" Requisito FALHOU: %s (precisa %d, tem %d)\n", required_items[i].name, required_items[i].quantity, have);
            all_ok = 0;
        }
    }

    if (!all_ok) {
        printf("\nVocê não tem todos os componentes necessários. Tente coletar/arrumar mais itens (buscar, craftar).\n");
        /* Oferece fabricar Logs a partir de Axe e Tools se possível */
        int idxAxe = binary_search_by_name(inv, "Axe");
        if (idxAxe >= 0 && inv->items[idxAxe].quantity > 0) {
            printf("Você possui um Axe — pode cortar madeira. Gerando 3 Logs.\n");
            Item logs; strncpy(logs.name, "Logs", NAME_LEN-1); logs.type = TOOL; logs.priority = 1; logs.quantity = 3;
            add_item_array(inv, logs);
            printf("Logs adicionados. Refaça a tentativa de construir a torre.\n");
            print_inventory_array(inv);
        } else {
            printf("Sem Axe não é possível fabricar Logs automaticamente.\n");
        }
    } else {
        /* consome os itens (removal) */
        for (int i=0;i<req_count;i++) {
            remove_item_array(inv, required_items[i].name, required_items[i].type, required_items[i].quantity);
        }
        printf("\nTodos os componentes consumidos. Você construiu a torre de fuga com sucesso!\n");
        printf("A torre permite que você sinalize resgate e escape da ilha. Parabéns, sobrevivente!\n");
    }
}

/* ----------- Menu principal e loop do jogo ----------- */

void show_main_menu() {
    printf("\n=== MENU PRINCIPAL ===\n");
    printf("1) Exibir inventário\n");
    printf("2) Ordenar inventário (Selection Sort)\n");
    printf("3) Buscar item por nome (binary search requer ordenado por nome)\n");
    printf("4) Coletar item aleatório (quick loot)\n");
    printf("5) Remover item (usar/descartar)\n");
    printf("6) Fase 1: Chegada (coleta automática)\n");
    printf("7) Fase 2: Sobrevivência (lista encadeada e crafting)\n");
    printf("8) Fase 3: Construção da torre de fuga\n");
    printf("9) Mostrar lista encadeada (cópia alternativa)\n");
    printf("0) Sair\n");
    printf("Escolha: ");
}

void quick_add_prompt(InventoryArray *inv, InventoryList *list) {
    Item it = random_item();
    add_item_array(inv, it);
    add_item_list(list, it);
    printf("Item coletado: "); print_item(&it);
}

/* leitura segura */
void read_line(char *buf, int n) {
    if (!fgets(buf, n, stdin)) { buf[0]='\0'; return; }
    size_t L = strlen(buf);
    if (L>0 && buf[L-1]=='\n') buf[L-1]='\0';
}

int main() {
    srand((unsigned)time(NULL));
    InventoryArray inv;
    InventoryList ilist;
    init_inventory_array(&inv);
    init_inventory_list(&ilist);

    printf("=== Sobrevivente da Programação: Ilha Hostil ===\n");
    printf("Bem-vindo, sobrevivente. Boa sorte.\n");

    int running = 1;
    while (running) {
        show_main_menu();
        int choice;
        if (scanf("%d", &choice) != 1) { /* limpar entrada */
            printf("Entrada inválida.\n");
            int c; while ((c=getchar())!='\n' && c!=EOF) {}
            continue;
        }
        int c; while ((c=getchar())!='\n' && c!=EOF) {} /* flush newline */

        switch (choice) {
            case 1:
                selection_sort(&inv, 1); /* opcional: ordenar por tipo para melhor visualização */
                print_inventory_array(&inv);
                break;
            case 2: {
                printf("Escolha chave de ordenação: 0=name, 1=type, 2=priority: ");
                int key = 0;
                if (scanf("%d", &key) != 1) { int ch; while ((ch=getchar())!='\n' && ch!=EOF) {} printf("Entrada inválida.\n"); break;}
                while ((c=getchar())!='\n' && c!=EOF) {}
                selection_sort(&inv, key);
                printf("Inventário ordenado.\n");
                print_inventory_array(&inv);
                break;
            }
            case 3: {
                if (inv.count == 0) { printf("Inventário vazio.\n"); break; }
                char name[NAME_LEN];
                printf("Digite nome do item a buscar (case-sensitive): ");
                read_line(name, NAME_LEN);
                /* assume user sorted by name */
                int idx = binary_search_by_name(&inv, name);
                if (idx >= 0) {
                    printf("Item encontrado:\n");
                    print_item(&inv.items[idx]);
                } else {
                    printf("Item não encontrado (verifique ordenação por nome antes de usar busca binária).\n");
                }
                break;
            }
            case 4:
                quick_add_prompt(&inv, &ilist);
                break;
            case 5: {
                if (inv.count==0) { printf("Inventário vazio.\n"); break; }
                char name[NAME_LEN];
                int qty;
                printf("Nome do item a remover: ");
                read_line(name, NAME_LEN);
                printf("Quantidade: ");
                if (scanf("%d", &qty) != 1) { int ch; while ((ch=getchar())!='\n' && ch!=EOF) {} printf("Entrada inválida.\n"); break;}
                while ((c=getchar())!='\n' && c!=EOF) {}
                /* tipo detection: try find by name */
                int idx = -1;
                for (int i=0;i<inv.count;i++) if (strcmp(inv.items[i].name, name)==0) { idx = i; break;}
                if (idx==-1) { printf("Item não encontrado.\n"); break; }
                int removed = remove_item_array(&inv, name, inv.items[idx].type, qty);
                if (removed > 0) {
                    printf("Removido %d de %s\n", removed, name);
                } else printf("Nada removido.\n");
                break;
            }
            case 6:
                phase_arrival(&inv);
                break;
            case 7:
                /* copiar current inv to ilist fresh */
                free_list(&ilist);
                init_inventory_list(&ilist);
                phase_survival(&inv, &ilist);
                break;
            case 8:
                phase_escape(&inv);
                break;
            case 9:
                print_inventory_list(&ilist);
                break;
            case 0:
                running = 0;
                break;
            default:
                printf("Opção inválida.\n");
        }
    }

    free_list(&ilist);
    printf("Saindo. Até a próxima, sobrevivente.\n");
    return 0;
}
