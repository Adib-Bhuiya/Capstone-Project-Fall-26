# Transport Booking System

A Transport Booking System made by Group - 07

Md. Hadiuzzaman Bhuiyan (Adib)    253-35-061
Nafis Al Nafi                     252-35-536
Md. Rakibul Islam                 253-35-263

## Features

- **Unified Authentication & Account Recovery**:
  - Public registration for `CUSTOMER` accounts.
  - 3-attempt password verification.
  - Random security question recovery (3 stored questions: best friend, hobby, favourite colour).
  - Password reset on correct security answer; automatic account `BLOCKED` status on incorrect answer.
- **Role-Based Access Control (5 Actors)**:
  - `CUSTOMER`: Search trips, view seat map (`2 + aisle + 2`, max 60 seats), book multiple seats, pay via simulated payment, view e-tickets, view booking history, cancel eligible bookings with automatic refund calculation.
  - `DRIVER`: View assigned trips, bus/route details, passenger lists for assigned trips, and update trip status (`SCHEDULED`, `IN_TRANSIT`, `COMPLETED`, `DELAYED`).
  - `OPERATOR`: Create trips, manage schedules, assign buses/drivers (with overlap prevention), view operational summaries and passenger lists.
  - `BOOKING_AGENT`: Search trips, view seat maps, book seats and process payments for walk-in passengers, issue/view tickets, and assist with cancellations.
  - `ADMIN`: Full user management (create `DRIVER`, `OPERATOR`, `BOOKING_AGENT` accounts, block/unblock users), bus/route/trip management (with referential safety checks), booking/payment monitoring, and system reports.
- **Payment Simulation**: Supports `CASH` (always succeeds), `MOBILE_BANKING` (~90% success), and `CARD` (~90% success) with up to 3 attempts; failed/cancelled payments automatically release reserved seats.
- **Cancellation & Refund Policy**:
  - `>= 24 hours` before departure: **100% refund**
  - `6–24 hours` before departure: **50% refund**
  - `< 6 hours` or after departure: **0% refund**

## Project Structure

```text
Capstone Project/
├── main.c                  # Entry point, main menu, and role dashboard dispatch
├── readme.md               # Project documentation
├── database/               # Pipe-delimited (.txt) storage files
│   ├── users.txt
│   ├── buses.txt
│   ├── routes.txt
│   ├── trips.txt
│   ├── bookings.txt
│   ├── payments.txt
│   └── tickets.txt
└── src/
    ├── admin.c             # Administrator dashboard & user/system management
    ├── auth.c              # Customer registration & unified login
    ├── booking.c           # Seat map, booking workflow, cancellation, customer dashboard
    ├── booking_agent.c     # Counter staff dashboard
    ├── bus.c               # Bus CRUD & referential checks
    ├── database.c          # Database file initialization, admin seeding, safe temp-file replace
    ├── driver.c            # Driver dashboard & assigned trip operations
    ├── operator.c          # Transport operator dashboard
    ├── payment.c           # Payment simulation & payment monitoring
    ├── route.c             # Route CRUD & referential checks
    ├── security.c          # Security-question recovery & account blocking
    ├── ticket.c            # E-ticket generation & display
    ├── trip.c              # Trip CRUD, search, and bus/driver overlap detection
    ├── user.c              # User record management & validation
    └── utils.c             # Safe input (fgets/strtol/strtod), pipe parsing, date/time helpers
```

## Database Schemas (`|` separated)

- `users.txt`: `ID|NAME|EMAIL|PASSWORD|PHONE|ROLE|STATUS|BEST_FRIEND|HOBBY|FAVOURITE_COLOR`
- `buses.txt`: `ID|NAME|BUS_NUMBER|TOTAL_SEATS|BUS_TYPE`
- `routes.txt`: `ID|DEPARTURE|DESTINATION|DISTANCE_KM`
- `trips.txt`: `ID|BUS_ID|ROUTE_ID|DRIVER_ID|DATE|DEP_TIME|ARR_TIME|FARE|STATUS`
- `bookings.txt`: `ID|CUSTOMER_ID|TRIP_ID|SEAT_NO|PASSENGER_NAME|PASSENGER_PHONE|PASSENGER_AGE|TOTAL_FARE|STATUS|BOOKING_DATE`
- `payments.txt`: `ID|BOOKING_ID|AMOUNT|METHOD|STATUS|PAYMENT_DATE`
- `tickets.txt`: `ID|BOOKING_ID|ISSUED_DATE|STATUS`

## Compilation & Execution

Compile all C99 source files with strict warnings enabled:

```bash
gcc -std=c99 -Wall -Wextra -pedantic main.c src/*.c -o main -lssl -lcrypto
./main
```

Run the application:

```bash
./main
```

## Default Administrator Credentials

If no `ADMIN` account exists in `database/users.txt`, `initializeDatabase()` automatically seeds a default administrator:

- **Email**: `admin@transport.com`
- **Password**: `admin123`

## Testing Instructions

1. **Authentication & Recovery**: Register a new customer, test duplicate email rejection, test 3 wrong passwords -> correct security answer (password reset), and 3 wrong passwords -> wrong security answer (account `BLOCKED`).
2. **Admin & Staff Setup**: Log in as `ADMIN`, create `DRIVER`, `OPERATOR`, and `BOOKING_AGENT` accounts, add a bus and a route, and verify buses/routes referenced by trips cannot be deleted.
3. **Trips & Overlap Prevention**: Log in as `OPERATOR`, create a trip, and verify overlapping bus or driver assignments on the same date/time are rejected.
4. **Booking, Payment & Tickets**: Log in as `CUSTOMER` or `BOOKING_AGENT`, search trips, view the `2 + aisle + 2` seat map, book seats, test `CASH` / `CARD` / `MOBILE_BANKING` payments, and inspect the generated e-ticket.
5. **Cancellation & Driver Status**: Cancel a booking to verify seat release and refund calculation, and log in as `DRIVER` to view assigned trips/passengers and update trip status.

## Known & Security Limitations

- **Plaintext Storage**: Passwords and security question answers in `database/users.txt` are stored in plaintext (no external cryptographic hashing library is linked to keep pure standard C99 compilation). This is suitable only for academic demonstration and not for production use.
- **Single-Process File Storage**: Text files do not support concurrent multi-user file locking.
- **Same-Day Trip Schedules**: Overlap detection assumes trip departure and arrival times fall on the same calendar date (`YYYY-MM-DD`).
