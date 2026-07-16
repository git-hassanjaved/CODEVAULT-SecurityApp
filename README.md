=== CODEVAULT — QUICK OVERVIEW ===

What it is:
  A Qt/C++ desktop app for encrypting, decrypting, and securely
  deleting files. Built with Qt 6 and MinGW on Windows.

Files (3 source files):
  main.cpp            — App entry point (50 lines)
  codevaultapp.h      — Class declaration for CodeVaultApp
  codevaultapp.cpp    — All logic (~503 lines)

How the code is organized (top to bottom):

  1. FREE FUNCTIONS (encryption helpers)
     xorCrypt()       — XOR each byte with password (reversible)
     encryptFile()    — Read file → prepend "CODEVLT" magic header
                       → XOR → save as .vault
     decryptFile()    — Read .vault → XOR → verify "CODEVLT" header
                       → strip header → write original file
     secureDelete()   — Overwrite file with random bits → delete

  2. CodeVaultApp CLASS
     Constructor      — Sets window size, initializes counters = 0
     setupUI()        — Creates sidebar + QStackedWidget with 4 pages

  3. WIDGET HELPERS (reduce repetition)
     createStatRow    — Label + value row for sidebar stats
     createNavBtn     — Sidebar navigation button (checkable)
     createStatCard   — Dashboard stat card with colored accent bar
     createFileRow    — File label + path input + Browse button
     createPasswordRow— Password label + masked input

  4. PAGE CREATORS
     createSidebar()      — Brand logo, overview stats, nav buttons,
                            theme toggle
     createDashboardPage()— Welcome text, 3 stat cards, activity log
     createEncryptPage()  — File input + password + Encrypt button
     createDecryptPage()  — File input + password + Decrypt button
     createDeletePage()   — File input + Delete button (with confirm)

  5. THEME SYSTEM
     applyTheme(dark) — 11 color variables, single big setStyleSheet()
                        Toggles between dark (#121113) and light (#F7F7F2)

  6. SLOTS
     showPage(id)     — Switch QStackedWidget page
     toggleTheme()    — Flip darkTheme bool, reapply
     logActivity()    — Append HTML entry to activity log

Layout:
  +------------------+----------------------------------------+
  | SIDEBAR (240px)  |  CONTENT AREA (stretch)                |
  |                  |                                        |
  |  [V] CodeVault   |  QStackedWidget contains:              |
  |    Enterprise    |    Page 0: Dashboard (default)          |
  |                  |    Page 1: Encrypt File                 |
  |  OVERVIEW        |    Page 2: Decrypt File                 |
  |    Encrypted: 0  |    Page 3: Secure Delete                |
  |    Decrypted: 0  |                                        |
  |    Deleted:   0  |                                        |
  |                  |                                        |
  |  NAVIGATION      |                                        |
  |  ◉ Dashboard     |                                        |
  |  ▲ Encrypt File  |                                        |
  |  ▼ Decrypt File  |                                        |
  |  ✕ Secure Delete |                                        |
  |                  |                                        |
  |  [Toggle Theme]  |                                        |
  +------------------+----------------------------------------+

Qt Libraries used:
  Qt6::Widgets (QApplication, QWidget, QPushButton, QLabel,
  QLineEdit, QTextEdit, QFrame, QStackedWidget, QButtonGroup,
  QFileDialog, QMessageBox, QVBoxLayout, QHBoxLayout)

C++ Standard Library used:
  string, fstream, vector, cstdio, cstdlib, ctime

Color scheme (5 colors from colorscheme.txt):
  #F7F7F2  Light background (light mode)
  #222725  Dark text (light mode)
  #E4E6C3  Hover highlight (light mode)
  #121113  Dark background (dark mode)
  #899878  Accent / sage green (both modes)

How features interact:
  - Clicking a nav button → showPage(id) → switches QStackedWidget
  - On Encrypt/Decrypt/Delete pages: pick file → click action button
    → free function runs → counter updates → sidebar + dashboard
    stats update → activity log entry added → success/error popup
  - Toggle Theme → applyTheme(!darkTheme) → entire UI restyled
