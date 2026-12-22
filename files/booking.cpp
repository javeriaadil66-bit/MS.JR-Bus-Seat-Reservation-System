// Javeria Adil 2602604
// Rameen Sagheer 2602640
// Mobeen Ahmed 2602626
// Saim Khan 2602641

#include "booking.h"
#include "routes.h"
#include "tickets.h"
#include <ctime>
#include <cstdio>
#include <cmath>

using namespace sf;

// ---------------------------------------------------------------------
//  MODULE VARIABLES (only this file can see them)
// ---------------------------------------------------------------------
static int  curRoute = -1;              // index of the route whose seat map is open
static bool selected[ROWS][COLS];       // true = seat is chosen by the passenger
static int  selCount = 0;               // how many seats are chosen right now
static bool isStudent = false;          // student discount switched on?
static bool isWomenChild = false;       // passenger type: women & children?
static Button sBtn[4];                  // buttons of the summary panel

static int  hoverRow = -1;              // seat under the mouse (-1 = none)
static int  hoverCol = -1;
static bool showConfirmModal = false;   // is the confirm pop-up visible?
static Button modalBtn[2];              // "Yes, Book Now" and "Go Back"
static int  lastMouseX = 0;             // last mouse position (for the tooltip)
static int  lastMouseY = 0;
static bool isMouseInsideMap = false;   // mouse is over the seat map card

// Animation clocks
static Clock modalAnimClock;        // times the pop-up slide-in
static Clock farePopClock;          // times the small fare "pop" effect

// Smooth animation curve: starts fast and slows down at the end.
// t = progress from 0 to 1, returns the eased value from 0 to 1.
static float easeOutCubic(float t) {
    if (t <= 0.f) return 0.f;
    if (t >= 1.f) return 1.f;
    float p = 1.f - t;
    return 1.f - p * p * p;
}

// Returns the current date and time as text: "YYYY-MM-DD HH:MM:SS".
// Used for the lines written in booking_log.txt.
static string currentTimestamp() {
    time_t now = time(0);
    struct tm* t = localtime(&now);
    if (!t) return "0000-00-00 00:00:00";
    char buf[32];
    snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d:%02d",
        t->tm_year + 1900, t->tm_mon + 1, t->tm_mday,
        t->tm_hour, t->tm_min, t->tm_sec);
    return string(buf);
}

// Adds one line to booking_log.txt: [time] [category] message.
// The file is opened in append mode so old lines are never erased.
static void logBookingEvent(const string& category, const string& message) {
    ofstream logFile("booking_log.txt", ios::app);
    if (!logFile.is_open()) return;
    logFile << "[" << currentTimestamp() << "] [" << category << "] " << message << "\n";
    logFile.close();
}

// Checks that a status text read from the file is one we know.
static bool validateBookingStatus(const string& status) {
    if (status == "Active") return true;
    if (status == "Cancelled") return true;
    if (status == "Completed") return true;
    if (status == "Refunded") return true;
    return false;
}

// Checks one booking read from bookings.txt. A broken record is rejected
// so that bad data never enters the program.
static bool validateBookingRecord(const Booking& b) {
    if (b.ticketNo < 5001) return false;
    if (b.passengerId <= 0) return false;
    if (b.routeId <= 0) return false;
    if (b.numSeats < 1 || b.numSeats > MAX_SEL) return false;
    if (b.total < 0.0) return false;
    if (b.seats.empty()) return false;
    if (!validateBookingStatus(b.status)) return false;
    return true;
}

// Removes spaces, tabs and '\r' from both ends of a text.
static string trimSpaces(const string& s) {
    size_t start = 0;
    while (start < s.size() && (s[start] == ' ' || s[start] == '\t' || s[start] == '\r')) {
        start++;
    }
    size_t end = s.size();
    while (end > start && (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\r')) {
        end--;
    }
    return s.substr(start, end - start);
}

// Reads bookings.txt into the bookings[] array when the program starts.
// Line format: ticket,passenger,route,seats,numSeats,total,status,date,Y/N
// Bad or incomplete lines are skipped and written to the log.
void loadBookings() {
    bookingCount = 0;
    ifstream f("bookings.txt");
    if (!f.is_open()) {
        logBookingEvent("LOAD", "bookings.txt not found. Starting with empty list.");
        return;
    }
    string line;
    int loadedCount = 0;
    int skippedCount = 0;
    while (getline(f, line)) {
        line = trimSpaces(line);
        if (line.empty()) continue;
        string p[9];
        int n = splitLine(line, ',', p, 9);
        if (n < 7) {                         // the first 7 fields are required
            skippedCount++;
            continue;
        }
        Booking b;
        b.ticketNo = atoi(trimSpaces(p[0]).c_str());
        b.passengerId = atoi(trimSpaces(p[1]).c_str());
        b.routeId = atoi(trimSpaces(p[2]).c_str());
        b.seats = trimSpaces(p[3]);
        b.numSeats = atoi(trimSpaces(p[4]).c_str());
        b.total = atof(trimSpaces(p[5]).c_str());
        b.status = trimSpaces(p[6]);
        b.date = n >= 8 ? trimSpaces(p[7]) : "";            // old files may have no date
        b.student = (n >= 9 && trimSpaces(p[8]) == "Y");    // old files may have no flag
        if (!validateBookingRecord(b)) {
            skippedCount++;
            logBookingEvent("WARN", "Skipped invalid booking line for ticket: " + p[0]);
            continue;
        }
        addBooking(b);
        loadedCount++;
    }
    logBookingEvent("LOAD", "Loaded " + to_string(loadedCount) + " bookings, skipped " + to_string(skippedCount));
}

// Writes every booking to bookings.txt (one line per booking).
// Called after each booking or cancellation and when the program closes.
void saveBookings() {
    ofstream f("bookings.txt");
    if (!f.is_open()) {
        logBookingEvent("ERROR", "Failed to open bookings.txt for writing.");
        return;
    }
    for (int i = 0; i < bookingCount; i++) {
        const Booking& b = bookings[i];
        f << b.ticketNo << ',' << b.passengerId << ',' << b.routeId << ',' << b.seats << ','
            << b.numSeats << ',' << fmtMoney(b.total) << ',' << b.status << ','
            << b.date << ',' << (b.student ? 'Y' : 'N') << '\n';
    }
    f.close();
    logBookingEvent("SAVE", "Saved " + to_string(bookingCount) + " bookings.");
}

// Adds a booking to the dynamic array and returns its index.
// When the array is full, a new array of double size is created,
// the old data is copied and the old array is deleted.
int addBooking(const Booking& b) {
    if (bookingCount == bookingCap) {
        int newCap = bookingCap * 2;
        if (newCap < 8) newCap = 8;
        Booking* bigger = new Booking[newCap];
        for (int i = 0; i < bookingCount; i++) {
            bigger[i] = bookings[i];
        }
        delete[] bookings;
        bookings = bigger;
        bookingCap = newCap;
        logBookingEvent("MEM", "Expanded bookings array capacity to " + to_string(newCap));
    }
    bookings[bookingCount] = b;
    return bookingCount++;
}

// RECURSION: looks for a ticket number starting at index i.
// Returns the index in bookings[] or -1 when the ticket does not exist.
int findBookingByTicket(int ticketNo, int i) {
    if (i >= bookingCount) return -1;                 // end of array: not found
    if (bookings[i].ticketNo == ticketNo) return i;   // found
    return findBookingByTicket(ticketNo, i + 1);      // check the next booking
}

// Gives the next free ticket number (highest existing number + 1, minimum 5001).
int nextTicketNo() {
    int mx = 5000;
    for (int i = 0; i < bookingCount; i++) {
        if (bookings[i].ticketNo > mx) {
            mx = bookings[i].ticketNo;
        }
    }
    return mx + 1;
}

// Counts the Active tickets of one passenger (shown on the dashboard card).
int countActiveTickets(int passengerId) {
    int n = 0;
    for (int i = 0; i < bookingCount; i++) {
        if (bookings[i].passengerId == passengerId && bookings[i].status == "Active") {
            n++;
        }
    }
    return n;
}

// Makes the seat name from row and column: row 0, col 1 -> "B1".
string seatLabel(int row, int col) {
    return string(1, (char)('A' + col)) + to_string(row + 1);
}

// Columns A and D are next to the windows.
static bool isWindowSeat(int col) {
    return (col == 0 || col == COLS - 1);
}

// Columns B and C are next to the aisle.
static bool isAisleSeat(int col) {
    return (col == 1 || col == 2);
}

// Text shown in the tooltip: "Window", "Aisle" or "Middle".
static string seatPositionName(int col) {
    if (isWindowSeat(col)) return "Window";
    if (isAisleSeat(col)) return "Aisle";
    return "Middle";
}

// Converts a seat label such as "B3" back to row and column numbers.
// row and col are passed by reference. Returns false for a wrong label.
bool parseSeatLabel(const string& s, int& row, int& col) {
    if (s.size() < 2 || s.size() > 3) return false;
    char c = (char)toupper((unsigned char)s[0]);
    if (c < 'A' || c > 'D') return false;             // only columns A to D exist
    string num = s.substr(1);
    if (!isAllDigits(num)) return false;
    int n = atoi(num.c_str());
    if (n < 1 || n > ROWS) return false;              // only rows 1 to 10 exist
    row = n - 1;
    col = c - 'A';
    return true;
}

// Returns true only if the seat exists and is free ('O') in the seat map.
bool isSeatFree(int routeIdx, int row, int col) {
    if (routeIdx < 0 || row < 0 || row >= ROWS || col < 0 || col >= COLS) return false;
    return seatMap[routeIdx][row][col] == 'O';
}

// Total fare = fare x seats, minus 20% if the student discount is on.
double calculateFare(int routeFare, int n, bool student) {
    if (n <= 0 || routeFare < 0) return 0.0;
    double total = (double)routeFare * n;
    if (student) {
        total -= total * STUDENT_DISCOUNT;
    }
    return total;
}

// Only the money saved by the student discount (0 if there is no discount).
static double calculateDiscountAmount(int routeFare, int n, bool student) {
    if (!student || n <= 0 || routeFare < 0) return 0.0;
    double full = (double)routeFare * n;
    return full * STUDENT_DISCOUNT;
}

// Creates the buttons of the seat map screen (position, size, label).
// Called once when the program starts.
void initBookingUI() {
    sBtn[0] = makeButton(436, 286, 328, 32, "Passenger: General");
    sBtn[1] = makeButton(436, 324, 328, 32, "Student discount: NO");
    sBtn[2] = makeButton(436, 452, 328, 42, "CONFIRM BOOKING");
    sBtn[3] = makeButton(436, 500, 328, 38, "Cancel Booking / Back");

    modalBtn[0] = makeButton(250, 375, 145, 42, "Yes, Book Now");
    modalBtn[1] = makeButton(410, 375, 145, 42, "Go Back");
}

// Gives the screen rectangle (x, y, width, height) of one seat.
// Columns 2 and 3 are moved right by 34 pixels to leave space for the aisle.
static FloatRect seatRect(int row, int col) {
    float x = 100.f + col * 62 + (col >= 2 ? 34 : 0);
    float y = 166.f + row * 31;
    return FloatRect(x, y, 52.f, 26.f);
}

// Unselects every seat and resets the counter.
static void clearSelection() {
    for (int i = 0; i < ROWS; i++) {
        for (int j = 0; j < COLS; j++) {
            selected[i][j] = false;
        }
    }
    selCount = 0;
    farePopClock.restart();
}

// How many of the chosen seats are window seats (shown as "W" in the summary).
static int countSelectedWindowSeats() {
    int count = 0;
    for (int i = 0; i < ROWS; i++) {
        for (int j = 0; j < COLS; j++) {
            if (selected[i][j] && isWindowSeat(j)) count++;
        }
    }
    return count;
}

// How many of the chosen seats are aisle seats (shown as "A" in the summary).
static int countSelectedAisleSeats() {
    int count = 0;
    for (int i = 0; i < ROWS; i++) {
        for (int j = 0; j < COLS; j++) {
            if (selected[i][j] && isAisleSeat(j)) count++;
        }
    }
    return count;
}

// Opens the seat map of a route: resets all choices and switches the screen.
void openSeatMap(int routeIdx) {
    curRoute = routeIdx;
    clearSelection();
    isStudent = false;
    isWomenChild = false;
    showConfirmModal = false;
    hoverRow = -1;
    hoverCol = -1;
    goTo(SCR_SEATMAP);
    setStatus("Route R" + to_string(routes[routeIdx].id) + " selected. Click seats to select them (max 4).", true);
    logBookingEvent("NAV", "Opened seat map for route R" + to_string(routes[routeIdx].id));
}

// Joins the chosen seat labels into one text, e.g. "A1, B2" (sep = ", ").
// labels is passed by reference. Returns how many seats are chosen.
static int collectSelected(string& labels, const string& sep) {
    labels = "";
    int n = 0;
    for (int i = 0; i < ROWS; i++) {
        for (int j = 0; j < COLS; j++) {
            if (selected[i][j]) {
                if (n > 0) labels += sep;
                labels += seatLabel(i, j);
                n++;
            }
        }
    }
    return n;
}

// Draws the fixed parts of the bus: windshield, driver box, aisle marks, bus number.
static void drawBusInteriorChrome(RenderWindow& win, const Route& r) {
    drawRoundRect(win, 92, 130, 290, 26, 6, C_HEADER, C_BORDER, 1);
    drawText(win, "FRONT / WINDSHIELD", 104, 135, 11, C_MUTED, true);
    drawRoundRect(win, 310, 133, 64, 20, 4, C_BORDER);
    drawTextCentered(win, "DRIVER", 342, 136, 10, C_TEXT, true);

    float aisleX = 100.f + 2 * 62.f + 10.f;           // x position of the aisle
    for (int k = 0; k < 10; k++) {
        float y = 170.f + k * 31.f;
        drawRoundRect(win, aisleX, y, 4.f, 16.f, 2, C_BORDER);
    }

    drawTextCentered(win, r.busNo + "  -  Rear Engine Side", 236, 482, 11, C_MUTED, false);
}

// Draws a small box next to the mouse with the seat name, position and state.
// Nothing is drawn when the mouse is not on a seat or the pop-up is open.
static void drawHoverTooltip(RenderWindow& win) {
    if (hoverRow < 0 || hoverCol < 0 || showConfirmModal || !isMouseInsideMap) return;
    char c = seatMap[curRoute][hoverRow][hoverCol];
    string lab = seatLabel(hoverRow, hoverCol);
    string pos = seatPositionName(hoverCol);
    string stateText = "Available";
    if (c == 'X') stateText = "Booked";
    else if (c == 'N') stateText = "No Seat";
    else if (selected[hoverRow][hoverCol]) stateText = "Selected";
    else if (hoverRow < 3 && !isWomenChild) stateText = "Women & Child Only";

    string line1 = "Seat " + lab + " (" + pos + ")";
    string line2 = stateText;
    float tipW = 160.f;
    float tipH = 44.f;
    float tipX = (float)lastMouseX + 14.f;
    float tipY = (float)lastMouseY - 12.f;
    // keep the tooltip inside the seat map card
    if (tipX + tipW > 395.f) tipX = (float)lastMouseX - tipW - 10.f;
    if (tipY < 104.f) tipY = 104.f;
    if (tipY + tipH > 540.f) tipY = 540.f - tipH;

    drawRoundRect(win, tipX, tipY, tipW, tipH, 6, C_HEADER, C_CYAN, 1.5f);
    drawText(win, line1, tipX + 8.f, tipY + 5.f, 12, C_TEXT, true);
    drawText(win, line2, tipX + 8.f, tipY + 23.f, 11, C_CYAN, false);
}

// Draws the "Confirm Your Booking" pop-up with a slide-in and dim effect.
// It shows route, seats, discount and total before the final booking.
static void drawConfirmModal(RenderWindow& win, const Route& r) {
    if (!showConfirmModal) return;

    float t = modalAnimClock.getElapsedTime().asSeconds() / 0.22f;   // animation progress
    float p = easeOutCubic(t);
    sf::Uint8 dimAlpha = (sf::Uint8)(140.f * p);      // dark layer fades in
    float slideY = (1.f - p) * 28.f;                  // pop-up slides up

    drawRoundRect(win, 0, 0, 800, 600, 0, Color(0, 0, 0, dimAlpha));
    drawRoundRect(win, 195, 140 + slideY, 410, 300, 14, C_CARD, C_BLUE, 3);
    drawTextCentered(win, "Confirm Your Booking", 400, 158 + slideY, 22, C_TEXT, true);
    drawRoundRect(win, 218, 196 + slideY, 364, 172, 8, C_HEADER, C_BORDER, 1);

    string sel;
    int n = collectSelected(sel, ", ");
    double total = calculateFare(r.fare, n, isStudent);
    double discount = calculateDiscountAmount(r.fare, n, isStudent);

    drawText(win, "Route: " + routeName(r) + " (R" + to_string(r.id) + ")", 234, 206 + slideY, 14, C_TEXT, true);
    drawText(win, "Bus: " + r.busNo + "   |   Departs: " + r.time, 234, 228 + slideY, 13, C_MUTED);
    drawText(win, "Trip Date: " + nextTripDate(r), 234, 248 + slideY, 13, C_TEXT);
    drawText(win, "Seats (" + to_string(n) + "): " + sel, 234, 268 + slideY, 13, C_TEXT, true);
    drawText(win, "Type: " + string(isWomenChild ? "Women & Children" : "General"), 234, 288 + slideY, 13, C_MUTED);
    drawText(win, "Discount: " + (isStudent ? "Rs. " + fmtMoney(discount) : "None"), 234, 308 + slideY, 13, C_OK);
    drawText(win, "Total Payable: Rs. " + fmtMoney(total), 234, 332 + slideY, 15, C_WARN, true);

    // copies of the buttons, moved down with the pop-up while it slides
    Button b0 = modalBtn[0]; b0.y += slideY;
    Button b1 = modalBtn[1]; b1.y += slideY;
    drawButton(win, b0, C_BLUE, C_TEXT);
    drawButton(win, b1, C_BORDER, C_TEXT);
}

// Draws the right panel: route info, chosen seats, toggle buttons, fare and actions.
static void drawSummary(RenderWindow& win, const Route& r) {
    drawRoundRect(win, 420, 100, 360, 450, 14, C_CARD, C_BORDER, 2);
    drawText(win, "Booking Summary", 438, 110, 22, C_TEXT, true);
    string note;
    int av = routeAvailability(r, note);              // note explains the departure time
    drawText(win, "Selected Route:", 438, 144, 14, C_TEXT, true);
    drawText(win, routeName(r) + " (R" + to_string(r.id) + ")", 438, 162, 15);
    drawText(win, "Bus " + r.busNo + " | Departs " + r.time + " | Rs. " + to_string(r.fare), 438, 184, 13, C_MUTED);
    drawText(win, "Trip date: " + nextTripDate(r), 438, 204, 13, C_TEXT, true);
    drawText(win, note + (av == 2 ? " (booking open)" : ""), 438, 222, 13, av == 2 ? C_WARN : C_OK, true);

    string sel;
    int n = collectSelected(sel, ", ");
    int winCount = countSelectedWindowSeats();
    int aisleCount = countSelectedAisleSeats();
    drawText(win, "Seats Selected:", 438, 246, 14, C_TEXT, true);
    if (n == 0) {
        drawText(win, "none yet", 438, 264, 14, C_MUTED);
    }
    else {
        string detail = sel + " (" + to_string(winCount) + "W / " + to_string(aisleCount) + "A)";
        drawText(win, detail, 438, 264, 14, C_TEXT);
    }

    // the two toggle buttons change their label and colour with the current choice
    sBtn[0].label = isWomenChild ? "Passenger: Women & Children" : "Passenger: General";
    sBtn[1].label = isStudent ? "Student discount: YES (20% off)" : "Student discount: NO";
    drawButton(win, sBtn[0], isWomenChild ? C_BLUE : C_BORDER, C_TEXT);
    drawButton(win, sBtn[1], isStudent ? C_BLUE : C_BORDER, C_TEXT);

    double full = (double)r.fare * n;                 // fare before discount
    double total = calculateFare(r.fare, n, isStudent);

    // Subtle pop when fare updates
    float ft = farePopClock.getElapsedTime().asSeconds();
    float fareOffset = (ft < 0.18f) ? -3.f * std::sin((ft / 0.18f) * 3.14159f) : 0.f;

    drawText(win, "Discount Applied:", 438, 380, 15, C_TEXT, true);
    drawText(win, isStudent && n > 0 ? "Student (20% off = Rs. " + fmtMoney(full - total) + ")" : "None", 570, 381, 14);
    drawText(win, "Total Fare:", 438, 408, 18, C_TEXT, true);
    drawText(win, "Rs. " + fmtMoney(total), 570, 402 + fareOffset, 28, C_WARN, true);

    drawButton(win, sBtn[2], C_BLUE, C_TEXT);
    drawButton(win, sBtn[3], C_BORDER, C_TEXT);
}

// Draws the whole seat reservation screen: bus map, seats, legend,
// summary panel, tooltip and (if open) the confirm pop-up.
void drawSeatMapScreen(RenderWindow& win) {
    const Route& r = routes[curRoute];
    drawFrame(win, "SEAT RESERVATION", "Green = free   |   Yellow = selected   |   Red = booked   |   Keys: S, W, C, Esc");
    drawCard(win, 20, 100, 380, 450);
    drawTextCentered(win, "Bus Seat Map (" + r.busNo + ")", 210, 106, 18, C_TEXT, true);
    drawBusInteriorChrome(win, r);

    // column letters A, B, C, D above the seats
    for (int j = 0; j < COLS; j++) {
        FloatRect s = seatRect(0, j);
        drawTextCentered(win, string(1, (char)('A' + j)), s.left + s.width / 2, 154, 12, C_MUTED, true);
    }

    for (int i = 0; i < ROWS; i++) {
        char buf[16];
        snprintf(buf, sizeof(buf), "Row %02d", i + 1);
        // rows 1 and 2 (women & children) are highlighted
        drawText(win, buf, 34, 170 + i * 31, 13, i < 2 ? C_WOMEN : C_TEXT, i < 2);
        for (int j = 0; j < COLS; j++) {
            char c = seatMap[curRoute][i][j];
            // choose the seat colour: free, booked, no seat or selected
            Color fill = C_SEAT_FREE;
            if (c == 'X') fill = C_SEAT_BOOKED;
            else if (c == 'N') fill = C_SEAT_NONE;
            else if (selected[i][j]) fill = C_SEAT_SEL;

            FloatRect s = seatRect(i, j);
            bool isHovered = (i == hoverRow && j == hoverCol && !showConfirmModal);
            Color outline = i < 3 ? C_WOMEN : Color::Transparent;
            float outlineThick = i < 3 ? 3.f : 0.f;
            if (isHovered) {                          // hover outline
                outline = C_TEXT;
                outlineThick = 2.5f;
            }
            drawRoundRect(win, s.left, s.top, s.width, s.height, 6, fill, outline, outlineThick);
            // dark text on bright seats, light text on booked / no-seat
            drawTextCentered(win, seatLabel(i, j), s.left + s.width / 2, s.top + 4, 13,
                (c != 'X' && c != 'N') ? C_BG : C_TEXT, true);
        }
    }

    // colour legend under the map
    const Color lc[3] = { C_SEAT_FREE, C_SEAT_SEL, C_SEAT_BOOKED };
    const char* ln[3] = { "Free", "Selected", "Booked" };
    float lx[3] = { 32, 100, 196 };
    for (int k = 0; k < 3; k++) {
        drawRoundRect(win, lx[k], 512, 16, 16, 4, lc[k]);
        drawText(win, ln[k], lx[k] + 22, 510, 13);
    }
    drawRoundRect(win, 282, 512, 16, 16, 4, C_CARD, C_WOMEN, 3);
    drawText(win, "Women & Child", 304, 510, 12);

    // the order matters: pop-up last so that it stays on top
    drawSummary(win, r);
    drawHoverTooltip(win);
    drawConfirmModal(win, r);
}

// Switches the passenger type between General and Women & Children.
// When switching back to General, seats chosen in rows 1-3 are removed.
static void togglePassengerType() {
    isWomenChild = !isWomenChild;
    int removed = 0;
    if (!isWomenChild) {
        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < COLS; j++) {
                if (selected[i][j]) {
                    selected[i][j] = false;
                    selCount--;
                    removed++;
                }
            }
        }
    }
    if (removed > 0) farePopClock.restart();
    string msg = isWomenChild ? "Women & Children: rows 1 and 2 are now open for you."
        : "General passenger: rows 1 and 2 are reserved for women & children.";
    if (removed > 0) msg += " Removed " + to_string(removed) + " reserved seat(s).";
    setStatus(msg, true);
}

// Handles a mouse click on the seat map: finds the clicked seat, checks the
// rules (no seat, booked, reserved rows, max 4 seats) and selects / unselects it.
static void clickSeat(int mx, int my) {
    for (int i = 0; i < ROWS; i++) {
        for (int j = 0; j < COLS; j++) {
            if (!seatRect(i, j).contains((float)mx, (float)my)) continue;   // not this seat
            string lab = seatLabel(i, j);
            char c = seatMap[curRoute][i][j];
            if (c == 'N') {                           // seat does not exist in a small bus
                setStatus("There is no seat " + lab + " in this bus.", false);
                return;
            }
            if (c == 'X') {                           // already booked by someone
                setStatus("Seat " + lab + " is already booked. Please choose another seat.", false);
                return;
            }
            if (selected[i][j]) {                     // clicking a chosen seat removes it
                selected[i][j] = false;
                selCount--;
                farePopClock.restart();
                setStatus("Seat " + lab + " removed.", true);
                return;
            }
            if (i < 3 && !isWomenChild) {             // rows 1-3 are only for women & children
                setStatus("Rows 1 and 2 are reserved for Women & Children.", false);
                return;
            }
            if (selCount >= MAX_SEL) {                // BR1: maximum 4 seats
                setStatus("Only 1 to 4 seats are allowed in one booking.", false);
                return;
            }
            selected[i][j] = true;
            selCount++;
            farePopClock.restart();       // trigger fare nudge
            setStatus("Seat " + lab + " (" + seatPositionName(j) + ") selected.", true);
            return;
        }
    }
}

// Updates which seat is under the mouse (used for the hover outline and tooltip).
static void updateHover(int mx, int my) {
    lastMouseX = mx;
    lastMouseY = my;
    hoverRow = -1;
    hoverCol = -1;
    isMouseInsideMap = (mx >= 20 && mx <= 400 && my >= 100 && my <= 550);
    if (!isMouseInsideMap) return;
    for (int i = 0; i < ROWS; i++) {
        for (int j = 0; j < COLS; j++) {
            if (seatRect(i, j).contains((float)mx, (float)my)) {
                hoverRow = i;
                hoverCol = j;
                return;
            }
        }
    }
}

// Final step of booking: checks everything again, marks the seats as booked,
// saves the files and opens the new ticket. Stops with a message if anything is wrong.
static void confirmBooking() {
    Route& r = routes[curRoute];
    if (countFreeSeatsRec(curRoute) == 0) {           // bus became full
        setStatus("Booking is closed: this bus has no free seat.", false);
        showConfirmModal = false;
        return;
    }
    if (selCount < 1 || selCount > MAX_SEL) {         // must have 1 to 4 seats
        setStatus("Please select 1 to 4 seats first.", false);
        showConfirmModal = false;
        return;
    }
    // make sure no chosen seat was taken in the meantime
    for (int i = 0; i < ROWS; i++) {
        for (int j = 0; j < COLS; j++) {
            if (selected[i][j] && !isSeatFree(curRoute, i, j)) {
                selected[i][j] = false;
                selCount--;
                showConfirmModal = false;
                setStatus("Seat " + seatLabel(i, j) + " was just taken. Please choose again.", false);
                return;
            }
        }
    }
    // build the new booking record
    Booking b;
    b.ticketNo = nextTicketNo();
    b.passengerId = users[currentUser].id;
    b.routeId = r.id;
    b.numSeats = collectSelected(b.seats, ";");       // seats stored as "A1;B2"
    b.total = calculateFare(r.fare, b.numSeats, isStudent);
    b.status = "Active";
    b.date = nextTripDate(r);
    b.student = isStudent;
    // mark the chosen seats as booked in the seat map
    for (int i = 0; i < ROWS; i++) {
        for (int j = 0; j < COLS; j++) {
            if (selected[i][j]) seatMap[curRoute][i][j] = 'X';
        }
    }
    int idx = addBooking(b);
    saveSeats();
    saveBookings();
    clearSelection();
    showConfirmModal = false;
    logBookingEvent("BOOK", "Confirmed ticket " + to_string(b.ticketNo) + " for seats " + b.seats);
    setStatus("Booking confirmed! Ticket No. " + to_string(b.ticketNo) + " - Total Rs. " + fmtMoney(b.total), true);
    openTicket(idx);                                  // show the ticket screen
}

// Opens the confirm pop-up if the booking is allowed (1 to 4 seats, bus not full).
static void requestConfirmModal() {
    if (selCount < 1 || selCount > MAX_SEL) {
        setStatus("Please select 1 to 4 seats before confirming.", false);
        return;
    }
    if (countFreeSeatsRec(curRoute) == 0) {
        setStatus("Booking is closed: this bus has no free seat.", false);
        return;
    }
    showConfirmModal = true;
    modalAnimClock.restart(); // trigger modal slide-in
}

// Keyboard shortcuts of the seat map screen:
// Esc = go back / close pop-up, Enter = confirm, S = student discount,
// W = women & children, C = clear all chosen seats.
static void handleSeatMapKey(Keyboard::Key key) {
    if (key == Keyboard::Escape) {
        if (showConfirmModal) {                       // first Esc only closes the pop-up
            showConfirmModal = false;
            setStatus("Returned to seat selection.", true);
        }
        else {                                        // second Esc leaves the screen
            clearSelection();
            setStatus("Booking cancelled. Nothing was saved.", true);
            goTo(SCR_ROUTES);
        }
    }
    else if (key == Keyboard::Return) {
        if (showConfirmModal) confirmBooking();
        else requestConfirmModal();
    }
    else if (key == Keyboard::S && !showConfirmModal) {
        isStudent = !isStudent;
        farePopClock.restart();
        setStatus(isStudent ? "Student discount applied (20% off)." : "Student discount removed.", true);
    }
    else if (key == Keyboard::W && !showConfirmModal) {
        togglePassengerType();
    }
    else if (key == Keyboard::C && !showConfirmModal) {
        clearSelection();
        setStatus("All selected seats cleared.", true);
    }
}

// Main event handler of the seat map screen: mouse move, keys and clicks.
// While the pop-up is open, only its two buttons can be clicked.
void eventSeatMapScreen(const Event& e) {
    if (e.type == Event::MouseMoved) {
        updateHover(e.mouseMove.x, e.mouseMove.y);
        return;
    }
    if (e.type == Event::KeyPressed) {
        handleSeatMapKey(e.key.code);
        return;
    }
    if (!leftClick(e)) return;
    int mx = e.mouseButton.x;
    int my = e.mouseButton.y;

    if (showConfirmModal) {                           // pop-up has priority
        if (isClicked(modalBtn[0], mx, my)) confirmBooking();
        else if (isClicked(modalBtn[1], mx, my)) {
            showConfirmModal = false;
            setStatus("Returned to seat selection.", true);
        }
        return;
    }

    if (isClicked(sBtn[0], mx, my)) togglePassengerType();
    else if (isClicked(sBtn[1], mx, my)) {
        isStudent = !isStudent;
        farePopClock.restart();
        setStatus(isStudent ? "Student discount applied (20% off)." : "Student discount removed.", true);
    }
    else if (isClicked(sBtn[2], mx, my)) requestConfirmModal();
    else if (isClicked(sBtn[3], mx, my)) {
        clearSelection();
        setStatus("Booking cancelled. Nothing was saved.", true);
        goTo(SCR_ROUTES);
    }
    else clickSeat(mx, my);                           // otherwise it may be a seat click
}