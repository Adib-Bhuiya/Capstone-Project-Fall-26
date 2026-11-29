#include <stdio.h>
#include <string.h>

/* External helpers */
void changePassword(int userId);
int readStrongPassword(const char *prompt, char *output, int size);
int readPassword(const char *prompt, char *output, int size);
int readString(const char *prompt, char *output, int size);
int readInteger(const char *prompt, int min, int max);

int userExistsByIdAndRole(int targetId, const char *requiredRole);
int getUserById(
    int targetId,
    char *name,
    size_t nameSize,
    char *email,
    size_t emailSize,
    char *phone,
    size_t phoneSize,
    char *role,
    size_t roleSize,
    char *status,
    size_t statusSize);
int saveUser(
    const char *name,
    const char *email,
    const char *password,
    const char *phone,
    const char *role,
    const char *status,
    const char *bestFriend,
    const char *hobby,
    const char *favouriteColor);
int updateUserStatus(int userId, const char *newStatus);
void listAllUsers(void);

void addBus(void);
void editBus(void);
void deleteBus(void);
void listBuses(void);

void addRoute(void);
void editRoute(void);
void deleteRoute(void);
void listRoutes(void);

void createTrip(void);
void manageTripSchedule(void);
void deleteTrip(void);
void listAllTrips(void);

void listAllBookings(void);
void cancelBookingWorkflow(int actorUserId, int isStaff);
void listAllPayments(void);

static void createStaffAccount(int adminId)
{
    int roleChoice;
    const char *role;
    char name[100], email[100], password[100], phone[20];
    char bestFriend[100], hobby[100], favouriteColor[50];
    int newId;

    if (!userExistsByIdAndRole(adminId, "ADMIN"))
    {
        printf("Access denied: Only ADMIN can create staff accounts.\n");
        return;
    }

    printf("\n========== CREATE STAFF ACCOUNT ==========\n");
    printf("1. DRIVER\n2. OPERATOR\n3. BOOKING_AGENT\n0. Cancel\n");
    roleChoice = readInteger("Select role: ", 0, 3);
    if (roleChoice <= 0)
        return;

    if (roleChoice == 1)
        role = "DRIVER";
    else if (roleChoice == 2)
        role = "OPERATOR";
    else
        role = "BOOKING_AGENT";

    if (!readString("Enter full name: ", name, sizeof(name)))
        return;
    if (!readString("Enter email: ", email, sizeof(email)))
        return;
    if (!readStrongPassword("Enter a strong password: ", password, sizeof(password)))
        return;
    if (!readString("Enter phone (7-15 digits): ", phone, sizeof(phone)))
        return;
    if (!readString("Security Q1 - Who is your best friend? ", bestFriend, sizeof(bestFriend)))
        return;
    if (!readString("Security Q2 - What is your hobby? ", hobby, sizeof(hobby)))
        return;
    if (!readString("Security Q3 - What is your favourite colour? ", favouriteColor, sizeof(favouriteColor)))
        return;

    newId = saveUser(name, email, password, phone, role, "ACTIVE", bestFriend, hobby, favouriteColor);
    if (newId > 0)
    {
        printf("\n%s account created successfully! User ID: %d\n", role, newId);
    }
    else
    {
        printf("\nFailed to create account. Check email uniqueness, phone format, and password requirements.\n");
    }
}

static void toggleUserBlockStatus(int adminId)
{
    int targetId;
    char name[100], role[20], status[20];
    const char *newStatus;

    if (!userExistsByIdAndRole(adminId, "ADMIN"))
    {
        printf("Access denied.\n");
        return;
    }

    listAllUsers();
    targetId = readInteger("\nEnter User ID to Block/Unblock (0 to cancel): ", 0, 2147483647);
    if (targetId <= 0)
        return;

    if (targetId == adminId)
    {
        printf("Error: You cannot block your own ADMIN account.\n");
        return;
    }

    if (getUserById(targetId, name, sizeof(name), NULL, 0, NULL, 0,
                    role, sizeof(role), status, sizeof(status)) != 1)
    {
        printf("User ID %d not found.\n", targetId);
        return;
    }

    newStatus = (strcmp(status, "ACTIVE") == 0) ? "BLOCKED" : "ACTIVE";
    if (updateUserStatus(targetId, newStatus))
    {
        printf("User %d (%s, %s) status changed to %s.\n", targetId, name, role, newStatus);
    }
    else
    {
        printf("Error: Could not update user status.\n");
    }
}

static void manageUsersMenu(int adminId)
{
    while (1)
    {
        int choice;
        printf("\n========== USER MANAGEMENT ==========\n");
        printf("1. List All Users\n");
        printf("2. Create Staff Account (Driver / Operator / Booking Agent)\n");
        printf("3. Block / Unblock User\n");
        printf("4. Back\n");

        choice = readInteger("Enter choice: ", 1, 4);
        if (choice == -1 || choice == 4)
            return;

        switch (choice)
        {
        case 1:
            listAllUsers();
            break;
        case 2:
            createStaffAccount(adminId);
            break;
        case 3:
            toggleUserBlockStatus(adminId);
            break;
        }
    }
}

static void manageBusesMenu(void)
{
    while (1)
    {
        int choice;
        printf("\n========== BUS MANAGEMENT ==========\n");
        printf("1. List Buses\n2. Add Bus\n3. Edit Bus\n4. Delete Bus\n5. Back\n");
        choice = readInteger("Enter choice: ", 1, 5);
        if (choice == -1 || choice == 5)
            return;

        switch (choice)
        {
        case 1:
            listBuses();
            break;
        case 2:
            addBus();
            break;
        case 3:
            editBus();
            break;
        case 4:
            deleteBus();
            break;
        }
    }
}

static void manageRoutesMenu(void)
{
    while (1)
    {
        int choice;
        printf("\n========== ROUTE MANAGEMENT ==========\n");
        printf("1. List Routes\n2. Add Route\n3. Edit Route\n4. Delete Route\n5. Back\n");
        choice = readInteger("Enter choice: ", 1, 5);
        if (choice == -1 || choice == 5)
            return;

        switch (choice)
        {
        case 1:
            listRoutes();
            break;
        case 2:
            addRoute();
            break;
        case 3:
            editRoute();
            break;
        case 4:
            deleteRoute();
            break;
        }
    }
}

static void manageTripsMenu(void)
{
    while (1)
    {
        int choice;
        printf("\n========== TRIP MANAGEMENT ==========\n");
        printf("1. List All Trips\n2. Create Trip\n3. Manage Trip Schedule\n4. Delete Trip\n5. Back\n");
        choice = readInteger("Enter choice: ", 1, 5);
        if (choice == -1 || choice == 5)
            return;

        switch (choice)
        {
        case 1:
            listAllTrips();
            break;
        case 2:
            createTrip();
            break;
        case 3:
            manageTripSchedule();
            break;
        case 4:
            deleteTrip();
            break;
        }
    }
}

static int countFileLines(const char *path)
{
    FILE *fp = fopen(path, "r");
    char line[1024];
    int count = 0;

    if (fp == NULL)
        return 0;

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        if (line[0] != '\n' && line[0] != '\r')
            count++;
    }
    fclose(fp);
    return count;
}

static void generateSystemReport(void)
{
    int users = countFileLines("database/users.csv");
    int buses = countFileLines("database/buses.csv");
    int routes = countFileLines("database/routes.csv");
    int trips = countFileLines("database/trips.csv");
    int bookings = countFileLines("database/bookings.csv");
    int payments = countFileLines("database/payments.csv");
    int tickets = countFileLines("database/tickets.csv");

    printf("\n========== SYSTEM INFORMATION & REPORT ==========\n");
    printf("System Name     : Transport Booking System (C99 CLI)\n");
    printf("Storage Backend : Pipe-delimited Text Files (database/*.csv)\n");
    printf("-------------------------------------------------\n");
    printf("Total Users     : %d\n", users);
    printf("Total Buses     : %d\n", buses);
    printf("Total Routes    : %d\n", routes);
    printf("Total Trips     : %d\n", trips);
    printf("Total Bookings  : %d\n", bookings);
    printf("Total Payments  : %d\n", payments);
    printf("Total Tickets   : %d\n", tickets);
    printf("=================================================\n");
}

void adminDashboard(int adminId, const char *name)
{
    int choice;

    if (!userExistsByIdAndRole(adminId, "ADMIN"))
    {
        printf("Access denied: Active ADMIN role required.\n");
        return;
    }

    while (1)
    {
        printf("\n========== ADMIN DASHBOARD (%s) ==========\n", name);
        printf("1. Manage Users (Create Staff / Block / Unblock)\n");
        printf("2. Manage Buses\n");
        printf("3. Manage Routes\n");
        printf("4. Manage Trips\n");
        printf("5. View All Bookings\n");
        printf("6. Cancel a Booking\n");
        printf("7. Monitor Payments\n");
        printf("8. System Information & Reports\n");
        printf("9. Change Password\n");
        printf("10. Logout\n");
        printf("==========================================\n");

        choice = readInteger("Enter your choice: ", 1, 10);

        if (choice == -1 || choice == 10)
        {
            printf("Logging out...\n");
            return;
        }
        switch (choice)
        {
        case 1:
            manageUsersMenu(adminId);
            break;
        case 2:
            manageBusesMenu();
            break;
        case 3:
            manageRoutesMenu();
            break;
        case 4:
            manageTripsMenu();
            break;
        case 5:
            listAllBookings();
            break;
        case 6:
            cancelBookingWorkflow(adminId, 1);
            break;
        case 7:
            listAllPayments();
            break;
        case 8:
            generateSystemReport();
            break;
        case 9:
            changePassword(adminId);
            break;
        }
    }
}
