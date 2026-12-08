# Railway Reservation with Waiting-List Promotion

A C++ console application that simulates train seat booking with fixed seats per class (**SL, 3A, 2A**), automatic PNR generation, a waiting list, and **automatic promotion** of the first waiting passenger when a confirmed ticket is cancelled.

**Domain:** Railway Reservation
**Author:** Prem Kumar — Dept. of Computer Science & Engineering, Arya College of Engineering

## Problem Statement
Simulate seat booking for a train with a fixed number of seats per class (SL, 3A, 2A). A confirmed ticket gets a PNR from an auto-generated sequence. When seats are full, passengers go to a waiting list. If a confirmed ticket is cancelled, the first waiting passenger of that class is promoted automatically.

## Objective
Manage arrays of objects with careful error handling for a booking system with state changes.

## Key Features
1. Book tickets for one or more passengers in a chosen class
2. Unique PNR numbers using a static counter
3. Confirmed and waiting arrays per class, with promotion on cancellation
4. Exceptions for invalid class, invalid age and over-booking
5. Every transaction saved to a file; reservation chart printed for the train

## OOP Concepts Used
| Concept | Where |
|---|---|
| Classes & Objects | `Passenger`, `Ticket`, `TrainClass`, `Train`, `Logger` |
| Constructors | `Passenger` (validation), `Ticket`, `TrainClass`, `Train` |
| Static Members | `Ticket::pnrCounter` (PNR generator), `Logger::FILE_NAME` |
| Array of Objects | `Ticket confirmed[]` and `Ticket waiting[]` in each `TrainClass` |
| Exception Handling | Custom `BookingException` with try/catch in the menu and demo |
| File Handling | Transactions appended to `transactions.log` with timestamps |

## Project Structure
```
railway-reservation-waitlist/
├── src/
│   └── railway_reservation.cpp
├── docs/
│   ├── sample_output.txt
│   └── sample_transactions.log
├── Makefile
├── README.md
├── LICENSE
└── .gitignore
```

## Build & Run
```bash
# using make
make          # build
make run      # interactive menu
make demo     # automatic demo

# or directly
g++ -std=c++11 src/railway_reservation.cpp -o railway
./railway          # menu
./railway demo     # demo
```

## Train Configuration
| Class | Seats | Waiting-list limit |
|---|---|---|
| SL | 4 | 3 |
| 3A | 3 | 3 |
| 2A | 2 | 3 |

Change these in the `Train` constructor. Array bounds are `MAX_SEATS` / `MAX_WL` (10).

## Sample Output
See [`docs/sample_output.txt`](docs/sample_output.txt) and [`docs/sample_transactions.log`](docs/sample_transactions.log). Short extract:

```
Class SL  (Seats: 4/4 booked, Waiting: 2/3)
Seat    PNR       Name                Age   Sex  Status
1       1000001   Prem                20    M    CNF
...
-       1000005   Meena               29    F    WL/1

# After cancelling PNR 1000001:
Waiting passenger Meena (PNR 1000005) promoted to CONFIRMED, seat 1.
```

## Exceptions Handled
- Invalid class (not SL / 3A / 2A)
- Invalid age (outside 1–120), empty name, invalid gender
- Over-booking (seats + waiting list full, or request larger than remaining space — booking is all-or-nothing)
- PNR not found on cancellation
- Non-numeric input in the menu

## License
MIT
