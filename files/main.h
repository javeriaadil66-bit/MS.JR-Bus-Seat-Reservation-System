/*Group members :
  Javeria Adil      - 2602604
  Mobeen Ahmed Khan - 2602626
  Rameen Sagheer    - 2602640
  Saim Khan         - 2602641 */

  //  main.h  -  SHARED HEADER (used by ALL four members)
  //  Online Metro Bus Seat Reservation System  (C++ / SFML 2.6.1 / VS2022)
  //  Contains: constants, colours, structures, enum, global variables
  //  and the shared GUI helper functions (buttons, text boxes, text...).
  //  RULE: nobody edits this file alone - tell the group first!
#ifndef MAIN_H
#define MAIN_H

#ifndef _CRT_SECURE_NO_WARNINGS
#define _CRT_SECURE_NO_WARNINGS      // keeps Visual Studio quiet about old C functions
#endif

#include <SFML/Graphics.hpp>
#include <string>
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <cstdio>
#include <cmath>
#include <cctype>
#include <ctime>
using namespace std;

// ---------------------------------------------------------------------
//  CONSTANTS
// ---------------------------------------------------------------------
const int WIN_W = 800, WIN_H = 600;      // window size
const int ROWS = 10, COLS = 4;           // seat map: 10 rows x 4 seats = 40
const int MAX_ROUTES = 15;               // maximum number of routes
const int MAX_USERS = 100;               // maximum number of passengers
const int MAX_SEL = 4;                   // BR1: max seats in one booking
const string ADMIN_PASSWORD = "admin123";// pre-set administrator password
const double STUDENT_DISCOUNT = 0.20;    // BR4: 20% student discount
const double REFUND_RATE = 0.80;         // BR6: 80% refunded on cancellation

// ---------------------------------------------------------------------
//  COLOUR THEME  (dark navy theme)
// ---------------------------------------------------------------------
const sf::Color C_BG(11, 17, 32);              // #0B1120  window background
const sf::Color C_CARD(24, 33, 53);            // #182135  cards, rows, status bar
const sf::Color C_ROW_ALT(20, 28, 46);         // #141C2E  alternate table row
const sf::Color C_HEADER(31, 41, 66);          // #1F2942  header band, table headers
const sf::Color C_BORDER(51, 65, 92);          // #33415C  borders, secondary buttons
const sf::Color C_BLUE(91, 124, 250);          // #5B7CFA  main buttons (CTA)
const sf::Color C_CYAN(56, 189, 248);          // #38BDF8  accent lines, highlights
const sf::Color C_TEXT(248, 250, 252);         // #F8FAFC  main text
const sf::Color C_MUTED(148, 163, 184);        // #94A3B8  secondary text
const sf::Color C_DANGER_BG(76, 29, 36);       // #4C1D24  danger button / badge
const sf::Color C_DANGER_BORDER(185, 74, 88);  // #B94A58  danger border / booked seat
const sf::Color C_DANGER_TEXT(252, 165, 165);  // #FCA5A5  error / danger text
const sf::Color C_OK(52, 211, 153);            // #34D399  success / free seat
const sf::Color C_WARN(251, 191, 36);          // #FBBF24  warning / money / selected seat
const sf::Color C_WOMEN(244, 114, 182);        // pink marker for the Women & Children rows
// seat colours (as required by the manual)
const sf::Color C_SEAT_FREE = C_OK;              // green  = free
const sf::Color C_SEAT_BOOKED = C_DANGER_BORDER;   // red    = booked
const sf::Color C_SEAT_SEL = C_WARN;            // yellow = selected / reserved
const sf::Color C_SEAT_NONE = C_BORDER;          // grey   = no seat (small bus)

// ---------------------------------------------------------------------
//  SCREEN STATES - one variable (gScreen) tells the main loop what to draw
// ---------------------------------------------------------------------
enum Screen {
    SCR_WELCOME, SCR_REGISTER, SCR_LOGIN, SCR_ADMIN_LOGIN,
    SCR_DASHBOARD, SCR_ROUTES, SCR_SEATMAP, SCR_MYTICKETS, SCR_TICKET,
    SCR_PROFILE, SCR_RULES,
    SCR_ADMIN, SCR_ADMIN_ROUTES, SCR_ADMIN_EDIT, SCR_ADMIN_BOOKINGS, SCR_ADMIN_REPORT
};

// ---------------------------------------------------------------------
//  STRUCTURES (data only - no classes!)
// ---------------------------------------------------------------------
struct Route {
    int id;                 // route id (1,2,3...)
    string from, to;        // "Saddar" , "Pak Secretariat"
    string time;            // departure "08:00"
    string busNo;           // "MB-101"
    int seats;              // bus capacity (1..40)
    int fare;               // fare per seat in Rs
};

struct Passenger {
    int id;                 // passenger id (101,102...)
    string name, username;
    string password;        // stored in coded form (FR15)
};

struct Booking {
    int ticketNo;           // unique ticket number
    int passengerId;
    int routeId;
    string seats;           // seat labels, e.g. "B3;B4"
    int numSeats;
    double total;           // total fare paid
    string status;          // "Active" or "Cancelled"
    string date;            // travel date  YYYY-MM-DD
    bool student;           // student discount used?
};

struct Button { float x, y, w, h; string label; bool enabled; };
struct TextBox {
    float x, y, w, h; string label; string text;
    bool masked; bool numeric; size_t maxLen;
};

// ---------------------------------------------------------------------
//  GLOBAL DATA (defined in main.cpp, shared by every module)
// ---------------------------------------------------------------------
extern sf::Font gFont;                          // the font used everywhere
extern sf::RenderWindow* gWindow;               // pointer to the window
extern Screen gScreen;                          // current screen
extern Route routes[MAX_ROUTES];   extern int routeCount;
extern char seatMap[MAX_ROUTES][ROWS][COLS];    // 'O' free, 'X' booked, 'N' no seat
extern Passenger users[MAX_USERS]; extern int userCount;
extern Booking* bookings;                       // dynamic array (new / delete[])
extern int bookingCount, bookingCap;
extern int currentUser;                         // index in users[], -1 = nobody
extern bool gIsAdmin;                           // true when admin is logged in

// ---------------------------------------------------------------------
//  SHARED HELPER FUNCTIONS (written in main.cpp)
// ---------------------------------------------------------------------
// --- buttons & mouse ---
Button makeButton(float x, float y, float w, float h, const string& label);
bool isClicked(const Button& b, int mx, int my);
bool leftClick(const sf::Event& e);
void drawButton(sf::RenderWindow& win, const Button& b,
    sf::Color fill = C_BLUE, sf::Color txt = C_TEXT);
// --- shapes ---
void drawRoundRect(sf::RenderWindow& win, float x, float y, float w, float h, float r,
    sf::Color fill, sf::Color outline = sf::Color::Transparent, float thick = 0);
void drawCard(sf::RenderWindow& win, float x, float y, float w, float h, sf::Color fill = C_CARD);
void drawMenuCard(sf::RenderWindow& win, const Button& b, const string& title,
    const string& sub, sf::Color col, sf::Color txt, const string& icon);
void drawFrame(sf::RenderWindow& win, const string& title, const string& subtitle,
    bool leftAlign = false);
// --- text (function overloading: two drawText versions) ---
void drawText(sf::RenderWindow& win, const string& s, float x, float y, int size = 18);
void drawText(sf::RenderWindow& win, const string& s, float x, float y, int size,
    sf::Color c, bool bold = false);
void drawTextCentered(sf::RenderWindow& win, const string& s, float cx, float y, int size = 18,
    sf::Color c = C_TEXT, bool bold = false);
// --- text boxes ---
TextBox makeBox(const string& label, float x, float y, float w, bool masked = false,
    bool numeric = false, size_t maxLen = 20);
void drawTextBox(sf::RenderWindow& win, const TextBox& t, bool focused);
bool readTextBox(string& s, const sf::Event& e, size_t maxLen = 20, bool numericOnly = false);
void formEvent(TextBox* boxes, int n, int& focus, const sf::Event& e);
void clearBoxes(TextBox* boxes, int n);
// --- status bar (messages shown in the window, never in the console) ---
void setStatus(const string& msg, bool good);
void drawStatusBar(sf::RenderWindow& win);
void goTo(Screen s);
// --- small utilities ---
int    splitLine(const string& line, char delim, string parts[], int maxParts);
string toLowerStr(string s);
string trimText(string s);
bool   isAllDigits(const string& s);
string fmtMoney(double v);
string clipText(const string& s, size_t n);
int    clampScroll(int scroll, int total, int visible);
tm     localTimeNow(int daysAhead = 0);
int    nowMinutes();
string dateText(int daysAhead);

#endif