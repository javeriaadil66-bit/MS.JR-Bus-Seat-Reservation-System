/*Group members :
  Javeria Adil      - 2602604
  Mobeen Ahmed Khan - 2602626
  Rameen Sagheer    - 2602640
  Saim Khan         - 2602641 */
#include "auth.h"
using namespace sf;
//  Screen elements of this module (each screen has boxes + buttons)
static Button  welcomeBtn[4];                              // login, sign up, admin, exit
static TextBox loginBox[2];    static int loginFocus = 0;  static Button loginBtn[2];
static TextBox regBox[3];      static int regFocus = 0;    static Button regBtn[2];
static TextBox admBox[1];      static int admFocus = 0;    static Button admBtn[2];
static TextBox profBox[2];     static int profFocus = 0;   static Button profBtn[2];

/*DATA AND LOGIC :
 Simple coded form of a password (not plain text): every character is
 shifted by a number that depends on its position, then written as hex.*/
string encodePassword(const string& plain) {
    const char* hex = "0123456789ABCDEF";
    string out;
    for (size_t i = 0; i < plain.size(); i++) {
        int c = ((int)plain[i] + 7 * (int)(i + 1)) & 0xFF;
        out += hex[c >> 4];
        out += hex[c & 15];
    }
    return out;
}

// Creates two demo passengers the very first time the program runs.
static void twoDefaultUsers() {
    const char* names[2] = { "mobeen", "saim" };
    const char* unames[2] = { "mobeen", "saim" };
    const char* pass[2] = { "mak123", "saim123" };
    for (int i = 0; i < 2; i++) {
        users[i].id = 101 + i;
        users[i].name = names[i];
        users[i].username = unames[i];
        users[i].password = encodePassword(pass[i]);
    }
    userCount = 2;
    saveUsers();
}

// Reads users.txt   (id,name,username,codedPassword)
void loadUsers() {
    userCount = 0;
    ifstream f("users.txt");
    if (!f.is_open()) { twoDefaultUsers(); return; }
    string line;
    while (getline(f, line) && userCount < MAX_USERS) {
        string p[4];
        if (splitLine(line, ',', p, 4) < 4) continue;
        users[userCount].id = atoi(p[0].c_str());
        users[userCount].name = p[1];
        users[userCount].username = p[2];
        users[userCount].password = p[3];
        userCount++;
    }
}

// Writes users.txt
void saveUsers() {
    ofstream f("users.txt");
    for (int i = 0; i < userCount; i++)
        f << users[i].id << ',' << users[i].name << ',' << users[i].username << ','
        << users[i].password << '\n';
}

// Looks for a username. Returns index or -1.
int findUserByUsername(const string& uname) {
    for (int i = 0; i < userCount; i++)
        if (toLowerStr(users[i].username) == toLowerStr(uname)) return i;
    return -1;
}

int userIndexById(int id) {
    for (int i = 0; i < userCount; i++) if (users[i].id == id) return i;
    return -1;
}

string userNameById(int id) {
    int i = userIndexById(id);
    return i >= 0 ? users[i].name : "Unknown";
}

// FR1: adds a new passenger after checking every field. err is passed by reference.
int registerPassenger(const string& name, const string& uname, const string& pass, string& err) {
    string n = trimText(name), u = trimText(uname);
    if (n.size() < 2) { err = "Name must have at least 2 characters."; return -1; }
    if (u.size() < 3) { err = "Username must have at least 3 characters."; return -1; }
    if (u.find(' ') != string::npos) { err = "Username cannot contain spaces."; return -1; }
    if (pass.size() < 4) { err = "Password must have at least 4 characters."; return -1; }
    if (findUserByUsername(u) >= 0) { err = "This username is already taken. Try another."; return -1; }
    if (userCount >= MAX_USERS) { err = "User list is full."; return -1; }
    int maxId = 100;
    for (int i = 0; i < userCount; i++) if (users[i].id > maxId) maxId = users[i].id;
    users[userCount].id = maxId + 1;
    users[userCount].name = n;
    users[userCount].username = u;
    users[userCount].password = encodePassword(pass);
    userCount++;
    saveUsers();
    return userCount - 1;
}

// FR2: returns the user index, or -1 for a wrong username / password.
int loginPassenger(const string& uname, const string& pass) {
    int i = findUserByUsername(trimText(uname));
    if (i < 0) return -1;
    if (users[i].password != encodePassword(pass)) return -1;
    return i;
}

// Changes name and/or password of a logged-in user. Blank password = keep old one.
bool updateProfile(int idx, const string& newName, const string& newPass, string& err) {
    string n = trimText(newName);
    if (n.size() < 2) { err = "Name must have at least 2 characters."; return false; }
    if (!newPass.empty() && newPass.size() < 4) { err = "New password needs at least 4 characters."; return false; }
    users[idx].name = n;
    if (!newPass.empty()) users[idx].password = encodePassword(newPass);
    saveUsers();
    return true;
}

// Opens the edit-profile screen with the current name filled in.
void openProfile() {
    profBox[0].text = users[currentUser].name;
    profBox[1].text = "";
    profFocus = 0;
    goTo(SCR_PROFILE);
}

// Logout: forget the user and return to the first screen.
void doLogout() {
    currentUser = -1;
    gIsAdmin = false;
    clearBoxes(loginBox, 2);
    clearBoxes(regBox, 3);
    clearBoxes(admBox, 1);
    setStatus("You have been logged out. Please log in again.", true);
    goTo(SCR_WELCOME);
}
//  INIT: positions of every button and text box
void initAuthUI() {
    // welcome buttons sit inside the centred card (card x = 225, width = 350)
    welcomeBtn[0] = makeButton(240, 190, 320, 52, "Login");
    welcomeBtn[1] = makeButton(240, 258, 320, 52, "Sign Up (New Passenger)");
    welcomeBtn[2] = makeButton(240, 326, 320, 52, "Administrator Login");
    welcomeBtn[3] = makeButton(240, 394, 320, 52, "Exit");

    loginBox[0] = makeBox("Username", 230, 190, 340);
    loginBox[1] = makeBox("Password", 230, 260, 340, true);
    loginBtn[0] = makeButton(230, 325, 340, 46, "LOGIN");
    loginBtn[1] = makeButton(230, 380, 340, 40, "Back");

    regBox[0] = makeBox("Full Name", 230, 180, 340, false, false, 22);
    regBox[1] = makeBox("Username", 230, 245, 340, false, false, 16);
    regBox[2] = makeBox("Password (minimum 4 characters)", 230, 310, 340, true);
    regBtn[0] = makeButton(230, 372, 340, 46, "CREATE ACCOUNT");
    regBtn[1] = makeButton(230, 426, 340, 40, "Back");

    admBox[0] = makeBox("Administrator Password", 230, 215, 340, true);
    admBtn[0] = makeButton(230, 345, 340, 46, "LOGIN AS ADMIN");
    admBtn[1] = makeButton(230, 400, 340, 40, "Back");

    profBox[0] = makeBox("Name", 230, 215, 340, false, false, 22);
    profBox[1] = makeBox("New Password (leave blank to keep the old one)", 230, 285, 340, true);
    profBtn[0] = makeButton(230, 345, 340, 46, "SAVE CHANGES");
    profBtn[1] = makeButton(230, 400, 340, 40, "Back");
}

// Title + underline of a form card.
static void drawFormCard(RenderWindow& win, const string& title, float y, float h) {
    drawCard(win, 200, y, 400, h);
    drawTextCentered(win, title, 400, y + 12, 24, C_TEXT, true);
    RectangleShape u(Vector2f(80.f, 4.f));
    u.setPosition(360, y + 48);
    u.setFillColor(C_CYAN);
    win.draw(u);
}
//  WELCOME SCREEN  (first interface: title + login / sign up / admin / exit)

void drawWelcomeScreen(RenderWindow& win) {
    drawFrame(win, "MS.JR BUS SEAT RESERVATION", "Islamabad - Rawalpindi Metro Transit Service");

    // one card in the middle of the window
    drawCard(win, 225, 115, 350, 400);
    drawTextCentered(win, "Get Started", 400, 130, 24, C_TEXT, true);
    drawTextCentered(win, "Sign in or create a free account", 400, 160, 15, C_MUTED);
    drawButton(win, welcomeBtn[0], C_BLUE, C_TEXT);
    drawButton(win, welcomeBtn[1], C_BORDER, C_TEXT);
    drawButton(win, welcomeBtn[2], C_CYAN, C_BG);
    drawButton(win, welcomeBtn[3], C_DANGER_BG, C_DANGER_TEXT);
    drawTextCentered(win, "Administrator password is shown on its login screen", 400, 470, 13, C_MUTED);
}

void eventWelcomeScreen(const Event& e) {
    if (!leftClick(e)) return;
    int mx = e.mouseButton.x, my = e.mouseButton.y;
    if (isClicked(welcomeBtn[0], mx, my)) {
        clearBoxes(loginBox, 2); loginFocus = 0; goTo(SCR_LOGIN);
    }
    else if (isClicked(welcomeBtn[1], mx, my)) {
        clearBoxes(regBox, 3); regFocus = 0; goTo(SCR_REGISTER);
    }
    else if (isClicked(welcomeBtn[2], mx, my)) {
        clearBoxes(admBox, 1); admFocus = 0; goTo(SCR_ADMIN_LOGIN);
    }
    else if (isClicked(welcomeBtn[3], mx, my)) {
        gWindow->close();                       // pointer to the window
    }
}
//  PASSENGER LOGIN
void drawLoginScreen(RenderWindow& win) {
    drawFrame(win, "PASSENGER LOGIN", "Enter your username and password");
    drawFormCard(win, "Passenger Login", 110, 370);
    drawTextBox(win, loginBox[0], loginFocus == 0);
    drawTextBox(win, loginBox[1], loginFocus == 1);
    drawButton(win, loginBtn[0], C_BLUE, C_TEXT);
    drawButton(win, loginBtn[1], C_BORDER, C_TEXT);
    drawTextCentered(win, "Demo account:  mobeen / mak123", 400, 436, 14, C_MUTED);
}

// Checks the login. A wrong password never passes and the user stays here (FR2).
static void tryLogin() {
    int idx = loginPassenger(loginBox[0].text, loginBox[1].text);
    if (idx < 0) {
        setStatus("Wrong username or password. Please try again.", false);
        loginBox[1].text = "";
        return;
    }
    currentUser = idx;
    gIsAdmin = false;
    setStatus("Welcome, " + users[idx].name + "!", true);
    goTo(SCR_DASHBOARD);
}

void eventLoginScreen(const Event& e) {
    formEvent(loginBox, 2, loginFocus, e);
    if (e.type == Event::KeyPressed && e.key.code == Keyboard::Enter) { tryLogin(); return; }
    if (!leftClick(e)) return;
    int mx = e.mouseButton.x, my = e.mouseButton.y;
    if (isClicked(loginBtn[0], mx, my)) tryLogin();
    else if (isClicked(loginBtn[1], mx, my)) goTo(SCR_WELCOME);
}
//  REGISTER (SIGN UP)
void drawRegisterScreen(RenderWindow& win) {
    drawFrame(win, "CREATE A NEW ACCOUNT", "Register once, then log in with your username");
    drawFormCard(win, "Passenger Sign Up", 110, 400);
    for (int i = 0; i < 3; i++) drawTextBox(win, regBox[i], regFocus == i);
    drawButton(win, regBtn[0], C_BLUE, C_TEXT);
    drawButton(win, regBtn[1], C_BORDER, C_TEXT);
}

static void tryRegister() {
    string err;
    int idx = registerPassenger(regBox[0].text, regBox[1].text, regBox[2].text, err);
    if (idx < 0) { setStatus(err, false); return; }
    setStatus("Account created! Please log in with your new username.", true);
    clearBoxes(loginBox, 2);
    loginBox[0].text = users[idx].username;       // helpful: username is already typed
    loginFocus = 1;
    goTo(SCR_LOGIN);
}

void eventRegisterScreen(const Event& e) {
    formEvent(regBox, 3, regFocus, e);
    if (!leftClick(e)) return;
    int mx = e.mouseButton.x, my = e.mouseButton.y;
    if (isClicked(regBtn[0], mx, my)) tryRegister();
    else if (isClicked(regBtn[1], mx, my)) goTo(SCR_WELCOME);
}

//  ADMINISTRATOR LOGIN  (the pre-set password is displayed for the teachers)
void drawAdminLoginScreen(RenderWindow& win) {
    drawFrame(win, "ADMINISTRATOR LOGIN", "Authorised staff only");
    drawFormCard(win, "Administrator Login", 130, 340);
    drawTextBox(win, admBox[0], admFocus == 0);
    // password hint right under the text box
    drawRoundRect(win, 230, 262, 340, 44, 10, C_HEADER, C_BORDER, 1);
    drawTextCentered(win, "Admin password:  " + ADMIN_PASSWORD, 400, 273, 18, C_CYAN, true);
    drawTextCentered(win, "(shown here so that teachers can log in easily)", 400, 312, 12, C_MUTED);
    drawButton(win, admBtn[0], C_BLUE, C_TEXT);
    drawButton(win, admBtn[1], C_BORDER, C_TEXT);
}

static void tryAdminLogin() {
    if (admBox[0].text != ADMIN_PASSWORD) {
        setStatus("Wrong administrator password.", false);
        admBox[0].text = "";
        return;
    }
    gIsAdmin = true;
    currentUser = -1;
    setStatus("Administrator logged in.", true);
    goTo(SCR_ADMIN);
}

void eventAdminLoginScreen(const Event& e) {
    formEvent(admBox, 1, admFocus, e);
    if (e.type == Event::KeyPressed && e.key.code == Keyboard::Enter) { tryAdminLogin(); return; }
    if (!leftClick(e)) return;
    int mx = e.mouseButton.x, my = e.mouseButton.y;
    if (isClicked(admBtn[0], mx, my)) tryAdminLogin();
    else if (isClicked(admBtn[1], mx, my)) goTo(SCR_WELCOME);
}
//  EDIT PROFILE  (name / password)
void drawProfileScreen(RenderWindow& win) {
    drawFrame(win, "EDIT PROFILE", "Change your name or password");
    drawFormCard(win, "Edit Profile", 110, 400);
    drawText(win, "Username:  " + users[currentUser].username + "   (cannot be changed)", 230, 166, 15, C_MUTED);
    drawTextBox(win, profBox[0], profFocus == 0);
    drawTextBox(win, profBox[1], profFocus == 1);
    drawButton(win, profBtn[0], C_BLUE, C_TEXT);
    drawButton(win, profBtn[1], C_BORDER, C_TEXT);
}

static void trySaveProfile() {
    string err;
    if (!updateProfile(currentUser, profBox[0].text, profBox[1].text, err)) {
        setStatus(err, false);
        return;
    }
    setStatus("Profile updated successfully.", true);
    goTo(SCR_DASHBOARD);
}

void eventProfileScreen(const Event& e) {
    formEvent(profBox, 2, profFocus, e);
    if (!leftClick(e)) return;
    int mx = e.mouseButton.x, my = e.mouseButton.y;
    if (isClicked(profBtn[0], mx, my)) trySaveProfile();
    else if (isClicked(profBtn[1], mx, my)) goTo(SCR_DASHBOARD);
}