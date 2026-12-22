/*Group members :
  Javeria Adil      - 2602604
  Mobeen Ahmed Khan - 2602626
  Rameen Sagheer    - 2602640
  Saim Khan         - 2602641 */
#include "auth.h"

#include "routes.h"
#include "auth.h"        // openProfile(), doLogout()
#include "booking.h"     // openSeatMap(), countActiveTickets()
#include "tickets.h"     // openMyTickets()

const int ROUTE_ROWS = 7;                 // table rows visible on the screen
static int routeScroll = 0;               // first visible row
static Button dashCard[4], dashCardBtn[4], dashTop[2];    // dashboard cards, inner buttons, Edit Profile, Logout
static Button rtBack, rtUp, rtDown;       // routes screen buttons
static Button rulesBack;

// Dashboard card geometry (kept in sync with initRoutesUI & hit-testing)
static const float DASH_X[4] = { 40.f, 420.f, 40.f, 420.f };
static const float DASH_Y[4] = { 130.f, 130.f, 315.f, 315.f };
static const float DASH_W = 340.f;
static const float DASH_H = 150.f;

static bool pointInRect(int mx, int my, float x, float y, float w, float h) {
    return mx >= x && mx <= x + w && my >= y && my <= y + h;
}


//  ROUTE HELPERS

// "Saddar to Faizabad" -> from = "Saddar", to = "Faizabad"
static void splitRouteName(const string& full, string& from, string& to) {
    size_t p = full.find(" to ");
    if (p == string::npos) { from = full; to = ""; }
    else { from = full.substr(0, p); to = full.substr(p + 4); }
}

string routeName(const Route& r) {
    return r.to.empty() ? r.from : r.from + " to " + r.to;
}

int findRouteIndex(int routeId) {
    for (int i = 0; i < routeCount; i++) if (routes[i].id == routeId) return i;
    return -1;
}

// "08:30" -> 510 minutes. Returns -1 when the text is not a valid HH:MM time.
int timeToMinutes(const string& t) {
    if (t.size() != 5 || t[2] != ':') return -1;
    if (!isdigit((unsigned char)t[0]) || !isdigit((unsigned char)t[1]) ||
        !isdigit((unsigned char)t[3]) || !isdigit((unsigned char)t[4])) return -1;
    int h = (t[0] - '0') * 10 + (t[1] - '0');
    int m = (t[3] - '0') * 10 + (t[4] - '0');
    if (h > 23 || m > 59) return -1;
    return h * 60 + m;
}

// Compares the departure with the clock of the computer.
//  0 = still available today, 1 = boarding soon (<= 15 min), 2 = already left today.
// A route that already left is still LISTED and its booking stays OPEN: the
// ticket is simply for the next trip tomorrow. 'note' explains when (by reference).
int routeAvailability(const Route& r, string& note) {
    int dep = timeToMinutes(r.time), now = nowMinutes();
    if (dep < 0 || now <= dep - 16) { note = "Departs today at " + r.time; return 0; }
    if (now <= dep) { note = "Leaves in " + to_string(dep - now) + " min"; return 1; }
    note = "Next trip: tomorrow " + r.time;
    return 2;
}

// Date printed on the ticket: today, or tomorrow if today's bus has gone.
string nextTripDate(const Route& r) {
    string note;
    return routeAvailability(r, note) == 2 ? dateText(1) : dateText(0);
}

// Checks the data typed by the administrator (FR10).
bool validateRoute(const Route& r, string& err) {
    if (trimText(r.from).empty() || trimText(r.to).empty()) { err = "Please enter both From and To."; return false; }
    if (timeToMinutes(r.time) < 0) { err = "Time must be HH:MM in 24-hour format, e.g. 08:30."; return false; }
    if (trimText(r.busNo).empty()) { err = "Please enter the bus number."; return false; }
    if (r.seats < 1 || r.seats > ROWS * COLS) { err = "Capacity must be between 1 and 40 seats."; return false; }
    if (r.fare < 1 || r.fare > 1000) { err = "Fare must be between Rs 1 and Rs 1000."; return false; }
    return true;
}

// Adds a new route and creates its seat map. Returns the index or -1 if full.
int addRoute(const Route& r) {
    if (routeCount >= MAX_ROUTES) return -1;
    int maxId = 0;
    for (int i = 0; i < routeCount; i++) if (routes[i].id > maxId) maxId = routes[i].id;
    routes[routeCount] = r;
    routes[routeCount].id = maxId + 1;
    initSeatMapForRoute(routeCount);
    routeCount++;
    saveRoutes();
    saveSeats();
    return routeCount - 1;
}

// Replaces the data of an existing route (the id stays the same).
void updateRoute(int idx, const Route& r) {
    int keepId = routes[idx].id;
    routes[idx] = r;
    routes[idx].id = keepId;
    applyCapacity(idx);
    saveRoutes();
    saveSeats();
}


//  SEAT HELPERS

// RECURSION: counts the free seats of route r starting at cell number idx.
int countFreeSeatsRec(int r, int idx) {
    if (idx >= ROWS * COLS) return 0;
    int here = (seatMap[r][idx / COLS][idx % COLS] == 'O') ? 1 : 0;
    return here + countFreeSeatsRec(r, idx + 1);
}

// Seats number >= capacity do not exist in a smaller bus: 'N'. Others stay free/booked.
void applyCapacity(int r) {
    for (int idx = 0; idx < ROWS * COLS; idx++) {
        char& c = seatMap[r][idx / COLS][idx % COLS];
        if (idx >= routes[r].seats && c == 'O') c = 'N';
        if (idx < routes[r].seats && c == 'N') c = 'O';
    }
}

// Books 'count' random free seats so that the bus looks real (uses rand()).
void randomBook(int r, int count) {
    int tries = 0;
    while (count > 0 && tries < 600) {
        int row = rand() % ROWS, col = rand() % COLS;
        if (seatMap[r][row][col] == 'O') { seatMap[r][row][col] = 'X'; count--; }
        tries++;
    }
}

// Fresh seat map: all free, then 6 to 12 random seats are already booked.
void initSeatMapForRoute(int r) {
    for (int i = 0; i < ROWS; i++)
        for (int j = 0; j < COLS; j++) seatMap[r][i][j] = 'O';
    applyCapacity(r);
    randomBook(r, 6 + rand() % 7);
}

// A bus must never look empty: makes sure at least 4 seats are booked.
static void ensureSomeBooked(int r) {
    int booked = 0;
    for (int i = 0; i < ROWS; i++)
        for (int j = 0; j < COLS; j++) if (seatMap[r][i][j] == 'X') booked++;
    if (booked < 4) randomBook(r, 4 - booked);
}


//  FILES

// Sample routes of Table 1 of the manual (only used when routes.txt is missing).
static void seedDefaultRoutes() {
    const char* names[5] = { "Saddar to Pak Secretariat", "Pak Secretariat to Saddar",
                             "Saddar to Faizabad", "Faizabad to Saddar", "Saddar to Pak Secretariat" };
    const char* times[5] = { "08:00", "09:00", "10:30", "12:00", "17:00" };
    const char* bus[5] = { "MB-101", "MB-102", "MB-103", "MB-104", "MB-105" };
    int fares[5] = { 30, 30, 25, 25, 30 };
    for (int i = 0; i < 5; i++) {
        routes[i].id = i + 1;
        splitRouteName(names[i], routes[i].from, routes[i].to);
        routes[i].time = times[i];
        routes[i].busNo = bus[i];
        routes[i].seats = 40;
        routes[i].fare = fares[i];
    }
    routeCount = 5;
    saveRoutes();
}

// routes.txt line:  1,Saddar to Pak Secretariat,08:00,MB-101,40,30
void loadRoutes() {
    routeCount = 0;
    ifstream f("routes.txt");
    if (!f.is_open()) { seedDefaultRoutes(); return; }
    string line;
    while (getline(f, line) && routeCount < MAX_ROUTES) {
        string p[6];
        if (splitLine(line, ',', p, 6) < 6) continue;
        Route& r = routes[routeCount];            // reference to the array element
        r.id = atoi(p[0].c_str());
        splitRouteName(p[1], r.from, r.to);
        r.time = p[2];
        r.busNo = p[3];
        r.seats = atoi(p[4].c_str());
        r.fare = atoi(p[5].c_str());
        routeCount++;
    }
    if (routeCount == 0) seedDefaultRoutes();
}

void saveRoutes() {
    ofstream f("routes.txt");
    for (int i = 0; i < routeCount; i++)
        f << routes[i].id << ',' << routeName(routes[i]) << ',' << routes[i].time << ','
        << routes[i].busNo << ',' << routes[i].seats << ',' << routes[i].fare << '\n';
}

// seats.txt line:  1,OOXXOOOO...   (40 characters per route: O free, X booked, N no seat)
void loadSeats() {
    bool have[MAX_ROUTES] = { false };
    ifstream f("seats.txt");
    string line;
    while (f.is_open() && getline(f, line)) {
        string p[2];
        if (splitLine(line, ',', p, 2) < 2) continue;
        int idx = findRouteIndex(atoi(p[0].c_str()));
        if (idx < 0 || (int)p[1].size() < ROWS * COLS) continue;
        for (int k = 0; k < ROWS * COLS; k++) {
            char c = p[1][k];
            seatMap[idx][k / COLS][k % COLS] = (c == 'X' || c == 'N') ? c : 'O';
        }
        have[idx] = true;
    }
    for (int i = 0; i < routeCount; i++) {
        if (!have[i]) initSeatMapForRoute(i);     // first run: random booked seats
        else { applyCapacity(i); ensureSomeBooked(i); }
    }
    saveSeats();
}

void saveSeats() {
    ofstream f("seats.txt");
    for (int i = 0; i < routeCount; i++) {
        f << routes[i].id << ',';
        for (int k = 0; k < ROWS * COLS; k++) f << seatMap[i][k / COLS][k % COLS];
        f << '\n';
    }
}


//  INIT

void initRoutesUI() {
    for (int i = 0; i < 4; i++) {
        dashCard[i] = makeButton((int)DASH_X[i], (int)DASH_Y[i], (int)DASH_W, (int)DASH_H, "");
        dashCardBtn[i] = makeButton((int)(DASH_X[i] + 18.f), (int)(DASH_Y[i] + DASH_H - 46.f),
            (int)(DASH_W - 36.f), 34, "");
    }
    dashTop[0] = makeButton(545, 24, 125, 40, "Edit Profile");   // top right of the main screen
    dashTop[1] = makeButton(680, 24, 95, 40, "Logout");
    rtBack = makeButton(25, 498, 120, 40, "Back");
    rtUp = makeButton(160, 498, 70, 40, "Up");
    rtDown = makeButton(240, 498, 70, 40, "Down");
    rulesBack = makeButton(25, 498, 120, 40, "Back");
}


//  DASHBOARD  (main screen after login)

// ---- hover helpers ----
static bool mouseOver(const sf::RenderWindow& win, float x, float y, float w, float h) {
    sf::Vector2i m = sf::Mouse::getPosition(win);
    return pointInRect(m.x, m.y, x, y, w, h);
}

static sf::Color lighten(sf::Color c, int amt) {
    int r = c.r + amt, g = c.g + amt, b = c.b + amt;
    return sf::Color((sf::Uint8)(r > 255 ? 255 : r),
        (sf::Uint8)(g > 255 ? 255 : g),
        (sf::Uint8)(b > 255 ? 255 : b), c.a);
}

static void drawDashboardCard(sf::RenderWindow& win,
    int idx,
    const string& title,
    const string& subtitle,
    const string& badgeText,
    const string& btnText,
    sf::Color bgColor,
    sf::Color titleColor,
    sf::Color subColor) {
    float x = DASH_X[idx];
    float y = DASH_Y[idx];

    // inner button area
    float btnX = x + 18.f;
    float btnY = y + DASH_H - 46.f;
    float btnW = DASH_W - 36.f;
    float btnH = 34.f;

    bool cardHover = mouseOver(win, x, y, DASH_W, DASH_H);
    bool btnHover = mouseOver(win, btnX, btnY, btnW, btnH);

    // the whole card gets lighter and its shadow grows a little on hover
    if (cardHover) bgColor = lighten(bgColor, 18);
    drawRoundRect(win, x + (cardHover ? 4.f : 3.f), y + (cardHover ? 6.f : 4.f),
        DASH_W, DASH_H, 12, sf::Color(0, 0, 0, cardHover ? 90 : 60));
    drawRoundRect(win, x, y, DASH_W, DASH_H, 12, bgColor);

    // title and subtitle
    drawText(win, title, x + 20.f, y + 18.f, 22, titleColor, true);
    drawText(win, subtitle, x + 20.f, y + 52.f, 14, subColor);

    // top-right pill badge, text centred inside it
    float badgeW = 24.f + badgeText.size() * 7.8f;
    if (badgeW < 76.f) badgeW = 76.f;
    float badgeH = 28.f;
    float badgeX = x + DASH_W - badgeW - 16.f;
    float badgeY = y + 18.f;
    drawRoundRect(win, badgeX, badgeY, badgeW, badgeH, 14, C_BG);
    drawTextCentered(win, badgeText, badgeX + badgeW / 2.f, badgeY + 7.f, 12, C_TEXT, true);

    // action button: turns light with dark text when the mouse is on it
    drawRoundRect(win, btnX, btnY, btnW, btnH, 10, btnHover ? C_TEXT : C_BG);
    drawTextCentered(win, btnText, btnX + btnW / 2.f, btnY + 8.f, 15,
        btnHover ? C_BG : C_TEXT, true);
}

void drawDashboardScreen(sf::RenderWindow& win) {
    drawFrame(win, "MS.JR BUS SEAT RESERVATION",
        "Welcome, " + users[currentUser].name + "   |   Main Menu", true);

    // top buttons get lighter on hover
    bool h0 = mouseOver(win, (float)dashTop[0].x, (float)dashTop[0].y, (float)dashTop[0].w, (float)dashTop[0].h);
    bool h1 = mouseOver(win, (float)dashTop[1].x, (float)dashTop[1].y, (float)dashTop[1].w, (float)dashTop[1].h);
    drawButton(win, dashTop[0], h0 ? lighten(C_BLUE, 25) : C_BLUE, C_TEXT);
    drawButton(win, dashTop[1], h1 ? lighten(C_DANGER_BG, 25) : C_DANGER_BG, C_DANGER_TEXT);

    int active = countActiveTickets(users[currentUser].id);

    drawDashboardCard(win, 0,
        "Routes & Buses",
        "View timings, fares and free seats\nthen open a bus seat map",
        "Timings & Map", "View Routes",
        C_BLUE, C_TEXT, C_TEXT);

    drawDashboardCard(win, 1,
        "My Tickets",
        "You have " + to_string(active) + " active ticket(s)\nView, search and print tickets",
        "Active", "View My Tickets",
        C_CYAN, C_BG, C_BG);

    drawDashboardCard(win, 2,
        "Cancel Booking",
        "Cancel by ticket number\n80% of the fare is refunded",
        "80% Refund", "Cancel & Refund",
        C_DANGER_BG, C_DANGER_TEXT, C_DANGER_TEXT);

    drawDashboardCard(win, 3,
        "Fares & Rules",
        "Student discount, seat limits\nand women & children rows",
        "Guidelines", "View Fares & Rules",
        C_HEADER, C_TEXT, C_MUTED);
}

void eventDashboardScreen(const sf::Event& e) {
    if (!leftClick(e)) return;
    int mx = e.mouseButton.x, my = e.mouseButton.y;
    if (isClicked(dashTop[0], mx, my)) openProfile();
    else if (isClicked(dashTop[1], mx, my)) doLogout();
    else if (isClicked(dashCardBtn[0], mx, my) || pointInRect(mx, my, DASH_X[0], DASH_Y[0], DASH_W, DASH_H)) {
        routeScroll = 0; goTo(SCR_ROUTES);
    }
    else if (isClicked(dashCardBtn[1], mx, my) || pointInRect(mx, my, DASH_X[1], DASH_Y[1], DASH_W, DASH_H)) {
        openMyTickets(false);
    }
    else if (isClicked(dashCardBtn[2], mx, my) || pointInRect(mx, my, DASH_X[2], DASH_Y[2], DASH_W, DASH_H)) {
        openMyTickets(true);
    }
    else if (isClicked(dashCardBtn[3], mx, my) || pointInRect(mx, my, DASH_X[3], DASH_Y[3], DASH_W, DASH_H)) {
        goTo(SCR_RULES);
    }
}


//  ROUTES TABLE SCREEN

// The Select button of visible row vr (used by drawing AND clicking).
static Button routeRowButton(int vr) {
    return makeButton(694, 152 + vr * 46 + 8, 76, 30, "Select");
}

void drawRoutesScreen(sf::RenderWindow& win) {
    tm t = localTimeNow(0);
    char buf[80];
    snprintf(buf, sizeof buf, "Current time %02d:%02d  -  choose a route to open its seat map", t.tm_hour, t.tm_min);
    drawFrame(win, "ROUTES TABLE", buf);
    drawCard(win, 15, 102, 770, 383);
    drawRoundRect(win, 25, 112, 750, 34, 8, C_HEADER);
    const char* head[8] = { "ID", "Route", "Time", "Bus", "Fare", "Free", "Status", "Action" };
    float hx[8] = { 34, 70, 262, 322, 402, 462, 530, 702 };
    for (int i = 0; i < 8; i++) drawText(win, head[i], hx[i], 119, 15, C_TEXT, true);

    for (int vr = 0; vr < ROUTE_ROWS; vr++) {
        int i = routeScroll + vr;
        if (i >= routeCount) break;
        const Route& r = routes[i];
        float y = 152.f + vr * 46;
        drawRoundRect(win, 25, y, 750, 44, 6, vr % 2 ? C_ROW_ALT : C_CARD);
        drawText(win, "R" + to_string(r.id), 34, y + 12, 15);
        drawText(win, clipText(routeName(r), 26), 70, y + 12, 15);
        drawText(win, r.time, 262, y + 12, 15);
        drawText(win, r.busNo, 322, y + 12, 15);
        drawText(win, "Rs." + to_string(r.fare), 402, y + 12, 15);
        int fr = countFreeSeatsRec(i);                       // recursive count
        sf::Color fc = fr == 0 ? C_DANGER_TEXT : (fr <= 10 ? C_WARN : C_OK);
        drawText(win, fr == 0 ? "FULL" : to_string(fr) + "/" + to_string(r.seats), 462, y + 12, 15, fc, true);
        string note;                                         // availability by time
        int av = routeAvailability(r, note);
        const char* st[3] = { "Available", "Boarding soon", "Departed" };
        sf::Color sc[3] = { C_OK, C_CYAN, C_WARN };
        drawText(win, st[av], 530, y + 4, 14, sc[av], true);
        drawText(win, note, 530, y + 24, 12, C_MUTED);
        drawButton(win, routeRowButton(vr), C_BLUE, C_TEXT);
    }
    drawButton(win, rtBack, C_BORDER, C_TEXT);
    drawButton(win, rtUp, C_BLUE, C_TEXT);
    drawButton(win, rtDown, C_BLUE, C_TEXT);
    drawText(win, "Departed buses stay open: you book the next trip (tomorrow).", 330, 509, 14, C_MUTED);
}

void eventRoutesScreen(const sf::Event& e) {
    if (e.type == sf::Event::MouseWheelScrolled) {           // mouse wheel scrolls the table
        routeScroll = clampScroll(routeScroll + (e.mouseWheelScroll.delta > 0 ? -1 : 1), routeCount, ROUTE_ROWS);
        return;
    }
    if (!leftClick(e)) return;
    int mx = e.mouseButton.x, my = e.mouseButton.y;
    if (isClicked(rtBack, mx, my)) goTo(SCR_DASHBOARD);
    else if (isClicked(rtUp, mx, my)) routeScroll = clampScroll(routeScroll - 1, routeCount, ROUTE_ROWS);
    else if (isClicked(rtDown, mx, my)) routeScroll = clampScroll(routeScroll + 1, routeCount, ROUTE_ROWS);
    else for (int vr = 0; vr < ROUTE_ROWS; vr++) {
        int i = routeScroll + vr;
        if (i < routeCount && isClicked(routeRowButton(vr), mx, my)) { openSeatMap(i); break; }
    }
}


//  FARES & RULES SCREEN

void drawRulesScreen(sf::RenderWindow& win) {
    drawFrame(win, "FARES & RULES", "Please read before booking");
    drawCard(win, 30, 105, 740, 380);
    const char* lines[8] = {
        "Fare = route fare x number of seats, minus any discount.",
        "Students get 20% discount (switch it on in the booking panel).",
        "One booking can contain 1 to 4 seats.",
        "Rows 1 and 2 are reserved for Women & Children (pink outline).",
        "A booked (red) seat can never be booked again.",
        "Cancellation: 80% of the fare is returned, 20% is kept by the service.",
        "If today's bus has already left, booking stays open for the next trip.",
        "Booking closes automatically when a bus has no free seat."
    };
    for (int i = 0; i < 8; i++) {
        drawRoundRect(win, 55, 135 + i * 42, 14, 14, 4, i % 2 ? C_CYAN : C_BLUE);
        drawText(win, lines[i], 85, 130 + i * 42, 18);
    }
    drawButton(win, rulesBack, C_BORDER, C_TEXT);
}

void eventRulesScreen(const sf::Event& e) {
    if (leftClick(e) && isClicked(rulesBack, e.mouseButton.x, e.mouseButton.y)) goTo(SCR_DASHBOARD);
}