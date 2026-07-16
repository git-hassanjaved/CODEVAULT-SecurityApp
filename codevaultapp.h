#ifndef CODEVAULTAPP_H
#define CODEVAULTAPP_H

#include <QWidget>
#include <QStackedWidget>
#include <QPushButton>
#include <QLabel>
#include <QButtonGroup>
#include <QTextEdit>
#include <QVBoxLayout>
#include <QLineEdit>
#include <QFrame>
#include <string>

using namespace std;

class CodeVaultApp : public QWidget {
    Q_OBJECT

public:
    explicit CodeVaultApp(QWidget *parent = nullptr);

private slots:
    void showPage(int id);
    void toggleTheme();

private:
    void setupUI();
    void applyTheme(bool dark);
    QWidget* createSidebar();
    QWidget* createDashboardPage();
    QWidget* createEncryptPage();
    QWidget* createDecryptPage();
    QWidget* createDeletePage();
    void logActivity(const QString &entry);

    // helpers for reusable widget patterns
    QLineEdit* createFileRow(QVBoxLayout *parent, const QString &label, const QString &placeholder);
    QLineEdit* createPasswordRow(QVBoxLayout *parent);

    // helpers for repetitive widget creation
    QLabel* createStatRow(const QString &label, QVBoxLayout *layout);
    QPushButton* createNavBtn(const QString &text, int id);
    QFrame* createStatCard(const QString &title, const QString &color,
                           const QString &icon, QLabel *&valueLabel);

    QStackedWidget *contentStack;
    QButtonGroup *navGroup;
    bool darkTheme;

    int encryptCount, decryptCount, deleteCount;

    QLabel *sidebarEncryptStat, *sidebarDecryptStat, *sidebarDeleteStat;
    QLabel *dashEncryptStat, *dashDecryptStat, *dashDeleteStat;
    QTextEdit *activityLog;
};
#endif
