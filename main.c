#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#define MAX_CUSTOMERS 100

typedef struct Customer {
    int id;
    int arrivalTime;
    int serviceTime;
    int startTime;
    int waitTime;
    bool startTimeUserProvided;
    struct Customer* next;
} Customer;

typedef struct {
    Customer* front;
    Customer* rear;
} Queue;

typedef struct {
    Customer* top;
} Stack;

Queue customerQueue = {NULL, NULL};
Stack serviceHistory = {NULL};

int totalWaitTime = 0;
int totalServiceTime = 0;
int totalCustomersProcessed = 0;
int nextCustomerId = 1;
int currentTime = 0;

char* minutesToHHMM(int minutes, char* buffer) {
    int hh = minutes / 60;
    int mm = minutes % 60;
    sprintf(buffer, "%02d:%02d", hh, mm);
    return buffer;
}

int parseHHMM(const char* timeStr) {
    int hh, mm;
    if (strlen(timeStr) != 5 || timeStr[2] != ':') return -1;
    if (sscanf(timeStr, "%2d:%2d", &hh, &mm) != 2) return -1;
    if (hh < 0 || hh >= 24 || mm < 0 || mm >= 60) return -1;
    return hh * 60 + mm;
}

void enqueueCustomer(Customer* customer) {
    customer->next = NULL;
    if (!customerQueue.rear) {
        customerQueue.front = customerQueue.rear = customer;
    } else {
        customerQueue.rear->next = customer;
        customerQueue.rear = customer;
    }
}

Customer* dequeueCustomer() {
    if (!customerQueue.front) return NULL;
    Customer* temp = customerQueue.front;
    customerQueue.front = customerQueue.front->next;
    if (!customerQueue.front) customerQueue.rear = NULL;
    return temp;
}

void pushToStack(Customer* customer) {
    customer->next = serviceHistory.top;
    serviceHistory.top = customer;
}

void processCustomers() {
    while (customerQueue.front) {
        Customer* currentCustomer = dequeueCustomer();

        if (!currentCustomer->startTimeUserProvided) {
            currentCustomer->startTime = currentTime > currentCustomer->arrivalTime ? currentTime : currentCustomer->arrivalTime;
        } else {
            int earliestStart = currentTime > currentCustomer->arrivalTime ? currentTime : currentCustomer->arrivalTime;
            if (currentCustomer->startTime < earliestStart) {
                char buffer1[6], buffer2[6];
                printf("Warning: user provided start time for customer %d (%s) is earlier than earliest possible (%s). Adjusting.\n",
                       currentCustomer->id,
                       minutesToHHMM(currentCustomer->startTime, buffer1),
                       minutesToHHMM(earliestStart, buffer2));
                currentCustomer->startTime = earliestStart;
            }
        }

        currentCustomer->waitTime = currentCustomer->startTime - currentCustomer->arrivalTime;
        currentTime = currentCustomer->startTime + currentCustomer->serviceTime;

        totalWaitTime += currentCustomer->waitTime;
        totalServiceTime += currentCustomer->serviceTime;
        totalCustomersProcessed++;

        pushToStack(currentCustomer);

        char a[6], s[6];
        printf("Customer ID: %d\n", currentCustomer->id);
        printf("Arrival Time: %s\n", minutesToHHMM(currentCustomer->arrivalTime, a));
        printf("Start Time: %s\n", minutesToHHMM(currentCustomer->startTime, s));
        printf("Wait Time: %d minutes\n", currentCustomer->waitTime);
        printf("Service Time: %d minutes\n", currentCustomer->serviceTime);
        printf("Total customers served so far: %d\n", totalCustomersProcessed);
        printf("________________________\n");
    }
}

void printStatistics() {
    if (totalCustomersProcessed == 0) {
        printf("No customers processed yet.\n");
        printf("________________________\n");
        return;
    }

    double avgWait = (double)totalWaitTime / totalCustomersProcessed;
    double avgService = (double)totalServiceTime / totalCustomersProcessed;

    printf("Total Customers Processed: %d\n", totalCustomersProcessed);
    printf("Average Wait Time: %.2f minutes\n", avgWait);
    printf("Average Service Time: %.2f minutes\n", avgService);
    printf("________________________\n");
}

void printAllCustomers() {
    if (!serviceHistory.top) {
        printf("No customers to display.\n");
        return;
    }

    // Reverse the stack into a temporary stack to print in order
    Stack temp = {NULL};
    while (serviceHistory.top) {
        Customer* tempCust = serviceHistory.top;
        serviceHistory.top = serviceHistory.top->next;
        tempCust->next = temp.top;
        temp.top = tempCust;
    }

    printf("\n--- All Customers Processed ---\n");
    while (temp.top) {
        Customer* cust = temp.top;
        temp.top = temp.top->next;

        char a[6], s[6];
        printf("Customer ID: %d\n", cust->id);
        printf("Arrival Time: %s\n", minutesToHHMM(cust->arrivalTime, a));
        printf("Start Time: %s\n", minutesToHHMM(cust->startTime, s));
        printf("Wait Time: %d minutes\n", cust->waitTime);
        printf("Service Time: %d minutes\n", cust->serviceTime);
        printf("________________________\n");
    }
}

void addCustomersMenu() {
    char buffer[100];
    while (1) {
        printf("Enter arrival time (HH:MM) or type 'back': ");
        fgets(buffer, sizeof(buffer), stdin);
        buffer[strcspn(buffer, "\n")] = '\0';
        if (strcasecmp(buffer, "back") == 0) return;

        int arrivalTime = parseHHMM(buffer);
        if (arrivalTime == -1) {
            printf("Invalid format. Try again.\n");
            continue;
        }

        int serviceTime;
        printf("Enter service time (minutes): ");
        if (scanf("%d", &serviceTime) != 1 || serviceTime <= 0) {
            printf("Invalid service time. Try again.\n");
            while (getchar() != '\n');
            continue;
        }
        while (getchar() != '\n');

        printf("Enter start time (HH:MM) or press Enter to auto assign: ");
        fgets(buffer, sizeof(buffer), stdin);
        buffer[strcspn(buffer, "\n")] = '\0';

        int startTime = -1;
        bool startProvided = false;
        if (strlen(buffer) > 0) {
            int parsed = parseHHMM(buffer);
            if (parsed != -1) {
                startTime = parsed;
                startProvided = true;
            } else {
                printf("Invalid start time. Auto assigning.\n");
            }
        }

        Customer* newCustomer = (Customer*)malloc(sizeof(Customer));
        newCustomer->id = nextCustomerId++;
        newCustomer->arrivalTime = arrivalTime;
        newCustomer->serviceTime = serviceTime;
        newCustomer->startTime = startTime;
        newCustomer->waitTime = 0;
        newCustomer->startTimeUserProvided = startProvided;
        newCustomer->next = NULL;

        enqueueCustomer(newCustomer);
        processCustomers();

        printf("Add another customer? (y/n): ");
        fgets(buffer, sizeof(buffer), stdin);
        if (buffer[0] != 'y' && buffer[0] != 'Y') break;
    }
}

int main() {
    int choice;
    while (1) {
        printf("\n---- Queue Simulator Menu ----\n");
        printf("1. Add Customers\n");
        printf("2. Show Daily Statistics\n");
        printf("3. Exit\n");
        printf("Enter your choice (1-3): ");

        if (scanf("%d", &choice) != 1) {
            printf("Invalid input. Try again.\n");
            while (getchar() != '\n');
            continue;
        }
        while (getchar() != '\n');

        switch (choice) {
            case 1:
                addCustomersMenu();
                break;
            case 2:
                printStatistics();
                break;
            case 3:
                printf("Exiting program. Final statistics:\n");
                printStatistics();
                printAllCustomers();
                return 0;
            default:
                printf("Invalid choice. Try 1-3.\n");
                break;
        }
    }
}
