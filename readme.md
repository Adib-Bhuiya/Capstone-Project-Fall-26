# Transport Booking System

A C99-based Command-Line Interface (CLI) Transport Booking System developed by **Group 07** for academic purposes.

## Contributors

| Name | Student ID |
|---|---|
| Md. Hadiuzzaman Bhuiyan (Adib) | 253-35-061 |
| Nafis Al Nafi | 252-35-536 |
| Md. Rakibul Islam | 253-35-263 |

## Project Overview

The Transport Booking System is designed to simplify transport operations, trip scheduling, seat reservations, payments, and ticket management through a role-based system.

## Key Features

- **Authentication:** User registration, login, password verification, and account recovery.
- **Role-Based Access:** Five roles: ADMIN, CUSTOMER, DRIVER, OPERATOR, and BOOKING_AGENT.
- **Bus Management:** Add, view, update, and delete bus records.
- **Route Management:** Manage transport routes and destinations.
- **Trip Management:** Schedule trips and prevent overlapping bus and driver assignments.
- **Booking Management:** Search trips, select seats, and manage reservations.
- **Payment Simulation:** Supports CASH, MOBILE_BANKING, and CARD.
- **E-Ticket Generation:** Generate and view electronic tickets.
- **Cancellation & Refund:** Automated refund calculation based on departure time.
- **Reports:** Monitor bookings, payments, users, and transport operations.

## Technologies Used

- **Programming Language:** C99
- **Cryptographic Library:** OpenSSL
- **Data Storage:** Pipe-delimited text files (`.csv`)
- **Compiler:** GCC

## Project Structure

```text
Capstone-Project/
├── main.c
├── readme.md
├── database/
│   ├── users.csv
│   ├── buses.csv
│   ├── routes.csv
│   ├── trips.csv
│   ├── bookings.csv
│   ├── payments.csv
│   └── tickets.csv
└── src/
    ├── admin.c
    ├── auth.c
    ├── booking.c
    ├── booking_agent.c
    ├── bus.c
    ├── database.c
    ├── driver.c
    ├── operator.c
    ├── payment.c
    ├── route.c
    ├── security.c
    ├── ticket.c
    ├── trip.c
    ├── user.c
    └── utils.c
```

## Compilation and Execution

Make sure GCC and OpenSSL development libraries are installed.

Compile the project:

```bash
gcc -std=c99 -Wall -Wextra -pedantic main.c src/*.c -o main -lssl -lcrypto
```

Run the application:

```bash
./main
```

## Default Administrator Account

If an administrator account does not already exist, the system automatically creates one during database initialization.

- **Email:** `admin@transport.com`
- **Password:** `admin123`

## Storage Information

The system stores user, bus, route, trip, booking, payment, and ticket records in separate pipe-delimited files inside the `database/` directory.

**Note:** This project is developed for academic demonstration. Its file-based storage is intended for single-process operation and is not designed for concurrent production environments.
