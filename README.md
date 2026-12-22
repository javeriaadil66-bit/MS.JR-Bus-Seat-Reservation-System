# MS.JR Bus Seat Reservation System

A desktop **Islamabad–Rawalpindi Metro Transit** seat reservation system built in **C++** and **SFML 2.6.1** (Visual Studio 2022), featuring a dark-navy GUI, interactive 40-seat bus maps, fare and discount calculations, `.txt` ticket receipts, and an administrator panel.

## Team
- **Javeria Adil** (2602604) — Seat map, booking logic, fare calculation (`booking.h`, `booking.cpp`)
- **Mobeen Ahmed Khan** (2602626) — Accounts, login, registration, profile editing, password encoding (`auth.h`, `auth.cpp`)
- **Saim Khan** (2602641) — Routes, seat capacity/availability, dashboard, rules (`routes.h`, `routes.cpp`)
- **Rameen Sagheer** (2602640) — Tickets, cancellations, `.txt` ticket export, admin panel & reports (`tickets.h`, `tickets.cpp`)

## Features
- **Authentication & Profiles:** Passenger sign-up/login with position-shifted hex password encoding, profile updates, and administrator login (`users.txt`).
- **Routes & Time-Aware Availability:** Scrollable route table with live clock checks (`Available`, `Boarding soon`, `Departed` rolling to the next trip date) and recursive free-seat counting.
- **Interactive 40-Seat Map (10×4):**
  - Free (`O`), booked (`X`), selected, and unavailable (`N`) states with hover tooltips and a confirmation modal.
  - Rows 1–2 reserved for **Women & Children**, up to **4 seats** per booking, and a **20% student discount**.
  - Shortcuts: `S` (student discount), `W` (passenger type), `C` (clear), `Esc` (back/close modal).
- **Tickets & Refunds:** Search and view tickets, export receipts to `ticket_<no>.txt`, and cancel active bookings with an **80% refund** (20% service fee).
- **Administrator Panel:** Add/edit routes (1–40 capacity, Rs. 1–1000 fare), search all bookings by ticket number or passenger name, and view per-route and total revenue reports.
- **Persistence & Logging:** Dynamic `bookings` array with automatic growth, `routes.txt`, `seats.txt`, `bookings.txt`, and append-only `booking_log.txt`.

## Screenshots

### Welcome & Login
![MS.JR Welcome Screen](![alt text](image.png))

### Interactive 40-Seat Map & Booking Summary
![Interactive Bus Seat Map with Hover Tooltip](![alt text](image-1.png))

### Digital Ticket Receipt
![Digital Bus Ticket Receipt](![alt text](image-2.png))

### Administrator Revenue Report
![Admin Revenue Report](![alt text](image-3.png))

## Project Structure
- `main.h` / `main.cpp` — Shared constants, theme colors, structs, SFML UI helpers, event loop, and screen dispatcher
- `auth.h` / `auth.cpp` — Passenger/admin authentication and profile screens
- `routes.h` / `routes.cpp` — Route/seat file I/O, dashboard, routes table, and rules screen
- `booking.h` / `booking.cpp` — Seat selection, fare calculation, booking persistence, and logging
- `tickets.h` / `tickets.cpp` — Ticket history, `.txt` printing, cancellations, and admin views

## Build & Run (Windows / VS2022 + SFML 2.6.1)
1. Open the project in **Visual Studio 2022** configured with **SFML 2.6.1** (`SFML::Graphics`, `SFML::Window`, `SFML::System`).
2. Place `arial.ttf` next to the executable (fallbacks check Windows/Linux font paths).
3. Build and run; `users.txt`, `routes.txt`, `seats.txt`, and `bookings.txt` are loaded or created automatically.