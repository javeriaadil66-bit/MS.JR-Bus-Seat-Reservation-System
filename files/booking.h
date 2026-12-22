// Javeria Adil 2602604
// Rameen Sagheer 2602640
// Mobeen Ahmed 2602626
// Saim Khan 2602641
// 
//  Seat Map & Booking shared file

#ifndef BOOKING_H
#define BOOKING_H
#include "main.h"

// ---- bookings data (dynamic array) ----
void initBookingUI();
void loadBookings();                       // reads bookings.txt
void saveBookings();                       // writes bookings.txt
int  addBooking(const Booking& b);         // grows the dynamic array if needed; returns index
int  findBookingByTicket(int ticketNo, int i = 0);   // RECURSIVE search, -1 if not found
int  nextTicketNo();                       // unique ticket number
int  countActiveTickets(int passengerId);

// ---- seat helpers ----
string seatLabel(int row, int col);                          // (2,1) -> "B3"
bool   parseSeatLabel(const string& s, int& row, int& col);  // "B3" -> row 2, col 1 (false if wrong)
bool   isSeatFree(int routeIdx, int row, int col);
double calculateFare(int routeFare, int n, bool student);    // BR3 + BR4

// ---- screen ----
void openSeatMap(int routeIdx);
void drawSeatMapScreen(sf::RenderWindow& win);
void eventSeatMapScreen(const sf::Event& e);
#endif
