#include <stdio.h>
#include <string.h>

/* External helpers */
void changePassword(int userId);
int readInteger(const char *prompt, int min, int max);
int userExistsByIdAndRole(int targetId, const char *requiredRole);
void listTripsForDriver(int driverId);
void updateTripStatusForDriver(int driverId);
void listPassengersForTrip(int tripId);

int getTripById(
    int targetId,
    int *busId,
    int *routeId,
    int *driverId,
    char *date,
    size_t dateSize,
    char *depTime,
    size_t depSize,
    char *arrTime,
    size_t arrSize,
    double *fare,
    char *status,
    size_t statusSize);

int getBusById(
    int targetId,
    char *name,
    size_t nameSize,
    char *busNumber,
    size_t busNumberSize,
    int *totalSeats,
    char *busType,
    size_t busTypeSize);

int getRouteById(
    int targetId,
    char *departure,
    size_t depSize,
    char *destination,
    size_t destSize,
    double *distanceKm);

static void viewAssignedTripDetails(int driverId)
{
    int tripId, busId, routeId, assignedDriver;
    char date[20], depTime[10], arrTime[10], status[20];
    double fare;
    char busName[100] = "Unknown", busNumber[50] = "-", busType[30] = "-";
    int totalSeats = 0;
    char departure[100] = "Unknown", destination[100] = "Unknown";
    double distanceKm = 0.0;

    listTripsForDriver(driverId);
    tripId = readInteger("\nEnter Trip ID to view bus & route details (0 to cancel): ", 0, 2147483647);
    if (tripId <= 0)
        return;

    if (getTripById(tripId, &busId, &routeId, &assignedDriver,
                    date, sizeof(date), depTime, sizeof(depTime),
                    arrTime, sizeof(arrTime), &fare, status, sizeof(status)) != 1)
    {
        printf("Trip ID %d not found.\n", tripId);
        return;
    }

    if (assignedDriver != driverId)
    {
        printf("Access denied: Trip %d is not assigned to you.\n", tripId);
        return;
    }

    getBusById(busId, busName, sizeof(busName), busNumber, sizeof(busNumber),
               &totalSeats, busType, sizeof(busType));
    getRouteById(routeId, departure, sizeof(departure), destination, sizeof(destination), &distanceKm);

    printf("\n========== ASSIGNED TRIP DETAILS ==========\n");
    printf("Trip ID       : %d (%s)\n", tripId, status);
    printf("Schedule      : %s | %s -> %s\n", date, depTime, arrTime);
    printf("Route         : %s -> %s (%.1f km)\n", departure, destination, distanceKm);
    printf("Assigned Bus  : %s (%s) | Type: %s | Seats: %d\n",
           busName, busNumber, busType, totalSeats);
}

static void viewPassengersOnAssignedTrip(int driverId)
{
    int tripId, assignedDriver;

    listTripsForDriver(driverId);
    tripId = readInteger("\nEnter Trip ID to view passenger list (0 to cancel): ", 0, 2147483647);
    if (tripId <= 0)
        return;

    if (getTripById(tripId, NULL, NULL, &assignedDriver,
                    NULL, 0, NULL, 0, NULL, 0, NULL, NULL, 0) != 1)
    {
        printf("Trip ID %d not found.\n", tripId);
        return;
    }

    if (assignedDriver != driverId)
    {
        printf("Access denied: Trip %d is not assigned to you.\n", tripId);
        return;
    }

    listPassengersForTrip(tripId);
}

void driverDashboard(int driverId, const char *name)
{
    int choice;

    if (!userExistsByIdAndRole(driverId, "DRIVER"))
    {
        printf("Access denied: Active DRIVER role required.\n");
        return;
    }

    while (1)
    {
        printf("\n========== DRIVER DASHBOARD (%s) ==========\n", name);
        printf("1. View Assigned Trips\n");
        printf("2. View Assigned Bus & Route Details\n");
        printf("3. View Passenger List for Assigned Trip\n");
        printf("4. Update Trip Status\n");
        printf("5. Change Password\n");
        printf("6. Logout\n");
        printf("===========================================\n");

        choice = readInteger("Enter your choice: ", 1, 6);

        if (choice == -1 || choice == 6)
        {
            printf("Logging out...\n");
            return;
        }
        switch (choice)
        {
        case 1:
            listTripsForDriver(driverId);
            break;
        case 2:
            viewAssignedTripDetails(driverId);
            break;
        case 3:
            viewPassengersOnAssignedTrip(driverId);
            break;
        case 4:
            updateTripStatusForDriver(driverId);
            break;
        case 5:
            changePassword(driverId);
            break;
        }
    }
}
