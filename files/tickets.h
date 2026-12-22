// =====================================================================
//  tickets.h  -  MEMBER 4 : Tickets, Cancellation & Administrator
//  My tickets list, ticket view / print, cancellation (80% refund),
//  administrator panel: manage routes, all bookings, revenue report.
// =====================================================================
#ifndef TICKETS_H
#define TICKETS_H
#include "main.h"

void initTicketsUI();

// ---- passenger side ----
void openMyTickets(bool focusCancelBox);                 // list of own tickets
void openTicket(int bookingIdx);                         // ticket screen
bool cancelBooking(int ticketNo, string& msg);           // BR6, msg is passed by reference
void printTicket(int bookingIdx);                        // writes ticket_XXXX.txt

void drawMyTicketsScreen(sf::RenderWindow& win);   void eventMyTicketsScreen(const sf::Event& e);
void drawTicketScreen(sf::RenderWindow& win);      void eventTicketScreen(const sf::Event& e);

// ---- administrator side ----
void drawAdminScreen(sf::RenderWindow& win);         void eventAdminScreen(const sf::Event& e);
void drawAdminRoutesScreen(sf::RenderWindow& win);   void eventAdminRoutesScreen(const sf::Event& e);
void drawAdminEditScreen(sf::RenderWindow& win);     void eventAdminEditScreen(const sf::Event& e);
void drawAdminBookingsScreen(sf::RenderWindow& win); void eventAdminBookingsScreen(const sf::Event& e);
void drawAdminReportScreen(sf::RenderWindow& win);   void eventAdminReportScreen(const sf::Event& e);

#endif
