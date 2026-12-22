// =====================================================================
//  routes.h  -  MEMBER 2 : Routes, Seat Data & Main Screen (Dashboard)
//  routes.txt / seats.txt handling, random pre-booked seats (rand/srand),
//  route availability by time, routes table screen, dashboard, rules.
// =====================================================================
#ifndef ROUTES_H
#define ROUTES_H
#include "main.h"

// ---- files ----
void loadRoutes();   void saveRoutes();      // routes.txt
void loadSeats();    void saveSeats();       // seats.txt

// ---- route helpers ----
void   initRoutesUI();
int    findRouteIndex(int routeId);                    // index or -1
string routeName(const Route& r);                      // "Saddar to Faizabad"
int    timeToMinutes(const string& hhmm);              // "08:30" -> 510, or -1 if invalid
int    routeAvailability(const Route& r, string& note);// 0 available, 1 boarding soon, 2 departed (next trip tomorrow)
string nextTripDate(const Route& r);                   // date the ticket is valid for
bool   validateRoute(const Route& r, string& err);     // checks admin input
int    addRoute(const Route& r);                       // returns new index or -1
void   updateRoute(int idx, const Route& r);

// ---- seat helpers ----
int  countFreeSeatsRec(int r, int idx = 0);            // RECURSION + default argument
void applyCapacity(int r);                             // seats above capacity become 'N'
void randomBook(int r, int count);                     // books 'count' random seats (rand)
void initSeatMapForRoute(int r);                       // new map with random booked seats

// ---- screens ----
void drawDashboardScreen(sf::RenderWindow& win);   void eventDashboardScreen(const sf::Event& e);
void drawRoutesScreen(sf::RenderWindow& win);      void eventRoutesScreen(const sf::Event& e);
void drawRulesScreen(sf::RenderWindow& win);       void eventRulesScreen(const sf::Event& e);

#endif
