#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdbool.h>
#include <errno.h>
#include <limits.h>
#include <math.h>

#define PR_NUM_MAX 150
#define IN_NUM_MAX 150

void printMenu(void)
{
    printf("Welcome to the Inventory Management System\n");
    printf("1. Add Item\n"); // addProduct
    printf("2. Show Inventory\n"); // printProduct
    printf("3. Search and Edit Item\n"); // searchAndEditProduct
    printf("4. Search by Name\n"); // searchByName
    printf("5. Search by Category\n"); // searchByCategory
    printf("6. Sort Inventory\n"); // sortInventory 
    printf("7. Delete Item\n"); // removeProduct
    printf("8. Stock In\n"); // addStock 
    printf("9. stock Out\n"); // removeStock
    printf("10. Check Low Stock\n"); // lowStockCheck
    printf("11. Enter an invoice\n");// sellingInvoice
    printf("12. Show Invoices\n");// printInvoices
    printf("13. Show Stock Of A Product\n");
    printf("14. Exit\n");
}

struct Product{
    int id;
    unsigned long long barcode;
    char name[100];
    char category[100];
    double price;
    int quantity;
};

struct InvoiceItem {
    int productId;
    char productName[100];
    int quantitySold;
    double unitPrice;
    double itemTotal;   // price * quantitySold at the time of sale
};

struct Invoice {
    size_t in_id;
    size_t itemCount;
    struct InvoiceItem items[PR_NUM_MAX];
    double totalPrice;
};

const char *CATEGORIES[] = {
    "Pain and Inflammation", "Digestive System", "Cold, Cough and Allergy",
    "Antibiotic", "Vitamins and Supplements", "Heart and Blood", "Diabetes",
    "Nerves and Migraine", "Urinary and Sexual Health", "Skin and Mouth"
};
const size_t NUM_CATEGORIES = sizeof(CATEGORIES) / sizeof(CATEGORIES[0]);
// size of the array is 8bytes*10 slots divided by 8bytes = 10 slots

void readLine(char *buf, size_t size) {
    if (size == 0) 
        return;
    if (fgets(buf, (int)size, stdin) != NULL) {
        buf[strcspn(buf, "\r\n")] = '\0'; // strip trailing newline
        // strcspn -> finds index of \r\n the it is replaced by \0 "string terminator"
        // string complementary span
    } else {
        buf[0] = '\0';
    }
}

int readInt(const char *prompt) {
    char buf[128];
    printf("%s", prompt);
    if (fgets(buf, sizeof(buf), stdin) == NULL) {
         printf("Input error.\n");
         return -1;
        }
    buf[strcspn(buf, "\r\n")] = '\0';
    // strcspn -> finds index of \r\n the it is replaced by \0 "string terminator"
    errno = 0;
    char *end;
    long value = strtol(buf, &end, 10);

    if (buf[0] == '\0' || *end != '\0') {
    printf("Invalid integer. ");
    return -1;
    }
    if (errno == ERANGE || value < INT_MIN || value > INT_MAX) {
    printf("Integer out of range. ");
    return -1;
    }
    return (int)value;
}

double readDouble(const char *prompt) {
    char buf[128];
    printf("%s", prompt);
    if (fgets(buf, sizeof(buf), stdin) == NULL) {
        printf("Input error.\n");
        return -1;
    }

    buf[strcspn(buf, "\r\n")] = '\0';
    errno = 0;
    char *end;
    double value = strtod(buf, &end);

    if (buf[0] == '\0' || *end != '\0') {
        printf("Invalid number. ");
        return -1;
    }
    if (errno == ERANGE || !isfinite(value)) {
        printf("Number out of range. ");
        return -1;
    }

        return value;
}

unsigned long long readBarcode(const char *prompt) {
    char buf[128];
    printf("%s", prompt);
    if (fgets(buf, sizeof(buf), stdin) == NULL) {
        printf("Input error.\n");
        return 0;
    }
    buf[strcspn(buf, "\r\n")] = '\0';
    if (buf[0] == '\0' || buf[0] == '-') {
        printf("Invalid barcode. ");
        return 0;
        }

    errno = 0;
    char *end;
    unsigned long long value = strtoull(buf, &end, 10);
    if (errno == ERANGE || *end != '\0') {
        printf("Invalid barcode. ");
        return 0;
    }
        return value;
}

void printProduct(struct Product *product, size_t productCount)
{
    if (productCount == 0) {
        printf("No products to display.\n");
        return;
    }
    for (size_t i = 0; i < productCount; i++) {
        printf("ID: %d | Barcode: %llu | Name: %s | Category: %s | Price: %.2lf | Quantity: %d\n",
               product[i].id, product[i].barcode, product[i].name, product[i].category,
               product[i].price, product[i].quantity);
    }
}

void printInvoice(struct Invoice *Invoice){
    printf("Invoice #%zu: Total = %.2lf\n", Invoice->in_id, Invoice->totalPrice);
    for (size_t j = 0; j < Invoice->itemCount; j++) {
        struct InvoiceItem *item = &Invoice->items[j];
        printf("  Product ID: %d | Name: %s | Quantity Sold: %d | Unit Price: %.2lf | Item Total: %.2lf\n",
                   item->productId, item->productName, item->quantitySold, item->unitPrice, item->itemTotal);
    }
}

void printInvoices(struct Invoice *Invoices, size_t invoicesCount){
    for (size_t i = 0; i < invoicesCount; i++) {
        printInvoice(&Invoices[i]);
    }
}

void loadProducts(struct Product *product, size_t *productCount, size_t *nextProductId) {
    *productCount = 0;
    *nextProductId = 1;

    FILE *f = fopen("products.txt", "r");
    if (f == NULL) {
        printf("Error: could not open file for reading.\n");
        return;
    }

    char line[512];
    while (*productCount < PR_NUM_MAX && fgets(line, sizeof(line), f) != NULL) {

        struct Product temp = {0};
        if (sscanf(line, "%d|%llu|%99[^|]|%99[^|]|%lf|%d",
                   &temp.id, &temp.barcode, temp.name,
                   temp.category, &temp.price, &temp.quantity) != 6) {
            continue;
        }

        product[*productCount] = temp;
        (*productCount)++;

        if (temp.id > 0 && (size_t)temp.id >= *nextProductId) {
            *nextProductId = (size_t)temp.id + 1;
        }
    }

    fclose(f);
}

void saveProducts(struct Product product[], size_t n) {
    FILE *f = fopen("products.txt", "w");
    if (f == NULL){
        printf("Error: could not open file for writing.\n");
        return;
    }
    for (size_t i = 0; i < n; i++)
        fprintf(f, "%d|%llu|%s|%s|%.2lf|%d\n",
                product[i].id, product[i].barcode, product[i].name,
                product[i].category, product[i].price, product[i].quantity);
    fclose(f);
}

void loadInvoices(struct Invoice invoices[], size_t *invoiceCount, size_t *nextinvoiceId) {
    FILE *f = fopen("invoices.txt", "r");
    if (f == NULL) {
        printf("Error: could not open file for reading.\n");
        return;
    }

    *invoiceCount = 0;
    *nextinvoiceId = 1;
    char line[256];

    while (fgets(line, sizeof(line), f) != NULL) {
        struct InvoiceItem item = {0};
        size_t in_id = 0;
        size_t FinvoiceItemCount = 0;
        double totalPrice = 0.0;

        if (sscanf(line, "%zu|%zu|%d|%99[^|]|%d|%lf|%lf",
                   &in_id, &FinvoiceItemCount, &item.productId,
                   item.productName, &item.quantitySold,
                   &item.unitPrice, &totalPrice) != 7 || in_id == 0) {
            continue;
        }
        item.itemTotal = item.unitPrice * item.quantitySold;

        if (*invoiceCount == 0 || in_id != invoices[*invoiceCount - 1].in_id) {
            if (*invoiceCount >= IN_NUM_MAX) {
                break;
            }
            invoices[*invoiceCount] = (struct Invoice){0};
            invoices[*invoiceCount].in_id = in_id;
            invoices[*invoiceCount].totalPrice = totalPrice;
            (*invoiceCount)++;
            if (in_id >= *nextinvoiceId) {
                *nextinvoiceId = in_id + 1;
            }
        }

        struct Invoice *cur = &invoices[*invoiceCount - 1];
        if (cur->itemCount < PR_NUM_MAX) {
            cur->items[cur->itemCount] = item;
            cur->itemCount++;
        }
    }
    fclose(f);
}

void saveInvoices(struct Invoice invoices[], size_t invoiceCount) {
    FILE *f = fopen("invoices.txt", "w");
    if (f == NULL){
        printf("Error: could not open file for writing.\n");
        return;
    }
    for (size_t i = 0; i < invoiceCount; i++) {
        for (size_t j = 0; j < invoices[i].itemCount; j++) {
            const struct InvoiceItem *item = &invoices[i].items[j];
            fprintf(f, "%zu|%zu|%d|%s|%d|%.2lf|%.2lf\n",
            invoices[i].in_id, invoices[i].itemCount,
            item->productId, item->productName,
            item->quantitySold, item->unitPrice,
            invoices[i].totalPrice);
        }
    }
    fclose(f);
}

void addProduct(struct Product *inventory, size_t *productCount, size_t *nextProductId)
{
    if (*productCount == PR_NUM_MAX) {
        printf("Inventory is full. Cannot add more products.\n");
        return;
    }

    struct Product newProduct = {0};
    newProduct.id = (int)*nextProductId;

    do {
        printf("Enter product name:\n");
        readLine(newProduct.name, sizeof(newProduct.name));
        // this is better than gets(newProduct.name);
    } while (newProduct.name[0] == '\0' || strchr(newProduct.name, '|') != NULL);

    int categoryChoice = 0;
    do {
        printf("Enter product category:\n"); 
        for (size_t i = 0; i < NUM_CATEGORIES; i++) {
            printf("%zu. %s\n", i + 1, CATEGORIES[i]);
        }
        newProduct.category[0] = '\0';
        categoryChoice = readInt("Choice:\n");
    } while (categoryChoice < 1 || (size_t)categoryChoice > NUM_CATEGORIES);
    strcpy(newProduct.category, CATEGORIES[categoryChoice - 1]);


    do {
        newProduct.price = readDouble("Enter product price:\n");
        if (newProduct.price <= 0.0) {
            printf("Price cannot be negative or zero. Please enter a valid price.\n");
        }
    } while (newProduct.price <= 0.0);

    do {
        newProduct.quantity = readInt("Quantity:\n");
        if (newProduct.quantity < 0) {
            printf("Quantity cannot be negative. Please enter a valid quantity.\n");
        }
    } while (newProduct.quantity < 0);

    do{
        newProduct.barcode = readBarcode("Enter product barcode:\n");
        if (newProduct.barcode == 0) {
            printf("Barcode cannot be negative or zero. Please enter a valid barcode.\n");
        }
    } while (newProduct.barcode <= 0);

    inventory[*productCount] = newProduct;
    (*nextProductId)++;
    (*productCount)++;

    printf("Product added successfully.\n");
    printProduct(&inventory[*productCount - 1], 1);

    return;
}

void sortProductsByNumber(struct Product *inventory, size_t productCount, char field)
{
    for (size_t i = 0; i < productCount; i++) {
        int flag = 0;
        for (size_t j = 0; j + 1 < productCount - i; j++) {
            bool swap = 0;
            if (field == 'i') {
                swap = inventory[j].id > inventory[j + 1].id;
            } else if (field == 'p') {
                swap = inventory[j].price > inventory[j + 1].price;
            } else if (field == 'q') {
                swap = inventory[j].quantity > inventory[j + 1].quantity;
            }

            if (swap) {
                struct Product temp = inventory[j];
                inventory[j] = inventory[j + 1];
                inventory[j + 1] = temp;
                flag = 1;
            }
        }
        if (flag == 0) {
            break;
        }
    }
}

int charCompare(const char *a, const char *b)
{
    for (size_t i = 0; ; i++) {
        int ca = tolower((unsigned char)a[i]);
        int cb = tolower((unsigned char)b[i]);
        if (ca != cb) {
            return ca - cb;
        }
        if (ca == '\0') {
            return 0;
        }
    }
}

void sortProductsByText(struct Product *inventory, size_t productCount, char field)
{
    for (size_t i = 0; i < productCount; i++) {
        int flag = 0;
        for (size_t j = 0; j + 1 < productCount - i; j++) {
            bool swap = false;

            if (field == 'n') {
                swap = charCompare(inventory[j].name, inventory[j + 1].name) > 0;
            } else if (field == 'c') {
                swap = charCompare(inventory[j].category, inventory[j + 1].category) > 0;
            }

            if (swap) {
                struct Product temp = inventory[j];
                inventory[j] = inventory[j + 1];
                inventory[j + 1] = temp;
                flag = 1;
            }
        }
        if (flag == 0) {
            break;
        }
    }
}

void sortInventory(struct Product *inventory, size_t productCount)
{
    if (productCount == 0) {
        printf("There are no products to sort.\n");
        return;
    }
    
    if (productCount < 2) {
        printf("There are not enough products to sort.\n");
        return;
    }

    printf("Sort inventory by:\n");
    printf("1. ID\n");
    printf("2. Name\n");
    printf("3. Category\n");
    printf("4. Price\n");
    printf("5. Quantity\n");

    int choice = readInt("Choice: ");
    switch (choice) {
        case 1:
            sortProductsByNumber(inventory, productCount, 'i');
            break;
        case 2:
            sortProductsByText(inventory, productCount, 'n');
            break;
        case 3:
            sortProductsByText(inventory, productCount, 'c');
            break;
        case 4:
            sortProductsByNumber(inventory, productCount, 'p');
            break;
        case 5:
            sortProductsByNumber(inventory, productCount, 'q');
            break;
        default:
            printf("Invalid sort option.\n");
            return;
    }

    printf("Inventory sorted successfully:\n");
    printProduct(inventory, productCount);
}

void lowStockCheck(struct Product *inventory, size_t productCount)
{
    int min;
    min = readInt("Enter the low stock least number to check: ");
    if (min < 0) {
        printf("The minimum stock cannot be negative. Please enter a valid number.\n");
        lowStockCheck(inventory, productCount);
        return;
    }

    int found = 0;
    int count = 0;
    for (size_t i = 0; i < productCount; i++) {
        if (inventory[i].quantity < min) {
            printProduct(&inventory[i], 1);
            found = 1;
            count++;
        }
    }
    if (found == 0) {
        printf("No products found with stock below the minimum.\n");
        return;
    }
    printf("%d products found with stock below %d:\n", count, min);
}

void addStock(struct Product *inventory, size_t productCount)
{
    int productNumber = readInt("Enter number of product to add stock to: ");
    for(int i = 0; i < productNumber; i++) {
        int id = readInt("Enter product ID: ");
        int flag = 0;

        for(size_t j = 0; j < productCount; j++) {
            if (inventory[j].id == id) {
                flag = 1;
                printProduct(&inventory[j], 1);
                int stockIn = readInt("Enter stock to add: ");
                if (stockIn < 0) {
                    printf("Stock in cannot be negative.\n");
                    break;
                }
                if (stockIn == 0) {
                    printf("enter a valid stock amount.\n");
                    break;
                }
                inventory[j].quantity += stockIn;
                printProduct(&inventory[j], 1);
                printf("Stock updated successfully.\n");
                break;
            } 
        }
        if (flag == 0) {
            printf("No product found with ID %d.\n", id);
        }
    }
}

void removeStock(struct Product *inventory, size_t productCount)
{
    int productNumber = readInt("Enter number of product to remove stock of: ");
    for(int i = 0; i < productNumber; i++) {
        int id = readInt("Enter product ID: ");
        int flag = 0;

        for(size_t j = 0; j < productCount; j++) {
            if (inventory[j].id == id) {
                flag = 1;
                printProduct(&inventory[j], 1);
                int stockOut = readInt("Enter stock to remove: ");
		        if (stockOut < 0) {
                    printf("Stock out cannot be negative.\n");
                    break;
                }
                if (stockOut > inventory[j].quantity) {
                    printf("Stock out cannot exceed the current quantity.\n");
                    break;
                }
                if (stockOut == 0) {
                    printf("enter a valid stock amount.\n");
                    break;
                }
                inventory[j].quantity -= stockOut;
                printProduct(&inventory[j], 1);
                printf("Stock updated successfully.\n");
                break;
            } 
        }
        if (flag == 0) {
            printf("No product found with ID %d.\n", id);
        }
    }
}

void removeProduct(struct Product *inventory, size_t *productCount)
{
    int id = readInt("Enter product ID to remove: ");
    size_t foundIndex = *productCount;

    for (size_t i = 0; i < *productCount; i++) {
        if (inventory[i].id == id) {
            printProduct(&inventory[i], 1);
            foundIndex = i;
         break;
        }
    }

    if (foundIndex == *productCount) {
        printf("No product found with ID %d.\n", id);
        return;
    }

    for (size_t j = foundIndex; j + 1 < *productCount; j++) {
        inventory[j] = inventory[j + 1];
    }
    (*productCount)--;

    printf("Product removed successfully.\n");
}

void searchAndEditProduct(struct Product *inventory, size_t productCount)
{
    int id = readInt("Enter product ID to search: ");
    for (size_t i = 0; i < productCount; i++) {
        if (inventory[i].id == id) {
            printProduct(&inventory[i], 1);
            printf("Select field to edit:\n");
            printf("1. Name\n");
            printf("2. Category\n");
            printf("3. Price\n");
            printf("4. Quantity\n");
            int choice = readInt("Choice: ");
            switch (choice) {
                case 1: {
                    char newName[100];
                    printf("Enter new product name:\n");
                    readLine(newName, sizeof(newName));
                    if (newName[0] == '\0' || strchr(newName, '|') != NULL) {
                        printf("Name cannot be empty or contain '|'.\n");
                        return;
                    }
                    strcpy(inventory[i].name, newName);
                    printf("Product updated successfully.\n");
                    printProduct(&inventory[i], 1);
                    return;
                }
                case 2: {
                    printf("Enter new product category:\n");
                    for (size_t j = 0; j < NUM_CATEGORIES; j++) {
                        printf("%zu. %s\n", j + 1, CATEGORIES[j]);
                    }
                    int categoryChoice = readInt("Choice:\n");
                    if (categoryChoice < 1 || (size_t)categoryChoice > NUM_CATEGORIES) {
                        printf("Invalid category choice.\n");
                        return;
                    }
                    strcpy(inventory[i].category, CATEGORIES[categoryChoice - 1]);
                    printf("Product updated successfully.\n");
                    printProduct(&inventory[i], 1);
                    return;
                }
                case 3: {
                    double newPrice = readDouble("Enter new price: ");
                    if (newPrice <= 0.0) {
                        printf("Price cannot be negative or zero.\n");
                        return;
                    }
                    inventory[i].price = newPrice;
                    printf("Product updated successfully.\n");
                    printProduct(&inventory[i], 1);
                    return;
                }
                case 4: {
                    int newQuantity = readInt("Enter new quantity: ");
                    if (newQuantity < 0) {
                        printf("Quantity cannot be negative.\n");
                        return;
                    }
                    inventory[i].quantity = newQuantity;
                    printf("Product updated successfully.\n");
                    printProduct(&inventory[i], 1);
                    return;
                }
                default:
                    printf("Invalid choice.\n");
                    searchAndEditProduct(inventory, productCount);
                    return;
            }
        }
    }
    printf("No product found with ID %d.\n", id);
}

void searchByName(struct Product *inventory, size_t productCount)
{
    char name[100];
    printf("Enter product name to search: ");
    readLine(name, sizeof(name));
    int found = 0;
    for (size_t i = 0; i < productCount; i++) {
        if (charCompare(inventory[i].name, name) == 0) {
            printProduct(&inventory[i], 1);
            found = 1;
        }
    }
    if (!found) {
        printf("No product found with name %s.\n", name);
    }
}

void searchByCategory(struct Product *inventory, size_t productCount)
{
    printf("Categories:\n");
    for (size_t i = 0; i < NUM_CATEGORIES; i++) {
        printf("%zu. %s\n", i + 1, CATEGORIES[i]);
    }
    int categoryChoice = 0;
    do{
        categoryChoice = readInt("Enter category to print all products in: ");
        if (categoryChoice < 1 || (size_t)categoryChoice > NUM_CATEGORIES) {
            printf("Invalid choice. Please enter a number between 1 and %zu.\n", NUM_CATEGORIES);
        }
    } while (categoryChoice < 1 || (size_t)categoryChoice > NUM_CATEGORIES);
    const char *chosenCategory = CATEGORIES[categoryChoice-1];
    int found = 0;
    for (size_t i = 0; i < productCount; i++) {
        if (charCompare(inventory[i].category, chosenCategory) == 0) {
            printProduct(&inventory[i], 1);
            found = 1;
        }
    }
    if (!found) {
        printf("No product found in category %s.\n", chosenCategory);
    }
}

void sellingInvoice(struct Product *inventory, size_t productCount, struct Invoice *invoices, size_t *invoiceCount, size_t *nextInvoiceId)
{
    if (productCount == 0) {
        printf("Inventory is empty.\n");
        return;
    }
    if (*invoiceCount >= IN_NUM_MAX) {
        printf("Invoice storage is full.\n");
        return;
    }

    int number_pr = readInt("Enter number of products to sell: ");
    if (number_pr < 1 || (size_t)number_pr > PR_NUM_MAX) {
        printf("Enter a product count between 1 and %d.\n", PR_NUM_MAX);
        return;
    }

    struct Invoice newInvoice = {0};
    newInvoice.in_id = *nextInvoiceId;

    for (int i = 0; i < number_pr; i++) {
        printf("Enter product %d ID to sell:\n", i + 1);
        int id = readInt("Product ID: ");
        int found = 0;
        int duplicated = 0;
        for(int k = 0; k < i; k++) {
            if (newInvoice.items[k].productId == id) {
                printf("Product ID %d has already been added to this invoice. Please enter a different product.\n", id);
                duplicated = 1;
                break;
            }
        }

        if (duplicated) {
            i--;
            continue;
        }

        for (size_t j = 0; j < productCount; j++) {
            if (inventory[j].id == id) {
                found = 1;
                printProduct(&inventory[j], 1);

                int quantityToSell = readInt("Enter quantity to sell: ");
                if (quantityToSell <= 0 || quantityToSell > inventory[j].quantity) {
                    printf("Invalid quantity or insufficient stock. Sale cancelled.\n");
                    return;
                }

                struct InvoiceItem *item = &newInvoice.items[newInvoice.itemCount++];
                item->productId = id;
                //(*item).productId  = id;
                item->quantitySold = quantityToSell;
                item->unitPrice = inventory[j].price;
                item->itemTotal = item->unitPrice * item->quantitySold;
                strcpy(item->productName, inventory[j].name);
                newInvoice.totalPrice += item->itemTotal;
                break;
            }
        }

        if (!found) {
            printf("No product found with ID %d.\n", id);
            return;
        }
    }

    for (size_t i = 0; i < newInvoice.itemCount; i++) {
        for (size_t j = 0; j < productCount; j++) {
            if (inventory[j].id == newInvoice.items[i].productId) {
                inventory[j].quantity -= newInvoice.items[i].quantitySold;
                break;
            }
        }
    }

    invoices[*invoiceCount] = newInvoice;
    (*invoiceCount)++;
    (*nextInvoiceId)++;

    printf("\nInvoice #%zu saved. Total: %.2lf\n",newInvoice.in_id, newInvoice.totalPrice);
    printInvoice(&invoices[*invoiceCount - 1]);
}

void showStock(struct Product *invntory, size_t productCount, int id_SEARCH, size_t counter){
    if(counter < productCount){
        if(invntory[(int)counter].id == id_SEARCH){
            printProduct(&invntory[counter], 1);
            return;
        }
        else
        {
            showStock(invntory, productCount, id_SEARCH, counter + 1);
        }
    }
    else
    {
        printf("No product found with ID Hello %d.\n", id_SEARCH);
    }
}


int main(void)
{
    struct Product *inventory = NULL;
    size_t productCount = 0;
    size_t nextProductId = 1;
    inventory = malloc(PR_NUM_MAX * sizeof(struct Product));
    if (inventory == NULL) {
        printf("Error: Failed to allocate memory for inventory.\n");
        return 1;
    }
    loadProducts(inventory, &productCount, &nextProductId);
    // size_t is a integer type used for sizes and counts, typically unsigned


    struct Invoice *invoices = NULL;
    size_t invoiceCount = 0;
    size_t nextInvoiceId = 1;
    invoices = malloc(IN_NUM_MAX * sizeof(struct Invoice));
    if (invoices == NULL) {
        printf("Error: Failed to allocate memory for invoices.\n");
        free(inventory);
        return 1;
    }
    loadInvoices(invoices, &invoiceCount, &nextInvoiceId);

    for (;;) {
        // for (;;) means no codition so always true 
        printMenu();
        int choice = readInt("Please select an option : ");
        switch (choice) {
            case 1:
                addProduct(inventory, &productCount, &nextProductId);
                break;
            case 2:
                printProduct(inventory, productCount);
                break;
            case 3:
                searchAndEditProduct(inventory, productCount);
                break;
            case 4:
                searchByName(inventory, productCount);
                break;
            case 5:
                searchByCategory(inventory, productCount);
                break;
            case 6:
                sortInventory(inventory, productCount);
                break;
            case 7:
                removeProduct(inventory, &productCount);
                break;
            case 8:
                addStock(inventory, productCount);
                break;
            case 9:
                removeStock(inventory, productCount);
                break;
            case 10:
                lowStockCheck(inventory, productCount);
                break;
            case 11:
                sellingInvoice(inventory, productCount, invoices, &invoiceCount, &nextInvoiceId);
                break;
            case 12:
                printInvoices(invoices, invoiceCount);
                break;
            case 13:
                int id = readInt("Enter product ID to check stock: ");
                showStock(inventory, productCount, id , 0);
                break;
            case 14:
                saveProducts(inventory, productCount);
                saveInvoices(invoices, invoiceCount);
                free(inventory);
                free(invoices);
                printf("Exiting the program. Goodbye!\n");
                return 0;
            default:
                printf("Invalid choice. Please select a valid option.\n");
        }
    }
}
