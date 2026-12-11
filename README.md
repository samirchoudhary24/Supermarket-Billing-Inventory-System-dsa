# Supermarket Billing & Inventory System (C)

A console-based supermarket management program written in **C**. It manages
product inventory and generates customer bills using **linked lists**, with
**searching** and **sorting** built in. All data is saved to text files, so
nothing is lost when you close the program.

---

## Features

| Module        | What it does |
|---------------|--------------|
| **Inventory** | Add, display, update, restock and delete products |
| **Searching** | Search by Product ID, or by name (partial, case-insensitive match) |
| **Sorting**   | Sort inventory by ID / Name / Price / Quantity, ascending or descending |
| **Billing**   | Build a cart, apply discount, add GST, take payment, print invoice, auto-deduct stock |
| **Reports**   | Low-stock report, total stock value, sales history with grand total |
| **Storage**   | Auto-save to files after every change; auto-load on start |

---

## Concepts Used

### 1. Linked Lists
* **Inventory list** - `Product` nodes (`id, name, price, qty, next`).
* **Cart / bill list** - `BillItem` nodes built while billing a customer.
* Operations implemented: insertion at tail, traversal, deletion of a node
  (with pointer to previous node), and freeing the whole list.

### 2. Searching - Linear Search
* `findById()` walks the list comparing IDs.
* `searchByNameList()` walks the list and does a case-insensitive substring match.
* *Why not binary search?* Binary search needs random access (indexing), which a
  linked list does not provide, so linear search O(n) is the correct choice here.

### 3. Sorting - Merge Sort on a Linked List
* `splitList()` finds the middle using slow/fast pointers.
* `mergeSort()` recursively sorts both halves; `mergeLists()` merges them.
* Time complexity **O(n log n)**, **stable**, and needs **no extra array** -
  nodes are only re-linked. Merge sort is the standard choice for linked lists.

---

## Project Files

```
supermarket/
|-- supermarket.c     # complete source code
|-- README.md         # this file
|
|-- inventory.txt     # (auto-created) products   -> id|name|price|qty
|-- sales.txt         # (auto-created) sales log  -> bill|date|items|subtotal|discount|gst|total
|-- billno.txt        # (auto-created) last bill number
```

---

## How to Compile and Run

### Linux / macOS
```bash
gcc -Wall -Wextra -o supermarket supermarket.c
./supermarket
```

### Windows (MinGW / Code::Blocks / Dev-C++)
```bash
gcc -Wall -Wextra -o supermarket.exe supermarket.c
supermarket.exe
```

No external libraries are required - only the C standard library.

---

## Menu Guide

```
1.  Add product              7.  Delete product
2.  Display inventory        8.  Sort inventory
3.  Search product by ID     9.  Low stock report
4.  Search product by name   10. Create bill (billing counter)
5.  Update product           11. Sales history
6.  Restock product          0.  Exit
```

### Billing workflow (option 10)
1. Enter a **Product ID** and a **quantity**. Repeat for every item.
   * `0`  -> finish adding items
   * `-1` -> cancel the bill
   * `-2` -> search a product by name (if the customer doesn't know the ID)
2. Enter a **discount %** (0 for none).
3. The invoice is shown with Subtotal, Discount, **GST (5%)** and Grand Total.
4. Confirm the sale, enter the amount received, and the **change** is shown.
5. Stock is deducted, the bill is logged in `sales.txt`, and the bill number increases.

If you cancel before confirming, **stock is not changed**.

### Bill calculation
```
Discount   = Subtotal x Discount% / 100
Taxable    = Subtotal - Discount
GST        = Taxable x 5 / 100
Grand Total= Taxable + GST
```

---

## Sample Run

```
Enter your choice: 1
Product ID (1-99999): 101
Product name: Basmati Rice 1kg
Price (Rs): 120
Quantity in stock: 50
Product added successfully.

Enter your choice: 10
Product ID: 101
Basmati Rice 1kg  @ Rs 120.00   (available: 50)
Quantity: 7
...
=============================================================
                  SUPERMARKET - TAX INVOICE
=============================================================
Bill No : 1001
No.  Item                             Price   Qty      Amount
1    Basmati Rice 1kg                120.00     7      840.00
2    Amul Milk 500ml                  28.00     3       84.00
3    Maggi Noodles                    14.00    10      140.00
-------------------------------------------------------------
Subtotal:                                          1064.00
Discount:                                          -106.40
GST @ 5.0%:                                          47.88
GRAND TOTAL (Rs):                                  1005.48
```

---

## Configuration

Edit these `#define`s at the top of `supermarket.c`:

| Macro       | Default | Meaning |
|-------------|---------|---------|
| `GST_RATE`  | `5.0f`  | GST percentage added on every bill |
| `LOW_STOCK` | `10`    | Items with quantity at or below this are flagged `<-- LOW` |
| `NAME_LEN`  | `50`    | Maximum product name length |

---

## Error Handling and Safety
* All numeric input is validated (letters, empty input and out-of-range values are rejected).
* Duplicate product IDs are blocked.
* Billing cannot sell more than the available stock (including items already in the cart).
* The `|` character is removed from product names because it is the file separator.
* All dynamically allocated memory is freed on exit (checked clean with AddressSanitizer).

---

## Possible Improvements
* Multiple tax slabs per product / product categories
* Expiry-date tracking
* User login for admin vs. cashier
* Save each full bill (item-wise) to a separate file
* Replace flat files with SQLite

---

*Language: C (C99) - Data structure: Singly Linked List - Algorithms: Linear Search, Merge Sort*
