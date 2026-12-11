#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#define NAME_LEN     50
#define GST_RATE     5.0f
#define LOW_STOCK    10
#define INV_FILE     "inventory.txt"
#define SALES_FILE   "sales.txt"
#define BILLNO_FILE  "billno.txt"

typedef struct Product {
    int   id;
    char  name[NAME_LEN];
    float price;
    int   qty;
    struct Product *next;
} Product;

typedef struct BillItem {
    int   id;
    char  name[NAME_LEN];
    float price;
    int   qty;
    struct BillItem *next;
} BillItem;

static void readLine(const char *prompt, char *buf, size_t n)
{
    printf("%s", prompt);
    if (!fgets(buf, (int)n, stdin)) {
        printf("\nInput closed. Exiting.\n");
        exit(0);
    }
    size_t len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
    } else {
        int c;
        while ((c = getchar()) != '\n' && c != EOF) { }
    }
}

static int readInt(const char *prompt, int min, int max)
{
    char buf[64], *end;
    long v;
    for (;;) {
        readLine(prompt, buf, sizeof buf);
        v = strtol(buf, &end, 10);
        while (*end == ' ' || *end == '\t') end++;
        if (end != buf && *end == '\0' && v >= min && v <= max)
            return (int)v;
        printf("  Invalid input. Enter a whole number between %d and %d.\n", min, max);
    }
}

static float readFloat(const char *prompt, float min, float max)
{
    char buf[64], *end;
    double v;
    for (;;) {
        readLine(prompt, buf, sizeof buf);
        v = strtod(buf, &end);
        while (*end == ' ' || *end == '\t') end++;
        if (end != buf && *end == '\0' && v >= min && v <= max)
            return (float)v;
        printf("  Invalid input. Enter a number between %.2f and %.2f.\n", min, max);
    }
}

static int readYesNo(const char *prompt)
{
    char buf[16];
    for (;;) {
        readLine(prompt, buf, sizeof buf);
        if (buf[0] == 'y' || buf[0] == 'Y') return 1;
        if (buf[0] == 'n' || buf[0] == 'N') return 0;
        printf("  Please type y or n.\n");
    }
}

static void readName(const char *prompt, char *name)
{
    char buf[NAME_LEN];
    for (;;) {
        readLine(prompt, buf, sizeof buf);
        for (char *p = buf; *p; p++)
            if (*p == '|') *p = ' ';

        char *s = buf;
        while (*s == ' ') s++;

        size_t len = strlen(s);
        while (len > 0 && s[len - 1] == ' ') s[--len] = '\0';
        if (len > 0) {
            strcpy(name, s);
            return;
        }
        printf("  Name cannot be empty.\n");
    }
}

static int strcmpIC(const char *a, const char *b)
{
    while (*a && *b) {
        int ca = tolower((unsigned char)*a);
        int cb = tolower((unsigned char)*b);
        if (ca != cb) return ca - cb;
        a++; b++;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

static int containsIC(const char *hay, const char *needle)
{
    size_t n = strlen(needle);
    if (n == 0) return 1;
    for (; *hay; hay++) {
        size_t i = 0;
        while (i < n && hay[i] &&
               tolower((unsigned char)hay[i]) == tolower((unsigned char)needle[i]))
            i++;
        if (i == n) return 1;
    }
    return 0;
}

static Product *createProduct(int id, const char *name, float price, int qty)
{
    Product *p = (Product *)malloc(sizeof(Product));
    if (!p) {
        printf("Memory allocation failed!\n");
        exit(1);
    }
    p->id = id;
    strncpy(p->name, name, NAME_LEN - 1);
    p->name[NAME_LEN - 1] = '\0';
    p->price = price;
    p->qty = qty;
    p->next = NULL;
    return p;
}

static void appendProduct(Product **head, Product *node)
{
    if (!*head) { *head = node; return; }
    Product *t = *head;
    while (t->next) t = t->next;
    t->next = node;
}

static void freeInventory(Product *head)
{
    while (head) {
        Product *t = head;
        head = head->next;
        free(t);
    }
}

static Product *findById(Product *head, int id)
{
    for (; head; head = head->next)
        if (head->id == id) return head;
    return NULL;
}

static void saveInventory(Product *head)
{
    FILE *fp = fopen(INV_FILE, "w");
    if (!fp) {
        printf("Warning: could not save to %s\n", INV_FILE);
        return;
    }
    for (; head; head = head->next)
        fprintf(fp, "%d|%s|%.2f|%d\n", head->id, head->name, head->price, head->qty);
    fclose(fp);
}

static Product *loadInventory(void)
{
    Product *head = NULL;
    FILE *fp = fopen(INV_FILE, "r");
    char line[256];
    if (!fp) return NULL;

    while (fgets(line, sizeof line, fp)) {
        int id, qty;
        float price;
        char name[NAME_LEN];
        char *tok = strtok(line, "|");
        if (!tok) continue;
        id = atoi(tok);
        tok = strtok(NULL, "|");
        if (!tok) continue;
        strncpy(name, tok, NAME_LEN - 1);
        name[NAME_LEN - 1] = '\0';
        tok = strtok(NULL, "|");
        if (!tok) continue;
        price = (float)atof(tok);
        tok = strtok(NULL, "|\n");
        if (!tok) continue;
        qty = atoi(tok);
        if (!findById(head, id))
            appendProduct(&head, createProduct(id, name, price, qty));
    }
    fclose(fp);
    return head;
}

static int loadBillNo(void)
{
    int n = 1000;
    FILE *fp = fopen(BILLNO_FILE, "r");
    if (fp) {
        if (fscanf(fp, "%d", &n) != 1) n = 1000;
        fclose(fp);
    }
    return n;
}

static void saveBillNo(int n)
{
    FILE *fp = fopen(BILLNO_FILE, "w");
    if (fp) {
        fprintf(fp, "%d\n", n);
        fclose(fp);
    }
}

static void printHeader(void)
{
    printf("\n%-6s %-28s %10s %8s\n", "ID", "Product Name", "Price(Rs)", "Qty");
    printf("---------------------------------------------------------\n");
}

static void printProductRow(const Product *p)
{
    printf("%-6d %-28s %10.2f %8d%s\n", p->id, p->name, p->price, p->qty,
           p->qty <= LOW_STOCK ? "  <-- LOW" : "");
}

static void displayInventory(Product *head)
{
    int count = 0;
    double value = 0.0;
    if (!head) {
        printf("\nInventory is empty.\n");
        return;
    }
    printHeader();
    for (Product *p = head; p; p = p->next) {
        printProductRow(p);
        count++;
        value += (double)p->price * p->qty;
    }
    printf("---------------------------------------------------------\n");
    printf("Total products: %d    Total stock value: Rs %.2f\n", count, value);
}

static void addProduct(Product **head)
{
    int id;
    char name[NAME_LEN];
    float price;
    int qty;

    printf("\n--- Add New Product ---\n");
    id = readInt("Product ID (1-99999): ", 1, 99999);
    if (findById(*head, id)) {
        printf("A product with ID %d already exists.\n", id);
        return;
    }
    readName("Product name: ", name);
    price = readFloat("Price (Rs): ", 0.01f, 1000000.0f);
    qty = readInt("Quantity in stock: ", 0, 1000000);

    appendProduct(head, createProduct(id, name, price, qty));
    saveInventory(*head);
    printf("Product added successfully.\n");
}

static void searchById(Product *head)
{
    int id = readInt("\nEnter Product ID to search: ", 1, 99999);
    Product *p = findById(head, id);
    if (p) {
        printHeader();
        printProductRow(p);
    } else {
        printf("No product found with ID %d.\n", id);
    }
}

static int searchByNameList(Product *head, const char *key)
{
    int found = 0;
    for (Product *p = head; p; p = p->next) {
        if (containsIC(p->name, key)) {
            if (!found) printHeader();
            printProductRow(p);
            found++;
        }
    }
    return found;
}

static void searchByName(Product *head)
{
    char key[NAME_LEN];
    readLine("\nEnter name (or part of it): ", key, sizeof key);
    if (searchByNameList(head, key) == 0)
        printf("No product matches \"%s\".\n", key);
}

static void updateProduct(Product *head)
{
    int id = readInt("\nEnter Product ID to update: ", 1, 99999);
    Product *p = findById(head, id);
    if (!p) {
        printf("No product found with ID %d.\n", id);
        return;
    }
    printHeader();
    printProductRow(p);

    printf("\nWhat do you want to update?\n");
    printf("  1. Name\n  2. Price\n  3. Quantity\n  0. Cancel\n");
    switch (readInt("Choice: ", 0, 3)) {
        case 1: readName("New name: ", p->name); break;
        case 2: p->price = readFloat("New price (Rs): ", 0.01f, 1000000.0f); break;
        case 3: p->qty = readInt("New quantity: ", 0, 1000000); break;
        default: return;
    }
    saveInventory(head);
    printf("Product updated.\n");
}

static void restockProduct(Product *head)
{
    int id = readInt("\nEnter Product ID to restock: ", 1, 99999);
    Product *p = findById(head, id);
    if (!p) {
        printf("No product found with ID %d.\n", id);
        return;
    }
    printf("Current stock of %s: %d\n", p->name, p->qty);
    int add = readInt("Units to add: ", 1, 1000000);
    p->qty += add;
    saveInventory(head);
    printf("Stock updated. New quantity: %d\n", p->qty);
}

static void deleteProduct(Product **head)
{
    int id = readInt("\nEnter Product ID to delete: ", 1, 99999);
    Product *cur = *head, *prev = NULL;
    while (cur && cur->id != id) {
        prev = cur;
        cur = cur->next;
    }
    if (!cur) {
        printf("No product found with ID %d.\n", id);
        return;
    }
    printHeader();
    printProductRow(cur);
    if (!readYesNo("Delete this product? (y/n): ")) {
        printf("Cancelled.\n");
        return;
    }
    if (prev) prev->next = cur->next;
    else      *head = cur->next;
    free(cur);
    saveInventory(*head);
    printf("Product deleted.\n");
}

static void lowStockReport(Product *head)
{
    int found = 0;
    printf("\n--- Low Stock Report (qty <= %d) ---\n", LOW_STOCK);
    for (Product *p = head; p; p = p->next) {
        if (p->qty <= LOW_STOCK) {
            if (!found) printHeader();
            printProductRow(p);
            found++;
        }
    }
    if (!found) printf("All products are sufficiently stocked.\n");
}

static int compareProducts(const Product *a, const Product *b, int key)
{
    switch (key) {
        case 1: return (a->id > b->id) - (a->id < b->id);
        case 2: return strcmpIC(a->name, b->name);
        case 3: return (a->price > b->price) - (a->price < b->price);
        case 4: return (a->qty > b->qty) - (a->qty < b->qty);
    }
    return 0;
}

static Product *mergeLists(Product *a, Product *b, int key, int desc)
{
    Product dummy, *tail = &dummy;
    dummy.next = NULL;
    while (a && b) {
        int c = compareProducts(a, b, key);
        if (desc) c = -c;
        if (c <= 0) { tail->next = a; a = a->next; }
        else        { tail->next = b; b = b->next; }
        tail = tail->next;
    }
    tail->next = a ? a : b;
    return dummy.next;
}

static void splitList(Product *src, Product **front, Product **back)
{
    Product *slow = src, *fast = src->next;
    while (fast) {
        fast = fast->next;
        if (fast) {
            slow = slow->next;
            fast = fast->next;
        }
    }
    *front = src;
    *back = slow->next;
    slow->next = NULL;
}

static Product *mergeSort(Product *head, int key, int desc)
{
    if (!head || !head->next) return head;
    Product *a, *b;
    splitList(head, &a, &b);
    a = mergeSort(a, key, desc);
    b = mergeSort(b, key, desc);
    return mergeLists(a, b, key, desc);
}

static void sortInventory(Product **head)
{
    if (!*head) {
        printf("\nInventory is empty.\n");
        return;
    }
    printf("\n--- Sort Inventory ---\n");
    printf("  1. By Product ID\n  2. By Name\n  3. By Price\n  4. By Quantity\n  0. Cancel\n");
    int key = readInt("Sort by: ", 0, 4);
    if (key == 0) return;
    printf("  1. Ascending\n  2. Descending\n");
    int desc = (readInt("Order: ", 1, 2) == 2);

    *head = mergeSort(*head, key, desc);
    saveInventory(*head);
    printf("Inventory sorted.\n");
    displayInventory(*head);
}

static void freeCart(BillItem *c)
{
    while (c) {
        BillItem *t = c;
        c = c->next;
        free(t);
    }
}

static int qtyInCart(BillItem *cart, int id)
{
    for (; cart; cart = cart->next)
        if (cart->id == id) return cart->qty;
    return 0;
}

static void addToCart(BillItem **cart, const Product *p, int qty)
{
    for (BillItem *c = *cart; c; c = c->next) {
        if (c->id == p->id) {
            c->qty += qty;
            return;
        }
    }
    BillItem *n = (BillItem *)malloc(sizeof(BillItem));
    if (!n) {
        printf("Memory allocation failed!\n");
        exit(1);
    }
    n->id = p->id;
    strcpy(n->name, p->name);
    n->price = p->price;
    n->qty = qty;
    n->next = NULL;

    if (!*cart) { *cart = n; return; }
    BillItem *t = *cart;
    while (t->next) t = t->next;
    t->next = n;
}

static void printCart(BillItem *cart)
{
    int sn = 1;
    printf("\n%-4s %-28s %9s %5s %11s\n", "No.", "Item", "Price", "Qty", "Amount");
    printf("-------------------------------------------------------------\n");
    for (; cart; cart = cart->next, sn++)
        printf("%-4d %-28s %9.2f %5d %11.2f\n", sn, cart->name, cart->price,
               cart->qty, cart->price * cart->qty);
    printf("-------------------------------------------------------------\n");
}

static void getTimeString(char *out, size_t n)
{
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    strftime(out, n, "%d-%m-%Y %H:%M:%S", tm);
}

static void billing(Product *head)
{
    BillItem *cart = NULL;
    int id, qty;

    if (!head) {
        printf("\nInventory is empty. Add products first.\n");
        return;
    }

    printf("\n--- New Bill ---\n");
    printf("Enter product ID.  (0 = finish, -1 = cancel bill, -2 = search by name)\n");

    for (;;) {
        id = readInt("\nProduct ID: ", -2, 99999);
        if (id == 0) break;
        if (id == -1) {
            freeCart(cart);
            printf("Bill cancelled.\n");
            return;
        }
        if (id == -2) {
            char key[NAME_LEN];
            readLine("Search name: ", key, sizeof key);
            if (searchByNameList(head, key) == 0)
                printf("No product matches \"%s\".\n", key);
            continue;
        }

        Product *p = findById(head, id);
        if (!p) {
            printf("No product found with ID %d.\n", id);
            continue;
        }
        int available = p->qty - qtyInCart(cart, id);
        printf("%s  @ Rs %.2f   (available: %d)\n", p->name, p->price, available);
        if (available <= 0) {
            printf("Out of stock!\n");
            continue;
        }
        qty = readInt("Quantity: ", 1, available);
        addToCart(&cart, p, qty);
        printf("Added.\n");
    }

    if (!cart) {
        printf("No items in the bill.\n");
        return;
    }

    double subtotal = 0.0;
    for (BillItem *c = cart; c; c = c->next)
        subtotal += (double)c->price * c->qty;

    float discPct = readFloat("Discount % (0 for none): ", 0.0f, 100.0f);
    double discount = subtotal * discPct / 100.0;
    double taxable  = subtotal - discount;
    double gst      = taxable * GST_RATE / 100.0;
    double total    = taxable + gst;

    int billNo = loadBillNo() + 1;
    char when[32];
    getTimeString(when, sizeof when);

    printf("\n=============================================================\n");
    printf("                  SUPERMARKET - TAX INVOICE\n");
    printf("=============================================================\n");
    printf("Bill No : %d\nDate    : %s\n", billNo, when);
    printCart(cart);
    printf("%-40s %17.2f\n", "Subtotal:", subtotal);
    printf("%-40s %17.2f\n", "Discount:", -discount);
    printf("Taxable amount:%-25s %17.2f\n", "", taxable);
    printf("GST @ %.1f%%:%-28s %17.2f\n", GST_RATE, "", gst);
    printf("-------------------------------------------------------------\n");
    printf("%-40s %17.2f\n", "GRAND TOTAL (Rs):", total);
    printf("=============================================================\n");

    if (!readYesNo("Confirm and complete this sale? (y/n): ")) {
        freeCart(cart);
        printf("Sale cancelled. Stock unchanged.\n");
        return;
    }

    float paid = readFloat("Amount received (Rs): ", (float)total, 100000000.0f);
    printf("Change to return: Rs %.2f\n", paid - total);

    int items = 0;
    for (BillItem *c = cart; c; c = c->next) {
        Product *p = findById(head, c->id);
        if (p) p->qty -= c->qty;
        items += c->qty;
    }
    saveInventory(head);
    saveBillNo(billNo);

    FILE *fp = fopen(SALES_FILE, "a");
    if (fp) {
        fprintf(fp, "%d|%s|%d|%.2f|%.2f|%.2f|%.2f\n",
                billNo, when, items, subtotal, discount, gst, total);
        fclose(fp);
    }

    freeCart(cart);
    printf("\nThank you for shopping with us!\n");
}

static void salesHistory(void)
{
    FILE *fp = fopen(SALES_FILE, "r");
    char line[256];
    int count = 0;
    double grand = 0.0;

    if (!fp) {
        printf("\nNo sales recorded yet.\n");
        return;
    }
    printf("\n%-8s %-20s %6s %11s %10s %9s %11s\n",
           "Bill#", "Date & Time", "Items", "Subtotal", "Discount", "GST", "Total");
    printf("---------------------------------------------------------------------------------\n");
    while (fgets(line, sizeof line, fp)) {
        int billNo, items;
        char when[32];
        double sub, disc, gst, total;
        char *tok = strtok(line, "|");
        if (!tok) continue;
        billNo = atoi(tok);
        if (!(tok = strtok(NULL, "|"))) continue;
        strncpy(when, tok, sizeof when - 1);
        when[sizeof when - 1] = '\0';
        if (!(tok = strtok(NULL, "|"))) continue;
        items = atoi(tok);
        if (!(tok = strtok(NULL, "|"))) continue;
        sub = atof(tok);
        if (!(tok = strtok(NULL, "|"))) continue;
        disc = atof(tok);
        if (!(tok = strtok(NULL, "|"))) continue;
        gst = atof(tok);
        if (!(tok = strtok(NULL, "|\n"))) continue;
        total = atof(tok);

        printf("%-8d %-20s %6d %11.2f %10.2f %9.2f %11.2f\n",
               billNo, when, items, sub, disc, gst, total);
        grand += total;
        count++;
    }
    fclose(fp);
    printf("---------------------------------------------------------------------------------\n");
    printf("Bills: %d      Total sales: Rs %.2f\n", count, grand);
}

static void showMenu(void)
{
    printf("\n==============================================\n");
    printf("   SUPERMARKET BILLING & INVENTORY SYSTEM\n");
    printf("==============================================\n");
    printf("  1.  Add product\n");
    printf("  2.  Display inventory\n");
    printf("  3.  Search product by ID\n");
    printf("  4.  Search product by name\n");
    printf("  5.  Update product\n");
    printf("  6.  Restock product\n");
    printf("  7.  Delete product\n");
    printf("  8.  Sort inventory\n");
    printf("  9.  Low stock report\n");
    printf("  10. Create bill (billing counter)\n");
    printf("  11. Sales history\n");
    printf("  0.  Exit\n");
    printf("----------------------------------------------\n");
}

int main(void)
{
    Product *inventory = loadInventory();
    int choice;

    printf("Loaded inventory from %s.\n", INV_FILE);

    do {
        showMenu();
        choice = readInt("Enter your choice: ", 0, 11);
        switch (choice) {
            case 1:  addProduct(&inventory);        break;
            case 2:  displayInventory(inventory);   break;
            case 3:  searchById(inventory);         break;
            case 4:  searchByName(inventory);       break;
            case 5:  updateProduct(inventory);      break;
            case 6:  restockProduct(inventory);     break;
            case 7:  deleteProduct(&inventory);     break;
            case 8:  sortInventory(&inventory);     break;
            case 9:  lowStockReport(inventory);     break;
            case 10: billing(inventory);            break;
            case 11: salesHistory();                break;
            case 0:  printf("\nSaving data... Goodbye!\n"); break;
        }
    } while (choice != 0);

    saveInventory(inventory);
    freeInventory(inventory);
    return 0;
}
