#ifndef APPTHEME_H
#define APPTHEME_H

#include <QString>
#include <QStringList>

class QComboBox;

class AppTheme {
public:
    static QStringList names();
    static QString id(int index);
    static int indexForId(const QString &id);
    static int defaultIndex() {
        return 0;
    }
    static bool apply(int index);
    static int current();
    static QString adaptHtml(const QString &html);
    static void prepareComboBox(QComboBox *combo);
};

#endif
