#include "codevaultapp.h"
#include <QFileDialog>
#include <QMessageBox>
#include <QFrame>
#include <QDateTime>
#include <QLineEdit>
#include <fstream>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <ctime>

// ─── Encryption helpers ─────────────────────────────────────────────────────

const string MAGIC = "CODEVLT";

void xorCrypt(vector<char>& data, const string& password) {
    if (password.empty()) return;
    for (int i = 0; i < (int)data.size(); i++)
        data[i] ^= password[i % (int)password.length()];
}

bool encryptFile(const string& path, const string& pass) {
    if (path.empty() || pass.empty()) return false;
    ifstream in(path, ios::binary);
    if (!in) return false;
    vector<char> data((istreambuf_iterator<char>(in)), istreambuf_iterator<char>());
    in.close();
    // Prepend magic header for password verification on decryption
    data.insert(data.begin(), MAGIC.begin(), MAGIC.end());
    xorCrypt(data, pass);
    ofstream out(path + ".vault", ios::binary);
    if (!out) return false;
    out.write(data.data(), data.size());
    return true;
}

bool decryptFile(const string& path, const string& pass) {
    if (path.empty() || pass.empty()) return false;
    if (path.size() < 6 || path.substr(path.size() - 6) != ".vault") return false;
    ifstream in(path, ios::binary);
    if (!in) return false;
    vector<char> data((istreambuf_iterator<char>(in)), istreambuf_iterator<char>());
    in.close();
    if ((int)data.size() < (int)MAGIC.size()) return false;
    xorCrypt(data, pass);
    // Verify magic header to confirm correct password
    string header(data.begin(), data.begin() + MAGIC.size());
    if (header != MAGIC) return false;
    ofstream out(path.substr(0, path.size() - 6), ios::binary);
    if (!out) return false;
    out.write(data.data() + MAGIC.size(), data.size() - MAGIC.size());
    return true;
}

bool secureDelete(const string& path, const string&) {
    if (path.empty()) return false;
    fstream file(path, ios::in | ios::out | ios::binary);
    if (!file) return false;
    file.seekg(0, ios::end);
    streamoff fileSize = file.tellg();
    file.seekp(0, ios::beg);
    srand((unsigned)time(0));
    for (streamoff i = 0; i < fileSize; i++) {
        char bit = (rand() % 2) ? '1' : '0';
        file.write(&bit, 1);
    }
    file.close();
    return remove(path.c_str()) == 0;
}

// ─── Constructor ────────────────────────────────────────────────────────────

CodeVaultApp::CodeVaultApp(QWidget *parent) : QWidget(parent) {
    setWindowTitle("CodeVault - Security Tool");
    setMinimumSize(900, 600);
    resize(1100, 700);
    darkTheme = true;
    encryptCount = decryptCount = deleteCount = 0;
    sidebarEncryptStat = sidebarDecryptStat = sidebarDeleteStat = 0;
    dashEncryptStat = dashDecryptStat = dashDeleteStat = 0;
    activityLog = 0;
    setupUI();
}

// ─── Setup ──────────────────────────────────────────────────────────────────

void CodeVaultApp::setupUI() {
    QHBoxLayout *mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);
    mainLayout->addWidget(createSidebar());
    contentStack = new QStackedWidget();
    contentStack->addWidget(createDashboardPage());
    contentStack->addWidget(createEncryptPage());
    contentStack->addWidget(createDecryptPage());
    contentStack->addWidget(createDeletePage());
    mainLayout->addWidget(contentStack, 1);
    setLayout(mainLayout);
    navGroup->button(0)->setChecked(true);
    contentStack->setCurrentIndex(0);
    applyTheme(true);
}

// ─── Widget helpers ─────────────────────────────────────────────────────────

QLabel* CodeVaultApp::createStatRow(const QString &label, QVBoxLayout *layout) {
    QWidget *row = new QWidget(); row->setObjectName("statRow");
    QHBoxLayout *r = new QHBoxLayout(row);
    r->setContentsMargins(20, 4, 20, 4); r->setSpacing(8);
    QLabel *l = new QLabel(label); l->setObjectName("statLabel");
    QLabel *v = new QLabel("0"); v->setObjectName("statValue");
    r->addWidget(l); r->addStretch(); r->addWidget(v);
    layout->addWidget(row);
    return v;
}

QPushButton* CodeVaultApp::createNavBtn(const QString &text, int id) {
    QPushButton *btn = new QPushButton("  " + text);
    btn->setObjectName("navBtn");
    btn->setCheckable(true);
    btn->setCursor(Qt::PointingHandCursor);
    navGroup->addButton(btn, id);
    return btn;
}

QFrame* CodeVaultApp::createStatCard(const QString &title, const QString &color,
                                     const QString &icon, QLabel *&valueLabel) {
    QFrame *card = new QFrame(); card->setObjectName("card");
    QVBoxLayout *c = new QVBoxLayout(card);
    c->setContentsMargins(0, 0, 0, 0); c->setSpacing(0);

    QFrame *accentBar = new QFrame();
    accentBar->setFixedHeight(3);
    accentBar->setStyleSheet("background: " + color + "; border: none; border-radius: 0;");
    c->addWidget(accentBar);

    QWidget *inner = new QWidget();
    QVBoxLayout *ci = new QVBoxLayout(inner);
    ci->setContentsMargins(20, 16, 20, 20); ci->setSpacing(4);
    QHBoxLayout *h = new QHBoxLayout();
    QLabel *t = new QLabel(title); t->setObjectName("cardTitle");
    QLabel *i = new QLabel(icon); i->setObjectName("cardIcon");
    i->setStyleSheet("color:" + color + ";");
    i->setTextInteractionFlags(Qt::NoTextInteraction); i->setFocusPolicy(Qt::NoFocus);
    h->addWidget(t); h->addStretch(); h->addWidget(i); ci->addLayout(h);
    valueLabel = new QLabel("0"); valueLabel->setObjectName("cardValue");
    valueLabel->setStyleSheet("color:" + color + ";");
    ci->addWidget(valueLabel);
    QLabel *hint = new QLabel("Lifetime operations");
    hint->setObjectName("cardHint");
    ci->addWidget(hint); c->addWidget(inner);
    return card;
}

// ─── Sidebar ────────────────────────────────────────────────────────────────

QWidget* CodeVaultApp::createSidebar() {
    QWidget *sidebar = new QWidget();
    sidebar->setObjectName("sidebar"); sidebar->setFixedWidth(240);
    QVBoxLayout *l = new QVBoxLayout(sidebar);
    l->setContentsMargins(0, 0, 0, 0); l->setSpacing(0);

    QWidget *brand = new QWidget(); brand->setObjectName("brand");
    QHBoxLayout *bl = new QHBoxLayout(brand);
    bl->setContentsMargins(16, 18, 20, 14);

    QWidget *badge = new QWidget(); badge->setObjectName("logoBadge");
    QHBoxLayout *badgeL = new QHBoxLayout(badge); badgeL->setContentsMargins(0, 0, 0, 0);
    badgeL->setAlignment(Qt::AlignCenter);
    QLabel *icon = new QLabel("V"); icon->setObjectName("logoIcon");
    icon->setTextInteractionFlags(Qt::NoTextInteraction);
    icon->setFocusPolicy(Qt::NoFocus); badgeL->addWidget(icon);
    bl->addWidget(badge); bl->addSpacing(12);

    QVBoxLayout *bt = new QVBoxLayout(); bt->setSpacing(0);
    QLabel *name = new QLabel("CodeVault"); name->setObjectName("brandName");
    name->setTextInteractionFlags(Qt::NoTextInteraction); name->setFocusPolicy(Qt::NoFocus); bt->addWidget(name);
    QLabel *sub = new QLabel("Enterprise Security"); sub->setObjectName("brandSub");
    sub->setTextInteractionFlags(Qt::NoTextInteraction); sub->setFocusPolicy(Qt::NoFocus); bt->addWidget(sub);
    bl->addLayout(bt); bl->addStretch(); l->addWidget(brand);

    QFrame *brandLine = new QFrame(); brandLine->setObjectName("brandAccent");
    brandLine->setFixedHeight(2); l->addWidget(brandLine);

    QLabel *ov = new QLabel("OVERVIEW"); ov->setObjectName("sectionLabel");
    ov->setContentsMargins(20, 14, 20, 4); l->addWidget(ov);

    sidebarEncryptStat = createStatRow("Encrypted", l);
    sidebarDecryptStat = createStatRow("Decrypted", l);
    sidebarDeleteStat  = createStatRow("Deleted",   l);

    QLabel *nv = new QLabel("NAVIGATION"); nv->setObjectName("sectionLabel");
    nv->setContentsMargins(20, 14, 20, 4); l->addWidget(nv);

    navGroup = new QButtonGroup(this); navGroup->setExclusive(true);
    l->addWidget(createNavBtn(QString::fromUtf8("\xE2\x97\x89  Dashboard"), 0));
    l->addWidget(createNavBtn(QString::fromUtf8("\xE2\x96\xB2  Encrypt File"), 1));
    l->addWidget(createNavBtn(QString::fromUtf8("\xE2\x96\xBC  Decrypt File"), 2));
    l->addWidget(createNavBtn(QString::fromUtf8("\xE2\x9C\x95  Secure Delete"), 3));
    connect(navGroup, &QButtonGroup::idClicked, this, &CodeVaultApp::showPage);

    l->addStretch();
    QPushButton *themeBtn = new QPushButton("  Toggle Theme");
    themeBtn->setObjectName("themeBtn"); themeBtn->setCursor(Qt::PointingHandCursor);
    connect(themeBtn, &QPushButton::clicked, this, &CodeVaultApp::toggleTheme);
    l->addWidget(themeBtn); l->addSpacing(12);
    return sidebar;
}

// ─── Dashboard Page ─────────────────────────────────────────────────────────

QWidget* CodeVaultApp::createDashboardPage() {
    QWidget *page = new QWidget(); page->setObjectName("pageContent");
    QVBoxLayout *l = new QVBoxLayout(page);
    l->setContentsMargins(36, 28, 36, 28); l->setSpacing(24);

    QLabel *w = new QLabel("Welcome to CodeVault"); w->setObjectName("dashWelcome"); l->addWidget(w);
    QLabel *t = new QLabel("Security Dashboard"); t->setObjectName("dashTitle"); l->addWidget(t);

    QHBoxLayout *cr = new QHBoxLayout(); cr->setSpacing(16);
    cr->addWidget(createStatCard("Files Encrypted", "#899878", "\u25B2", dashEncryptStat));
    cr->addWidget(createStatCard("Files Decrypted", "#7A8A6A", "\u25BC", dashDecryptStat));
    cr->addWidget(createStatCard("Files Deleted", "#BF5A4A", "\u2716", dashDeleteStat));
    l->addLayout(cr);

    QLabel *at = new QLabel("Recent Activity"); at->setObjectName("sectionTitle"); l->addWidget(at);

    activityLog = new QTextEdit(); activityLog->setObjectName("activityLog");
    activityLog->setReadOnly(true);
    activityLog->setAcceptRichText(true);
    activityLog->setPlaceholderText("No activity yet. Start encrypting, decrypting, or deleting files.");
    activityLog->setMaximumHeight(220); l->addWidget(activityLog);
    l->addStretch();
    return page;
}

// ─── Widget helpers ──────────────────────────────────────────────────────────

QLineEdit* CodeVaultApp::createFileRow(QVBoxLayout *parent,
                                        const QString &label,
                                        const QString &placeholder) {
    QLabel *fl = new QLabel(label); fl->setObjectName("formLabel"); parent->addWidget(fl);
    QLineEdit *path = new QLineEdit(); path->setPlaceholderText(placeholder);
    QPushButton *browse = new QPushButton("Browse"); browse->setObjectName("browseBtn");
    browse->setFixedWidth(100); browse->setCursor(Qt::PointingHandCursor);
    QHBoxLayout *fr = new QHBoxLayout(); fr->setSpacing(8);
    fr->addWidget(path); fr->addWidget(browse); parent->addLayout(fr);
    connect(browse, &QPushButton::clicked, [path]() {
        QString f = QFileDialog::getOpenFileName(0, "Select File");
        if (!f.isEmpty()) path->setText(f);
    });
    return path;
}

QLineEdit* CodeVaultApp::createPasswordRow(QVBoxLayout *parent) {
    QLabel *pl = new QLabel("PASSWORD"); pl->setObjectName("formLabel"); parent->addWidget(pl);
    QLineEdit *pw = new QLineEdit(); pw->setPlaceholderText("Enter password");
    pw->setEchoMode(QLineEdit::Password); parent->addWidget(pw);
    return pw;
}

// ─── Encrypt Page ────────────────────────────────────────────────────────────

QWidget* CodeVaultApp::createEncryptPage() {
    QWidget *page = new QWidget(); page->setObjectName("pageContent");
    QVBoxLayout *l = new QVBoxLayout(page);
    l->setContentsMargins(36, 28, 36, 28); l->setSpacing(20);

    QLabel *title = new QLabel("Encrypt File"); title->setObjectName("pageTitle"); l->addWidget(title);
    QLabel *desc = new QLabel("Select a file and set a password to encrypt it with XOR cipher.");
    desc->setObjectName("pageDesc"); desc->setWordWrap(true); l->addWidget(desc);

    QFrame *card = new QFrame(); card->setObjectName("card");
    QVBoxLayout *cl = new QVBoxLayout(card);
    cl->setContentsMargins(24, 24, 24, 24); cl->setSpacing(16);
    QLineEdit *encPath = createFileRow(cl, "FILE", "Browse or enter file path...");
    QLineEdit *encPw = createPasswordRow(cl);

    QPushButton *btn = new QPushButton("Encrypt File"); btn->setObjectName("primaryBtn");
    btn->setFixedHeight(42); btn->setCursor(Qt::PointingHandCursor); cl->addWidget(btn);
    l->addWidget(card); l->addStretch();

    connect(btn, &QPushButton::clicked, [this, encPath, encPw]() {
        string fp = encPath->text().toStdString();
        string pass = encPw->text().toStdString();
        if (encryptFile(fp, pass)) {
            encryptCount++;
            if (sidebarEncryptStat) sidebarEncryptStat->setText(QString::number(encryptCount));
            if (dashEncryptStat) dashEncryptStat->setText(QString::number(encryptCount));
            logActivity(QString("Encrypted: ") + encPath->text());
            QMessageBox::information(this, "Success", "File encrypted!\nSaved as .vault file.");
        } else {
            QMessageBox::critical(this, "Error", "Encryption failed.\nCheck file path and password.");
        }
    });
    return page;
}

// ─── Decrypt Page ────────────────────────────────────────────────────────────

QWidget* CodeVaultApp::createDecryptPage() {
    QWidget *page = new QWidget(); page->setObjectName("pageContent");
    QVBoxLayout *l = new QVBoxLayout(page);
    l->setContentsMargins(36, 28, 36, 28); l->setSpacing(20);

    QLabel *title = new QLabel("Decrypt File"); title->setObjectName("pageTitle"); l->addWidget(title);
    QLabel *desc = new QLabel("Select a .vault file and enter the password to restore the original.");
    desc->setObjectName("pageDesc"); desc->setWordWrap(true); l->addWidget(desc);

    QFrame *card = new QFrame(); card->setObjectName("card");
    QVBoxLayout *cl = new QVBoxLayout(card);
    cl->setContentsMargins(24, 24, 24, 24); cl->setSpacing(16);
    QLineEdit *decPath = createFileRow(cl, "VAULT FILE", "Browse or enter .vault file path...");
    QLineEdit *decPw = createPasswordRow(cl);

    QPushButton *btn = new QPushButton("Decrypt File"); btn->setObjectName("successBtn");
    btn->setFixedHeight(42); btn->setCursor(Qt::PointingHandCursor); cl->addWidget(btn);
    l->addWidget(card); l->addStretch();

    connect(btn, &QPushButton::clicked, [this, decPath, decPw]() {
        string fp = decPath->text().toStdString();
        string pass = decPw->text().toStdString();
        if (decryptFile(fp, pass)) {
            decryptCount++;
            if (sidebarDecryptStat) sidebarDecryptStat->setText(QString::number(decryptCount));
            if (dashDecryptStat) dashDecryptStat->setText(QString::number(decryptCount));
            logActivity(QString("Decrypted: ") + decPath->text());
            QMessageBox::information(this, "Success", "File decrypted!\nOriginal file restored.");
        } else {
            QMessageBox::critical(this, "Error", "Decryption failed.\nCheck .vault file and password.");
        }
    });
    return page;
}

// ─── Secure Delete Page ──────────────────────────────────────────────────────

QWidget* CodeVaultApp::createDeletePage() {
    QWidget *page = new QWidget(); page->setObjectName("pageContent");
    QVBoxLayout *l = new QVBoxLayout(page);
    l->setContentsMargins(36, 28, 36, 28); l->setSpacing(20);

    QLabel *title = new QLabel("Secure Delete"); title->setObjectName("pageTitle"); l->addWidget(title);
    QLabel *desc = new QLabel("Permanently delete a file by overwriting its contents before removal.");
    desc->setObjectName("pageDesc"); desc->setWordWrap(true); l->addWidget(desc);

    QFrame *card = new QFrame(); card->setObjectName("card");
    QVBoxLayout *cl = new QVBoxLayout(card);
    cl->setContentsMargins(24, 24, 24, 24); cl->setSpacing(16);
    QLineEdit *delPath = createFileRow(cl, "FILE TO DELETE", "Browse or enter file path...");

    QPushButton *btn = new QPushButton("Securely Delete"); btn->setObjectName("dangerBtn");
    btn->setFixedHeight(42); btn->setCursor(Qt::PointingHandCursor); cl->addWidget(btn);
    l->addWidget(card); l->addStretch();

    connect(btn, &QPushButton::clicked, [this, delPath]() {
        QString fp = delPath->text();
        QMessageBox::StandardButton r = QMessageBox::question(this, "Confirm",
            "Permanently delete this file?\nThis cannot be undone.",
            QMessageBox::Yes | QMessageBox::No);
        if (r != QMessageBox::Yes) return;
        if (secureDelete(fp.toStdString(), "")) {
            deleteCount++;
            if (sidebarDeleteStat) sidebarDeleteStat->setText(QString::number(deleteCount));
            if (dashDeleteStat) dashDeleteStat->setText(QString::number(deleteCount));
            logActivity(QString("Deleted: ") + fp);
            QMessageBox::information(this, "Success", "File securely deleted!");
        } else {
            QMessageBox::critical(this, "Error", "Secure delete failed.\nCheck file path.");
        }
    });
    return page;
}

// ─── Theme ──────────────────────────────────────────────────────────────────

void CodeVaultApp::applyTheme(bool dark) {
    darkTheme = dark;
    // Colors from colorscheme.txt: F7F7F2, 222725, E4E6C3, 121113, 899878
    QString bg, side, hover, text, text2, text3, accent, green, red, border, card;

    if (dark) {
        bg = "#121113";     side = "#181719";   hover = "#222124";
        text = "#E8E6D8";   text2 = "#9A9A8E";  text3 = "#6A6A60";
        accent = "#899878"; green = "#7A8A6A";  red = "#BF5A4A";
        border = "#2A292C"; card = "#181719";
    } else {
        bg = "#F7F7F2";     side = "#FFFFFF";   hover = "#E4E6C3";
        text = "#222725";   text2 = "#6A6A5E";  text3 = "#A0A094";
        accent = "#899878"; green = "#7A8A6A";  red = "#BF5A4A";
        border = "#E4E4D8"; card = "#FFFFFF";
    }

    setStyleSheet(
        "QWidget { background: " + bg + "; color: " + text + "; font-family: 'Segoe UI', sans-serif; font-size: 13px; }\n"
        "QLabel { background: transparent; }\n"

        "QWidget#sidebar { background: " + side + "; border-right: 1px solid " + border + "; }\n"
        "QWidget#brand { background: transparent; }\n"

        "QFrame#brandAccent { background: " + accent + "; border: none; margin: 0 16px; }\n"

        "QWidget#logoBadge {"
        "  background: " + accent + "; border-radius: 8px;"
        "  min-width: 40px; min-height: 40px; max-width: 40px; max-height: 40px; }\n"
        "QLabel#logoIcon { font-size: 20px; color: #FFFFFF; font-weight: bold; }\n"
        "QLabel#brandName { font-size: 16px; font-weight: 700; color: " + text + "; }\n"
        "QLabel#brandSub { font-size: 10px; color: " + text3 + "; font-weight: 500; letter-spacing: 0.3px; }\n"

        "QLabel#sectionLabel { font-size: 10px; font-weight: 600; color: " + text3 + "; letter-spacing: 1.5px; }\n"
        "QLabel#statLabel { font-size: 12px; color: " + text2 + "; }\n"
        "QLabel#statValue { font-size: 13px; font-weight: 700; color: " + text + "; }\n"

        "QPushButton#navBtn {"
        "  text-align: left; padding: 10px 20px; border: none;"
        "  border-left: 3px solid transparent; background: transparent;"
        "  color: " + text2 + "; font-size: 13px; font-weight: 500; }\n"
        "QPushButton#navBtn:hover { background: " + hover + "; color: " + text + "; }\n"
        "QPushButton#navBtn:checked {"
        "  background: " + hover + "; color: " + text + ";"
        "  border-left: 3px solid " + accent + "; font-weight: 600; }\n"

        "QPushButton#themeBtn {"
        "  text-align: left; padding: 10px 20px; border: none;"
        "  border-top: 1px solid " + border + "; background: transparent;"
        "  color: " + text2 + "; font-size: 12px; }\n"
        "QPushButton#themeBtn:hover { background: " + hover + "; color: " + text + "; }\n"

        "QWidget#pageContent { background: " + bg + "; }\n"
        "QLabel#pageTitle { font-size: 22px; font-weight: 700; color: " + text + "; }\n"
        "QLabel#sectionTitle { font-size: 16px; font-weight: 600; color: " + text + "; }\n"
        "QLabel#pageDesc { font-size: 13px; color: " + text2 + "; }\n"

        "QFrame#card { background: " + card + "; border: 1px solid " + border + "; border-radius: 12px; }\n"
        "QLabel#cardTitle { font-size: 11px; color: " + text3 + "; font-weight: 600; text-transform: uppercase; letter-spacing: 0.5px; }\n"
        "QLabel#cardValue { font-size: 28px; font-weight: 700; color: " + text + "; }\n"
        "QLabel#cardIcon { font-size: 16px; }\n"
        "QLabel#cardHint { font-size: 11px; color: " + text3 + "; }\n"

        "QLineEdit {"
        "  padding: 10px 14px; background: " + bg + ";"
        "  border: 1px solid " + border + "; border-radius: 8px;"
        "  color: " + text + "; font-size: 13px; }\n"
        "QLineEdit:focus { border: 1px solid " + accent + "; }\n"

        "QPushButton#browseBtn {"
        "  padding: 9px 16px; background: transparent; color: " + text2 + ";"
        "  border: 1px solid " + border + "; border-radius: 8px;"
        "  font-size: 12px; font-weight: 500; }\n"
        "QPushButton#browseBtn:hover {"
        "  background: " + hover + "; color: " + text + "; border-color: " + accent + "; }\n"

        "QPushButton { transition: background 0.15s, color 0.15s; }\n"

        "QPushButton#primaryBtn {"
        "  padding: 10px 28px; background: " + accent + "; color: #FFFFFF;"
        "  border: none; border-radius: 8px; font-size: 13px; font-weight: 600; }\n"
        "QPushButton#primaryBtn:hover { background: #7A8A6A; }\n"

        "QPushButton#successBtn {"
        "  padding: 10px 28px; background: " + green + "; color: #FFFFFF;"
        "  border: none; border-radius: 8px; font-size: 13px; font-weight: 600; }\n"
        "QPushButton#successBtn:hover { background: #6A7A5A; }\n"

        "QPushButton#dangerBtn {"
        "  padding: 10px 28px; background: " + red + "; color: #FFFFFF;"
        "  border: none; border-radius: 8px; font-size: 13px; font-weight: 600; }\n"
        "QPushButton#dangerBtn:hover { background: #A54A3A; }\n"

        "QTextEdit#activityLog {"
        "  background: " + bg + "; border: 1px solid " + border + ";"
        "  border-radius: 6px; color: " + text2 + "; font-size: 12px;"
        "  font-family: 'Consolas', monospace; padding: 8px; }\n"

        "QLabel#formLabel { font-size: 11px; font-weight: 600; color: " + text2 + "; letter-spacing: 0.5px; }\n"
        "QLabel#dashWelcome { font-size: 15px; color: " + text2 + "; }\n"
        "QLabel#dashTitle { font-size: 26px; font-weight: 700; color: " + text + "; }\n"
    );
}

// ─── Slots ──────────────────────────────────────────────────────────────────

void CodeVaultApp::showPage(int id) { contentStack->setCurrentIndex(id); }

void CodeVaultApp::toggleTheme() { applyTheme(!darkTheme); }

void CodeVaultApp::logActivity(const QString &entry) {
    QString color;
    if (entry.startsWith("Encrypted")) color = "#899878";
    else if (entry.startsWith("Decrypted")) color = "#7A8A6A";
    else if (entry.startsWith("Deleted")) color = "#BF5A4A";
    else color = "#9A9A8E";
    QString ts = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    activityLog->append(
        QString("<div style='padding:3px 0;'>"
                "<span style='color:%1;font-weight:bold;'>&#9679;</span> "
                "<span style='color:#888;font-size:11px;'>[%2]</span> "
                "<span>%3</span></div>")
            .arg(color, ts, entry.toHtmlEscaped()));
}


