/*Group members :
  Javeria Adil      - 2602604
  Mobeen Ahmed Khan - 2602626
  Rameen Sagheer    - 2602640
  Saim Khan         - 2602641 */

#include "tickets.h"
#include "auth.h"        // userNameById(), doLogout()
#include "routes.h"      // route helpers, saveSeats...
#include "booking.h"     // findBookingByTicket(), parseSeatLabel(), saveBookings()

  //passenger screens
const int TK_ROWS = 6;                              // visible rows in My Tickets
static TextBox tkBox[1];  static int tkFocus = 0;   // ticket number box
static Button tkSearch, tkCancel, tkBack, tkUp, tkDown;
static int tkScroll = 0;
static int viewIdx = -1;                            // booking shown on the ticket screen
static Button tvBack, tvPrint, tvCancel;

//administrator screens
const int AD_ROWS = 7;                              // visible rows in Manage Routes
static Button adCard[4];
static Button arBack, arAdd, arUp, arDown;  static int arScroll = 0;
static TextBox edBox[6];  static int edFocus = 0;   static int editIdx = -1;   // -1 = new route
static Button edSave, edCancel;
const int AB_ROWS = 6;                              // visible rows in All Bookings
static TextBox abBox[1];  static int abFocus = 0;
static Button abBack, abUp, abDown;  static int abScroll = 0;
static Button rpBack;

void initTicketsUI() {
    tkBox[0] = makeBox("Ticket number", 30, 150, 200, false, true, 6);
    tkSearch = makeButton(245, 150, 100, 38, "Search");
    tkCancel = makeButton(355, 150, 150, 38, "Cancel Ticket");
    tkBack = makeButton(660, 150, 110, 38, "Back");
    tkUp = makeButton(30, 500, 70, 36, "Up");
    tkDown = makeButton(110, 500, 70, 36, "Down");

    tvBack = makeButton(60, 492, 150, 40, "Back");
    tvPrint = makeButton(225, 492, 220, 40, "Print Ticket (.txt)");
    tvCancel = makeButton(560, 492, 180, 40, "Cancel Ticket");

    adCard[0] = makeButton(40, 125, 340, 150, "");
    adCard[1] = makeButton(420, 125, 340, 150, "");
    adCard[2] = makeButton(40, 305, 340, 150, "");
    adCard[3] = makeButton(420, 305, 340, 150, "");

    arBack = makeButton(25, 498, 110, 40, "Back");
    arAdd = makeButton(150, 498, 190, 40, "Add New Route");
    arUp = makeButton(355, 498, 70, 40, "Up");
    arDown = makeButton(435, 498, 70, 40, "Down");

    edBox[0] = makeBox("From (e.g. Saddar)", 60, 150, 320, false, false, 20);
    edBox[1] = makeBox("To (e.g. Faizabad)", 420, 150, 320, false, false, 20);
    edBox[2] = makeBox("Departure time (HH:MM)", 60, 230, 320, false, false, 5);
    edBox[3] = makeBox("Bus number (e.g. MB-106)", 420, 230, 320, false, false, 10);
    edBox[4] = makeBox("Bus capacity (1 - 40 seats)", 60, 310, 320, false, true, 2);
    edBox[5] = makeBox("Fare per seat (Rs)", 420, 310, 320, false, true, 4);
    edSave = makeButton(60, 390, 200, 46, "SAVE ROUTE");
    edCancel = makeButton(280, 390, 200, 46, "Cancel");

    abBox[0] = makeBox("Search by ticket number or passenger name", 30, 150, 330, false, false, 20);
    abBack = makeButton(25, 498, 110, 40, "Back");
    abUp = makeButton(150, 498, 70, 40, "Up");
    abDown = makeButton(230, 498, 70, 40, "Down");

    rpBack = makeButton(15, 510, 120, 40, "Back");
}


//  Passanger cancellation

// FR8 + BR6: frees the seats, marks the ticket Cancelled and 80% is refunded.
// Returns true on success. msg (by reference) always holds a message for the window.
bool cancelBooking(int ticketNo, string& msg) {
    int idx = findBookingByTicket(ticketNo);                 // recursive search
    if (idx < 0) { msg = "Ticket " + to_string(ticketNo) + " was not found."; return false; }
    Booking& b = bookings[idx];
    if (currentUser < 0 || b.passengerId != users[currentUser].id) {
        msg = "Ticket " + to_string(ticketNo) + " does not belong to your account.";
        return false;
    }
    if (b.status != "Active") { msg = "Ticket " + to_string(ticketNo) + " is already cancelled."; return false; }
    int ri = findRouteIndex(b.routeId);
    string labels[MAX_SEL];
    int n = splitLine(b.seats, ';', labels, MAX_SEL);
    for (int k = 0; k < n; k++) {
        int row, col;
        if (ri >= 0 && parseSeatLabel(labels[k], row, col)) seatMap[ri][row][col] = 'O';   // seat is free again
    }
    if (ri >= 0) applyCapacity(ri);
    b.status = "Cancelled";
    saveBookings();
    saveSeats();
    msg = "Ticket " + to_string(ticketNo) + " cancelled. Refund: Rs. " + fmtMoney(b.total * REFUND_RATE) + " (80%).";
    return true;
}

// passenger ticket screen.
// 
// How many bookings belong to the logged-in passenger.
static int countMine() {
    int n = 0;
    for (int i = 0; i < bookingCount; i++)
        if (bookings[i].passengerId == users[currentUser].id) n++;
    return n;
}

// Index (in bookings[]) of the booking of given passenger, newest first.
static int mineIndex(int k) {
    for (int i = bookingCount - 1; i >= 0; i--)
        if (bookings[i].passengerId == users[currentUser].id) {
            if (k == 0) return i;
            k--;
        }
    return -1;
}

void openMyTickets(bool focusCancelBox) {
    tkScroll = 0;
    tkBox[0].text = "";
    tkFocus = 0;
    goTo(SCR_MYTICKETS);
    setStatus(focusCancelBox ? "Type the ticket number and press Cancel Ticket."
        : "Your tickets are listed newest first.", true);
}

static Button tkViewButton(int vr) { return makeButton(676, 235.f + vr * 42 + 6, 92, 30, "View"); }

void drawMyTicketsScreen(sf::RenderWindow& win) {
    drawFrame(win, "MY TICKETS", "View, search or cancel your bookings");
    drawTextBox(win, tkBox[0], tkFocus == 0);
    drawButton(win, tkSearch, C_BLUE, C_TEXT);
    drawButton(win, tkCancel, C_DANGER_BG, C_DANGER_TEXT);
    drawButton(win, tkBack, C_BORDER, C_TEXT);

    drawCard(win, 15, 195, 770, 297);
    drawRoundRect(win, 25, 200, 750, 30, 8, C_HEADER);
    const char* head[7] = { "Ticket", "Route", "Seats", "Date", "Fare", "Status", "" };
    float hx[7] = { 34, 92, 300, 396, 486, 566, 700 };
    for (int i = 0; i < 6; i++) drawText(win, head[i], hx[i], 205, 15, C_TEXT, true);

    int n = countMine();
    if (n == 0) drawTextCentered(win, "No bookings yet. Open 'Routes & Buses' to book a seat.", 400, 340, 18, C_MUTED, true);
    for (int vr = 0; vr < TK_ROWS; vr++) {
        int k = tkScroll + vr;
        if (k >= n) break;
        const Booking& b = bookings[mineIndex(k)];
        float y = 235.f + vr * 42;
        drawRoundRect(win, 25, y, 750, 40, 6, vr % 2 ? C_ROW_ALT : C_CARD);
        int ri = findRouteIndex(b.routeId);
        drawText(win, "#" + to_string(b.ticketNo), 34, y + 10, 15, C_TEXT, true);
        drawText(win, ri >= 0 ? clipText(routeName(routes[ri]), 24) : "(route removed)", 92, y + 10, 14);
        drawText(win, b.seats, 300, y + 10, 14);
        drawText(win, b.date, 396, y + 10, 14);
        drawText(win, "Rs. " + fmtMoney(b.total), 486, y + 10, 14);
        drawText(win, b.status, 566, y + 10, 14, b.status == "Active" ? C_OK : C_DANGER_TEXT, true);
        drawButton(win, tkViewButton(vr), C_BORDER, C_TEXT);
    }
    drawButton(win, tkUp, C_BLUE, C_TEXT);
    drawButton(win, tkDown, C_BLUE, C_TEXT);
    drawText(win, to_string(n) + " ticket(s) in total", 200, 509, 14, C_MUTED);
}

// Search will find a ticket number that belongs to the passenger and show it.
static void doSearch() {
    if (tkBox[0].text.empty()) { setStatus("Please type a ticket number first.", false); return; }
    int no = atoi(tkBox[0].text.c_str());
    int idx = findBookingByTicket(no);
    if (idx < 0 || bookings[idx].passengerId != users[currentUser].id) {
        setStatus("No ticket with number " + to_string(no) + " was found in your account.", false);
        return;
    }
    openTicket(idx);
}

static void doCancel() {
    if (tkBox[0].text.empty()) { setStatus("Please type the ticket number you want to cancel.", false); return; }
    string msg;
    bool ok = cancelBooking(atoi(tkBox[0].text.c_str()), msg);
    setStatus(msg, ok);
    if (ok) tkBox[0].text = "";
}

void eventMyTicketsScreen(const sf::Event& e) {
    formEvent(tkBox, 1, tkFocus, e);
    if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Enter) { doSearch(); return; }
    if (e.type == sf::Event::MouseWheelScrolled) {
        tkScroll = clampScroll(tkScroll + (e.mouseWheelScroll.delta > 0 ? -1 : 1), countMine(), TK_ROWS);
        return;
    }
    if (!leftClick(e)) return;
    int mx = e.mouseButton.x, my = e.mouseButton.y;
    if (isClicked(tkSearch, mx, my)) doSearch();
    else if (isClicked(tkCancel, mx, my)) doCancel();
    else if (isClicked(tkBack, mx, my)) goTo(SCR_DASHBOARD);
    else if (isClicked(tkUp, mx, my)) tkScroll = clampScroll(tkScroll - 1, countMine(), TK_ROWS);
    else if (isClicked(tkDown, mx, my)) tkScroll = clampScroll(tkScroll + 1, countMine(), TK_ROWS);
    else for (int vr = 0; vr < TK_ROWS; vr++)
        if (tkScroll + vr < countMine() && isClicked(tkViewButton(vr), mx, my)) { openTicket(mineIndex(tkScroll + vr)); break; }
}


//  passenger ticket screeb (FR11)

void openTicket(int bookingIdx) {
    viewIdx = bookingIdx;
    goTo(SCR_TICKET);
}

// "Print" saves the ticket as a text file next to the program.
void printTicket(int bookingIdx) {
    const Booking& b = bookings[bookingIdx];
    int ri = findRouteIndex(b.routeId);
    ofstream f("ticket_" + to_string(b.ticketNo) + ".txt");
    f << "===== MS.JR BUS SEAT RESERVATION =====\n";
    f << "Ticket No : " << b.ticketNo << "\n";
    f << "Passenger : " << userNameById(b.passengerId) << "\n";
    if (ri >= 0)
        f << "Route     : " << routeName(routes[ri]) << "\nBus       : " << routes[ri].busNo
        << "\nDeparture : " << routes[ri].time << "\n";
    f << "Date      : " << b.date << "\n";
    f << "Seats     : " << b.seats << "\n";
    f << "Fare paid : Rs. " << fmtMoney(b.total) << (b.student ? "  (student discount)" : "") << "\n";
    f << "Status    : " << b.status << "\n";
}

// One label + value pair of the ticket.
static void ticketField(sf::RenderWindow& win, const string& label, const string& value, float x, float y) {
    drawText(win, label, x, y, 13, C_MUTED, true);
    drawText(win, value, x, y + 18, 17, C_TEXT, true);
}

void drawTicketScreen(sf::RenderWindow& win) {
    drawFrame(win, "YOUR TICKET", "Show this ticket when you board the bus");
    const Booking& b = bookings[viewIdx];
    int ri = findRouteIndex(b.routeId);
    bool active = (b.status == "Active");

    drawCard(win, 60, 100, 680, 380);
    drawRoundRect(win, 60, 100, 680, 64, 14, C_HEADER);                       // header band
    sf::RectangleShape sq(sf::Vector2f(680.f, 30.f));
    sq.setPosition(60, 134);
    sq.setFillColor(C_HEADER);
    win.draw(sq);
    drawText(win, "MS.JR BUS TICKET", 86, 116, 26, C_TEXT, true);
    drawText(win, "No. " + to_string(b.ticketNo), 590, 122, 22, C_CYAN, true);

    ticketField(win, "PASSENGER", userNameById(b.passengerId), 90, 185);
    ticketField(win, "TICKET NO.", to_string(b.ticketNo), 350, 185);
    ticketField(win, "ROUTE", ri >= 0 ? routeName(routes[ri]) : "(route removed)", 90, 245);
    ticketField(win, "BUS NO.", ri >= 0 ? routes[ri].busNo : "-", 350, 245);
    ticketField(win, "DEPARTURE", ri >= 0 ? routes[ri].time : "-", 90, 305);
    ticketField(win, "TRAVEL DATE", b.date, 350, 305);
    ticketField(win, "SEAT(S)", b.seats, 90, 365);
    ticketField(win, "FARE PAID", "Rs. " + fmtMoney(b.total), 350, 365);

    for (int y = 180; y < 430; y += 14) {                                   // dashed divider
        sf::RectangleShape d(sf::Vector2f(3.f, 8.f));
        d.setPosition(555, (float)y);
        d.setFillColor(C_CYAN);
        win.draw(d);
    }
    float bx = 575;                                                         // bar code from ticket no.
    for (int i = 0; i < 40 && bx < 722; i++) {
        int w = 1 + ((b.ticketNo / (i + 1) + i * 7) % 4);
        sf::RectangleShape bar(sf::Vector2f((float)w, 70.f));
        bar.setPosition(bx, 190);
        bar.setFillColor(C_TEXT);
        win.draw(bar);
        bx += w + 3;
    }
    drawTextCentered(win, "# " + to_string(b.ticketNo), 650, 266, 15, C_TEXT, true);
    drawRoundRect(win, 585, 300, 130, 44, 10, active ? C_OK : C_DANGER_BG);
    drawTextCentered(win, active ? "ACTIVE" : "CANCELLED", 650, 311, 19, active ? C_BG : C_DANGER_TEXT, true);
    drawTextCentered(win, b.student ? "Student fare (20% off)" : "Regular fare", 650, 356, 14, C_MUTED, true);
    if (!active) drawTextCentered(win, "Refunded Rs. " + fmtMoney(b.total * REFUND_RATE), 650, 380, 14, C_WARN, true);
    drawText(win, "Valid only for the travel date shown. Rows 1-2 are for Women & Children.", 90, 440, 13, C_MUTED);

    drawButton(win, tvBack, C_BORDER, C_TEXT);
    drawButton(win, tvPrint, C_BLUE, C_TEXT);
    tvCancel.enabled = active;
    drawButton(win, tvCancel, C_DANGER_BG, C_DANGER_TEXT);
}

void eventTicketScreen(const sf::Event& e) {
    if (!leftClick(e)) return;
    int mx = e.mouseButton.x, my = e.mouseButton.y;
    if (isClicked(tvBack, mx, my)) openMyTickets(false);
    else if (isClicked(tvPrint, mx, my)) {
        printTicket(viewIdx);
        setStatus("Ticket saved as ticket_" + to_string(bookings[viewIdx].ticketNo) + ".txt - ready to print.", true);
    }
    else if (isClicked(tvCancel, mx, my)) {
        string msg;
        bool ok = cancelBooking(bookings[viewIdx].ticketNo, msg);
        setStatus(msg, ok);
    }
}


//  administrator panel

void drawAdminScreen(sf::RenderWindow& win) {
    drawFrame(win, "ADMINISTRATOR PANEL", "Manage routes, bookings and revenue");
    drawMenuCard(win, adCard[0], "Manage Routes", "Add or edit routes, times,\nbus capacity and fares", C_BLUE, C_TEXT, "R");
    drawMenuCard(win, adCard[1], "All Bookings", "View and search every booking\nmade by passengers", C_CYAN, C_BG, "B");
    drawMenuCard(win, adCard[2], "Revenue Report", "Bookings per route and\ntotal revenue", C_WARN, C_BG, "Rs");
    drawMenuCard(win, adCard[3], "Logout", "Return to the first screen", C_DANGER_BG, C_DANGER_TEXT, "<");
}

void eventAdminScreen(const sf::Event& e) {
    if (!leftClick(e)) return;
    int mx = e.mouseButton.x, my = e.mouseButton.y;
    if (isClicked(adCard[0], mx, my)) { arScroll = 0; goTo(SCR_ADMIN_ROUTES); }
    else if (isClicked(adCard[1], mx, my)) { abBox[0].text = ""; abScroll = 0; goTo(SCR_ADMIN_BOOKINGS); }
    else if (isClicked(adCard[2], mx, my)) goTo(SCR_ADMIN_REPORT);
    else if (isClicked(adCard[3], mx, my)) doLogout();
}


//  Manage routes (list + Edit buttons + Add)

static Button editRowButton(int vr) { return makeButton(694, 152.f + vr * 46 + 8, 76, 30, "Edit"); }

void drawAdminRoutesScreen(sf::RenderWindow& win) {
    drawFrame(win, "MANAGE ROUTES", "Click Edit to change a route, or add a new one");
    drawCard(win, 15, 102, 770, 383);
    drawRoundRect(win, 25, 112, 750, 34, 8, C_HEADER);
    const char* head[8] = { "ID", "Route", "Time", "Bus", "Seats", "Fare", "Free", "Action" };
    float hx[8] = { 34, 70, 266, 326, 406, 466, 536, 702 };
    for (int i = 0; i < 8; i++) drawText(win, head[i], hx[i], 119, 15, C_TEXT, true);
    for (int vr = 0; vr < AD_ROWS; vr++) {
        int i = arScroll + vr;
        if (i >= routeCount) break;
        const Route& r = routes[i];
        float y = 152.f + vr * 46;
        drawRoundRect(win, 25, y, 750, 44, 6, vr % 2 ? C_ROW_ALT : C_CARD);
        drawText(win, "R" + to_string(r.id), 34, y + 12, 15);
        drawText(win, clipText(routeName(r), 26), 70, y + 12, 15);
        drawText(win, r.time, 266, y + 12, 15);
        drawText(win, r.busNo, 326, y + 12, 15);
        drawText(win, to_string(r.seats), 406, y + 12, 15);
        drawText(win, "Rs. " + to_string(r.fare), 466, y + 12, 15);
        drawText(win, to_string(countFreeSeatsRec(i)), 536, y + 12, 15);
        drawButton(win, editRowButton(vr), C_BORDER, C_TEXT);
    }
    drawButton(win, arBack, C_BORDER, C_TEXT);
    drawButton(win, arAdd, C_BLUE, C_TEXT);
    drawButton(win, arUp, C_BLUE, C_TEXT);
    drawButton(win, arDown, C_BLUE, C_TEXT);
}

// Opens the form: idx = -1 for a new route, otherwise the route is edited.
static void openEditForm(int idx) {
    editIdx = idx;
    edFocus = 0;
    clearBoxes(edBox, 6);
    if (idx >= 0) {
        const Route& r = routes[idx];
        edBox[0].text = r.from;  edBox[1].text = r.to;  edBox[2].text = r.time;
        edBox[3].text = r.busNo; edBox[4].text = to_string(r.seats); edBox[5].text = to_string(r.fare);
    }
    goTo(SCR_ADMIN_EDIT);
}

void eventAdminRoutesScreen(const sf::Event& e) {
    if (e.type == sf::Event::MouseWheelScrolled) {
        arScroll = clampScroll(arScroll + (e.mouseWheelScroll.delta > 0 ? -1 : 1), routeCount, AD_ROWS);
        return;
    }
    if (!leftClick(e)) return;
    int mx = e.mouseButton.x, my = e.mouseButton.y;
    if (isClicked(arBack, mx, my)) goTo(SCR_ADMIN);
    else if (isClicked(arAdd, mx, my)) {
        if (routeCount >= MAX_ROUTES) setStatus("Route list is full (maximum 15 routes).", false);
        else openEditForm(-1);
    }
    else if (isClicked(arUp, mx, my)) arScroll = clampScroll(arScroll - 1, routeCount, AD_ROWS);
    else if (isClicked(arDown, mx, my)) arScroll = clampScroll(arScroll + 1, routeCount, AD_ROWS);
    else for (int vr = 0; vr < AD_ROWS; vr++)
        if (arScroll + vr < routeCount && isClicked(editRowButton(vr), mx, my)) { openEditForm(arScroll + vr); break; }
}


//  Add / edit route form

void drawAdminEditScreen(sf::RenderWindow& win) {
    drawFrame(win, editIdx < 0 ? "ADD NEW ROUTE" : "EDIT ROUTE R" + to_string(routes[editIdx].id),
        "Time, capacity and fare are checked before saving");
    drawCard(win, 30, 105, 740, 400);
    for (int i = 0; i < 6; i++) drawTextBox(win, edBox[i], edFocus == i);
    drawButton(win, edSave, C_BLUE, C_TEXT);
    drawButton(win, edCancel, C_BORDER, C_TEXT);
    drawText(win, "Time: 24-hour HH:MM   |   Capacity: 1-40 seats   |   Fare: Rs 1-1000", 60, 455, 14, C_MUTED);
}

// Validates the form (validateRoute) and saves the new or changed route.
static void saveRouteForm() {
    Route r;
    r.id = editIdx >= 0 ? routes[editIdx].id : 0;
    r.from = trimText(edBox[0].text);
    r.to = trimText(edBox[1].text);
    r.time = edBox[2].text;
    r.busNo = trimText(edBox[3].text);
    r.seats = atoi(edBox[4].text.c_str());
    r.fare = atoi(edBox[5].text.c_str());
    string err;
    if (!validateRoute(r, err)) { setStatus(err, false); return; }
    if (editIdx >= 0) {
        updateRoute(editIdx, r);
        setStatus("Route R" + to_string(r.id) + " updated.", true);
    }
    else {
        int n = addRoute(r);
        if (n < 0) { setStatus("Route list is full.", false); return; }
        setStatus("New route R" + to_string(routes[n].id) + " added with a fresh seat map.", true);
    }
    goTo(SCR_ADMIN_ROUTES);
}

void eventAdminEditScreen(const sf::Event& e) {
    formEvent(edBox, 6, edFocus, e);
    if (!leftClick(e)) return;
    int mx = e.mouseButton.x, my = e.mouseButton.y;
    if (isClicked(edSave, mx, my)) saveRouteForm();
    else if (isClicked(edCancel, mx, my)) goTo(SCR_ADMIN_ROUTES);
}


//  All bookings with search by ticket number or passenger name - FR14
// Does this booking match the search text?
static bool matchBooking(const Booking& b, const string& f) {
    if (f.empty()) return true;
    if (isAllDigits(f)) return to_string(b.ticketNo).find(f) != string::npos;
    return toLowerStr(userNameById(b.passengerId)).find(toLowerStr(f)) != string::npos;
}

static int countMatches() {
    int n = 0;
    for (int i = 0; i < bookingCount; i++) if (matchBooking(bookings[i], abBox[0].text)) n++;
    return n;
}

void drawAdminBookingsScreen(sf::RenderWindow& win) {
    drawFrame(win, "ALL BOOKINGS", "Every booking made by passengers");
    drawTextBox(win, abBox[0], abFocus == 0);
    drawCard(win, 15, 192, 770, 300);
    drawRoundRect(win, 25, 198, 750, 30, 8, C_HEADER);
    const char* head[7] = { "Ticket", "Passenger", "Route", "Seats", "Fare", "Status", "Date" };
    float hx[7] = { 34, 100, 250, 420, 540, 620, 690 };
    for (int i = 0; i < 7; i++) drawText(win, head[i], hx[i], 203, 15, C_TEXT, true);

    int shown = 0, seen = 0;
    for (int i = 0; i < bookingCount && shown < AB_ROWS; i++) {
        const Booking& b = bookings[i];
        if (!matchBooking(b, abBox[0].text)) continue;
        if (seen++ < abScroll) continue;                     // skip scrolled rows
        float y = 234.f + shown * 42;
        drawRoundRect(win, 25, y, 750, 40, 6, shown % 2 ? C_ROW_ALT : C_CARD);
        int ri = findRouteIndex(b.routeId);
        drawText(win, "#" + to_string(b.ticketNo), 34, y + 10, 14, C_TEXT, true);
        drawText(win, clipText(userNameById(b.passengerId), 16), 100, y + 10, 14);
        drawText(win, ri >= 0 ? clipText(routeName(routes[ri]), 22) : "-", 250, y + 10, 13);
        drawText(win, b.seats, 420, y + 10, 13);
        drawText(win, "Rs. " + fmtMoney(b.total), 540, y + 10, 13);
        drawText(win, b.status, 620, y + 10, 13, b.status == "Active" ? C_OK : C_DANGER_TEXT, true);
        drawText(win, b.date.size() >= 10 ? b.date.substr(5) : b.date, 690, y + 10, 13);
        shown++;
    }
    if (shown == 0) drawTextCentered(win, "No bookings found.", 400, 340, 18, C_MUTED, true);
    drawButton(win, abBack, C_BORDER, C_TEXT);
    drawButton(win, abUp, C_BLUE, C_TEXT);
    drawButton(win, abDown, C_BLUE, C_TEXT);
    drawText(win, to_string(countMatches()) + " booking(s) found", 320, 509, 14, C_MUTED);
}

void eventAdminBookingsScreen(const sf::Event& e) {
    int before = (int)abBox[0].text.size();
    formEvent(abBox, 1, abFocus, e);
    if ((int)abBox[0].text.size() != before) abScroll = 0;   // new search = start at the top
    if (e.type == sf::Event::MouseWheelScrolled) {
        abScroll = clampScroll(abScroll + (e.mouseWheelScroll.delta > 0 ? -1 : 1), countMatches(), AB_ROWS);
        return;
    }
    if (!leftClick(e)) return;
    int mx = e.mouseButton.x, my = e.mouseButton.y;
    if (isClicked(abBack, mx, my)) goTo(SCR_ADMIN);
    else if (isClicked(abUp, mx, my)) abScroll = clampScroll(abScroll - 1, countMatches(), AB_ROWS);
    else if (isClicked(abDown, mx, my)) abScroll = clampScroll(abScroll + 1, countMatches(), AB_ROWS);
}


//  Revenue report (FR13)

// Active tickets of one route: count, seats sold, income. Cancelled tickets
// leave the 20% that the service keeps (BR6). All results are passed by reference.
static void routeStats(int routeId, int& cnt, int& seats, double& income) {
    cnt = 0; seats = 0; income = 0;
    for (int i = 0; i < bookingCount; i++) {
        const Booking& b = bookings[i];
        if (b.routeId != routeId) continue;
        if (b.status == "Active") { cnt++; seats += b.numSeats; income += b.total; }
        else income += b.total * (1.0 - REFUND_RATE);
    }
}

void drawAdminReportScreen(sf::RenderWindow& win) {
    drawFrame(win, "REVENUE REPORT", "Bookings per route and total revenue");
    drawCard(win, 15, 100, 770, 300);
    drawRoundRect(win, 25, 108, 750, 30, 8, C_HEADER);
    const char* head[5] = { "ID", "Route", "Bookings", "Seats", "Revenue (Rs)" };
    float hx[5] = { 34, 74, 300, 390, 470 };
    for (int i = 0; i < 5; i++) drawText(win, head[i], hx[i], 113, 15, C_TEXT, true);

    int shownRoutes = routeCount < 10 ? routeCount : 10;
    double maxIncome = 1;                                    // for the bar lengths
    for (int i = 0; i < shownRoutes; i++) {
        int c, s; double inc;
        routeStats(routes[i].id, c, s, inc);
        if (inc > maxIncome) maxIncome = inc;
    }
    for (int i = 0; i < shownRoutes; i++) {
        int c, s; double inc;
        routeStats(routes[i].id, c, s, inc);
        float y = 144.f + i * 25;
        drawText(win, "R" + to_string(routes[i].id), 34, y, 14);
        drawText(win, clipText(routeName(routes[i]), 27), 74, y, 14);
        drawText(win, to_string(c), 300, y, 14);
        drawText(win, to_string(s), 390, y, 14);
        drawText(win, fmtMoney(inc), 470, y, 14, C_TEXT, true);
        drawRoundRect(win, 560, y + 2, (float)(20 + 190 * inc / maxIncome), 16, 5, i % 2 ? C_CYAN : C_BLUE);  // bar
    }
    // totals over ALL bookings
    int active = 0, cancelled = 0, seats = 0;
    double gross = 0, fees = 0;
    for (int i = 0; i < bookingCount; i++) {
        if (bookings[i].status == "Active") { active++; seats += bookings[i].numSeats; gross += bookings[i].total; }
        else { cancelled++; fees += bookings[i].total * (1.0 - REFUND_RATE); }
    }
    drawCard(win, 15, 410, 770, 90);
    drawText(win, "Active bookings: " + to_string(active), 35, 424, 16, C_TEXT, true);
    drawText(win, "Seats sold: " + to_string(seats), 285, 424, 16, C_TEXT, true);
    drawText(win, "Ticket income: Rs. " + fmtMoney(gross), 495, 424, 16, C_TEXT, true);
    drawText(win, "Cancelled bookings: " + to_string(cancelled), 35, 458, 16, C_TEXT, true);
    drawText(win, "Cancellation fees (20%): Rs. " + fmtMoney(fees), 285, 458, 16, C_TEXT, true);
    drawText(win, "TOTAL: Rs. " + fmtMoney(gross + fees), 580, 454, 22, C_WARN, true);
    drawButton(win, rpBack, C_BORDER, C_TEXT);
}

void eventAdminReportScreen(const sf::Event& e) {
    if (leftClick(e) && isClicked(rpBack, e.mouseButton.x, e.mouseButton.y)) goTo(SCR_ADMIN);
}