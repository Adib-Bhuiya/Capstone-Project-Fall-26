#include <stdio.h>

/* External helpers */
void reviewBookingRequests(void);
void listAllBookings(void);
void changePassword(int userId);
int readInteger(const char *prompt, int min, int max);
int userExistsByIdAndRole(int targetId, const char *requiredRole);
void searchTrips(void);
void listAllTrips(void);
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
int displaySeatMap(int tripId, int totalSeats);
void createBookingWorkflow(int actorUserId, int isCustomer);
void listAllBookings(void);
void viewTicketWorkflow(int actorUserId, int isStaff);
void cancelBookingWorkflow(int actorUserId, int isStaff);

static void viewSeatsForTrip(void)
{
    int tripId, busId, totalSeats;

    listAllTrips();
    tripId = readInteger("\nEnter Trip ID to view seats (0 to cancel): ", 0, 2147483647);
    if (tripId <= 0)
        return;

    if (getTripById(tripId, &busId, NULL, NULL, NULL, 0, NULL, 0, NULL, 0, NULL, NULL, 0) != 1)
    {
        printf("Trip ID %d not found.\n", tripId);
        return;
    }

    if (getBusById(busId, NULL, 0, NULL, 0, &totalSeats, NULL, 0) != 1)
    {
        printf("Bus information not found.\n");
        return;
    }

    displaySeatMap(tripId, totalSeats);
}

void bookingAgentDashboard(int agentId, const char *name)
{
    int choice;

    if (!userExistsByIdAndRole(agentId, "BOOKING_AGENT"))
    {
        printf("Access denied: Active BOOKING_AGENT role required.\n");
        return;
    }

    while (1)
    {
        printf("\n========== BOOKING AGENT DASHBOARD (%s) ==========\n", name);
        printf("1. Search Trips for Walk-in Passenger\n");
        printf("2. View Available Seats for a Trip\n");
        printf("3. Create Booking & Process Payment (Issue Ticket)\n");
        printf("4. Review Customer Booking Requests\n");
        printf("5. View All Bookings\n");
        printf("6. View / Print Ticket\n");
        printf("7. Assist with Booking Cancellation\n");
        printf("8. Change Password\n");
        printf("9. Logout\n");
        printf("==================================================\n");

        choice = readInteger("Enter your choice: ", 1, 9);

        if (choice == -1 || choice == 9)
        {
            printf("Logging out...\n");
            return;
        }
        switch (choice)
        {
        case 1:
            searchTrips();
            break;
        case 2:
            viewSeatsForTrip();
            break;
        case 3:
            createBookingWorkflow(agentId, 0);
            break;
        case 4:
            reviewBookingRequests();
            break;
        case 5:
            listAllBookings();
            break;
        case 6:
            viewTicketWorkflow(agentId, 1);
            break;
        case 7:
            cancelBookingWorkflow(agentId, 1);
            break;
        case 8:
            changePassword(agentId);
            break;
        }
    }
}
