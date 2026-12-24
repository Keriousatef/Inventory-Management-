# Pharmacy Inventory Management System
by KERIOUS ATEF ADEL KHALIL
ID : 251005306


An Inventory Management System written in C, designed for managing pharmacy and medical stock. It supports product tracking, stock adjustments, low-stock alerts, sorting, sales invoicing, and persistent file storage.

# topics used 
1.  Structs
2.  Bubble Sorting
3.  Binary Search
4.  Pointers / Dynamic Allocation
5.  Strings
6.  Files
7.  Recursion

# Features

Product Management: Add new products with auto-generated IDs, barcodes, predefined medical categories, prices, and quantities.

View & Edit Inventory: Display all items in stock, or search for a specific item by ID to update its name, category, price, or quantity.

Sorting: Sort the inventory by ID, Name, Category, Price, or Quantity.

Stock In and out : Increase and decrease the quantity of an existing product.

Low Stock Check: Filter and display all products with quantities below a specified threshold.

Sales Invoicing: Create sales invoices that validate available stock, calculate item and grand totals, and automatically remove sold quantities from the inventory.

# C libraries used 

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdbool.h>
#include <errno.h>
#include <limits.h>
#include <math.h>



# Data files formate:

products.txt

id|barcode|name|category|price|quantity


invoices.txt

invoice_id|item_count|product_id|product_name|quantity_sold|unit_price|invoice_total


# Set up

save app.c with products.txt and invoices.txt in the same folder and run app.c
Note: Always use option 10. Exit to close the program so that your latest inventory and invoice changes are saved to disk.


