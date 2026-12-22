/*Group members :
  Javeria Adil      - 2602604
  Mobeen Ahmed Khan - 2602626
  Rameen Sagheer    - 2602640
  Saim Khan         - 2602641 */

#include "main.h"
#include "auth.h"        // Mobeen Ahmed Khan : login, register, profile
#include "routes.h"      // Saim Khan : routes, seat data, dashboard
#include "booking.h"     // Javeria Adil : seat map, booking, fare
#include "tickets.h"     // Rameen Sagheer : tickets, cancellation, admin
  //  GLOBAL DATA DEFINITIONS
sf::Font gFont;
sf::RenderWindow* gWindow = nullptr;
Screen gScreen = SCR_WELCOME;
Route routes[MAX_ROUTES];       int routeCount = 0;
char seatMap[MAX_ROUTES][ROWS][COLS];
Passenger users[MAX_USERS];     int userCount = 0;
Booking* bookings = nullptr;    int bookingCount = 0, bookingCap = 0;
int currentUser = -1;
bool gIsAdmin = false;

static string statusText = "Ready. Welcome to the MS.JR Bus Seat Reservation System.";
static bool   statusGood = true;
static sf::Clock statusClock;       // message disappears after a few seconds
static sf::Clock caretClock;        // blinking cursor in text boxes
//  BUTTONS AND MOUSE
// Creates a button record.
Button makeButton(float x, float y, float w, float h, const string& label) {
    Button b = { x, y, w, h, label, true };
    return b;
}

// Returns true if the mouse position is inside the button (and enabled).
bool isClicked(const Button& b, int mx, int my) {
    return b.enabled && mx >= b.x && mx <= b.x + b.w && my >= b.y && my <= b.y + b.h;
}

// Returns true if this event is a left mouse click.
bool leftClick(const sf::Event& e) {
    return e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left;
}

// Draws one rounded button with shadow, hover colour and centred label.
void drawButton(sf::RenderWindow& win, const Button& b, sf::Color fill, sf::Color txt) {
    sf::Vector2i m = sf::Mouse::getPosition(win);
    sf::Color f = fill;
    if (!b.enabled) f = C_HEADER;
    else if (isClicked(b, m.x, m.y))             // hover: make the colour lighter
        f = sf::Color((sf::Uint8)min(255, fill.r + 25), (sf::Uint8)min(255, fill.g + 25),
            (sf::Uint8)min(255, fill.b + 25));
    drawRoundRect(win, b.x, b.y + 3, b.w, b.h, 10, sf::Color(0, 0, 0, 90));   // shadow
    drawRoundRect(win, b.x, b.y, b.w, b.h, 10, f);
    sf::Text t(b.label, gFont, 18);
    t.setStyle(sf::Text::Bold);
    t.setFillColor(b.enabled ? txt : C_MUTED);
    while (t.getLocalBounds().width > b.w - 14 && t.getCharacterSize() > 10)
        t.setCharacterSize(t.getCharacterSize() - 1);       // shrink long labels
    sf::FloatRect bb = t.getLocalBounds();
    t.setPosition(b.x + (b.w - bb.width) / 2 - bb.left, b.y + (b.h - bb.height) / 2 - bb.top);
    win.draw(t);
}

//  SHAPES
// Draws a rounded rectangle (SFML has none, so we build it from 4 arcs).
void drawRoundRect(sf::RenderWindow& win, float x, float y, float w, float h, float r,
    sf::Color fill, sf::Color outline, float thick) {
    if (r > h / 2) r = h / 2;
    if (r > w / 2) r = w / 2;
    const int seg = 6;
    const float PI = 3.14159265f;
    float cx[4] = { x + w - r, x + w - r, x + r, x + r };      // arc centres
    float cy[4] = { y + r, y + h - r, y + h - r, y + r };
    float start[4] = { 270.f, 0.f, 90.f, 180.f };              // start angle of each arc
    sf::ConvexShape s;
    s.setPointCount(4 * (seg + 1));
    int k = 0;
    for (int c = 0; c < 4; c++)
        for (int j = 0; j <= seg; j++) {
            float a = (start[c] + 90.f * j / seg) * PI / 180.f;
            s.setPoint(k++, sf::Vector2f(cx[c] + r * cos(a), cy[c] + r * sin(a)));
        }
    s.setFillColor(fill);
    s.setOutlineColor(outline);
    s.setOutlineThickness(thick);
    win.draw(s);
}

// Dark card with soft shadow.
void drawCard(sf::RenderWindow& win, float x, float y, float w, float h, sf::Color fill) {
    drawRoundRect(win, x + 3, y + 4, w, h, 14, sf::Color(0, 0, 0, 70));
    drawRoundRect(win, x, y, w, h, 14, fill, C_BORDER, 2);
}

// Big coloured menu card (dashboard and admin panel).
void drawMenuCard(sf::RenderWindow& win, const Button& b, const string& title,
    const string& sub, sf::Color col, sf::Color txt, const string& icon) {
    sf::Vector2i m = sf::Mouse::getPosition(win);
    bool hover = isClicked(b, m.x, m.y);
    drawRoundRect(win, b.x + 3, b.y + 5, b.w, b.h, 16, sf::Color(0, 0, 0, 80));
    drawRoundRect(win, b.x, b.y, b.w, b.h, 16, col, hover ? C_TEXT : sf::Color::Transparent, hover ? 3.f : 0.f);
    sf::CircleShape c(40);
    c.setPosition(b.x + b.w - 95, b.y + b.h - 95);
    c.setFillColor(sf::Color(255, 255, 255, 70));
    win.draw(c);
    drawTextCentered(win, icon, b.x + b.w - 55, b.y + b.h - 82, 40, txt, true);
    drawText(win, title, b.x + 20, b.y + 20, 25, txt, true);
    drawText(win, sub, b.x + 20, b.y + 62, 15, txt, false);
}

// Page background + navy header band with the title.
void drawFrame(sf::RenderWindow& win, const string& title, const string& subtitle, bool leftAlign) {
    sf::RectangleShape bg(sf::Vector2f((float)WIN_W, (float)WIN_H));
    bg.setFillColor(C_BG);
    win.draw(bg);
    sf::RectangleShape band(sf::Vector2f((float)WIN_W, 90.f));
    band.setFillColor(C_HEADER);
    win.draw(band);
    sf::RectangleShape line(sf::Vector2f((float)WIN_W, 4.f));
    line.setPosition(0, 90);
    line.setFillColor(C_CYAN);
    win.draw(line);
    sf::Color sub = C_CYAN;
    if (leftAlign) {
        drawText(win, title, 24, 16, 20, C_TEXT, true);
        drawText(win, subtitle, 24, 52, 16, sub);
    }
    else {
        drawTextCentered(win, title, WIN_W / 2.f, 14, 28, C_TEXT, true);
        drawTextCentered(win, subtitle, WIN_W / 2.f, 56, 16, sub);
    }
}
//  TEXT  (two overloaded drawText functions + a centred version)
// Version 1: main text colour, size has a default argument.
void drawText(sf::RenderWindow& win, const string& s, float x, float y, int size) {
    drawText(win, s, x, y, size, C_TEXT, false);
}

// Version 2: with colour and optional bold.
void drawText(sf::RenderWindow& win, const string& s, float x, float y, int size,
    sf::Color c, bool bold) {
    sf::Text t(s, gFont, (unsigned)size);
    t.setFillColor(c);
    t.setPosition(x, y);
    if (bold) t.setStyle(sf::Text::Bold);
    win.draw(t);
}

// Text centred around the x position cx.
void drawTextCentered(sf::RenderWindow& win, const string& s, float cx, float y, int size,
    sf::Color c, bool bold) {
    sf::Text t(s, gFont, (unsigned)size);
    t.setFillColor(c);
    if (bold) t.setStyle(sf::Text::Bold);
    sf::FloatRect b = t.getLocalBounds();
    t.setPosition(cx - b.width / 2 - b.left, y);
    win.draw(t);
}
//  TEXT BOXES
// Creates a text box (label is drawn above the box).
TextBox makeBox(const string& label, float x, float y, float w, bool masked,
    bool numeric, size_t maxLen) {
    TextBox t;
    t.x = x; t.y = y; t.w = w; t.h = 38;
    t.label = label; t.text = "";
    t.masked = masked; t.numeric = numeric; t.maxLen = maxLen;
    return t;
}

// Draws a text box: label, border (cyan when focused), text, blinking cursor.
void drawTextBox(sf::RenderWindow& win, const TextBox& t, bool focused) {
    drawText(win, t.label, t.x, t.y - 22, 15, C_TEXT, true);
    drawRoundRect(win, t.x, t.y, t.w, t.h, 8, C_BG, focused ? C_CYAN : C_BORDER, 2);
    string shown = t.masked ? string(t.text.size(), '*') : t.text;
    if (focused && ((int)(caretClock.getElapsedTime().asSeconds() * 2) % 2 == 0)) shown += "|";
    drawText(win, shown, t.x + 10, t.y + 8, 18, C_TEXT, false);
}

// Adds a typed character to the string (handles backspace). Returns true if changed.
// Commas and semicolons are blocked because the data files use them as separators.
bool readTextBox(string& s, const sf::Event& e, size_t maxLen, bool numericOnly) {
    if (e.type != sf::Event::TextEntered) return false;
    sf::Uint32 c = e.text.unicode;
    if (c == 8) {                                   // backspace
        if (s.empty()) return false;
        s.erase(s.size() - 1);
        return true;
    }
    if (c < 32 || c > 126 || c == ',' || c == ';') return false;
    if (numericOnly && (c < '0' || c > '9')) return false;
    if (s.size() >= maxLen) return false;
    s += (char)c;
    return true;
}

// Handles focus (mouse click / Tab key) and typing for a group of text boxes.
// 'boxes' is a pointer to the first box of an array, 'focus' is passed by reference.
void formEvent(TextBox* boxes, int n, int& focus, const sf::Event& e) {
    if (leftClick(e)) {
        for (int i = 0; i < n; i++)
            if (e.mouseButton.x >= boxes[i].x && e.mouseButton.x <= boxes[i].x + boxes[i].w &&
                e.mouseButton.y >= boxes[i].y && e.mouseButton.y <= boxes[i].y + boxes[i].h)
                focus = i;
    }
    else if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Tab) {
        focus = (focus + 1) % n;
    }
    else if (e.type == sf::Event::TextEntered && focus >= 0 && focus < n) {
        readTextBox(boxes[focus].text, e, boxes[focus].maxLen, boxes[focus].numeric);
    }
}

// Empties every text box of a form.
void clearBoxes(TextBox* boxes, int n) {
    for (int i = 0; i < n; i++) boxes[i].text = "";
}
//  STATUS BAR  (all messages are shown here - FR10)
void setStatus(const string& msg, bool good) {
    statusText = msg;
    statusGood = good;
    statusClock.restart();
}

void drawStatusBar(sf::RenderWindow& win) {
    sf::RectangleShape bar(sf::Vector2f((float)WIN_W, 40.f));
    bar.setPosition(0, 560);
    bar.setFillColor(C_CARD);
    win.draw(bar);
    sf::RectangleShape line(sf::Vector2f((float)WIN_W, 2.f));
    line.setPosition(0, 560);
    line.setFillColor(C_CYAN);
    win.draw(line);
    string msg = statusText;
    sf::Color col = statusGood ? C_OK : C_DANGER_TEXT;
    if (statusClock.getElapsedTime().asSeconds() > 8.f) { msg = "Ready."; col = C_MUTED; }
    drawText(win, "Status:", 14, 571, 16, C_TEXT, true);
    drawText(win, clipText(msg, 88), 80, 571, 16, col, false);
}

void goTo(Screen s) { gScreen = s; }
//  SMALL UTILITIES
// Splits a line at 'delim' into parts[]; returns the number of parts.
int splitLine(const string& line, char delim, string parts[], int maxParts) {
    int n = 0;
    string cur;
    for (size_t i = 0; i <= line.size(); i++) {
        if (i == line.size() || line[i] == delim) {
            if (n < maxParts) parts[n++] = cur;
            cur.clear();
        }
        else if (line[i] != '\r' && line[i] != '\n') cur += line[i];
    }
    return n;
}

string toLowerStr(string s) {
    for (size_t i = 0; i < s.size(); i++) s[i] = (char)tolower((unsigned char)s[i]);
    return s;
}

string trimText(string s) {
    while (!s.empty() && s[0] == ' ') s.erase(0, 1);
    while (!s.empty() && s[s.size() - 1] == ' ') s.erase(s.size() - 1);
    return s;
}

bool isAllDigits(const string& s) {
    if (s.empty()) return false;
    for (size_t i = 0; i < s.size(); i++) if (!isdigit((unsigned char)s[i])) return false;
    return true;
}

// 48 -> "48"   38.4 -> "38.4"   (no useless zeros)
string fmtMoney(double v) {
    char buf[32];
    snprintf(buf, sizeof buf, "%.2f", v);
    string s = buf;
    while (!s.empty() && s[s.size() - 1] == '0') s.erase(s.size() - 1);
    if (!s.empty() && s[s.size() - 1] == '.') s.erase(s.size() - 1);
    return s;
}

// Shortens long text so that it fits in a table column.
string clipText(const string& s, size_t n) {
    if (s.size() <= n) return s;
    return s.substr(0, n - 2) + "..";
}

// Keeps a scroll position inside the valid range.
int clampScroll(int scroll, int total, int visible) {
    int maxS = total - visible;
    if (maxS < 0) maxS = 0;
    if (scroll > maxS) scroll = maxS;
    if (scroll < 0) scroll = 0;
    return scroll;
}

// Local time now (+ daysAhead days).
tm localTimeNow(int daysAhead) {
    time_t t = time(0) + (time_t)daysAhead * 86400;
    tm out;
#ifdef _MSC_VER
    localtime_s(&out, &t);
#else
    localtime_r(&t, &out);
#endif
    return out;
}

int nowMinutes() {
    tm t = localTimeNow(0);
    return t.tm_hour * 60 + t.tm_min;
}

// Date as YYYY-MM-DD (0 = today, 1 = tomorrow).
string dateText(int daysAhead) {
    tm t = localTimeNow(daysAhead);
    char buf[16];
    strftime(buf, sizeof buf, "%Y-%m-%d", &t);
    return string(buf);
}

//  PROGRAM START / STOP, EVENT LOOP AND SCREEN DISPATCHER
// Tries to load a font: next to the .exe first, then the Windows fonts folder.
static bool loadFont() {
    const char* paths[4] = { "arial.ttf", "C:/Windows/Fonts/arial.ttf",
                             "C:/Windows/Fonts/segoeui.ttf",
                             "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf" };
    for (int i = 0; i < 4; i++)
        if (gFont.loadFromFile(paths[i])) return true;
    return false;
}

// Loads all files and builds every screen's buttons and text boxes.
static void initApp() {
    bookingCap = 50;
    bookings = new Booking[bookingCap];       // dynamic array
    bookingCount = 0;
    loadUsers();
    loadRoutes();
    loadSeats();                              // random pre-booked seats are created here
    loadBookings();
    initAuthUI();
    initRoutesUI();
    initBookingUI();
    initTicketsUI();
}

// Saves everything and frees the dynamic memory.
static void shutdownApp() {
    saveUsers();
    saveRoutes();
    saveSeats();
    saveBookings();
    delete[] bookings;
    bookings = nullptr;
}

// Sends a mouse/keyboard event to the module of the current screen.
static void dispatchEvent(const sf::Event& e) {
    switch (gScreen) {
    case SCR_WELCOME:        eventWelcomeScreen(e);       break;
    case SCR_REGISTER:       eventRegisterScreen(e);      break;
    case SCR_LOGIN:          eventLoginScreen(e);         break;
    case SCR_ADMIN_LOGIN:    eventAdminLoginScreen(e);    break;
    case SCR_PROFILE:        eventProfileScreen(e);       break;
    case SCR_DASHBOARD:      eventDashboardScreen(e);     break;
    case SCR_ROUTES:         eventRoutesScreen(e);        break;
    case SCR_RULES:          eventRulesScreen(e);         break;
    case SCR_SEATMAP:        eventSeatMapScreen(e);       break;
    case SCR_MYTICKETS:      eventMyTicketsScreen(e);     break; //ticketscreen 
    case SCR_TICKET:         eventTicketScreen(e);        break;//ticketafterbookings
    case SCR_ADMIN:          eventAdminScreen(e);         break;
    case SCR_ADMIN_ROUTES:   eventAdminRoutesScreen(e);   break;
    case SCR_ADMIN_EDIT:     eventAdminEditScreen(e);     break;
    case SCR_ADMIN_BOOKINGS: eventAdminBookingsScreen(e); break;
    case SCR_ADMIN_REPORT:   eventAdminReportScreen(e);   break;
    }
}

// Reads all pending SFML events.
static void handleEvents(sf::RenderWindow& win) {
    sf::Event e;
    while (win.pollEvent(e)) {
        if (e.type == sf::Event::Closed) win.close();
        else dispatchEvent(e);
    }
}

// Draws the current screen.
static void drawCurrentScreen(sf::RenderWindow& win) {
    switch (gScreen) {
    case SCR_WELCOME:        drawWelcomeScreen(win);       break;
    case SCR_REGISTER:       drawRegisterScreen(win);      break;
    case SCR_LOGIN:          drawLoginScreen(win);         break;
    case SCR_ADMIN_LOGIN:    drawAdminLoginScreen(win);    break;
    case SCR_PROFILE:        drawProfileScreen(win);       break;
    case SCR_DASHBOARD:      drawDashboardScreen(win);     break;
    case SCR_ROUTES:         drawRoutesScreen(win);        break;
    case SCR_RULES:          drawRulesScreen(win);         break;
    case SCR_SEATMAP:        drawSeatMapScreen(win);       break;
    case SCR_MYTICKETS:      drawMyTicketsScreen(win);     break;
    case SCR_TICKET:         drawTicketScreen(win);        break;
    case SCR_ADMIN:          drawAdminScreen(win);         break;
    case SCR_ADMIN_ROUTES:   drawAdminRoutesScreen(win);   break;
    case SCR_ADMIN_EDIT:     drawAdminEditScreen(win);     break;
    case SCR_ADMIN_BOOKINGS: drawAdminBookingsScreen(win); break;
    case SCR_ADMIN_REPORT:   drawAdminReportScreen(win);   break;
    }
}

int main() {
    srand((unsigned)time(0));                 // seed: makes the pre-booked seats random
    if (!loadFont()) return 1;                // put arial.ttf next to the program if this fails
    sf::RenderWindow window(sf::VideoMode(WIN_W, WIN_H),
        "MS.JR Bus Seat Reservation",
        sf::Style::Titlebar | sf::Style::Close);
    gWindow = &window;
    window.setFramerateLimit(60);
    initApp();
    while (window.isOpen()) {                 // the SFML main loop
        handleEvents(window);
        window.clear(C_BG);
        drawCurrentScreen(window);
        drawStatusBar(window);
        window.display();
    }
    shutdownApp();
    return 0;
}