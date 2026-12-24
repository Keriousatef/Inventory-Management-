#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdbool.h>
#include <errno.h>
#include <limits.h>
#include <math.h>

#define PR_NUM 150
#define IN_NUM 150

// Delete current line	Ctrl + Shift + K
// Rename symbol (across all files)	F2
// Insert cursor above / below	Ctrl + Alt + ↑ / ↓
// Insert cursor anywhere	Alt + Click
// replace Ctrl + H
// Go to Line number	Ctrl + G
// copy a line down or up Shift + Alt + ↓ / ↑
// add cursors to the same word Ctrl + D
// change the name of the variable F2

void printMenu(void)
{
    printf("Welcome to the Inventory Management System\n");
    printf("1. Add Item\n"); // addProduct
    printf("2. Show Inventory\n"); // printProduct
    printf("3. Search and Edit Item\n"); // searchAndEditProduct
    printf("4. Sort Inventory\n"); // sortInventory 
    printf("5. Delete Item\n"); // removeProduct
    printf("6. Stock In\n"); // addStock 
    printf("7. stock Out\n"); // changeStock
    printf("8. Check Low Stock\n"); // lowStockCheck
    printf("9. Enter an invoice\n");// sellingInvoice
    printf("10. Exit\n");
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
    struct InvoiceItem items[PR_NUM];
    double totalPrice;
};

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
        return 0;
    }

    buf[strcspn(buf, "\r\n")] = '\0';
    // strcspn -> finds index of \r\n the it is replaced by \0 "string terminator"
    errno = 0;
    char *end;
    long value = strtol(buf, &end, 10);

    if (buf[0] == '\0' || *end != '\0') {
        printf("Invalid integer. ");
        return 0;
    }
    if (errno == ERANGE || value < INT_MIN || value > INT_MAX) {
        printf("Integer out of range. ");
        return 0;
       }
    return (int)value;
}

double readDouble(const char *prompt) {
    char buf[128];
        printf("%s", prompt);
        if (fgets(buf, sizeof(buf), stdin) == NULL) {
            printf("Input error.\n");
            return 0;
        }

        buf[strcspn(buf, "\r\n")] = '\0';
        errno = 0;
        char *end;
        double value = strtod(buf, &end);

        if (buf[0] == '\0' || *end != '\0') {
            printf("Invalid number. ");
            return 0;
        }
        if (errno == ERANGE || !isfinite(value)) {
            printf("Number out of range. ");
            return 0;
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

void loadProducts(struct Product p[], int max, size_t *productCount) {
    *productCount = 0;

    FILE *f = fopen("products.txt", "r");
    if (f == NULL) {
        printf("Error: could not open file for reading.\n");
        return;
    }

    int n = 0;
    char line[512];
    while (n < max && fgets(line, sizeof(line), f) != NULL) {
        if (sscanf(line, "%d|%llu|%99[^|]|%99[^|]|%lf|%d",
            &p[n].id, &p[n].barcode, p[n].name,
            p[n].category, &p[n].price, &p[n].quantity) == 6) {
                n++;
            }
        }
    fclose(f);
    *productCount = (size_t) n;
    return;
}

void saveProducts(struct Product p[], size_t n) {
    FILE *f = fopen("products.txt", "w");
    if (f == NULL){
        printf("Error: could not open file for writing.\n");
        return;
    }
    for (size_t i = 0; i < n; i++)
        fprintf(f, "%d|%llu|%s|%s|%.2lf|%d\n",
                p[i].id, p[i].barcode, p[i].name,
                p[i].category, p[i].price, p[i].quantity);
    fclose(f);
}

void loadInvoices(struct Invoice invoices[], size_t *invoiceCount , size_t *nextinvoiceId , size_t *invoiceindex) {
    FILE *f = fopen("invoices.txt", "r");
    if (f == NULL) {
        printf("Error: could not open file for reading.\n");
        return;
    }
    struct Invoice tempInvoice = {0};
    *invoiceCount = 0;
    *invoiceindex = 0;
    *nextinvoiceId = 1;
    char line[256];
    int tempID = 0;
    while (fgets(line, sizeof(line), f) != NULL) {
        struct InvoiceItem item = {0};
        double totalPrice = 0.0;


        sscanf(line, "%zu|%zu|%d|%99[^|]|%d|%lf|%lf",&tempInvoice.in_id, &tempInvoice.itemCount, &item.productId, 
            item.productName, &item.quantitySold,&item.unitPrice, &totalPrice); 

        item.itemTotal = item.unitPrice * item.quantitySold;
        if(tempID == tempInvoice.in_id ) {
            invoices[*invoiceindex] = tempInvoice;
            invoices[*invoiceindex].items[invoices[*invoiceindex].itemCount] = item;
            (*invoiceindex)++;
            continue;
        }else {
            (*invoiceCount)++;
            (*nextinvoiceId)++;
        }
        tempID = tempInvoice.in_id;
        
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

struct Product *addProduct(struct Product *inventory, size_t *productCount, size_t *nextProductId)
{
    struct Product *expand = realloc(inventory,(*productCount + 1) * sizeof(*inventory));
    if (expand == NULL) {
        printf("Error: could not allocate memory for a new product.\n");
        return inventory;
    }

    inventory = expand;

    const char *categories[] = {"Pain and Inflammation", "Digestive System", "Cold, Cough and Allergy", 
        "Antibiotic", "Vitamins and Supplements","Heart and Blood", "Diabetes", 
        "Nerves and Migraine", "Urinary and Sexual Health", "Skin and Mouth"};

    size_t numCategories = sizeof(categories) / sizeof(categories[0]);
    // size of the array is 8bytes*10 slaots divides by 8bytes = 10 slots
    
    struct Product newProduct = {0};
    newProduct.id = *nextProductId;

    do{
        printf("Enter product name:\n");
        readLine(newProduct.name, sizeof(newProduct.name));
        // this is better than gets(newProduct.name);
    } while (newProduct.name[0] == '\0');

    size_t categoryChoice = 0;
    do{
        printf("Enter product category:\n");
        for (size_t i = 0; i < numCategories; i++) {
            printf("%zu. %s\n", i + 1, categories[i]);
        }
        newProduct.category[0] = '\0';
        categoryChoice = readInt("Choice:\n");
    } while (categoryChoice < 1 || categoryChoice > numCategories);
    strcpy(newProduct.category, categories[categoryChoice - 1]);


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
    (*productCount)++;
    (*nextProductId)++;

    printf("Product added successfully.\n");
    printProduct(&inventory[*productCount - 1], 1);
    return inventory;
}

void sortProductsByNumber(struct Product *inventory, size_t productCount, char category)
{
    for (size_t i = 0; i < productCount; i++) {
        int flag = 0;
        for (size_t j = 0; j + 1 < productCount - i; j++) {
            bool swap = 0;
            if (category == 'i') {
                swap = inventory[j].id > inventory[j + 1].id;
            } else if (category == 'p') {
                swap = inventory[j].price > inventory[j + 1].price;
            } else if (category == 'q') {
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

void sortProductsByText(struct Product *inventory, size_t productCount, char field)
{
    for (size_t i = 0; i < productCount; i++) {
        int flag = 0;
        for (size_t j = 0; j + 1 < productCount - i; j++) {
            bool swap = 0;

            if (field == 'n') {
                swap = strcmp(inventory[j].name, inventory[j + 1].name) > 0;
            } else if (field == 'c') {
                swap = strcmp(inventory[j].category, inventory[j + 1].category) > 0;
            }

            if (swap) {
                struct Product temp = inventory[j];
                inventory[j] = inventory[j + 1];
                inventory[j + 1] = temp;
                flag = 1;
            }
            if(flag == 0) 
                break;
        }
    }
}

void sortInventory(struct Product *inventory, size_t productCount)
{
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
    for (size_t i = 0; i < productCount; i++) {
        printProduct(&inventory[i], 1);
    }
}

void lowStockCheck(struct Product *inventory, size_t productCount)
{
    int min = readInt("Enter the low stock least number to check: ");
    if (min < 0) {
        printf("The minimum stock cannot be negative. Please enter a valid number.\n");
        lowStockCheck(inventory, productCount);
    } else {
        int found = 0;
        for (size_t i = 0; i < productCount; i++) {
            if (inventory[i].quantity < min) {
                printProduct(&inventory[i], 1);
                found = 1;
            }
        }
        if (found == 0) {
            printf("No products found with stock below the minimum.\n");
            return;
        }
    }
    printf("Products with stock below %d:\n", min);
}

void addStock(struct Product *inventory, size_t productCount)
{
    int id = readInt("Enter product ID: ");

    for(size_t i = 0; i < productCount; i++) {
        if (inventory[i].id == id) {
            printProduct(&inventory[i], 1);
            int stockIn = readInt("Enter stock to add: ");
            if (stockIn < 0) {
                printf("Stock in cannot be negative.\n");
                return;
            }
            inventory[i].quantity += stockIn;
            printProduct(&inventory[i], 1);
            printf("Stock updated successfully.\n");
            return;
        }
    }
    printf("No product found with ID %d.\n", id);
}

void removeProduct(struct Product *inventory, size_t *productCount)
{
    int id = readInt("Enter product ID to remove: ");
    for (size_t i = 0; i < *productCount; i++) {
        if (inventory[i].id == id) {
            printProduct(&inventory[i], 1);
            for (size_t j = i; j + 1 < *productCount; j++) {
                inventory[j] = inventory[j + 1];
            }
            (*productCount)--;
            printProduct(&inventory[i], 1);
            printf("Product removed successfully.\n");
            return;
        }
    }
    printf("No product found with ID %d.\n", id);
}

void searchAndEditProduct(struct Product *inventory, size_t productCount)
{
     const char *categories[] = {"Pain and Inflammation", "Digestive System", "Cold, Cough and Allergy", 
        "Antibiotic", "Vitamins and Supplements","Heart and Blood", "Diabetes", 
        "Nerves and Migraine", "Urinary and Sexual Health", "Skin and Mouth"};

    size_t numCategories = sizeof(categories) / sizeof(categories[0]);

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
                case 1:
                    readLine(inventory[i].name, sizeof(inventory[i].name));
                    break;
                case 2:
                    printf("Enter product category:\n");
                    for (size_t j = 0; j < numCategories; j++) {
                    printf("%zu. %s\n", j + 1, categories[j]);
                    }
                    size_t categoryChoice = readInt("Choice:\n");
                    strcpy(inventory[i].category, categories[categoryChoice - 1]);
                    break;
                case 3:
                    inventory[i].price = readDouble("Enter new price: ");
                    break;
                case 4:
                    inventory[i].quantity = readInt("Enter new quantity: ");
                    break;
                default:
                    printf("Invalid choice.\n");
                    searchAndEditProduct(inventory, productCount);
            }
            printf("Product updated successfully.\n");
            printProduct(&inventory[i], 1);
            return;
        }
    }
    printf("No product found with ID %d.\n", id);
}

int charCompare(const char *a, const char *b)
{
    for (size_t i = 0; a[i] != '\0' || b[i] != '\0'; i++) {
        unsigned char ca = (unsigned char)a[i];
        unsigned char cb = (unsigned char)b[i];
        if (tolower(ca) != tolower(cb)) {
            return 0;
        }
    }
    return 1;
}

void searchByName(struct Product *inventory, size_t productCount)
{
    char name[100];
    printf("Enter product name to search: ");
    readLine(name, sizeof(name));
    int found = 0;
    for (size_t i = 0; i < productCount; i++) {
        if (charCompare(inventory[i].name, name)) {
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
    const char *categories[] = {"Pain and Inflammation", "Digestive System", "Cold, Cough and Allergy", 
        "Antibiotic", "Vitamins and Supplements","Heart and Blood", "Diabetes", 
        "Nerves and Migraine", "Urinary and Sexual Health", "Skin and Mouth"};
        
    size_t numCategories = sizeof(categories) / sizeof(categories[0]);
    printf("Categories:\n");
    for (size_t i = 0; i < numCategories; i++) {
        printf("%zu. %s\n", i + 1, categories[i]);
    }
    int categoryChoice = 0;
    do{
        categoryChoice = readInt("Enter category to print all products in: ");
        if (categoryChoice < 1 || (size_t)categoryChoice > numCategories) {
            printf("Invalid choice. Please enter a number between 1 and %zu.\n", numCategories);
        }
    } while (categoryChoice < 1 || (size_t)categoryChoice > numCategories);
    const char *chosenCategory = categories[categoryChoice-1];
    int found = 0;
    for (size_t i = 0; i < productCount; i++) {
        if (charCompare(inventory[i].category, chosenCategory)) {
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
    if (*invoiceCount >= IN_NUM) {
        printf("Invoice storage is full.\n");
        return;
    }

    int number_pr = readInt("Enter number of products to sell: ");
    if (number_pr < 1 || (size_t)number_pr > productCount) {
        printf("Enter a product count between 1 and %zu.\n", productCount);
        return;
    }

    struct Invoice newInvoice = {0};
    newInvoice.in_id = *nextInvoiceId;

    for (int i = 0; i < number_pr; i++) {
        printf("Enter product %d ID to sell:\n", i + 1);
        int id = readInt("Product ID: ");

        int found = 0;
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
                strcpy(item->productName, inventory[j].name);
                newInvoice.totalPrice += item->unitPrice * item->quantitySold;
                break;
            }
        }

        if (!found) {
            printf("No product found with ID %d. Sale cancelled.\n", id);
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
}

void changeStock(struct Product *inventory, size_t productCount)
{
    int id = readInt("Enter product ID to change stock: ");
    int flag = 0;
    for(size_t j = 0; j < productCount; j++) {
        if (inventory[j].id == id) {
            flag = 1;
            printProduct(&inventory[j], 1);
            int newStock = readInt("Enter new stock quantity: ");
            if (newStock < 0) {
                printf("Invalid stock quantity. Please enter a non-negative value.\n");
                return;
            }
            inventory[j].quantity = newStock;
            printf("Stock for product %s updated to %d.\n", inventory[j].name, inventory[j].quantity);
            break;
        }
    }
    if(flag == 0) {
        printf("No product found with ID %d.\n", id);
    }
}


int main(void)
{
    struct Product *inventory = NULL;
    size_t productCount = 0;
    size_t nextProductId = 1;
    inventory = malloc(PR_NUM * sizeof(struct Product));
    if (inventory == NULL) {
        printf("Error: Failed to allocate memory for inventory.\n");
        free(inventory);
        return 1;
    }
    loadProducts(inventory, PR_NUM, &productCount);
    // size_t is a integer type used for sizes and counts, typically unsigned
    nextProductId = productCount + 1;


    struct Invoice *invoices = NULL;
    size_t invoiceCount = 0;
    size_t nextInvoiceId = 1;
    size_t invoiceindex = 0;
    invoices = malloc(IN_NUM * sizeof(struct Invoice));
    if (invoices == NULL) {
        printf("Error: Failed to allocate memory for invoices.\n");
        free(invoices);
        return 1;
    }
    loadInvoices(invoices, &invoiceCount, &nextInvoiceId, &invoiceindex);
    nextInvoiceId = invoiceCount + 1;

    for (;;) {
        // for (;;) means no codition so always true 
        printMenu();
        int choice;
        choice = readInt("Please select an option : ");

        switch (choice) {
            case 1:
                inventory = addProduct(inventory, &productCount, &nextProductId);
                break;
            case 2:
                printProduct(inventory, productCount);
                break;
            case 3:
                searchAndEditProduct(inventory, productCount);
                break;
            case 4:
                sortInventory(inventory, productCount);
                break;
            case 5:
                removeProduct(inventory, &productCount);
                break;
            case 6:
                addStock(inventory, productCount);
                break;
            case 7:
                changeStock(inventory, productCount);
                break;
            case 8:
                lowStockCheck(inventory, productCount);
                break;
            case 9:
                sellingInvoice(inventory, productCount , invoices, &invoiceCount, &nextInvoiceId);   
                break;
            case 10:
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
