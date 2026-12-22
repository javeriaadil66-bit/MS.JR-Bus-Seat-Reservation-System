// =====================================================================
//  auth.h  -  MEMBER 1 : Accounts & Login
//  Welcome screen, passenger register / login, administrator login,
//  edit profile, logout, users.txt file handling, password coding.
// =====================================================================
#ifndef AUTH_H
#define AUTH_H
#include "main.h"

// ---- data / logic ----
void   initAuthUI();                         // builds buttons + text boxes of this module
void   loadUsers();                          // reads users.txt (creates demo users if missing)
void   saveUsers();                          // writes users.txt
string encodePassword(const string& plain);  // FR15: simple coded form
int    findUserByUsername(const string& uname);   // index or -1
int    userIndexById(int id);                     // index or -1
string userNameById(int id);                      // name or "Unknown"
int    registerPassenger(const string& name, const string& uname,
                         const string& pass, string& err);   // index or -1
int    loginPassenger(const string& uname, const string& pass); // index or -1
bool   updateProfile(int idx, const string& newName, const string& newPass, string& err);
void   openProfile();                        // opens the edit-profile screen
void   doLogout();                           // back to the first screen

// ---- screens (draw + event for each) ----
void drawWelcomeScreen(sf::RenderWindow& win);     void eventWelcomeScreen(const sf::Event& e);
void drawRegisterScreen(sf::RenderWindow& win);    void eventRegisterScreen(const sf::Event& e);
void drawLoginScreen(sf::RenderWindow& win);       void eventLoginScreen(const sf::Event& e);
void drawAdminLoginScreen(sf::RenderWindow& win);  void eventAdminLoginScreen(const sf::Event& e);
void drawProfileScreen(sf::RenderWindow& win);     void eventProfileScreen(const sf::Event& e);

#endif
